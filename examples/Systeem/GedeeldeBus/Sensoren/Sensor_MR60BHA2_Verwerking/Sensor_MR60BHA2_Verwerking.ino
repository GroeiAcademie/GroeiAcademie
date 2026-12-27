// ============================================================================
// Sensor: MR60BHA2, verwerking
// ============================================================================
// Test alle fases, de meetfuncties en Data van de MR60BHA2, met een menu.
// Verwerking: ademhalingsritme, aanwezigheid en module stil.
// Zit stil voor de sensor, op 0,5 tot 1,5 meter.
// ============================================================================
// Aansluiten (MR60BHA2-module, UNO R4):
//   VCC -> 5V,
//   GND -> GND,
//   TX  -> D0 (RX van het board),
//   RX  -> D1 (TX van het board).
//
// Aansluiten (FLASH W25-module, UNO R4), alleen voor keuze 4:
//   VCC    -> 3,3V,
//   CS     -> D10 (DATA_LAYER_FLASH_SPI_1_CS_PIN),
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
// MOSI, MISO en SCK op andere boards, alleen voor keuze 4 en 6:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
// ============================================================================
// Configuratie:
//   src/Configuratie/Sensoren/ConfigMR60BHA2.h:  #define SENSOR_MR60BHA2_AANTAL 1
//   src/Configuratie/UserConfig.h:               #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_MR60BHA2_AANTAL != 1
#error Zet SENSOR_MR60BHA2_AANTAL in src/Configuratie/Sensoren/ConfigMR60BHA2.h op 1 voor deze hardwaretest.
#endif

#if BOARD_VERSION == BOARD_STM32F4_NUCLEO64_F401RE
// De STM32-core maakt standaard alleen Serial aan.
// Daarom maakt dit sketch Serial1 aan op de pinnen van GA_SENSOR_SERIAL.
// Sinds STM32duino 3.0.0 heet de seriële klasse Uart; dit sketch vraagt dus STM32duino 3.0.0 of nieuwer.
Uart Serial1(NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_RX), NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_TX));
#endif

MR60BHA2* sensorMR60BHA2 = nullptr;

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
  float waarde = NAN;
  (void)sensorMR60BHA2->LeesHoofdwaarde(waarde);   // verwerkt alle frames, ook ademhaling en aanwezigheid
  static unsigned long laatsteRapport = 0;
  if (millis() - laatsteRapport < 1000UL) return;
  laatsteRapport = millis();
  if (sensorMR60BHA2->IsModuleSilent()) { GA_SERIAL.println(F("Module stil: geen geldig frame")); return; }
  if (sensorMR60BHA2->ReadBreathingRatePerMinute(waarde)) { GA_SERIAL.print(F("Ademhaling (per minuut): ")); GA_SERIAL.println(waarde); }
  bool toestand = false;
  if (sensorMR60BHA2->ReadPersonPresent(toestand)) GA_SERIAL.println(toestand ? F("Persoon aanwezig") : F("Geen persoon"));
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
  GA_SERIAL.print(F("Via Data, ademhaling (per minuut): "));
  GA_SERIAL.println(sensorMR60BHA2->ReadQueueOrStackFloat(2));
  GA_SERIAL.print(F("Via Data, persoon aanwezig (0/1): "));
  GA_SERIAL.println(sensorMR60BHA2->ReadQueueOrStackValue(3));
#endif
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  float waarde = NAN;
  const unsigned long startMS = millis();

  while (millis() - startMS < 15000UL) {
    if (sensorMR60BHA2->LeesHoofdwaarde(waarde)) return true;
    yield();
  }

  return false;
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
  ToonResultaat(F("LeesHoofdwaarde"), gelukt);

  const bool moduleAlive = !sensorMR60BHA2->IsModuleSilent();
  ToonResultaat(F("IsModuleSilent, de module stuurt"), moduleAlive);
  gelukt = gelukt && moduleAlive;

  // ReadBreathingRatePerMinute().
  float breathingRatePerMinute = NAN;
  const bool breathingRatePerMinuteSucceeded = sensorMR60BHA2->ReadBreathingRatePerMinute(breathingRatePerMinute);
  GA_SERIAL.print(F("ReadBreathingRatePerMinute, ademhaling per minuut: "));

  if (breathingRatePerMinuteSucceeded) {
    GA_SERIAL.println(breathingRatePerMinute);
  } else {
    GA_SERIAL.println(F("geen persoon gevonden"));
  }

  // ReadPersonPresent().
  bool personPresent = false;
  const bool personPresentSucceeded = sensorMR60BHA2->ReadPersonPresent(personPresent);
  GA_SERIAL.print(F("ReadPersonPresent, persoon aanwezig (0 of 1): "));

  if (personPresentSucceeded) {
    GA_SERIAL.println(personPresent);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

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
  while (sensorMR60BHA2->ReadQueueOrStackStatus(1) >= 0) { (void)sensorMR60BHA2->ReadQueueOrStackFloat(1); }

  // Een geslaagde meting schrijft de sensor zelf naar Data met WriteQueueOrStack().
  bool gelukt = ReadOneMeasurement();
  ToonResultaat(F("Meting"), gelukt);

  const int8_t queueStatus = sensorMR60BHA2->ReadQueueOrStackStatus(1);
  ToonResultaat(F("WriteQueueOrStack en ReadQueueOrStackStatus"), queueStatus >= 0);
  gelukt = gelukt && queueStatus >= 0;

  const float channel1 = sensorMR60BHA2->ReadQueueOrStackFloat(1);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, hartslag (BPM): "));

  if (isnan(channel1)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel1);
  }

  const float channel2 = sensorMR60BHA2->ReadQueueOrStackFloat(2);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, ademhaling per minuut: "));

  if (isnan(channel2)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel2);
  }

  GA_SERIAL.print(F("ReadQueueOrStackValue, persoon aanwezig (0 of 1): "));
  GA_SERIAL.println(sensorMR60BHA2->ReadQueueOrStackValue(3));

  gelukt = gelukt && !isnan(channel1);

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

  // Een merkteken op de plaats van de laatste waarde: verdwijnt het, dan is er tijdens de opname een nieuwe waarde gemeten.
  // Dat werkt ook met een QueueOrStack van grootte 0. Het merkteken is geen geldig kommagetal (NaN).
  const uint32_t noNewValueMarker = 0x7FC0DEADUL;
  const uint32_t previousValueChannel3 = sensorMR60BHA2->QueueOrStack[2].lastValueUInt32;
  sensorMR60BHA2->QueueOrStack[2].lastValueUInt32 = noNewValueMarker;

  for (uint8_t teller = 0; teller < 3; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("3 metingen"), gelukt);

  const bool channel3Measured = sensorMR60BHA2->QueueOrStack[2].lastValueUInt32 != noNewValueMarker;
  if (!channel3Measured) sensorMR60BHA2->QueueOrStack[2].lastValueUInt32 = previousValueChannel3;

  Data->StreamingStop();
  const bool stopped = !Data->streamingActief && !Data->streamingWriteFailed;
  ToonResultaat(F("StreamingStop zonder schrijffout"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  const SensorQueueOrStack lastMeasurement = sensorMR60BHA2->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->StreamingRead(*sensorMR60BHA2, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("StreamingRead via Data = laatste meting"), readBack);

  float sensorValue = NAN;
  const bool sensorReadBack = sensorMR60BHA2->StreamingRead(1, sensorValue) && sensorValue == lastMeasurement.lastValueFloat;
  ToonResultaat(F("StreamingRead via MR60BHA2 = laatste meting"), sensorReadBack);

  // Kanaal 3 heeft een ander type (int): ook dat teruglezen.
  bool channel3ReadBack = true;

  if (channel3Measured) {
    const SensorQueueOrStack lastChannel3 = sensorMR60BHA2->QueueOrStack[2];
    SensorQueueOrStack readBackChannel3 = lastChannel3;
    readBackChannel3.lastValueUInt32 = ~lastChannel3.lastValueUInt32;
    channel3ReadBack = Data->StreamingRead(*sensorMR60BHA2, 3, readBackChannel3) && readBackChannel3.lastValueUInt32 == lastChannel3.lastValueUInt32;
    ToonResultaat(F("StreamingRead via Data, persoon aanwezig (0 of 1) = laatste waarde"), channel3ReadBack);

    const bool channel3SensorReadBack = sensorMR60BHA2->StreamingRead(3) == lastChannel3.lastValue;
    ToonResultaat(F("StreamingRead via MR60BHA2, persoon aanwezig (0 of 1) = laatste waarde"), channel3SensorReadBack);
    channel3ReadBack = channel3ReadBack && channel3SensorReadBack;
  } else {
    GA_SERIAL.println(F("persoon aanwezig (0 of 1): NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel3ReadBack;

  if (storageCorrect && !channel3Measured) {
    GA_SERIAL.println(F("RESULTAAT FLASH: NIET GETEST, geen persoon aanwezig (0 of 1) gemeten"));
  } else {
    ToonResultaat(F("RESULTAAT FLASH"), storageCorrect);
  }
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

  // Een merkteken op de plaats van de laatste waarde: verdwijnt het, dan is er tijdens de opname een nieuwe waarde gemeten.
  // Dat werkt ook met een QueueOrStack van grootte 0. Het merkteken is geen geldig kommagetal (NaN).
  const uint32_t noNewValueMarker = 0x7FC0DEADUL;
  const uint32_t previousValueChannel3 = sensorMR60BHA2->QueueOrStack[2].lastValueUInt32;
  sensorMR60BHA2->QueueOrStack[2].lastValueUInt32 = noNewValueMarker;

  for (uint8_t teller = 0; teller < 3; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("3 metingen"), gelukt);

  const bool channel3Measured = sensorMR60BHA2->QueueOrStack[2].lastValueUInt32 != noNewValueMarker;
  if (!channel3Measured) sensorMR60BHA2->QueueOrStack[2].lastValueUInt32 = previousValueChannel3;

  const bool stopped = Data->RecordingStop();
  ToonResultaat(F("RecordingStop"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  const SensorQueueOrStack lastMeasurement = sensorMR60BHA2->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->RecordRead(*sensorMR60BHA2, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("RecordRead via Data = laatste meting"), readBack);

  float sensorValue = NAN;
  const bool sensorReadBack = sensorMR60BHA2->RecordRead(1, sensorValue) && sensorValue == lastMeasurement.lastValueFloat;
  ToonResultaat(F("RecordRead via MR60BHA2 = laatste meting"), sensorReadBack);

  // Kanaal 3 heeft een ander type (int): ook dat teruglezen.
  bool channel3ReadBack = true;

  if (channel3Measured) {
    const SensorQueueOrStack lastChannel3 = sensorMR60BHA2->QueueOrStack[2];
    SensorQueueOrStack readBackChannel3 = lastChannel3;
    readBackChannel3.lastValueUInt32 = ~lastChannel3.lastValueUInt32;
    channel3ReadBack = Data->RecordRead(*sensorMR60BHA2, 3, readBackChannel3) && readBackChannel3.lastValueUInt32 == lastChannel3.lastValueUInt32;
    ToonResultaat(F("RecordRead via Data, persoon aanwezig (0 of 1) = laatste waarde"), channel3ReadBack);

    const bool channel3SensorReadBack = sensorMR60BHA2->RecordRead(3) == lastChannel3.lastValue;
    ToonResultaat(F("RecordRead via MR60BHA2, persoon aanwezig (0 of 1) = laatste waarde"), channel3SensorReadBack);
    channel3ReadBack = channel3ReadBack && channel3SensorReadBack;
  } else {
    GA_SERIAL.println(F("persoon aanwezig (0 of 1): NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel3ReadBack;

  if (storageCorrect && !channel3Measured) {
    GA_SERIAL.println(F("RESULTAAT microSD: NIET GETEST, geen persoon aanwezig (0 of 1) gemeten"));
  } else {
    ToonResultaat(F("RESULTAAT microSD"), storageCorrect);
  }
#else
  GA_SERIAL.println(F("microSD: niet ingesteld in DATA_LAYER_CONFIG"));
#endif
}

// Keuze 2: Diagnose() van het component oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  if (sensorMR60BHA2 != nullptr) sensorMR60BHA2->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 7: eerst de sensor, daarna Data.
void TestAfmelden() {
  bool gelukt = true;

  const bool sensorSignedOff = sensorMR60BHA2->afmelden();
  ToonResultaat(F("MR60BHA2 afmelden"), sensorSignedOff);
  gelukt = gelukt && sensorSignedOff;

  if (sensorSignedOff) {
    // afmelden() heeft de sensor verwijderd.
    sensorMR60BHA2 = nullptr;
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

  GA_SERIAL.println(F("TEST: Sensor_MR60BHA2_Verwerking"));

  // Op een ESP32 krijgt de poort eerst zijn pinnen; begin() in de driver behoudt die pinnen.
  #if defined(ARDUINO_ARCH_ESP32)
  if (!GA_SENSOR_SERIAL.setPins(NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_RX), NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_TX))) { GA_SERIAL.println(F("UART: FOUT")); return; }
  #endif

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&Native);

#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
  ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

  sensorMR60BHA2 = GedeeldeBusNewComponent<MR60BHA2>(&Native, GedeeldeBusComponent::MR60BHA2, &GA_SENSOR_SERIAL, GA_SENSOR_SERIAL_PIN_TX, GA_SENSOR_SERIAL_PIN_RX);
  ToonResultaat(F("MR60BHA2 aanmelden/controleren/inpluggen/activeren"), sensorMR60BHA2 != nullptr);

  if (sensorMR60BHA2 != nullptr) {
    ShowConnectedStorage();
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (sensorMR60BHA2 != nullptr && GA_SERIAL.available() > 0) {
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
