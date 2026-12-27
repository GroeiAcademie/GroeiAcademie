// ============================================================================
// Foutinjectie: GB103
// ============================================================================
// Foutinjectie GB103: twee GEDEELD-claims, andere identiteit
// Verwachte build: normaal of DEBUG
// Opstelling: geen extra hardware
// Bewezen = de echte FrameWork-melding "_FATAL_GB103" verschijnt. Geen melding = NIET BEWEZEN.
// Bediening: Serial Monitor op SERIAL_BAUDRATE. toets 1 = uitleg, toets 2 = test uitvoeren.
//
// Configuratie: geen instellingen nodig.
// ============================================================================

#include <GroeiAcademie.h>

const char* const VERWACHTE_CODE = _FATAL_GB103;

static const uint8_t pinA[] = { static_cast<uint8_t>(HardwareResourcePin::NP_D2) };
static const uint8_t pinB[] = { static_cast<uint8_t>(HardwareResourcePin::NP_D2) };
static const HardwareResourceIdentiteit identiteitA[] = { HardwareResourceIdentiteit::I2C_SDA };
static const HardwareResourceIdentiteit identiteitB[] = { HardwareResourceIdentiteit::SPI_SCK };
GedeeldeBusNode nodeA(&Native, { pinA, 1, nullptr, 0 }, GedeeldeBusComponent::GC_SENSOR);
GedeeldeBusNode nodeB(&Native, { pinB, 1, nullptr, 0 }, GedeeldeBusComponent::GC_SENSOR);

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
  GA_SERIAL.println(F("=== FOUTINJECTIE GB103: twee GEDEELD-claims, andere identiteit ==="));
#ifdef DEBUG
  GA_SERIAL.println(F("Build: DEBUG aan."));
#else
  GA_SERIAL.println(F("Build: DEBUG uit."));
#endif
  GA_SERIAL.println(F("Verwachte build: normaal of DEBUG"));
  GA_SERIAL.println(F("Opstelling: geen extra hardware"));
  GA_SERIAL.println(F("1. Druk 2: node A deelt D2 als I2C_SDA, node B deelt D2 als SPI_SCK."));
  GA_SERIAL.print(F("Verwacht: ")); GA_SERIAL.println(VERWACHTE_CODE);
  GA_SERIAL.println(F("Toets 1 = uitleg, Toets 2 = test uitvoeren."));
}

bool testUitgevoerd = false;

void VoerTestUit() {
  if (testUitgevoerd) { GA_SERIAL.println(F("Test al uitgevoerd: druk reset om te herhalen (RESET NODIG).")); return; }
  testUitgevoerd = true;
  GA_SERIAL.println(F("--- TEST START ---"));
  nodeA.aanmelden();
  nodeA.controleren();
  nodeB.aanmelden();
  const bool gecontroleerd = nodeB.controleren();
  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&nodeB);
  if (gecontroleerd) MeldNietAangetoond(F("de FrameWork aanvaardde de foute configuratie."));
  else MeldHandmatig(VERWACHTE_CODE);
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
  GA_SERIAL.println(F("TEST: Hardwaretest_Foutinjectie_GB103"));
  nodeA.gedeeldeIdentiteiten = identiteitA;
  nodeB.gedeeldeIdentiteiten = identiteitB;
  ToonUitleg();
}

void loop() {
  const char toets = LeesToets();
  if (toets == '1') ToonUitleg();
  else if (toets == '2') VoerTestUit();
}
