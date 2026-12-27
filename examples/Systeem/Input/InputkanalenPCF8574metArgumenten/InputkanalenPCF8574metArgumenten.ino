// ============================================================================
// Inputkanalen PCF8574 met Argumenten
// ============================================================================
// ILLUSTRATIEF VOORBEELD van de void*-argumentenaanpak voor InputFunctie, toegepast op
// INPUT_TYPE_PCF8574. Zet in UserConfig.h: #define INPUT_KANAAL_CONFIG INPUT_TYPE_PCF8574
//
// In tegenstelling tot InputkanalenPCF8574.ino (één functie per opschrift, geen gedeelde
// toestand) demonstreert dit bestand twee technieken:
// - KEYPAD_TYPE_MEMBRAAN_MATRIX_4x3 en KEYPAD_TYPE_MEMBRAAN_MATRIX_4x4: een PIN-code wordt
//   opgebouwd via de cijfer-/lettertoetsen (gedeelde, globale buffer), * bevestigt, # wist.
// - Alle overige KEYPAD_TYPE-waarden: de eenvoudige, rechtstreekse (void*)-cast, zonder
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
// mappingTestMenu[] hieronder bevat, per KEYPAD_TYPE, de volledige set opschriften die dat
// type kan opleveren, elk gekoppeld aan een functie met het argumenten-veld. Zo toont het
// display precies welke fysieke toets herkend werd, niet enkel dat er "een" toets herkend werd.
// Voor INPUT_TYPE_HX1838, zie InputkanalenHX1838metArgumenten.ino.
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
void TestFunctie(void* argumenten) {
  const char* opschrift = (const char*)argumenten;
  Screen->Print("Toets ingedrukt:", opschrift, INPUT_TEST_WEERGAVE_MS);
}

const MappingTussenToetsaanslagEnUitTeVoerenFunctieMetArgumenten mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_S1, TestFunctie, (void*)"S1"},
  {_LABEL_OPSCHRIFT_S2, TestFunctie, (void*)"S2"},
  {_LABEL_OPSCHRIFT_S3, TestFunctie, (void*)"S3"},
  {_LABEL_OPSCHRIFT_S4, TestFunctie, (void*)"S4"}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4 || KEYPAD_TYPE == KEYPAD_TYPE_MEMBRAAN_DIRECT_4x1 || KEYPAD_TYPE == KEYPAD_TYPE_MEMBRAAN_MATRIX_1x4 || KEYPAD_TYPE == KEYPAD_TYPE_TOUCH_TTP224_DIRECT_1x4
void TestFunctie(void* argumenten) {
  const char* opschrift = (const char*)argumenten;
  Screen->Print("Toets ingedrukt:", opschrift, INPUT_TEST_WEERGAVE_MS);
}

const MappingTussenToetsaanslagEnUitTeVoerenFunctieMetArgumenten mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_1, TestFunctie, (void*)"1"},
  {_LABEL_OPSCHRIFT_2, TestFunctie, (void*)"2"},
  {_LABEL_OPSCHRIFT_3, TestFunctie, (void*)"3"},
  {_LABEL_OPSCHRIFT_4, TestFunctie, (void*)"4"}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_DRUKKNOP_DIRECT_2x4
void TestFunctie(void* argumenten) {
  const char* opschrift = (const char*)argumenten;
  Screen->Print("Toets ingedrukt:", opschrift, INPUT_TEST_WEERGAVE_MS);
}

const MappingTussenToetsaanslagEnUitTeVoerenFunctieMetArgumenten mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_S1, TestFunctie, (void*)"S1"},
  {_LABEL_OPSCHRIFT_S2, TestFunctie, (void*)"S2"},
  {_LABEL_OPSCHRIFT_S3, TestFunctie, (void*)"S3"},
  {_LABEL_OPSCHRIFT_S4, TestFunctie, (void*)"S4"},
  {_LABEL_OPSCHRIFT_S5, TestFunctie, (void*)"S5"},
  {_LABEL_OPSCHRIFT_S6, TestFunctie, (void*)"S6"},
  {_LABEL_OPSCHRIFT_S7, TestFunctie, (void*)"S7"},
  {_LABEL_OPSCHRIFT_S8, TestFunctie, (void*)"S8"}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_MEMBRAAN_MATRIX_2x4
void TestFunctie(void* argumenten) {
  const char* opschrift = (const char*)argumenten;
  Screen->Print("Toets ingedrukt:", opschrift, INPUT_TEST_WEERGAVE_MS);
}

const MappingTussenToetsaanslagEnUitTeVoerenFunctieMetArgumenten mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_1, TestFunctie, (void*)"1"},
  {_LABEL_OPSCHRIFT_2, TestFunctie, (void*)"2"},
  {_LABEL_OPSCHRIFT_3, TestFunctie, (void*)"3"},
  {_LABEL_OPSCHRIFT_4, TestFunctie, (void*)"4"},
  {_LABEL_OPSCHRIFT_5, TestFunctie, (void*)"5"},
  {_LABEL_OPSCHRIFT_6, TestFunctie, (void*)"6"},
  {_LABEL_OPSCHRIFT_7, TestFunctie, (void*)"7"},
  {_LABEL_OPSCHRIFT_8, TestFunctie, (void*)"8"}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_MEMBRAAN_MATRIX_4x3
struct InvoerBuffer {
  char tekst[9];
  byte lengte;
};

InvoerBuffer buffer = {"", 0};

void FunctieToevoegen(void* argumenten) {
  const char* opschrift = (const char*)argumenten;

  if (buffer.lengte < 8) {
    buffer.tekst[buffer.lengte] = opschrift[0];
    buffer.lengte++;
    buffer.tekst[buffer.lengte] = '\0';
  }

  Screen->Print("Invoer:", buffer.tekst);
}

void FunctieBevestigen(void* argumenten) {
  (void)argumenten;
  Screen->Print("Bevestigd:", buffer.tekst, INPUT_TEST_WEERGAVE_MS);
  buffer.lengte = 0;
  buffer.tekst[0] = '\0';
}

void FunctieWissen(void* argumenten) {
  (void)argumenten;
  buffer.lengte = 0;
  buffer.tekst[0] = '\0';
  Screen->Print("Gewist", "");
}

const MappingTussenToetsaanslagEnUitTeVoerenFunctieMetArgumenten mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_1, FunctieToevoegen, (void*)"1"},
  {_LABEL_OPSCHRIFT_2, FunctieToevoegen, (void*)"2"},
  {_LABEL_OPSCHRIFT_3, FunctieToevoegen, (void*)"3"},
  {_LABEL_OPSCHRIFT_4, FunctieToevoegen, (void*)"4"},
  {_LABEL_OPSCHRIFT_5, FunctieToevoegen, (void*)"5"},
  {_LABEL_OPSCHRIFT_6, FunctieToevoegen, (void*)"6"},
  {_LABEL_OPSCHRIFT_7, FunctieToevoegen, (void*)"7"},
  {_LABEL_OPSCHRIFT_8, FunctieToevoegen, (void*)"8"},
  {_LABEL_OPSCHRIFT_9, FunctieToevoegen, (void*)"9"},
  {_LABEL_OPSCHRIFT_STER, FunctieBevestigen, nullptr},
  {_LABEL_OPSCHRIFT_0, FunctieToevoegen, (void*)"0"},
  {_LABEL_OPSCHRIFT_HEKJE, FunctieWissen, nullptr}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_MEMBRAAN_MATRIX_4x4
struct InvoerBuffer {
  char tekst[9];
  byte lengte;
};

InvoerBuffer buffer = {"", 0};

void FunctieToevoegen(void* argumenten) {
  const char* opschrift = (const char*)argumenten;
  if (buffer.lengte < 8) {
    buffer.tekst[buffer.lengte] = opschrift[0];
    buffer.lengte++;
    buffer.tekst[buffer.lengte] = '\0';
  }
  Screen->Print("Invoer:", buffer.tekst);
}

void FunctieBevestigen(void* argumenten) {
  (void)argumenten;
  Screen->Print("Bevestigd:", buffer.tekst, INPUT_TEST_WEERGAVE_MS);
  buffer.lengte = 0;
  buffer.tekst[0] = '\0';
}

void FunctieWissen(void* argumenten) {
  (void)argumenten;
  buffer.lengte = 0;
  buffer.tekst[0] = '\0';
  Screen->Print("Gewist", "");
}

const MappingTussenToetsaanslagEnUitTeVoerenFunctieMetArgumenten mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_1, FunctieToevoegen, (void*)"1"},
  {_LABEL_OPSCHRIFT_2, FunctieToevoegen, (void*)"2"},
  {_LABEL_OPSCHRIFT_3, FunctieToevoegen, (void*)"3"},
  {_LABEL_OPSCHRIFT_A, FunctieToevoegen, (void*)"A"},
  {_LABEL_OPSCHRIFT_4, FunctieToevoegen, (void*)"4"},
  {_LABEL_OPSCHRIFT_5, FunctieToevoegen, (void*)"5"},
  {_LABEL_OPSCHRIFT_6, FunctieToevoegen, (void*)"6"},
  {_LABEL_OPSCHRIFT_B, FunctieToevoegen, (void*)"B"},
  {_LABEL_OPSCHRIFT_7, FunctieToevoegen, (void*)"7"},
  {_LABEL_OPSCHRIFT_8, FunctieToevoegen, (void*)"8"},
  {_LABEL_OPSCHRIFT_9, FunctieToevoegen, (void*)"9"},
  {_LABEL_OPSCHRIFT_C, FunctieToevoegen, (void*)"C"},
  {_LABEL_OPSCHRIFT_STER, FunctieBevestigen, nullptr},
  {_LABEL_OPSCHRIFT_0, FunctieToevoegen, (void*)"0"},
  {_LABEL_OPSCHRIFT_HEKJE, FunctieWissen, nullptr},
  {_LABEL_OPSCHRIFT_D, FunctieToevoegen, (void*)"D"}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_TOUCH_TTP229_MATRIX_4x4
void TestFunctie(void* argumenten) {
  const char* opschrift = (const char*)argumenten;
  Screen->Print("Toets ingedrukt:", opschrift, INPUT_TEST_WEERGAVE_MS);
}

const MappingTussenToetsaanslagEnUitTeVoerenFunctieMetArgumenten mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_1, TestFunctie, (void*)"1"},
  {_LABEL_OPSCHRIFT_2, TestFunctie, (void*)"2"},
  {_LABEL_OPSCHRIFT_3, TestFunctie, (void*)"3"},
  {_LABEL_OPSCHRIFT_4, TestFunctie, (void*)"4"},
  {_LABEL_OPSCHRIFT_5, TestFunctie, (void*)"5"},
  {_LABEL_OPSCHRIFT_6, TestFunctie, (void*)"6"},
  {_LABEL_OPSCHRIFT_7, TestFunctie, (void*)"7"},
  {_LABEL_OPSCHRIFT_8, TestFunctie, (void*)"8"}
};
#elif KEYPAD_TYPE == KEYPAD_TYPE_DRUKKNOP_MATRIX_4x4
void TestFunctie(void* argumenten) {
  const char* opschrift = (const char*)argumenten;
  Screen->Print("Toets ingedrukt:", opschrift, INPUT_TEST_WEERGAVE_MS);
}

const MappingTussenToetsaanslagEnUitTeVoerenFunctieMetArgumenten mappingTestMenu[] = {
  {_LABEL_OPSCHRIFT_S1, TestFunctie, (void*)"S1"},
  {_LABEL_OPSCHRIFT_S2, TestFunctie, (void*)"S2"},
  {_LABEL_OPSCHRIFT_S3, TestFunctie, (void*)"S3"},
  {_LABEL_OPSCHRIFT_S4, TestFunctie, (void*)"S4"},
  {_LABEL_OPSCHRIFT_S5, TestFunctie, (void*)"S5"},
  {_LABEL_OPSCHRIFT_S6, TestFunctie, (void*)"S6"},
  {_LABEL_OPSCHRIFT_S7, TestFunctie, (void*)"S7"},
  {_LABEL_OPSCHRIFT_S8, TestFunctie, (void*)"S8"},
  {_LABEL_OPSCHRIFT_S9, TestFunctie, (void*)"S9"},
  {_LABEL_OPSCHRIFT_S10, TestFunctie, (void*)"S10"},
  {_LABEL_OPSCHRIFT_S11, TestFunctie, (void*)"S11"},
  {_LABEL_OPSCHRIFT_S12, TestFunctie, (void*)"S12"},
  {_LABEL_OPSCHRIFT_S13, TestFunctie, (void*)"S13"},
  {_LABEL_OPSCHRIFT_S14, TestFunctie, (void*)"S14"},
  {_LABEL_OPSCHRIFT_S15, TestFunctie, (void*)"S15"},
  {_LABEL_OPSCHRIFT_S16, TestFunctie, (void*)"S16"}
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
}

void loop() {
  Screen->Print("Input-test PCF8574 (met argumenten)", "druk een toets");
  Input->UitVoerenFunctieVolgensMappingMetToetsAanslag(true, mappingTestMenu);
}
