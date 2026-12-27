// ============================================================================
// Sensor: BME688 via TCA9548A
// ============================================================================
// Test alle fases, de meetfuncties en Data van de BME688, met een menu.
// ============================================================================
// Aansluiten (BME688-module, UNO R4):
//   VCC -> 3,3V,
//   GND -> GND,
//   SCL -> SC0 van de TCA9548A,
//   SDA -> SD0 van de TCA9548A,
//   SDO -> 3,3V (adres 0x77),
//   CS  -> 3,3V (I2C).
//
// Aansluiten (TCA9548A-module, UNO R4):
//   VIN          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   RST          -> 5V (altijd hoog),
//   A0, A1 en A2 -> GND (adres 0x70),
//   SD0          -> SDA van de BME688,
//   SC0          -> SCL van de BME688.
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
//   src/Configuratie/Extenders/ConfigTCA9548A.h:  #define EXTENDER_TCA9548A_AANTAL 1
//                                                 #define I2C_ADDRESS_EXTENDER_TCA9548A_1 0x70
//   src/Configuratie/Sensoren/ConfigBME688.h:     #define SENSOR_BME688_AANTAL 1
//                                                 #define I2C_ADDRESS_SENSOR_BME688_1 0x77
//   src/Configuratie/UserConfig.h:                #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_BME688_AANTAL != 1
  #error Zet SENSOR_BME688_AANTAL in src/Configuratie/Sensoren/ConfigBME688.h op 1 voor deze test.
#endif

#if EXTENDER_TCA9548A_AANTAL == 0
  #error Zet EXTENDER_TCA9548A_AANTAL in src/Configuratie/Extenders/ConfigTCA9548A.h op minstens 1 voor deze test.
#endif

#if EXTENDER_TCA9548A_AANTAL == 1
ExtenderTCA9548A extender(&Native, GedeeldeBusComponent::I2C_MULTIPLEXER_TCA9548A, I2C_ADDRESS_EXTENDER_TCA9548A_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_TCA9548A_1_RESET);
#else
ExtenderTCA9548A extender(&Native, GedeeldeBusComponent::I2C_MULTIPLEXER_TCA9548A, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
#endif

HardwareResourceTypeI2C apparaat(&extender, GedeeldeBusComponent::BME688, I2C_ADDRESS_SENSOR_BME688_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, HardwareResourceToegang::GEDEELD, 0);
BME68x* sensor = nullptr;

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
    GA_SERIAL.print(F("Temperatuur (C): "));
    GA_SERIAL.println(waarde);
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
    GA_SERIAL.print(F("Temperatuur (C): "));
    GA_SERIAL.println(sensor->ReadQueueOrStackFloat(1));
    GA_SERIAL.print(F("Luchtdruk (Pa): "));
    GA_SERIAL.println(sensor->ReadQueueOrStackFloat(2));
    GA_SERIAL.print(F("Luchtvochtigheid (%RH): "));
    GA_SERIAL.println(sensor->ReadQueueOrStackFloat(3));
    GA_SERIAL.print(F("Gasweerstand (ohm): "));
    GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(4));
#endif
  }
  // Een false-resultaat kan ook betekenen: conversie nog bezig of geen verse sample.
  delay(250);
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  float waarde = NAN;
  const unsigned long startMS = millis();

  while (millis() - startMS < 3000UL) {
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
  GA_SERIAL.print(F("ReadQueueOrStackFloat, temperatuur (C): "));

  if (isnan(channel1)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel1);
  }

  const float channel2 = sensor->ReadQueueOrStackFloat(2);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, luchtdruk (Pa): "));

  if (isnan(channel2)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel2);
  }

  const float channel3 = sensor->ReadQueueOrStackFloat(3);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, vochtigheid (%): "));

  if (isnan(channel3)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel3);
  }

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, gasweerstand (Ohm): "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(4));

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
  const uint32_t previousValueChannel4 = sensor->QueueOrStack[3].lastValueUInt32;
  sensor->QueueOrStack[3].lastValueUInt32 = noNewValueMarker;

  for (uint8_t teller = 0; teller < 3; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("3 metingen"), gelukt);

  const bool channel4Measured = sensor->QueueOrStack[3].lastValueUInt32 != noNewValueMarker;
  if (!channel4Measured) sensor->QueueOrStack[3].lastValueUInt32 = previousValueChannel4;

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
  ToonResultaat(F("StreamingRead via BME688 = laatste meting"), sensorReadBack);

  // Kanaal 4 heeft een ander type (uint32_t): ook dat teruglezen.
  bool channel4ReadBack = true;

  if (channel4Measured) {
    const SensorQueueOrStack lastChannel4 = sensor->QueueOrStack[3];
    SensorQueueOrStack readBackChannel4 = lastChannel4;
    readBackChannel4.lastValueUInt32 = ~lastChannel4.lastValueUInt32;
    channel4ReadBack = Data->StreamingRead(*sensor, 4, readBackChannel4) && readBackChannel4.lastValueUInt32 == lastChannel4.lastValueUInt32;
    ToonResultaat(F("StreamingRead via Data, gasweerstand (Ohm) = laatste waarde"), channel4ReadBack);

    uint32_t channel4Value = 0;
    const bool channel4SensorReadBack = sensor->StreamingRead(4, channel4Value) && channel4Value == lastChannel4.lastValueUInt32;
    ToonResultaat(F("StreamingRead via BME688, gasweerstand (Ohm) = laatste waarde"), channel4SensorReadBack);
    channel4ReadBack = channel4ReadBack && channel4SensorReadBack;
  } else {
    GA_SERIAL.println(F("gasweerstand (Ohm): NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel4ReadBack;

  if (storageCorrect && !channel4Measured) {
    GA_SERIAL.println(F("RESULTAAT FLASH: NIET GETEST, geen gasweerstand (Ohm) gemeten"));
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
  const uint32_t previousValueChannel4 = sensor->QueueOrStack[3].lastValueUInt32;
  sensor->QueueOrStack[3].lastValueUInt32 = noNewValueMarker;

  for (uint8_t teller = 0; teller < 3; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("3 metingen"), gelukt);

  const bool channel4Measured = sensor->QueueOrStack[3].lastValueUInt32 != noNewValueMarker;
  if (!channel4Measured) sensor->QueueOrStack[3].lastValueUInt32 = previousValueChannel4;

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
  ToonResultaat(F("RecordRead via BME688 = laatste meting"), sensorReadBack);

  // Kanaal 4 heeft een ander type (uint32_t): ook dat teruglezen.
  bool channel4ReadBack = true;

  if (channel4Measured) {
    const SensorQueueOrStack lastChannel4 = sensor->QueueOrStack[3];
    SensorQueueOrStack readBackChannel4 = lastChannel4;
    readBackChannel4.lastValueUInt32 = ~lastChannel4.lastValueUInt32;
    channel4ReadBack = Data->RecordRead(*sensor, 4, readBackChannel4) && readBackChannel4.lastValueUInt32 == lastChannel4.lastValueUInt32;
    ToonResultaat(F("RecordRead via Data, gasweerstand (Ohm) = laatste waarde"), channel4ReadBack);

    uint32_t channel4Value = 0;
    const bool channel4SensorReadBack = sensor->RecordRead(4, channel4Value) && channel4Value == lastChannel4.lastValueUInt32;
    ToonResultaat(F("RecordRead via BME688, gasweerstand (Ohm) = laatste waarde"), channel4SensorReadBack);
    channel4ReadBack = channel4ReadBack && channel4SensorReadBack;
  } else {
    GA_SERIAL.println(F("gasweerstand (Ohm): NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel4ReadBack;

  if (storageCorrect && !channel4Measured) {
    GA_SERIAL.println(F("RESULTAAT microSD: NIET GETEST, geen gasweerstand (Ohm) gemeten"));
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
  ToonResultaat(F("BME688 afmelden"), sensorSignedOff);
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
  ToonResultaat(F("BME688 op I2C afmelden"), apparaatSignedOff);
  gelukt = gelukt && apparaatSignedOff;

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

  GA_SERIAL.println(F("TEST: Sensor_BME68x_TCA9548A"));
  GA_SERIAL.println(F("MEETTEST: Verander temperatuur/vocht; Data toont ook druk en gasweerstand."));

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
    gelukt = apparaat.aanmelden();
    ToonResultaat(F("BME688 op I2C aanmelden"), gelukt);
  }

  if (gelukt) {
    gelukt = apparaat.controleren();
    ToonResultaat(F("BME688 op I2C controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = apparaat.inpluggen();
    ToonResultaat(F("BME688 op I2C inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = apparaat.activeren();
    ToonResultaat(F("BME688 op I2C activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&apparaat);

  if (gelukt) {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
    if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
    ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

    sensor = GedeeldeBusNewComponent<BME68x>(&apparaat, GedeeldeBusComponent::BME688);
    ToonResultaat(F("BME688 aanmelden/controleren/inpluggen/activeren"), sensor != nullptr);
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
