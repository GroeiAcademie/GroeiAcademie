// ============================================================================
// N8: PixelScreen timing meten
// ============================================================================
// Doel:
// 1. Pixel.Clear() afzonderlijk meten.
// 2. Pixel.Print() afzonderlijk meten, zonder Clear().
// 3. Volledige Screen->Print() meten.
//
// Gebaseerd op de publieke Screen/Pixel-interface en de bestaande
// Default_PixelScreen-example van GROEI ACADEMIE FrameWork.
// Wijzigt geen librarycode.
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
  #error Stel SCREEN_OUTPUT_CONFIG in UserConfig.h of SystemConfig.h in op minstens SCREEN_TYPE_PIXELS.
#else

static const uint16_t AANTAL_METINGEN = 20;

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  const unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: N8_PixelScreen_Meten"));

  Screen = GedeeldeBusNewComponent<struct Screen>(SCREEN_TYPE_PIXELS);
  if (Screen == nullptr) {
    GA_SERIAL.println(F("FOUT: PixelScreen kon niet worden aangemaakt."));
    while (true) { ; }
  }

  GA_SERIAL.println(F("N8 PIXELSCREEN TIMING"));
  GA_SERIAL.println(F("---------------------"));
  GA_SERIAL.print(F("Aantal metingen per test: "));
  GA_SERIAL.println(AANTAL_METINGEN);

  // Eerst eenmaal tekenen zodat initialisatiekosten niet in de timing zitten.
  Screen->Print("N8 warming-up", "even geduld");
  delay(250);

  unsigned long totaalClear = 0;
  unsigned long langsteClear = 0;

  for (uint16_t teller = 0; teller < AANTAL_METINGEN; teller++) {
    const unsigned long startUS = micros();
    Screen->Pixel.Clear();
    const unsigned long duurUS = micros() - startUS;

    totaalClear += duurUS;
    if (duurUS > langsteClear) langsteClear = duurUS;
  }

  unsigned long totaalTekst = 0;
  unsigned long langsteTekst = 0;

  for (uint16_t teller = 0; teller < AANTAL_METINGEN; teller++) {
    Screen->Pixel.SetCursor(0, 0);

    const unsigned long startUS = micros();
    Screen->Pixel.Print("ABCDEFGHIJKLMNOPQRST");
    const unsigned long duurUS = micros() - startUS;

    totaalTekst += duurUS;
    if (duurUS > langsteTekst) langsteTekst = duurUS;
  }

  unsigned long totaalVolledig = 0;
  unsigned long langsteVolledig = 0;

  for (uint16_t teller = 0; teller < AANTAL_METINGEN; teller++) {
    const unsigned long startUS = micros();
    Screen->Print("ABCDEFGHIJKLMNOPQRST", "ABCDEFGHIJKLMNOPQRST");
    const unsigned long duurUS = micros() - startUS;

    totaalVolledig += duurUS;
    if (duurUS > langsteVolledig) langsteVolledig = duurUS;
  }

  GA_SERIAL.println(F("RESULTATEN"));
  GA_SERIAL.println(F("----------"));
  GA_SERIAL.print(F("Pixel.Clear gemiddeld_us="));
  GA_SERIAL.println(totaalClear / AANTAL_METINGEN);
  GA_SERIAL.print(F("Pixel.Clear langste_us="));
  GA_SERIAL.println(langsteClear);
  GA_SERIAL.print(F("Pixel.Print 20 tekens gemiddeld_us="));
  GA_SERIAL.println(totaalTekst / AANTAL_METINGEN);
  GA_SERIAL.print(F("Pixel.Print 20 tekens langste_us="));
  GA_SERIAL.println(langsteTekst);
  GA_SERIAL.print(F("Screen->Print 2x20 gemiddeld_us="));
  GA_SERIAL.println(totaalVolledig / AANTAL_METINGEN);
  GA_SERIAL.print(F("Screen->Print 2x20 langste_us="));
  GA_SERIAL.println(langsteVolledig);

  GA_SERIAL.println(F("KLAAR"));
}

void loop() {
}

#endif
