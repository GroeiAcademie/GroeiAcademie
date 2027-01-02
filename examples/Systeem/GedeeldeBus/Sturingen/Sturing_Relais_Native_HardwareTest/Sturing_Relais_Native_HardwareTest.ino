// ============================================================================
// Sturing: Relais_Native_HardwareTest
// ============================================================================
// Test een relais: aan, uit en de terugmelding via het relaiscontact.
// Gebruik een relaismodule die schakelt bij HIGH. Sluit nooit netspanning aan.
//
// Aansluiten (1-kanaals relaismodule, UNO R4):
//   IN   -> D6,
//   +    -> 5V,
//   -    -> GND.
//
// Relaiscontact (alleen spanningsvrij, geen netspanning):
//   COM  -> GND,
//   NO   -> D2 (INPUT_PULLUP: NO open = HIGH, NO gesloten = LOW).
//
// D6 en D2 op andere boards (boardmapping in src/Configuratie/SystemConfig.h, relais IN / NO):
//   ESP32 D1 UNO R32: GPIO27 / GPIO26.
//   ESP32-S3 ARDI-32: GPIO9 / GPIO1; ESP32-S3 DEV: GPIO3 / GPIO18.
//   RP2040 Cytron Maker UNO: GPIO6 / GPIO2.
//   STM32 F401RE Nucleo: PB10 / PA10.
//
// Configuratie:
//   src/Configuratie/Sturingen/ConfigRelais.h:  #define STURING_RELAIS_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>

#if STURING_RELAIS_AANTAL == 0
  #error Zet STURING_RELAIS_AANTAL in src/Configuratie/Sturingen/ConfigRelais.h op minstens 1 voor deze test.
#endif

Relais* relais = nullptr;

bool testActief = false;
bool startGelukt = false;
bool testGestopt = false;
String invoer;

// INPUT_PULLUP: NO open = HIGH, NO gesloten = LOW.
// Sluit NO op D2 en COM op GND aan. Geen externe spanning op D2.
const uint8_t meetPin = NativeArduinoPinVan(HardwareResourcePin::NP_D2);

void toonFunctieResultaat(bool ok) {
  GA_SERIAL.println(ok ? F("OPDRACHT: OK") : F("OPDRACHT: FOUT"));
}

void toonStartInstructies() {
  GA_SERIAL.println(F("HARDWARETEST: Sturing_Relais_Native_HardwareTest. Typ START na controle van bedrading en voeding."));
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

  GA_SERIAL.println(F("TEST: Sturing_Relais_Native_HardwareTest"));
  relais = GedeeldeBusNewComponent<Relais>(&Native, static_cast<uint8_t>(HardwareResourcePin::NP_D6), HIGH);

  startGelukt = relais != nullptr;
  GA_SERIAL.println(startGelukt ? F("LEVENSCYCLUS: OK") : F("LEVENSCYCLUS: FOUT"));

  pinMode(meetPin, INPUT_PULLUP);

  if (startGelukt) {
    const bool relayOffOK = relais->setRelayStatusOnOff(false);
    delay(80);
    startGelukt = relayOffOK && digitalRead(meetPin) == HIGH;   // anders is verder testen niet mogelijk, STOP wel
    GA_SERIAL.println(startGelukt ? F("RUSTSTAND: OK") : F("RUSTSTAND: FOUT (controleer polariteit/bedrading en herstart de Arduino)"));
  }

  // Toon de fysieke meetpin en het ruwe digitale rustniveau.
  GA_SERIAL.print(F("MEETPIN (Arduino): "));
  GA_SERIAL.println(meetPin);
  GA_SERIAL.print(F("D2 RAW (rust): "));
  GA_SERIAL.println(digitalRead(meetPin));
  toonStartInstructies();
}

void loop() {
  static bool gesloten = digitalRead(meetPin) == LOW;

  if (gesloten != (digitalRead(meetPin) == LOW)) {
    gesloten = !gesloten;
    GA_SERIAL.print(F("D2 RAW (wijziging): "));
    GA_SERIAL.println(digitalRead(meetPin));
  }

  if (!GA_SERIAL.available()) return;

  invoer = GA_SERIAL.readStringUntil('\n');
  invoer.trim();
  invoer.toUpperCase();

  if (invoer == "STOP") {
    if (relais != nullptr) {
      relais->StopSturing();
      delay(80);
      GA_SERIAL.println(digitalRead(meetPin) == HIGH ? F("STOP: contact OPEN: PASS") : F("STOP: FAIL (contact niet open of niet te lezen)"));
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
  gesloten = digitalRead(meetPin) == LOW;

  GA_SERIAL.print(F("D2 RAW: "));
  GA_SERIAL.println(digitalRead(meetPin));
  GA_SERIAL.print(F("NO-contact: "));
  GA_SERIAL.println(gesloten ? F("GESLOTEN") : F("OPEN"));
  GA_SERIAL.println(gesloten == aan ? F("TERUGMELDING: PASS") : F("TERUGMELDING: FAIL (controleer polariteit/bedrading)"));
  GA_SERIAL.println(F("LED visueel controleren (geen automatische LED-feedback)."));
}
