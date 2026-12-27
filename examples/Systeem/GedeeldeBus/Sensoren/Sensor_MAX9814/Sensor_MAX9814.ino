// ============================================================================
// Sensor: MAX9814 via ADS1115
// ============================================================================
// Test alle fases, de meetfuncties en Data van de MAX9814, met een menu.
// Bron: https://learn.adafruit.com/adafruit-agc-electret-microphone-amplifier-max9814/overview
// Biosignalen: nooit op een persoon testen zonder geschikte elektrische isolatie/veiligheidscontrole.
// ============================================================================
// Aansluiten (MAX9814-module, UNO R4):
//   VCC                         -> 5V,
//   GND                         -> GND,
//   OUT                         -> A0 van de ADS1115,
//   GAIN en AR (alleen MAX9814) blijven los.
//
// Aansluiten (ADS1115-module, UNO R4):
//   VDD  -> 5V,
//   GND  -> GND,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   ADDR -> GND (adres 0x48),
//   ALRT blijft los,
//   A0   -> OUT van de MAX9814.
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
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// MOSI, MISO en SCK op andere boards, alleen voor keuze 4 en 6:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
//                                                #define EXTENDER_ADS1115_DATARATE 7
//   src/Configuratie/Sensoren/ConfigMAX9814.h:   #define SENSOR_MAX9814_AANTAL 1
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_MAX9814_AANTAL != 1
#error Zet SENSOR_MAX9814_AANTAL in src/Configuratie/Sensoren/ConfigMAX9814.h op 1 voor deze hardwaretest.
#endif

#if EXTENDER_ADS1115_AANTAL < 1
#error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1.
#endif

// De ADS1115 haalt hoogstens zoveel metingen per seconde als EXTENDER_ADS1115_DATARATE toelaat (4 = 128 SPS, 5 = 250, 6 = 475, 7 = 860).
#if (EXTENDER_ADS1115_DATARATE == 7 && SENSOR_MAX9814_SAMPLE_RATE_HZ > 860) || \
    (EXTENDER_ADS1115_DATARATE == 6 && SENSOR_MAX9814_SAMPLE_RATE_HZ > 475) || \
    (EXTENDER_ADS1115_DATARATE == 5 && SENSOR_MAX9814_SAMPLE_RATE_HZ > 250) || \
    (EXTENDER_ADS1115_DATARATE == 4 && SENSOR_MAX9814_SAMPLE_RATE_HZ > 128) || \
    (EXTENDER_ADS1115_DATARATE == 3 && SENSOR_MAX9814_SAMPLE_RATE_HZ > 64) || \
    (EXTENDER_ADS1115_DATARATE == 2 && SENSOR_MAX9814_SAMPLE_RATE_HZ > 32) || \
    (EXTENDER_ADS1115_DATARATE == 1 && SENSOR_MAX9814_SAMPLE_RATE_HZ > 16) || \
    ((EXTENDER_ADS1115_DATARATE < 1 || EXTENDER_ADS1115_DATARATE > 7) && SENSOR_MAX9814_SAMPLE_RATE_HZ > 8)
#error EXTENDER_ADS1115_DATARATE is te traag voor SENSOR_MAX9814_SAMPLE_RATE_HZ; verhoog EXTENDER_ADS1115_DATARATE of verlaag de samplefrequentie.
#endif

ExtenderADS1115 extenderADS1115(&Native, GedeeldeBusComponent::ADC_ADS1115, I2C_ADDRESS_EXTENDER_ADS1115_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_ADS1115_1_ALERT_RDY, HardwareResourceToegang::GEDEELD);
MAX4466_9814* sensorMAX9814 = nullptr;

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
  int32_t waarde = 0;
  if (!sensorMAX9814->RawAnalogRead(waarde)) return;
  static unsigned long laatsteRapport = 0;
  if (millis() - laatsteRapport < 250UL) return;
  laatsteRapport = millis();
  GA_SERIAL.print(F("Ruwe audiosample (geen dB): "));
  GA_SERIAL.println(waarde);
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  int32_t waarde = 0;
  return sensorMAX9814->RawAnalogRead(waarde);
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
  const bool started = sensorMAX9814->StartAnalogRead();
  ToonResultaat(F("StartAnalogRead"), started);
  gelukt = gelukt && started;

  if (started) {
    const unsigned long startMS = millis();
    while (!sensorMAX9814->IsAnalogReadKlaar() && millis() - startMS <= 150UL) { yield(); }

    const bool ready = sensorMAX9814->IsAnalogReadKlaar();
    ToonResultaat(F("IsAnalogReadKlaar"), ready);

    // GetAnalogRead() geeft 0 bij een fout.
    const int measuredValue = sensorMAX9814->GetAnalogRead();
    ToonResultaat(F("GetAnalogRead"), measuredValue > 0);
    gelukt = gelukt && ready && measuredValue > 0;

    const uint16_t rangeMillivolt = sensorMAX9814->parent->GetExtenderReadAnalogEffectiefBereikMillivolt();
    ToonResultaat(F("GetExtenderReadAnalogEffectiefBereikMillivolt"), rangeMillivolt > 0);
    GA_SERIAL.print(F("Spanning (mV): "));
    GA_SERIAL.println(static_cast<float>(measuredValue) * rangeMillivolt / static_cast<float>(ADC_MAX));
    gelukt = gelukt && rangeMillivolt > 0;
  }

  // Zo vaak mogelijk oproepen: de functies nemen zelf een sample op het vaste ritme.
  float rootMeanSquare = NAN;
  bool rootMeanSquareRead = false;
  unsigned long loopStartMS = millis();

  while (millis() - loopStartMS < 1000UL) {
    if (sensorMAX9814->ReadSoundLevelRootMeanSquare(rootMeanSquare)) rootMeanSquareRead = true;
    yield();
  }

  ToonResultaat(F("ReadSoundLevelRootMeanSquare"), rootMeanSquareRead);
  GA_SERIAL.print(F("Gemiddelde geluidssterkte (RMS): "));
  GA_SERIAL.println(rootMeanSquare);

  int32_t peakToPeak = 0;
  bool peakToPeakRead = false;
  loopStartMS = millis();

  while (millis() - loopStartMS < 1000UL) {
    if (sensorMAX9814->ReadSoundLevelPeakToPeak(peakToPeak)) peakToPeakRead = true;
    yield();
  }

  ToonResultaat(F("ReadSoundLevelPeakToPeak"), peakToPeakRead);
  GA_SERIAL.print(F("Piek tot piek: "));
  GA_SERIAL.println(peakToPeak);
  gelukt = gelukt && rootMeanSquareRead && peakToPeakRead;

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
  while (sensorMAX9814->ReadQueueOrStackStatus(1) >= 0) { (void)sensorMAX9814->ReadQueueOrStackValue(1); }

  // Een geslaagde meting schrijft de sensor zelf naar Data met WriteQueueOrStack().
  bool gelukt = ReadOneMeasurement();
  ToonResultaat(F("Meting"), gelukt);

  const int8_t queueStatus = sensorMAX9814->ReadQueueOrStackStatus(1);
  ToonResultaat(F("WriteQueueOrStack en ReadQueueOrStackStatus"), queueStatus >= 0);
  gelukt = gelukt && queueStatus >= 0;

  // Een halve seconde geluid: zo is er een volledig venster.
  float soundLevel = NAN;
  const unsigned long soundStartMS = millis();
  while (millis() - soundStartMS < 500UL) { (void)sensorMAX9814->ReadSoundLevelRootMeanSquare(soundLevel); }

  GA_SERIAL.print(F("ReadQueueOrStackValue, ruwe waarde: "));
  GA_SERIAL.println(sensorMAX9814->ReadQueueOrStackValue(1));

  const float channel2 = sensorMAX9814->ReadQueueOrStackFloat(2);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, gemiddelde geluidssterkte (RMS): "));

  if (isnan(channel2)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel2);
  }

  GA_SERIAL.print(F("ReadQueueOrStackValue, piek tot piek: "));
  GA_SERIAL.println(sensorMAX9814->ReadQueueOrStackValue(3));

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
  const uint32_t previousValueChannel2 = sensorMAX9814->QueueOrStack[1].lastValueUInt32;
  sensorMAX9814->QueueOrStack[1].lastValueUInt32 = noNewValueMarker;

  // Een halve seconde geluid: zo is er een volledig venster.
  float soundLevel = NAN;
  const unsigned long soundStartMS = millis();
  while (millis() - soundStartMS < 500UL) { (void)sensorMAX9814->ReadSoundLevelRootMeanSquare(soundLevel); }

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

  const bool channel2Measured = sensorMAX9814->QueueOrStack[1].lastValueUInt32 != noNewValueMarker;
  if (!channel2Measured) sensorMAX9814->QueueOrStack[1].lastValueUInt32 = previousValueChannel2;

  Data->StreamingStop();
  const bool stopped = !Data->streamingActief && !Data->streamingWriteFailed;
  ToonResultaat(F("StreamingStop zonder schrijffout"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  const SensorQueueOrStack lastMeasurement = sensorMAX9814->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->StreamingRead(*sensorMAX9814, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("StreamingRead via Data = laatste meting"), readBack);

  const bool sensorReadBack = sensorMAX9814->StreamingRead(1) == lastMeasurement.lastValue;
  ToonResultaat(F("StreamingRead via MAX9814 = laatste meting"), sensorReadBack);

  // Kanaal 2 heeft een ander type (float): ook dat teruglezen.
  bool channel2ReadBack = true;

  if (channel2Measured) {
    const SensorQueueOrStack lastChannel2 = sensorMAX9814->QueueOrStack[1];
    SensorQueueOrStack readBackChannel2 = lastChannel2;
    readBackChannel2.lastValueUInt32 = ~lastChannel2.lastValueUInt32;
    channel2ReadBack = Data->StreamingRead(*sensorMAX9814, 2, readBackChannel2) && readBackChannel2.lastValueUInt32 == lastChannel2.lastValueUInt32;
    ToonResultaat(F("StreamingRead via Data, gemiddelde geluidssterkte (RMS) = laatste waarde"), channel2ReadBack);

    float channel2Value = NAN;
    const bool channel2SensorReadBack = sensorMAX9814->StreamingRead(2, channel2Value) && channel2Value == lastChannel2.lastValueFloat;
    ToonResultaat(F("StreamingRead via MAX9814, gemiddelde geluidssterkte (RMS) = laatste waarde"), channel2SensorReadBack);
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
  const uint32_t previousValueChannel2 = sensorMAX9814->QueueOrStack[1].lastValueUInt32;
  sensorMAX9814->QueueOrStack[1].lastValueUInt32 = noNewValueMarker;

  // Een halve seconde geluid: zo is er een volledig venster.
  float soundLevel = NAN;
  const unsigned long soundStartMS = millis();
  while (millis() - soundStartMS < 500UL) { (void)sensorMAX9814->ReadSoundLevelRootMeanSquare(soundLevel); }

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

  const bool channel2Measured = sensorMAX9814->QueueOrStack[1].lastValueUInt32 != noNewValueMarker;
  if (!channel2Measured) sensorMAX9814->QueueOrStack[1].lastValueUInt32 = previousValueChannel2;

  const bool stopped = Data->RecordingStop();
  ToonResultaat(F("RecordingStop"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  const SensorQueueOrStack lastMeasurement = sensorMAX9814->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->RecordRead(*sensorMAX9814, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("RecordRead via Data = laatste meting"), readBack);

  const bool sensorReadBack = sensorMAX9814->RecordRead(1) == lastMeasurement.lastValue;
  ToonResultaat(F("RecordRead via MAX9814 = laatste meting"), sensorReadBack);

  // Kanaal 2 heeft een ander type (float): ook dat teruglezen.
  bool channel2ReadBack = true;

  if (channel2Measured) {
    const SensorQueueOrStack lastChannel2 = sensorMAX9814->QueueOrStack[1];
    SensorQueueOrStack readBackChannel2 = lastChannel2;
    readBackChannel2.lastValueUInt32 = ~lastChannel2.lastValueUInt32;
    channel2ReadBack = Data->RecordRead(*sensorMAX9814, 2, readBackChannel2) && readBackChannel2.lastValueUInt32 == lastChannel2.lastValueUInt32;
    ToonResultaat(F("RecordRead via Data, gemiddelde geluidssterkte (RMS) = laatste waarde"), channel2ReadBack);

    float channel2Value = NAN;
    const bool channel2SensorReadBack = sensorMAX9814->RecordRead(2, channel2Value) && channel2Value == lastChannel2.lastValueFloat;
    ToonResultaat(F("RecordRead via MAX9814, gemiddelde geluidssterkte (RMS) = laatste waarde"), channel2SensorReadBack);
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
  if (sensorMAX9814 != nullptr) sensorMAX9814->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 7: eerst de sensor, daarna Data, als laatste de Extender.
void TestAfmelden() {
  bool gelukt = true;

  const bool sensorSignedOff = sensorMAX9814->afmelden();
  ToonResultaat(F("MAX9814 afmelden"), sensorSignedOff);
  gelukt = gelukt && sensorSignedOff;

  if (sensorSignedOff) {
    // afmelden() heeft de sensor verwijderd.
    sensorMAX9814 = nullptr;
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

  const bool extenderADS1115SignedOff = extenderADS1115.afmelden();
  ToonResultaat(F("ADS1115 afmelden"), extenderADS1115SignedOff);
  gelukt = gelukt && extenderADS1115SignedOff;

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

  GA_SERIAL.println(F("TEST: Sensor_MAX9814"));

  bool gelukt = extenderADS1115.aanmelden();
  ToonResultaat(F("ADS1115 aanmelden"), gelukt);

  if (gelukt) {
    gelukt = extenderADS1115.controleren();
    ToonResultaat(F("ADS1115 controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderADS1115.inpluggen();
    ToonResultaat(F("ADS1115 inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderADS1115.activeren();
    ToonResultaat(F("ADS1115 activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extenderADS1115);

  if (gelukt) {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
    if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
    ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

    sensorMAX9814 = GedeeldeBusNewComponent<MAX4466_9814>(&extenderADS1115, GedeeldeBusComponent::MAX9814, static_cast<uint8_t>(ExtenderADS1115::ExtenderPins::EP_AIN0), HardwareResourceToegang::GEDEELD);
    ToonResultaat(F("MAX9814 aanmelden/controleren/inpluggen/activeren"), sensorMAX9814 != nullptr);
  }

  if (sensorMAX9814 != nullptr) {
    ShowConnectedStorage();
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (sensorMAX9814 != nullptr && GA_SERIAL.available() > 0) {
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
