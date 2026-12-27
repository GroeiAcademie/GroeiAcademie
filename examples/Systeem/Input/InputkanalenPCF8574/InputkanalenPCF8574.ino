// ============================================================================
// Inputkanalen PCF8574
// ============================================================================
// Testtoepassing voor de Input-laag (InputTypes.h/Input.h/Input.cpp), specifiek voor INPUT_TYPE_PCF8574.
//
// INPUT TESTEN:
// Dit voorbeeld test uitsluitend INPUT_TYPE_PCF8574. Zet in UserConfig.h:
// #define INPUT_KANAAL_CONFIG INPUT_TYPE_PCF8574
//
// Ondersteunde KEYPAD_TYPE-waarden bij INPUT_TYPE_PCF8574, elk met hun volledige opschrift:
// * KEYPAD_TYPE_DRUKKNOP_DIRECT_1x4      K1, K2, K3, K4, GND [S1, S2, S3, S4]
// * KEYPAD_TYPE_DRUKKNOP_DIRECT_2x4      K1, K2, K3, K4, K5, K6, K7, K8, GND [S1, S2, S3, S4, S5, S6, S7, S8]
//
// - KEYPAD_TYPE_DRUKKNOP_MATRIX_2x2      L1, L2, R1, R2 (OT3688) [S1, S2, S3, S4]
//
// * KEYPAD_TYPE_DRUKKNOP_MATRIX_4x4      C4, C3, C2, C1, R1, R2, R3, R4 (OT3241) [S1, S2, S3, S4, S5, S6, S7, S8, S9, S10, S11, S12, S13, S14, S15, S16]
//
// * KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4      1, 2, 3, 4, GND [1, 2, 3, 4]
// * KEYPAD_TYPE_MEMBRAAN_DIRECT_4x1      1, 2, 3, 4, GND [1, 2, 3, 4]
//
// - KEYPAD_TYPE_MEMBRAAN_MATRIX_1x4      R1, C1, C2, C3, C4 [1, 2, 3, 4]
// - KEYPAD_TYPE_MEMBRAAN_MATRIX_2x4      R1, R2, C1, C2, C3, C4 [1, 2, 3, 4, 5, 6, 7, 8]
// * KEYPAD_TYPE_MEMBRAAN_MATRIX_4x3      R1, R2, R3, R4, C1, C2, C3 [1, 2, 3, 4, 5, 6, 7, 8, 9, *, 0, #]
// - KEYPAD_TYPE_MEMBRAAN_MATRIX_4x4      R1, R2, R3, R4, C1, C2, C3, C4 [1, 2, 3, A, 4, 5, 6, B, 7, 8, 9, C, *, 0, #, D]
//
// * KEYPAD_TYPE_TOUCH_TTP224_DIRECT_1x4  OUT1, OUT2, OUT3, OUT4, GND, VCC [1, 2, 3, 4]
//
// * KEYPAD_TYPE_TOUCH_TTP229_MATRIX_4x4  VCC, GND, (SCL, SDO), OUT1, OUT2, OUT3, OUT4, OUT5, OUT6, OUT7, OUT8 (HW-136) [1, 2, 3, 4, 5, 6, 7, 8] - fysiek 4x4 touch keypad: via de 8 parallelle uitgangen op PCF8574 P0-P7 kunnen enkel de eerste 8 toetsen uitgelezen worden via OUTn
//
// mappingTestMenu[] hieronder bevat, per KEYPAD_TYPE, de volledige set opschriften die dat type kan opleveren, elk gekoppeld aan zijn eigen, herkenbare functie.
// Zo toont het display precies welke fysieke toets herkend werd, niet enkel dat er "een" toets herkend werd.
// Voor INPUT_TYPE_HX1838, zie InputkanalenHX1838.ino.
//
// Aansluiten (PCF8574-module, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   A0, A1 en A2 -> GND (adres 0x20),
//   INT          blijft los.
//
// Aansluiten (keypad, PCF8574-module), volgens KEYPAD_TYPE:
//   KEYPAD_TYPE_DRUKKNOP_DIRECT_1x4:
//     K1 -> P0, K2 -> P1, K3 -> P2, K4 -> P3, GND -> GND
//   KEYPAD_TYPE_DRUKKNOP_DIRECT_2x4:
//     K1 -> P0, K2 -> P1, K3 -> P2, K4 -> P3, K5 -> P4, K6 -> P5, K7 -> P6, K8 -> P7, GND -> GND
//   KEYPAD_TYPE_DRUKKNOP_MATRIX_2x2:
//     L1 -> P0, L2 -> P1, R1 -> P2, R2 -> P3
//   KEYPAD_TYPE_DRUKKNOP_MATRIX_4x4:
//     C4 -> P0, C3 -> P1, C2 -> P2, C1 -> P3, R1 -> P4, R2 -> P5, R3 -> P6, R4 -> P7
//   KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4 en 4x1:
//     1 -> P1, 2 -> P0, 3 -> P3, 4 -> P2, GND -> GND
//   KEYPAD_TYPE_MEMBRAAN_MATRIX_1x4:
//     R1 -> P0, C1 -> P1, C2 -> P2, C3 -> P3, C4 -> P4
//   KEYPAD_TYPE_MEMBRAAN_MATRIX_2x4:
//     R1 -> P0, R2 -> P1, C1 -> P2, C2 -> P3, C3 -> P4, C4 -> P5
//   KEYPAD_TYPE_MEMBRAAN_MATRIX_4x3:
//     R1 -> P0, R2 -> P1, R3 -> P2, R4 -> P3, C1 -> P4, C2 -> P5, C3 -> P6
//   KEYPAD_TYPE_MEMBRAAN_MATRIX_4x4:
//     R1 -> P0, R2 -> P1, R3 -> P2, R4 -> P3, C1 -> P4, C2 -> P5, C3 -> P6, C4 -> P7
//   KEYPAD_TYPE_TOUCH_TTP224_DIRECT_1x4:
//     OUT1 -> P0, OUT2 -> P1, OUT3 -> P2, OUT4 -> P3, VCC -> 5V, GND -> GND
//   KEYPAD_TYPE_TOUCH_TTP229_MATRIX_4x4:
//     OUT1 -> P0, OUT2 -> P1, OUT3 -> P2, OUT4 -> P3, OUT5 -> P4, OUT6 -> P5, OUT7 -> P6, OUT8 -> P7, VCC -> 5V, GND -> GND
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
//                                   #define KEYPAD_TYPE KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4   (of een ander type uit de lijst hierboven)
//                                   #define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_SERIAL   (of een ander schermtype)
// ============================================================================

#include <GroeiAcademie.h>
#include <Configuratie/Examples.h>
#include <Configuratie/ExamplesConfig.h>

#ifndef INPUT_TEST_WEERGAVE_MS
  #define INPUT_TEST_WEERGAVE_MS 2000UL
#endif

#if KEYPAD_TYPE == KEYPAD_TYPE_DRUKKNOP_DIRECT_1x4 || KEYPAD_TYPE == KEYPAD_TYPE_DRUKKNOP_MATRIX_2x2
void TestFunctieS1() { Screen->Print("Toets ingedrukt:", "S1", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS2() { Screen->Print("Toets ingedrukt:", "S2", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS3() { Screen->Print("Toets ingedrukt:", "S3", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS4() { Screen->Print("Toets ingedrukt:", "S4", INPUT_TEST_WEERGAVE_MS); }

const MappingTussenToetsaanslagEnUitTeVoerenFunctie mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_S1, TestFunctieS1},
  {_LABEL_OPSCHRIFT_S2, TestFunctieS2},
  {_LABEL_OPSCHRIFT_S3, TestFunctieS3},
  {_LABEL_OPSCHRIFT_S4, TestFunctieS4}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4 || KEYPAD_TYPE == KEYPAD_TYPE_MEMBRAAN_DIRECT_4x1 || KEYPAD_TYPE == KEYPAD_TYPE_MEMBRAAN_MATRIX_1x4 || KEYPAD_TYPE == KEYPAD_TYPE_TOUCH_TTP224_DIRECT_1x4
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
#elif KEYPAD_TYPE == KEYPAD_TYPE_DRUKKNOP_DIRECT_2x4
void TestFunctieS1() { Screen->Print("Toets ingedrukt:", "S1", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS2() { Screen->Print("Toets ingedrukt:", "S2", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS3() { Screen->Print("Toets ingedrukt:", "S3", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS4() { Screen->Print("Toets ingedrukt:", "S4", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS5() { Screen->Print("Toets ingedrukt:", "S5", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS6() { Screen->Print("Toets ingedrukt:", "S6", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS7() { Screen->Print("Toets ingedrukt:", "S7", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS8() { Screen->Print("Toets ingedrukt:", "S8", INPUT_TEST_WEERGAVE_MS); }

const MappingTussenToetsaanslagEnUitTeVoerenFunctie mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_S1, TestFunctieS1},
  {_LABEL_OPSCHRIFT_S2, TestFunctieS2},
  {_LABEL_OPSCHRIFT_S3, TestFunctieS3},
  {_LABEL_OPSCHRIFT_S4, TestFunctieS4},
  {_LABEL_OPSCHRIFT_S5, TestFunctieS5},
  {_LABEL_OPSCHRIFT_S6, TestFunctieS6},
  {_LABEL_OPSCHRIFT_S7, TestFunctieS7},
  {_LABEL_OPSCHRIFT_S8, TestFunctieS8}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_MEMBRAAN_MATRIX_2x4
void TestFunctie1() { Screen->Print("Toets ingedrukt:", "1", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie2() { Screen->Print("Toets ingedrukt:", "2", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie3() { Screen->Print("Toets ingedrukt:", "3", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie4() { Screen->Print("Toets ingedrukt:", "4", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie5() { Screen->Print("Toets ingedrukt:", "5", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie6() { Screen->Print("Toets ingedrukt:", "6", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie7() { Screen->Print("Toets ingedrukt:", "7", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie8() { Screen->Print("Toets ingedrukt:", "8", INPUT_TEST_WEERGAVE_MS); }

const MappingTussenToetsaanslagEnUitTeVoerenFunctie mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_1, TestFunctie1},
  {_LABEL_OPSCHRIFT_2, TestFunctie2},
  {_LABEL_OPSCHRIFT_3, TestFunctie3},
  {_LABEL_OPSCHRIFT_4, TestFunctie4},
  {_LABEL_OPSCHRIFT_5, TestFunctie5},
  {_LABEL_OPSCHRIFT_6, TestFunctie6},
  {_LABEL_OPSCHRIFT_7, TestFunctie7},
  {_LABEL_OPSCHRIFT_8, TestFunctie8}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_MEMBRAAN_MATRIX_4x3
void TestFunctie1() { Screen->Print("Toets ingedrukt:", "1", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie2() { Screen->Print("Toets ingedrukt:", "2", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie3() { Screen->Print("Toets ingedrukt:", "3", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie4() { Screen->Print("Toets ingedrukt:", "4", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie5() { Screen->Print("Toets ingedrukt:", "5", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie6() { Screen->Print("Toets ingedrukt:", "6", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie7() { Screen->Print("Toets ingedrukt:", "7", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie8() { Screen->Print("Toets ingedrukt:", "8", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie9() { Screen->Print("Toets ingedrukt:", "9", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieSter() { Screen->Print("Toets ingedrukt:", "*", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie0() { Screen->Print("Toets ingedrukt:", "0", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieHekje() { Screen->Print("Toets ingedrukt:", "#", INPUT_TEST_WEERGAVE_MS); }

const MappingTussenToetsaanslagEnUitTeVoerenFunctie mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_1, TestFunctie1},
  {_LABEL_OPSCHRIFT_2, TestFunctie2},
  {_LABEL_OPSCHRIFT_3, TestFunctie3},
  {_LABEL_OPSCHRIFT_4, TestFunctie4},
  {_LABEL_OPSCHRIFT_5, TestFunctie5},
  {_LABEL_OPSCHRIFT_6, TestFunctie6},
  {_LABEL_OPSCHRIFT_7, TestFunctie7},
  {_LABEL_OPSCHRIFT_8, TestFunctie8},
  {_LABEL_OPSCHRIFT_9, TestFunctie9},
  {_LABEL_OPSCHRIFT_STER, TestFunctieSter},
  {_LABEL_OPSCHRIFT_0, TestFunctie0},
  {_LABEL_OPSCHRIFT_HEKJE, TestFunctieHekje}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_MEMBRAAN_MATRIX_4x4
void TestFunctie1() { Screen->Print("Toets ingedrukt:", "1", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie2() { Screen->Print("Toets ingedrukt:", "2", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie3() { Screen->Print("Toets ingedrukt:", "3", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieA() { Screen->Print("Toets ingedrukt:", "A", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie4() { Screen->Print("Toets ingedrukt:", "4", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie5() { Screen->Print("Toets ingedrukt:", "5", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie6() { Screen->Print("Toets ingedrukt:", "6", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieB() { Screen->Print("Toets ingedrukt:", "B", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie7() { Screen->Print("Toets ingedrukt:", "7", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie8() { Screen->Print("Toets ingedrukt:", "8", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie9() { Screen->Print("Toets ingedrukt:", "9", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieC() { Screen->Print("Toets ingedrukt:", "C", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieSter() { Screen->Print("Toets ingedrukt:", "*", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie0() { Screen->Print("Toets ingedrukt:", "0", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieHekje() { Screen->Print("Toets ingedrukt:", "#", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieD() { Screen->Print("Toets ingedrukt:", "D", INPUT_TEST_WEERGAVE_MS); }

const MappingTussenToetsaanslagEnUitTeVoerenFunctie mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_1, TestFunctie1},
  {_LABEL_OPSCHRIFT_2, TestFunctie2},
  {_LABEL_OPSCHRIFT_3, TestFunctie3},
  {_LABEL_OPSCHRIFT_A, TestFunctieA},
  {_LABEL_OPSCHRIFT_4, TestFunctie4},
  {_LABEL_OPSCHRIFT_5, TestFunctie5},
  {_LABEL_OPSCHRIFT_6, TestFunctie6},
  {_LABEL_OPSCHRIFT_B, TestFunctieB},
  {_LABEL_OPSCHRIFT_7, TestFunctie7},
  {_LABEL_OPSCHRIFT_8, TestFunctie8},
  {_LABEL_OPSCHRIFT_9, TestFunctie9},
  {_LABEL_OPSCHRIFT_C, TestFunctieC},
  {_LABEL_OPSCHRIFT_STER, TestFunctieSter},
  {_LABEL_OPSCHRIFT_0, TestFunctie0},
  {_LABEL_OPSCHRIFT_HEKJE, TestFunctieHekje},
  {_LABEL_OPSCHRIFT_D, TestFunctieD}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_TOUCH_TTP229_MATRIX_4x4
void TestFunctie1() { Screen->Print("Toets ingedrukt:", "1", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie2() { Screen->Print("Toets ingedrukt:", "2", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie3() { Screen->Print("Toets ingedrukt:", "3", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie4() { Screen->Print("Toets ingedrukt:", "4", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie5() { Screen->Print("Toets ingedrukt:", "5", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie6() { Screen->Print("Toets ingedrukt:", "6", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie7() { Screen->Print("Toets ingedrukt:", "7", INPUT_TEST_WEERGAVE_MS); }
void TestFunctie8() { Screen->Print("Toets ingedrukt:", "8", INPUT_TEST_WEERGAVE_MS); }

const MappingTussenToetsaanslagEnUitTeVoerenFunctie mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_1, TestFunctie1},
  {_LABEL_OPSCHRIFT_2, TestFunctie2},
  {_LABEL_OPSCHRIFT_3, TestFunctie3},
  {_LABEL_OPSCHRIFT_4, TestFunctie4},
  {_LABEL_OPSCHRIFT_5, TestFunctie5},
  {_LABEL_OPSCHRIFT_6, TestFunctie6},
  {_LABEL_OPSCHRIFT_7, TestFunctie7},
  {_LABEL_OPSCHRIFT_8, TestFunctie8}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_DRUKKNOP_MATRIX_4x4
void TestFunctieS1() { Screen->Print("Toets ingedrukt:", "S1", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS2() { Screen->Print("Toets ingedrukt:", "S2", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS3() { Screen->Print("Toets ingedrukt:", "S3", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS4() { Screen->Print("Toets ingedrukt:", "S4", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS5() { Screen->Print("Toets ingedrukt:", "S5", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS6() { Screen->Print("Toets ingedrukt:", "S6", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS7() { Screen->Print("Toets ingedrukt:", "S7", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS8() { Screen->Print("Toets ingedrukt:", "S8", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS9() { Screen->Print("Toets ingedrukt:", "S9", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS10() { Screen->Print("Toets ingedrukt:", "S10", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS11() { Screen->Print("Toets ingedrukt:", "S11", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS12() { Screen->Print("Toets ingedrukt:", "S12", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS13() { Screen->Print("Toets ingedrukt:", "S13", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS14() { Screen->Print("Toets ingedrukt:", "S14", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS15() { Screen->Print("Toets ingedrukt:", "S15", INPUT_TEST_WEERGAVE_MS); }
void TestFunctieS16() { Screen->Print("Toets ingedrukt:", "S16", INPUT_TEST_WEERGAVE_MS); }

const MappingTussenToetsaanslagEnUitTeVoerenFunctie mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_S1, TestFunctieS1},
  {_LABEL_OPSCHRIFT_S2, TestFunctieS2},
  {_LABEL_OPSCHRIFT_S3, TestFunctieS3},
  {_LABEL_OPSCHRIFT_S4, TestFunctieS4},
  {_LABEL_OPSCHRIFT_S5, TestFunctieS5},
  {_LABEL_OPSCHRIFT_S6, TestFunctieS6},
  {_LABEL_OPSCHRIFT_S7, TestFunctieS7},
  {_LABEL_OPSCHRIFT_S8, TestFunctieS8},
  {_LABEL_OPSCHRIFT_S9, TestFunctieS9},
  {_LABEL_OPSCHRIFT_S10, TestFunctieS10},
  {_LABEL_OPSCHRIFT_S11, TestFunctieS11},
  {_LABEL_OPSCHRIFT_S12, TestFunctieS12},
  {_LABEL_OPSCHRIFT_S13, TestFunctieS13},
  {_LABEL_OPSCHRIFT_S14, TestFunctieS14},
  {_LABEL_OPSCHRIFT_S15, TestFunctieS15},
  {_LABEL_OPSCHRIFT_S16, TestFunctieS16}
};
#endif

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
  // Optioneel, enkel voor testdoeleinden: meldt via Serial welke opschriften van het gecompileerde KEYPAD_TYPE ontbreken in mappingTestMenu[]. 
  // Weglaten in productiecode. Enkel actief wanneer INPUT_MAPPING_EXTRA_CONTROLES_INSCHAKELEN in UserConfig.h staat.
  Input->ControleerMappingVolledigheid(mappingTestMenu);
#endif
}

void loop() {
  Screen->Print("Input-test PCF8574", "druk een toets");
  Input->UitVoerenFunctieVolgensMappingMetToetsAanslag(true, mappingTestMenu);
}
