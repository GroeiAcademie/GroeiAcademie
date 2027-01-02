// ============================================================================
// Sturing: Relais_MCP23S17_HardwareTest
// ============================================================================
// Test een relais: aan, uit en de terugmelding via het relaiscontact.
// Gebruik een relaismodule die schakelt bij HIGH. Sluit nooit netspanning aan.
//
// Aansluiten (1-kanaals relaismodule, actief hoog):
//   IN -> GPA0 van de MCP23S17,
//   +  -> 5V,
//   -  -> GND.
//
// Relaiscontact (alleen spanningsvrij, geen netspanning):
//   COM -> GND,
//   NO  -> GPA1 van de MCP23S17.
//
// Aansluiten (MCP23S17-module, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   CS           -> D10 (EXTENDER_MCP23S17_1_CS_PIN),
//   SCK          -> D13,
//   SI           -> D11 (MOSI),
//   SO           -> D12 (MISO),
//   A0, A1 en A2 -> GND,
//   RESET        -> 5V (altijd hoog),
//   INTA         blijft los,
//   INTB         blijft los,
//   GPA0         -> IN van de relaismodule,
//   GPA1         -> NO van het relais.
//
// MOSI, MISO en SCK op andere boards:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigMCP23S17.h:  #define EXTENDER_MCP23S17_AANTAL 1
//                                                 #define EXTENDER_MCP23S17_1_CS_PIN HardwareResourcePin::NP_D10
//   src/Configuratie/Sturingen/ConfigRelais.h:    #define STURING_RELAIS_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>

#if STURING_RELAIS_AANTAL == 0
  #error Zet STURING_RELAIS_AANTAL in src/Configuratie/Sturingen/ConfigRelais.h op minstens 1 voor deze test.
#endif

#if EXTENDER_MCP23S17_AANTAL != 1
  #error Deze test vereist EXTENDER_MCP23S17_AANTAL 1 in src/Configuratie/Extenders/ConfigMCP23S17.h.
#endif

ExtenderMCP23S17* extenderMCP23S17 = nullptr;
Relais* relais = nullptr;

bool testActief = false;
bool startGelukt = false;
bool testGestopt = false;
String invoer;

// INPUT_PULLUP: NO open = HIGH, NO gesloten = LOW.
// Sluit NO op GPA1 en COM op GND aan. Geen externe spanning op GPA1.

void toonFunctieResultaat(bool ok) {
  GA_SERIAL.println(ok ? F("OPDRACHT: OK") : F("OPDRACHT: FOUT"));
}

void toonStartInstructies() {
  GA_SERIAL.println(F("HARDWARETEST: Sturing_Relais_MCP23S17_HardwareTest. Typ START na controle van bedrading en voeding."));
  GA_SERIAL.println(F("Typ 1 + Enter voor relais AAN, 0 + Enter voor relais UIT."));
  GA_SERIAL.println(F("STOP schakelt het relais UIT; herstart de Arduino voor een nieuwe test."));
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif

  GA_SERIAL.println(F("TEST: Sturing_Relais_MCP23S17_HardwareTest"));
  extenderMCP23S17 = GedeeldeBusNewComponent<ExtenderMCP23S17>(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23S17, EXTENDER_MCP23S17_1_CS_PIN, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI);
  if (extenderMCP23S17 != nullptr) relais = GedeeldeBusNewComponent<Relais>(extenderMCP23S17, 0, HIGH);

  startGelukt = relais != nullptr;
  GA_SERIAL.println(startGelukt ? F("LEVENSCYCLUS: OK") : F("LEVENSCYCLUS: FOUT"));

  if (startGelukt) {
    const bool pinModeOK = extenderMCP23S17->SetExtenderPinMode(1, INPUT_PULLUP);
    const bool relayOffOK = relais->setRelayStatusOnOff(false);
    delay(80);
    const bool contactOpen = extenderMCP23S17->ReadExtenderPin(1) == HIGH;
    startGelukt = pinModeOK && relayOffOK && contactOpen;   // anders is verder testen niet mogelijk, STOP wel
    GA_SERIAL.println(startGelukt ? F("RUSTSTAND: OK") : F("RUSTSTAND: FOUT (controleer polariteit/bedrading en herstart de Arduino)"));

    GA_SERIAL.print(F("GPA1 RAW (rust): "));
    GA_SERIAL.println(extenderMCP23S17->ReadExtenderPin(1));
  }
  toonStartInstructies();
}

void loop() {
  if (!GA_SERIAL.available()) return;

  invoer = GA_SERIAL.readStringUntil('\n');
  invoer.trim();
  invoer.toUpperCase();

  if (invoer == "STOP") {
    if (relais != nullptr) {
      relais->StopSturing();
      delay(80);
      GA_SERIAL.println(extenderMCP23S17->ReadExtenderPin(1) == HIGH ? F("STOP: contact OPEN: PASS") : F("STOP: FAIL (contact niet open of niet te lezen)"));
    }

    testActief = false;
    testGestopt = true;
    GA_SERIAL.println(F("STOP: Herstart de Arduino om opnieuw te testen."));
    return;
  }

  if (testGestopt) {
    GA_SERIAL.println(F("Test gestopt: herstart de Arduino."));
    return;
  }

  if (!startGelukt) {
    GA_SERIAL.println(F("FOUT: levenscyclus."));
    return;
  }

  if (invoer == "START") {
    if (!testActief) {
      testActief = true;
      GA_SERIAL.println(F("START: bevestigd."));
    }

    return;
  }

  if (!testActief) {
    GA_SERIAL.println(F("Eerst START invoeren."));
    return;
  }

  if (invoer != "1" && invoer != "0") {
    GA_SERIAL.println(F("Gebruik 1 (AAN) of 0 (UIT)."));
    return;
  }

  bool aan = invoer == "1";
  bool gelukt = relais->setRelayStatusOnOff(aan);

  if (!gelukt) {
    toonFunctieResultaat(false);
    return;
  }

  delay(80);
  const uint8_t contact = extenderMCP23S17->ReadExtenderPin(1);

  // 0xFF: het lezen mislukte. Dat is geen open contact.
  if (contact != LOW && contact != HIGH) {
    GA_SERIAL.println(F("TERUGMELDING: FAIL (contact niet te lezen)"));
    return;
  }

  bool gesloten = contact == LOW;

  GA_SERIAL.print(F("GPA1 RAW: "));
  GA_SERIAL.println(gesloten ? LOW : HIGH);
  GA_SERIAL.print(F("NO-contact: "));
  GA_SERIAL.println(gesloten ? F("GESLOTEN") : F("OPEN"));
  GA_SERIAL.println(gesloten == aan ? F("TERUGMELDING: PASS") : F("TERUGMELDING: FAIL (controleer polariteit/bedrading)"));
  GA_SERIAL.println(F("LED visueel controleren (geen automatische LED-feedback)."));
}
