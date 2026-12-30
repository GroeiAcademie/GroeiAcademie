// ============================================================================
// Extender: ADS1115
// ============================================================================
// Test alle fases en de meetcyclus van de ADS1115, met een menu.
// ============================================================================
// Aansluiten (ADS1115-module, UNO R4):
//   VDD  -> 5V,
//   GND  -> GND,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   ADDR -> GND (adres 0x48),
//   ALRT blijft los,
//   A0   -> 3,3V (te meten spanning),
//   A1   blijft los,
//   A2   blijft los,
//   A3   blijft los.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
//   src/Configuratie/UserConfig.h:               #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS1115_AANTAL == 0
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1 voor deze test.
#endif

#if EXTENDER_ADS1115_AANTAL == 1
ExtenderADS1115 extender(&Native, GedeeldeBusComponent::ADC_ADS1115, I2C_ADDRESS_EXTENDER_ADS1115_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_ADS1115_1_ALERT_RDY);
#else
ExtenderADS1115 extender(&Native, GedeeldeBusComponent::ADC_ADS1115, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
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
  GA_SERIAL.println(F("3 = I2C herstarten"));
  GA_SERIAL.println(F("4 = Meting"));
  GA_SERIAL.println(F("5 = Afmelden"));
}

// Keuze 4: meten.
void TestMeasurement() {
  const bool available = extender.ComponentBeschikbaarTijdensRuntime();
  ToonResultaat(F("ComponentBeschikbaarTijdensRuntime"), available);

  // Meetcyclus: starten, klaar, ophalen.
  const int8_t startResult = extender.StartExtenderReadAnalog(static_cast<uint8_t>(ExtenderADS1115::ExtenderPins::EP_AIN0), 5000);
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
  ToonResultaat(F("GetExtenderReadAnalogEffectiefBereikMillivolt"), rangeMillivolt >= 5000);

  GA_SERIAL.print(F("AIN0, ruwe waarde: "));
  GA_SERIAL.println(waarde);
  GA_SERIAL.print(F("AIN0, spanning (mV): "));
  GA_SERIAL.println(static_cast<float>(waarde) * rangeMillivolt / static_cast<float>(ADC_MAX));

  // Dezelfde ingang via de functies van de library.
  extender.setGain(ADS1X15_GAIN_6144MV);

  for (uint8_t sensorPin = 0; sensorPin < 4; sensorPin++) {
    const int16_t libraryValue = extender.readADC(sensorPin);
    GA_SERIAL.print(F("readADC AIN"));
    GA_SERIAL.print(sensorPin);
    GA_SERIAL.print(F(": "));
    GA_SERIAL.print(libraryValue);
    GA_SERIAL.print(F(" = "));
    GA_SERIAL.print(extender.toVoltage(libraryValue), 6);
    GA_SERIAL.println(F(" V"));
  }

  extender.requestADC(0);
  const unsigned long requestMS = millis();
  while (!extender.isReady() && millis() - requestMS <= 150UL) { yield(); }
  GA_SERIAL.print(F("requestADC/isReady/getValue AIN0: "));
  GA_SERIAL.println(extender.getValue());

  // Daarna elke ingang één keer. Een ingang waar niets op aangesloten is, toont een willekeurige spanning.
  bool allChannelsRead = true;

  for (uint8_t channel = 0; channel < 4; channel++) {
    int32_t channelValue = 0;
    const unsigned long channelStartMS = millis();
    const bool channelStarted = extender.StartExtenderReadAnalog(channel, 5000) == 1;
    while (channelStarted && !extender.IsExtenderReadAnalogReady() && millis() - channelStartMS <= 150UL) { yield(); }

    const bool channelRead = channelStarted && extender.GetExtenderReadAnalogValue(channelValue);
    GA_SERIAL.print(F("AIN"));
    GA_SERIAL.print(channel);
    GA_SERIAL.print(F(" (mV): "));
    GA_SERIAL.print(static_cast<float>(channelValue) * extender.GetExtenderReadAnalogEffectiefBereikMillivolt() / static_cast<float>(ADC_MAX));
    GA_SERIAL.println(channelRead ? F(", OK") : F(", FOUT"));

    if (!channelRead) allChannelsRead = false;
  }

  ToonResultaat(F("RESULTAAT Meting"), available && started && ready && succeeded && accessSucceeded && rangeMillivolt >= 5000 && allChannelsRead);
}

// Keuze 3: I2C herstarten.
void TestI2Crestart() {
  const bool startedBefore = IsGedeeldeBusGeinitialiseerd(GedeeldeBusType::I2C);
  ToonResultaat(F("I2C is gestart"), startedBefore);

  // Alleen de aanduiding wissen: de bus zelf blijft werken.
  ResettenGedeeldeBus();
  const bool resetCorrect = !IsGedeeldeBusGeinitialiseerd(GedeeldeBusType::I2C);
  ToonResultaat(F("ResettenGedeeldeBus, I2C staat als niet gestart"), resetCorrect);

  InitialiserenGedeeldeBus(GedeeldeBusType::I2C);
  const bool startedAgain = IsGedeeldeBusGeinitialiseerd(GedeeldeBusType::I2C);
  ToonResultaat(F("InitialiserenGedeeldeBus, I2C is opnieuw gestart"), startedAgain);

  // De ADS1115 moet daarna nog antwoorden.
  const bool connected = extender.isConnected();
  ToonResultaat(F("ADS1115 antwoordt"), connected);

  ToonResultaat(F("RESULTAAT I2C herstarten"), startedBefore && resetCorrect && startedAgain && connected);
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

  GA_SERIAL.println(F("TEST: Extender_ADS1115"));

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
    extender.setGain(ADS1X15_GAIN_6144MV);

    for (uint8_t sensorPin = 0; sensorPin < 4; sensorPin++) {
      const int16_t waarde = extender.readADC(sensorPin);
      GA_SERIAL.print(F("readADC AIN"));
      GA_SERIAL.print(sensorPin);
      GA_SERIAL.print(F(": "));
      GA_SERIAL.print(waarde);
      GA_SERIAL.print(F(" = "));
      GA_SERIAL.print(extender.toVoltage(waarde), 6);
      GA_SERIAL.println(F(" V"));
    }

    extender.requestADC(0);
    while (!extender.isReady()) { ; }
    const int16_t waarde = extender.getValue();
    GA_SERIAL.print(F("requestADC/isReady/getValue AIN0: "));
    GA_SERIAL.println(waarde);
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
      case '3': TestI2Crestart(); break;
      case '4': TestMeasurement(); break;
      case '5': TestAfmelden(); break;
      default: break;
    }
  }
}
