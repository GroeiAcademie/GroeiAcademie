// ============================================================================
// Extender: MCP23S17
// ============================================================================
// Test alle fases en de digitale pinnen van de MCP23S17, met een menu.
// De test van de digitale pinnen (keuze 3) zet elke pin even laag en hoog: sluit daar niets op aan.
// ============================================================================
// Aansluiten (MCP23S17-module, UNO R4):
//   A2, A1 en A0 -> GND,
//   RESET        -> 5V (altijd hoog),
//   SO           -> D12 (MISO),
//   CS           -> D9 (EXTENDER_MCP23S17_1_CS_PIN),
//   SI           -> D11 (MOSI),
//   SCK          -> D13,
//   GND          -> GND,
//   VCC          -> 5V.
//
//   INTA         blijft los,
//   INTB         blijft los,
//   GPA0         blijft los.
//
// MOSI, MISO en SCK op andere boards:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigMCP23S17.h:  #define EXTENDER_MCP23S17_AANTAL 1
//                                                 #define EXTENDER_MCP23S17_1_CS_PIN HardwareResourcePin::NP_D9
//   src/Configuratie/UserConfig.h:                #define GEDEELDE_BUS_MIXED_PINS 1
//                                                 #define DEBUG   (alleen voor de keuze Diagnose)
//   GEDEELDE_BUS_MIXED_PINS is alleen nodig voor de test van de digitale pinnen.
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_MCP23S17_AANTAL == 0
  #error Zet EXTENDER_MCP23S17_AANTAL in src/Configuratie/Extenders/ConfigMCP23S17.h op minstens 1 voor deze test.
#endif

#if EXTENDER_MCP23S17_AANTAL == 1
ExtenderMCP23S17 extender(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23S17, EXTENDER_MCP23S17_1_CS_PIN, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI);
#else
ExtenderMCP23S17 extender(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23S17, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, 0);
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
  const uint8_t pin = static_cast<uint8_t>(ExtenderMCP23S17::ExtenderPins::EP_GPA0);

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

  for (uint8_t index = 0; index < 16; index++) {
    const uint8_t testPin = pin + index;
    const bool pinOutput = extender.SetExtenderPinMode(testPin, OUTPUT);
    const bool pinLow = extender.WriteExtenderPin(testPin, LOW) && extender.ReadExtenderPin(testPin) == LOW;
    const bool pinHigh = extender.WriteExtenderPin(testPin, HIGH) && extender.ReadExtenderPin(testPin) == HIGH;
    const bool pinInput = extender.SetExtenderPinMode(testPin, INPUT);
    const bool pinCorrect = pinOutput && pinLow && pinHigh && pinInput;
    GA_SERIAL.print(index < 8 ? F("GPA") : F("GPB"));
    GA_SERIAL.print(index % 8);
    GA_SERIAL.println(pinCorrect ? F(": OK") : F(": FOUT"));

    if (!pinCorrect) allPinsCorrect = false;
  }

  ToonResultaat(F("RESULTAAT pinnen"), outputSet && lowWritten && lowRead && highWritten && highRead && inputSet && allPinsCorrect);
#else
  GA_SERIAL.println(F("Pinnen: niet ingesteld, zet GEDEELDE_BUS_MIXED_PINS op 1 in src/Configuratie/UserConfig.h"));
#endif

  // Dezelfde pin via de functies van de library.
  const bool librarySucceeded = extender.pinMode1(0, OUTPUT) && extender.write1(0, LOW);
  const uint8_t waarde = extender.read1(0);
  GA_SERIAL.print(F("pinMode1/write1/read1 P0: "));
  GA_SERIAL.println(waarde);
  ToonResultaat(F("RESULTAAT library"), librarySucceeded && waarde == LOW);
  (void)extender.pinMode1(0, INPUT);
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

  GA_SERIAL.println(F("TEST: Extender_MCP23S17"));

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
    gelukt = extender.pinMode1(0, OUTPUT) && extender.write1(0, LOW);
    ToonResultaat(F("pinMode1/write1 P0"), gelukt);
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
