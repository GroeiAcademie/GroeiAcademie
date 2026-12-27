// ============================================================================
// Sturing_MAX7219_PCF8574_MIXED
// ============================================================================
// MAX7219: hardware-SPI DIN/CLK, LOAD/CS via PCF8574.
// Test voor spiraalbeweging en impulsbediening.
// Gebruik voor de werkelijke MH-module eerst de officiële MD_MAX72xx_HW_Mapper.
// De hardwaretypekeuze FC16_HW hieronder is VOORLOPIG en moet visueel worden bevestigd.
// Bedrading: DIN -> MOSI, CLK -> SCK, CS -> PCF8574 P2, VCC 5V, GND gemeenschappelijk.
// Bij 3,3V-logica op een 5V-MAX7219 is mogelijk niveauomzetting nodig.
// Hardware-SPI-aansluitingen volgens src/Configuratie/UserConfig.h: DIN=MOSI, CLK=SCK, CS=PCF8574 P2.
// UNO R4 Minima/WiFi: DIN=D11 (MOSI), CLK=D13 (SCK), CS=PCF8574 P2 (MIXED).
// ESP32 D1 UNO R32: DIN=GPIO23 (D11), CLK=GPIO18 (D13), CS=PCF8574 P2.
// ESP32-S3 ARDI-32/DEV: DIN=GPIO11 (D11), CLK=GPIO12 (D13), CS=PCF8574 P2.
// RP2040 Cytron Maker UNO: DIN=GPIO11 (D11), CLK=GPIO10 (D13), CS=PCF8574 P2.
// UNO Q: DIN=D11, CLK=D13, CS=PCF8574 P2; STM32 F401RE Nucleo: DIN=PA7 (D11), CLK=PA5 (D13), CS=PCF8574 P2.
// Selecteer de bij jouw MAX7219-module passende MD_MAX72XX-hardwaremapping; FC16_HW is hier nog niet bevestigd.
// Pinnen zijn afgeleid uit de bestaande constructoren en de boardmapping in src/Configuratie/UserConfig.h en SystemConfig.h.
// MAX7219 CS -> PCF8574 P2; DIN/CLK via native hardware-SPI volgens de bestaande bordmapping.
// I2C-aansluiting: SDA/SCL en GND op dezelfde bus; modulevoeding volgens het werkelijke Extender-bord.
// UNO R4 Minima/WiFi en UNO Q: SDA/SCL op de gelijknamige boardaansluitingen.
// ESP32 D1 UNO R32: SDA=GPIO21, SCL=GPIO22.
// ESP32-S3 ARDI-32: SDA=GPIO38, SCL=GPIO39; ESP32-S3 DEV: SDA=GPIO8, SCL=GPIO9.
// RP2040 Cytron Maker UNO: SDA=GPIO20, SCL=GPIO21.
// STM32 F401RE Nucleo: SDA=PB9, SCL=PB8.
// ============================================================================

// De #error hieronder stopt compilatie als STURING_MAX7219_AANTAL niet actief is.
// In dat geval verschijnt er ook GEEN tekst op Serial.
// ============================================================================

// ============================================================================
// CONCREET AANSLUITEN EN TESTEN
// ============================================================================
// MAX7219 matrix VCC -> voor de matrix bedoelde 5V, GND -> Arduino/Extender GND.
// Bij 3,3V-GPIO/Extender moet logic-HIGH voor de 5V-MAX7219 worden gecontroleerd
//   (datasheet VIH >= 3,5 V); zo nodig niveauomzetting toepassen.
// Herken IN versus OUT op de ketenmodule; DIN/CLK/CS naar de IN-connector.
// Het in de code gebruikte FC16_HW is VOORLOPIG; fysieke oriëntatie testen
//   met de officiele MD_MAX72xx_HW_Mapper en gekozen matrixmodule.
// Actieve configuratie: src/Configuratie/Sturingen/ConfigMAX7219.h,
//   STURING_MAX7219_AANTAL >= 1.
// MAX7219 DIN -> board MOSI; CLK -> board SCK; CS/LOAD -> PCF8574 P2.
// PCF8574 SDA/SCL -> board SDA/SCL; VCC/GND volgens I2C-logicaniveau.
// ConfigPCF8574.h: EXTENDER_PCF8574_AANTAL >= 1;
//   GEDEELDE_BUS_MIXED_PINS=1 is vereist door de bestaande #error.
// Serietest: pixels, hoeken, spiraal, helderheid en RESET/STOP zien.
// Dit is een fysieke lichttest, niet slechts succesvolle Serial-functieaanroepen.
//
// Configuratie:
//   src/Configuratie/UserConfig.h:               #define GEDEELDE_BUS_MIXED_PINS 1
//   src/Configuratie/Extenders/ConfigPCF8574.h:  #define EXTENDER_PCF8574_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_PCF8574_1 0x20
//   src/Configuratie/Sturingen/ConfigMAX7219.h:  #define STURING_MAX7219_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>
#include <Systeem/Sturing/Functies/MatrixFuncties/SpiraalPatroon.h>
#if STURING_MAX7219_AANTAL == 0
  #error Zet STURING_MAX7219_AANTAL in src/Configuratie/Sturingen/ConfigMAX7219.h op minstens 1 voor deze test.
#endif
#if EXTENDER_PCF8574_AANTAL == 0 || !GEDEELDE_BUS_MIXED_PINS
  #error Deze test vereist EXTENDER_PCF8574_AANTAL > 0 in src/Configuratie/Extenders/ConfigPCF8574.h en GEDEELDE_BUS_MIXED_PINS.
#endif

ExtenderPCF8574* extenderPCF8574 = nullptr;
MAX7219* max7219 = nullptr;
uint8_t beeld[8] = {0, 0, 0, 0, 0, 0, 0, 0};
int8_t huidigeStap = -1;
bool laatSpoorAchter = true;
uint8_t stapGrootte = 1;
bool wrapAround = false;
bool startGelukt = false;
bool testActief = false;
bool testGestopt = false;
bool autoActief = false;
bool autoNaarBinnen = true;
uint16_t stapVertragingms = 150;
uint32_t vorigeStapMS = 0;
uint8_t testStap = 0;

bool Reset() {
  for (uint8_t i = 0; i < 8; i++) beeld[i] = 0;
  huidigeStap = -1;
  return max7219->ToonPatroon(8, beeld);
}

bool VerwerkImpuls(bool isUp) {
  if (!BerekenSpiraalPatroon(8, huidigeStap, isUp, stapGrootte, wrapAround, laatSpoorAchter, beeld)) return false;
  if (!max7219->ToonPatroon(8, beeld)) return false;
  GA_SERIAL.print(F("SPIRAAL STAP: ")); GA_SERIAL.println(huidigeStap);
  return true;
}

void toonTestInstructies() {
  GA_SERIAL.println();
  switch (testStap) {
    case 0: GA_SERIAL.println(F("TEST 1: PIXEL AAN. Verwacht: alleen pixel (0,0) licht op.")); break;
    case 1: GA_SERIAL.println(F("TEST 2: PIXELS OP DE HOEKEN. Verwacht: vier hoekpixels branden; controleer orientatie.")); break;
    case 2: GA_SERIAL.println(F("TEST 3: PIXEL UIT. Verwacht: drie hoekpixels branden, (0,0) is uit.")); break;
    case 3: GA_SERIAL.println(F("TEST 4: UP. Verwacht: een pixel op de eerste positie van de spiraal.")); break;
    case 4: GA_SERIAL.println(F("TEST 5: DOWN. Verwacht: de vorige pixel wordt weer uitgezet; matrix leeg.")); break;
    case 5: GA_SERIAL.println(F("TEST 6: AUTO + SPOOR 1 + STAP 1. Verwacht: een spiraal van buiten naar binnen die blijft staan.")); break;
    case 6: GA_SERIAL.println(F("TEST 7: AUTOTERUG + SPOOR 1. Verwacht: de spiraal wordt van binnen naar buiten leeggemaakt.")); break;
    case 7: GA_SERIAL.println(F("TEST 8: AUTO + SPOOR 0. Verwacht: slechts een bewegende pixel, geen blijvend spoor.")); break;
    case 8: GA_SERIAL.println(F("TEST 9: STAP 4 + WRAP 0. Verwacht: spiraal springt telkens vier posities vooruit en stopt aan het einde.")); break;
    case 9: GA_SERIAL.println(F("TEST 10: WRAP 0 aan de grens. Verwacht: de volle matrix blijft vol, geen omslag naar het begin.")); break;
    case 10: GA_SERIAL.println(F("TEST 11: WRAP 1 aan de grens. Verwacht: de volle matrix wordt gewist en de eerste pixel gaat aan.")); break;
    case 11: GA_SERIAL.println(F("TEST 12: STAP 64. Verwacht: de volledige spiraal verschijnt in een stap.")); break;
    case 12: GA_SERIAL.println(F("TEST 13: SNELHEID 20 ms. Verwacht: snel bewegende pixel van buiten naar binnen.")); break;
    case 13: GA_SERIAL.println(F("TEST 14: SNELHEID 5000 ms. Verwacht: na circa vijf seconden de eerste pixel.")); break;
    case 14: GA_SERIAL.println(F("TEST 15: HELDER 0. Verwacht: een volle matrix op de laagste helderheid.")); break;
    case 15: GA_SERIAL.println(F("TEST 16: HELDER 15. Verwacht: een volle matrix op de hoogste helderheid.")); break;
    case 16: GA_SERIAL.println(F("TEST 17: RESET. Verwacht: alle leds uit.")); break;
    case 17: GA_SERIAL.println(F("TEST 18: STOP. Verwacht: de matrix wordt gestopt; herstart de Arduino voor een nieuwe reeks.")); break;
    default: GA_SERIAL.println(F("ALLE BESCHIKBARE SPIRAALFUNCTIES AANGEROEPEN.")); return;
  }
  GA_SERIAL.println(F("Controleer wat je moet zien. Typ 1 + Enter om deze test uit te voeren, of STOP + Enter."));
}

void rondTestAf(bool ok) {
  autoActief = false;
  testActief = false;
  GA_SERIAL.println(ok ? F("FUNCTIEAANROEP: OK. Controleer ZELF het fysieke beeld.") : F("FUNCTIEAANROEP: FOUT. De test stopt."));

  if (!ok) {
    testGestopt = true;
    if (max7219 != nullptr) max7219->StopSturing();
    return;
  }
  ++testStap;
  toonTestInstructies();
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Sturing_MAX7219_PCF8574_MIXED"));
  extenderPCF8574 = GedeeldeBusNewComponent<ExtenderPCF8574>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, I2C_ADDRESS_EXTENDER_PCF8574_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8574_1_INT);
  if (extenderPCF8574 != nullptr) max7219 = GedeeldeBusNewComponent<MAX7219>(&Native, extenderPCF8574, 2, MD_MAX72XX::FC16_HW);
  startGelukt = max7219 != nullptr;
  GA_SERIAL.println(startGelukt ? F("AUTOMATISCHE LEVENSCYCLUS: OK") : F("AUTOMATISCHE LEVENSCYCLUS: FOUT"));
  GA_SERIAL.println(F("Het FrameWork verzorgt aanmelden, controleren, inpluggen en activeren."));
  GA_SERIAL.println(F("De matrix blijft na iedere test zichtbaar tot je op 1 drukt."));
  GA_SERIAL.println(F("STOP stopt de test. Herstart de Arduino om opnieuw te beginnen."));
  GA_SERIAL.println(F("Voor de MAX7219: controleer het gekozen hardwaretype; FC16_HW is niet bevestigd."));
  if (startGelukt) {

    if (!Reset()) {
      GA_SERIAL.println(F("FOUT: matrix wissen mislukt."));
      testGestopt = true;
      return;
    }
    toonTestInstructies();
  } else GA_SERIAL.println(F("Controleer de actieve configuratie, bedrading en hardware. Geen test mogelijk."));
}

void loop() {
  if (GA_SERIAL.available()) {
    String invoer = GA_SERIAL.readStringUntil('\n');
    invoer.trim();
    invoer.toUpperCase();
    if (invoer == "STOP") {
      autoActief = false;
      testActief = false;
      testGestopt = true;
      if (max7219 != nullptr) max7219->StopSturing();
      GA_SERIAL.println(F("STOP: matrix gestopt. Herstart de Arduino voor een nieuwe reeks."));
      return;
    }

    if (testGestopt) {
      GA_SERIAL.println(F("Test gestopt: herstart Arduino."));
      return;
    }

    if (!startGelukt) {
      GA_SERIAL.println(F("FOUT: automatische levenscyclus niet geslaagd."));
      return;
    }

    if (invoer != "1") {
      GA_SERIAL.println(F("Typ 1 + Enter voor de aangekondigde test, of STOP + Enter."));
      return;
    }

    if (testActief) {
      GA_SERIAL.println(F("Test loopt. Gebruik STOP om te onderbreken."));
      return;
    }

    if (testStap >= 18) {
      toonTestInstructies();
      return;
    }
    GA_SERIAL.print(F("UITVOEREN TEST ")); GA_SERIAL.println(testStap + 1);
    bool ok = Reset();
    laatSpoorAchter = true;
    stapGrootte = 1;
    wrapAround = false;
    stapVertragingms = 150;
    autoNaarBinnen = true;
    switch (testStap) {
    case 0:
      if (ok) ok = max7219->setPixel(0, 0, true);
      rondTestAf(ok);
      return;
    case 1:
      if (ok) ok = max7219->setPixel(0, 0, true) && max7219->setPixel(7, 0, true) && max7219->setPixel(0, 7, true) && max7219->setPixel(7, 7, true);
      rondTestAf(ok);
      return;
    case 2:
      if (ok) ok = max7219->setPixel(0, 0, true) && max7219->setPixel(7, 0, true) && max7219->setPixel(0, 7, true) && max7219->setPixel(7, 7, true) && max7219->setPixel(0, 0, false);
      rondTestAf(ok);
      return;
    case 3:
      if (ok) ok = VerwerkImpuls(true);
      rondTestAf(ok);
      return;
    case 4:
      if (ok) ok = VerwerkImpuls(true) && VerwerkImpuls(false);
      rondTestAf(ok);
      return;
    case 5:
      laatSpoorAchter = true;
      break;
    case 6:
      if (ok) {
        while (huidigeStap < 63 && ok) ok = BerekenSpiraalPatroon(8, huidigeStap, true, 1, false, true, beeld);
        if (ok) ok = max7219->ToonPatroon(8, beeld);
      }
      autoNaarBinnen = false;
      break;
    case 7:
      laatSpoorAchter = false;
      break;
    case 8:
      stapGrootte = 4;
      break;
    case 9:
    case 10:
      if (ok) {
        while (huidigeStap < 63 && ok) ok = BerekenSpiraalPatroon(8, huidigeStap, true, 1, false, true, beeld);
        if (ok) ok = max7219->ToonPatroon(8, beeld);
      }
      wrapAround = (testStap == 10);
      if (ok && testStap == 9) ok = !BerekenSpiraalPatroon(8, huidigeStap, true, 1, false, true, beeld) && huidigeStap == 63;
      if (ok && testStap == 10) ok = VerwerkImpuls(true) && huidigeStap == 0;
      rondTestAf(ok);
      return;
    case 11:
      stapGrootte = 64;
      if (ok) ok = VerwerkImpuls(true) && huidigeStap == 63;
      rondTestAf(ok);
      return;
    case 12:
      laatSpoorAchter = false;
      stapVertragingms = 20;
      break;
    case 13:
      stapVertragingms = 5000;
      break;
    case 14:
    case 15:
      if (ok) {
        stapGrootte = 64;
        ok = VerwerkImpuls(true);
      }
      if (ok) ok = max7219->setIntensity(testStap == 14 ? 0 : 15);
      rondTestAf(ok);
      return;
    case 16:
      rondTestAf(ok);
      return;
    case 17:
      if (max7219 != nullptr) max7219->StopSturing();
      testGestopt = true;
      GA_SERIAL.println(F("STOP UITGEVOERD. Testreeks klaar. Herstart Arduino om opnieuw te beginnen."));
      return;
    default:
      GA_SERIAL.println(F("FOUT: onbekend testnummer."));
      return;
    }

    if (!ok) {
      rondTestAf(false);
      return;
    }
    autoActief = true;
    testActief = true;
    vorigeStapMS = millis();
    GA_SERIAL.println(F("SPIRAAL LOOPT. Bekijk de leds; de test stopt automatisch."));
  }
  if (!autoActief || !testActief || testGestopt) return;
  if (static_cast<uint32_t>(millis() - vorigeStapMS) < stapVertragingms) return;
  vorigeStapMS = millis();

  if (!VerwerkImpuls(autoNaarBinnen)) {
    rondTestAf(false);
    return;
  }
  if ((autoNaarBinnen && huidigeStap == 63) || (!autoNaarBinnen && huidigeStap == -1) || (testStap == 13 && huidigeStap == 0)) rondTestAf(true);
}
