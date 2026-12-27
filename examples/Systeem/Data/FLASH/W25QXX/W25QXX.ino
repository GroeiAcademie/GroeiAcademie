// ============================================================================
// Data: FLASH, met de module W25QXX
// ============================================================================
// Basis-lifecycletest voor Data FLASH SPI.
// Test alle fases, wissen, schrijven, lezen, reserveren en de opname van Data FLASH SPI, met een menu.
// ============================================================================
// Aansluiten (FLASH W25-module, UNO R4):
//   VCC  -> 3,3V,
//   CS   -> D10 (DATA_LAYER_FLASH_SPI_1_CS_PIN),
//   DO   -> D12 (MISO),
//   GND  -> GND,
//   CLK  -> D13 (SCK),
//   DI   -> D11 (MOSI).
//
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define DATA_LAYER_CONFIG DATA_TYPE_FLASH_SPI
//                                   #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//                                   #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if !((DATA_LAYER_CONFIG) & DATA_TYPE_FLASH_SPI)
  #error Voeg DATA_TYPE_FLASH_SPI toe aan DATA_LAYER_CONFIG voor deze test.
#endif

#if DATA_LAYER_FLASH_SPI_AANTAL < 1
  #error Zet DATA_LAYER_FLASH_SPI_AANTAL op minstens 1 voor deze test.
#endif

#ifdef DATA_LAYER_FLASH_SPI_1_CS_EXTENDER
// CS via een Extender: de gekozen Extender moet werken vóór Data.
GedeeldeBusNode* extenderCS = nullptr;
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
  GA_SERIAL.println(F("3 = Eerste sector wissen, data opslaan en lezen"));
  GA_SERIAL.println(F("4 = Opname starten en stoppen"));
  GA_SERIAL.println(F("5 = Opslag reserveren en vrijgeven"));
  GA_SERIAL.println(F("6 = Afmelden"));
}

// Keuze 3.
void TestFLASH() {
  if (Data->FLASHviaSPI[0] == nullptr) {
    GA_SERIAL.println(F("FLASH: FOUT"));
    return;
  }

  const int geschrevenWaarde = 123;

  if (!Data->FLASHviaSPI[0]->eraseSector(0)) {
    GA_SERIAL.println(F("Wissen: FOUT"));
    return;
  }

  const uint32_t adres = 0;
  if (Data->FLASHviaSPI[0]->writeBuffer(adres, reinterpret_cast<const uint8_t*>(&geschrevenWaarde), sizeof(geschrevenWaarde)) != sizeof(geschrevenWaarde)) {
    GA_SERIAL.println(F("Schrijven: FOUT"));
    return;
  }

  int gelezenWaarde = 0;
  if (Data->FLASHviaSPI[0]->readBuffer(adres, reinterpret_cast<uint8_t*>(&gelezenWaarde), sizeof(gelezenWaarde)) != sizeof(gelezenWaarde)) {
    GA_SERIAL.println(F("Lezen: FOUT"));
    return;
  }

  GA_SERIAL.print(F("Geschreven: "));
  GA_SERIAL.println(geschrevenWaarde);
  GA_SERIAL.print(F("Gelezen: "));
  GA_SERIAL.println(gelezenWaarde);

  GA_SERIAL.println(gelezenWaarde == geschrevenWaarde ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}

// Keuze 5: de opslag reserveren, zodat geen andere node ze tegelijk gebruikt.
void TestReservation() {
  if (Data->FLASHviaSPI[0] == nullptr) {
    GA_SERIAL.println(F("FLASH: niet aangesloten"));
    return;
  }

  const bool reserved = Data->FLASHviaSPI[0]->ReserveerRuntime(Data);
  ToonResultaat(F("ReserveerRuntime"), reserved);

  const bool owner = Data->FLASHviaSPI[0]->IsRuntimeEigenaar(Data);
  ToonResultaat(F("IsRuntimeEigenaar"), owner);

  const bool access = Data->FLASHviaSPI[0]->RuntimeToegang(Data);
  ToonResultaat(F("RuntimeToegang"), access);

  const bool released = Data->FLASHviaSPI[0]->VrijgevenRuntime(Data);
  ToonResultaat(F("VrijgevenRuntime"), released);

  ToonResultaat(F("RESULTAAT reserveren"), reserved && owner && access && released);
}

// Keuze 4: de opname starten en stoppen. Metingen opnemen en teruglezen: W25QXX_StartStopRead.ino.
void TestStreaming() {
  // StreamingStart() zoekt de eerste vrije plaats op de hele chip: dat kan lang duren.
  GA_SERIAL.println(F("FLASH: vrije plaats zoeken, even wachten..."));
  Data->StreamingStart();
  const bool started = Data->flashStreamingStarted[0];
  ToonResultaat(F("StreamingStart"), started);

  Data->StreamingStop();
  const bool stopped = !Data->streamingActief && !Data->streamingWriteFailed;
  ToonResultaat(F("StreamingStop zonder schrijffout"), stopped);

  ToonResultaat(F("RESULTAAT opname starten en stoppen"), started && stopped);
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

// Keuze 6.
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

#ifdef DATA_LAYER_FLASH_SPI_1_CS_EXTENDER
  if (extenderCS != nullptr) {
    const bool extenderSignedOff = extenderCS->afmelden();
    ToonResultaat(F("Extender voor CS afmelden"), extenderSignedOff);
    gelukt = gelukt && extenderSignedOff;

    if (extenderSignedOff) {
      // afmelden() heeft de Extender verwijderd.
      extenderCS = nullptr;
    }
  }
#endif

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

  GA_SERIAL.println(F("TEST: W25QXX"));

#ifdef DATA_LAYER_FLASH_SPI_1_CS_EXTENDER
#if EXTENDER_PCF8574_AANTAL > 0
  if (DATA_LAYER_FLASH_SPI_1_CS_EXTENDER == GedeeldeBusComponent::DIGITAL_PINS_PCF8574) extenderCS = GedeeldeBusNewComponent<ExtenderPCF8574>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, I2C_ADDRESS_EXTENDER_PCF8574_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8574_1_INT);
#endif

#if EXTENDER_PCF8575_AANTAL > 0
  if (DATA_LAYER_FLASH_SPI_1_CS_EXTENDER == GedeeldeBusComponent::DIGITAL_PINS_PCF8575) extenderCS = GedeeldeBusNewComponent<ExtenderPCF8575>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8575, I2C_ADDRESS_EXTENDER_PCF8575_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8575_1_INT);
#endif

#if EXTENDER_MCP23017_AANTAL > 0
  if (DATA_LAYER_FLASH_SPI_1_CS_EXTENDER == GedeeldeBusComponent::DIGITAL_PINS_MCP23017) extenderCS = GedeeldeBusNewComponent<ExtenderMCP23017>(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23017, I2C_ADDRESS_EXTENDER_MCP23017_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_MCP23017_1_INTA, EXTENDER_MCP23017_1_INTB, EXTENDER_MCP23017_1_RESET);
#endif

  ToonResultaat(F("Extender voor CS"), extenderCS != nullptr);
#endif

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
      case '3': TestFLASH(); break;
      case '4': TestStreaming(); break;
      case '5': TestReservation(); break;
      case '6': TestAfmelden(); break;
      default: break;
    }
  }
}
