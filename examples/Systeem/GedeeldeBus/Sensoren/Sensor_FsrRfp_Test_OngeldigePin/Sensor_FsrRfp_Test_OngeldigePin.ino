// ============================================================================
// Sensor: FsrRfp, test ongeldige pin (T2-2)
// ============================================================================
// Contract: StartExtenderReadAnalog() geeft -2 (niet ondersteund) voor een pin die de ADC niet heeft.
// RawAnalogRead(7) vraagt ingang 7; de ADS1115 heeft alleen AIN0 tot AIN3.
// Verwacht: waarde 0, geen fout voor het runtime-herstel (opeenvolgende fouten blijft 0),
// en de meting op een geldige ingang werkt daarna gewoon.
// Aansluiting gebruikte I2C-parent/Extender: SDA -> board-SDA, SCL -> board-SCL; GND -> board-GND.
// UNO R4 Minima/WiFi: fysieke SDA- en SCL-header (bij R4 Minima ook A4=SDA, A5=SCL); UNO Q: board-SDA/SCL.
// ESP32 D1 UNO R32: SDA=GPIO21, SCL=GPIO22 (bestaand FrameWork-boardprofiel).
// ESP32-S3 ARDI-32: SDA=GPIO38, SCL=GPIO39; DEV: SDA=GPIO8, SCL=GPIO9 (FrameWork-profiel).
// RP2040 Cytron Maker UNO: SDA=GPIO20, SCL=GPIO21 (ook Maker/Grove 6).
// STM32 F401RE Nucleo: SDA=PB9, SCL=PB8 (bestaand FrameWork-boardprofiel).
// Voeding VCC en GND volgens het concrete modulebord; controleer I2C-logicaniveau, pull-ups en eventuele levelshifting.
// Bij een analoge sensor is dit de bus van de ADC-Extender, NIET een I2C-aansluiting op de sensor zelf.
// Sluit de analoge sensoruitgang op het in de code/configuratie gebruikte ADC-kanaal aan.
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
  GA_SERIAL.println(F("Test: ingang 7 bestaat niet en geeft 0. Sensor 1 meet daarna gewoon verder."));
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
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 3: eerst de ongeldige ingang, daarna drukken op sensor 1.
void TestMeasurement() {
  int32_t waarde = 0;
  const bool invalidRead = sensorFsrRfpSet1->RawAnalogRead(7, waarde);
  GA_SERIAL.print(F("Ongeldige ingang 7 (verwacht 0): "));
  GA_SERIAL.println(waarde);
  ToonToestandADS1115();
  bool gelukt = !invalidRead && waarde == 0 && static_cast<int>(extenderADS1115.toestandTijdensRuntime.aantalOpeenvolgendeFouten) == 0;
  ToonResultaat(F("Ongeldige ingang geweigerd, zonder fout"), gelukt);

  if (!MeasurePressAndRelease(*sensorFsrRfpSet1)) gelukt = false;

  ToonToestandADS1115();
  ToonResultaat(F("RESULTAAT Meting"), gelukt);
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
  GA_SERIAL.println(F("TEST: Sensor_FsrRfp_Test_OngeldigePin"));

  GA_SERIAL.println(F("=== FsrRfp test ongeldige pin (T2-2) ==="));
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
