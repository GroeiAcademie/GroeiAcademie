// ============================================================================
// Extender: CD74HC4067
// ============================================================================
// Test alle fases, de meetcyclus en het kiezen van een kanaal van de CD74HC4067, met een menu.
//
// Aansluiten (HX-178: CD74HC4067-module, UNO R4):
//   SIG -> A0 (EXTENDER_CD74HC4067_1_Z),
//   S3  -> D2 (EXTENDER_CD74HC4067_1_S3),
//   S2  -> D3 (EXTENDER_CD74HC4067_1_S2),
//   S1  -> D4 (EXTENDER_CD74HC4067_1_S1),
//   S0  -> D5 (EXTENDER_CD74HC4067_1_S0),
//   EN  -> D6 (EXTENDER_CD74HC4067_1_EN),
//   VCC -> 5V,
//   GND -> GND,
//
//   C0 tot C15 blijven los.
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigCD74HC4067.h:  #define EXTENDER_CD74HC4067_AANTAL 1
//   src/Configuratie/Extenders/ConfigCD74HC4067.h:  #define EXTENDER_CD74HC4067_1_EN HardwareResourcePin::NP_D6
//   src/Configuratie/Extenders/ConfigCD74HC4067.h:  #define EXTENDER_CD74HC4067_1_S0 HardwareResourcePin::NP_D5
//   src/Configuratie/Extenders/ConfigCD74HC4067.h:  #define EXTENDER_CD74HC4067_1_S1 HardwareResourcePin::NP_D4
//   src/Configuratie/Extenders/ConfigCD74HC4067.h:  #define EXTENDER_CD74HC4067_1_S2 HardwareResourcePin::NP_D3
//   src/Configuratie/Extenders/ConfigCD74HC4067.h:  #define EXTENDER_CD74HC4067_1_S3 HardwareResourcePin::NP_D2
//   src/Configuratie/Extenders/ConfigCD74HC4067.h:  #define EXTENDER_CD74HC4067_1_Z  HardwareResourcePin::NP_A0
//   src/Configuratie/Extenders/ConfigCD74HC4067.h:  #define EXTENDER_CD74HC4067_NATIVE_REFERENTIE_MILLIVOLT 5000   (alleen voor keuze 4)
//   src/Configuratie/UserConfig.h:                  #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_CD74HC4067_AANTAL == 0
  #error Zet EXTENDER_CD74HC4067_AANTAL in src/Configuratie/Extenders/ConfigCD74HC4067.h op minstens 1 voor deze test.
#endif

#if EXTENDER_CD74HC4067_AANTAL == 1
ExtenderCD74HC4067 extender(&Native, GedeeldeBusComponent::ADS_MULTIPLEXER_CD74HC4067, EXTENDER_CD74HC4067_1_S0, EXTENDER_CD74HC4067_1_S1, EXTENDER_CD74HC4067_1_S2, EXTENDER_CD74HC4067_1_S3, EXTENDER_CD74HC4067_1_EN, EXTENDER_CD74HC4067_1_Z);
#else
ExtenderCD74HC4067 extender(&Native, GedeeldeBusComponent::ADS_MULTIPLEXER_CD74HC4067, 0);
#endif

// Een sensor op kanaal Y0, om het kanaal te openen zoals het FrameWork dat doet.
uint8_t channelClaim[1] = { static_cast<uint8_t>(ExtenderCD74HC4067::ExtenderPins::EP_Y0) };
GedeeldeBusNode channelDevice(&extender, { nullptr, 0, channelClaim, 1 }, GedeeldeBusComponent::GC_SENSOR);

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Kanaal kiezen"));
  GA_SERIAL.println(F("4 = Meting"));
  GA_SERIAL.println(F("5 = Afmelden"));
}

// Keuze 4: meten.
void TestMeasurement() {
  // Meetcyclus: starten, klaar, ophalen.
  const int8_t startResult = extender.StartExtenderReadAnalog(static_cast<uint8_t>(ExtenderCD74HC4067::ExtenderPins::EP_Y0), EXTENDER_CD74HC4067_NATIVE_REFERENTIE_MILLIVOLT);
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
  ToonResultaat(F("GetExtenderReadAnalogEffectiefBereikMillivolt"), rangeMillivolt >= EXTENDER_CD74HC4067_NATIVE_REFERENTIE_MILLIVOLT);

  GA_SERIAL.print(F("Y0, ruwe waarde: "));
  GA_SERIAL.println(waarde);
  GA_SERIAL.print(F("Y0, spanning (mV): "));
  GA_SERIAL.println(static_cast<float>(waarde) * rangeMillivolt / static_cast<float>(ADC_MAX));

  // Daarna elke ingang één keer. Een ingang waar niets op aangesloten is, toont een willekeurige spanning.
  bool allChannelsRead = true;

  for (uint8_t channel = 0; channel < 16; channel++) {
    int32_t channelValue = 0;
    const unsigned long channelStartMS = millis();
    const bool channelStarted = extender.StartExtenderReadAnalog(channel, EXTENDER_CD74HC4067_NATIVE_REFERENTIE_MILLIVOLT) == 1;
    while (channelStarted && !extender.IsExtenderReadAnalogReady() && millis() - channelStartMS <= 150UL) { yield(); }

    const bool channelRead = channelStarted && extender.GetExtenderReadAnalogValue(channelValue);
    GA_SERIAL.print(F("Y"));
    GA_SERIAL.print(channel);
    GA_SERIAL.print(F(" (mV): "));
    GA_SERIAL.print(static_cast<float>(channelValue) * extender.GetExtenderReadAnalogEffectiefBereikMillivolt() / static_cast<float>(ADC_MAX));
    GA_SERIAL.println(channelRead ? F(", OK") : F(", FOUT"));

    if (!channelRead) allChannelsRead = false;
  }

  ToonResultaat(F("RESULTAAT Meting"), started && ready && succeeded && rangeMillivolt >= EXTENDER_CD74HC4067_NATIVE_REFERENTIE_MILLIVOLT && allChannelsRead);
}

// Keuze 3: kanaal kiezen.
void TestChannel() {
  extender.disable();
  extender.selectChannel(ExtenderCD74HC4067::ExtenderPins::EP_Y1);
  extender.enable();
  GA_SERIAL.println(F("disable/selectChannel(Y1)/enable: uitgevoerd"));

  const bool opened = extender.SelectAccessForChild(&channelDevice);
  ToonResultaat(F("SelectAccessForChild (Y0)"), opened);

  // S0 tot S3 moeten nu allemaal laag staan: kanaal Y0.
  const bool channelCorrect = digitalRead(NativeArduinoPinVan(extender.np_S0)) == LOW && digitalRead(NativeArduinoPinVan(extender.np_S1)) == LOW && digitalRead(NativeArduinoPinVan(extender.np_S2)) == LOW && digitalRead(NativeArduinoPinVan(extender.np_S3)) == LOW;
  ToonResultaat(F("S0 tot S3 = kanaal Y0"), channelCorrect);
  extender.disable();

  ToonResultaat(F("RESULTAAT kanaal"), opened && channelCorrect);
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

// Keuze 5.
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

  GA_SERIAL.println(F("TEST: Extender_CD74HC4067"));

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

  if (gelukt) {
    extender.disable();
    extender.selectChannel(ExtenderCD74HC4067::ExtenderPins::EP_Y0);
    extender.enable();
    GA_SERIAL.println(F("disable/selectChannel(Y0)/enable: OK"));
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
      case '3': TestChannel(); break;
      case '4': TestMeasurement(); break;
      case '5': TestAfmelden(); break;
      default: break;
    }
  }
}
