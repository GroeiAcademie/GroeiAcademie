// ============================================================================
// Extender: ADS7828
// ============================================================================
// Test alle fases en de meetcyclus van de ADS7828, met een menu.
// ============================================================================
// Aansluiten (ADS7828-module, UNO R4):
//   VDD      -> 5V,
//   GND      -> GND,
//   SDA      -> SDA,
//   SCL      -> SCL,
//   A0 en A1 -> GND (adres 0x48),
//   REF      blijft los,
//   COM      -> GND,
//   CH0      -> middelpunt van twee weerstanden van 10 kOhm tussen 3,3V en GND (1,65 V).
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigADS7828.h:  #define EXTENDER_ADS7828_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS7828_1 0x48
//   src/Configuratie/UserConfig.h:               #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS7828_AANTAL == 0
  #error Zet EXTENDER_ADS7828_AANTAL in src/Configuratie/Extenders/ConfigADS7828.h op minstens 1 voor deze test.
#endif

#if EXTENDER_ADS7828_AANTAL == 1
ExtenderADS7828 extender(&Native, GedeeldeBusComponent::ADC_ADS7828, I2C_ADDRESS_EXTENDER_ADS7828_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL);
#else
ExtenderADS7828 extender(&Native, GedeeldeBusComponent::ADC_ADS7828, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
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
  const bool available = extender.ComponentBeschikbaarTijdensRuntime();
  ToonResultaat(F("ComponentBeschikbaarTijdensRuntime"), available);

  // Meetcyclus: starten, klaar, ophalen.
  const int8_t startResult = extender.StartExtenderReadAnalog(static_cast<uint8_t>(ExtenderADS7828::ExtenderPins::EP_CH0), 2500);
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

  // Zoals een sensor: het resultaat van de toegang doorgeven aan de runtimecontrole.
  const bool accessSucceeded = extender.ResultaatComponentToegangTijdensRuntimeVerwerken(succeeded);
  ToonResultaat(F("ResultaatComponentToegangTijdensRuntimeVerwerken"), accessSucceeded);

  const uint16_t rangeMillivolt = extender.GetExtenderReadAnalogEffectiefBereikMillivolt();
  ToonResultaat(F("GetExtenderReadAnalogEffectiefBereikMillivolt"), rangeMillivolt >= 2500);

  GA_SERIAL.print(F("CH0, ruwe waarde: "));
  GA_SERIAL.println(waarde);
  GA_SERIAL.print(F("CH0, spanning (mV): "));
  GA_SERIAL.println(static_cast<float>(waarde) * rangeMillivolt / static_cast<float>(ADC_MAX));

  // Daarna elke ingang één keer. Een ingang waar niets op aangesloten is, toont een willekeurige spanning.
  bool allChannelsRead = true;

  for (uint8_t channel = 0; channel < 8; channel++) {
    int32_t channelValue = 0;
    const unsigned long channelStartMS = millis();
    const bool channelStarted = extender.StartExtenderReadAnalog(channel, 2500) == 1;
    while (channelStarted && !extender.IsExtenderReadAnalogReady() && millis() - channelStartMS <= 150UL) { yield(); }

    const bool channelRead = channelStarted && extender.GetExtenderReadAnalogValue(channelValue);
    GA_SERIAL.print(F("CH"));
    GA_SERIAL.print(channel);
    GA_SERIAL.print(F(" (mV): "));
    GA_SERIAL.print(static_cast<float>(channelValue) * extender.GetExtenderReadAnalogEffectiefBereikMillivolt() / static_cast<float>(ADC_MAX));
    GA_SERIAL.println(channelRead ? F(", OK") : F(", FOUT"));

    if (!channelRead) allChannelsRead = false;
  }

  ToonResultaat(F("RESULTAAT Meting"), available && started && ready && succeeded && accessSucceeded && rangeMillivolt >= 2500 && allChannelsRead);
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

  GA_SERIAL.println(F("TEST: Extender_ADS7828"));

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
