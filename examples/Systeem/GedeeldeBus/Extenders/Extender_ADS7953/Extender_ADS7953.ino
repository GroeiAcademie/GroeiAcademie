// ============================================================================
// Extender: ADS7953
// ============================================================================
// Test alle fases en de meetcyclus van de ADS7953, met een menu.
// ============================================================================
// Aansluiten (ADS7953-module, UNO R4):
//   VA   -> 5V,
//   VBD  -> 5V,
//   GND  -> GND,
//   CS   -> D7 (EXTENDER_ADS7953_1_CS_PIN),
//   SCLK -> D13 (SCK),
//   DIN  -> D11 (MOSI),
//   DOUT -> D12 (MISO),
//   REFP -> externe referentie van 2,5V,
//   REFM -> GND,
//   CH0  -> middelpunt van twee weerstanden van 10 kOhm tussen 3,3V en GND (1,65 V).
//
// MOSI, MISO en SCK op andere boards:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigADS7953.h:  #define EXTENDER_ADS7953_REFERENTIE_MILLIVOLT 2500
//                                                #define EXTENDER_ADS7953_AANTAL 1
//                                                #define EXTENDER_ADS7953_1_CS_PIN HardwareResourcePin::NP_D7
//   src/Configuratie/UserConfig.h:               #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS7953_AANTAL == 0
  #error Zet EXTENDER_ADS7953_AANTAL in src/Configuratie/Extenders/ConfigADS7953.h op minstens 1 voor deze test.
#endif

#if EXTENDER_ADS7953_AANTAL == 1
ExtenderADS7953 extender(&Native, GedeeldeBusComponent::ADC_ADS7953, EXTENDER_ADS7953_1_CS_PIN, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI);
#else
ExtenderADS7953 extender(&Native, GedeeldeBusComponent::ADC_ADS7953, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, 0);
#endif

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Meting"));
  GA_SERIAL.println(F("4 = Afmelden"));
}

// Keuze 3: meten.
void TestMeasurement() {
  // Meetcyclus: starten, klaar, ophalen.
  const int8_t startResult = extender.StartExtenderReadAnalog(static_cast<uint8_t>(ExtenderADS7953::ExtenderPins::EP_CH0), EXTENDER_ADS7953_REFERENTIE_MILLIVOLT);
  const bool started = startResult == 1;
  ToonResultaat(F("StartExtenderReadAnalog"), started);

  bool ready = false;
  bool succeeded = false;
  int32_t waarde = 0;

  if (started) {
    const unsigned long startMS = millis();
    while (!extender.IsExtenderReadAnalogReady() && millis() - startMS <= 150UL) { yield(); }

    ready = extender.IsExtenderReadAnalogReady();
    ToonResultaat(F("IsExtenderReadAnalogReady"), ready);

    // Na een gestarte meting altijd ophalen: dat geeft de ADC weer vrij.
    succeeded = extender.GetExtenderReadAnalogValue(waarde);
    ToonResultaat(F("GetExtenderReadAnalogValue"), succeeded);
  }

  const uint16_t rangeMillivolt = extender.GetExtenderReadAnalogEffectiefBereikMillivolt();
  ToonResultaat(F("GetExtenderReadAnalogEffectiefBereikMillivolt"), rangeMillivolt >= EXTENDER_ADS7953_REFERENTIE_MILLIVOLT);

  GA_SERIAL.print(F("CH0, ruwe waarde: "));
  GA_SERIAL.println(waarde);
  GA_SERIAL.print(F("CH0, spanning (mV): "));
  GA_SERIAL.println(static_cast<float>(waarde) * rangeMillivolt / static_cast<float>(ADC_MAX));

  // Daarna elke ingang één keer. Een ingang waar niets op aangesloten is, toont een willekeurige spanning.
  bool allChannelsRead = true;

  for (uint8_t channel = 0; channel < 16; channel++) {
    int32_t channelValue = 0;
    const unsigned long channelStartMS = millis();
    const bool channelStarted = extender.StartExtenderReadAnalog(channel, EXTENDER_ADS7953_REFERENTIE_MILLIVOLT) == 1;
    while (channelStarted && !extender.IsExtenderReadAnalogReady() && millis() - channelStartMS <= 150UL) { yield(); }

    const bool channelRead = channelStarted && extender.GetExtenderReadAnalogValue(channelValue);
    GA_SERIAL.print(F("CH"));
    GA_SERIAL.print(channel);
    GA_SERIAL.print(F(" (mV): "));
    GA_SERIAL.print(static_cast<float>(channelValue) * extender.GetExtenderReadAnalogEffectiefBereikMillivolt() / static_cast<float>(ADC_MAX));
    GA_SERIAL.println(channelRead ? F(", OK") : F(", FOUT"));

    if (!channelRead) allChannelsRead = false;
  }

  ToonResultaat(F("RESULTAAT Meting"), started && ready && succeeded && rangeMillivolt >= EXTENDER_ADS7953_REFERENTIE_MILLIVOLT && allChannelsRead);
}

// Keuze 2: Diagnose() van het component oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  extender.Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 4.
void TestAfmelden() {
  ToonResultaat(F("RESULTAAT afmelden"), extender.afmelden());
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

  GA_SERIAL.println(F("TEST: Extender_ADS7953"));

  bool gelukt = extender.aanmelden();
  ToonResultaat(F("aanmelden"), gelukt);

  if (gelukt) {
    gelukt = extender.controleren();
    ToonResultaat(F("controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.inpluggen();
    ToonResultaat(F("inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.activeren();
    ToonResultaat(F("activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);
  ToonResultaat(F("RESULTAAT"), gelukt);

  if (gelukt) {
    ShowHelp();
  }
}

void loop() {
  if (extender.aangemeld && extender.ingeplugd && GA_SERIAL.available() > 0) {
    switch (GA_SERIAL.read()) {
      case '1': ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestMeasurement(); break;
      case '4': TestAfmelden(); break;
      default: break;
    }
  }
}
