// ============================================================================
// Sensor: FsrRfp, test eigen buffers per object (T2-9)
// ============================================================================
// Elk FsrRfp-object heeft zijn eigen buffers van de QueueOrStack, ook twee objecten van dezelfde set (B1).
// Twee objecten van set 1 op dezelfde ADS1115: A op AIN0/AIN1, B op AIN2/AIN3.
// Alleen A meet. Verwacht: de QueueOrStack van A heeft waarden (status 0 of 1),
// die van B blijft leeg (status -1). Zou B de buffers van A delen, dan zag B de waarden van A.
//
// Aansluiten (FSR402 of RFP602, UNO R4):
//   Sensor 1, ene draad    -> 5V,
//   Sensor 1, andere draad -> A0 van de ADS1115, en via een weerstand van 10 kOhm naar GND,
//   Sensor 2, ene draad    -> 5V,
//   Sensor 2, andere draad -> A1 van de ADS1115, en via een weerstand van 10 kOhm naar GND,
//   Sensor 3, ene draad    -> 5V,
//   Sensor 3, andere draad -> A2 van de ADS1115, en via een weerstand van 10 kOhm naar GND,
//   Sensor 4, ene draad    -> 5V,
//   Sensor 4, andere draad -> A3 van de ADS1115, en via een weerstand van 10 kOhm naar GND.
//
// Aansluiten (ADS1115-module, UNO R4):
//   VDD  -> 5V,
//   GND  -> GND,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   ADDR -> GND (adres 0x48),
//   ALRT blijft los,
//   A0   -> sensor 1,
//   A1   -> sensor 2,
//   A2   -> sensor 3,
//   A3   -> sensor 4.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie:
//   src/Configuratie/UserConfig.h:               #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT
//                                                #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
//   src/Configuratie/Sensoren/ConfigFsrRfp.h:    #define FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1 2
//                                                #define FSR_RFP_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1 8
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS1115_AANTAL == 0
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1: FsrRfp meet via een ADS1115-Extender.
#endif
#if !((DATA_LAYER_CONFIG) & DATA_TYPE_DIRECT)
  #error Voeg DATA_TYPE_DIRECT toe aan DATA_LAYER_CONFIG voor deze test.
#endif
#if FSR_RFP_CHANNEL_1_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1 == 0
  #error Zet FSR_RFP_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1 op minstens 1 voor deze test.
#endif
#if FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1 != 2
  #error Zet FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1 in src/Configuratie/Sensoren/ConfigFsrRfp.h op 2: elk van de twee objecten gebruikt 2 ingangen van dezelfde ADS1115.
#endif

ExtenderADS1115 extenderADS1115(
  &Native, GedeeldeBusComponent::ADC_ADS1115,
  I2C_ADDRESS_EXTENDER_ADS1115_1,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL,
  EXTENDER_ADS1115_1_ALERT_RDY,
  HardwareResourceToegang::GEDEELD
);

struct FsrRfp* tweedeSensorFsrRfpSet1 = nullptr;   // object B

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("Test: object A en object B hebben elk hun eigen geheugen. Alleen A meet, dus dat van B blijft leeg."));
  GA_SERIAL.println(F("Jij: druk op sensor 1 en laat weer los wanneer het gevraagd wordt."));
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Meting"));
  GA_SERIAL.println(F("4 = Afmelden"));
}

// Eén keer op de sensor drukken en weer loslaten. Pas als de waarde minstens 10% van het meetbereik verandert, is er iets gemeten.
bool MeasurePressAndRelease(struct FsrRfp& sensor) {
  const long minimumChange = static_cast<long>(ADC_MAX / 10UL);
  int32_t restValue = 0;

  if (!sensor.RawAnalogRead(sensor.sensorPin[0], restValue)) {
    ToonResultaat(F("Meting zonder druk"), false);
    return false;
  }

  GA_SERIAL.println(F("Druk op sensor 1."));
  int32_t waarde = restValue;
  bool pressed = false;
  unsigned long startMS = millis();

  while (!pressed && millis() - startMS < 30000UL) {
    pressed = sensor.RawAnalogRead(sensor.sensorPin[0], waarde) && labs(static_cast<long>(waarde) - static_cast<long>(restValue)) >= minimumChange;
    yield();
  }

  GA_SERIAL.print(F("Waarde: "));
  GA_SERIAL.print(restValue);
  GA_SERIAL.print(F(" -> "));
  GA_SERIAL.println(waarde);
  ToonResultaat(F("Drukken"), pressed);

  if (!pressed) {
    return false;
  }

  GA_SERIAL.println(F("Laat sensor 1 los."));
  const int32_t pressedValue = waarde;
  bool released = false;
  startMS = millis();

  while (!released && millis() - startMS < 30000UL) {
    released = sensor.RawAnalogRead(sensor.sensorPin[0], waarde) && labs(static_cast<long>(waarde) - static_cast<long>(restValue)) < minimumChange;
    yield();
  }

  GA_SERIAL.print(F("Waarde: "));
  GA_SERIAL.print(pressedValue);
  GA_SERIAL.print(F(" -> "));
  GA_SERIAL.println(waarde);
  ToonResultaat(F("Loslaten"), released);
  return released;
}

// Keuze 2: Diagnose() van het component oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  if (sensorFsrRfpSet1 != nullptr) sensorFsrRfpSet1->Diagnose();
  if (tweedeSensorFsrRfpSet1 != nullptr) tweedeSensorFsrRfpSet1->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 3: alleen A meet; daarna de QueueOrStack van A en B vergelijken.
void TestMeasurement() {
  const bool gelukt = MeasurePressAndRelease(*sensorFsrRfpSet1);
  const int8_t statusA = sensorFsrRfpSet1->ReadQueueOrStackStatus(1);
  const int8_t statusB = tweedeSensorFsrRfpSet1->ReadQueueOrStackStatus(1);
  GA_SERIAL.print(F("Status QueueOrStack A, sensor 1 (verwacht 0 of 1): "));
  GA_SERIAL.println(static_cast<int>(statusA));
  GA_SERIAL.print(F("Status QueueOrStack B, sensor 1 (verwacht -1, leeg): "));
  GA_SERIAL.println(static_cast<int>(statusB));
  ToonResultaat(F("RESULTAAT Meting"), gelukt && statusA >= 0 && statusB == -1);
}

// Keuze 4: eerst de sensor, daarna Data, als laatste de Extender.
void TestAfmelden() {
  bool gelukt = true;

  if (tweedeSensorFsrRfpSet1 != nullptr) {
    const bool signedOff = tweedeSensorFsrRfpSet1->afmelden();
    ToonResultaat(F("Object B afmelden"), signedOff);
    gelukt = gelukt && signedOff;

    if (signedOff) {
      // afmelden() heeft de sensor verwijderd.
      tweedeSensorFsrRfpSet1 = nullptr;
    }
  }

  if (sensorFsrRfpSet1 != nullptr) {
    const bool signedOff = sensorFsrRfpSet1->afmelden();
    ToonResultaat(F("Object A afmelden"), signedOff);
    gelukt = gelukt && signedOff;

    if (signedOff) {
      // afmelden() heeft de sensor verwijderd.
      sensorFsrRfpSet1 = nullptr;
    }
  }

  if (Data != nullptr) {
    const bool dataSignedOff = Data->afmelden();
    ToonResultaat(F("Data afmelden"), dataSignedOff);
    gelukt = gelukt && dataSignedOff;

    if (dataSignedOff) {
      // afmelden() heeft Data verwijderd.
      Data = nullptr;
    }
  }

  const bool extenderSignedOff = extenderADS1115.afmelden();
  ToonResultaat(F("ADS1115 afmelden"), extenderSignedOff);

  ToonResultaat(F("RESULTAAT afmelden"), gelukt && extenderSignedOff);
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
  GA_SERIAL.println(F("TEST: Sensor_FsrRfp_Test_EigenBuffers"));

  GA_SERIAL.println(F("=== FsrRfp test eigen buffers per object (T2-9) ==="));
  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_TYPE_DIRECT);
  ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
  if (Data == nullptr) {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
    return;
  }
  // Object A op AIN0 en AIN1, object B op AIN2 en AIN3 van dezelfde ADS1115 (elk claimt alleen zijn eerste 2 ingangen).
  sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp, Data,
      FSR_RFP_ADC_PIN_SENSOR_1_SET_1, FSR_RFP_ADC_PIN_SENSOR_2_SET_1, FSR_RFP_ADC_PIN_SENSOR_3_SET_1, FSR_RFP_ADC_PIN_SENSOR_4_SET_1,
      HardwareResourceToegang::GEDEELD, 1);
  ToonResultaat(F("Object A aanmelden/controleren/inpluggen/activeren"), sensorFsrRfpSet1 != nullptr);
  tweedeSensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp, Data,
      FSR_RFP_ADC_PIN_SENSOR_3_SET_1, FSR_RFP_ADC_PIN_SENSOR_4_SET_1, FSR_RFP_ADC_PIN_SENSOR_1_SET_1, FSR_RFP_ADC_PIN_SENSOR_2_SET_1,
      HardwareResourceToegang::GEDEELD, 1);
  ToonResultaat(F("Object B aanmelden/controleren/inpluggen/activeren"), tweedeSensorFsrRfpSet1 != nullptr);
  if (sensorFsrRfpSet1 == nullptr || tweedeSensorFsrRfpSet1 == nullptr) {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
    return;
  }

  ShowHelp();
}

void loop() {
  if (sensorFsrRfpSet1 != nullptr && tweedeSensorFsrRfpSet1 != nullptr && GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());

    switch (choice) {
      case '1': ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestMeasurement(); break;
      case '4': TestAfmelden(); break;
      default: break;
    }
  }
}
