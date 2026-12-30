// ============================================================================
// Data: FLASH, met de module W25QXX: starten, stoppen, opnieuw starten en teruglezen
// ============================================================================
// Test de volledige opnameketen van de FLASH in één sketch.
// Stap 1: StreamingStart(), metingen, StreamingStop(), de laatste meting teruglezen met StreamingRead().
// Stap 2: opnieuw StreamingStart() op dezelfde chip, metingen, StreamingStop().
// Stap 3: de laatste meting van stap 2 teruglezen met StreamingRead().
// RESULTAAT: OK alleen als de FLASH-chip startte, elke meting lukte, er geen schrijffout was en elke teruglezing de laatste meting teruggaf.
// Dat bewijst geen duurzame opslag na een herstart.
// Geeft de sensor in stap 1 en stap 2 dezelfde waarde, dan bewijst stap 3 de opslag, maar niet dat de tweede opname nieuw is.
//
// Aansluiten (FLASH W25QXX-module, UNO R4):
//   VCC  -> 3,3V,
//   CS   -> D10 (DATA_LAYER_FLASH_SPI_1_CS_PIN),
//   DO   -> D12 (MISO),
//   GND  -> GND,
//   CLK  -> D13 (SCK),
//   DI   -> D11 (MOSI).
//
// Aansluiten (ADS1115-module, UNO R4):
//   VDD  -> 5V,
//   GND  -> GND,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   ADDR -> GND (adres 0x48),
//   ALRT blijft los,
//   A0   -> RFP602 sensor 1 (spanningsdeler),
//   A1   -> RFP602 sensor 2 (spanningsdeler).
//
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define DATA_LAYER_CONFIG DATA_TYPE_FLASH_SPI
//   src/Configuratie/UserConfig.h:  #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//                                   #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/Sensoren/ConfigFsrRfp.h:  #define FSR_RFP_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1 8   (alleen voor keuze 4)
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS1115_AANTAL == 0
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1: FsrRfp meet via een ADS1115-Extender.
#endif

ExtenderADS1115 extenderADS1115(&Native, GedeeldeBusComponent::ADC_ADS1115, I2C_ADDRESS_EXTENDER_ADS1115_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_ADS1115_1_ALERT_RDY, HardwareResourceToegang::GEDEELD);

#if !((DATA_LAYER_CONFIG) & DATA_TYPE_FLASH_SPI)
  #error Voeg DATA_TYPE_FLASH_SPI toe aan DATA_LAYER_CONFIG voor deze test.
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
  GA_SERIAL.println(F("3 = Data twee keer opslaan en lezen"));
  GA_SERIAL.println(F("4 = Geheugen: data opslaan en lezen"));
  GA_SERIAL.println(F("5 = Afmelden"));
}

// Een geslaagde meting. false = geen geldige meting.
bool ReadOneMeasurement() {
  int32_t waarde = 0;
  return sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[0], waarde);
}

// Bij de start en met keuze 3.
void TestDataFLASH() {
  bool gelukt = true;
  int32_t lastMeasuredValue = 0;   // de laatste geslaagde meting
  SensorQueueOrStack readBackChannel;   // de kopie die Data vult bij het teruglezen

  // Stap 1: eerste opname.
  Data->StreamingStart();
  ToonResultaat(F("Stap 1: StreamingStart"), Data->streamingActief);
  gelukt = gelukt && Data->streamingActief;
  ToonResultaat(F("Stap 1: StreamingStart: FLASH-chip gestart"), Data->flashStreamingStarted[0]);
  gelukt = gelukt && Data->flashStreamingStarted[0];
  // Vijf metingen van sensor 1; de sensor geeft ze door aan Data.
  // Elke meting moet lukken; de laatste wordt daarna teruggelezen.
  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[0], lastMeasuredValue)) gelukt = false;
    delay(20);
  }
  Data->StreamingStop();
  ToonResultaat(F("Stap 1: StreamingStop"), !Data->streamingActief);
  gelukt = gelukt && !Data->streamingActief;
  // Na de stop moet alles in de FLASH staan, niet meer in de buffer in RAM.
  ToonResultaat(F("Stap 1: geen schrijffout"), !Data->streamingWriteFailed);
  gelukt = gelukt && !Data->streamingWriteFailed;
  // Teruglezen via Data, in een kopie van channel 1 met een andere waarde.
  // Alleen een gevonden record geeft dan de laatste meting terug.
  readBackChannel = sensorFsrRfpSet1->QueueOrStack[0];
  readBackChannel.lastValue = static_cast<int>(lastMeasuredValue) + 1;
  if (Data->StreamingRead(*sensorFsrRfpSet1, 1, readBackChannel) && readBackChannel.lastValue == static_cast<int>(lastMeasuredValue)) {
    GA_SERIAL.println(F("Stap 1: StreamingRead = laatste meting: OK"));
  } else {
    GA_SERIAL.println(F("Stap 1: StreamingRead = laatste meting: FOUT"));
    gelukt = false;
  }

  // Stap 2: opnieuw starten op dezelfde chip; de nieuwe opname komt achter de vorige.
  Data->StreamingStart();
  ToonResultaat(F("Stap 2: StreamingStart opnieuw"), Data->streamingActief);
  gelukt = gelukt && Data->streamingActief;
  ToonResultaat(F("Stap 2: StreamingStart opnieuw: FLASH-chip gestart"), Data->flashStreamingStarted[0]);
  gelukt = gelukt && Data->flashStreamingStarted[0];
  // Vijf metingen van sensor 1; de sensor geeft ze door aan Data.
  // Elke meting moet lukken; de laatste wordt daarna teruggelezen.
  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[0], lastMeasuredValue)) gelukt = false;
    delay(20);
  }
  Data->StreamingStop();
  ToonResultaat(F("Stap 2: StreamingStop"), !Data->streamingActief);
  gelukt = gelukt && !Data->streamingActief;
  // Na de stop moet alles in de FLASH staan, niet meer in de buffer in RAM.
  ToonResultaat(F("Stap 2: geen schrijffout"), !Data->streamingWriteFailed);
  gelukt = gelukt && !Data->streamingWriteFailed;

  // Stap 3: teruglezen na het stoppen; nu moet de laatste meting van stap 2 terugkomen.
  // Teruglezen via Data, in een kopie van channel 1 met een andere waarde.
  // Alleen een gevonden record geeft dan de laatste meting terug.
  readBackChannel = sensorFsrRfpSet1->QueueOrStack[0];
  readBackChannel.lastValue = static_cast<int>(lastMeasuredValue) + 1;
  if (Data->StreamingRead(*sensorFsrRfpSet1, 1, readBackChannel) && readBackChannel.lastValue == static_cast<int>(lastMeasuredValue)) {
    GA_SERIAL.println(F("Stap 3: StreamingRead = laatste meting: OK"));
  } else {
    GA_SERIAL.println(F("Stap 3: StreamingRead = laatste meting: FOUT"));
    gelukt = false;
  }

  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}

// Keuze 4: een meting via Data in het geheugen opslaan en teruglezen.
void TestDataDirect() {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE && FSR_RFP_CHANNEL_1_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1 > 0
  if (Data == nullptr) {
    GA_SERIAL.println(F("Data: niet actief"));
    return;
  }

  // Eerst de oude metingen uit de QueueOrStack halen, zodat de volgende waarde de nieuwe meting is.
  while (sensorFsrRfpSet1->ReadQueueOrStackStatus(1) >= 0) { (void)sensorFsrRfpSet1->ReadQueueOrStackValue(1); }

  // Een geslaagde meting schrijft de sensor zelf naar Data met WriteQueueOrStack().
  bool gelukt = ReadOneMeasurement();
  ToonResultaat(F("Meting"), gelukt);

  const int8_t queueStatus = sensorFsrRfpSet1->ReadQueueOrStackStatus(1);
  ToonResultaat(F("WriteQueueOrStack en ReadQueueOrStackStatus"), queueStatus >= 0);
  gelukt = gelukt && queueStatus >= 0;

  for (uint8_t sensorNummer = 1; sensorNummer < sensorFsrRfpSet1->numberOfChannels; sensorNummer++) {
    int32_t waarde = 0;
    if (!sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[sensorNummer], waarde)) gelukt = false;
  }

  for (uint8_t channel = 1; channel <= sensorFsrRfpSet1->numberOfChannels; channel++) {
    GA_SERIAL.print(F("ReadQueueOrStackValue, druksensor "));
    GA_SERIAL.print(channel);
    GA_SERIAL.print(F(": "));
    GA_SERIAL.println(sensorFsrRfpSet1->ReadQueueOrStackValue(channel));
  }

  ToonResultaat(F("RESULTAAT Geheugen"), gelukt);
#elif (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
  GA_SERIAL.println(F("RESULTAAT Geheugen: NIET GETEST, zet FSR_RFP_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1 op 8 in src/Configuratie/Sensoren/ConfigFsrRfp.h"));
#else
  GA_SERIAL.println(F("Data: niet ingesteld in DATA_LAYER_CONFIG"));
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

// Keuze 5.
void TestAfmelden() {
  bool gelukt = true;

  const bool sensorSignedOff = sensorFsrRfpSet1->afmelden();
  ToonResultaat(F("Sensor afmelden"), sensorSignedOff);
  gelukt = gelukt && sensorSignedOff;

  if (sensorSignedOff) {
    // afmelden() heeft de sensor verwijderd.
    sensorFsrRfpSet1 = nullptr;
  }

  if (Data != nullptr) {
    const bool dataSignedOff = Data->afmelden();
    ToonResultaat(F("Data afmelden"), dataSignedOff);
    gelukt = gelukt && dataSignedOff;

    if (dataSignedOff) {
      // afmelden() heeft Data verwijderd.
      Data = nullptr;
    }
  }

  const bool extenderSignedOff = extenderADS1115.afmelden();
  ToonResultaat(F("ADS1115 afmelden"), extenderSignedOff);
  gelukt = gelukt && extenderSignedOff;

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

  GA_SERIAL.println(F("TEST: W25QXX_StartStopRead"));

  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_TYPE_FLASH_SPI);
  ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
  if (Data != nullptr) {
    sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp, Data);
    ToonResultaat(F("Sensor aanmelden/controleren/inpluggen/activeren"), sensorFsrRfpSet1 != nullptr);
  }

  if (Data != nullptr && sensorFsrRfpSet1 != nullptr) {
    TestDataFLASH();
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (Data != nullptr && sensorFsrRfpSet1 != nullptr && GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());

    switch (choice) {
      case '1': ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestDataFLASH(); break;
      case '4': TestDataDirect(); break;
      case '5': TestAfmelden(); break;
      default: break;
    }
  }
}
