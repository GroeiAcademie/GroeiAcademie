// ============================================================================
// Extender: PCF8574, twee modules
// ============================================================================
// Test of twee PCF8574-modules elk apart werken: een pin van de ene module mag geen enkele pin van de andere wijzigen.
// De test zet elke pin laag en hoog: sluit daar niets op aan.
// ============================================================================
// Aansluiten (PCF8574-module 1, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//
//   P0 tot P7    blijven los,
//   INT          blijft los,
//
//   A0, A1 en A2 -> GND (adres 0x20).
//
// Aansluiten (PCF8574-module 2, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//
//   P0 tot P7    blijven los,
//   INT          blijft los,
//
//   A0           -> VCC,
//   A1 en A2     -> GND (adres 0x21).
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigPCF8574.h:  #define EXTENDER_PCF8574_AANTAL 2
//                                                #define I2C_ADDRESS_EXTENDER_PCF8574_1 0x20
//                                                #define I2C_ADDRESS_EXTENDER_PCF8574_2 0x21
//   src/Configuratie/UserConfig.h:               #define GEDEELDE_BUS_MIXED_PINS 1
//                                                #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_PCF8574_AANTAL < 2
  #error Zet EXTENDER_PCF8574_AANTAL in src/Configuratie/Extenders/ConfigPCF8574.h op 2 voor deze test.
#endif

#if !GEDEELDE_BUS_EXTENDER_GPIO_ACTIEF
  #error Zet GEDEELDE_BUS_MIXED_PINS in src/Configuratie/UserConfig.h op 1 voor deze test.
#endif

ExtenderPCF8574 extenderA(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
ExtenderPCF8574 extenderB(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 1);

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Digitale pinnen van de twee modules"));
  GA_SERIAL.println(F("4 = Afmelden"));
}

// Het niveau van pin index in een vast patroon: om de andere pin hoog, of net omgekeerd.
uint8_t GetPatternLevel(uint8_t index, bool inverted) {
  return ((index % 2 == 0) != inverted) ? HIGH : LOW;
}

// Alle pinnen van een module in een vast patroon zetten.
bool WritePattern(ExtenderPCF8574& extender, bool inverted) {
  bool gelukt = true;

  for (uint8_t index = 0; index < 8; index++) {
    gelukt = extender.SetExtenderPinMode(index, OUTPUT) && gelukt;
    gelukt = extender.WriteExtenderPin(index, GetPatternLevel(index, inverted)) && gelukt;
  }

  return gelukt;
}

// Staan alle pinnen van een module nog in dat patroon?
bool IsPatternUnchanged(ExtenderPCF8574& extender, bool inverted) {
  for (uint8_t index = 0; index < 8; index++) {
    if (extender.ReadExtenderPin(index) != GetPatternLevel(index, inverted)) {
      return false;
    }
  }

  return true;
}

// Elke pin van de ene module schakelen, en na elke stap alle pinnen van de andere nalezen.
bool TestOneModule(ExtenderPCF8574& activeExtender, ExtenderPCF8574& otherExtender) {
  bool allPinsCorrect = true;

  for (uint8_t round = 0; round < 2; round++) {
    const bool inverted = round == 1;
    const bool patternWritten = WritePattern(otherExtender, inverted);

    for (uint8_t index = 0; index < 8; index++) {
      const bool outputSet = activeExtender.SetExtenderPinMode(index, OUTPUT);
      const bool lowCorrect = activeExtender.WriteExtenderPin(index, LOW) && activeExtender.ReadExtenderPin(index) == LOW;
      const bool otherAfterLow = IsPatternUnchanged(otherExtender, inverted);
      const bool highCorrect = activeExtender.WriteExtenderPin(index, HIGH) && activeExtender.ReadExtenderPin(index) == HIGH;
      const bool otherAfterHigh = IsPatternUnchanged(otherExtender, inverted);
      const bool pinCorrect = patternWritten && outputSet && lowCorrect && highCorrect && otherAfterLow && otherAfterHigh;

      GA_SERIAL.print(F("Ronde "));
      GA_SERIAL.print(round + 1);
      GA_SERIAL.print(F(", P"));
      GA_SERIAL.print(index);
      GA_SERIAL.println(pinCorrect ? F(": OK") : F(": FOUT"));

      if (!pinCorrect) {
        allPinsCorrect = false;
      }
    }
  }

  return allPinsCorrect;
}

// Alle pinnen weer als ingang achterlaten.
bool SetAllInputs(ExtenderPCF8574& extender) {
  bool gelukt = true;

  for (uint8_t index = 0; index < 8; index++) {
    gelukt = extender.SetExtenderPinMode(index, INPUT) && gelukt;
  }

  return gelukt;
}

// Keuze 3: eerst module 1 schakelen en module 2 nalezen, daarna omgekeerd.
void TestTwoModules() {
  GA_SERIAL.println(F("Module 1 schakelt, module 2 mag niet wijzigen:"));
  const bool moduleACorrect = TestOneModule(extenderA, extenderB);
  ToonResultaat(F("Module 1"), moduleACorrect);

  GA_SERIAL.println(F("Module 2 schakelt, module 1 mag niet wijzigen:"));
  const bool moduleBCorrect = TestOneModule(extenderB, extenderA);
  ToonResultaat(F("Module 2"), moduleBCorrect);

  const bool inputsA = SetAllInputs(extenderA);
  const bool inputsB = SetAllInputs(extenderB);
  ToonResultaat(F("Alle pinnen weer als ingang"), inputsA && inputsB);

  ToonResultaat(F("RESULTAAT Twee modules"), moduleACorrect && moduleBCorrect && inputsA && inputsB);
}

// Keuze 2: Diagnose() van de twee componenten oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  extenderA.Diagnose();
  extenderB.Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 4.
void TestAfmelden() {
  const bool signedOffB = extenderB.afmelden();
  ToonResultaat(F("Module 2 afmelden"), signedOffB);

  const bool signedOffA = extenderA.afmelden();
  ToonResultaat(F("Module 1 afmelden"), signedOffA);

  ToonResultaat(F("RESULTAAT afmelden"), signedOffA && signedOffB);
  GA_SERIAL.println(F("Druk op de resetknop van het board om opnieuw te beginnen."));
}

// Alle fases van een module, elk met een eigen regel.
bool StartModule(const __FlashStringHelper* moduleName, ExtenderPCF8574& extender) {
  GA_SERIAL.println(moduleName);

  bool gelukt = extender.aanmelden();
  ToonResultaat(F("aanmelden"), gelukt);

  if (gelukt) {
    gelukt = extender.controleren();
    ToonResultaat(F("controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.inpluggen();
    ToonResultaat(F("inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.activeren();
    ToonResultaat(F("activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);
  return gelukt;
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  const unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif

  GA_SERIAL.println(F("TEST: Extender_PCF8574_TweeModules"));

  const bool startedA = StartModule(F("Module 1, adres 0x20"), extenderA);
  const bool startedB = StartModule(F("Module 2, adres 0x21"), extenderB);
  ToonResultaat(F("RESULTAAT"), startedA && startedB);

  if (startedA && startedB) {
    ShowHelp();
  }
}

void loop() {
  if (extenderA.actief && extenderB.actief && GA_SERIAL.available() > 0) {
    switch (GA_SERIAL.read()) {
      case '1': ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestTwoModules(); break;
      case '4': TestAfmelden(); break;
      default: break;
    }
  }
}
