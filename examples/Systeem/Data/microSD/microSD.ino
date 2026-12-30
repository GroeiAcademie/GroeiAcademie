// ============================================================================
// Data: microSD
// ============================================================================
// Test alle fases, schrijven, lezen, reserveren en de opname van Data microSD SPI, met een menu.
// Sluit één van de twee microSD-modules aan (beide gebruiken CS D8).
// ============================================================================
// Aansluiten (MicroSD Card Adapter: HW-125, UNO R4):
//   CS   -> D8 (DATA_LAYER_MICROSD_SPI_1_CS_PIN),
//   SCK  -> D13,
//   MOSI -> D11,
//   MISO -> D12,
//   VCC  -> 5V,
//   GND  -> GND.
//
// Of aansluiten (Adafruit Micro-SD Breakout board+, UNO R4):
//   5V   -> 5V,
//   3V   blijft los,
//   GND  -> GND,
//   CLK  -> D13 (SCK),
//   DO   -> D12 (MISO),
//   DI   -> D11 (MOSI),
//   CS   -> D8 (DATA_LAYER_MICROSD_SPI_1_CS_PIN),
//   CD   blijft los.
//
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define DATA_LAYER_CONFIG DATA_TYPE_MICROSD_SPI
//                                   #define DATA_LAYER_MICROSD_SPI_AANTAL 1
//                                   #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
//                                   #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if !((DATA_LAYER_CONFIG) & DATA_TYPE_MICROSD_SPI)
  #error Voeg DATA_TYPE_MICROSD_SPI toe aan DATA_LAYER_CONFIG voor deze test.
#endif

#if DATA_LAYER_MICROSD_SPI_AANTAL < 1
  #error Zet DATA_LAYER_MICROSD_SPI_AANTAL op minstens 1 voor deze test.
#endif

#ifdef DATA_LAYER_MICROSD_SPI_1_CS_EXTENDER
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
  GA_SERIAL.println(F("3 = Bestand test.txt opslaan en lezen"));
  GA_SERIAL.println(F("4 = Opname starten en stoppen"));
  GA_SERIAL.println(F("5 = Opslag reserveren en vrijgeven"));
  GA_SERIAL.println(F("6 = Afmelden"));
}

// Bij de start en met keuze 3.
void TestMicroSD() {
  struct DataMICROSDviaSPI* microSD = Data->MICROSDviaSPI[0];

  if (microSD == nullptr) {
    GA_SERIAL.println(F("microSD: FOUT"));
    return;
  }

  const char* const geschrevenTekst = "testing 1, 2, 3.";
  bool geschreven = false;
  String gelezenTekst;   // na het lezen: de laatste regel van het bestand

  File32 myFile = microSD->open("test.txt", O_RDWR | O_CREAT | O_AT_END);
  if (myFile) {
    geschreven = myFile.println(geschrevenTekst) > 0;
    geschreven = myFile.close() && geschreven;
  }

  if (!geschreven) {
    GA_SERIAL.println(F("Schrijven: FOUT"));
    return;
  }

  myFile = microSD->open("test.txt", O_RDONLY);
  if (myFile) {
    while (myFile.available()) {
      gelezenTekst = myFile.readStringUntil('\n');
      gelezenTekst.trim();
      GA_SERIAL.println(gelezenTekst);
    }
    myFile.close();
  } else {
    GA_SERIAL.println(F("Lezen: FOUT"));
    return;
  }

  GA_SERIAL.println(gelezenTekst == geschrevenTekst ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}

// Keuze 5: de opslag reserveren, zodat geen andere node ze tegelijk gebruikt.
void TestReservation() {
  if (Data->MICROSDviaSPI[0] == nullptr) {
    GA_SERIAL.println(F("microSD: niet aangesloten"));
    return;
  }

  const bool reserved = Data->MICROSDviaSPI[0]->ReserveerRuntime(Data);
  ToonResultaat(F("ReserveerRuntime"), reserved);

  const bool owner = Data->MICROSDviaSPI[0]->IsRuntimeEigenaar(Data);
  ToonResultaat(F("IsRuntimeEigenaar"), owner);

  const bool access = Data->MICROSDviaSPI[0]->RuntimeToegang(Data);
  ToonResultaat(F("RuntimeToegang"), access);

  const bool released = Data->MICROSDviaSPI[0]->VrijgevenRuntime(Data);
  ToonResultaat(F("VrijgevenRuntime"), released);

  ToonResultaat(F("RESULTAAT reserveren"), reserved && owner && access && released);
}

// Keuze 4: de opname starten en stoppen. Metingen opnemen en teruglezen: microSD_StartStopRead.ino.
void TestRecording() {
  Data->RecordingStart();
  const bool started = Data->recordingActief;
  ToonResultaat(F("RecordingStart"), started);

  const bool stopped = Data->RecordingStop();
  ToonResultaat(F("RecordingStop"), stopped);

  // StreamingStart() start ook de opname op microSD.
  Data->StreamingStart();
  const bool streamingStarted = Data->recordingActief;
  ToonResultaat(F("StreamingStart"), streamingStarted);

  const bool stoppedAgain = Data->RecordingStop();
  Data->StreamingStop();
  const bool streamingStopped = !Data->streamingActief && !Data->recordingActief;
  ToonResultaat(F("StreamingStop en RecordingStop"), stoppedAgain && streamingStopped);

  ToonResultaat(F("RESULTAAT opname starten en stoppen"), started && stopped && streamingStarted && stoppedAgain && streamingStopped);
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

#ifdef DATA_LAYER_MICROSD_SPI_1_CS_EXTENDER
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

  GA_SERIAL.println(F("TEST: microSD"));

#ifdef DATA_LAYER_MICROSD_SPI_1_CS_EXTENDER
#if EXTENDER_PCF8574_AANTAL > 0
  if (DATA_LAYER_MICROSD_SPI_1_CS_EXTENDER == GedeeldeBusComponent::DIGITAL_PINS_PCF8574) extenderCS = GedeeldeBusNewComponent<ExtenderPCF8574>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, I2C_ADDRESS_EXTENDER_PCF8574_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8574_1_INT);
#endif

#if EXTENDER_PCF8575_AANTAL > 0
  if (DATA_LAYER_MICROSD_SPI_1_CS_EXTENDER == GedeeldeBusComponent::DIGITAL_PINS_PCF8575) extenderCS = GedeeldeBusNewComponent<ExtenderPCF8575>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8575, I2C_ADDRESS_EXTENDER_PCF8575_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8575_1_INT);
#endif

#if EXTENDER_MCP23017_AANTAL > 0
  if (DATA_LAYER_MICROSD_SPI_1_CS_EXTENDER == GedeeldeBusComponent::DIGITAL_PINS_MCP23017) extenderCS = GedeeldeBusNewComponent<ExtenderMCP23017>(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23017, I2C_ADDRESS_EXTENDER_MCP23017_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_MCP23017_1_INTA, EXTENDER_MCP23017_1_INTB, EXTENDER_MCP23017_1_RESET);
#endif

  ToonResultaat(F("Extender voor CS"), extenderCS != nullptr);
#endif

  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>();
  ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);

  if (Data != nullptr) {
    TestMicroSD();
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
      case '3': TestMicroSD(); break;
      case '4': TestRecording(); break;
      case '5': TestReservation(); break;
      case '6': TestAfmelden(); break;
      default: break;
    }
  }
}
