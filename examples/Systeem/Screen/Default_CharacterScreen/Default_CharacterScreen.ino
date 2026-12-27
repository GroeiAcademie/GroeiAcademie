// ============================================================================
// Default CharacterScreen
// ============================================================================
// Dit example stelt SCREEN_OUTPUT_CONFIG NIET zelf in — dat kan een .ino structureel niet: 
// Screen.cpp wordt als apart bestand gecompileerd en ziet een #define hier nooit. 
// Zet SCREEN_TYPE_CHARACTER daarom in UserConfig.h (kopieer van UserConfig_template.h) of rechtstreeks in SystemConfig.h. 
// Onderstaande controle geeft een duidelijke foutmelding als dat nog niet gebeurd is, in plaats van de sketch stil te laten falen.
//
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_CHARACTER
// ============================================================================

#include <Screen.h>
#include <Configuratie/ExamplesConfig.h>

#if !((SCREEN_OUTPUT_CONFIG) & SCREEN_TYPE_CHARACTER)
  #error Stel SCREEN_OUTPUT_CONFIG in UserConfig.h of SystemConfig.h in op (minstens) SCREEN_TYPE_CHARACTER.
#else

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

#if defined(DEBUG)
  while (!GA_SERIAL) { ; }
#else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
#endif

  Screen = GedeeldeBusNewComponent<struct Screen>(SCREEN_TYPE_CHARACTER);
  if (Screen == nullptr) exit(0);
}

void loop() {
  while (true) {
    Screen->Print("GROEI ACADEMIE", "TYPE NONE", LEESTIJD_VOORBEELD_MS);
    Screen->Print("EERSTE REGEL", "TWEEDE REGEL", LEESTIJD_VOORBEELD_MS, " NU", "DERDE REGEL", "VIERDE REGEL", WACHTTIJD_TUSSEN_PAGINAS_MS);
  }
}
#endif
