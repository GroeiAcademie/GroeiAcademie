// ============================================================================
// Data: FRAM, met de module MB85RC256V
// ============================================================================
// Basis-lifecycletest voor Data FRAM I2C met MB85RC256V.
// Test alle fases, schrijven en lezen van Data FRAM I2C met MB85RC256V, met een menu.
// ============================================================================
// Aansluiten (MB85RC256V-module, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   A0, A1 en A2 -> GND (adres 0x50),
//   WP           -> GND (schrijven toegelaten).
//
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define DATA_LAYER_CONFIG DATA_TYPE_FRAM_I2C
//                                   #define DATA_LAYER_FRAM_I2C_1_I2C_ADDRESS 0x50
//                                   #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if !((DATA_LAYER_CONFIG) & DATA_TYPE_FRAM_I2C)
  #error Voeg DATA_TYPE_FRAM_I2C toe aan DATA_LAYER_CONFIG voor deze test.
#endif

#if DATA_LAYER_FRAM_I2C_AANTAL < 1
  #error Zet DATA_LAYER_FRAM_I2C_AANTAL op minstens 1 voor deze test.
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
void TestFRAM() {
  if (Data->FRAMviaI2C[0] == nullptr) {
    GA_SERIAL.println(F("FRAM I2C: FOUT"));
    return;
  }

  GA_SERIAL.print(F("Grootte bytes: "));
  GA_SERIAL.println(Data->FRAMviaI2C[0]->getSizeBytes());

  if (Data->FRAMviaI2C[0]->getSizeBytes() != FRAM_MB85RC256V) {
    GA_SERIAL.println(F("Grootte: FOUT"));
    return;
  }

  // Zoals een sensor: voor en na de toegang de runtimecontrole.
  const bool available = Data->FRAMviaI2C[0]->ComponentBeschikbaarTijdensRuntime();
  ToonResultaat(F("ComponentBeschikbaarTijdensRuntime"), available);

  const uint8_t geschrevenWaarde = 123;
  Data->FRAMviaI2C[0]->write8(0, geschrevenWaarde);
  const int schrijfStatus = Data->FRAMviaI2C[0]->lastError();

  if (schrijfStatus != FRAM_OK) {
    GA_SERIAL.print(F("Schrijven: FOUT "));
    GA_SERIAL.println(schrijfStatus);
    return;
  }

  const uint8_t gelezenWaarde = Data->FRAMviaI2C[0]->read8(0);
  const int leesStatus = Data->FRAMviaI2C[0]->lastError();

  if (leesStatus != FRAM_OK) {
    GA_SERIAL.print(F("Lezen: FOUT "));
    GA_SERIAL.println(leesStatus);
    return;
  }

  GA_SERIAL.print(F("Geschreven: "));
  GA_SERIAL.println(geschrevenWaarde);
  GA_SERIAL.print(F("Gelezen: "));
  GA_SERIAL.println(gelezenWaarde);
  const bool accessSucceeded = Data->FRAMviaI2C[0]->ResultaatComponentToegangTijdensRuntimeVerwerken(gelezenWaarde == geschrevenWaarde);
  ToonResultaat(F("ResultaatComponentToegangTijdensRuntimeVerwerken"), accessSucceeded);
  GA_SERIAL.println(available && accessSucceeded && gelezenWaarde == geschrevenWaarde ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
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

  GA_SERIAL.println(F("TEST: MB85RC256V"));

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
      case '3': TestFRAM(); break;
      case '4': TestAfmelden(); break;
      default: break;
    }
  }
}
