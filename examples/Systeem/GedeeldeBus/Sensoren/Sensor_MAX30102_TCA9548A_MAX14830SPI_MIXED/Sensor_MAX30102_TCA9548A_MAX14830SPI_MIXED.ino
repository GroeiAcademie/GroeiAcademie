// ============================================================================
// Sensor: MAX30102 via TCA9548A en MAX14830
// ============================================================================
// Test alle fases, de meetfuncties en Data van de MAX30102, met een menu.
// Let op: geeft de MAX30102 signalen van 3,3V op zijn hulppinnen, voed de MAX14830 dan ook met 3,3V, anders leest hij ze niet als hoog.
// Let op: deze Extender werkt op 3,3V. Gebruik bij een board van 5V een niveauomzetter.
// ============================================================================
// Aansluiten (MAX30102-module, UNO R4):
//   VIN -> 5V,
//   GND -> GND,
//   SDA -> SD0 van de TCA9548A,
//   SCL -> SC0 van de TCA9548A,
//   INT -> GPIO0 van de MAX14830.
//
// Aansluiten (TCA9548A-module, UNO R4):
//   VIN          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   RST          -> 5V (altijd hoog),
//   A0, A1 en A2 -> GND (adres 0x70),
//   SD0          -> SDA van de MAX30102,
//   SC0          -> SCL van de MAX30102.
//
// Aansluiten (MAX14830-module, SPI, UNO R4):
//   VCC   -> 3,3V,
//   GND   -> GND,
//   CS    -> D9 (EXTENDER_MAX14830_SPI_1_CS_PIN),
//   SCLK  -> D13 (SCK),
//   DIN   -> D11 (MOSI),
//   DOUT  -> D12 (MISO),
//   IRQ   blijft los,
//   GPIO0 -> INT van de MAX30102.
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
// MOSI, MISO en SCK op andere boards:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigTCA9548A.h:     #define EXTENDER_TCA9548A_AANTAL 1
//                                                    #define I2C_ADDRESS_EXTENDER_TCA9548A_1 0x70
//   src/Configuratie/Extenders/ConfigMAX14830SPI.h:  #define EXTENDER_MAX14830_BRONKLOK_HZ 3686400
//                                                    #define EXTENDER_MAX14830_BRONKLOK_KRISTAL 1
//                                                    #define EXTENDER_MAX14830_SPI_AANTAL 1
//                                                    #define EXTENDER_MAX14830_SPI_1_CS_PIN HardwareResourcePin::NP_D9
//   src/Configuratie/Sensoren/ConfigMAX30102.h:      #define SENSOR_MAX30102_AANTAL 1
//                                                    #define I2C_ADDRESS_SENSOR_MAX30102_1 0x57
//   src/Configuratie/UserConfig.h:                   #define GEDEELDE_BUS_MIXED_PINS 1
//                                                    #define DEBUG   (alleen voor de keuze Diagnose)
//   3686400 is een voorbeeld: zet hier de frequentie van het kristal op jouw module.
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_MAX30102_AANTAL != 1
  #error Zet SENSOR_MAX30102_AANTAL in src/Configuratie/Sensoren/ConfigMAX30102.h op 1 voor deze test.
#endif

#if EXTENDER_TCA9548A_AANTAL == 0
  #error Zet EXTENDER_TCA9548A_AANTAL in src/Configuratie/Extenders/ConfigTCA9548A.h op minstens 1 voor deze test.
#endif

#if EXTENDER_MAX14830_SPI_AANTAL == 0
  #error Zet EXTENDER_MAX14830_SPI_AANTAL in src/Configuratie/Extenders/ConfigMAX14830SPI.h op minstens 1 voor deze test.
#endif

#if !GEDEELDE_BUS_MIXED_PINS
  #error Zet GEDEELDE_BUS_MIXED_PINS op 1 in UserConfig.h voor deze test.
#endif

#if EXTENDER_MAX14830_BRONKLOK_HZ == 0
  #error Stel EXTENDER_MAX14830_BRONKLOK_HZ in op de werkelijke oscillatorfrequentie van jouw MAX14830-module voordat je deze test uitvoert.
#endif

#if EXTENDER_TCA9548A_AANTAL == 1
ExtenderTCA9548A extender(&Native, GedeeldeBusComponent::I2C_MULTIPLEXER_TCA9548A, I2C_ADDRESS_EXTENDER_TCA9548A_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_TCA9548A_1_RESET);
#else
ExtenderTCA9548A extender(&Native, GedeeldeBusComponent::I2C_MULTIPLEXER_TCA9548A, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
#endif

#if EXTENDER_MAX14830_SPI_AANTAL == 1
ExtenderMAX14830SPI extenderMAX14830SPI(&Native, GedeeldeBusComponent::UART_MAX14830, EXTENDER_MAX14830_SPI_1_CS_PIN, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, EXTENDER_MAX14830_SPI_1_IRQ);
#else
ExtenderMAX14830SPI extenderMAX14830SPI(&Native, GedeeldeBusComponent::UART_MAX14830, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, 0);
#endif

HardwareResourceTypeI2C apparaat(&extender, GedeeldeBusComponent::MAX30102, I2C_ADDRESS_SENSOR_MAX30102_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, HardwareResourceToegang::GEDEELD, 0);
MAX30102* sensor = nullptr;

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
  // Hulppin(nen) via de tweede Extender.
  {
    static unsigned long laatsteRapport = 0;
    if (millis() - laatsteRapport >= 500UL) {
      laatsteRapport = millis();
      bool toestand = false;
      if (sensor->ReadINT(toestand)) {
        GA_SERIAL.print(F("INT: "));
        GA_SERIAL.println(toestand);
      } else {
        GA_SERIAL.println(F("INT: UITLEESFOUT"));
      }
    }
  }
  float waarde = NAN;
  if (sensor->LeesHoofdwaarde(waarde)) {
    // Sensor blijft uitlezen; alleen de Serial-uitvoer wordt beperkt.
    static unsigned long laatsteRapport = 0;
    if (millis() - laatsteRapport < 200UL) return;
    laatsteRapport = millis();
    GA_SERIAL.print(F("IR (ruwe telling, geen SpO2): "));
    GA_SERIAL.println(waarde);
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
    GA_SERIAL.print(F("IR (ruwe telling): "));
    GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(1));
    GA_SERIAL.print(F("Rood (ruwe telling): "));
    GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(2));
#endif
    GA_SERIAL.print(F("Verloren FIFO-samples (driver): "));
    GA_SERIAL.println(sensor->aantalVerlorenSamples);
  }
  // Een false-resultaat kan ook betekenen: conversie nog bezig of geen verse sample.
  // Geen delay: de bestaande FIFO bevat slechts een beperkt aantal samples.
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  float waarde = NAN;
  const unsigned long startMS = millis();

  while (millis() - startMS < 2000UL) {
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

  // ReadHeartRateBeatsPerMinute().
  float heartRateBeatsPerMinute = NAN;
  const bool heartRateBeatsPerMinuteSucceeded = sensor->ReadHeartRateBeatsPerMinute(heartRateBeatsPerMinute);
  GA_SERIAL.print(F("ReadHeartRateBeatsPerMinute, hartslag (BPM): "));

  if (heartRateBeatsPerMinuteSucceeded) {
    GA_SERIAL.println(heartRateBeatsPerMinute);
  } else {
    GA_SERIAL.println(F("nog geen geldige hartslag (leg een vinger stil op de sensor)"));
  }

  // ReadOxygenSaturationPercent().
  float oxygenSaturationPercent = NAN;
  const bool oxygenSaturationPercentSucceeded = sensor->ReadOxygenSaturationPercent(oxygenSaturationPercent);
  GA_SERIAL.print(F("ReadOxygenSaturationPercent, zuurstof in het bloed (%): "));

  if (oxygenSaturationPercentSucceeded) {
    GA_SERIAL.println(oxygenSaturationPercent);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde (leg een vinger stil op de sensor)"));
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
  while (sensor->ReadQueueOrStackStatus(1) >= 0) { (void)sensor->ReadQueueOrStackUInt32(1); }

  // Een geslaagde meting schrijft de sensor zelf naar Data met WriteQueueOrStack().
  bool gelukt = ReadOneMeasurement();
  ToonResultaat(F("Meting"), gelukt);

  const int8_t queueStatus = sensor->ReadQueueOrStackStatus(1);
  ToonResultaat(F("WriteQueueOrStack en ReadQueueOrStackStatus"), queueStatus >= 0);
  gelukt = gelukt && queueStatus >= 0;

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, infrarood, ruwe waarde: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(1));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, rood, ruwe waarde: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(2));

  const float channel3 = sensor->ReadQueueOrStackFloat(3);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, hartslag (BPM): "));

  if (isnan(channel3)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel3);
  }

  const float channel4 = sensor->ReadQueueOrStackFloat(4);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, zuurstof in het bloed (%): "));

  if (isnan(channel4)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel4);
  }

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

  // Vijf seconden meten: zo komen ook de hartslag en de zuurstof in de opname, met een vinger op de sensor.
  float infraredValue = NAN;
  const unsigned long recordStartMS = millis();

  while (millis() - recordStartMS < 5000UL) {
    (void)sensor->LeesHoofdwaarde(infraredValue);
    yield();
  }

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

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

  uint32_t sensorValue = 0;
  const bool sensorReadBack = sensor->StreamingRead(1, sensorValue) && sensorValue == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("StreamingRead via MAX30102 = laatste meting"), sensorReadBack);

  // Kanaal 3 heeft een ander type (float): ook dat teruglezen.
  bool channel3ReadBack = true;

  if (channel3Measured) {
    const SensorQueueOrStack lastChannel3 = sensor->QueueOrStack[2];
    SensorQueueOrStack readBackChannel3 = lastChannel3;
    readBackChannel3.lastValueUInt32 = ~lastChannel3.lastValueUInt32;
    channel3ReadBack = Data->StreamingRead(*sensor, 3, readBackChannel3) && readBackChannel3.lastValueUInt32 == lastChannel3.lastValueUInt32;
    ToonResultaat(F("StreamingRead via Data, hartslag (BPM) = laatste waarde"), channel3ReadBack);

    float channel3Value = NAN;
    const bool channel3SensorReadBack = sensor->StreamingRead(3, channel3Value) && channel3Value == lastChannel3.lastValueFloat;
    ToonResultaat(F("StreamingRead via MAX30102, hartslag (BPM) = laatste waarde"), channel3SensorReadBack);
    channel3ReadBack = channel3ReadBack && channel3SensorReadBack;
  } else {
    GA_SERIAL.println(F("hartslag (BPM): NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel3ReadBack;

  if (storageCorrect && !channel3Measured) {
    GA_SERIAL.println(F("RESULTAAT FLASH: NIET GETEST, geen hartslag (BPM) gemeten"));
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

  // Vijf seconden meten: zo komen ook de hartslag en de zuurstof in de opname, met een vinger op de sensor.
  float infraredValue = NAN;
  const unsigned long recordStartMS = millis();

  while (millis() - recordStartMS < 5000UL) {
    (void)sensor->LeesHoofdwaarde(infraredValue);
    yield();
  }

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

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

  uint32_t sensorValue = 0;
  const bool sensorReadBack = sensor->RecordRead(1, sensorValue) && sensorValue == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("RecordRead via MAX30102 = laatste meting"), sensorReadBack);

  // Kanaal 3 heeft een ander type (float): ook dat teruglezen.
  bool channel3ReadBack = true;

  if (channel3Measured) {
    const SensorQueueOrStack lastChannel3 = sensor->QueueOrStack[2];
    SensorQueueOrStack readBackChannel3 = lastChannel3;
    readBackChannel3.lastValueUInt32 = ~lastChannel3.lastValueUInt32;
    channel3ReadBack = Data->RecordRead(*sensor, 3, readBackChannel3) && readBackChannel3.lastValueUInt32 == lastChannel3.lastValueUInt32;
    ToonResultaat(F("RecordRead via Data, hartslag (BPM) = laatste waarde"), channel3ReadBack);

    float channel3Value = NAN;
    const bool channel3SensorReadBack = sensor->RecordRead(3, channel3Value) && channel3Value == lastChannel3.lastValueFloat;
    ToonResultaat(F("RecordRead via MAX30102, hartslag (BPM) = laatste waarde"), channel3SensorReadBack);
    channel3ReadBack = channel3ReadBack && channel3SensorReadBack;
  } else {
    GA_SERIAL.println(F("hartslag (BPM): NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel3ReadBack;

  if (storageCorrect && !channel3Measured) {
    GA_SERIAL.println(F("RESULTAAT microSD: NIET GETEST, geen hartslag (BPM) gemeten"));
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
  ToonResultaat(F("MAX30102 afmelden"), sensorSignedOff);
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

  const bool apparaatSignedOff = apparaat.afmelden();
  ToonResultaat(F("MAX30102 op I2C afmelden"), apparaatSignedOff);
  gelukt = gelukt && apparaatSignedOff;

  const bool extenderMAX14830SPISignedOff = extenderMAX14830SPI.afmelden();
  ToonResultaat(F("MAX14830 afmelden"), extenderMAX14830SPISignedOff);
  gelukt = gelukt && extenderMAX14830SPISignedOff;

  const bool extenderSignedOff = extender.afmelden();
  ToonResultaat(F("TCA9548A afmelden"), extenderSignedOff);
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

  GA_SERIAL.println(F("TEST: Sensor_MAX30102_TCA9548A_MAX14830SPI_MIXED"));

  bool gelukt = extender.aanmelden();
  ToonResultaat(F("TCA9548A aanmelden"), gelukt);

  if (gelukt) {
    gelukt = extender.controleren();
    ToonResultaat(F("TCA9548A controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.inpluggen();
    ToonResultaat(F("TCA9548A inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.activeren();
    ToonResultaat(F("TCA9548A activeren"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderMAX14830SPI.aanmelden();
    ToonResultaat(F("MAX14830 aanmelden"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderMAX14830SPI.controleren();
    ToonResultaat(F("MAX14830 controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderMAX14830SPI.inpluggen();
    ToonResultaat(F("MAX14830 inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderMAX14830SPI.activeren();
    ToonResultaat(F("MAX14830 activeren"), gelukt);
  }

  if (gelukt) {
    gelukt = apparaat.aanmelden();
    ToonResultaat(F("MAX30102 op I2C aanmelden"), gelukt);
  }

  if (gelukt) {
    gelukt = apparaat.controleren();
    ToonResultaat(F("MAX30102 op I2C controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = apparaat.inpluggen();
    ToonResultaat(F("MAX30102 op I2C inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = apparaat.activeren();
    ToonResultaat(F("MAX30102 op I2C activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&apparaat);

  if (gelukt) {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
    if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
    ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

    sensor = GedeeldeBusNewComponent<MAX30102>(&apparaat, GedeeldeBusComponent::MAX30102, &extenderMAX14830SPI, static_cast<uint8_t>(ExtenderMAX14830SPI::ExtenderPins::EP_GPIO0));
    ToonResultaat(F("MAX30102 aanmelden/controleren/inpluggen/activeren"), sensor != nullptr);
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
