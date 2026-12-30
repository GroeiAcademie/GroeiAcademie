// ============================================================================
// Sensor: FsrRfp, test ophalen na verlies van de ADC (T2-5)
// ============================================================================
// Valt de ADS1115 weg nadat een meting gestart is, dan telt dat als precies één fout.
//
// Aansluiten (FSR402 of RFP602, UNO R4):
//   Sensor 1, ene draad    -> 5V,
//   Sensor 1, andere draad -> A0 van de ADS1115, en via een weerstand van 10 kOhm naar GND,
//   Sensor 2, ene draad    -> 5V,
//   Sensor 2, andere draad -> A1 van de ADS1115, en via een weerstand van 10 kOhm naar GND.
//
// Aansluiten (ADS1115-module, UNO R4):
//   VDD  -> 5V,
//   GND  -> GND,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   ADDR -> GND (adres 0x48),
//   ALRT blijft los,
//   A0   -> sensor 1,
//   A1   -> sensor 2.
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
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS1115_AANTAL == 0
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1: FsrRfp meet via een ADS1115-Extender.
#endif
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
  #error Zet DATA_LAYER_CONFIG op DATA_TYPE_NONE voor deze test.
#endif

ExtenderADS1115 extenderADS1115(
  &Native, GedeeldeBusComponent::ADC_ADS1115,
  I2C_ADDRESS_EXTENDER_ADS1115_1,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL,
  EXTENDER_ADS1115_1_ALERT_RDY,
  HardwareResourceToegang::GEDEELD
);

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
  GA_SERIAL.println(F("Test: de ADS1115 valt weg nadat een meting gestart is. Dat geeft 0 en precies 1 fout."));
  GA_SERIAL.println(F("Jij: maak SDA van de ADS1115 los wanneer het gevraagd wordt en sluit SDA weer aan. De meting loopt tot je een toets drukt."));
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Meting"));
  GA_SERIAL.println(F("4 = Afmelden"));
}

// Keuze 2: Diagnose() van het component oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  if (sensorFsrRfpSet1 != nullptr) sensorFsrRfpSet1->Diagnose();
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

// Keuze 3: een meting starten, de ADS1115 losmaken, het resultaat ophalen en het herstel volgen. Loopt tot de tester een toets indrukt.
void TestMeasurement() {
  bool gelukt = true;
  bool lost = false;
  bool recovered = false;
  GA_SERIAL.println(F("Maak SDA van de ADS1115 los als het gevraagd wordt, tot VERLIES: OK verschijnt. Sluit SDA dan weer aan: er moet HERSTEL: OK verschijnen. Druk een toets om te stoppen."));
  delay(5000);   // tijd om te lezen

  do {
    ToonToestandADS1115();
    const bool gestart = sensorFsrRfpSet1->StartAnalogRead(sensorFsrRfpSet1->sensorPin[0]);
    GA_SERIAL.print(F("Start: "));
    GA_SERIAL.println(gestart ? F("gestart") : F("niet gestart (bezet, uitgeschakeld of fout)"));
    if (!gestart) {
      if (!lost) GA_SERIAL.println(F("SDA was te vroeg los: sluit SDA weer aan en wacht tot het gevraagd wordt."));
      delay(1000);
      continue;
    }

    const int errorsBefore = static_cast<int>(extenderADS1115.toestandTijdensRuntime.aantalOpeenvolgendeFouten);
    if (!lost) GA_SERIAL.println(F("Maak nu SDA van de ADS1115 los (5 s)..."));
    delay(5000);
    const unsigned long begin = millis();
    while (!sensorFsrRfpSet1->IsAnalogReadKlaar() && millis() - begin <= 150UL) { yield(); }
    const int waarde = sensorFsrRfpSet1->GetAnalogRead();
    GA_SERIAL.print(F("GetAnalogRead (0 als de ADS1115 los is): "));
    GA_SERIAL.println(waarde);
    ToonToestandADS1115();
    const int errorsAfter = static_cast<int>(extenderADS1115.toestandTijdensRuntime.aantalOpeenvolgendeFouten);

    if (errorsAfter != 0) {
      const bool lossCorrect = waarde == 0 && errorsAfter == errorsBefore + 1;
      ToonResultaat(F("VERLIES"), lossCorrect);
      if (!lossCorrect) gelukt = false;
      lost = true;
      recovered = false;
    } else if (lost && !recovered) {
      recovered = true;
      GA_SERIAL.println(F("HERSTEL: OK"));
    }

    GA_SERIAL.println();
    delay(1000);
  } while (!StopRequested());

  if (!lost) {
    GA_SERIAL.println(F("RESULTAAT Meting: NIET GETEST, de ADS1115 was nog aangesloten"));
    return;
  }

  ToonResultaat(F("ADS1115 hersteld"), recovered);
  ToonResultaat(F("RESULTAAT Meting"), gelukt && recovered);
}

// Keuze 4: eerst de sensor, daarna Data, als laatste de Extender.
void TestAfmelden() {
  bool gelukt = true;

  if (sensorFsrRfpSet1 != nullptr) {
    const bool signedOff = sensorFsrRfpSet1->afmelden();
    ToonResultaat(F("Sensor afmelden"), signedOff);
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
  GA_SERIAL.println(F("TEST: Sensor_FsrRfp_Test_Timeout_Conversie"));

  GA_SERIAL.println(F("=== FsrRfp test ophalen na verlies van de ADC (T2-5) ==="));
  sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp);
  ToonResultaat(F("Sensor aanmelden/controleren/inpluggen/activeren"), sensorFsrRfpSet1 != nullptr);

  if (sensorFsrRfpSet1 != nullptr) {
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (sensorFsrRfpSet1 != nullptr && GA_SERIAL.available() > 0) {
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
