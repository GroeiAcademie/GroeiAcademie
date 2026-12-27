// ============================================================================
// Sturing: RGBLED
// ============================================================================
// Compileer- en levenscyclustest voor RGBLED. Geen automatische beweging of schakelactie.
//
// Bij 3,3V-logica op een 5V-bus: controleer een passende I2C-niveauomzetter.
// Per afzonderlijke LED-kleur een passende SERIEWEERSTAND plaatsen.
// Gebruik een module met gemeenschappelijke kathode (commonAnode=false in de code).
// Controleer met R/G/B-commando of de overeenkomstige LED-kleur oplicht.
// Deze .ino controleert alleen componentaanmaak; geen kleurtest.
//
// Aansluiten (RGB-LED-module, gemeenschappelijke kathode, UNO R4):
//   R       -> PWM 0 van de PCA9685,
//   G       -> PWM 1 van de PCA9685,
//   B       -> PWM 2 van de PCA9685,
//   - (min) -> GND.
//
// Aansluiten (PCA9685-module, adres 0x40, UNO R4):
//   VCC   -> 5V,
//   GND   -> GND,
//   SDA   -> SDA,
//   SCL   -> SCL,
//   OE    blijft los,
//   V+    blijft los,
//   PWM 0 -> R van de RGB-LED,
//   PWM 1 -> G van de RGB-LED,
//   PWM 2 -> B van de RGB-LED.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigPCA9685.h:  #define EXTENDER_PCA9685_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_PCA9685_1 0x40
//   src/Configuratie/Sturingen/ConfigRGBLED.h:   #define STURING_RGBLED_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>
#if STURING_RGBLED_AANTAL == 0
  #error Zet STURING_RGBLED_AANTAL in src/Configuratie/Sturingen/ConfigRGBLED.h op minstens 1 voor deze test.
#endif
#if EXTENDER_PCA9685_AANTAL == 0
  #error Zet EXTENDER_PCA9685_AANTAL in src/Configuratie/Extenders/ConfigPCA9685.h op minstens 1 voor deze test.
#endif

ExtenderPCA9685* extenderPCA9685 = nullptr;
RGBLED* rgbled = nullptr;
void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Sturing_RGBLED"));
  extenderPCA9685 = GedeeldeBusNewComponent<ExtenderPCA9685>(&Native, GedeeldeBusComponent::PWM_PCA9685, I2C_ADDRESS_EXTENDER_PCA9685_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL);
  if (extenderPCA9685 != nullptr) rgbled = GedeeldeBusNewComponent<RGBLED>(extenderPCA9685, 0, 1, 2);
  bool gelukt = rgbled != nullptr;
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}
void loop() {}
