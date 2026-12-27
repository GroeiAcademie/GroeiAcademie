// ============================================================================
// Callback CharacterScreen
// ============================================================================
// Dit example stelt SCREEN_OUTPUT_CONFIG NIET zelf in — dat kan een .ino structureel niet:
// Screen.cpp wordt als apart bestand gecompileerd en ziet een #define hier nooit.
// Zet SCREEN_TYPE_CHARACTER daarom in UserConfig.h (kopieer van UserConfig_template.h) of rechtstreeks in SystemConfig.h.
// Onderstaande controle geeft een duidelijke foutmelding als dat nog niet gebeurd is, in plaats van de sketch stil te laten falen.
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
//   src/Configuratie/UserConfig.h:  #define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_CHARACTER
// ============================================================================

#include <Screen.h>
#include <Configuratie/ExamplesConfig.h>

#if !((SCREEN_OUTPUT_CONFIG) & SCREEN_TYPE_CHARACTER)
  #error Stel SCREEN_OUTPUT_CONFIG in UserConfig.h of SystemConfig.h in op (minstens) SCREEN_TYPE_CHARACTER.
#else

// Deze callback neemt de volledige characterschermuitvoer over.
// Screen.Print() roept haar exact één keer aan en voert voor dit schermtype zelf geen aanvullende schermlogica, wachttijd of action meer uit.
void MijnCharacterScreen(const String& eersteRegel, const String& tweedeRegel, unsigned long delayTime, const String& action, const String& derdeRegel, const String& vierdeRegel, unsigned long delayTussenPaginas) {
  if (eersteRegel != "" || tweedeRegel != "") {
    String eersteRegelLC = eersteRegel; eersteRegelLC.toLowerCase();
    String tweedeRegelLC = tweedeRegel; tweedeRegelLC.toLowerCase();

    Screen->Character.display.clear();
    Screen->Character.display.setCursor(0, 0); Screen->Character.display.print(eersteRegelLC);
    Screen->Character.display.setCursor(0, 1); Screen->Character.display.print(tweedeRegelLC);
  }

  if (delayTime) delay(delayTime);

  if (action != "") {
    String actionLC = action; actionLC.toLowerCase();
    Screen->Character.display.print(actionLC);
  }

  if (derdeRegel != "" || vierdeRegel != "") {
    String derdeRegelLC = derdeRegel; derdeRegelLC.toLowerCase();
    String vierdeRegelLC = vierdeRegel; vierdeRegelLC.toLowerCase();

    if (!ACTIEF_CHARACTER_SCREEN_MET_VIER_REGELS) {
      if (delayTussenPaginas) delay(delayTussenPaginas);
      Screen->Character.display.clear();
    }

    Screen->Character.display.setCursor(0, ACTIEF_CHARACTER_SCREEN_MET_VIER_REGELS ? 2 : 0); Screen->Character.display.print(derdeRegelLC);
    Screen->Character.display.setCursor(0, ACTIEF_CHARACTER_SCREEN_MET_VIER_REGELS ? 3 : 1); Screen->Character.display.print(vierdeRegelLC);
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

  Screen = GedeeldeBusNewComponent<struct Screen>(SCREEN_TYPE_CHARACTER, MijnCharacterScreen);
  if (Screen == nullptr) exit(0);
}

void loop() {
  while (true) {
    Screen->Print("GROEI ACADEMIE", "CHARACTER SCREEN", LEESTIJD_VOORBEELD_MS);
    Screen->Print("EERSTE REGEL", "TWEEDE REGEL", LEESTIJD_VOORBEELD_MS, " NU", "DERDE REGEL", "VIERDE REGEL", WACHTTIJD_TUSSEN_PAGINAS_MS);
  }
}
#endif
