// ============================================================================
// Sensor: MAX4466 of MAX9814 via ADS1158, verwerking
// ============================================================================
// Test alle fases, de meetfuncties en Data van de MAX4466 of MAX9814, met een menu.
// Verwerking: geluidsniveau (RMS en piek-tot-piek) op het vaste ritme.
// Let op: de digitale kant van de ADS1158 werkt op 3,3V. Gebruik bij een board van 5V een niveauomzetter op CS, SCLK, DIN en DOUT.
// ============================================================================
// Aansluiten (MAX4466-module of MAX9814-module, UNO R4):
//   VCC                         -> 5V,
//   GND                         -> GND,
//   OUT                         -> AIN0 van de ADS1158,
//   GAIN en AR (alleen MAX9814) -> GPIO0 en GPIO1 van de ADS1158.
//
// Aansluiten (ADS1158-module, UNO R4):
//   AVDD           -> 5V,
//   DVDD           -> 3,3V,
//   GND            -> GND,
//   CS             -> D7 (EXTENDER_ADS1158_1_CS_PIN),
//   SCLK           -> D13 (SCK),
//   DIN            -> D11 (MOSI),
//   DOUT           -> D12 (MISO),
//   VREFP          -> 5V,
//   VREFN          -> GND,
//   AINCOM         -> GND,
//   START          -> GND (altijd laag),
//   RESET          -> 3,3V (altijd hoog),
//   PWDN           -> 3,3V (altijd hoog),
//   AIN0           -> OUT van de MAX4466 of MAX9814,
//   GPIO0 en GPIO1 -> GAIN en AR van de MAX9814.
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
// MOSI, MISO en SCK op andere boards:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigADS1158.h:  #define EXTENDER_ADS1158_REFERENTIE_MILLIVOLT 5000
//                                                #define EXTENDER_ADS1158_AANTAL 1
//                                                #define EXTENDER_ADS1158_1_CS_PIN HardwareResourcePin::NP_D7
//   src/Configuratie/Sensoren/ConfigMAX9814.h:   #define SENSOR_MAX9814_AANTAL 1
//   Bij een MAX9814: SENSOR_MAX9814_AANTAL 1 in src/Configuratie/Sensoren/ConfigMAX9814.h, en SENSOR_MAX4466_AANTAL 0.
//   src/Configuratie/UserConfig.h:               #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if (SENSOR_MAX4466_AANTAL + SENSOR_MAX9814_AANTAL) != 1
  #error Kies precies een module: SENSOR_MAX4466_AANTAL=1 in src/Configuratie/Sensoren/ConfigMAX4466.h OF SENSOR_MAX9814_AANTAL=1 in src/Configuratie/Sensoren/ConfigMAX9814.h.
#endif

#if EXTENDER_ADS1158_AANTAL == 0
  #error Zet EXTENDER_ADS1158_AANTAL in src/Configuratie/Extenders/ConfigADS1158.h op minstens 1 voor deze test.
#endif

#if EXTENDER_ADS1158_AANTAL == 1
ExtenderADS1158 extender(&Native, GedeeldeBusComponent::ADC_ADS1158, EXTENDER_ADS1158_1_CS_PIN, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, EXTENDER_ADS1158_1_START, EXTENDER_ADS1158_1_RESET, EXTENDER_ADS1158_1_PWDN);
#else
ExtenderADS1158 extender(&Native, GedeeldeBusComponent::ADC_ADS1158, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, 0);
#endif

MAX4466_9814* sensor = nullptr;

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
  // Zo vaak mogelijk oproepen: de functie neemt zelf een sample op het vaste ritme (SENSOR_MAX4466_SAMPLE_RATE_HZ of SENSOR_MAX9814_SAMPLE_RATE_HZ).
  float rootMeanSquare = NAN;
  const bool gelukt = sensor->ReadSoundLevelRootMeanSquare(rootMeanSquare);
  static unsigned long laatsteRapport = 0;
  if (millis() - laatsteRapport < 250UL) return;
  laatsteRapport = millis();
  int32_t peakToPeak = 0;
  if (!gelukt || !sensor->ReadSoundLevelPeakToPeak(peakToPeak)) return;
  GA_SERIAL.print(F("RMS (ADC-waarde): ")); GA_SERIAL.print(rootMeanSquare);
  GA_SERIAL.print(F("  Piek-tot-piek: ")); GA_SERIAL.println(peakToPeak);
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
  GA_SERIAL.print(F("Via Data, RMS (ADC-waarde): "));
  GA_SERIAL.println(sensor->ReadQueueOrStackFloat(2));
  GA_SERIAL.print(F("Via Data, piek-tot-piek: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackValue(3));
#endif
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  int32_t waarde = 0;
  return sensor->RawAnalogRead(waarde);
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
  const bool started = sensor->StartAnalogRead();
  ToonResultaat(F("StartAnalogRead"), started);
  gelukt = gelukt && started;

  if (started) {
    const unsigned long startMS = millis();
    while (!sensor->IsAnalogReadKlaar() && millis() - startMS <= 150UL) { yield(); }

    const bool ready = sensor->IsAnalogReadKlaar();
    ToonResultaat(F("IsAnalogReadKlaar"), ready);

    // GetAnalogRead() geeft 0 bij een fout.
    const int measuredValue = sensor->GetAnalogRead();
    ToonResultaat(F("GetAnalogRead"), measuredValue > 0);
    gelukt = gelukt && ready && measuredValue > 0;

    const uint16_t rangeMillivolt = sensor->parent->GetExtenderReadAnalogEffectiefBereikMillivolt();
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
    if (sensor->ReadSoundLevelRootMeanSquare(rootMeanSquare)) rootMeanSquareRead = true;
    yield();
  }

  ToonResultaat(F("ReadSoundLevelRootMeanSquare"), rootMeanSquareRead);
  GA_SERIAL.print(F("Gemiddelde geluidssterkte (RMS): "));
  GA_SERIAL.println(rootMeanSquare);

  int32_t peakToPeak = 0;
  bool peakToPeakRead = false;
  loopStartMS = millis();

  while (millis() - loopStartMS < 1000UL) {
    if (sensor->ReadSoundLevelPeakToPeak(peakToPeak)) peakToPeakRead = true;
    yield();
  }

  ToonResultaat(F("ReadSoundLevelPeakToPeak"), peakToPeakRead);
  GA_SERIAL.print(F("Piek tot piek: "));
  GA_SERIAL.println(peakToPeak);
  gelukt = gelukt && rootMeanSquareRead && peakToPeakRead;

#if SENSOR_MAX9814_AANTAL == 1
  const bool gain40 = sensor->SetGainDB(40);
  const bool gain50 = sensor->SetGainDB(50);
  const bool gain60 = sensor->SetGainDB(60);
  ToonResultaat(F("SetGainDB 40, 50 en 60"), gain40 && gain50 && gain60);
  gelukt = gelukt && gain40 && gain50 && gain60;
#endif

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

  // Een halve seconde geluid: zo is er een volledig venster.
  float soundLevel = NAN;
  const unsigned long soundStartMS = millis();
  while (millis() - soundStartMS < 500UL) { (void)sensor->ReadSoundLevelRootMeanSquare(soundLevel); }

  GA_SERIAL.print(F("ReadQueueOrStackValue, ruwe waarde: "));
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

  // Een halve seconde geluid: zo is er een volledig venster.
  float soundLevel = NAN;
  const unsigned long soundStartMS = millis();
  while (millis() - soundStartMS < 500UL) { (void)sensor->ReadSoundLevelRootMeanSquare(soundLevel); }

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
  ToonResultaat(F("StreamingRead via MAX4466 of MAX9814 = laatste meting"), sensorReadBack);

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
    ToonResultaat(F("StreamingRead via MAX4466 of MAX9814, gemiddelde geluidssterkte (RMS) = laatste waarde"), channel2SensorReadBack);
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

  // Een halve seconde geluid: zo is er een volledig venster.
  float soundLevel = NAN;
  const unsigned long soundStartMS = millis();
  while (millis() - soundStartMS < 500UL) { (void)sensor->ReadSoundLevelRootMeanSquare(soundLevel); }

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
  ToonResultaat(F("RecordRead via MAX4466 of MAX9814 = laatste meting"), sensorReadBack);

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
    ToonResultaat(F("RecordRead via MAX4466 of MAX9814, gemiddelde geluidssterkte (RMS) = laatste waarde"), channel2SensorReadBack);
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
  ToonResultaat(F("MAX4466 of MAX9814 afmelden"), sensorSignedOff);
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
  ToonResultaat(F("ADS1158 afmelden"), extenderSignedOff);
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

  GA_SERIAL.println(F("TEST: Sensor_MAX4466_9814_ADS1158_Verwerking"));
  GA_SERIAL.println(F("MEETTEST: Produceer geluid en controleer RMS en piek-tot-piek (ADC-waarde, geen dB)."));

  bool gelukt = extender.aanmelden();
  ToonResultaat(F("ADS1158 aanmelden"), gelukt);

  if (gelukt) {
    gelukt = extender.controleren();
    ToonResultaat(F("ADS1158 controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.inpluggen();
    ToonResultaat(F("ADS1158 inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.activeren();
    ToonResultaat(F("ADS1158 activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);

  if (gelukt) {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
    if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
    ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

#if SENSOR_MAX4466_AANTAL == 1
    sensor = GedeeldeBusNewComponent<MAX4466_9814>(&extender, GedeeldeBusComponent::MAX4466, static_cast<uint8_t>(ExtenderADS1158::ExtenderPins::EP_AIN0), HardwareResourceToegang::GEDEELD);
#else
    sensor = GedeeldeBusNewComponent<MAX4466_9814>(&extender, GedeeldeBusComponent::MAX9814, static_cast<uint8_t>(ExtenderADS1158::ExtenderPins::EP_AIN0), static_cast<uint8_t>(ExtenderADS1158::ExtenderPins::EP_GPIO0), static_cast<uint8_t>(ExtenderADS1158::ExtenderPins::EP_GPIO1), HardwareResourceToegang::GEDEELD);
#endif
    ToonResultaat(F("MAX4466 of MAX9814 aanmelden/controleren/inpluggen/activeren"), sensor != nullptr);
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
