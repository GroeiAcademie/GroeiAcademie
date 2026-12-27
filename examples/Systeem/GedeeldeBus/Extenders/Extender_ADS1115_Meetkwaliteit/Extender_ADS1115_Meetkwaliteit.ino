// ============================================================================
// Extender: ADS1115 meetkwaliteit
// ============================================================================
// Meet 10 s lang de vier ingangen van de ADS1115-Extender en toont per kanaal
// gemiddelde, standaardafwijking, minimum en maximum.
// Druk onmiddellijk op de aangesloten FsrRfp-sensoren.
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
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
//   src/Configuratie/UserConfig.h:               #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS1115_AANTAL == 0
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1: FsrRfp meet via een ADS1115-Extender.
#endif

ExtenderADS1115 extenderADS1115(
  &Native, GedeeldeBusComponent::ADC_ADS1115,
  I2C_ADDRESS_EXTENDER_ADS1115_1,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL,
  EXTENDER_ADS1115_1_ALERT_RDY,
  HardwareResourceToegang::GEDEELD
);

#define STIMULUS_AANTAL_KANALEN 4

const uint8_t sensorPin[STIMULUS_AANTAL_KANALEN] = {
  FSR_RFP_ADC_PIN_SENSOR_1_SET_1,
  FSR_RFP_ADC_PIN_SENSOR_2_SET_1,
  FSR_RFP_ADC_PIN_SENSOR_3_SET_1,
  FSR_RFP_ADC_PIN_SENSOR_4_SET_1
};

bool ads1115Aanwezig = false;

struct KanaalStats {
  long n = 0;
  double som = 0;
  double somKwadraat = 0;
  int minWaarde = 32767;
  int maxWaarde = -32768;
};

KanaalStats stats[STIMULUS_AANTAL_KANALEN];

void voegMetingToe(uint8_t kanaal, int waarde) {
  KanaalStats &s = stats[kanaal];
  s.n++;
  s.som += waarde;
  s.somKwadraat += (double)waarde * waarde;
  if (waarde < s.minWaarde) s.minWaarde = waarde;
  if (waarde > s.maxWaarde) s.maxWaarde = waarde;
}

void printStats() {
  for (uint8_t k = 0; k < STIMULUS_AANTAL_KANALEN; k++) {
    KanaalStats &s = stats[k];
    if (s.n == 0) continue;
    double gemiddelde = s.som / s.n;
    double variantie = (s.somKwadraat / s.n) - (gemiddelde * gemiddelde);
    double stdev = sqrt(variantie > 0 ? variantie : 0.0);
    GA_SERIAL.print(F("Kanaal ")); GA_SERIAL.print(k);
    GA_SERIAL.print(F(": n=")); GA_SERIAL.print(s.n);
    GA_SERIAL.print(F(" gemiddelde=")); GA_SERIAL.print(gemiddelde, 2);
    GA_SERIAL.print(F(" stdev=")); GA_SERIAL.print(stdev, 3);
    GA_SERIAL.print(F(" min=")); GA_SERIAL.print(s.minWaarde);
    GA_SERIAL.print(F(" max=")); GA_SERIAL.println(s.maxWaarde);
  }
}

const unsigned long VALIDATIE_DUUR_MS = 10000UL;
const unsigned long SAMPLE_INTERVAL_MS = 20UL;
unsigned long tStart = 0;
unsigned long laatsteSample = 0;

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("Test: hoe stabiel de ADS1115 meet. Per ingang zie je gemiddelde, standaardafwijking, minimum en maximum."));
  GA_SERIAL.println(F("Jij: druk op sensor 1 en laat weer los wanneer het gevraagd wordt. Druk daarna 10 seconden op de aangesloten sensoren."));
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Meting"));
  GA_SERIAL.println(F("4 = Afmelden"));
}

// Eén keer op de sensor drukken en weer loslaten. Pas als de waarde minstens 10% van het meetbereik verandert, is er iets gemeten.
bool MeasurePressAndRelease() {
  const long minimumChange = 32767L / 10L;
  const int restValue = extenderADS1115.readADC(sensorPin[0]);

  GA_SERIAL.println(F("Druk op sensor 1."));
  int waarde = restValue;
  bool pressed = false;
  unsigned long startMS = millis();

  while (!pressed && millis() - startMS < 30000UL) {
    waarde = extenderADS1115.readADC(sensorPin[0]);
    pressed = labs(static_cast<long>(waarde) - static_cast<long>(restValue)) >= minimumChange;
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
  const int pressedValue = waarde;
  bool released = false;
  startMS = millis();

  while (!released && millis() - startMS < 30000UL) {
    waarde = extenderADS1115.readADC(sensorPin[0]);
    released = labs(static_cast<long>(waarde) - static_cast<long>(restValue)) < minimumChange;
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
  extenderADS1115.Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 3: eerst drukken op sensor 1, daarna 10 seconden alle ingangen meten.
void TestMeasurement() {
  const bool gelukt = MeasurePressAndRelease();

  if (!gelukt) {
    ToonResultaat(F("RESULTAAT Meting"), false);
    return;
  }

  // Een nieuwe meting begint zonder de waarden van de vorige.
  for (uint8_t k = 0; k < STIMULUS_AANTAL_KANALEN; k++) stats[k] = KanaalStats();

  GA_SERIAL.println(F("Druk nu 10 seconden op de aangesloten sensoren."));
  tStart = millis();
  laatsteSample = tStart;

  while (millis() - tStart < VALIDATIE_DUUR_MS) {
    const unsigned long nu = millis();

    if (nu - laatsteSample >= SAMPLE_INTERVAL_MS) {
      laatsteSample = nu;
      for (uint8_t k = 0; k < STIMULUS_AANTAL_KANALEN; k++) {
        voegMetingToe(k, extenderADS1115.readADC(sensorPin[k]));
      }
    }

    yield();
  }

  GA_SERIAL.println(F("--- Resultaat ---"));
  printStats();
  ToonResultaat(F("RESULTAAT Meting"), gelukt);
}

// Keuze 4.
void TestAfmelden() {
  bool gelukt = true;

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
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Extender_ADS1115_Meetkwaliteit"));

  ads1115Aanwezig = extenderADS1115.aanmelden()
    && extenderADS1115.controleren()
    && extenderADS1115.inpluggen()
    && extenderADS1115.activeren();

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extenderADS1115);

  if (!ads1115Aanwezig) {
    GA_SERIAL.println(F("ADS1115 niet bereikbaar."));
    while (true) { ; }
  }

  extenderADS1115.setGain(ADS1X15_GAIN_6144MV);
  GA_SERIAL.println(F("=== Validatie: ExtenderADS1115 ==="));
  ShowHelp();
}

void loop() {
  if (extenderADS1115.aangemeld && extenderADS1115.ingeplugd && GA_SERIAL.available() > 0) {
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
