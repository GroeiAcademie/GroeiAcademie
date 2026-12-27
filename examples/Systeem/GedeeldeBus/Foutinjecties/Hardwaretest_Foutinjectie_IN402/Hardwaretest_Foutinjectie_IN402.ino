// ============================================================================
// Foutinjectie: IN402
// ============================================================================
// Foutinjectie IN402: PCF8574 niet bereikbaar op het ingestelde adres
// Verwachte build: normaal of DEBUG
// Opstelling: de PCF8574 van het keypad op I2C_ADDRESS_PCF8574, los te koppelen via een schakelaar of jumper in VCC
// Bewezen = de echte FrameWork-melding "_FATAL_IN402" verschijnt. Geen melding = NIET BEWEZEN.
// Ook CRITICAL: IN301 verschijnt (activeren mislukt).
// Bediening: Serial Monitor op SERIAL_BAUDRATE. toets 1 = uitleg, toets 2 = fase 1 referentie, toets 3 = fase 2 storing, toets 4 = fase 3 herstel.
//
// Aansluiten (PCF8574-module voor het keypad, UNO R4):
//   VCC          -> 5V (via een schakelaar of jumper, om los te koppelen),
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   A0, A1 en A2 -> GND (adres 0x20),
//   INT          blijft los.
//
// Aansluiten (membraankeypad met 4 toetsen, KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4):
//   toets 1 -> P1 van de PCF8574,
//   toets 2 -> P0 van de PCF8574,
//   toets 3 -> P3 van de PCF8574,
//   toets 4 -> P2 van de PCF8574,
//   GND     -> GND.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define INPUT_KANAAL_CONFIG INPUT_TYPE_PCF8574
// ============================================================================

#include <GroeiAcademie.h>

#if !((INPUT_KANAAL_CONFIG) & INPUT_TYPE_PCF8574)
  #error IN402 vereist INPUT_TYPE_PCF8574 in INPUT_KANAAL_CONFIG (UserConfig.h).
#endif

const char* const VERWACHTE_CODE = _FATAL_IN402;

const uint8_t TEST_TYPE = INPUT_TYPE_PCF8574;   // alleen dit kanaal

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
  GA_SERIAL.println(F("=== FOUTINJECTIE IN402: PCF8574 niet bereikbaar op het ingestelde adres ==="));
#ifdef DEBUG
  GA_SERIAL.println(F("Build: DEBUG aan."));
#else
  GA_SERIAL.println(F("Build: DEBUG uit."));
#endif
  GA_SERIAL.println(F("Verwachte build: normaal of DEBUG"));
  GA_SERIAL.println(F("Opstelling: de PCF8574 van het keypad op I2C_ADDRESS_PCF8574, los te koppelen via een schakelaar of jumper in VCC"));
  GA_SERIAL.println(F("1. FASE 1: Druk 2, en druk binnen 10 s een toets op het keypad."));
  GA_SERIAL.println(F("2. FASE 2: Trek de hele PCF8574 van het keypad los (VCC, GND, SDA en SCL) en druk daarna 3; laat hem los tot \"FASE 3: ...\" verschijnt."));
  GA_SERIAL.println(F("3. FASE 3: Sluit de hele PCF8574 weer aan, druk 4, en druk binnen 10 s een toets op het keypad."));
  GA_SERIAL.println(F("Ook CRITICAL: IN301 verschijnt (activeren mislukt)."));
  GA_SERIAL.print(F("Verwacht: ")); GA_SERIAL.println(VERWACHTE_CODE);
  GA_SERIAL.println(F("Toets 1 = uitleg, Toets 2 = fase 1 referentie, Toets 3 = fase 2 storing, Toets 4 = fase 3 herstel."));
}

uint8_t fase = 0;   // 0 = referentie, 1 = storing, 2 = herstel, 3 = klaar

void MaakAan() {
  Input = GedeeldeBusNewComponent<struct Input>(TEST_TYPE);
}
bool Werkt() {
  // Twee aparte bewijzen: Lifecycle OK (aanmelden tot activeren) en Functionele Input OK (een echte toets via het bedoelde kanaal).
  if (Input == nullptr) { GA_SERIAL.println(F("Lifecycle NIET OK: Input startte niet.")); return false; }
  GA_SERIAL.println(F("Lifecycle OK: aanmelden tot activeren geslaagd."));
  for (uint8_t i = 0; i < 20; i++) { Input->OpvragenHuidigeToetsAanslag(false); delay(5); }   // een eerder ontvangen toets weglezen
  GA_SERIAL.println(F("Druk binnen 10 s een toets op het keypad (PCF8574)."));
  const unsigned long start = millis();
  while (millis() - start < 10000UL) {
    const InputResultaat invoer = Input->OpvragenHuidigeToetsAanslag(false);
    if (invoer.inputKanaal == InputKanaal::PCF8574) { GA_SERIAL.println(F("Functionele Input OK: toets ontvangen via het keypad (PCF8574).")); return true; }
    delay(5);
  }
  GA_SERIAL.println(F("Functionele Input NIET OK: geen toets via het keypad (PCF8574) binnen 10 s."));
  return false;
}
void Verwijder() {
  if (Input != nullptr) static_cast<GedeeldeBusNode*>(Input)->afmelden();
  Input = nullptr;
}

void Referentie() {
  if (fase != 0) { GA_SERIAL.println(F("Niet nu: volg de fasen of druk reset.")); return; }
  GA_SERIAL.println(F("--- FASE 1 REFERENTIE ---"));
  MaakAan();
  if (!Werkt()) {
    MeldNietAangetoond(F("de referentie werkt niet: controleer de opstelling."));
    GA_SERIAL.println(F("RESET NODIG."));
    ToonTestKlaar();
    fase = 3;
    return;
  }
  GA_SERIAL.println(F("Referentie OK."));
  Verwijder();
  GA_SERIAL.println(F("FASE 2: Trek de hele PCF8574 van het keypad los (VCC, GND, SDA en SCL) en druk daarna 3; laat hem los tot \"FASE 3: ...\" verschijnt."));
  fase = 1;
}

void Storing() {
  if (fase != 1) { GA_SERIAL.println(F("Niet nu: volg de fasen of druk reset.")); return; }
  GA_SERIAL.println(F("--- FASE 2 STORING ---"));
  MaakAan();
  if (Werkt()) {
    MeldNietAangetoond(F("het component werkt ondanks de storing."));
  } else {
    MeldHandmatig(VERWACHTE_CODE);
  }
  Verwijder();
  GA_SERIAL.println(F("FASE 3: Sluit de hele PCF8574 weer aan, druk 4, en druk binnen 10 s een toets op het keypad."));
  fase = 2;
}

void Herstel() {
  if (fase != 2) { GA_SERIAL.println(F("Niet nu: volg de fasen of druk reset.")); return; }
  GA_SERIAL.println(F("--- FASE 3 HERSTEL ---"));
  MaakAan();
  if (Werkt()) GA_SERIAL.println(F("HERSTEL BEVESTIGD: het component werkt weer."));
  else { MeldNietAangetoond(F("HERSTEL NIET BEVESTIGD: controleer de opstelling.")); GA_SERIAL.println(F("RESET NODIG.")); }
  Verwijder();
  ToonTestKlaar();
  fase = 3;
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Hardwaretest_Foutinjectie_IN402"));
  Screen = GedeeldeBusNewComponent<struct Screen>();
  if (Screen == nullptr) GA_SERIAL.println(F("Let op: Screen start niet; de melding verschijnt dan niet."));
  ToonUitleg();
}

void loop() {
  const char toets = LeesToets();
  if (toets == '1') ToonUitleg();
  else if (toets == '2') Referentie();
  else if (toets == '3') Storing();
  else if (toets == '4') Herstel();
}
