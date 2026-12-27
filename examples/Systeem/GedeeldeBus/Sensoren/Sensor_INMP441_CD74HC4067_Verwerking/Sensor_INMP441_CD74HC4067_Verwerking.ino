// ============================================================================
// Sensor: INMP441 via CD74HC4067, verwerking
// ============================================================================
// Test alle fases, de meetfuncties en Data van de INMP441, met een menu.
// Verwerking: geluidsniveau (RMS en piek-tot-piek) van het linkerslot.
// Let op: werkt alleen op de ESP32-boards en de RP2040. De UNO R4, UNO Q en STM32 F401RE hebben geen bruikbare I2S.
// ============================================================================
// Aansluiten (INMP441-module, board met I2S):
//   VDD -> 3,3V,
//   GND -> GND,
//   SCK -> D3,
//   WS  -> D4,
//   SD  -> C0 van de CD74HC4067,
//   L/R -> GND (linkerkanaal).
//
// Aansluiten (CD74HC4067-module, board met I2S):
//   VCC -> 5V,
//   GND -> GND,
//   S0  -> D5,
//   S1  -> D6,
//   S2  -> D7,
//   S3  -> D9,
//   EN  -> GND (altijd aan),
//   SIG -> A0 (Z),
//   C0  -> SD van de INMP441.
//
// Aansluiten (FLASH W25-module, board met I2S), alleen voor keuze 4:
//   VCC    -> 3,3V,
//   CS     -> D10 (DATA_LAYER_FLASH_SPI_1_CS_PIN),
//   DO     -> D12 (MISO),
//   GND    -> GND,
//   CLK    -> D13 (SCK),
//   DI     -> D11 (MOSI).
//
// Aansluiten (MicroSD Card Adapter: HW-125, board met I2S), alleen voor keuze 6:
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
//   src/Configuratie/Extenders/ConfigCD74HC4067.h:  #define EXTENDER_CD74HC4067_NATIVE_REFERENTIE_MILLIVOLT 5000
//                                                   #define EXTENDER_CD74HC4067_AANTAL 1
//                                                   #define EXTENDER_CD74HC4067_1_S0 HardwareResourcePin::NP_D5
//                                                   #define EXTENDER_CD74HC4067_1_S1 HardwareResourcePin::NP_D6
//                                                   #define EXTENDER_CD74HC4067_1_S2 HardwareResourcePin::NP_D7
//                                                   #define EXTENDER_CD74HC4067_1_S3 HardwareResourcePin::NP_D9
//                                                   #define EXTENDER_CD74HC4067_1_Z HardwareResourcePin::NP_A0
//   src/Configuratie/Sensoren/ConfigINMP441.h:      #define SENSOR_INMP441_AANTAL 1
//   src/Configuratie/UserConfig.h:                  #define GEDEELDE_BUS_MIXED_PINS 1
//                                                   #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_INMP441_AANTAL != 1
  #error Zet SENSOR_INMP441_AANTAL in src/Configuratie/Sensoren/ConfigINMP441.h op 1 voor deze test.
#endif

#if EXTENDER_CD74HC4067_AANTAL == 0
  #error Zet EXTENDER_CD74HC4067_AANTAL in src/Configuratie/Extenders/ConfigCD74HC4067.h op minstens 1 voor deze test.
#endif

#if !GEDEELDE_BUS_MIXED_PINS
  #error Zet GEDEELDE_BUS_MIXED_PINS op 1 in UserConfig.h voor deze test.
#endif

#if EXTENDER_CD74HC4067_AANTAL == 1
ExtenderCD74HC4067 extender(&Native, GedeeldeBusComponent::ADS_MULTIPLEXER_CD74HC4067, EXTENDER_CD74HC4067_1_S0, EXTENDER_CD74HC4067_1_S1, EXTENDER_CD74HC4067_1_S2, EXTENDER_CD74HC4067_1_S3, EXTENDER_CD74HC4067_1_EN, EXTENDER_CD74HC4067_1_Z);
#else
ExtenderCD74HC4067 extender(&Native, GedeeldeBusComponent::ADS_MULTIPLEXER_CD74HC4067, 0);
#endif

INMP441_MS3625* sensor = nullptr;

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
  int32_t samples[64];
  (void)sensor->LeesSamples(samples, 64);   // vult het venster van het geluidsniveau
  static unsigned long laatsteRapport = 0;
  if (millis() - laatsteRapport < 250UL) return;
  laatsteRapport = millis();
  float rootMeanSquare = NAN;
  int32_t peakToPeak = 0;
  if (sensor->ReadSoundLevelRootMeanSquare(rootMeanSquare) && sensor->ReadSoundLevelPeakToPeak(peakToPeak)) {
    GA_SERIAL.print(F("RMS (24-bit): ")); GA_SERIAL.print(rootMeanSquare);
    GA_SERIAL.print(F("  Piek-tot-piek: ")); GA_SERIAL.println(peakToPeak);
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
    GA_SERIAL.print(F("Via Data, RMS (24-bit): "));
    GA_SERIAL.println(sensor->ReadQueueOrStackFloat(2));
    GA_SERIAL.print(F("Via Data, piek-tot-piek: "));
    GA_SERIAL.println(sensor->ReadQueueOrStackValue(3));
#endif
  }
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  int32_t samples[64];
  return sensor->LeesSamples(samples, 64) > 0;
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
  ToonResultaat(F("LeesSamples"), gelukt);

  // Een kwart seconde geluid: zo vult LeesSamples() het venster van het geluidsniveau.
  int32_t samples[64];
  size_t sampleCount = 0;
  const unsigned long loopStartMS = millis();
  while (millis() - loopStartMS < 250UL) { sampleCount += sensor->LeesSamples(samples, 64); }

  ToonResultaat(F("LeesSamples"), sampleCount > 0);
  gelukt = gelukt && sampleCount > 0;

  // ReadSoundLevelRootMeanSquare().
  float soundLevelRootMeanSquare = NAN;
  const bool soundLevelRootMeanSquareSucceeded = sensor->ReadSoundLevelRootMeanSquare(soundLevelRootMeanSquare);
  ToonResultaat(F("ReadSoundLevelRootMeanSquare"), soundLevelRootMeanSquareSucceeded);
  GA_SERIAL.print(F("gemiddelde geluidssterkte (RMS): "));
  GA_SERIAL.println(soundLevelRootMeanSquare);
  gelukt = gelukt && soundLevelRootMeanSquareSucceeded;

  // ReadSoundLevelPeakToPeak().
  int32_t soundLevelPeakToPeak = 0;
  const bool soundLevelPeakToPeakSucceeded = sensor->ReadSoundLevelPeakToPeak(soundLevelPeakToPeak);
  ToonResultaat(F("ReadSoundLevelPeakToPeak"), soundLevelPeakToPeakSucceeded);
  GA_SERIAL.print(F("piek tot piek: "));
  GA_SERIAL.println(soundLevelPeakToPeak);
  gelukt = gelukt && soundLevelPeakToPeakSucceeded;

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
  while (sensor->ReadQueueOrStackStatus(1) >= 0) { (void)sensor->ReadQueueOrStackValue(1); }

  // Een geslaagde meting schrijft de sensor zelf naar Data met WriteQueueOrStack().
  bool gelukt = ReadOneMeasurement();
  ToonResultaat(F("Meting"), gelukt);

  const int8_t queueStatus = sensor->ReadQueueOrStackStatus(1);
  ToonResultaat(F("WriteQueueOrStack en ReadQueueOrStackStatus"), queueStatus >= 0);
  gelukt = gelukt && queueStatus >= 0;

  GA_SERIAL.print(F("ReadQueueOrStackValue, laatste I2S-woord: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackValue(1));

  const float channel2 = sensor->ReadQueueOrStackFloat(2);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, gemiddelde geluidssterkte (RMS): "));

  if (isnan(channel2)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel2);
  }

  GA_SERIAL.print(F("ReadQueueOrStackValue, piek tot piek: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackValue(3));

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
  const uint32_t previousValueChannel2 = sensor->QueueOrStack[1].lastValueUInt32;
  sensor->QueueOrStack[1].lastValueUInt32 = noNewValueMarker;

  // Een halve seconde geluid: zo komt ook het geluidsniveau in de opname.
  int32_t recordSamples[64];
  const unsigned long recordStartMS = millis();
  while (millis() - recordStartMS < 500UL) { (void)sensor->LeesSamples(recordSamples, 64); }

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

  const bool channel2Measured = sensor->QueueOrStack[1].lastValueUInt32 != noNewValueMarker;
  if (!channel2Measured) sensor->QueueOrStack[1].lastValueUInt32 = previousValueChannel2;

  Data->StreamingStop();
  const bool stopped = !Data->streamingActief && !Data->streamingWriteFailed;
  ToonResultaat(F("StreamingStop zonder schrijffout"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  const SensorQueueOrStack lastMeasurement = sensor->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->StreamingRead(*sensor, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("StreamingRead via Data = laatste meting"), readBack);

  const bool sensorReadBack = sensor->StreamingRead(1) == lastMeasurement.lastValue;
  ToonResultaat(F("StreamingRead via INMP441 = laatste meting"), sensorReadBack);

  // Kanaal 2 heeft een ander type (float): ook dat teruglezen.
  bool channel2ReadBack = true;

  if (channel2Measured) {
    const SensorQueueOrStack lastChannel2 = sensor->QueueOrStack[1];
    SensorQueueOrStack readBackChannel2 = lastChannel2;
    readBackChannel2.lastValueUInt32 = ~lastChannel2.lastValueUInt32;
    channel2ReadBack = Data->StreamingRead(*sensor, 2, readBackChannel2) && readBackChannel2.lastValueUInt32 == lastChannel2.lastValueUInt32;
    ToonResultaat(F("StreamingRead via Data, gemiddelde geluidssterkte (RMS) = laatste waarde"), channel2ReadBack);

    float channel2Value = NAN;
    const bool channel2SensorReadBack = sensor->StreamingRead(2, channel2Value) && channel2Value == lastChannel2.lastValueFloat;
    ToonResultaat(F("StreamingRead via INMP441, gemiddelde geluidssterkte (RMS) = laatste waarde"), channel2SensorReadBack);
    channel2ReadBack = channel2ReadBack && channel2SensorReadBack;
  } else {
    GA_SERIAL.println(F("gemiddelde geluidssterkte (RMS): NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel2ReadBack;

  if (storageCorrect && !channel2Measured) {
    GA_SERIAL.println(F("RESULTAAT FLASH: NIET GETEST, geen gemiddelde geluidssterkte (RMS) gemeten"));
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
  const uint32_t previousValueChannel2 = sensor->QueueOrStack[1].lastValueUInt32;
  sensor->QueueOrStack[1].lastValueUInt32 = noNewValueMarker;

  // Een halve seconde geluid: zo komt ook het geluidsniveau in de opname.
  int32_t recordSamples[64];
  const unsigned long recordStartMS = millis();
  while (millis() - recordStartMS < 500UL) { (void)sensor->LeesSamples(recordSamples, 64); }

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

  const bool channel2Measured = sensor->QueueOrStack[1].lastValueUInt32 != noNewValueMarker;
  if (!channel2Measured) sensor->QueueOrStack[1].lastValueUInt32 = previousValueChannel2;

  const bool stopped = Data->RecordingStop();
  ToonResultaat(F("RecordingStop"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  const SensorQueueOrStack lastMeasurement = sensor->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->RecordRead(*sensor, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("RecordRead via Data = laatste meting"), readBack);

  const bool sensorReadBack = sensor->RecordRead(1) == lastMeasurement.lastValue;
  ToonResultaat(F("RecordRead via INMP441 = laatste meting"), sensorReadBack);

  // Kanaal 2 heeft een ander type (float): ook dat teruglezen.
  bool channel2ReadBack = true;

  if (channel2Measured) {
    const SensorQueueOrStack lastChannel2 = sensor->QueueOrStack[1];
    SensorQueueOrStack readBackChannel2 = lastChannel2;
    readBackChannel2.lastValueUInt32 = ~lastChannel2.lastValueUInt32;
    channel2ReadBack = Data->RecordRead(*sensor, 2, readBackChannel2) && readBackChannel2.lastValueUInt32 == lastChannel2.lastValueUInt32;
    ToonResultaat(F("RecordRead via Data, gemiddelde geluidssterkte (RMS) = laatste waarde"), channel2ReadBack);

    float channel2Value = NAN;
    const bool channel2SensorReadBack = sensor->RecordRead(2, channel2Value) && channel2Value == lastChannel2.lastValueFloat;
    ToonResultaat(F("RecordRead via INMP441, gemiddelde geluidssterkte (RMS) = laatste waarde"), channel2SensorReadBack);
    channel2ReadBack = channel2ReadBack && channel2SensorReadBack;
  } else {
    GA_SERIAL.println(F("gemiddelde geluidssterkte (RMS): NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel2ReadBack;

  if (storageCorrect && !channel2Measured) {
    GA_SERIAL.println(F("RESULTAAT microSD: NIET GETEST, geen gemiddelde geluidssterkte (RMS) gemeten"));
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

// Keuze 7: eerst de sensor, daarna Data, als laatste de Extender.
void TestAfmelden() {
  bool gelukt = true;

  const bool sensorSignedOff = sensor->afmelden();
  ToonResultaat(F("INMP441 afmelden"), sensorSignedOff);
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

  const bool extenderSignedOff = extender.afmelden();
  ToonResultaat(F("CD74HC4067 afmelden"), extenderSignedOff);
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

  GA_SERIAL.println(F("TEST: Sensor_INMP441_CD74HC4067_Verwerking"));

  bool gelukt = extender.aanmelden();
  ToonResultaat(F("CD74HC4067 aanmelden"), gelukt);

  if (gelukt) {
    gelukt = extender.controleren();
    ToonResultaat(F("CD74HC4067 controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.inpluggen();
    ToonResultaat(F("CD74HC4067 inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.activeren();
    ToonResultaat(F("CD74HC4067 activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);

  if (gelukt) {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
    if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
    ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

    sensor = GedeeldeBusNewComponent<INMP441_MS3625>(&Native, GedeeldeBusComponent::INMP441, HardwareResourcePin::NP_D3, HardwareResourcePin::NP_D4, &extender, static_cast<HardwareResourcePin>(static_cast<uint8_t>(ExtenderCD74HC4067::ExtenderPins::EP_Y0)));
    ToonResultaat(F("INMP441 aanmelden/controleren/inpluggen/activeren"), sensor != nullptr);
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
