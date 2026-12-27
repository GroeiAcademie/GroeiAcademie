// ============================================================================
// Sensor: NeuroSky TGAM via MAX14830
// ============================================================================
// Test alle fases, de meetfuncties en Data van de NeuroSky TGAM, met een menu.
// Let op: deze Extender werkt op 3,3V. Gebruik bij een board van 5V een niveauomzetter.
// ============================================================================
// Aansluiten (NeuroSky TGAM-module, UNO R4):
//   VCC -> 3,3V,
//   GND -> GND,
//   TX  -> RX0 van de MAX14830,
//   RX  -> TX0 van de MAX14830.
//
// Aansluiten (MAX14830-module, I2C, UNO R4):
//   VCC      -> 3,3V,
//   GND      -> GND,
//   SDA      -> SDA,
//   SCL      -> SCL,
//   A0 en A1 -> GND (adres 0x6C),
//   IRQ      blijft los,
//   RX0      -> TX van de NeuroSky TGAM,
//   TX0      -> RX van de NeuroSky TGAM.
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
//   src/Configuratie/Extenders/ConfigMAX14830I2C.h:  #define EXTENDER_MAX14830_BRONKLOK_HZ 3686400
//                                                    #define EXTENDER_MAX14830_BRONKLOK_KRISTAL 1
//                                                    #define EXTENDER_MAX14830_I2C_AANTAL 1
//                                                    #define I2C_ADDRESS_EXTENDER_MAX14830_I2C_1 0x6C
//   src/Configuratie/Sensoren/ConfigNeuroSkyTGAM.h:  #define SENSOR_NEUROSKYTGAM_AANTAL 1
//   3686400 is een voorbeeld: zet hier de frequentie van het kristal op jouw module.
//   src/Configuratie/UserConfig.h:                   #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_NEUROSKYTGAM_AANTAL != 1
  #error Zet SENSOR_NEUROSKYTGAM_AANTAL in src/Configuratie/Sensoren/ConfigNeuroSkyTGAM.h op 1 voor deze test.
#endif

#if EXTENDER_MAX14830_BRONKLOK_HZ == 0
  #error Stel EXTENDER_MAX14830_BRONKLOK_HZ in op de werkelijke oscillatorfrequentie van jouw MAX14830-module voordat je deze test uitvoert.
#endif

#if EXTENDER_MAX14830_I2C_AANTAL == 0
  #error Zet EXTENDER_MAX14830_I2C_AANTAL in src/Configuratie/Extenders/ConfigMAX14830I2C.h op minstens 1 voor deze test.
#endif

#if EXTENDER_MAX14830_I2C_AANTAL == 1
ExtenderMAX14830I2C extender(&Native, GedeeldeBusComponent::UART_MAX14830, I2C_ADDRESS_EXTENDER_MAX14830_I2C_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_MAX14830_I2C_1_IRQ);
#else
ExtenderMAX14830I2C extender(&Native, GedeeldeBusComponent::UART_MAX14830, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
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
  if (sensor->LeesHoofdwaarde(waarde)) {
    GA_SERIAL.print(F("Attention (0-100): "));
    GA_SERIAL.println(waarde);
    if (sensor->LeesMeditatie(waarde)) {
      GA_SERIAL.print(F("Meditation (0-100): ")); GA_SERIAL.println(waarde);
    }
    uint32_t banden[8] = {};
    if (sensor->LeesEEGBanden(banden)) {
      GA_SERIAL.print(F("EEG delta/theta/lowalpha/highalpha/lowbeta/highbeta/lowgamma/midgamma: "));
      for (uint8_t i = 0; i < 8; ++i) { GA_SERIAL.print(banden[i]); GA_SERIAL.print(' '); }
      GA_SERIAL.println();
    }
  }
  // Geen volledig ontvangen/valide frame is geen fout in deze loop; volgende iteratie probeert opnieuw.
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

// Keuze 7: eerst de sensor, daarna Data, als laatste de Extender.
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

  const bool extenderSignedOff = extender.afmelden();
  ToonResultaat(F("MAX14830 afmelden"), extenderSignedOff);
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

  GA_SERIAL.println(F("TEST: Sensor_NeuroSkyTGAM_MAX14830I2C"));
  GA_SERIAL.println(F("MEETTEST: Controleer valide attention, meditation en EEG-banden bij goed contact."));

  bool gelukt = extender.aanmelden();
  ToonResultaat(F("MAX14830 aanmelden"), gelukt);

  if (gelukt) {
    gelukt = extender.controleren();
    ToonResultaat(F("MAX14830 controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.inpluggen();
    ToonResultaat(F("MAX14830 inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.activeren();
    ToonResultaat(F("MAX14830 activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);

  if (gelukt) {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
    if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
    ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

    sensor = GedeeldeBusNewComponent<NeuroSkyTGAM>(&extender, GedeeldeBusComponent::NeuroSkyTGAM, static_cast<uint8_t>(ExtenderMAX14830I2C::ExtenderPins::EP_UART0));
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
