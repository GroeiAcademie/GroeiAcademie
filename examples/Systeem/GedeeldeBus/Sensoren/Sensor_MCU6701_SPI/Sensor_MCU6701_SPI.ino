// ============================================================================
// Sensor: MCU6701
// ============================================================================
// Test alle fases, de meetfuncties en Data van de MCU6701, met een menu.
// ============================================================================
// Aansluiten (CJMCU-6701, UNO R4):
//   VCC -> 3,3V,
//   GND -> GND,
//   CS  -> D10,
//   SCK -> D13,
//   MIS -> D12 (MISO).
//
// Aansluiten (FLASH W25-module, UNO R4), alleen voor keuze 4:
//   VCC    -> 3,3V,
//   CS     -> D9 (DATA_LAYER_FLASH_SPI_1_CS_PIN),
//   DO     -> D12 (MISO),
//   GND    -> GND,
//   CLK    -> D13 (SCK),
//   DI     -> D11 (MOSI).
//
// Aansluiten (MicroSD Card Adapter: HW-125, UNO R4), alleen voor keuze 6:
//   GND    -> GND,
//   VCC    -> 5V,
//   MISO   -> D12,
//   MOSI   -> D11,
//   SCK    -> D13,
//   CS     -> D8 (DATA_LAYER_MICROSD_SPI_1_CS_PIN).
//
// MOSI, MISO en SCK op andere boards:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
// ============================================================================
// Configuratie:
//   src/Configuratie/Sensoren/ConfigMCU6701.h:  #define SENSOR_MCU6701_AANTAL 1
//   src/Configuratie/UserConfig.h:              #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D9
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_MCU6701_AANTAL == 0
#error Zet SENSOR_MCU6701_AANTAL in src/Configuratie/Sensoren/ConfigMCU6701.h op 1 voor deze test.
#endif

MCU6701* sensorGSR = nullptr;

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowConnectedStorage() {
#if ((DATA_LAYER_CONFIG) & DATA_TYPE_FLASH_SPI)
  GA_SERIAL.println(Data != nullptr && Data->FLASHviaSPI[0] != nullptr ? F("FLASH: aangesloten") : F("FLASH: niet aangesloten"));
#else
  GA_SERIAL.println(F("FLASH: niet ingesteld in DATA_LAYER_CONFIG"));
#endif

#if ((DATA_LAYER_CONFIG) & DATA_TYPE_MICROSD_SPI)
  GA_SERIAL.println(Data != nullptr && Data->MICROSDviaSPI[0] != nullptr ? F("microSD: aangesloten") : F("microSD: niet aangesloten"));
#else
  GA_SERIAL.println(F("microSD: niet ingesteld in DATA_LAYER_CONFIG"));
#endif
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Meting (10 seconden)"));
  GA_SERIAL.println(F("4 = FLASH: data opslaan en lezen"));
  GA_SERIAL.println(F("5 = Geheugen: data opslaan en lezen"));
  GA_SERIAL.println(F("6 = MicroSD: data opslaan en lezen"));
  GA_SERIAL.println(F("7 = Afmelden"));
}

// De metingen van deze sketch: keuze 3 herhaalt dit 10 seconden.
void ShowMeasurements() {
  float ruw = NAN;
  if (sensorGSR->LeesHoofdwaarde(ruw)) {
    GA_SERIAL.print(F("GSR ADC 12-bit geschaald: ")); GA_SERIAL.println(ruw);
  }
  delay(200);
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  int32_t waarde = 0;
  return sensorGSR->RawAnalogRead(waarde);
}

// Keuze 3: 10 seconden meten, daarna alle meetfuncties.
void TestMeasurement() {
  GA_SERIAL.println(F("Meten gedurende 10 seconden..."));
  const unsigned long showStartMS = millis();

  while (millis() - showStartMS < 10000UL) {
    ShowMeasurements();
    yield();
  }

  bool gelukt = ReadOneMeasurement();
  ToonResultaat(F("RawAnalogRead"), gelukt);

  // Meetcyclus in stappen: starten, klaar, ophalen.
  const bool started = sensorGSR->StartAnalogRead();
  ToonResultaat(F("StartAnalogRead"), started);
  gelukt = gelukt && started;

  if (started) {
    const unsigned long startMS = millis();
    while (!sensorGSR->IsAnalogReadKlaar() && millis() - startMS <= 150UL) { yield(); }

    const bool ready = sensorGSR->IsAnalogReadKlaar();
    ToonResultaat(F("IsAnalogReadKlaar"), ready);

    // GetAnalogRead() geeft 0 bij een fout.
    const int measuredValue = sensorGSR->GetAnalogRead();
    ToonResultaat(F("GetAnalogRead"), measuredValue > 0);
    gelukt = gelukt && ready && measuredValue > 0;
  }

  // LeesHoofdwaarde().
  float hoofdwaarde = NAN;
  const bool hoofdwaardeSucceeded = sensorGSR->LeesHoofdwaarde(hoofdwaarde);
  ToonResultaat(F("LeesHoofdwaarde"), hoofdwaardeSucceeded);
  GA_SERIAL.print(F("ruwe waarde: "));
  GA_SERIAL.println(hoofdwaarde);
  gelukt = gelukt && hoofdwaardeSucceeded;

  ToonResultaat(F("RESULTAAT Meting"), gelukt);
}

// Keuze 5: een meting via Data in het geheugen opslaan en teruglezen.
void TestDataDirect() {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
  if (Data == nullptr) {
    GA_SERIAL.println(F("Data: niet actief"));
    return;
  }

  // Eerst de oude metingen uit de QueueOrStack halen, zodat de volgende waarde de nieuwe meting is.
  // LeesHoofdwaarde() schrijft een kommagetal op hetzelfde kanaal: eerst een ruwe meting, dan staan er weer gehele getallen.
  (void)ReadOneMeasurement();
  while (sensorGSR->ReadQueueOrStackStatus(1) >= 0) { (void)sensorGSR->ReadQueueOrStackValue(1); }

  // Een geslaagde meting schrijft de sensor zelf naar Data met WriteQueueOrStack().
  bool gelukt = ReadOneMeasurement();
  ToonResultaat(F("Meting"), gelukt);

  const int8_t queueStatus = sensorGSR->ReadQueueOrStackStatus(1);
  ToonResultaat(F("WriteQueueOrStack en ReadQueueOrStackStatus"), queueStatus >= 0);
  gelukt = gelukt && queueStatus >= 0;

  GA_SERIAL.print(F("ReadQueueOrStackValue, ruwe waarde: "));
  GA_SERIAL.println(sensorGSR->ReadQueueOrStackValue(1));

  // LeesHoofdwaarde() schrijft dezelfde meting als kommagetal.
  float mainValue = NAN;
  const bool mainRead = sensorGSR->LeesHoofdwaarde(mainValue) && sensorGSR->ReadQueueOrStackFloat(1) == mainValue;
  ToonResultaat(F("ReadQueueOrStackFloat = laatste hoofdwaarde"), mainRead);
  gelukt = gelukt && mainRead;

  ToonResultaat(F("RESULTAAT Geheugen"), gelukt);
#else
  GA_SERIAL.println(F("Data: niet ingesteld in DATA_LAYER_CONFIG"));
#endif
}

// Keuze 4: opnemen op FLASH, stoppen en de laatste meting teruglezen.
void TestDataFLASH() {
#if ((DATA_LAYER_CONFIG) & DATA_TYPE_FLASH_SPI)
  if (Data == nullptr || Data->FLASHviaSPI[0] == nullptr) {
    GA_SERIAL.println(F("FLASH: niet aangesloten"));
    return;
  }

  // StreamingStart() zoekt de eerste vrije plaats op de hele chip: dat kan lang duren.
  GA_SERIAL.println(F("FLASH: vrije plaats zoeken, even wachten..."));
  Data->StreamingStart();
  bool gelukt = Data->flashStreamingStarted[0];
  ToonResultaat(F("StreamingStart"), gelukt);

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

  Data->StreamingStop();
  const bool stopped = !Data->streamingActief && !Data->streamingWriteFailed;
  ToonResultaat(F("StreamingStop zonder schrijffout"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  const SensorQueueOrStack lastMeasurement = sensorGSR->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->StreamingRead(*sensorGSR, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("StreamingRead via Data = laatste meting"), readBack);

  const bool sensorReadBack = sensorGSR->StreamingRead(1) == lastMeasurement.lastValue;
  ToonResultaat(F("StreamingRead via MCU6701 = laatste meting"), sensorReadBack);

  // LeesHoofdwaarde() schrijft een kommagetal op hetzelfde kanaal: daarvoor een tweede, korte opname.
  Data->StreamingStart();
  float mainValue = NAN;
  const bool mainMeasured = Data->flashStreamingStarted[0] && sensorGSR->LeesHoofdwaarde(mainValue);
  Data->StreamingStop();
  const bool mainStopped = !Data->streamingActief && !Data->streamingWriteFailed;

  float mainValueRead = NAN;
  const bool floatReadBack = mainMeasured && mainStopped && sensorGSR->StreamingRead(1, mainValueRead) && mainValueRead == mainValue;
  ToonResultaat(F("StreamingRead via MCU6701, kommagetal = laatste hoofdwaarde"), floatReadBack);

  ToonResultaat(F("RESULTAAT FLASH"), gelukt && stopped && readBack && sensorReadBack && floatReadBack);
#else
  GA_SERIAL.println(F("FLASH: niet ingesteld in DATA_LAYER_CONFIG"));
#endif
}

// Keuze 6: opnemen op microSD (SENSOR.DAT), stoppen en de laatste meting teruglezen.
void TestDataMicroSD() {
#if ((DATA_LAYER_CONFIG) & DATA_TYPE_MICROSD_SPI)
  if (Data == nullptr || Data->MICROSDviaSPI[0] == nullptr) {
    GA_SERIAL.println(F("microSD: niet aangesloten"));
    return;
  }

  Data->RecordingStart();
  bool gelukt = Data->recordingActief;
  ToonResultaat(F("RecordingStart"), gelukt);

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

  const bool stopped = Data->RecordingStop();
  ToonResultaat(F("RecordingStop"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  const SensorQueueOrStack lastMeasurement = sensorGSR->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->RecordRead(*sensorGSR, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("RecordRead via Data = laatste meting"), readBack);

  const bool sensorReadBack = sensorGSR->RecordRead(1) == lastMeasurement.lastValue;
  ToonResultaat(F("RecordRead via MCU6701 = laatste meting"), sensorReadBack);

  // LeesHoofdwaarde() schrijft een kommagetal op hetzelfde kanaal: daarvoor een tweede, korte opname.
  Data->RecordingStart();
  float mainValue = NAN;
  const bool mainMeasured = Data->recordingActief && sensorGSR->LeesHoofdwaarde(mainValue);
  const bool mainStopped = Data->RecordingStop();

  float mainValueRead = NAN;
  const bool floatReadBack = mainMeasured && mainStopped && sensorGSR->RecordRead(1, mainValueRead) && mainValueRead == mainValue;
  ToonResultaat(F("RecordRead via MCU6701, kommagetal = laatste hoofdwaarde"), floatReadBack);

  ToonResultaat(F("RESULTAAT microSD"), gelukt && stopped && readBack && sensorReadBack && floatReadBack);
#else
  GA_SERIAL.println(F("microSD: niet ingesteld in DATA_LAYER_CONFIG"));
#endif
}

// Keuze 2: Diagnose() van het component oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  if (sensorGSR != nullptr) sensorGSR->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 7: eerst de sensor, daarna Data.
void TestAfmelden() {
  bool gelukt = true;

  const bool sensorSignedOff = sensorGSR->afmelden();
  ToonResultaat(F("MCU6701 afmelden"), sensorSignedOff);
  gelukt = gelukt && sensorSignedOff;

  if (sensorSignedOff) {
    // afmelden() heeft de sensor verwijderd.
    sensorGSR = nullptr;
  }

#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
  if (Data != nullptr) {
    const bool dataSignedOff = Data->afmelden();
    ToonResultaat(F("Data afmelden"), dataSignedOff);
    gelukt = gelukt && dataSignedOff;

    if (dataSignedOff) {
      // afmelden() heeft Data verwijderd.
      Data = nullptr;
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

  GA_SERIAL.println(F("TEST: Sensor_MCU6701_SPI"));

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&Native);

#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
  ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

  sensorGSR = GedeeldeBusNewComponent<MCU6701>(&Native, GedeeldeBusComponent::MCU6701, HardwareResourcePin::NP_D10, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI);
  ToonResultaat(F("MCU6701 aanmelden/controleren/inpluggen/activeren"), sensorGSR != nullptr);

  if (sensorGSR != nullptr) {
    ShowConnectedStorage();
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (sensorGSR != nullptr && GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());

    switch (choice) {
      case '1': ShowConnectedStorage(); ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestMeasurement(); break;
      case '4': TestDataFLASH(); break;
      case '5': TestDataDirect(); break;
      case '6': TestDataMicroSD(); break;
      case '7': TestAfmelden(); break;
      default: break;
    }
  }
}
