// ============================================================================
// Extender: PCF8574
// ============================================================================
// Test alle fases en de digitale pinnen van de PCF8574, met een menu.
// De test van de digitale pinnen (keuze 3) zet elke pin even laag en hoog: sluit daar niets op aan.
// ============================================================================
// Aansluiten (PCF8574-module, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//
//   P0 tot P7    blijven los,
//   INT          blijft los,
//
//   A0, A1 en A2 -> GND (adres 0x20).
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigPCF8574.h:  #define EXTENDER_PCF8574_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_PCF8574_1 0x20
//   src/Configuratie/UserConfig.h:               #define GEDEELDE_BUS_MIXED_PINS 1
//                                                #define DEBUG   (alleen voor de keuze Diagnose)
//   GEDEELDE_BUS_MIXED_PINS is alleen nodig voor de test van de digitale pinnen.
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_PCF8574_AANTAL == 0
  #error Zet EXTENDER_PCF8574_AANTAL in src/Configuratie/Extenders/ConfigPCF8574.h op minstens 1 voor deze test.
#endif

#if EXTENDER_PCF8574_AANTAL == 1
ExtenderPCF8574 extender(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, I2C_ADDRESS_EXTENDER_PCF8574_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8574_1_INT);
#else
ExtenderPCF8574 extender(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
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
  GA_SERIAL.println(F("4 = Afmelden"));
}

// Keuze 3: digitale pinnen.
void TestPins() {
#if GEDEELDE_BUS_EXTENDER_GPIO_ACTIEF
  const uint8_t pin = static_cast<uint8_t>(ExtenderPCF8574::ExtenderPins::EP_P0);

  const bool available = extender.ComponentBeschikbaarTijdensRuntime();
  ToonResultaat(F("ComponentBeschikbaarTijdensRuntime"), available);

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

  // Zoals een sensor: het resultaat van de toegang doorgeven aan de runtimecontrole.
  const bool accessSucceeded = extender.ResultaatComponentToegangTijdensRuntimeVerwerken(outputSet && lowWritten && highWritten && inputSet);
  ToonResultaat(F("ResultaatComponentToegangTijdensRuntimeVerwerken"), accessSucceeded);

  // Daarna elke pin: laag en hoog zetten, teruglezen en weer als ingang achterlaten.
  bool allPinsCorrect = true;

  for (uint8_t index = 0; index < 8; index++) {
    const uint8_t testPin = pin + index;
    const bool pinOutput = extender.SetExtenderPinMode(testPin, OUTPUT);
    const bool pinLow = extender.WriteExtenderPin(testPin, LOW) && extender.ReadExtenderPin(testPin) == LOW;
    const bool pinHigh = extender.WriteExtenderPin(testPin, HIGH) && extender.ReadExtenderPin(testPin) == HIGH;
    const bool pinInput = extender.SetExtenderPinMode(testPin, INPUT);
    const bool pinCorrect = pinOutput && pinLow && pinHigh && pinInput;
    GA_SERIAL.print(F("P"));
    GA_SERIAL.print(index);
    GA_SERIAL.println(pinCorrect ? F(": OK") : F(": FOUT"));

    if (!pinCorrect) allPinsCorrect = false;
  }

  ToonResultaat(F("RESULTAAT pinnen"), available && accessSucceeded && outputSet && lowWritten && lowRead && highWritten && highRead && inputSet && allPinsCorrect);
#else
  GA_SERIAL.println(F("Pinnen: niet ingesteld, zet GEDEELDE_BUS_MIXED_PINS op 1 in src/Configuratie/UserConfig.h"));
#endif

  // Dezelfde poort via de functies van de library.
  extender.write8(0xFF);
  const uint8_t waarde = extender.read8();
  GA_SERIAL.print(F("write8/read8: 0x"));
  GA_SERIAL.println(waarde, HEX);

  extender.pinMode(ExtenderPCF8574::ExtenderPins::EP_P0, INPUT);
  extender.write(static_cast<uint8_t>(ExtenderPCF8574::ExtenderPins::EP_P0), HIGH);
  const uint8_t pinWaarde = extender.read(static_cast<uint8_t>(ExtenderPCF8574::ExtenderPins::EP_P0));
  GA_SERIAL.print(F("pinMode/write/read P0: "));
  GA_SERIAL.println(pinWaarde);
  ToonResultaat(F("RESULTAAT library"), extender.lastError() == 0 && waarde == 0xFF && pinWaarde == HIGH);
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

  GA_SERIAL.println(F("TEST: Extender_PCF8574"));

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
    extender.write8(0xFF);
    const uint8_t waarde = extender.read8();
    GA_SERIAL.print(F("write8/read8: 0x"));
    GA_SERIAL.println(waarde, HEX);

    extender.pinMode(ExtenderPCF8574::ExtenderPins::EP_P0, INPUT);
    extender.write(static_cast<uint8_t>(ExtenderPCF8574::ExtenderPins::EP_P0), HIGH);
    const uint8_t pinWaarde = extender.read(static_cast<uint8_t>(ExtenderPCF8574::ExtenderPins::EP_P0));
    GA_SERIAL.print(F("pinMode/write/read P0: "));
    GA_SERIAL.println(pinWaarde);

    gelukt = extender.lastError() == 0;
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
      case '4': TestAfmelden(); break;
      default: break;
    }
  }
}
