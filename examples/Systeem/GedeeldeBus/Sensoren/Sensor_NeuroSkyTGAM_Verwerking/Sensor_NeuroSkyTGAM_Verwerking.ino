// ============================================================================
// Sensor: NeuroSky TGAM, verwerking
// ============================================================================
// Test alle fases, de meetfuncties en Data van de NeuroSky TGAM, met een menu.
// Verwerking: ruwe EEG-golf en vermogen van de EEG-banden (EEGfrequencyBands, 512 Hz).
// ============================================================================
// Aansluiten (NeuroSky TGAM-module, UNO R4):
//   VCC -> 3,3V,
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
//   src/Configuratie/Sensoren/ConfigNeuroSkyTGAM.h:  #define SENSOR_NEUROSKYTGAM_AANTAL 1
//   src/Configuratie/UserConfig.h:                   #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_NEUROSKYTGAM_AANTAL != 1
#error SENSOR_NEUROSKYTGAM_AANTAL in src/Configuratie/Sensoren/ConfigNeuroSkyTGAM.h moet 1 zijn.
#endif

#if BOARD_VERSION == BOARD_STM32F4_NUCLEO64_F401RE
// De STM32-core maakt standaard alleen Serial aan.
// Daarom maakt dit sketch Serial1 aan op de pinnen van GA_SENSOR_SERIAL.
// Sinds STM32duino 3.0.0 heet de seriële klasse Uart; dit sketch vraagt dus STM32duino 3.0.0 of nieuwer.
Uart Serial1(NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_RX), NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_TX));
#endif

NeuroSkyTGAM* sensor = nullptr;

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
  (void)sensor->LeesHoofdwaarde(waarde);   // verwerkt alle pakketten, ook de ruwe golf; zo vaak mogelijk oproepen
  static unsigned long laatsteRapport = 0;
  if (millis() - laatsteRapport < 1000UL) return;
  laatsteRapport = millis();
  {
    int16_t waarde = 0;
    if (sensor->ReadRawEEGsample(waarde)) { GA_SERIAL.print(F("Ruwe EEG: ")); GA_SERIAL.println(waarde); }
  }
  float delta = NAN, theta = NAN, alpha = NAN, beta = NAN, gamma = NAN;
  if (!sensor->ReadEEGbandPowersFromRawWave(delta, theta, alpha, beta, gamma)) return;
  GA_SERIAL.print(F("Delta: ")); GA_SERIAL.print(delta);
  GA_SERIAL.print(F("  Theta: ")); GA_SERIAL.print(theta);
  GA_SERIAL.print(F("  Alfa: ")); GA_SERIAL.print(alpha);
  GA_SERIAL.print(F("  Beta: ")); GA_SERIAL.print(beta);
  GA_SERIAL.print(F("  Gamma: ")); GA_SERIAL.println(gamma);
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
  GA_SERIAL.print(F("Via Data, delta: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackFloat(11));
  GA_SERIAL.print(F("Via Data, theta: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackFloat(12));
  GA_SERIAL.print(F("Via Data, alfa: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackFloat(13));
  GA_SERIAL.print(F("Via Data, beta: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackFloat(14));
  GA_SERIAL.print(F("Via Data, gamma: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackFloat(15));
#endif
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  float waarde = NAN;
  const unsigned long startMS = millis();

  while (millis() - startMS < 5000UL) {
    if (sensor->LeesHoofdwaarde(waarde)) return true;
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

  // LeesMeditatie().
  float meditatie = NAN;
  const bool meditatieSucceeded = sensor->LeesMeditatie(meditatie);
  GA_SERIAL.print(F("LeesMeditatie, meditatie (0-100): "));

  if (meditatieSucceeded) {
    GA_SERIAL.println(meditatie);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

  uint32_t eegBands[8] = {};
  GA_SERIAL.print(F("LeesEEGBanden, 8 banden: "));

  if (sensor->LeesEEGBanden(eegBands)) {
    for (uint8_t index = 0; index < 8; index++) {
      GA_SERIAL.print(eegBands[index]);
      GA_SERIAL.print(' ');
    }

    GA_SERIAL.println();
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

  // ReadRawEEGsample().
  int16_t rawEEGsample = 0;
  const bool rawEEGsampleSucceeded = sensor->ReadRawEEGsample(rawEEGsample);
  GA_SERIAL.print(F("ReadRawEEGsample, ruw hersensignaal: "));

  if (rawEEGsampleSucceeded) {
    GA_SERIAL.println(rawEEGsample);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

  float delta = NAN;
  float theta = NAN;
  float alpha = NAN;
  float beta = NAN;
  float gamma = NAN;
  const bool bandsRead = sensor->ReadEEGbandPowersFromRawWave(delta, theta, alpha, beta, gamma);
  GA_SERIAL.print(F("ReadEEGbandPowersFromRawWave, delta/theta/alfa/beta/gamma: "));

  if (bandsRead) {
    GA_SERIAL.print(delta);
    GA_SERIAL.print(F(" / "));
    GA_SERIAL.print(theta);
    GA_SERIAL.print(F(" / "));
    GA_SERIAL.print(alpha);
    GA_SERIAL.print(F(" / "));
    GA_SERIAL.print(beta);
    GA_SERIAL.print(F(" / "));
    GA_SERIAL.println(gamma);
  } else {
    GA_SERIAL.println(F("nog geen volledig venster of geen goed contact"));
  }

  // Een seconde lang losse bytes ontvangen. Daarna zoekt LeesHoofdwaarde() zelf weer het begin van een bericht.
  uint8_t receivedByte = 0;
  uint32_t receivedByteCount = 0;
  const unsigned long byteStartMS = millis();

  while (millis() - byteStartMS < 1000UL) {
    if (sensor->LeesOntvangenByte(receivedByte)) receivedByteCount++;
    yield();
  }

  ToonResultaat(F("LeesOntvangenByte"), receivedByteCount > 0);
  GA_SERIAL.print(F("ontvangen bytes in een seconde: "));
  GA_SERIAL.println(receivedByteCount);
  gelukt = gelukt && receivedByteCount > 0;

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
  while (sensor->ReadQueueOrStackStatus(1) >= 0) { (void)sensor->ReadQueueOrStackFloat(1); }

  // Een geslaagde meting schrijft de sensor zelf naar Data met WriteQueueOrStack().
  bool gelukt = ReadOneMeasurement();
  ToonResultaat(F("Meting"), gelukt);

  const int8_t queueStatus = sensor->ReadQueueOrStackStatus(1);
  ToonResultaat(F("WriteQueueOrStack en ReadQueueOrStackStatus"), queueStatus >= 0);
  gelukt = gelukt && queueStatus >= 0;

  const float channel1 = sensor->ReadQueueOrStackFloat(1);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, aandacht (0-100): "));

  if (isnan(channel1)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel1);
  }

  const float channel2 = sensor->ReadQueueOrStackFloat(2);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, meditatie (0-100): "));

  if (isnan(channel2)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel2);
  }

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, EEG-band 1: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(3));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, EEG-band 2: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(4));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, EEG-band 3: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(5));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, EEG-band 4: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(6));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, EEG-band 5: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(7));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, EEG-band 6: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(8));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, EEG-band 7: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(9));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, EEG-band 8: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(10));

  const float channel11 = sensor->ReadQueueOrStackFloat(11);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, delta: "));

  if (isnan(channel11)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel11);
  }

  const float channel12 = sensor->ReadQueueOrStackFloat(12);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, theta: "));

  if (isnan(channel12)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel12);
  }

  const float channel13 = sensor->ReadQueueOrStackFloat(13);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, alfa: "));

  if (isnan(channel13)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel13);
  }

  const float channel14 = sensor->ReadQueueOrStackFloat(14);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, beta: "));

  if (isnan(channel14)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel14);
  }

  const float channel15 = sensor->ReadQueueOrStackFloat(15);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, gamma: "));

  if (isnan(channel15)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel15);
  }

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
  const uint32_t previousValueChannel3 = sensor->QueueOrStack[2].lastValueUInt32;
  sensor->QueueOrStack[2].lastValueUInt32 = noNewValueMarker;

  for (uint8_t teller = 0; teller < 3; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("3 metingen"), gelukt);

  const bool channel3Measured = sensor->QueueOrStack[2].lastValueUInt32 != noNewValueMarker;
  if (!channel3Measured) sensor->QueueOrStack[2].lastValueUInt32 = previousValueChannel3;

  Data->StreamingStop();
  const bool stopped = !Data->streamingActief && !Data->streamingWriteFailed;
  ToonResultaat(F("StreamingStop zonder schrijffout"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  const SensorQueueOrStack lastMeasurement = sensor->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->StreamingRead(*sensor, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("StreamingRead via Data = laatste meting"), readBack);

  float sensorValue = NAN;
  const bool sensorReadBack = sensor->StreamingRead(1, sensorValue) && sensorValue == lastMeasurement.lastValueFloat;
  ToonResultaat(F("StreamingRead via NeuroSky TGAM = laatste meting"), sensorReadBack);

  // Kanaal 3 heeft een ander type (uint32_t): ook dat teruglezen.
  bool channel3ReadBack = true;

  if (channel3Measured) {
    const SensorQueueOrStack lastChannel3 = sensor->QueueOrStack[2];
    SensorQueueOrStack readBackChannel3 = lastChannel3;
    readBackChannel3.lastValueUInt32 = ~lastChannel3.lastValueUInt32;
    channel3ReadBack = Data->StreamingRead(*sensor, 3, readBackChannel3) && readBackChannel3.lastValueUInt32 == lastChannel3.lastValueUInt32;
    ToonResultaat(F("StreamingRead via Data, EEG-band 1 = laatste waarde"), channel3ReadBack);

    uint32_t channel3Value = 0;
    const bool channel3SensorReadBack = sensor->StreamingRead(3, channel3Value) && channel3Value == lastChannel3.lastValueUInt32;
    ToonResultaat(F("StreamingRead via NeuroSky TGAM, EEG-band 1 = laatste waarde"), channel3SensorReadBack);
    channel3ReadBack = channel3ReadBack && channel3SensorReadBack;
  } else {
    GA_SERIAL.println(F("EEG-band 1: NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel3ReadBack;

  if (storageCorrect && !channel3Measured) {
    GA_SERIAL.println(F("RESULTAAT FLASH: NIET GETEST, geen EEG-band 1 gemeten"));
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
  const uint32_t previousValueChannel3 = sensor->QueueOrStack[2].lastValueUInt32;
  sensor->QueueOrStack[2].lastValueUInt32 = noNewValueMarker;

  for (uint8_t teller = 0; teller < 3; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("3 metingen"), gelukt);

  const bool channel3Measured = sensor->QueueOrStack[2].lastValueUInt32 != noNewValueMarker;
  if (!channel3Measured) sensor->QueueOrStack[2].lastValueUInt32 = previousValueChannel3;

  const bool stopped = Data->RecordingStop();
  ToonResultaat(F("RecordingStop"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  const SensorQueueOrStack lastMeasurement = sensor->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->RecordRead(*sensor, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("RecordRead via Data = laatste meting"), readBack);

  float sensorValue = NAN;
  const bool sensorReadBack = sensor->RecordRead(1, sensorValue) && sensorValue == lastMeasurement.lastValueFloat;
  ToonResultaat(F("RecordRead via NeuroSky TGAM = laatste meting"), sensorReadBack);

  // Kanaal 3 heeft een ander type (uint32_t): ook dat teruglezen.
  bool channel3ReadBack = true;

  if (channel3Measured) {
    const SensorQueueOrStack lastChannel3 = sensor->QueueOrStack[2];
    SensorQueueOrStack readBackChannel3 = lastChannel3;
    readBackChannel3.lastValueUInt32 = ~lastChannel3.lastValueUInt32;
    channel3ReadBack = Data->RecordRead(*sensor, 3, readBackChannel3) && readBackChannel3.lastValueUInt32 == lastChannel3.lastValueUInt32;
    ToonResultaat(F("RecordRead via Data, EEG-band 1 = laatste waarde"), channel3ReadBack);

    uint32_t channel3Value = 0;
    const bool channel3SensorReadBack = sensor->RecordRead(3, channel3Value) && channel3Value == lastChannel3.lastValueUInt32;
    ToonResultaat(F("RecordRead via NeuroSky TGAM, EEG-band 1 = laatste waarde"), channel3SensorReadBack);
    channel3ReadBack = channel3ReadBack && channel3SensorReadBack;
  } else {
    GA_SERIAL.println(F("EEG-band 1: NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel3ReadBack;

  if (storageCorrect && !channel3Measured) {
    GA_SERIAL.println(F("RESULTAAT microSD: NIET GETEST, geen EEG-band 1 gemeten"));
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
  if (sensor != nullptr) sensor->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 7: eerst de sensor, daarna Data.
void TestAfmelden() {
  bool gelukt = true;

  const bool sensorSignedOff = sensor->afmelden();
  ToonResultaat(F("NeuroSky TGAM afmelden"), sensorSignedOff);
  gelukt = gelukt && sensorSignedOff;

  if (sensorSignedOff) {
    // afmelden() heeft de sensor verwijderd.
    sensor = nullptr;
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

  GA_SERIAL.println(F("TEST: Sensor_NeuroSkyTGAM_Verwerking"));

  #if defined(ARDUINO_ARCH_ESP32)
  GA_SENSOR_SERIAL.begin(57600, SERIAL_8N1, NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_RX), NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_TX));
  #else
  GA_SENSOR_SERIAL.begin(57600);
  #endif

  bool gelukt = Native.aanmelden();
  ToonResultaat(F("Board aanmelden"), gelukt);

  if (gelukt) {
    gelukt = Native.controleren();
    ToonResultaat(F("Board controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = Native.inpluggen();
    ToonResultaat(F("Board inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = Native.activeren();
    ToonResultaat(F("Board activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&Native);

  if (gelukt) {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
    if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
    ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

    sensor = GedeeldeBusNewComponent<NeuroSkyTGAM>(&Native, GedeeldeBusComponent::NeuroSkyTGAM, GA_SENSOR_SERIAL, GA_SENSOR_SERIAL_PIN_TX, GA_SENSOR_SERIAL_PIN_RX);
    ToonResultaat(F("NeuroSky TGAM aanmelden/controleren/inpluggen/activeren"), sensor != nullptr);
  }

  if (sensor != nullptr) {
    ShowConnectedStorage();
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (sensor != nullptr && GA_SERIAL.available() > 0) {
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
