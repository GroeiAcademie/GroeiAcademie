// ============================================================================
// Sturing: SG90
// ============================================================================
// Maakt de servo SG90 aan. De servo beweegt niet.
// Laat de servo vrij bewegen, zonder last. Voed hem nooit met de 5V van het board.
// 205 en 410 in de code zijn PWM-waarden van 0 tot 4095, geen graden.
// Bij een board van 3,3V (ESP32, RP2040, STM32): gebruik een niveauomzetter op SDA en SCL.
//
// Aansluiten (SG90-servo, UNO R4):
//   signaaldraad (oranje, geel of wit) -> PWM 0 van de PCA9685,
//   plusdraad (rood)                   -> V+ van de PCA9685,
//   mindraad (bruin of zwart)          -> GND van de PCA9685.
//
// Aansluiten (PCA9685-module, adres 0x40, UNO R4):
//   VCC            -> 5V,
//   GND            -> GND,
//   SDA            -> SDA,
//   SCL            -> SCL,
//   OE             blijft los,
//   V+             -> servovoeding + (externe voeding van 5V),
//   GND (naast V+) -> servovoeding -,
//   PWM 0          -> signaaldraad van de SG90.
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
//                                                #define EXTENDER_PCA9685_1_PWM_FREQUENTIE 50
//   src/Configuratie/Sturingen/ConfigSG90.h:     #define STURING_SG90_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>
#if STURING_SG90_AANTAL == 0
  #error Zet STURING_SG90_AANTAL in src/Configuratie/Sturingen/ConfigSG90.h op minstens 1 voor deze test.
#endif
#if EXTENDER_PCA9685_AANTAL == 0
  #error Zet EXTENDER_PCA9685_AANTAL in src/Configuratie/Extenders/ConfigPCA9685.h op minstens 1 voor deze test.
#endif

ExtenderPCA9685* extenderPCA9685 = nullptr;
SG90* sg90 = nullptr;
void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Sturing_SG90"));
  extenderPCA9685 = GedeeldeBusNewComponent<ExtenderPCA9685>(&Native, GedeeldeBusComponent::PWM_PCA9685, I2C_ADDRESS_EXTENDER_PCA9685_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL);
  if (extenderPCA9685 != nullptr) sg90 = GedeeldeBusNewComponent<SG90>(extenderPCA9685, 0, 205, 410);
  bool gelukt = sg90 != nullptr;
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}
void loop() {}
