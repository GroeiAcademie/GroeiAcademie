// ============================================================================
// Extender: SC16IS752 SPI
// ============================================================================
// Driver-/lifecycletest voor ExtenderSC16IS752SPI.
// Test: aanmelden() -> controleren() -> inpluggen() -> activeren() en daarna minimaal één echte driverfunctie.
//
// Aansluiten (WCMCU-752-module, SPI, UNO R4):
//   VCC      -> 5V,
//   GND      -> GND,
//   RESET    blijft los,
//   A0/CS    -> D10 (EXTENDER_SC16IS752_SPI_1_CS_PIN),
//   A1/SI    -> D11 (MOSI),
//   NC/SO    -> D12 (MISO),
//   IRQ      blijft los,
//   I2C/SPI  -> GND (SPI),
//   SCL/SCLK -> D13 (SCK),
//   SDA/VSS  -> GND,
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
// MOSI, MISO en SCK op andere boards:
//   UNO R4 Minima/WiFi: MOSI=D11 (COPI), MISO=D12 (CIPO), SCK=D13.
//   ESP32 D1 UNO R32: MOSI=GPIO23, MISO=GPIO19, SCK=GPIO18.
//   ESP32-S3 ARDI-32/DEV: MOSI=GPIO11, MISO=GPIO13, SCK=GPIO12.
//   RP2040 Cytron Maker UNO: MOSI=GPIO11, MISO=GPIO12, SCK=GPIO10.
//   STM32 F401RE Nucleo: MOSI=PA7, MISO=PA6, SCK=PA5.
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigSC16IS752SPI.h:  #define EXTENDER_SC16IS752_SPI_AANTAL 1
//   src/Configuratie/Extenders/ConfigSC16IS752SPI.h:  #define EXTENDER_SC16IS752_SPI_1_CS_PIN HardwareResourcePin::NP_D10
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_SC16IS752_SPI_AANTAL == 0
  #error Zet EXTENDER_SC16IS752_SPI_AANTAL in src/Configuratie/Extenders/ConfigSC16IS752SPI.h op minstens 1 voor deze test.
#endif

#if EXTENDER_SC16IS752_SPI_AANTAL == 1
ExtenderSC16IS752SPI extender(&Native, GedeeldeBusComponent::UART_SC16IS752, EXTENDER_SC16IS752_SPI_1_CS_PIN, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, EXTENDER_SC16IS752_SPI_1_IRQ, EXTENDER_SC16IS752_SPI_1_RESET);
#else
ExtenderSC16IS752SPI extender(&Native, GedeeldeBusComponent::UART_SC16IS752, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, 0);
#endif

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

#if defined(DEBUG)
  while (!GA_SERIAL) { ; }
#else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
#endif

  GA_SERIAL.println(F("TEST: Extender_SC16IS752_SPI"));
  GA_SERIAL.println(F("=== ExtenderSC16IS752SPI lifecycle- en drivertest ==="));

  bool gelukt = extender.aanmelden();
  GA_SERIAL.print(F("aanmelden: "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));

  if (gelukt) {
    gelukt = extender.controleren();
    GA_SERIAL.print(F("controleren: "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
  }

  if (gelukt) {
    gelukt = extender.inpluggen();
    GA_SERIAL.print(F("inpluggen: "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
  }

  if (gelukt) {
    gelukt = extender.activeren();
    GA_SERIAL.print(F("activeren: "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
  }

  // Echte driverfunctie: channel A op 9600 baud zetten; schrijft het scratchpad-register van de chip en leest het terug.
  if (gelukt) {
    gelukt = extender.StartExtenderUART(0, 9600);
    GA_SERIAL.print(F("StartExtenderUART(0, 9600): "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}

void loop() {
}