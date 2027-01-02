// ============================================================================
// Hardwaretest: het keypad schakelt het relais
// ============================================================================
// Test of een toets van het keypad het relais schakelt. Het contact zelf wordt nagelezen.
// Gebruik een relaismodule die schakelt bij HIGH. Sluit nooit netspanning aan.
// ============================================================================
// Aansluiten (PCF8574-module voor het keypad, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//
//   P0           -> toets 2 van het keypad,
//   P1           -> toets 1 van het keypad,
//   P2           -> toets 4 van het keypad,
//   P3           -> toets 3 van het keypad,
//   P4 tot P7    blijven los,
//   INT          blijft los,
//
//   A0, A1 en A2 -> GND (adres 0x20).
//
// Aansluiten (membraankeypad met 4 toetsen, KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4):
//   toets 1 -> P1 van de PCF8574,
//   toets 2 -> P0 van de PCF8574,
//   toets 3 -> P3 van de PCF8574,
//   toets 4 -> P2 van de PCF8574,
//   GND     -> GND.
//
// Aansluiten (1-kanaals relaismodule, UNO R4):
//   IN   -> D6,
//   +    -> 5V,
//   -    -> GND.
//
// Relaiscontact (alleen spanningsvrij, geen netspanning):
//   COM  -> GND,
//   NO   -> D2.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
// ============================================================================
// Configuratie:
//   src/Configuratie/UserConfig.h:              #define INPUT_KANAAL_CONFIG INPUT_TYPE_PCF8574
//                                               #define KEYPAD_TYPE KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4
//                                               #define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_SERIAL
//                                               #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/Sturingen/ConfigRelais.h:  #define STURING_RELAIS_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>

#if !((INPUT_KANAAL_CONFIG) & INPUT_TYPE_PCF8574)
  #error Zet INPUT_KANAAL_CONFIG in src/Configuratie/UserConfig.h op INPUT_TYPE_PCF8574 voor deze test.
#endif

#if !((SCREEN_OUTPUT_CONFIG) & SCREEN_TYPE_SERIAL)
  #error Zet SCREEN_OUTPUT_CONFIG in src/Configuratie/UserConfig.h op SCREEN_TYPE_SERIAL voor deze test.
#endif

#if STURING_RELAIS_AANTAL == 0
  #error Zet STURING_RELAIS_AANTAL in src/Configuratie/Sturingen/ConfigRelais.h op 1 voor deze test.
#endif

Relais* relais = nullptr;
bool startGelukt = false;

// INPUT_PULLUP: contact open = HIGH, contact gesloten = LOW.
const uint8_t contactPin = NativeArduinoPinVan(HardwareResourcePin::NP_D2);

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Input schakelt het relais"));
  GA_SERIAL.println(F("4 = Afmelden"));
}

// Heeft de tester een toets ingedrukt? Het regeleinde van de Serial Monitor telt niet mee.
bool StopRequested() {
  while (GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());

    if (choice != '\r' && choice != '\n') {
      return true;
    }
  }

  return false;
}

// Welke toets van het keypad is ingedrukt? 0 = geen.
char ReadKeypad() {
  const InputResultaat invoer = Input->OpvragenHuidigeToetsAanslag(false);

  if (invoer.inputKanaal == InputKanaal::NONE || invoer.opschriftToetsAanslag == nullptr) {
    return 0;
  }

  return invoer.opschriftToetsAanslag[0];
}

// Keuze 3: toets 1 zet het relais aan, toets 2 uit. Het contact zelf wordt nagelezen.
void TestInputRelais() {
  bool closedOK = false;
  bool openOK = false;

  bool gelukt = relais->setRelayStatusOnOff(false);
  delay(80);
  gelukt = gelukt && digitalRead(contactPin) == HIGH;
  ToonResultaat(F("Relais uit, contact open"), gelukt);

  GA_SERIAL.println(F("JIJ: druk op het keypad eerst toets 1 (relais aan) en daarna toets 2 (relais uit). Je hebt 60 seconden."));
  const unsigned long startMS = millis();

  while (gelukt && !openOK && millis() - startMS < 60000UL && !StopRequested()) {
    const char key = ReadKeypad();

    if (key == '1' && !closedOK) {
      const bool written = relais->setRelayStatusOnOff(true);
      delay(80);
      closedOK = written && digitalRead(contactPin) == LOW;
      ToonResultaat(F("Toets 1, contact gesloten"), closedOK);
      gelukt = closedOK;
    }

    if (key == '2' && closedOK) {
      const bool written = relais->setRelayStatusOnOff(false);
      delay(80);
      openOK = written && digitalRead(contactPin) == HIGH;
      ToonResultaat(F("Toets 2, contact open"), openOK);
      gelukt = openOK;
    }

    yield();
  }

  // Wat er ook gebeurde: op het einde moet het relais uit zijn, en dat wordt nagelezen.
  const bool endWritten = relais->setRelayStatusOnOff(false);
  delay(80);
  const bool endOpen = endWritten && digitalRead(contactPin) == HIGH;
  ToonResultaat(F("Relais uit op het einde, contact open"), endOpen);
  gelukt = gelukt && endOpen;

  if (gelukt && !openOK) {
    GA_SERIAL.println(F("RESULTAAT Input schakelt het relais: NIET GETEST, toets 1 of toets 2 niet ontvangen"));
  } else {
    ToonResultaat(F("RESULTAAT Input schakelt het relais"), gelukt && closedOK && openOK);
  }
}

// Keuze 2: Diagnose() van de componenten oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  relais->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 4: eerst wat op een Extender zit, daarna de Extender zelf.
void TestAfmelden() {
  const bool relaisSignedOff = relais->afmelden();
  ToonResultaat(F("Relais afmelden"), relaisSignedOff);

  const bool inputSignedOff = static_cast<GedeeldeBusNode*>(Input)->afmelden();
  ToonResultaat(F("Input afmelden"), inputSignedOff);

  const bool screenSignedOff = static_cast<GedeeldeBusNode*>(Screen)->afmelden();
  ToonResultaat(F("Screen afmelden"), screenSignedOff);

  ToonResultaat(F("RESULTAAT afmelden"), relaisSignedOff && inputSignedOff && screenSignedOff);
  startGelukt = false;
  GA_SERIAL.println(F("Druk op de resetknop van het board om opnieuw te beginnen."));
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  const unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif

  GA_SERIAL.println(F("TEST: Hardwaretest_InputRelais"));
  pinMode(contactPin, INPUT_PULLUP);

  Screen = GedeeldeBusNewComponent<struct Screen>();
  ToonResultaat(F("Screen aanmelden/controleren/inpluggen/activeren"), Screen != nullptr);

  Input = GedeeldeBusNewComponent<struct Input>();
  ToonResultaat(F("Input aanmelden/controleren/inpluggen/activeren"), Input != nullptr);

  relais = GedeeldeBusNewComponent<Relais>(&Native, static_cast<uint8_t>(HardwareResourcePin::NP_D6), HIGH);
  ToonResultaat(F("Relais aanmelden/controleren/inpluggen/activeren"), relais != nullptr);

  startGelukt = Screen != nullptr && Input != nullptr && relais != nullptr;
  ToonResultaat(F("LEVENSCYCLUS"), startGelukt);

  if (startGelukt) {
    ShowHelp();
  }
}

void loop() {
  if (startGelukt && GA_SERIAL.available() > 0) {
    switch (GA_SERIAL.read()) {
      case '1': ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestInputRelais(); break;
      case '4': TestAfmelden(); break;
      default: break;
    }
  }
}
