// ============================================================================
// Sturing: Relais_PCF8574_HardwareTest
// ============================================================================
// Test een relais: aan, uit en de terugmelding via het relaiscontact.
// Gebruik een relaismodule die schakelt bij HIGH. Sluit nooit netspanning aan.
//
// Aansluiten (PCF8574-module, UNO R4):
//   VCC  -> 5V,
//   GND  -> GND,
//   SDA  -> SDA,
//   SCL  -> SCL,
//   P0   -> IN1 van de relaismodule,
//   P1   -> NO van relais 1.
//
// Aansluiten (2-kanaals relaismodule, LOW-actief):
//   GND  -> GND,
//   IN1  -> P0 van de PCF8574,
//   IN2  blijft los,
//   VCC  -> 5V.
//
// Relaiscontact relais 1 (alleen spanningsvrij, geen netspanning):
//   COM  -> GND,
//   NO   -> P1 van de PCF8574.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32: SDA=GPIO21, SCL=GPIO22.
//   ESP32-S3 ARDI-32: SDA=GPIO38, SCL=GPIO39; ESP32-S3 DEV: SDA=GPIO8, SCL=GPIO9.
//   RP2040 Cytron Maker UNO: SDA=GPIO20, SCL=GPIO21.
//   STM32 F401RE Nucleo: SDA=PB9, SCL=PB8.
//
// Configuratie:
//   src/Configuratie/Sturingen/ConfigRelais.h:   #define STURING_RELAIS_AANTAL 1
//   src/Configuratie/Extenders/ConfigPCF8574.h:  #define EXTENDER_PCF8574_AANTAL 1
//   src/Configuratie/Extenders/ConfigPCF8574.h:  #define I2C_ADDRESS_EXTENDER_PCF8574_1 0x20
// ============================================================================

#include <GroeiAcademie.h>
#if STURING_RELAIS_AANTAL == 0
  #error Zet STURING_RELAIS_AANTAL in src/Configuratie/Sturingen/ConfigRelais.h op minstens 1 voor deze test.
#endif

#if EXTENDER_PCF8574_AANTAL == 0
  #error Zet EXTENDER_PCF8574_AANTAL in src/Configuratie/Extenders/ConfigPCF8574.h op minstens 1 voor deze test.
#endif

ExtenderPCF8574* extenderPCF8574 = nullptr;
Relais* relais = nullptr;

bool testActief = false;
bool startGelukt = false;
bool testGestopt = false;
String invoer;

// INPUT: NO open = HIGH, NO gesloten = LOW.
// Sluit NO op P1 en COM op GND aan. Geen externe spanning op P1.

void toonFunctieResultaat(bool ok) {
  GA_SERIAL.println(ok ? F("OPDRACHT: OK") : F("OPDRACHT: FOUT"));
}

void toonStartInstructies() {
  GA_SERIAL.println(F("HARDWARETEST: Sturing_Relais_PCF8574_HardwareTest. Typ START na controle van bedrading en voeding."));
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

  GA_SERIAL.println(F("TEST: Sturing_Relais_PCF8574_HardwareTest"));
  extenderPCF8574 = GedeeldeBusNewComponent<ExtenderPCF8574>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, I2C_ADDRESS_EXTENDER_PCF8574_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8574_1_INT);
  if (extenderPCF8574 != nullptr) relais = GedeeldeBusNewComponent<Relais>(extenderPCF8574, 0, HIGH);
 
  startGelukt = relais != nullptr;
  GA_SERIAL.println(startGelukt ? F("LEVENSCYCLUS: OK") : F("LEVENSCYCLUS: FOUT"));

  if (startGelukt) {
    const bool pinModeOK = extenderPCF8574->SetExtenderPinMode(1, INPUT);
    const bool relayOffOK = relais->setRelayStatusOnOff(false);
    delay(80);
    const bool contactOpen = extenderPCF8574->ReadExtenderPin(1) == HIGH;
    startGelukt = pinModeOK && relayOffOK && contactOpen;   // anders is verder testen niet mogelijk, STOP wel
    GA_SERIAL.println(startGelukt ? F("RUSTSTAND: OK") : F("RUSTSTAND: FOUT (controleer polariteit/bedrading en herstart de Arduino)"));

    GA_SERIAL.print(F("P1 RAW (rust): "));
    GA_SERIAL.println(extenderPCF8574->ReadExtenderPin(1));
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
      GA_SERIAL.println(extenderPCF8574->ReadExtenderPin(1) == HIGH ? F("STOP: contact OPEN: PASS") : F("STOP: FAIL (contact niet open of niet te lezen)"));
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
  const uint8_t contact = extenderPCF8574->ReadExtenderPin(1);

  // 0xFF: het lezen mislukte. Dat is geen open contact.
  if (contact != LOW && contact != HIGH) {
    GA_SERIAL.println(F("TERUGMELDING: FAIL (contact niet te lezen)"));
    return;
  }

  bool gesloten = contact == LOW;

  GA_SERIAL.print(F("P1 RAW: "));
  GA_SERIAL.println(gesloten ? LOW : HIGH);
  GA_SERIAL.print(F("NO-contact: "));
  GA_SERIAL.println(gesloten ? F("GESLOTEN") : F("OPEN"));
  GA_SERIAL.println(gesloten == aan ? F("TERUGMELDING: PASS") : F("TERUGMELDING: FAIL (controleer polariteit/bedrading)"));
  GA_SERIAL.println(F("LED visueel controleren (geen automatische LED-feedback)."));
}
