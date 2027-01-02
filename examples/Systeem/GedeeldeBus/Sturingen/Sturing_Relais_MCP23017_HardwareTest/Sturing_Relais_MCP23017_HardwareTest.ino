// ============================================================================
// Sturing: Relais_MCP23017_HardwareTest
// ============================================================================
// Test een relais: aan, uit en de terugmelding via het relaiscontact.
// Gebruik een relaismodule die schakelt bij HIGH. Sluit nooit netspanning aan.
//
// Aansluiten (MCP23017-module, UNO R4):
//   VCC  -> 5V,
//   GND  -> GND,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   RST  -> 5V,
//   ITA  blijft los,
//   ITB  blijft los.
//
//   PA0  -> IN van de relaismodule,
//   PA1  -> NO van het relais.
//
// Aansluiten (1-kanaals relaismodule):
//   IN   -> PA0 van de MCP23017,
//   +    -> 5V,
//   -    -> GND.
//
// Relaiscontact (alleen spanningsvrij, geen netspanning):
//   COM  -> GND,
//   NO   -> PA1 van de MCP23017.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32: SDA=GPIO21, SCL=GPIO22.
//   ESP32-S3 ARDI-32: SDA=GPIO38, SCL=GPIO39; ESP32-S3 DEV: SDA=GPIO8, SCL=GPIO9.
//   RP2040 Cytron Maker UNO: SDA=GPIO20, SCL=GPIO21.
//   STM32 F401RE Nucleo: SDA=PB9, SCL=PB8.
//
// Configuratie:
//   src/Configuratie/Sturingen/ConfigRelais.h:    #define STURING_RELAIS_AANTAL 1
//   src/Configuratie/Extenders/ConfigMCP23017.h:  #define EXTENDER_MCP23017_AANTAL 1
//   src/Configuratie/Extenders/ConfigMCP23017.h:  #define I2C_ADDRESS_EXTENDER_MCP23017_1 0x20
// ============================================================================

#include <GroeiAcademie.h>

#if STURING_RELAIS_AANTAL == 0
  #error Zet STURING_RELAIS_AANTAL in src/Configuratie/Sturingen/ConfigRelais.h op minstens 1 voor deze test.
#endif

#if EXTENDER_MCP23017_AANTAL != 1
  #error Deze test vereist EXTENDER_MCP23017_AANTAL 1 in src/Configuratie/Extenders/ConfigMCP23017.h.
#endif

ExtenderMCP23017* extenderMCP23017 = nullptr;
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
  GA_SERIAL.println(F("HARDWARETEST: Sturing_Relais_MCP23017_HardwareTest. Typ START na controle van bedrading en voeding."));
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

  GA_SERIAL.println(F("TEST: Sturing_Relais_MCP23017_HardwareTest"));
  extenderMCP23017 = GedeeldeBusNewComponent<ExtenderMCP23017>(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23017, I2C_ADDRESS_EXTENDER_MCP23017_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_MCP23017_1_INTA, EXTENDER_MCP23017_1_INTB, EXTENDER_MCP23017_1_RESET);
  if (extenderMCP23017 != nullptr) relais = GedeeldeBusNewComponent<Relais>(extenderMCP23017, 0, HIGH);

  startGelukt = relais != nullptr;
  GA_SERIAL.println(startGelukt ? F("LEVENSCYCLUS: OK") : F("LEVENSCYCLUS: FOUT"));

  if (startGelukt) {
    const bool pinModeOK = extenderMCP23017->SetExtenderPinMode(1, INPUT_PULLUP);
    const bool relayOffOK = relais->setRelayStatusOnOff(false);
    delay(80);
    const bool contactOpen = extenderMCP23017->ReadExtenderPin(1) == HIGH;
    startGelukt = pinModeOK && relayOffOK && contactOpen;   // anders is verder testen niet mogelijk, STOP wel
    GA_SERIAL.println(startGelukt ? F("RUSTSTAND: OK") : F("RUSTSTAND: FOUT (controleer polariteit/bedrading en herstart de Arduino)"));

    GA_SERIAL.print(F("GPA1 RAW (rust): "));
    GA_SERIAL.println(extenderMCP23017->ReadExtenderPin(1));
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
      GA_SERIAL.println(extenderMCP23017->ReadExtenderPin(1) == HIGH ? F("STOP: contact OPEN: PASS") : F("STOP: FAIL (contact niet open of niet te lezen)"));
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
  const uint8_t contact = extenderMCP23017->ReadExtenderPin(1);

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
