// ============================================================================
// Foutinjectie: UART_LegeBuffer
// ============================================================================
// Negatieve UART-contracttest: geen RX-data op SC16IS752-channel A.
// Verwacht: .available()==0, .read()==-1; eerst bridge fysiek aansluiten.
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
//   RXA      blijft los (dat is de test: er mag niets binnenkomen),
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
#if EXTENDER_SC16IS752_I2C_AANTAL != 1
#error Vereist EXTENDER_SC16IS752_I2C_AANTAL=1 in src/Configuratie/Extenders/ConfigSC16IS752I2C.h voor deze test.
#endif

ExtenderSC16IS752I2C extender(&Native, GedeeldeBusComponent::UART_SC16IS752, I2C_ADDRESS_EXTENDER_SC16IS752_I2C_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_SC16IS752_I2C_1_IRQ, EXTENDER_SC16IS752_I2C_1_RESET);

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

#if defined(DEBUG)
  while (!GA_SERIAL) { ; }
#else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
#endif

  GA_SERIAL.println(F("TEST: Hardwaretest_Foutinjectie_UART_LegeBuffer"));
  bool gelukt = extender.aanmelden();
  if (gelukt) gelukt = extender.controleren();
  if (gelukt) gelukt = extender.inpluggen();
  if (gelukt) gelukt = extender.activeren();
  if (!gelukt) { GA_SERIAL.println(F("RESULTAAT: FOUT (bridge)")); return; }
  const bool leeg = extender.StreamChannelA().available() == 0 && extender.StreamChannelA().read() == -1;
  GA_SERIAL.println(leeg ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}

void loop() {}
