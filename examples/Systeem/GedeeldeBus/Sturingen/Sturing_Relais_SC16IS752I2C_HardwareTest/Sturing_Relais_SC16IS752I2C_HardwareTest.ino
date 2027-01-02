// ============================================================================
// Sturing: Relais_SC16IS752I2C_HardwareTest
// ============================================================================
// Test een relais: aan, uit en de terugmelding via het relaiscontact.
// Gebruik een relaismodule die schakelt bij HIGH. Sluit nooit netspanning aan.
//
// Aansluiten (WCMCU-752-module ~ SC16IS752, I2C, UNO R4):
//   VCC      -> 5V,
//   GND      -> GND,
//   RESET    blijft los,
//   A0/CS    -> 5V,
//   A1/SI    -> 5V (A0 en A1 op 5V: adres 0x48),
//   NC/SO    blijft los,
//   IRQ      blijft los,
//   I2C/SPI  -> 5V (I2C),
//   SCL/SCLK -> SCL,
//   SDA/VSS  -> SDA,
//
//   TXA      blijft los,
//   RXA      blijft los,
//   RTSA     blijft los,
//   CTSA     blijft los,
//   TXB      blijft los,
//   RXB      blijft los,
//   RTSB     blijft los,
//   CTSB     blijft los,
//
//   GP7 tot GP2 blijven los,
//   GP1      -> NO van het relais, en via een weerstand van 10 kOhm naar 5V,
//   GP0      -> IN van de relaismodule.
//
// Aansluiten (1-kanaals relaismodule):
//   IN   -> GP0 van de WCMCU-752-module,
//   +    -> 5V,
//   -    -> GND.
//
// Relaiscontact (alleen spanningsvrij, geen netspanning):
//   COM  -> GND,
//   NO   -> GP1 van de WCMCU-752-module.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32: SDA=GPIO21, SCL=GPIO22.
//   ESP32-S3 ARDI-32: SDA=GPIO38, SCL=GPIO39; ESP32-S3 DEV: SDA=GPIO8, SCL=GPIO9.
//   RP2040 Cytron Maker UNO: SDA=GPIO20, SCL=GPIO21.
//   STM32 F401RE Nucleo: SDA=PB9, SCL=PB8.
//
// Configuratie:
//   src/Configuratie/Sturingen/ConfigRelais.h:        #define STURING_RELAIS_AANTAL 1
//   src/Configuratie/Extenders/ConfigSC16IS752I2C.h:  #define EXTENDER_SC16IS752_I2C_AANTAL 1
//   src/Configuratie/Extenders/ConfigSC16IS752I2C.h:  #define I2C_ADDRESS_EXTENDER_SC16IS752_I2C_1 0x48
// ============================================================================

#include <GroeiAcademie.h>

#if STURING_RELAIS_AANTAL == 0
  #error Zet STURING_RELAIS_AANTAL in src/Configuratie/Sturingen/ConfigRelais.h op minstens 1 voor deze test.
#endif

#if EXTENDER_SC16IS752_I2C_AANTAL != 1
  #error Deze test vereist EXTENDER_SC16IS752_I2C_AANTAL 1 in src/Configuratie/Extenders/ConfigSC16IS752I2C.h.
#endif

ExtenderSC16IS752I2C* extenderSC16IS752I2C = nullptr;
Relais* relais = nullptr;

bool testActief = false;
bool startGelukt = false;
bool testGestopt = false;
String invoer;

// INPUT: NO open = HIGH (door de weerstand van 10 kOhm), NO gesloten = LOW.
// De SC16IS752 heeft geen eigen pull-up: zonder die weerstand klopt de terugmelding niet.

void toonFunctieResultaat(bool ok) {
  GA_SERIAL.println(ok ? F("OPDRACHT: OK") : F("OPDRACHT: FOUT"));
}

void toonStartInstructies() {
  GA_SERIAL.println(F("HARDWARETEST: Sturing_Relais_SC16IS752I2C_HardwareTest. Druk START + Enter na controle van bedrading en voeding."));
  GA_SERIAL.println(F("Druk 1 + Enter voor relais AAN, 0 + Enter voor relais UIT."));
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

  GA_SERIAL.println(F("TEST: Sturing_Relais_SC16IS752I2C_HardwareTest"));
  extenderSC16IS752I2C = GedeeldeBusNewComponent<ExtenderSC16IS752I2C>(&Native, GedeeldeBusComponent::UART_SC16IS752, I2C_ADDRESS_EXTENDER_SC16IS752_I2C_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_SC16IS752_I2C_1_IRQ, EXTENDER_SC16IS752_I2C_1_RESET);
  if (extenderSC16IS752I2C != nullptr) relais = GedeeldeBusNewComponent<Relais>(extenderSC16IS752I2C, static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO0), HIGH);

  startGelukt = relais != nullptr;
  GA_SERIAL.println(startGelukt ? F("LEVENSCYCLUS: OK") : F("LEVENSCYCLUS: FOUT"));

  if (startGelukt) {
    const bool pinModeOK = extenderSC16IS752I2C->SetExtenderPinMode(static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO1), INPUT);
    const bool relayOffOK = relais->setRelayStatusOnOff(false);
    delay(80);
    const bool contactOpen = extenderSC16IS752I2C->ReadExtenderPin(static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO1)) == HIGH;
    startGelukt = pinModeOK && relayOffOK && contactOpen;   // anders is verder testen niet mogelijk, STOP wel
    GA_SERIAL.println(startGelukt ? F("RUSTSTAND: OK") : F("RUSTSTAND: FOUT (controleer polariteit/bedrading en herstart de Arduino)"));

    GA_SERIAL.print(F("GP1 RAW (rust): "));
    GA_SERIAL.println(extenderSC16IS752I2C->ReadExtenderPin(static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO1)));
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
      GA_SERIAL.println(extenderSC16IS752I2C->ReadExtenderPin(static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO1)) == HIGH ? F("STOP: contact OPEN: PASS") : F("STOP: FAIL (contact niet open of niet te lezen)"));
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
  const uint8_t contact = extenderSC16IS752I2C->ReadExtenderPin(static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO1));

  // 0xFF: het lezen mislukte. Dat is geen open contact.
  if (contact != LOW && contact != HIGH) {
    GA_SERIAL.println(F("TERUGMELDING: FAIL (contact niet te lezen)"));
    return;
  }

  bool gesloten = contact == LOW;

  GA_SERIAL.print(F("GP1 RAW: "));
  GA_SERIAL.println(gesloten ? LOW : HIGH);
  GA_SERIAL.print(F("NO-contact: "));
  GA_SERIAL.println(gesloten ? F("GESLOTEN") : F("OPEN"));
  GA_SERIAL.println(gesloten == aan ? F("TERUGMELDING: PASS") : F("TERUGMELDING: FAIL (controleer polariteit/bedrading)"));
  GA_SERIAL.println(F("LED visueel controleren (geen automatische LED-feedback)."));
}
