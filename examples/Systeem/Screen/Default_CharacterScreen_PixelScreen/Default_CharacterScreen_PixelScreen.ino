// ============================================================================
// Default CharacterScreen en PixelScreen
// ============================================================================
// Dit example stelt SCREEN_OUTPUT_CONFIG NIET zelf in; dat kan een .ino structureel niet:
// Screen.cpp wordt als apart bestand gecompileerd en ziet een #define hier nooit.
// Zet SCREEN_TYPE_CHARACTER én SCREEN_TYPE_PIXELS daarom in UserConfig.h (kopieer van UserConfig_template.h) of rechtstreeks in SystemConfig.h.
// Onderstaande controle geeft een duidelijke foutmelding als dat nog niet gebeurd is, in plaats van de sketch stil te laten falen.
//
// Aansluiten (LCD met I2C-module, adres 0x27, UNO R4):
//   VCC -> 5V,
//   GND -> GND,
//   SDA -> SDA,
//   SCL -> SCL.
//
// Aansluiten (TFT-scherm via SPI: ST7789 of ST7735S, UNO R4):
//   GND -> GND,
//   VCC -> 3,3V,
//   SCL -> D13 (SCK),
//   SDA -> D11 (MOSI),
//   RST -> D7 (PIXEL_SCREEN_RST),
//   DC  -> D9 (PIXEL_SCREEN_DC),
//   CS  -> D10 (PIXEL_SCREEN_CS).
//   Let op: het scherm werkt op 3,3V. Gebruik bij een board van 5V een niveauomzetter op SCL, SDA, RST, DC en CS.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// MOSI, MISO en SCK op andere boards:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
//
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_CHARACTER | SCREEN_TYPE_PIXELS
// ============================================================================

#include <Screen.h>
#include <Configuratie/ExamplesConfig.h>

#if (((SCREEN_OUTPUT_CONFIG) & (SCREEN_TYPE_CHARACTER | SCREEN_TYPE_PIXELS)) != (SCREEN_TYPE_CHARACTER | SCREEN_TYPE_PIXELS))
  #error Stel SCREEN_OUTPUT_CONFIG in UserConfig.h in met SCREEN_TYPE_CHARACTER en SCREEN_TYPE_PIXELS.
#else

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

#if defined(DEBUG)
  while (!GA_SERIAL) { ; }
#else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
#endif

  Screen = GedeeldeBusNewComponent<struct Screen>(SCREEN_TYPE_CHARACTER | SCREEN_TYPE_PIXELS | SCREEN_TYPE_SERIAL);
  if (Screen == nullptr) exit(0);
}

void loop() {
  while (true) {
    Screen->Print("GROEI ACADEMIE", "TYPE NONE", LEESTIJD_VOORBEELD_MS);
    Screen->Print(ScreenData::TYPE_NONE, "EERSTE REGEL", "TWEEDE REGEL", LEESTIJD_VOORBEELD_MS, " NU", "DERDE REGEL", "VIERDE REGEL", WACHTTIJD_TUSSEN_PAGINAS_MS);
  }
}

#endif