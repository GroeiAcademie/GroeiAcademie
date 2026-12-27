// ============================================================================
// Foutinjectie: SS301
// ============================================================================
// Foutinjectie SS301: SerialScreen activeren() mislukt
// Verwachte build: normaal of DEBUG, met REDIRECT_SERIAL_CONNECT_TIMEOUT_MS
// Opstelling: board met native USB (UNO R4, ESP32-S3), LCD aangesloten, HX1838 aangesloten, GEEN verbinding met de computer
// Bewezen = de echte FrameWork-melding "CRITICAL: SS301" verschijnt op het LCD. Geen melding = NIET BEWEZEN.
// Afzonderlijk opstartscenario: de test loopt bij elke reset. Resultaatsoort: HANDMATIG CONTROLEREN (op het LCD).
// Bediening: HX1838, toets 1 = uitleg op het LCD.
// Werkwijze: upload de sketch, trek de USB-kabel uit de pc en voed het board rechtstreeks (USB-lader of eigen voeding); wacht SERIAL_CONNECT_TIMEOUT_MS en lees het LCD. Een reset met de kabel in de pc volstaat niet: de pc houdt de poort open, ook met de Arduino IDE gesloten.
//
// Aansluiten (LCD met I2C-module, adres 0x27, UNO R4):
//   VCC -> 5V,
//   GND -> GND,
//   SDA -> SDA,
//   SCL -> SCL.
//
// Aansluiten (HX1838-module, UNO R4):
//   VCC -> 5V,
//   GND -> GND,
//   OUT -> D8 (HX1838_ONTVANGER_PIN).
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define REDIRECT_SERIAL_CONNECT_TIMEOUT_MS
//                                   #define INPUT_KANAAL_CONFIG INPUT_TYPE_HX1838
//                                   #define HX1838_TOETSENINDELING HX1838_TOETSENINDELING_REMOTE_OK_BOVENAAN_17_TOETSEN   (of HX1838_TOETSENINDELING_REMOTE_OK_ONDERAAN_17_TOETSEN)
//                                   #define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_CHARACTER | SCREEN_TYPE_SERIAL
// ============================================================================

#include <GroeiAcademie.h>

#if !(SCREEN_OUTPUT & SCREEN_TYPE_SERIAL) || !(SCREEN_OUTPUT & SCREEN_TYPE_CHARACTER)
  #error SS301 vereist SCREEN_TYPE_SERIAL en SCREEN_TYPE_CHARACTER in SCREEN_OUTPUT_CONFIG (UserConfig.h).
#endif
#ifndef REDIRECT_SERIAL_CONNECT_TIMEOUT_MS
  #error SS301 vereist REDIRECT_SERIAL_CONNECT_TIMEOUT_MS in UserConfig.h: zonder timeout wacht SerialScreen eindeloos op de Serial Monitor.
#endif
#if !((INPUT_KANAAL_CONFIG) & INPUT_TYPE_HX1838)
  #error SS301 vereist INPUT_TYPE_HX1838 in INPUT_KANAAL_CONFIG: de Serial Monitor is tijdens deze test gesloten.
#endif
#if HX1838_TOETSENINDELING != HX1838_TOETSENINDELING_REMOTE_OK_BOVENAAN_17_TOETSEN && HX1838_TOETSENINDELING != HX1838_TOETSENINDELING_REMOTE_OK_ONDERAAN_17_TOETSEN
  #error SS301 vereist een HX1838-afstandsbediening met 17 toetsen.
#endif

void ToonUitleg() {
  if (Screen != nullptr) Screen->Print(F("SS301: Serial"), F("dicht + reset"), 3000);
}

const MappingTussenToetsaanslagEnUitTeVoerenFunctie mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_1, ToonUitleg}
};

void setup() {
  // Geen wachten op de Serial Monitor: SerialScreen moet zelf na SERIAL_CONNECT_TIMEOUT_MS opgeven.
  Screen = GedeeldeBusNewComponent<struct Screen>();
  if (Screen == nullptr) return;
  delay(5000);   // de melding van het FrameWork op het LCD laten staan voor Input het LCD gebruikt
  Screen->Character.display.clear();                                                          // tijdelijke testregel
  Screen->Character.display.print(Screen->Serial.actief ? F("SERIAL AAN") : F("SERIAL UIT"));  // tijdelijke testregel
  delay(5000);                                                                                // tijdelijke testregel
  Input = GedeeldeBusNewComponent<struct Input>(INPUT_TYPE_HX1838);
}

void loop() {
  if (Input != nullptr) Input->UitVoerenFunctieVolgensMappingMetToetsAanslag(true, mappingTestMenu);
}
