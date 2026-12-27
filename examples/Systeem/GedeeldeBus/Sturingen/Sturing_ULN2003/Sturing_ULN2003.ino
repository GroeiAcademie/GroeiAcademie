// ============================================================================
// Sturing: ULN2003
// ============================================================================
// Compileer- en levenscyclustest voor ULN2003. Geen automatische beweging of schakelactie.
// Alternatieve GPIO-parents: PCF8575, MCP23017 (I2C) en MCP23S17 (SPI); dit voorbeeld gebruikt PCF8574.
//
// Arduino-, Extender- en ULN2003-GND gemeenschappelijk; geen motorstroom via GPIO.
// Zorg dat de motor mechanisch vrij kan draaien; markeer de motoras.
// Elke fysieke test pas starten met 1 + Enter; STOP voorkomt nieuwe stappen.
// Verwacht 1 stap, 4 stappen, achteruit en pauzeren/hervatten.
// Deze .ino doet enkel componentaanmaak: geen motorbeweging.
//
// Aansluiten (ULN2003-module, UNO R4):
//   IN1          -> P0 van de PCF8574,
//   IN2          -> P1 van de PCF8574,
//   IN3          -> P2 van de PCF8574,
//   IN4          -> P3 van de PCF8574,
//   +            -> + van een externe voeding van 5V,
//   -            -> - van de externe voeding, en GND,
//   motorstekker -> 28BYJ-48-stappenmotor.
//
// Aansluiten (PCF8574-module, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   A0, A1 en A2 -> GND (adres 0x20),
//   INT          blijft los,
//   P0           -> IN1 van de ULN2003,
//   P1           -> IN2 van de ULN2003,
//   P2           -> IN3 van de ULN2003,
//   P3           -> IN4 van de ULN2003.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigPCF8574.h:  #define EXTENDER_PCF8574_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_PCF8574_1 0x20
//   src/Configuratie/Sturingen/ConfigULN2003.h:  #define STURING_ULN2003_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>
#if STURING_ULN2003_AANTAL == 0
  #error Zet STURING_ULN2003_AANTAL in src/Configuratie/Sturingen/ConfigULN2003.h op minstens 1 voor deze test.
#endif
#if EXTENDER_PCF8574_AANTAL == 0
  #error Zet EXTENDER_PCF8574_AANTAL in src/Configuratie/Extenders/ConfigPCF8574.h op minstens 1 voor deze test.
#endif

ExtenderPCF8574* extenderPCF8574 = nullptr;
ULN2003* uln2003 = nullptr;
void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Sturing_ULN2003"));
  extenderPCF8574 = GedeeldeBusNewComponent<ExtenderPCF8574>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, I2C_ADDRESS_EXTENDER_PCF8574_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8574_1_INT);
  if (extenderPCF8574 != nullptr) uln2003 = GedeeldeBusNewComponent<ULN2003>(extenderPCF8574, 0, 1, 2, 3);
  bool gelukt = uln2003 != nullptr;
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}
void loop() {}
