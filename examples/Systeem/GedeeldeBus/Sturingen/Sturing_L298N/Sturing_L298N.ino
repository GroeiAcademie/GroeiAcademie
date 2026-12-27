// ============================================================================
// Sturing: L298N
// ============================================================================
// Compileer- en levenscyclustest voor L298N. Geen automatische beweging of schakelactie.
//
// Bij 3,3V-logica op een 5V-bus: controleer een passende I2C-niveauomzetter.
// PCF8574 VCC is de logica-/I2C-voeding; motorvoeding blijft apart.
// PCF8574-uitgangen zijn quasi-bidirectioneel; controleer de elektrische HIGH-marge met de motorbrug.
// PCF8574-uitgangen zijn uitsluitend LOGICA-signalen voor de H-brug, geen motorvoeding.
// DC-motor aan twee H-brug-uitgangen, NOOIT aan de PCF8574 of een GPIO.
// Controleer dat PCF8574-signaal-HIGH de driver-ingangen betrouwbaar activeert.
// Test met vrij draaiende motor en geschikte stroombegrenzing.
//   ENA-jumper niet verwijderen als dit de interne ENA-activering verzorgt;
//   5V-regelaarjumper/logicavoeding uitsluitend volgens de concrete module.
// Deze .ino compileert/maakt componenten aan; motor draait niet automatisch.
//
// Aansluiten (L298N-module, UNO R4):
//   IN1          -> P0 van de PCF8574,
//   IN2          -> P1 van de PCF8574,
//   ENA          -> 5V, met de jumper op de module (altijd aan),
//   OUT1 en OUT2 -> motor 1,
//   12V          -> motorvoeding +,
//   GND          -> GND en motorvoeding -,
//   5V           blijft los.
//
// Aansluiten (PCF8574-module, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   A0, A1 en A2 -> GND (adres 0x20),
//   INT          blijft los,
//   P0           -> IN1 van de L298N,
//   P1           -> IN2 van de L298N.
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
//   src/Configuratie/Sturingen/ConfigL298N.h:    #define STURING_L298N_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>
#if STURING_L298N_AANTAL == 0
  #error Zet STURING_L298N_AANTAL in src/Configuratie/Sturingen/ConfigL298N.h op minstens 1 voor deze test.
#endif
#if EXTENDER_PCF8574_AANTAL == 0
  #error Zet EXTENDER_PCF8574_AANTAL in src/Configuratie/Extenders/ConfigPCF8574.h op minstens 1 voor deze test.
#endif

ExtenderPCF8574* extenderPCF8574 = nullptr;
L298N* l298n = nullptr;
void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Sturing_L298N"));
  extenderPCF8574 = GedeeldeBusNewComponent<ExtenderPCF8574>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, I2C_ADDRESS_EXTENDER_PCF8574_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8574_1_INT);
  if (extenderPCF8574 != nullptr) l298n = GedeeldeBusNewComponent<L298N>(extenderPCF8574, 0, 1);
  bool gelukt = l298n != nullptr;
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}
void loop() {}
