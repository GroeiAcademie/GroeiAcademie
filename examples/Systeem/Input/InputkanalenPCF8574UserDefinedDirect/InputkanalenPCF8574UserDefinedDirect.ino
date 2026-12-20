// ============================================================================
// Inputkanalen PCF8574 User Defined Direct
// ============================================================================
// Testtoepassing voor de Input-laag (InputTypes.h/Input.h/Input.cpp), specifiek voor KEYPAD_TYPE_USER_DEFINED_DIRECT. Enkel bij INPUT_TYPE_PCF8574 beschikbaar.
// Elke toets hangt rechtstreeks aan een eigen pin van de PCF8574. Een ingedrukte toets maakt die pin LOW.
//
// Aansluiten (PCF8574-module, adres 0x20, UNO R4):
//   VCC  -> 5V,
//   GND  -> GND,
//   SDA  -> SDA,
//   SCL  -> SCL.
//
// Aansluiten (keypad-module met 4 toetsen, PCF8574-module):
//   GND -> GND,
//   K4  -> P3,
//   K3  -> P2,
//   K2  -> P1,
//   K1  -> P0.
//
// SDA en SCL op andere boards:
//   UNO R3, UNO R4, UNO Q, ARDI-32, Nucleo: de pinnen SDA en SCL naast AREF.
//
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define INPUT_KANAAL_CONFIG INPUT_TYPE_PCF8574
//   src/Configuratie/UserConfig.h:  #define KEYPAD_TYPE KEYPAD_TYPE_USER_DEFINED_DIRECT
//   src/Configuratie/UserConfig.h:  #define KEYPAD_GENERIEK_AANTAL_PINNEN 4
//   src/Configuratie/UserConfig.h:  #define KEYPAD_GENERIEK_PINNEN {PCF8574_PIN_P0, PCF8574_PIN_P1, PCF8574_PIN_P2, PCF8574_PIN_P3}
//   src/Configuratie/UserConfig.h:  #define KEYPAD_GENERIEK_KEY_LAYOUT { {"1", "Toets 1"}, {"2", "Toets 2"}, {"3", "Toets 3"}, {"4", "Toets 4"} }
//   src/Configuratie/UserConfig.h:  #define KEYPAD_GENERIEK_OUTPUT_LEVEL_WHEN_KEY_PRESSED KEYPAD_GENERIEK_OUTPUT_LEVEL_WHEN_KEY_PRESSED_LOW
// ============================================================================

/*
#if defined(INPUT_KANAAL_CONFIG) && ((INPUT_KANAAL_CONFIG) & INPUT_TYPE_PCF8574)
  #if defined(KEYPAD_TYPE) && KEYPAD_TYPE == KEYPAD_TYPE_USER_DEFINED_DIRECT
  // Experimenteel: eigen directe PCF8574-configuratie. Zie docs/Systeem/INPUT.md.
  // Let op: dit zijn PCF8574-pinnen P0 t.e.m. P7, geen Arduino-pinnummers.
  #define KEYPAD_GENERIEK_AANTAL_PINNEN 4
  #define KEYPAD_GENERIEK_PINNEN {PCF8574_PIN_P0, PCF8574_PIN_P1, PCF8574_PIN_P2, PCF8574_PIN_P3}
  #define KEYPAD_GENERIEK_KEY_LAYOUT { {"1", "Toets 1"}, {"2", "Toets 2"}, {"3", "Toets 3"}, {"4", "Toets 4"} }
  #define KEYPAD_GENERIEK_OUTPUT_LEVEL_WHEN_KEY_PRESSED KEYPAD_GENERIEK_OUTPUT_LEVEL_WHEN_KEY_PRESSED_LOW
  #elif defined(KEYPAD_TYPE) && KEYPAD_TYPE == KEYPAD_TYPE_USER_DEFINED_MATRIX
*/

#include <GroeiAcademie.h>
#include <Configuratie/Examples.h>
#include <Configuratie/ExamplesConfig.h>

#ifndef INPUT_TEST_WEERGAVE_MS
  #define INPUT_TEST_WEERGAVE_MS 5000UL
#endif

void TestFunctie1() { Screen->Print("Toets ingedrukt:", "1", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie2() { Screen->Print("Toets ingedrukt:", "2", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie3() { Screen->Print("Toets ingedrukt:", "3", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie4() { Screen->Print("Toets ingedrukt:", "4", INPUT_TEST_WEERGAVE_MS); }

const MappingTussenToetsaanslagEnUitTeVoerenFunctie mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_1, TestFunctie1},
  {_LABEL_OPSCHRIFT_2, TestFunctie2},
  {_LABEL_OPSCHRIFT_3, TestFunctie3},
  {_LABEL_OPSCHRIFT_4, TestFunctie4}
};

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

  Input = GedeeldeBusNewComponent<struct Input>(INPUT_TYPE_PCF8574);
  if (Input == nullptr) exit(0);

#ifdef INPUT_MAPPING_EXTRA_CONTROLES_INSCHAKELEN
  Input->ControleerMappingVolledigheid(mappingTestMenu);
#endif
}

void loop() {
  Screen->Print("Input-test PCF8574", "druk een toets");
  Input->UitVoerenFunctieVolgensMappingMetToetsAanslag(true, mappingTestMenu);
}
