// ============================================================================
// ExtenderSC16IS752 I2C: Test ExtenderPins Toegelaten
// ============================================================================
// Test alle ExtenderPins die deze extender momenteel aanbiedt.
// De test gebruikt alleen aanmelden() en controleren(); er wordt geen hardware ingeplugd of geactiveerd.
//
// Aansluiten (WCMCU-752-module, I2C, UNO R4), niet nodig voor deze test, mag aangesloten blijven:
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
//   GP7 tot GP0 blijven los.
//
// SDA en SCL op andere boards:
//   UNO R4 Minima/WiFi: fysieke SDA- en SCL-header (bij R4 Minima ook A4=SDA, A5=SCL); UNO Q: board-SDA/SCL.
//   ESP32 D1 UNO R32: SDA=GPIO21, SCL=GPIO22.
//   ESP32-S3 ARDI-32: SDA=GPIO38, SCL=GPIO39; DEV: SDA=GPIO8, SCL=GPIO9.
//   RP2040 Cytron Maker UNO: SDA=GPIO20, SCL=GPIO21 (ook Maker/Grove 6).
//   STM32 F401RE Nucleo: SDA=PB9, SCL=PB8.
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigSC16IS752I2C.h:  #define EXTENDER_SC16IS752_I2C_AANTAL 1
//                                                     #define I2C_ADDRESS_EXTENDER_SC16IS752_I2C_1 0x48
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_SC16IS752_I2C_AANTAL == 0
  #error Zet EXTENDER_SC16IS752_I2C_AANTAL in src/Configuratie/Extenders/ConfigSC16IS752I2C.h op minstens 1 voor deze test.
#endif

#if EXTENDER_SC16IS752_I2C_AANTAL == 1
ExtenderSC16IS752I2C extender(&Native, GedeeldeBusComponent::UART_SC16IS752, I2C_ADDRESS_EXTENDER_SC16IS752_I2C_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_SC16IS752_I2C_1_IRQ, EXTENDER_SC16IS752_I2C_1_RESET);
#else
ExtenderSC16IS752I2C extender(&Native, GedeeldeBusComponent::UART_SC16IS752, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
#endif

uint8_t ExtenderPins[] = {
  static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_CHANNEL_A),
  static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_CHANNEL_B),
  static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO0),
  static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO1),
  static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO2),
  static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO3),
  static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO4),
  static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO5),
  static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO6),
  static_cast<uint8_t>(ExtenderSC16IS752I2C::ExtenderPins::EP_GPIO7)
};

GedeeldeBusNode SensorTest(&extender, { nullptr, 0, ExtenderPins, sizeof(ExtenderPins) / sizeof(ExtenderPins[0]) }, GedeeldeBusComponent::GC_SENSOR, HardwareResourceToegang::GEDEELD);

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

#if defined(DEBUG)
  while (!GA_SERIAL) { ; }
#else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
#endif

  GA_SERIAL.println(F("TEST: Extender_SC16IS752_I2C_Test_ExtenderPins_Toegelaten"));
  GA_SERIAL.println(F("=== ExtenderSC16IS752I2C ExtenderPins Toegelaten ==="));

  bool gelukt = extender.aanmelden();
  if (gelukt) gelukt = extender.controleren();
  GA_SERIAL.print(F("Extender aanmelden/controleren: "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));

  if (gelukt) {
    gelukt = SensorTest.aanmelden();
    GA_SERIAL.print(F("Sensor aanmelden: "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
  }

  if (gelukt) {
    gelukt = SensorTest.controleren();
    GA_SERIAL.print(F("Alle ExtenderPins toegelaten: "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&SensorTest);
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}

void loop() {
}
