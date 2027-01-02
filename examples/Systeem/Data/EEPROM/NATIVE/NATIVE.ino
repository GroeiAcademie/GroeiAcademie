// ============================================================================
// Data: EEPROM, de native EEPROM van het board
// ============================================================================
// Test alle fases, schrijven en lezen van de native EEPROM van het board, met een menu.
// Niet op de UNO Q: dat board heeft geen native EEPROM in de core.
// ============================================================================
// Aansluiten: geen aansluitingen.
//
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define DATA_LAYER_CONFIG DATA_TYPE_EEPROM_NATIVE
//                                   #define DATA_LAYER_EEPROM_NATIVE_SIZE 16
//                                   #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if !((DATA_LAYER_CONFIG) & DATA_TYPE_EEPROM_NATIVE)
  #error Voeg DATA_TYPE_EEPROM_NATIVE toe aan DATA_LAYER_CONFIG voor deze test.
#endif

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Data opslaan en lezen"));
  GA_SERIAL.println(F("4 = Afmelden"));
}

// Bij de start en met keuze 3.
void TestEEPROM() {
  const uint8_t geschrevenWaarde = 123;

  // Eerst een andere waarde, zodat de 123 van een vorige test niet als bewijs telt.
  const uint8_t otherValue = 45;
  Data->WriteNativeEEPROM(0, otherValue);
  const bool otherValueOK = Data->ReadNativeEEPROM(0) == otherValue;
  ToonResultaat(F("Eerst 45 schrijven en lezen"), otherValueOK);

  Data->WriteNativeEEPROM(0, geschrevenWaarde);
  const uint8_t readNative = Data->ReadNativeEEPROM(0);   // gelezen waarde uit de native EEPROM

  GA_SERIAL.print(F("EEPROM NATIVE geschreven: "));
  GA_SERIAL.println(geschrevenWaarde);
  GA_SERIAL.print(F("EEPROM NATIVE gelezen: "));
  GA_SERIAL.println(readNative);
  GA_SERIAL.println(otherValueOK && readNative == geschrevenWaarde ? F("RESULTAAT EEPROM NATIVE: OK") : F("RESULTAAT EEPROM NATIVE: FOUT"));
}

// Keuze 2: Diagnose() van het component oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  if (Data != nullptr) Data->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 4.
void TestAfmelden() {
  bool gelukt = true;

  if (Data != nullptr) {
    const bool dataSignedOff = Data->afmelden();
    ToonResultaat(F("Data afmelden"), dataSignedOff);
    gelukt = gelukt && dataSignedOff;

    if (dataSignedOff) {
      // afmelden() heeft Data verwijderd.
      Data = nullptr;
    }
  }

  ToonResultaat(F("RESULTAAT afmelden"), gelukt);
  GA_SERIAL.println(F("Druk op de resetknop van het board om opnieuw te beginnen."));
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  const unsigned long startTijd = millis();
  while (!GA_SERIAL && millis() - startTijd < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif

  GA_SERIAL.println(F("TEST: NATIVE"));

  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>();
  ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);

  if (Data != nullptr) {
    TestEEPROM();
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (Data != nullptr && GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());

    switch (choice) {
      case '1': ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestEEPROM(); break;
      case '4': TestAfmelden(); break;
      default: break;
    }
  }
}
