// ============================================================================
// Scenario 2: Simultaan
// ============================================================================
// Test de meting van een tik op twee druksensoren tegelijk.
// Kies eerst een level met toets 1 tot 4: 5, 10, 15 of 20 herhalingen, met een steeds kleinere toegelaten afwijking.
// Druk eerst op de twee druksensoren die je wilt gebruiken.
// De eerste goede meting is de nulmeting. Elke volgende tik wordt daarmee vergeleken, op tijd en kracht.
// Het scherm toont op het einde het percentage voor tijd, kracht, synchroon en in balans.
//
// Dit example dwingt SCREEN_OUTPUT_CONFIG NIET zelf af, dat kan een .ino structureel niet: Stimulus.cpp/Screen.cpp worden als aparte bestanden gecompileerd en zien een #define hier nooit.
// Deze sketch werkt met welk schermtype dan ook actief is via UserConfig.h (kopieer van UserConfig_template.h) of SystemConfig.h,
// en past haar gedrag aan via de #if-controles hieronder, vandaar geen #error voor het schermtype.
//
// Aansluiten (LCD met I2C-module, adres 0x27, UNO R4):
//   VCC -> 5V,
//   GND -> GND,
//   SDA -> SDA,
//   SCL -> SCL.
//
// Aansluiten (PCF8574-module voor het keypad, UNO R4):
//   VCC          -> 5V,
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
// Of aansluiten (HX1838-module, UNO R4):
//   VCC -> 5V,
//   GND -> GND,
//   OUT -> D8 (HX1838_ONTVANGER_PIN).
//
// Aansluiten (FSR402 of RFP602, UNO R4):
//   Sensor 1, ene draad    -> 5V,
//   Sensor 1, andere draad -> A0 van de ADS1115, en via een weerstand van 10 kOhm naar GND,
//   Sensor 2, ene draad    -> 5V,
//   Sensor 2, andere draad -> A1 van de ADS1115, en via een weerstand van 10 kOhm naar GND.
//
// Aansluiten (ADS1115-module, UNO R4):
//   VDD  -> 5V,
//   GND  -> GND,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   ADDR -> GND (adres 0x48),
//   ALRT blijft los,
//   A0   -> sensor 1,
//   A1   -> sensor 2.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie:
//   src/Configuratie/UserConfig.h:               #define INPUT_KANAAL_CONFIG INPUT_TYPE_PCF8574   (of INPUT_TYPE_HX1838)
//                                                #define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_CHARACTER   (of een ander schermtype)
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
// ============================================================================

#include <Wire.h>

// INPUT TESTEN:
// Standaard wordt KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4 gebruikt.
//
// Kies in UserConfig.h het te testen invoerkanaal via INPUT_KANAAL_CONFIG:
// #define INPUT_KANAAL_CONFIG INPUT_TYPE_PCF8574
// #define INPUT_KANAAL_CONFIG INPUT_TYPE_HX1838
// #define INPUT_KANAAL_CONFIG INPUT_TYPE_PCF8574 | INPUT_TYPE_HX1838
//
// Alleen de toetsen met opschrift 1 t.e.m. 4, of S1 t.e.m. S4, worden in deze test gebruikt.
// Dit geldt ook wanneer het gekozen keypad of de HX1838-remote meer toetsen heeft.
#include <GroeiAcademie.h>

#if EXTENDER_ADS1115_AANTAL == 0
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1: FsrRfp meet via een ADS1115-Extender.
#endif

ExtenderADS1115 extenderADS1115(
  &Native, GedeeldeBusComponent::ADC_ADS1115,
  I2C_ADDRESS_EXTENDER_ADS1115_1,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL,
  EXTENDER_ADS1115_1_ALERT_RDY,
  HardwareResourceToegang::GEDEELD
);

#include <Configuratie/Examples.h>
#include <Configuratie/ExamplesConfig.h>


// Vergelijkt het opschrift van de ingedrukte toets met een positie (1-4), ongeacht of het
// actieve keypad de cijfernotatie ("1") of de S-notatie ("S1") gebruikt voor die positie.
bool ToetsPositieIngedrukt(const char* opschrift, int positie) {
  if (opschrift == nullptr) return false;
  char cijferNotatie[3];
  char sNotatie[4];
  snprintf(cijferNotatie, sizeof(cijferNotatie), "%d", positie);
  snprintf(sNotatie, sizeof(sNotatie), "S%d", positie);
  return strcmp(opschrift, cijferNotatie) == 0 || strcmp(opschrift, sNotatie) == 0;
}

// INSTORTEND SCORINGSVORM (enkel gebruikt bij Scenario 3, stap 3)
int instortendOfGradueel = INSTORTEND_SCORING_BINAIR; // Kan verhoogd worden met instortendOfGradueel++ na succesvolle sessies (net als stimulusVersie)

// ============================================================================
// ============================================================================
// Prototypen voor functies om de juiste opbouwvolgorde te garanderen
// ============================================================================
void ToonEindScoreScenario2();
void ToonMenuKiesEnStelLevelIn();
void UitvoerenAlgoritmeSimultaneTik();

// ============================================================================

StimulusProfiel nulmetingStimulus[FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1], gemetenStimulus[FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1];

SynchronisatieProfiel nulmetingSynchronisatie, gemetenSynchronisatie[3];

// ============================================================================

int TEST_AANTAL_KEER_HERHALEN  = 5;

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

#if defined(DEBUG)
  while (!GA_SERIAL) { ; }
#else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
#endif

  Screen = GedeeldeBusNewComponent<struct Screen>();
  if (Screen == nullptr) exit(0);

#ifdef DEBUG
  GA_DEBUG_PRINTLN("=== DEBUG GESTART ===");
#endif
  Screen->Print(LCD_SERIEEL_L1, LCD_SERIEEL_L2);

  sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp);
  if (sensorFsrRfpSet1 == nullptr) exit(0);

  // Activeer de interne pull-up weerstanden voor de 4 toetsen en zet deze pinnen as input
  //-- pinMode(PIN_TOETS_1, INPUT_PULLUP);
  //-- pinMode(PIN_TOETS_2, INPUT_PULLUP);
  //-- pinMode(PIN_TOETS_3, INPUT_PULLUP);
  //-- pinMode(PIN_TOETS_4, INPUT_PULLUP);
  Input = GedeeldeBusNewComponent<struct Input>();
  if (Input == nullptr) exit(0);

  Screen->Print(LCD_START_L1, LCD_START_L2, LCD_LEESTIJD_MEDEDELING_KORT_MS);
  Stimulus.ResetAlleTellers();

  Screen->Print(LCD_NULMETING_L1, LCD_NULMETING_L2, LCD_LEESTIJD_MEDEDELING_KORT_MS);
  Stimulus.BepaalSensorOffsets();  
}

// ============================================================================
// LOOP: HET HOOFDPROGRAMMA
// ============================================================================
void loop() {
  UitvoerenAlgoritmeSimultaneTik();
}

// ============================================================================
// ALGORITME 2: SIMULTANE TIK (Scenario 2)
// ============================================================================
void UitvoerenAlgoritmeSimultaneTik () {
  const int offsetSensor[4] = { Stimulus.offsetSensor1, Stimulus.offsetSensor2, Stimulus.offsetSensor3, Stimulus.offsetSensor4 };

  Stimulus.ResetAlleTellers();
  ToonMenuKiesEnStelLevelIn();
  Screen->Print(LCD_S2_TITEL, LCD_S2_KIES_SENSOREN, MINIMALE_WACHTTIJD_MS);
  Stimulus.WachtTotAlleSensorsLosgelatenVoorTest(FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1);
  Screen->Print("", "", 0, LCD_S0_NU);

  // Eerste meting smijten we weg, geeft een valse waarde.
  for (int sensorNummer = 0; sensorNummer < AANTAL_SENSOREN_ALGORITME2; sensorNummer++) sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[sensorNummer]);

  // STAP 1: Blijf wachten tot twee sensoren ingedrukt zijn geweest.
  int eersteGekozenSensorNummer = -1, tweedeGekozenSensorNummer = -1;

  while (eersteGekozenSensorNummer == -1 || tweedeGekozenSensorNummer == -1) {
    for (int sensorNummer = 0; sensorNummer < AANTAL_SENSOREN_ALGORITME2; sensorNummer++) {
      if (Stimulus.AnalogReadMetGekorigeerdeOffsets(sensorFsrRfpSet1->sensorPin[sensorNummer], offsetSensor[sensorNummer]) > TIK_MINIMALE_DRUKWAARDE) {
        if (eersteGekozenSensorNummer == -1) {
          eersteGekozenSensorNummer = sensorNummer;
        } else if (tweedeGekozenSensorNummer == -1 && eersteGekozenSensorNummer != sensorNummer) {
          tweedeGekozenSensorNummer = sensorNummer;
        }
      }
    }
  }

  // STAP 2: Blijf wachten zolang minstens één van de twee gekozen sensoren nog ingedrukt blijft.
  while (Stimulus.AnalogReadMetGekorigeerdeOffsets(sensorFsrRfpSet1->sensorPin[eersteGekozenSensorNummer], offsetSensor[eersteGekozenSensorNummer]) > TIK_MINIMALE_DRUKWAARDE ||
         Stimulus.AnalogReadMetGekorigeerdeOffsets(sensorFsrRfpSet1->sensorPin[tweedeGekozenSensorNummer], offsetSensor[tweedeGekozenSensorNummer]) > TIK_MINIMALE_DRUKWAARDE);

  // --- EENMALIGE NULMETING ---
  int aantalNulmetingPogingen = 0;
  bool nulmetingGoedgekeurd   = false;
  String herhalingStr         = "0M";
  
  // --- START VAN DE TRAININGSLUS ---
  for (int herhaling = 1; herhaling <= TEST_AANTAL_KEER_HERHALEN; herhaling++) {
    int WACHTTIJD_MS = random(MINIMALE_WACHTTIJD_MS, MAXIMALE_WACHTTIJD_MS);

    if (nulmetingGoedgekeurd) {
      Screen->Print(LCD_S0_LABEL_TIJDENS + String(Stimulus.nulmetingTikTijd) + LCD_S0_LABEL_MS, LCD_S0_TIK_AANHOUDEN, WACHTTIJD_MS);
    } else {
      Screen->Print(LCD_S0_NULMETING, LCD_S0_EVEN_GEDULD, WACHTTIJD_MS);
    }

    Stimulus.WachtTotAlleSensorsLosgelatenVoorTest(FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1);
    Screen->Print("", "", 0, LCD_S0_NU);

    // Meet de twee gekozen sensoren en hun onderlinge synchronisatie.
    int exitStatus = Stimulus.MeetStimulusSimultaan(gemetenStimulus, AANTAL_SENSOREN_ALGORITME2, gemetenSynchronisatie);
    if (exitStatus == EXIT_VOORWAARDE_NO_ACTION_TIMEOUT || exitStatus == EXIT_VOORWAARDE_TIMEOUT) { return; }

    // --- EVALUATIEFITTING ---
    if (nulmetingGoedgekeurd) {
      if (gemetenStimulus[eersteGekozenSensorNummer].TikTijd > EXIT_TIKTIJD_MS || gemetenStimulus[tweedeGekozenSensorNummer].TikTijd > EXIT_TIKTIJD_MS) { return; } // Noodstop check

      Stimulus.VergelijkStimulus(nulmetingStimulus[eersteGekozenSensorNummer], gemetenStimulus[eersteGekozenSensorNummer], Stimulus.TijdCorrect, Stimulus.KrachtCorrect);
      Stimulus.VergelijkStimulus(nulmetingStimulus[tweedeGekozenSensorNummer], gemetenStimulus[tweedeGekozenSensorNummer], Stimulus.TijdCorrect, Stimulus.KrachtCorrect);
      Stimulus.VergelijkSynchronisatie(nulmetingSynchronisatie, gemetenSynchronisatie[0]);

      // Formatteer herhalingsteller (Twee digits) via String-klasse om pointers te vermijden
      herhalingStr = (herhaling < 10) ? ('0' + String(herhaling)) : String(herhaling);
    } else {  // Nulmeting evalueert op basis van de gecombineerde gemiddelden van de twee gekozen sensoren
      unsigned long gematigdTijd = (gemetenStimulus[eersteGekozenSensorNummer].TikTijd + gemetenStimulus[tweedeGekozenSensorNummer].TikTijd) / 2;
      int gematigdKracht = (gemetenStimulus[eersteGekozenSensorNummer].gemiddeldeTikKracht + gemetenStimulus[tweedeGekozenSensorNummer].gemiddeldeTikKracht) / 2;

      bool startTijdSimultaan = gemetenSynchronisatie[0].verschilStartTijd <= Stimulus.TOEGESTANE_MARGE_SIMULTANE_STARTTIJD_MS;
      unsigned long toegestaneVerschilTikTijd = gematigdTijd * Stimulus.TOEGESTANE_MARGE_TIKTIJD / 100;
      bool tikTijdSimultaan = gemetenSynchronisatie[0].verschilTikTijd <= toegestaneVerschilTikTijd;

      int resultaatNulmeting = Stimulus.EvalueerNulmeting(gematigdTijd, gematigdKracht, nulmetingGoedgekeurd, Stimulus.nulmetingTikTijd, Stimulus.nulmetingTikKracht, herhaling, aantalNulmetingPogingen);

      if (resultaatNulmeting == -1) {
        return;
      } else if (resultaatNulmeting == 1) {
        if (!startTijdSimultaan) {
          nulmetingGoedgekeurd = false;
          Screen->Print(LCD_S0_NULMETING, LCD_S2_START_VERSCHIL, LCD_LEESTIJD_FEEDBACK_LANG_MS);
        } else if (!tikTijdSimultaan) {
          nulmetingGoedgekeurd = false;
          Screen->Print(LCD_S0_NULMETING, LCD_S2_TIJD_VERSCHILT, LCD_LEESTIJD_FEEDBACK_LANG_MS);
        } else {
          nulmetingStimulus[eersteGekozenSensorNummer] = gemetenStimulus[eersteGekozenSensorNummer];
          nulmetingStimulus[tweedeGekozenSensorNummer] = gemetenStimulus[tweedeGekozenSensorNummer];
          nulmetingSynchronisatie = gemetenSynchronisatie[0];
        }
      }
    }

    // Directe feedback van beide metingen gescheiden door een slash '/' conform jouw opzet
    Screen->Print(herhalingStr + ' ' + LCD_SCORE_TIJD + String(gemetenStimulus[eersteGekozenSensorNummer].TikTijd) + '/' + String(gemetenStimulus[tweedeGekozenSensorNummer].TikTijd), LCD_SCORE_KRACHT + String(gemetenStimulus[eersteGekozenSensorNummer].gemiddeldeTikKracht) + '/' + String(gemetenStimulus[tweedeGekozenSensorNummer].gemiddeldeTikKracht), LCD_LEESTIJD_FEEDBACK_KORT_MS);
  }

  ToonEindScoreScenario2(); 
}

void ToonEindScoreScenario2() {
  // 1. Berekening van de procentuele scores (schaal 0-100%)
  int totaalAantalStimuli   = TEST_AANTAL_KEER_HERHALEN * 2;
  int percentageTikTijdOk   = (Stimulus.TELLER_TIKTIJD_CORRECT * 100) / totaalAantalStimuli;
  int percentageTikKrachtOk = (Stimulus.TELLER_TIKKRACHT_CORRECT * 100) / totaalAantalStimuli;

  // 2. Berekening van de specifieke coördinatiescores (Synchroon en In Balans)
  int percentageSynchroon = (Stimulus.TELLER_TIKTIJD_SYNCHROON * 100) / TEST_AANTAL_KEER_HERHALEN;
  int percentageInBalans  = (Stimulus.TELLER_TIKKRACHT_IN_BALANS * 100) / TEST_AANTAL_KEER_HERHALEN;

  // --- SCHERM 1: TOON HOOFDSCORE TIKTIJD & TIKKRACHT ---
  Screen->Print(LCD_SCORE_TIJD + String(percentageTikTijdOk) + LCD_SCORE_PERCENTAGE, LCD_SCORE_KRACHT + String(percentageTikKrachtOk) + LCD_SCORE_PERCENTAGE, LCD_LEESTIJD_ENDSCORE_MS);

  // --- SCHERM 2: TOON COÖRDINATIE FEEDBACK (Synchroon en InBalans) ---
  // Dit scherm laat de gebruiker zien in welke mate beide handen synchroon en in balans samenwerkten
  Screen->Print(LCD_SCORE_SYNCHROON + String(percentageSynchroon) + LCD_SCORE_PERCENTAGE, LCD_SCORE_IN_BALANS + String(percentageInBalans) + LCD_SCORE_PERCENTAGE, LCD_LEESTIJD_ENDSCORE_MS);

  // 3. Reset het geheugen (Zorg dat Stimulus.ResetAlleTellers ook de 2 nieuwe variabelen reset!)
  Stimulus.ResetAlleTellers();
}

void ToonMenuKiesEnStelLevelIn() {
  Screen->Print(LCD_KEUZE_LEVELS_L1, LCD_KEUZE_LEVELS_L2);
  int gekozenLevel = 0;

  // Wacht tot alle toetsen losgelaten zijn.
  /*-- while (digitalRead(PIN_TOETS_1) == LOW || digitalRead(PIN_TOETS_2) == LOW || digitalRead(PIN_TOETS_3) == LOW || digitalRead(PIN_TOETS_4) == LOW); */

  while (true) {
    InputResultaat invoer = Input->OpvragenHuidigeToetsAanslag(true);
    const char* opschriftToetsAanslag = invoer.opschriftToetsAanslag;
    if (ToetsPositieIngedrukt(opschriftToetsAanslag, 1)) {  // Start
      //-- while (digitalRead(PIN_TOETS_1) == LOW);
      Stimulus.TOEGESTANE_MARGE_SIMULTANE_STARTTIJD_MS = 150UL;
      Stimulus.TOEGESTANE_MARGE_TIKTIJD   = 30;
      Stimulus.TOEGESTANE_MARGE_TIKKRACHT = 25;
      TEST_AANTAL_KEER_HERHALEN  = 5;
      Stimulus.stimulusVersie             = STIMULUS_BASIC;
      instortendOfGradueel       = INSTORTEND_SCORING_BINAIR;   // Stap 3: tijd EN kracht beiden correct
      gekozenLevel               = 1;
      break;
    } else if (ToetsPositieIngedrukt(opschriftToetsAanslag, 2)) {  // Basic
      //-- while (digitalRead(PIN_TOETS_2) == LOW);
      Stimulus.TOEGESTANE_MARGE_SIMULTANE_STARTTIJD_MS = 100UL;
      Stimulus.TOEGESTANE_MARGE_TIKTIJD   = 20;
      Stimulus.TOEGESTANE_MARGE_TIKKRACHT = 15;
      TEST_AANTAL_KEER_HERHALEN  = 10;
      Stimulus.stimulusVersie             = STIMULUS_BASIC;
      instortendOfGradueel       = INSTORTEND_SCORING_BINAIR;   // Stap 3: tijd EN kracht beiden correct
      gekozenLevel               = 2;
      break;
    } else if (ToetsPositieIngedrukt(opschriftToetsAanslag, 3)) {  // Expert
      //-- while (digitalRead(PIN_TOETS_3) == LOW);
      Stimulus.TOEGESTANE_MARGE_SIMULTANE_STARTTIJD_MS = 75UL;
      Stimulus.TOEGESTANE_MARGE_TIKTIJD   = 15;
      Stimulus.TOEGESTANE_MARGE_TIKKRACHT = 10;
      TEST_AANTAL_KEER_HERHALEN  = 15;
      Stimulus.stimulusVersie             = STIMULUS_BASIC;
      instortendOfGradueel       = INSTORTEND_SCORING_BINAIR;   // Stap 3: tijd EN kracht beiden correct
      gekozenLevel               = 3;
      break;
    } else if (ToetsPositieIngedrukt(opschriftToetsAanslag, 4)) {  // Elite
      //-- while (digitalRead(PIN_TOETS_4) == LOW);
      Stimulus.TOEGESTANE_MARGE_SIMULTANE_STARTTIJD_MS = 50UL;
      Stimulus.TOEGESTANE_MARGE_TIKTIJD   = 10;
      Stimulus.TOEGESTANE_MARGE_TIKKRACHT = 5;
      TEST_AANTAL_KEER_HERHALEN  = 20;
      Stimulus.stimulusVersie             = STIMULUS_EXTENDED;
      instortendOfGradueel       = INSTORTEND_SCORING_GRADUEEL; // Stap 3: tijd en kracht apart gescoord
      gekozenLevel               = 4;
      break;
    }
  }

  String tweedeRegel = '#' + String(TEST_AANTAL_KEER_HERHALEN) + " T" + String(Stimulus.TOEGESTANE_MARGE_TIKTIJD) + "% K" + String(Stimulus.TOEGESTANE_MARGE_TIKKRACHT) + "% SV" + Stimulus.stimulusVersie;
  Screen->Print(LCD_KEUZE_LEVELS_L3 + String(gekozenLevel), tweedeRegel, LCD_LEESTIJD_FEEDBACK_LANG_MS);
}
