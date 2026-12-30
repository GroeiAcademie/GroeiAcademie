// ============================================================================
// Sturing: L293D
// ============================================================================
// Maakt de L293D en de PCF8574 aan. De motor draait niet.
// Sluit de motor nooit rechtstreeks aan op een Extender of op een pin van het board.
// Laat de motor vrij draaien en maak nooit een draad van de motor los of vast onder spanning.
// Bij een board van 3,3V (ESP32, RP2040, STM32): gebruik een niveauomzetter op SDA en SCL.
//
// Aansluiten (Mini L293D-module, UNO R4):
//   Pinrij:
//     VCC -> 5V,
//     GND -> GND,
//     IN1 -> P0 van de PCF8574,
//     IN2 -> P1 van de PCF8574,
//     IN3 blijft los,
//     IN4 blijft los,
//     EN1 -> jumper laten zitten (motor A altijd aan),
//     EN2 -> jumper laten zitten.
//
//   Groene schroefklemmen:
//     A-  -> - draad van de motor,
//     A+  -> + draad van de motor,
//     B-  blijft los,
//     B+  blijft los,
//     GND -> motorvoeding -,
//     VIN -> motorvoeding +.
//
// Aansluiten (PCF8574-module, UNO R4):
//   VCC   -> 5V,
//   GND   -> GND,
//   SDA   -> SDA,
//   SCL   -> SCL,
//
//   P0    -> IN1 van de L293D,
//   P1    -> IN2 van de L293D,
//   P2 tot P7 blijven los,
//   INT   blijft los,
//
//   A0, A1 en A2 -> GND (adres 0x20).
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
//   src/Configuratie/Sturingen/ConfigL293D.h:    #define STURING_L293D_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>
#if STURING_L293D_AANTAL == 0
  #error Zet STURING_L293D_AANTAL in src/Configuratie/Sturingen/ConfigL293D.h op minstens 1 voor deze test.
#endif
#if EXTENDER_PCF8574_AANTAL == 0
  #error Zet EXTENDER_PCF8574_AANTAL in src/Configuratie/Extenders/ConfigPCF8574.h op minstens 1 voor deze test.
#endif

ExtenderPCF8574* extenderPCF8574 = nullptr;
L293D* l293d = nullptr;

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

#if defined(DEBUG)
  while (!GA_SERIAL) { ; }
#else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
#endif

  GA_SERIAL.println(F("TEST: Sturing_L293D"));
  extenderPCF8574 = GedeeldeBusNewComponent<ExtenderPCF8574>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, I2C_ADDRESS_EXTENDER_PCF8574_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8574_1_INT);
  if (extenderPCF8574 != nullptr) l293d = GedeeldeBusNewComponent<L293D>(extenderPCF8574, 0, 1);
  bool gelukt = l293d != nullptr;
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}

void loop() {}
