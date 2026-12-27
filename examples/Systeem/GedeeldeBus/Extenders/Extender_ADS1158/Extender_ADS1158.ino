// ============================================================================
// Extender: ADS1158
// ============================================================================
// Test alle fases, de meetcyclus en de digitale pinnen van de ADS1158, met een menu.
// Let op: de digitale kant van de ADS1158 werkt op 3,3V. Gebruik bij een board van 5V een niveauomzetter op CS, SCLK, DIN en DOUT.
// De test van de digitale pinnen (keuze 3) zet elke pin even laag en hoog: sluit daar niets op aan.
// ============================================================================
// Aansluiten (ADS1158-module, UNO R4):
//   AVDD   -> 5V,
//   DVDD   -> 3,3V,
//   GND    -> GND,
//   CS     -> D7 (EXTENDER_ADS1158_1_CS_PIN),
//   SCLK   -> D13 (SCK),
//   DIN    -> D11 (MOSI),
//   DOUT   -> D12 (MISO),
//   VREFP  -> 5V,
//   VREFN  -> GND,
//   AINCOM -> GND,
//   START  -> GND (altijd laag),
//   RESET  -> 3,3V (altijd hoog),
//   PWDN   -> 3,3V (altijd hoog),
//   AIN0   -> 3,3V (te meten spanning),
//   GPIO0  blijft los.
//
// MOSI, MISO en SCK op andere boards:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigADS1158.h:  #define EXTENDER_ADS1158_REFERENTIE_MILLIVOLT 5000
//                                                #define EXTENDER_ADS1158_AANTAL 1
//                                                #define EXTENDER_ADS1158_1_CS_PIN HardwareResourcePin::NP_D7
//   src/Configuratie/UserConfig.h:               #define GEDEELDE_BUS_MIXED_PINS 1
//                                                #define DEBUG   (alleen voor de keuze Diagnose)
//   GEDEELDE_BUS_MIXED_PINS is alleen nodig voor de test van de digitale pinnen.
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS1158_AANTAL == 0
  #error Zet EXTENDER_ADS1158_AANTAL in src/Configuratie/Extenders/ConfigADS1158.h op minstens 1 voor deze test.
#endif

#if EXTENDER_ADS1158_AANTAL == 1
ExtenderADS1158 extender(&Native, GedeeldeBusComponent::ADC_ADS1158, EXTENDER_ADS1158_1_CS_PIN, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, EXTENDER_ADS1158_1_START, EXTENDER_ADS1158_1_RESET, EXTENDER_ADS1158_1_PWDN);
#else
ExtenderADS1158 extender(&Native, GedeeldeBusComponent::ADC_ADS1158, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, 0);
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
  GA_SERIAL.println(F("3 = Digitale pinnen schrijven en lezen"));
  GA_SERIAL.println(F("4 = Meting"));
  GA_SERIAL.println(F("5 = Afmelden"));
}

// Keuze 4: meten.
void TestMeasurement() {
  // Meetcyclus: starten, klaar, ophalen.
  const int8_t startResult = extender.StartExtenderReadAnalog(static_cast<uint8_t>(ExtenderADS1158::ExtenderPins::EP_AIN0), EXTENDER_ADS1158_REFERENTIE_MILLIVOLT);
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
  ToonResultaat(F("GetExtenderReadAnalogEffectiefBereikMillivolt"), rangeMillivolt >= EXTENDER_ADS1158_REFERENTIE_MILLIVOLT);

  GA_SERIAL.print(F("AIN0, ruwe waarde: "));
  GA_SERIAL.println(waarde);
  GA_SERIAL.print(F("AIN0, spanning (mV): "));
  GA_SERIAL.println(static_cast<float>(waarde) * rangeMillivolt / static_cast<float>(ADC_MAX));

  // Daarna elke ingang één keer. Een ingang waar niets op aangesloten is, toont een willekeurige spanning.
  bool allChannelsRead = true;

  for (uint8_t channel = 0; channel < 16; channel++) {
    int32_t channelValue = 0;
    extender.laatsteMeetwaarde = 0;
    const unsigned long channelStartMS = millis();
    const bool channelStarted = extender.StartExtenderReadAnalog(channel, EXTENDER_ADS1158_REFERENTIE_MILLIVOLT) == 1;
    while (channelStarted && !extender.IsExtenderReadAnalogReady() && millis() - channelStartMS <= 150UL) { yield(); }

    // Een licht negatieve meting (ingang op GND) geeft geen waarde, maar bewijst wel dat het kanaal werkt.
    const bool channelRead = channelStarted && (extender.GetExtenderReadAnalogValue(channelValue) || extender.laatsteMeetwaarde < 0);
    GA_SERIAL.print(F("AIN"));
    GA_SERIAL.print(channel);
    GA_SERIAL.print(F(" (mV): "));
    GA_SERIAL.print(static_cast<float>(channelValue) * extender.GetExtenderReadAnalogEffectiefBereikMillivolt() / static_cast<float>(ADC_MAX));
    GA_SERIAL.println(channelRead ? F(", OK") : F(", FOUT"));

    if (!channelRead) allChannelsRead = false;
  }

  ToonResultaat(F("RESULTAAT Meting"), started && ready && succeeded && rangeMillivolt >= EXTENDER_ADS1158_REFERENTIE_MILLIVOLT && allChannelsRead);
}

// Keuze 3: digitale pinnen.
void TestPins() {
#if GEDEELDE_BUS_EXTENDER_GPIO_ACTIEF
  const uint8_t pin = static_cast<uint8_t>(ExtenderADS1158::ExtenderPins::EP_GPIO0);

  const bool outputSet = extender.SetExtenderPinMode(pin, OUTPUT);
  ToonResultaat(F("SetExtenderPinMode OUTPUT"), outputSet);

  const bool lowWritten = extender.WriteExtenderPin(pin, LOW);
  ToonResultaat(F("WriteExtenderPin LOW"), lowWritten);

  const bool lowRead = extender.ReadExtenderPin(pin) == LOW;
  ToonResultaat(F("ReadExtenderPin = LOW"), lowRead);

  const bool highWritten = extender.WriteExtenderPin(pin, HIGH);
  ToonResultaat(F("WriteExtenderPin HIGH"), highWritten);

  const bool highRead = extender.ReadExtenderPin(pin) == HIGH;
  ToonResultaat(F("ReadExtenderPin = HIGH"), highRead);

  // Weer als ingang achterlaten.
  const bool inputSet = extender.SetExtenderPinMode(pin, INPUT);
  ToonResultaat(F("SetExtenderPinMode INPUT"), inputSet);

  // Daarna elke pin: laag en hoog zetten, teruglezen en weer als ingang achterlaten.
  bool allPinsCorrect = true;

  for (uint8_t index = 0; index < 8; index++) {
    const uint8_t testPin = pin + index;
    const bool pinOutput = extender.SetExtenderPinMode(testPin, OUTPUT);
    const bool pinLow = extender.WriteExtenderPin(testPin, LOW) && extender.ReadExtenderPin(testPin) == LOW;
    const bool pinHigh = extender.WriteExtenderPin(testPin, HIGH) && extender.ReadExtenderPin(testPin) == HIGH;
    const bool pinInput = extender.SetExtenderPinMode(testPin, INPUT);
    const bool pinCorrect = pinOutput && pinLow && pinHigh && pinInput;
    GA_SERIAL.print(F("GPIO"));
    GA_SERIAL.print(index);
    GA_SERIAL.println(pinCorrect ? F(": OK") : F(": FOUT"));

    if (!pinCorrect) allPinsCorrect = false;
  }

  ToonResultaat(F("RESULTAAT pinnen"), outputSet && lowWritten && lowRead && highWritten && highRead && inputSet && allPinsCorrect);
#else
  GA_SERIAL.println(F("Pinnen: niet ingesteld, zet GEDEELDE_BUS_MIXED_PINS op 1 in src/Configuratie/UserConfig.h"));
#endif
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

  GA_SERIAL.println(F("TEST: Extender_ADS1158"));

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
      case '3': TestPins(); break;
      case '4': TestMeasurement(); break;
      case '5': TestAfmelden(); break;
      default: break;
    }
  }
}
