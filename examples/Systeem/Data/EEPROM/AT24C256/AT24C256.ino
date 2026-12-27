// ============================================================================
// Data: EEPROM, met de module AT24C256
// ============================================================================
// Basis-lifecycletest voor Data EEPROM: EEPROM I2C en/of EEPROM NATIVE (native EEPROM van het board).
// Test alle fases, schrijven en lezen van Data EEPROM: EEPROM I2C en/of EEPROM NATIVE (native EEPROM van het board), met een menu.
// ============================================================================
// EEPROM I2C: chip uit de 24LC/AT24C-familie met 2 adresbytes (AT24C32 tot AT24C512, bv. AT24C256), library I2C_eeprom.
// Aansluiten (EEPROM-module, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   A0, A1 en A2 -> GND (adres 0x50),
//   WP           -> GND.
// ============================================================================

#include <GroeiAcademie.h>

#if !((DATA_LAYER_CONFIG) & (DATA_TYPE_EEPROM_I2C | DATA_TYPE_EEPROM_NATIVE))
  #error Voeg DATA_TYPE_EEPROM_I2C en/of DATA_TYPE_EEPROM_NATIVE toe aan DATA_LAYER_CONFIG voor deze test.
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

// Keuze 3.
void TestEEPROM() {
  const uint8_t geschrevenWaarde = 123;

#if ((DATA_LAYER_CONFIG) & DATA_TYPE_EEPROM_I2C)
  if (Data->EEPROMviaI2C[0] == nullptr) {
    GA_SERIAL.println(F("EEPROM I2C: FOUT"));
    return;
  }

  // Zoals een sensor: voor en na de toegang de runtimecontrole.
  const bool available = Data->EEPROMviaI2C[0]->ComponentBeschikbaarTijdensRuntime();
  ToonResultaat(F("ComponentBeschikbaarTijdensRuntime"), available);

  const int schrijfStatus = Data->EEPROMviaI2C[0]->writeByte(0, geschrevenWaarde);

  if (schrijfStatus != 0) {
    GA_SERIAL.print(F("Schrijven: FOUT "));
    GA_SERIAL.println(schrijfStatus);
    return;
  }

  const uint8_t gelezenWaarde = Data->EEPROMviaI2C[0]->readByte(0);

  GA_SERIAL.print(F("EEPROM I2C geschreven: "));
  GA_SERIAL.println(geschrevenWaarde);
  GA_SERIAL.print(F("EEPROM I2C gelezen: "));
  GA_SERIAL.println(gelezenWaarde);
  const bool accessSucceeded = Data->EEPROMviaI2C[0]->ResultaatComponentToegangTijdensRuntimeVerwerken(gelezenWaarde == geschrevenWaarde);
  ToonResultaat(F("ResultaatComponentToegangTijdensRuntimeVerwerken"), accessSucceeded);
  GA_SERIAL.println(available && accessSucceeded && gelezenWaarde == geschrevenWaarde ? F("RESULTAAT EEPROM I2C: OK") : F("RESULTAAT EEPROM I2C: FOUT"));
#endif

#if ((DATA_LAYER_CONFIG) & DATA_TYPE_EEPROM_NATIVE)
  Data->WriteNativeEEPROM(0, geschrevenWaarde);
  const uint8_t readNative = Data->ReadNativeEEPROM(0);   // gelezen waarde uit de native EEPROM

  GA_SERIAL.print(F("EEPROM NATIVE geschreven: "));
  GA_SERIAL.println(geschrevenWaarde);
  GA_SERIAL.print(F("EEPROM NATIVE gelezen: "));
  GA_SERIAL.println(readNative);
  GA_SERIAL.println(readNative == geschrevenWaarde ? F("RESULTAAT EEPROM NATIVE: OK") : F("RESULTAAT EEPROM NATIVE: FOUT"));
#endif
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

  GA_SERIAL.println(F("TEST: AT24C256"));

  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>();
  ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);

  if (Data != nullptr) {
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
