// ============================================================================
// Foutinjectie: GB304
// ============================================================================
// Foutinjectie GB304: activeren() mislukt: SPI-component antwoordt niet geldig
// Verwachte build: DEBUG
// Opstelling: een MCP23S17 op CS D8, VCC en GND los te koppelen via een schakelaar, jumper, of draadbrug
// Aansluiten (MCP23S17-module, UNO R4):
//   VCC / VDD              -> 5V,
//   GND / VSS              -> GND,
//   CS / SS                -> D8,
//   SCK / SCLK             -> D13,
//   SI / MOSI / SDI / DIN  -> D11,
//   SO / MISO / SDO / DOUT -> D12,
//   A0, A1 en A2           -> GND (als ze als pin naar buiten komen),
//   RST / RESET            -> 5V (als het als pin naar buiten komt).
// Bewezen = de echte FrameWork-melding "_CRITICAL_GB304" verschijnt. Geen melding = NIET BEWEZEN.
// Bediening: Serial Monitor op SERIAL_BAUDRATE. toets 1 = uitleg, toets 2 = fase 1 referentie, toets 3 = fase 2 storing, toets 4 = fase 3 herstel.
//
// Configuratie:
//   src/Configuratie/UserConfig.h:                #define DEBUG
//   src/Configuratie/Extenders/ConfigMCP23S17.h:  #define EXTENDER_MCP23S17_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>

#ifndef DEBUG
  #error Deze test verwacht een DEBUG-build: zet #define DEBUG in UserConfig.h.
#endif
#if EXTENDER_MCP23S17_AANTAL != 1
  #error GB304 vereist EXTENDER_MCP23S17_AANTAL 1 in src/Configuratie/Extenders/ConfigMCP23S17.h.
#endif

const char* const VERWACHTE_CODE = _CRITICAL_GB304;

ExtenderMCP23S17* extender = nullptr;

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
  GA_SERIAL.println(F("=== FOUTINJECTIE GB304: activeren() mislukt: SPI-component antwoordt niet geldig ==="));
#ifdef DEBUG
  GA_SERIAL.println(F("Build: DEBUG aan."));
#else
  GA_SERIAL.println(F("Build: DEBUG uit."));
#endif
  GA_SERIAL.println(F("Verwachte build: DEBUG"));
  GA_SERIAL.println(F("Opstelling: een MCP23S17 op CS D8, VCC en GND los te koppelen via een schakelaar, jumper, of draadbrug"));
  GA_SERIAL.println(F("1. Druk 2: FASE 1 REFERENTIE in de juiste opstelling."));
  GA_SERIAL.println(F("2. FASE 2: Koppel de MCP23S17 los. Druk dan 3."));
  GA_SERIAL.println(F("3. FASE 3: Sluit de MCP23S17 weer aan. Druk dan 4."));
  GA_SERIAL.print(F("Verwacht: ")); GA_SERIAL.println(VERWACHTE_CODE);
  GA_SERIAL.println(F("Toets 1 = uitleg, Toets 2 = fase 1 referentie, Toets 3 = fase 2 storing, Toets 4 = fase 3 herstel."));
}

uint8_t fase = 0;   // 0 = referentie, 1 = storing, 2 = herstel, 3 = klaar

void MaakAan() {
  extender = GedeeldeBusNewComponent<ExtenderMCP23S17>(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23S17, HardwareResourcePin::NP_D8, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI);
}
bool Werkt() {
  if (extender == nullptr) return false;
  extender->MCP23S17::read8(0);
  return extender->MCP23S17::lastError() == 0;   // een echte leestoegang
}
void Verwijder() {
  if (extender != nullptr) extender->afmelden();
  extender = nullptr;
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
  GA_SERIAL.println(F("FASE 2: Koppel de MCP23S17 los. Druk dan 3."));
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
  GA_SERIAL.println(F("FASE 3: Sluit de MCP23S17 weer aan. Druk dan 4."));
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
  GA_SERIAL.println(F("TEST: Hardwaretest_Foutinjectie_GB304"));
  ToonUitleg();
}

void loop() {
  const char toets = LeesToets();
  if (toets == '1') ToonUitleg();
  else if (toets == '2') Referentie();
  else if (toets == '3') Storing();
  else if (toets == '4') Herstel();
}
