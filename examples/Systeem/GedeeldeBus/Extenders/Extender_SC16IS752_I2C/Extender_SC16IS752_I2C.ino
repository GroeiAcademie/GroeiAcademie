// ============================================================================
// Extender: SC16IS752 I2C
// ============================================================================
// Driver-/lifecycletest voor ExtenderSC16IS752I2C.
// Test: aanmelden() -> controleren() -> inpluggen() -> activeren() en daarna minimaal één echte driverfunctie.
//
// Aansluiten (WCMCU-752-module, I2C, UNO R4):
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
//   src/Configuratie/Extenders/ConfigSC16IS752I2C.h:  #define I2C_ADDRESS_EXTENDER_SC16IS752_I2C_1 0x48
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

bool wasActive = true;   // vorige toestand van extender.actief; alleen bij een wissel komt er een regel

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

#if defined(DEBUG)
  while (!GA_SERIAL) { ; }
#else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
#endif

  GA_SERIAL.println(F("TEST: Extender_SC16IS752_I2C"));
  GA_SERIAL.println(F("=== ExtenderSC16IS752I2C lifecycle- en drivertest ==="));

  bool gelukt = extender.aanmelden() && extender.controleren() && extender.inpluggen() && extender.activeren();

  // Echte driverfunctie: channel A op 9600 baud zetten; schrijft het scratchpad-register van de chip en leest het terug.
  if (gelukt) { gelukt = extender.StartExtenderUART(0, 9600); }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));

  if (gelukt) { GA_SERIAL.println(F("Herstel testen: Verbreek de SDA aansluiting.")); }

  wasActive = extender.actief;
}

// Runtime-herstel bij een eigen oproep van de library: zelf ComponentBeschikbaarTijdensRuntime() en
// ResultaatComponentToegangTijdensRuntimeVerwerken() oproepen. Dan herstelt de SC16IS752 vanzelf na een los contact.
void loop() {
  if (extender.actief != wasActive) {
    wasActive = extender.actief;
    GA_SERIAL.println(wasActive ? F("HERSTEL BEVESTIGD.") : F("SC16IS752 uitgeschakeld. Verbind de SDA aansluiting."));
  }

  if (extender.ComponentBeschikbaarTijdensRuntime()) {
    const bool gelukt = extender.StartExtenderUART(0, 9600);
    extender.ResultaatComponentToegangTijdensRuntimeVerwerken(gelukt);
    delay(1000);
  }
}