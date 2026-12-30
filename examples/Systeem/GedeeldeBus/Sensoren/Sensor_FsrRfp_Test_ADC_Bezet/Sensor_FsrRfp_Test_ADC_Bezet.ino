// ============================================================================
// Sensor: FsrRfp, test ADC bezet (T2-3)
// ============================================================================
// Zolang een andere sensor zijn meting niet ophaalde, is de ADS1115 bezet en geeft een nieuwe meting 0.
// Object A meet op A0 en A1, object B op A2 en A3 van dezelfde ADS1115.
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
//   src/Configuratie/UserConfig.h:               #define DATA_LAYER_CONFIG DATA_TYPE_NONE
//                                                #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
//   src/Configuratie/Sensoren/ConfigFsrRfp.h:    #define FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1 2
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS1115_AANTAL == 0
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1: FsrRfp meet via een ADS1115-Extender.
#endif
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
  #error Zet DATA_LAYER_CONFIG op DATA_TYPE_NONE voor deze test.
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

// Toont de toestand van het runtime-herstel van de ADS1115.
void ToonToestandADS1115() {
  GA_SERIAL.print(F("  ADS1115 actief: "));
  GA_SERIAL.print(extenderADS1115.actief ? F("ja") : F("nee"));
  GA_SERIAL.print(F(", opeenvolgende fouten: "));
  GA_SERIAL.print(static_cast<int>(extenderADS1115.toestandTijdensRuntime.aantalOpeenvolgendeFouten));
  GA_SERIAL.print(F(", foutniveau: "));
  GA_SERIAL.println(static_cast<int>(extenderADS1115.toestandTijdensRuntime.huidigFoutniveau));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("Test: object B kan niet meten zolang object A de ADC bezet houdt. Daarna meet B weer."));
  GA_SERIAL.println(F("Jij: niets doen, alleen het resultaat bekijken. De meting loopt tot je een toets drukt."));
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Meting"));
  GA_SERIAL.println(F("4 = Afmelden"));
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

// Heeft de tester een toets ingedrukt? Het regeleinde van de Serial Monitor telt niet mee.
bool StopRequested() {
  while (GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());
    if (choice != '\r' && choice != '\n') return true;
  }

  return false;
}

// Keuze 3: B meten terwijl A bezig is, daarna B alleen. Loopt tot de tester een toets indrukt.
void TestMeasurement() {
  bool gelukt = true;
  GA_SERIAL.println(F("Meten... Druk een toets om te stoppen."));

  do {
    const bool started = sensorFsrRfpSet1->StartAnalogRead(sensorFsrRfpSet1->sensorPin[0]);
    GA_SERIAL.print(F("A start (verwacht 1): "));
    GA_SERIAL.println(started ? 1 : 0);

    unsigned long begin = millis();
    int32_t waardeB = 0;
    const bool busyRead = tweedeSensorFsrRfpSet1->RawAnalogRead(tweedeSensorFsrRfpSet1->sensorPin[0], waardeB);
    GA_SERIAL.print(F("B terwijl A bezet is (verwacht 0, ongeveer 150 ms): "));
    GA_SERIAL.print(waardeB);
    GA_SERIAL.print(F(" na "));
    GA_SERIAL.print(millis() - begin);
    GA_SERIAL.println(F(" ms"));
    ToonToestandADS1115();
    if (!started || busyRead || waardeB != 0 || static_cast<int>(extenderADS1115.toestandTijdensRuntime.aantalOpeenvolgendeFouten) != 0) gelukt = false;

    begin = millis();
    while (!sensorFsrRfpSet1->IsAnalogReadKlaar() && millis() - begin <= 150UL) { yield(); }
    GA_SERIAL.print(F("A haalt op (verwacht een meting): "));
    GA_SERIAL.println(sensorFsrRfpSet1->GetAnalogRead());

    begin = millis();
    int32_t waardeBNaA = 0;
    const bool freeRead = tweedeSensorFsrRfpSet1->RawAnalogRead(tweedeSensorFsrRfpSet1->sensorPin[0], waardeBNaA);
    GA_SERIAL.print(F("B na A (verwacht een meting, ongeveer 10 ms): "));
    GA_SERIAL.print(waardeBNaA);
    GA_SERIAL.print(F(" na "));
    GA_SERIAL.print(millis() - begin);
    GA_SERIAL.println(F(" ms"));
    ToonToestandADS1115();
    if (!freeRead) gelukt = false;

    GA_SERIAL.println();
    delay(1000);
  } while (!StopRequested());

  ToonResultaat(F("RESULTAAT Meting"), gelukt);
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
  GA_SERIAL.println(F("TEST: Sensor_FsrRfp_Test_ADC_Bezet"));

  GA_SERIAL.println(F("=== FsrRfp test ADC bezet (T2-3) ==="));
  // Object A op AIN0 en AIN1, object B op AIN2 en AIN3 van dezelfde ADS1115 (elk claimt alleen zijn eerste 2 ingangen).
  sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp,
      FSR_RFP_ADC_PIN_SENSOR_1_SET_1, FSR_RFP_ADC_PIN_SENSOR_2_SET_1, FSR_RFP_ADC_PIN_SENSOR_3_SET_1, FSR_RFP_ADC_PIN_SENSOR_4_SET_1,
      HardwareResourceToegang::GEDEELD, 1);
  ToonResultaat(F("Object A aanmelden/controleren/inpluggen/activeren"), sensorFsrRfpSet1 != nullptr);
  tweedeSensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp,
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
