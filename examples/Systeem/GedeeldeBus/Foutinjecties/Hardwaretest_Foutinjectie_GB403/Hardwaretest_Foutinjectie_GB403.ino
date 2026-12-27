// ============================================================================
// Foutinjectie: GB403
// ============================================================================
// Foutinjectie GB403: heractiveren mislukt: antwoord, maar initialisatie van de library mislukt
// Verwachte build: DEBUG, GEDEELDE_BUS_FOUTINJECTIE 1
// Opstelling: een PCF8574 op TEST_ADRES_PCF8574, los te koppelen via een schakelaar of jumper in VCC
// Bewezen = de echte FrameWork-melding "<foutniveau>: GB403" verschijnt. Geen melding = NIET BEWEZEN.
// Bediening: Serial Monitor op SERIAL_BAUDRATE. toets 1 = uitleg, toets 2 = fase 1 referentie, toets 3 = fase 2 storing, toets 4 = fase 3 herstel.
//
// Aansluiten (PCF8574-module, UNO R4):
//   VCC          -> 5V (via een schakelaar of jumper, om los te koppelen),
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   A0, A1 en A2 -> GND (adres 0x20),
//   INT          blijft los.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie:
//   src/Configuratie/UserConfig.h:               #define GEDEELDE_BUS_FOUTINJECTIE 1
//                                                #define DEBUG
//   src/Configuratie/Extenders/ConfigPCF8574.h:  #define EXTENDER_PCF8574_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_PCF8574_1 0x20
// ============================================================================

#include <GroeiAcademie.h>

#if !GEDEELDE_BUS_FOUTINJECTIE
  #error Zet GEDEELDE_BUS_FOUTINJECTIE op 1 in UserConfig.h voor deze test (testingang).
#endif
#ifndef DEBUG
  #error Deze test verwacht een DEBUG-build: zet #define DEBUG in UserConfig.h.
#endif
#if EXTENDER_PCF8574_AANTAL < 1
  #error Deze test vereist EXTENDER_PCF8574_AANTAL >= 1 in src/Configuratie/Extenders/ConfigPCF8574.h.
#endif

const char* const VERWACHTE_CODE = _GB403;

// Pas aan: het adres van een aangesloten PCF8574.
const uint8_t TEST_ADRES_PCF8574 = I2C_ADDRESS_EXTENDER_PCF8574_1;
ExtenderPCF8574* extender = nullptr;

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
  GA_SERIAL.println(F("=== FOUTINJECTIE GB403: heractiveren mislukt: antwoord, maar initialisatie van de library mislukt ==="));
#ifdef DEBUG
  GA_SERIAL.println(F("Build: DEBUG aan."));
#else
  GA_SERIAL.println(F("Build: DEBUG uit."));
#endif
  GA_SERIAL.println(F("Verwachte build: DEBUG, GEDEELDE_BUS_FOUTINJECTIE 1"));
  GA_SERIAL.println(F("Opstelling: een PCF8574 op TEST_ADRES_PCF8574, los te koppelen via een schakelaar of jumper in VCC"));
  GA_SERIAL.println(F("1. Druk 2: FASE 1 REFERENTIE: het component start en wordt 10 keer gelezen."));
  GA_SERIAL.println(F("2. FASE 2: Laat de PCF8574 aangesloten: de testingang laat elke herstelpoging mislukken terwijl de chip antwoordt. Koppel hem kort los om de eerste fout uit te lokken, druk dan 3 en sluit hem meteen weer aan. De sketch wacht tot de FrameWork de storing vaststelt (maximaal 30 s)."));
  GA_SERIAL.println(F("3. Bij het begin van fase 2 zet de sketch de testingang ACTIVEREN aan; bij fase 3 weer uit."));
  GA_SERIAL.println(F("4. FASE 3: Laat de PCF8574 aangesloten; de testingang gaat uit. Druk dan 4; de sketch wacht tot het component weer werkt (maximaal 30 s)."));
  GA_SERIAL.print(F("Verwacht: ")); GA_SERIAL.println(VERWACHTE_CODE);
  GA_SERIAL.println(F("Toets 1 = uitleg, Toets 2 = fase 1 referentie, Toets 3 = fase 2 storing, Toets 4 = fase 3 herstel."));
}

uint8_t fase = 0;   // 0 = referentie, 1 = wacht op storing, 2 = storing loopt, 3 = wacht op herstel, 4 = herstel loopt, 5 = klaar
unsigned long faseStart = 0;
unsigned long vorigeToegang = 0;
const unsigned long MAXIMALE_WACHTTIJD_FASE_MS = 30000UL;

bool laatsteToegangGelukt = false;

// Eén gewone toegang via de FrameWork-foutladder. laatsteToegangGelukt = deze toegang zelf slaagde.
void EenToegang() {
  laatsteToegangGelukt = false;
  if (extender == nullptr) return;
  if (!extender->ComponentBeschikbaarTijdensRuntime()) return;
  extender->read8();
  extender->ResultaatComponentToegangTijdensRuntimeVerwerken(extender->PCF8574::lastError() == 0);
  laatsteToegangGelukt = extender->PCF8574::lastError() == 0;
}

// Tijdens fase 2 tot 4: elke 200 ms een toegang.
void ToegangTijdensRuntime() {
  if (fase < 2 || fase == 5 || millis() - vorigeToegang < 200) return;
  vorigeToegang = millis();
  EenToegang();
}

void Referentie() {
  if (fase != 0) { GA_SERIAL.println(F("Niet nu: volg de fasen of druk reset.")); return; }
  GA_SERIAL.println(F("--- FASE 1 REFERENTIE ---"));
  extender = GedeeldeBusNewComponent<ExtenderPCF8574>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, TEST_ADRES_PCF8574, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, HardwareResourcePin::NONE);
  if (extender == nullptr) {
    MeldNietAangetoond(F("de PCF8574 werkt niet bij de start: controleer de opstelling."));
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
  GA_SERIAL.println(F("FASE 2: Laat de PCF8574 aangesloten: de testingang laat elke herstelpoging mislukken terwijl de chip antwoordt. Koppel hem kort los om de eerste fout uit te lokken, druk dan 3 en sluit hem meteen weer aan."));
  fase = 1;
}

void Storing() {
  if (fase != 1) { GA_SERIAL.println(F("Niet nu: volg de fasen of druk reset.")); return; }
  GA_SERIAL.println(F("--- FASE 2 STORING: wachten op de FrameWork ---"));
  foutinjectieComponent = extender->component;
  foutinjectieStap = FoutinjectieStap::ACTIVEREN;
  GA_SERIAL.println(F("Testingang ACTIVEREN aan."));
  faseStart = millis();
  fase = 2;
}

void Herstel() {
  if (fase != 3) { GA_SERIAL.println(F("Niet nu: volg de fasen of druk reset.")); return; }
  GA_SERIAL.println(F("--- FASE 3 HERSTEL: wachten op de FrameWork ---"));
  foutinjectieStap = FoutinjectieStap::GEEN;
  GA_SERIAL.println(F("Testingang uit."));
  faseStart = millis();
  fase = 4;
}

void VolgFase() {
  if (fase == 2) {
    if (extender->toestandTijdensRuntime.oorzaakHerstelGemeld) {
      GA_SERIAL.println(F("Storing vastgesteld door de FrameWork."));
      MeldHandmatig(VERWACHTE_CODE);
      GA_SERIAL.println(F("FASE 3: Laat de PCF8574 aangesloten; de testingang gaat uit. Druk dan 4."));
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
  GA_SERIAL.println(F("TEST: Hardwaretest_Foutinjectie_GB403"));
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
