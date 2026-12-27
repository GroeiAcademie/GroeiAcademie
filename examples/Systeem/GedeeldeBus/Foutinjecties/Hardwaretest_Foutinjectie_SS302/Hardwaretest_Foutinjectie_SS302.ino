// ============================================================================
// Foutinjectie: SS302
// ============================================================================
// Foutinjectie SS302: SerialScreen niet beschikbaar (SIMULATIE)
// Verwachte build: normaal of DEBUG
// Opstelling: LCD aangesloten; de melding verschijnt op het LCD
// Bewezen = de echte FrameWork-melding "_CRITICAL_SS302" verschijnt. Geen melding = NIET BEWEZEN.
// SIMULATIE: de sketch zet Screen->actief tijdelijk op false; een echte weg naar SS302 bestaat bijna niet.
// Bediening: Serial Monitor op SERIAL_BAUDRATE. toets 1 = uitleg, toets 2 = test uitvoeren.
//
// Aansluiten (LCD met I2C-module, adres 0x27, UNO R4):
//   VCC -> 5V,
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
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_CHARACTER | SCREEN_TYPE_SERIAL
// ============================================================================

#include <GroeiAcademie.h>

#if !(SCREEN_OUTPUT & SCREEN_TYPE_CHARACTER)
  #error SS302 vereist SCREEN_TYPE_CHARACTER in SCREEN_OUTPUT_CONFIG (UserConfig.h).
#endif
#if !(SCREEN_OUTPUT & SCREEN_TYPE_SERIAL)
  #error SS302 vereist SCREEN_TYPE_SERIAL in SCREEN_OUTPUT_CONFIG (UserConfig.h).
#endif

const char* const VERWACHTE_CODE = _CRITICAL_SS302;

// Resultaatsoorten: AUTOMATISCH BEVESTIGD (de sketch vond de exacte code), HANDMATIG CONTROLEREN (lees de melding zelf),
// NIET AANGETOOND (de verwachte toestand werd niet bereikt). De zwakste uitslag bepaalt de eindstatus.
uint8_t uitslag = 0;   // 0 = nog geen, 1 = AUTOMATISCH BEVESTIGD, 2 = HANDMATIG CONTROLEREN, 3 = NIET AANGETOOND
void ZetUitslag(uint8_t nieuw) { if (nieuw > uitslag) uitslag = nieuw; }
void ToonTestKlaar() {
  GA_SERIAL.print(F("--- TEST KLAAR: "));
  if (uitslag == 1) GA_SERIAL.print(F("AUTOMATISCH BEVESTIGD"));
  else if (uitslag == 2) GA_SERIAL.print(F("HANDMATIG CONTROLEREN"));
  else GA_SERIAL.print(F("NIET AANGETOOND"));
  GA_SERIAL.println(F(". Druk reset om te herhalen. ---"));
}
void MeldAutomatisch(const char* code) {
  ZetUitslag(1);
  GA_SERIAL.print(F("RESULTAAT: AUTOMATISCH BEVESTIGD: "));
  GA_SERIAL.println(code);
}
void MeldHandmatig(const char* code) {
  ZetUitslag(2);
  GA_SERIAL.print(F("RESULTAAT: HANDMATIG CONTROLEREN: zoek "));
  GA_SERIAL.print(code);
  GA_SERIAL.println(F(" hierboven of op het scherm."));
}
void MeldNietAangetoond(const __FlashStringHelper* reden) {
  ZetUitslag(3);
  GA_SERIAL.print(F("RESULTAAT: NIET AANGETOOND: "));
  GA_SERIAL.println(reden);
}
void MeldCodeVergelijking(const char* gevonden) {
  if (gevonden != nullptr && strcmp(gevonden, VERWACHTE_CODE) == 0) { MeldAutomatisch(VERWACHTE_CODE); return; }
  GA_SERIAL.print(F("Opgeslagen code: "));
  GA_SERIAL.println(gevonden != nullptr ? gevonden : "geen");
  MeldNietAangetoond(F("de opgeslagen code is niet de verwachte code."));
}

char LeesToets() {
  if (!GA_SERIAL.available()) return 0;
  const char toets = GA_SERIAL.read();
  while (GA_SERIAL.available()) GA_SERIAL.read();
  return toets;
}

void ToonUitleg() {
  GA_SERIAL.println(F("=== FOUTINJECTIE SS302: SerialScreen niet beschikbaar (SIMULATIE) ==="));
#ifdef DEBUG
  GA_SERIAL.println(F("Build: DEBUG aan."));
#else
  GA_SERIAL.println(F("Build: DEBUG uit."));
#endif
  GA_SERIAL.println(F("Verwachte build: normaal of DEBUG"));
  GA_SERIAL.println(F("Opstelling: LCD aangesloten; de melding verschijnt op het LCD"));
  GA_SERIAL.println(F("1. Druk 2: Screen start alleen met het LCD (zonder SerialScreen)."));
  GA_SERIAL.println(F("2. SIMULATIE: de sketch zet Screen tijdelijk op niet actief en roept Print() aan; de melding zelf komt uit de FrameWork."));
  GA_SERIAL.println(F("3. Lees de melding af op het LCD."));
  GA_SERIAL.println(F("SIMULATIE: de sketch zet Screen->actief tijdelijk op false; een echte weg naar SS302 bestaat bijna niet."));
  GA_SERIAL.print(F("Verwacht: ")); GA_SERIAL.println(VERWACHTE_CODE);
  GA_SERIAL.println(F("Toets 1 = uitleg, Toets 2 = test uitvoeren."));
}

bool testUitgevoerd = false;

void VoerTestUit() {
  if (testUitgevoerd) { GA_SERIAL.println(F("Test al uitgevoerd: druk reset om te herhalen (RESET NODIG).")); return; }
  testUitgevoerd = true;
  GA_SERIAL.println(F("--- TEST START ---"));
  Screen = GedeeldeBusNewComponent<struct Screen>(SCREEN_TYPE_CHARACTER);
  if (Screen == nullptr) { MeldNietAangetoond(F("het LCD start niet; sluit het LCD aan.")); return; }
  Screen->actief = false;
  Screen->Print(F("TEST"), F("SS302"), 0);
  Screen->actief = true;
  GA_SERIAL.println(F("SIMULATIE: Screen->actief tijdelijk false; lees de melding op het LCD."));
  MeldHandmatig(VERWACHTE_CODE);
  ToonTestKlaar();
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Hardwaretest_Foutinjectie_SS302"));
  ToonUitleg();
}

void loop() {
  const char toets = LeesToets();
  if (toets == '1') ToonUitleg();
  else if (toets == '2') VoerTestUit();
}
