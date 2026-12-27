// ============================================================================
// Sturing: ISD1820
// ============================================================================
// ISD1820: geluidsfragment (ongeveer 10 s) opnemen en afspelen via twee keer Relais op een MCP23017.
// GPA0 = REC (hoog zolang er opgenomen wordt), GPA1 = P-E / PLAYE (korte puls speelt het fragment volledig af).
// De ISD1820 neemt op met zijn eigen microfoon; er komt geen audiodata naar de Arduino.
// Rechtstreeks aansluiten: de Relais-klasse stuurt GPIO-signalen, er zijn GEEN fysieke relais nodig.
// Controleer de voeding en ingangsniveaus van de echte module; gebruik bij voorkeur 3,3 V
// voor de ISD1820 en MCP23017, en passende I2C-niveauomzetting bij een 5V-controller/bus.
// Geen 5V-signaal op een ISD1820-ingang zetten zolang de modulecompatibiliteit niet vaststaat.
// Deze .ino neemt meteen na initialisatie 5 seconden op en speelt daarna automatisch af.
// RESULTAAT: OK bevestigt de componentaanmaak en de vier schakelopdrachten, NIET de hoorbare opname of weergave.
//
// Bij 3,3V-logica op een 5V-bus: controleer een passende I2C-niveauomzetter.
// Geen fysieke relais: de bestaande Relais-klasse schakelt direct GPIO.
// Bij een 5V-I2C-host en 3,3V-MCP23017 passende niveauomzetting controleren.
// Deze .ino neemt direct na setup 5 s op en geeft PLAYE-puls; luister.
// RESULTAAT: OK bevestigt de fysieke luidsprekerweergave NIET.
//
// Aansluiten (ISD1820-module, UNO R4):
//   VCC        -> 3,3V,
//   GND        -> GND,
//   REC        -> GPA0 van de MCP23017,
//   P-E        -> GPA1 van de MCP23017,
//   P-L        blijft los,
//   FT         blijft los,
//   SP+ en SP- -> luidspreker.
//
// Aansluiten (MCP23017-module, UNO R4):
//   VCC          -> 3,3V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   A0, A1 en A2 -> GND (adres 0x20),
//   RESET        -> 3,3V (altijd hoog),
//   INTA         blijft los,
//   INTB         blijft los,
//   GPA0         -> REC van de ISD1820,
//   GPA1         -> P-E van de ISD1820.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigMCP23017.h:  #define EXTENDER_MCP23017_AANTAL 1
//                                                 #define I2C_ADDRESS_EXTENDER_MCP23017_1 0x20
//   src/Configuratie/Sturingen/ConfigRelais.h:    #define STURING_RELAIS_AANTAL 2
// ============================================================================

#include <GroeiAcademie.h>
#if STURING_RELAIS_AANTAL < 2
  #error Zet STURING_RELAIS_AANTAL in src/Configuratie/Sturingen/ConfigRelais.h op minstens 2 voor deze test (REC en PLAYE).
#endif
#if EXTENDER_MCP23017_AANTAL == 0
  #error Zet EXTENDER_MCP23017_AANTAL in src/Configuratie/Extenders/ConfigMCP23017.h op minstens 1 voor deze test.
#endif

ExtenderMCP23017* extenderMCP23017 = nullptr;
Relais* opnemen = nullptr;     // REC: actief hoog
Relais* afspelen = nullptr;    // PLAYE: actief hoog, puls
void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Sturing_ISD1820"));
  extenderMCP23017 = GedeeldeBusNewComponent<ExtenderMCP23017>(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23017, I2C_ADDRESS_EXTENDER_MCP23017_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_MCP23017_1_INTA, EXTENDER_MCP23017_1_INTB, EXTENDER_MCP23017_1_RESET);
  if (extenderMCP23017 != nullptr) opnemen = GedeeldeBusNewComponent<Relais>(extenderMCP23017, 0, HIGH);
  if (opnemen != nullptr) afspelen = GedeeldeBusNewComponent<Relais>(extenderMCP23017, 1, HIGH);
  bool gelukt = opnemen != nullptr && afspelen != nullptr;
  if (!gelukt) {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
    return;
  }
  GA_SERIAL.println(F("Opnemen: 5 seconden"));
  if (!opnemen->setRelayStatusOnOff(true)) {
    GA_SERIAL.println(F("Opnemen aan: FOUT"));
    gelukt = false;
  }
  delay(5000);
  // Opnemen uit ook na een mislukte start, zodat REC zeker uit gaat.
  if (!opnemen->setRelayStatusOnOff(false)) {
    // REC kan nog aan staan; dan niet afspelen.
    GA_SERIAL.println(F("Opnemen uit: FOUT; afspelen wordt niet gestart"));
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
    return;
  }
  GA_SERIAL.println(F("Afspelen"));
  if (!afspelen->setRelayStatusOnOff(true)) {
    GA_SERIAL.println(F("Afspelen aan: FOUT"));
    gelukt = false;
  }
  delay(100);
  if (!afspelen->setRelayStatusOnOff(false)) {
    GA_SERIAL.println(F("Afspelen uit: FOUT"));
    gelukt = false;
  }
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}
void loop() {}
