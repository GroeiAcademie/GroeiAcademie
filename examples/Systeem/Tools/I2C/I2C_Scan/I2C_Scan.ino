// ============================================================================
// Tool: I2C_Scan
// ============================================================================
// Scant de fysieke I2C-bus van adres 0x08 tot en met 0x77.
// Toont alle gevonden adressen en het totaal aantal gevonden devices.
//
// Aansluiten (elke I2C-module die je wilt vinden, UNO R4):
//   VCC -> 5V of 3,3V, zoals de module vraagt,
//   GND -> GND,
//   SDA -> SDA,
//   SCL -> SCL.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie: geen instellingen nodig.
// ============================================================================

#include <GroeiAcademie.h>
#include <I2C_SCANNER.h>

I2C_SCANNER i2cScanner;

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: I2C_Scan"));

  InitialiserenGedeeldeBus(GedeeldeBusType::I2C);
  i2cScanner.begin();

  uint8_t aantal = 0;

  GA_SERIAL.println(F("I2C SCAN"));
  GA_SERIAL.println(F("---------"));

  for (uint8_t adres = 0x08; adres <= 0x77; adres++) {
    if (i2cScanner.ping(adres) > 0) {
      GA_SERIAL.print(F("0x"));
      if (adres < 0x10) GA_SERIAL.print('0');
      GA_SERIAL.println(adres, HEX);
      aantal++;
    }
  }

  GA_SERIAL.print(F("Aantal gevonden: "));
  GA_SERIAL.println(aantal);
}

void loop() {
}
