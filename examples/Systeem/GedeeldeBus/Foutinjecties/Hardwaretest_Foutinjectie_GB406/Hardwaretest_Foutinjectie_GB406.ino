// ============================================================================
// Foutinjectie: GB406
// ============================================================================
// Heractiveren mislukt: verkeerde chip, teruglezen klopt niet.
//
// Aansluiten (MCP23017-module, UNO R4), fase 1 en fase 3:
//   VCC  -> 5V,
//   GND  -> GND,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   RST  -> 5V,
//   ITA  blijft los,
//   ITB  blijft los.
//
// Aansluiten (PCF8574-module, adres 0x20, UNO R4), fase 2, pas wanneer de sketch erom vraagt:
//   VCC  -> 5V,
//   GND  -> GND,
//   SDA  -> SDA,
//   SCL  -> SCL.
//
// Bewezen = de echte FrameWork-melding "<foutniveau>: GB406" verschijnt. Geen melding = NIET BEWEZEN.
// Bediening: Serial Monitor op SERIAL_BAUDRATE. toets 1 = uitleg, toets 2 = fase 1 referentie, toets 3 = fase 2 storing, toets 4 = fase 3 herstel.
//
// Configuratie:
//   src/Configuratie/UserConfig.h:                #define DEBUG
//   src/Configuratie/Extenders/ConfigMCP23017.h:  #define EXTENDER_MCP23017_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>

#ifndef DEBUG
  #error Deze test verwacht een DEBUG-build: zet #define DEBUG in UserConfig.h.
#endif
#if EXTENDER_MCP23017_AANTAL != 1
  #error GB406 vereist EXTENDER_MCP23017_AANTAL 1 in src/Configuratie/Extenders/ConfigMCP23017.h.
#endif

const char* const VERWACHTE_CODE = _GB406;

// Pas aan: het adres van de MCP23017 (0x20 tot 0x27).
const uint8_t TEST_ADRES_MCP23017 = 0x20;
ExtenderMCP23017* extender = nullptr;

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
  GA_SERIAL.println(F("=== FOUTINJECTIE GB406: heractiveren mislukt: verkeerde chip, teruglezen klopt niet ==="));
#ifdef DEBUG
  GA_SERIAL.println(F("Build: DEBUG aan."));
#else
  GA_SERIAL.println(F("Build: DEBUG uit."));
#endif
  GA_SERIAL.println(F("Verwachte build: DEBUG"));
  GA_SERIAL.println(F("Opstelling: een MCP23017 op TEST_ADRES_MCP23017, en een PCF8574 met hetzelfde adres om te wisselen"));
  GA_SERIAL.println(F("FASE 1 REFERENTIE: het component start en wordt 10 keer gelezen. Druk 2."));
  GA_SERIAL.println(F("FASE 2 STORING: Druk 3 en haal daarna de MCP23017 weg. Wacht tot de sketch om de PCF8574 vraagt, plaats de PCF8574 met hetzelfde adres en druk opnieuw 3 (maximaal 30 s per stap)."));
  GA_SERIAL.println(F("FASE 3 HERSTEL: Plaats de MCP23017 terug. Druk 4; de sketch wacht tot het component weer werkt (maximaal 30 s)."));
  GA_SERIAL.print(F("Verwacht: ")); GA_SERIAL.println(VERWACHTE_CODE);
  GA_SERIAL.println(F("Toets 1 = uitleg, Toets 2 = fase 1 referentie, Toets 3 = fase 2 storing, Toets 4 = fase 3 herstel."));
}

// 0 = referentie, 1 = wacht op storing, 2 = storing loopt (MCP23017 weg, tot het component uitgeschakeld is),
// 3 = wacht op herstel, 4 = herstel loopt, 5 = klaar,
// 6 = component uitgeschakeld: geen toegangen, wacht tot de PCF8574 geplaatst is,
// 7 = PCF8574 geplaatst: toegangen, wacht op de herstelpoging van de FrameWork
uint8_t fase = 0;
unsigned long faseStart = 0;
unsigned long vorigeToegang = 0;
const unsigned long MAXIMALE_WACHTTIJD_FASE_MS = 30000UL;

bool laatsteToegangGelukt = false;

// Eén gewone toegang via de FrameWork-foutladder. laatsteToegangGelukt = deze toegang zelf slaagde.
void EenToegang() {
  laatsteToegangGelukt = false;
  if (extender == nullptr) return;
  if (!extender->ComponentBeschikbaarTijdensRuntime()) return;
  extender->MCP23017::read8(0);
  extender->ResultaatComponentToegangTijdensRuntimeVerwerken(extender->MCP23017::lastError() == 0);
  laatsteToegangGelukt = extender->MCP23017::lastError() == 0;
}

// Tijdens fase 2, 4 en 7: elke 200 ms een toegang. In fase 6 geen toegang, zodat de eerste herstelpoging de PCF8574 vindt.
void ToegangTijdensRuntime() {
  if (fase != 2 && fase != 4 && fase != 7) return;
  if (millis() - vorigeToegang < 200) return;
  vorigeToegang = millis();
  EenToegang();
}

void Referentie() {
  if (fase != 0) { GA_SERIAL.println(F("Niet nu: volg de fasen of druk reset.")); return; }
  GA_SERIAL.println(F("--- FASE 1 REFERENTIE ---"));
  extender = GedeeldeBusNewComponent<ExtenderMCP23017>(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23017, TEST_ADRES_MCP23017, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, HardwareResourcePin::NONE, HardwareResourcePin::NONE, HardwareResourcePin::NONE);
  if (extender == nullptr) {
    MeldNietAangetoond(F("de MCP23017 werkt niet bij de start: controleer de opstelling."));
    GA_SERIAL.println(F("RESET NODIG."));
    ToonTestKlaar();
    fase = 5;
    return;
  }
  for (uint8_t i = 0; i < 10; i++) {
    EenToegang();
    delay(20);
  }
  if (extender->toestandTijdensRuntime.huidigFoutniveau != 0 || extender->toestandTijdensRuntime.aantalOpeenvolgendeFouten != 0) {
    MeldNietAangetoond(F("de referentie heeft fouten: controleer de opstelling."));
    GA_SERIAL.println(F("RESET NODIG."));
    ToonTestKlaar();
    fase = 5;
    return;
  }
  GA_SERIAL.println(F("Referentie OK: 10 toegangen zonder fout."));
  GA_SERIAL.println(F("FASE 2 STORING: Druk 3 en haal daarna de MCP23017 weg. Wacht tot de sketch om de PCF8574 vraagt, plaats de PCF8574 met hetzelfde adres en druk opnieuw 3 (maximaal 30 s per stap)."));
  fase = 1;
}

void Storing() {
  if (fase == 1) {
    GA_SERIAL.println(F("--- FASE 2 STORING: haal nu de MCP23017 weg; wachten tot de FrameWork het component uitschakelt ---"));
    faseStart = millis();
    fase = 2;
    return;
  }
  if (fase == 6) {
    GA_SERIAL.println(F("--- FASE 2 STORING: PCF8574 geplaatst; wachten op de herstelpoging van de FrameWork ---"));
    faseStart = millis();
    fase = 7;
    return;
  }
  GA_SERIAL.println(F("Niet nu: volg de fasen of druk reset."));
}

void Herstel() {
  if (fase != 3) { GA_SERIAL.println(F("Niet nu: volg de fasen of druk reset.")); return; }
  GA_SERIAL.println(F("--- FASE 3 HERSTEL: wachten op de FrameWork ---"));

  faseStart = millis();
  fase = 4;
}

void VolgFase() {
  if (fase == 2) {
    if (!extender->actief) {
      GA_SERIAL.println(F("Component uitgeschakeld door de FrameWork."));
      GA_SERIAL.println(F("Plaats nu de PCF8574 met hetzelfde adres en druk 3."));
      fase = 6;
    } else if (millis() - faseStart > MAXIMALE_WACHTTIJD_FASE_MS) {
      MeldNietAangetoond(F("component niet uitgeschakeld binnen 30 s: is de MCP23017 weggehaald?"));
      GA_SERIAL.println(F("RESET NODIG."));
      ToonTestKlaar();
      fase = 5;
    }
  } else if (fase == 7) {
    if (extender->toestandTijdensRuntime.oorzaakHerstelGemeld) {
      GA_SERIAL.println(F("Storing vastgesteld door de FrameWork."));
      MeldHandmatig(VERWACHTE_CODE);
      GA_SERIAL.println(F("FASE 3 HERSTEL: Plaats de MCP23017 terug. Druk 4; de sketch wacht tot het component weer werkt (maximaal 30 s)."));
      fase = 3;
    } else if (millis() - faseStart > MAXIMALE_WACHTTIJD_FASE_MS) {
      MeldNietAangetoond(F("geen storing vastgesteld binnen 30 s."));
      GA_SERIAL.println(F("RESET NODIG."));
      ToonTestKlaar();
      fase = 5;
    }
  } else if (fase == 4) {
    if (extender->toestandTijdensRuntime.huidigFoutniveau == 0 && extender->toestandTijdensRuntime.aantalOpeenvolgendeFouten == 0 && laatsteToegangGelukt) {
      GA_SERIAL.println(F("HERSTEL BEVESTIGD: foutladder op 0 en de laatste toegang slaagde zelf."));
      ToonTestKlaar();
      fase = 5;
    } else if (millis() - faseStart > MAXIMALE_WACHTTIJD_FASE_MS) {
      MeldNietAangetoond(F("HERSTEL NIET BEVESTIGD binnen 30 s."));
      GA_SERIAL.println(F("RESET NODIG."));
      ToonTestKlaar();
      fase = 5;
    }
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
  GA_SERIAL.println(F("TEST: Hardwaretest_Foutinjectie_GB406"));
  ToonUitleg();
}

void loop() {
  ToegangTijdensRuntime();
  VolgFase();
  const char toets = LeesToets();
  if (toets == '1') ToonUitleg();
  else if (toets == '2') Referentie();
  else if (toets == '3') Storing();
  else if (toets == '4') Herstel();
}