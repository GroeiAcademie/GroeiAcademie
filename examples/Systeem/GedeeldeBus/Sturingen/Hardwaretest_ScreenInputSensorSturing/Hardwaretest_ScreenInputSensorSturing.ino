// ============================================================================
// Hardwaretest: Screen, Input, Sensor en Sturing samen
// ============================================================================
// Test de volledige keten: het keypad start en stopt de servo, het LCD toont intussen de druk.
// Laat de servo vrij bewegen, zonder last. Voed hem nooit met de 5V van het board.
// ============================================================================
// Aansluiten (LCD met I2C-module, adres 0x27, UNO R4):
//   GND -> GND,
//   VCC -> 5V,
//   SDA -> SDA,
//   SCL -> SCL.
//
// Aansluiten (PCF8574-module voor het keypad, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//
//   P0           -> toets 2 van het keypad,
//   P1           -> toets 1 van het keypad,
//   P2           -> toets 4 van het keypad,
//   P3           -> toets 3 van het keypad,
//   P4 tot P7    blijven los,
//   INT          blijft los,
//
//   A0, A1 en A2 -> GND (adres 0x20).
//
// Aansluiten (membraankeypad met 4 toetsen, KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4):
//   toets 1 -> P1 van de PCF8574,
//   toets 2 -> P0 van de PCF8574,
//   toets 3 -> P3 van de PCF8574,
//   toets 4 -> P2 van de PCF8574,
//   GND     -> GND.
//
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
//   src/Configuratie/UserConfig.h:               #define INPUT_KANAAL_CONFIG INPUT_TYPE_PCF8574
//                                                #define KEYPAD_TYPE KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4
//                                                #define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_CHARACTER
//                                                #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
//   src/Configuratie/Extenders/ConfigPCA9685.h:  #define EXTENDER_PCA9685_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_PCA9685_1 0x40
//                                                #define EXTENDER_PCA9685_1_PWM_FREQUENTIE 50
//   src/Configuratie/Sturingen/ConfigSG90.h:     #define STURING_SG90_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>

#if !((INPUT_KANAAL_CONFIG) & INPUT_TYPE_PCF8574)
  #error Zet INPUT_KANAAL_CONFIG in src/Configuratie/UserConfig.h op INPUT_TYPE_PCF8574 voor deze test.
#endif

#if !((SCREEN_OUTPUT_CONFIG) & SCREEN_TYPE_CHARACTER)
  #error Zet SCREEN_OUTPUT_CONFIG in src/Configuratie/UserConfig.h op SCREEN_TYPE_CHARACTER voor deze test.
#endif

#if EXTENDER_ADS1115_AANTAL == 0
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op 1 voor deze test.
#endif

#if EXTENDER_PCA9685_AANTAL == 0
  #error Zet EXTENDER_PCA9685_AANTAL in src/Configuratie/Extenders/ConfigPCA9685.h op 1 voor deze test.
#endif

#if STURING_SG90_AANTAL == 0
  #error Zet STURING_SG90_AANTAL in src/Configuratie/Sturingen/ConfigSG90.h op 1 voor deze test.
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

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Screen, Input, Sensor en Sturing samen (30 seconden)"));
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

// Een technische fout gaat altijd voor op NIET GETEST.
bool HasFailure(const TestCounters& counters) {
  return counters.measurementsFailed > 0 || counters.servoFailed > 0 ||
         aantalI2CStoringenTijdensRuntime != counters.faultsAtStart ||
         !sensorFsrRfpSet1->actief || !sg90->actief;
}

// Welke toets van het keypad is ingedrukt? 0 = geen.
char ReadKeypad() {
  const InputResultaat invoer = Input->OpvragenHuidigeToetsAanslag(false);

  if (invoer.inputKanaal == InputKanaal::NONE || invoer.opschriftToetsAanslag == nullptr) {
    return 0;
  }

  return invoer.opschriftToetsAanslag[0];
}

// Keuze 3: toets 1 laat de servo bewegen, toets 2 stopt hem. Het LCD toont intussen de druk.
void TestAllTogether() {
  GA_SERIAL.println(F("JIJ: druk op het keypad toets 1, de servo beweegt. Druk daarna toets 2, de servo stopt."));
  GA_SERIAL.println(F("JIJ: duw intussen op de RFP602 en vergelijk het LCD met de Serial Monitor."));
  TestCounters counters;
  bool servoRunning = false;
  bool startReceived = false;
  bool stopReceived = false;
  const unsigned long startMS = millis();
  unsigned long lastScreenMS = startMS;

  while (millis() - startMS < 30000UL) {
    const char key = ReadKeypad();

    if (key == '1' && !servoRunning) {
      servoRunning = true;
      startReceived = true;
      GA_SERIAL.println(F("Toets 1: servo beweegt"));
    }

    if (key == '2' && servoRunning) {
      servoRunning = false;
      stopReceived = true;
      sg90->StopSturing();
      GA_SERIAL.println(F("Toets 2: servo stopt"));
    }

    MeasureOnce(counters);

    if (servoRunning) {
      SweepServo(counters);
    }

    if (millis() - lastScreenMS >= 1000UL) {
      lastScreenMS = millis();
      const String measurementText = String(counters.lastMeasurement);
      Screen->Print("Druk", measurementText);
      GA_SERIAL.print(F("Druk: "));
      GA_SERIAL.println(measurementText);
    }

    yield();
  }

  sg90->StopSturing();
  ShowCounters(counters);

  if (HasFailure(counters)) {
    ToonResultaat(F("RESULTAAT Screen, Input, Sensor en Sturing"), false);
    return;
  }

  if (!startReceived || !stopReceived) {
    GA_SERIAL.println(F("RESULTAAT Screen, Input, Sensor en Sturing: NIET GETEST, toets 1 of toets 2 niet ontvangen"));
    return;
  }

  const bool servoSeen = AskTester(F("Bewoog de servo na toets 1, en stopte hij na toets 2?"));
  const bool screenSeen = AskTester(F("Toonde het LCD telkens dezelfde waarde als de Serial Monitor, ook terwijl de servo bewoog?"));
  ToonResultaat(F("RESULTAAT Screen, Input, Sensor en Sturing"), AreCountersOK(counters) && servoSeen && screenSeen);
}

// Keuze 2: Diagnose() van de componenten oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  extenderADS1115.Diagnose();
  sensorFsrRfpSet1->Diagnose();
  extenderPCA9685->Diagnose();
  sg90->Diagnose();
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

  const bool inputSignedOff = static_cast<GedeeldeBusNode*>(Input)->afmelden();
  ToonResultaat(F("Input afmelden"), inputSignedOff);

  const bool screenSignedOff = static_cast<GedeeldeBusNode*>(Screen)->afmelden();
  ToonResultaat(F("Screen afmelden"), screenSignedOff);

  ToonResultaat(F("RESULTAAT afmelden"), sg90SignedOff && sensorSignedOff && pwmSignedOff && adcSignedOff && inputSignedOff && screenSignedOff);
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

  GA_SERIAL.println(F("TEST: Hardwaretest_ScreenInputSensorSturing"));

  Screen = GedeeldeBusNewComponent<struct Screen>();
  ToonResultaat(F("Screen aanmelden/controleren/inpluggen/activeren"), Screen != nullptr);

  Input = GedeeldeBusNewComponent<struct Input>();
  ToonResultaat(F("Input aanmelden/controleren/inpluggen/activeren"), Input != nullptr);

  sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp);
  ToonResultaat(F("FsrRfp aanmelden/controleren/inpluggen/activeren"), sensorFsrRfpSet1 != nullptr);

  extenderPCA9685 = GedeeldeBusNewComponent<ExtenderPCA9685>(&Native, GedeeldeBusComponent::PWM_PCA9685, I2C_ADDRESS_EXTENDER_PCA9685_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL);
  ToonResultaat(F("PCA9685 aanmelden/controleren/inpluggen/activeren"), extenderPCA9685 != nullptr);

  if (extenderPCA9685 != nullptr) {
    sg90 = GedeeldeBusNewComponent<SG90>(extenderPCA9685, 0, 205, 410);
  }

  ToonResultaat(F("SG90 aanmelden/controleren/inpluggen/activeren"), sg90 != nullptr);

  startGelukt = Screen != nullptr && Input != nullptr && sensorFsrRfpSet1 != nullptr && sg90 != nullptr;
  ToonResultaat(F("LEVENSCYCLUS"), startGelukt);

  if (startGelukt) {
    ShowHelp();
  }
}

void loop() {
  if (startGelukt && GA_SERIAL.available() > 0) {
    switch (GA_SERIAL.read()) {
      case '1': ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestAllTogether(); break;
      case '4': TestAfmelden(); break;
      default: break;
    }
  }
}
