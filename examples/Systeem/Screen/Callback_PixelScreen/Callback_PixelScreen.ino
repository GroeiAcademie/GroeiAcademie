// ============================================================================
// Callback PixelScreen
// ============================================================================
// Dit example stelt SCREEN_OUTPUT_CONFIG NIET zelf in — dat kan een .ino structureel niet:
// Screen.cpp wordt als apart bestand gecompileerd en ziet een #define hier nooit.
// Zet SCREEN_TYPE_PIXELS daarom in UserConfig.h (kopieer van UserConfig_template.h) of rechtstreeks in SystemConfig.h.
// Onderstaande controle geeft een duidelijke foutmelding als dat nog niet gebeurd is, in plaats van de sketch stil te laten falen.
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
// MOSI, MISO en SCK op andere boards:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
//
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_PIXELS
// ============================================================================

#include <Screen.h>
#include <Configuratie/ExamplesConfig.h>

#if !((SCREEN_OUTPUT_CONFIG) & SCREEN_TYPE_PIXELS)
  #error Stel SCREEN_OUTPUT_CONFIG in UserConfig.h of SystemConfig.h in op (minstens) SCREEN_TYPE_PIXELS.
#else

void MijnPixelScreen(ScreenData screenData, const String& eersteRegel, const String& tweedeRegel, unsigned long delayTime, const String& action, const String& derdeRegel, const String& vierdeRegel, unsigned long delayTussenPaginas) {
  if (screenData == ScreenData::TYPE_NONE) return;

  uint16_t kleur;
  switch (screenData) {
    case ScreenData::TYPE_FATAL:    kleur = PIXEL_SCREEN_KLEUR_FATAL;    break;
    case ScreenData::TYPE_FAULT:    kleur = PIXEL_SCREEN_KLEUR_FAULT;    break; 
    case ScreenData::TYPE_WARNING:  kleur = PIXEL_SCREEN_KLEUR_WARNING;  break;
    case ScreenData::TYPE_INFO:     kleur = PIXEL_SCREEN_KLEUR_INFO;     break;
    case ScreenData::TYPE_CRITICAL: kleur = PIXEL_SCREEN_KLEUR_CRITICAL; break;
    case ScreenData::TYPE_ABORT:    kleur = PIXEL_SCREEN_KLEUR_ABORT;    break;
    case ScreenData::TYPE_PANIC:    kleur = PIXEL_SCREEN_KLEUR_PANIC;    break;
    default:                        kleur = PIXEL_SCREEN_TEXT_COLOR;     break;
  }

  if (eersteRegel != "" || tweedeRegel != "") {
    String eersteRegelLC = eersteRegel; eersteRegelLC.toLowerCase();
    String tweedeRegelLC = tweedeRegel; tweedeRegelLC.toLowerCase();

    Screen->Pixel.display.fillScreen(PIXEL_SCREEN_BACKGROUND_COLOR);
    Screen->Pixel.display.setTextSize(PIXEL_SCREEN_TEXT_SIZE);
    Screen->Pixel.display.setTextColor(kleur, PIXEL_SCREEN_BACKGROUND_COLOR);
    Screen->Pixel.display.setCursor(0, 0); Screen->Pixel.display.print(eersteRegelLC);
    Screen->Pixel.display.setCursor(0, 8 * PIXEL_SCREEN_TEXT_SIZE); Screen->Pixel.display.print(tweedeRegelLC);
  }

  if (delayTime) delay(delayTime);

  if (action != "") {
    String actionLC = action; actionLC.toLowerCase();
    Screen->Pixel.display.print(actionLC);
  }

  if (derdeRegel != "" || vierdeRegel != "") {
    String derdeRegelLC = derdeRegel; derdeRegelLC.toLowerCase();
    String vierdeRegelLC = vierdeRegel; vierdeRegelLC.toLowerCase();

    if (delayTussenPaginas) delay(delayTussenPaginas);
    Screen->Pixel.display.fillScreen(PIXEL_SCREEN_BACKGROUND_COLOR);
    Screen->Pixel.display.setCursor(0, 0); Screen->Pixel.display.print(derdeRegelLC);
    Screen->Pixel.display.setCursor(0, 8 * PIXEL_SCREEN_TEXT_SIZE); Screen->Pixel.display.print(vierdeRegelLC);
  }
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

#if defined(DEBUG)
  while (!GA_SERIAL) { ; }
#else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
#endif

  Screen = GedeeldeBusNewComponent<struct Screen>(SCREEN_TYPE_PIXELS, MijnPixelScreen);
  if (Screen == nullptr) exit(0);
}

void loop() {
  while (true) Screen->Print(ScreenData::TYPE_INFO, "EERSTE REGEL", "TWEEDE REGEL", LEESTIJD_VOORBEELD_MS, " NU", "DERDE REGEL", "VIERDE REGEL", LEESTIJD_VOORBEELD_MS);
}
#endif
