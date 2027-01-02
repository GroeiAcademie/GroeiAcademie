// ============================================================================
// Hardwaretest: herhaalde power-cycle
// ============================================================================
// Test of alles na 10 keer voeding uit en aan telkens weer start en werkt.
// De test loopt vanzelf na elke start. De native EEPROM onthoudt de tellers.
// Deze test overschrijft de eerste 3 bytes die Data in de native EEPROM heeft. Bewaar daar niets belangrijks.
// Loopt een start vast voor er geteld werd, dan telt hij niet mee. Daarom vraagt de ino op het einde hoeveel keer jij de voeding instak.
// Een druk op de resetknop telt ook als start. Niet voor de UNO Q.
// Laat de servo vrij bewegen, zonder last. Voed hem nooit met de 5V van het board.
// ============================================================================
// Aansluiten (RFP602, UNO R4):
//   ene draad    -> 5V,
//   andere draad -> A0 van de ADS1115, en via een weerstand van 10 kOhm naar GND.
//
// Aansluiten (ADS1115-module, UNO R4):
//   VDD          -> 5V,
//   GND          -> GND,
//   SCL          -> SCL,
//   SDA          -> SDA,
//   ADDR         -> GND (adres 0x48),
//   ALRT         blijft los,
//   A0           -> RFP602,
//   A1 tot A3    blijven los.
//
// Aansluiten (PCA9685-module, adres 0x40, UNO R4):
//   GND            -> GND,
//   OE             blijft los,
//   SCL            -> SCL,
//   SDA            -> SDA,
//   VCC            -> 5V,
//   V+             -> servovoeding + (externe voeding van 5V),
//   GND (naast V+) -> servovoeding -,
//   PWM 0          -> signaaldraad van de SG90.
//
// Aansluiten (SG90-servo):
//   signaaldraad (oranje, geel of wit) -> PWM 0 van de PCA9685,
//   plusdraad (rood)                   -> V+ van de PCA9685,
//   mindraad (bruin of zwart)          -> GND van de PCA9685.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
// ============================================================================
// Configuratie:
//   src/Configuratie/UserConfig.h:               #define DATA_LAYER_CONFIG DATA_TYPE_EEPROM_NATIVE
//                                                #define DATA_LAYER_EEPROM_NATIVE_SIZE 16
//                                                #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
//   src/Configuratie/Extenders/ConfigPCA9685.h:  #define EXTENDER_PCA9685_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_PCA9685_1 0x40
//                                                #define EXTENDER_PCA9685_1_PWM_FREQUENTIE 50
//   src/Configuratie/Sturingen/ConfigSG90.h:     #define STURING_SG90_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS1115_AANTAL == 0
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op 1 voor deze test.
#endif

#if EXTENDER_PCA9685_AANTAL == 0
  #error Zet EXTENDER_PCA9685_AANTAL in src/Configuratie/Extenders/ConfigPCA9685.h op 1 voor deze test.
#endif

#if STURING_SG90_AANTAL == 0
  #error Zet STURING_SG90_AANTAL in src/Configuratie/Sturingen/ConfigSG90.h op 1 voor deze test.
#endif

#if !((DATA_LAYER_CONFIG) & DATA_TYPE_EEPROM_NATIVE)
  #error Zet DATA_LAYER_CONFIG in src/Configuratie/UserConfig.h op DATA_TYPE_EEPROM_NATIVE voor deze test.
#endif

#if DATA_LAYER_EEPROM_NATIVE_SIZE < 3
  #error Zet DATA_LAYER_EEPROM_NATIVE_SIZE in src/Configuratie/UserConfig.h op minstens 3 voor deze test.
#endif

ExtenderADS1115 extenderADS1115(&Native, GedeeldeBusComponent::ADC_ADS1115, I2C_ADDRESS_EXTENDER_ADS1115_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_ADS1115_1_ALERT_RDY, HardwareResourceToegang::GEDEELD);
ExtenderPCA9685* extenderPCA9685 = nullptr;
SG90* sg90 = nullptr;
bool startGelukt = false;

// De servo beweegt tussen deze twee hoeken, in graden.
const uint8_t servoLowAngle = 60;
const uint8_t servoHighAngle = 120;

// Tellers van een test. Elke test begint met nieuwe tellers.
struct TestCounters {
  uint32_t measurementsOK = 0;
  uint32_t measurementsFailed = 0;
  uint32_t servoOK = 0;
  uint32_t servoFailed = 0;
  uint16_t faultsAtStart = aantalI2CStoringenTijdensRuntime;
  int32_t lastMeasurement = 0;
};

unsigned long lastServoMS = 0;
bool servoAtHighAngle = false;

// Plaatsen in de native EEPROM. Ze blijven bewaard zonder voeding.
const uint16_t addressMarker = 0;
const uint16_t addressStarted = 1;
const uint16_t addressPassed = 2;
const uint8_t markerValue = 0xA5;
const uint8_t neededStarts = 10;

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Opnieuw beginnen, tellers op 0"));
  GA_SERIAL.println(F("4 = Afmelden"));
}

// Een vraag aan de tester. true = ja.
bool AskTester(const __FlashStringHelper* question) {
  GA_SERIAL.println(question);
  GA_SERIAL.println(F("1 = Ja, 2 = Neen"));

  while (true) {
    const char choice = static_cast<char>(GA_SERIAL.read());

    if (choice == '1') {
      return true;
    }

    if (choice == '2') {
      return false;
    }

    yield();
  }
}

// Een meting van de RFP602.
void MeasureOnce(TestCounters& counters) {
  int32_t waarde = 0;

  if (sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[0], waarde)) {
    counters.measurementsOK++;
    counters.lastMeasurement = waarde;
  } else {
    counters.measurementsFailed++;
  }
}

void MoveServo(TestCounters& counters, uint8_t angle) {
  if (sg90->PositioneerAbsoluutNaarHoek(angle)) {
    counters.servoOK++;
  } else {
    counters.servoFailed++;
  }
}

// De servo elke 500 ms naar de andere hoek, zonder te wachten.
void SweepServo(TestCounters& counters) {
  if (millis() - lastServoMS < 500UL) {
    return;
  }

  lastServoMS = millis();
  servoAtHighAngle = !servoAtHighAngle;
  MoveServo(counters, servoAtHighAngle ? servoHighAngle : servoLowAngle);
}

void ShowCounters(const TestCounters& counters) {
  GA_SERIAL.print(F("Metingen gelukt: "));
  GA_SERIAL.print(counters.measurementsOK);
  GA_SERIAL.print(F(", mislukt: "));
  GA_SERIAL.print(counters.measurementsFailed);
  GA_SERIAL.print(F(", servo gelukt: "));
  GA_SERIAL.print(counters.servoOK);
  GA_SERIAL.print(F(", mislukt: "));
  GA_SERIAL.print(counters.servoFailed);
  GA_SERIAL.print(F(", I2C-storingen: "));
  GA_SERIAL.println(static_cast<uint16_t>(aantalI2CStoringenTijdensRuntime - counters.faultsAtStart));
}

// Goed = er is gemeten en gestuurd, niets mislukte en er kwam geen I2C-storing bij.
bool AreCountersOK(const TestCounters& counters) {
  return counters.measurementsOK > 0 && counters.measurementsFailed == 0 &&
         counters.servoOK > 0 && counters.servoFailed == 0 &&
         aantalI2CStoringenTijdensRuntime == counters.faultsAtStart &&
         sensorFsrRfpSet1->actief && sg90->actief;
}

void ShowPowerCycles() {
  const uint8_t started = Data->ReadNativeEEPROM(addressStarted);
  const uint8_t passed = Data->ReadNativeEEPROM(addressPassed);
  GA_SERIAL.print(F("Starts: "));
  GA_SERIAL.print(started);
  GA_SERIAL.print(F(" van "));
  GA_SERIAL.print(neededStarts);
  GA_SERIAL.print(F(", geslaagd: "));
  GA_SERIAL.println(passed);

  if (started < neededStarts) {
    GA_SERIAL.println(F("JIJ: trek de voeding uit, wacht 5 seconden en steek ze weer in."));
    return;
  }

  // Een start die vastliep voor er geteld werd, staat niet in de EEPROM. Alleen jij weet hoeveel keer je de voeding instak.
  const bool countConfirmed = AskTester(F("Stak je de voeding precies 10 keer in, en kwam er elke keer tekst in de Serial Monitor?"));
  const bool servoSeen = AskTester(F("Bewoog de servo na elke start?"));
  ToonResultaat(F("RESULTAAT Herhaalde power-cycle"), started == neededStarts && passed == neededStarts && countConfirmed && servoSeen);
}

// Deze start meetellen nog voor de componenten starten: loopt het daarna vast, dan telt hij mee als mislukt.
bool CountStart() {
  if (Data->ReadNativeEEPROM(addressMarker) != markerValue) {
    GA_SERIAL.println(F("Nog geen tellers in de EEPROM. Kies 3 om te beginnen."));
    return false;
  }

  const uint8_t started = Data->ReadNativeEEPROM(addressStarted);

  if (started >= neededStarts) {
    GA_SERIAL.println(F("De 10 starts zijn al gedaan. Kies 3 om opnieuw te beginnen."));
    ShowPowerCycles();
    return false;
  }

  Data->WriteNativeEEPROM(addressStarted, started + 1);
  const bool counted = Data->ReadNativeEEPROM(addressStarted) == started + 1;

  if (!counted) {
    ToonResultaat(F("Teller in de EEPROM schrijven"), false);
    ToonResultaat(F("RESULTAAT Herhaalde power-cycle"), false);
  }

  return counted;
}

// Een korte test na elke start: 3 seconden meten en sturen.
bool TestAfterStart() {
  TestCounters counters;
  const unsigned long startMS = millis();

  while (millis() - startMS < 3000UL) {
    MeasureOnce(counters);
    SweepServo(counters);
    yield();
  }

  sg90->StopSturing();
  ShowCounters(counters);
  return AreCountersOK(counters);
}

// Keuze 3: de tellers in de EEPROM weer op 0 zetten.
void ResetPowerCycles() {
  Data->WriteNativeEEPROM(addressStarted, 0);
  Data->WriteNativeEEPROM(addressPassed, 0);
  Data->WriteNativeEEPROM(addressMarker, markerValue);
  const bool written = Data->ReadNativeEEPROM(addressStarted) == 0 && Data->ReadNativeEEPROM(addressPassed) == 0 && Data->ReadNativeEEPROM(addressMarker) == markerValue;
  ToonResultaat(F("Tellers op 0"), written);
  GA_SERIAL.println(F("JIJ: trek de voeding uit, wacht 5 seconden en steek ze weer in. Dat is start 1."));
}

// Keuze 2: Diagnose() van de componenten oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  extenderADS1115.Diagnose();
  sensorFsrRfpSet1->Diagnose();
  extenderPCA9685->Diagnose();
  sg90->Diagnose();
  Data->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 4: eerst wat op een Extender zit, daarna de Extender zelf.
void TestAfmelden() {
  const bool sg90SignedOff = sg90->afmelden();
  ToonResultaat(F("SG90 afmelden"), sg90SignedOff);

  const bool sensorSignedOff = sensorFsrRfpSet1->afmelden();
  ToonResultaat(F("FsrRfp afmelden"), sensorSignedOff);

  const bool pwmSignedOff = extenderPCA9685->afmelden();
  ToonResultaat(F("PCA9685 afmelden"), pwmSignedOff);

  const bool adcSignedOff = extenderADS1115.afmelden();
  ToonResultaat(F("ADS1115 afmelden"), adcSignedOff);

  const bool dataSignedOff = Data->afmelden();
  ToonResultaat(F("Data afmelden"), dataSignedOff);

  ToonResultaat(F("RESULTAAT afmelden"), sg90SignedOff && sensorSignedOff && pwmSignedOff && adcSignedOff && dataSignedOff);
  startGelukt = false;
  GA_SERIAL.println(F("Druk op de resetknop van het board om opnieuw te beginnen."));
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  const unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif

  GA_SERIAL.println(F("TEST: Hardwaretest_HerhaaldePowerCycle"));

  Data = GedeeldeBusNewComponent<struct Data>();
  ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);

  if (Data == nullptr) {
    ToonResultaat(F("RESULTAAT Herhaalde power-cycle"), false);
    return;
  }

  const bool startCounted = CountStart();

  sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp);
  ToonResultaat(F("FsrRfp aanmelden/controleren/inpluggen/activeren"), sensorFsrRfpSet1 != nullptr);

  extenderPCA9685 = GedeeldeBusNewComponent<ExtenderPCA9685>(&Native, GedeeldeBusComponent::PWM_PCA9685, I2C_ADDRESS_EXTENDER_PCA9685_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL);
  ToonResultaat(F("PCA9685 aanmelden/controleren/inpluggen/activeren"), extenderPCA9685 != nullptr);

  if (extenderPCA9685 != nullptr) {
    sg90 = GedeeldeBusNewComponent<SG90>(extenderPCA9685, 0, 205, 410);
  }

  ToonResultaat(F("SG90 aanmelden/controleren/inpluggen/activeren"), sg90 != nullptr);

  startGelukt = sensorFsrRfpSet1 != nullptr && sg90 != nullptr;
  ToonResultaat(F("LEVENSCYCLUS"), startGelukt);

  if (startCounted) {
    const bool passed = startGelukt && TestAfterStart();
    ToonResultaat(F("Korte test na deze start"), passed);

    if (passed) {
      const uint8_t passedBefore = Data->ReadNativeEEPROM(addressPassed);
      Data->WriteNativeEEPROM(addressPassed, passedBefore + 1);
      ToonResultaat(F("Geslaagde start bewaren"), Data->ReadNativeEEPROM(addressPassed) == passedBefore + 1);
    }

    ShowPowerCycles();
  }

  if (startGelukt) {
    ShowHelp();
  }
}

void loop() {
  if (startGelukt && GA_SERIAL.available() > 0) {
    switch (GA_SERIAL.read()) {
      case '1': ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': ResetPowerCycles(); break;
      case '4': TestAfmelden(); break;
      default: break;
    }
  }
}
