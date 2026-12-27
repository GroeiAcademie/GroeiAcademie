// ============================================================================
// Sensor: DS3231 via TCA9548A en MCP23S17
// ============================================================================
// Test alle fases, de meetfuncties en Data van de DS3231, met een menu.
// Let op: geeft de DS3231 signalen van 3,3V op zijn hulppinnen, voed de MCP23S17 dan ook met 3,3V, anders leest hij ze niet als hoog.
// ============================================================================
// Aansluiten (DS3231-module, UNO R4):
//   32K blijft los,
//   SQW -> GPA0 van de MCP23S17,
//   SCL -> SC0 van de TCA9548A,
//   SDA -> SD0 van de TCA9548A,
//   VCC -> 5V,
//   GND -> GND.
//
// Aansluiten (TCA9548A-module, UNO R4):
//   VIN          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   RST          -> 5V (altijd hoog),
//   A0, A1 en A2 -> GND (adres 0x70),
//   SD0          -> SDA van de DS3231,
//   SC0          -> SCL van de DS3231.
//
// Aansluiten (MCP23S17-module, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   CS           -> D9 (EXTENDER_MCP23S17_1_CS_PIN),
//   SCK          -> D13,
//   SI           -> D11 (MOSI),
//   SO           -> D12 (MISO),
//   A0, A1 en A2 -> GND,
//   RESET        -> 5V (altijd hoog),
//   INTA         blijft los,
//   INTB         blijft los,
//   GPA0         -> SQW van de DS3231.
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
//   src/Configuratie/Extenders/ConfigTCA9548A.h:  #define EXTENDER_TCA9548A_AANTAL 1
//                                                 #define I2C_ADDRESS_EXTENDER_TCA9548A_1 0x70
//   src/Configuratie/Extenders/ConfigMCP23S17.h:  #define EXTENDER_MCP23S17_AANTAL 1
//                                                 #define EXTENDER_MCP23S17_1_CS_PIN HardwareResourcePin::NP_D9
//   src/Configuratie/Sensoren/ConfigDS3231.h:     #define SENSOR_DS3231_AANTAL 1
//                                                 #define I2C_ADDRESS_SENSOR_DS3231_1 0x68
//   src/Configuratie/UserConfig.h:                #define GEDEELDE_BUS_MIXED_PINS 1
//                                                 #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_DS3231_AANTAL != 1
  #error Zet SENSOR_DS3231_AANTAL in src/Configuratie/Sensoren/ConfigDS3231.h op 1 voor deze test.
#endif

#if EXTENDER_TCA9548A_AANTAL == 0
  #error Zet EXTENDER_TCA9548A_AANTAL in src/Configuratie/Extenders/ConfigTCA9548A.h op minstens 1 voor deze test.
#endif

#if EXTENDER_MCP23S17_AANTAL == 0 || !GEDEELDE_BUS_MIXED_PINS
  #error Deze test vereist EXTENDER_MCP23S17_AANTAL > 0 in src/Configuratie/Extenders/ConfigMCP23S17.h en GEDEELDE_BUS_MIXED_PINS.
#endif

#if EXTENDER_TCA9548A_AANTAL == 1
ExtenderTCA9548A extender(&Native, GedeeldeBusComponent::I2C_MULTIPLEXER_TCA9548A, I2C_ADDRESS_EXTENDER_TCA9548A_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_TCA9548A_1_RESET);
#else
ExtenderTCA9548A extender(&Native, GedeeldeBusComponent::I2C_MULTIPLEXER_TCA9548A, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
#endif

#if EXTENDER_MCP23S17_AANTAL == 1
ExtenderMCP23S17 extenderMCP23S17(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23S17, EXTENDER_MCP23S17_1_CS_PIN, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI);
#else
ExtenderMCP23S17 extenderMCP23S17(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23S17, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, 0);
#endif

HardwareResourceTypeI2C apparaat(&extender, GedeeldeBusComponent::DS3231, I2C_ADDRESS_SENSOR_DS3231_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, HardwareResourceToegang::GEDEELD, 0);
DS3231* sensor = nullptr;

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
      if (sensor->ReadSQW(toestand)) {
        GA_SERIAL.print(F("SQW: "));
        GA_SERIAL.println(toestand);
      } else {
        GA_SERIAL.println(F("SQW: UITLEESFOUT"));
      }
    }
  }
  DateTime datumTijd;
  if (sensor->LeesDatumTijd(datumTijd)) {
    GA_SERIAL.print(F("Datum/tijd: "));
    GA_SERIAL.print(datumTijd.year()); GA_SERIAL.print('-');
    GA_SERIAL.print(datumTijd.month()); GA_SERIAL.print('-');
    GA_SERIAL.print(datumTijd.day()); GA_SERIAL.print(' ');
    GA_SERIAL.print(datumTijd.hour()); GA_SERIAL.print(':');
    GA_SERIAL.print(datumTijd.minute()); GA_SERIAL.print(':');
    GA_SERIAL.println(datumTijd.second());
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
    GA_SERIAL.print(F("Unix-tijd (s): "));
    GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(1));
    GA_SERIAL.print(F("Chiptemperatuur (C): "));
    GA_SERIAL.println(sensor->ReadQueueOrStackFloat(2));
#endif
  } else {
    GA_SERIAL.println(F("Datum/tijd: GEEN GELDIGE METING (controleer voeding en klokinstelling)"));
  }
  delay(250);
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  DateTime datumTijd;
  return sensor->LeesDatumTijd(datumTijd);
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
  ToonResultaat(F("LeesDatumTijd"), gelukt);

  // De tijd lezen, dezelfde tijd opnieuw zetten en weer lezen.
  DateTime datumTijd;
  const bool timeRead = sensor->LeesDatumTijd(datumTijd);
  const bool timeSet = timeRead && sensor->ZetDatumTijd(datumTijd);
  ToonResultaat(F("ZetDatumTijd"), timeSet);

  DateTime readBackTime;
  const bool timeCorrect = sensor->LeesDatumTijd(readBackTime) && readBackTime.unixtime() - datumTijd.unixtime() <= 2UL;
  ToonResultaat(F("LeesDatumTijd = gezette tijd"), timeCorrect);
  gelukt = gelukt && timeSet && timeCorrect;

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

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, Unix-tijd: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(1));

  const float channel2 = sensor->ReadQueueOrStackFloat(2);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, temperatuur van de chip (C): "));

  if (isnan(channel2)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel2);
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
  const uint32_t previousValueChannel2 = sensor->QueueOrStack[1].lastValueUInt32;
  sensor->QueueOrStack[1].lastValueUInt32 = noNewValueMarker;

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

  uint32_t sensorValue = 0;
  const bool sensorReadBack = sensor->StreamingRead(1, sensorValue) && sensorValue == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("StreamingRead via DS3231 = laatste meting"), sensorReadBack);

  // Kanaal 2 heeft een ander type (float): ook dat teruglezen.
  bool channel2ReadBack = true;

  if (channel2Measured) {
    const SensorQueueOrStack lastChannel2 = sensor->QueueOrStack[1];
    SensorQueueOrStack readBackChannel2 = lastChannel2;
    readBackChannel2.lastValueUInt32 = ~lastChannel2.lastValueUInt32;
    channel2ReadBack = Data->StreamingRead(*sensor, 2, readBackChannel2) && readBackChannel2.lastValueUInt32 == lastChannel2.lastValueUInt32;
    ToonResultaat(F("StreamingRead via Data, temperatuur van de chip (C) = laatste waarde"), channel2ReadBack);

    float channel2Value = NAN;
    const bool channel2SensorReadBack = sensor->StreamingRead(2, channel2Value) && channel2Value == lastChannel2.lastValueFloat;
    ToonResultaat(F("StreamingRead via DS3231, temperatuur van de chip (C) = laatste waarde"), channel2SensorReadBack);
    channel2ReadBack = channel2ReadBack && channel2SensorReadBack;
  } else {
    GA_SERIAL.println(F("temperatuur van de chip (C): NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel2ReadBack;

  if (storageCorrect && !channel2Measured) {
    GA_SERIAL.println(F("RESULTAAT FLASH: NIET GETEST, geen temperatuur van de chip (C) gemeten"));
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

  uint32_t sensorValue = 0;
  const bool sensorReadBack = sensor->RecordRead(1, sensorValue) && sensorValue == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("RecordRead via DS3231 = laatste meting"), sensorReadBack);

  // Kanaal 2 heeft een ander type (float): ook dat teruglezen.
  bool channel2ReadBack = true;

  if (channel2Measured) {
    const SensorQueueOrStack lastChannel2 = sensor->QueueOrStack[1];
    SensorQueueOrStack readBackChannel2 = lastChannel2;
    readBackChannel2.lastValueUInt32 = ~lastChannel2.lastValueUInt32;
    channel2ReadBack = Data->RecordRead(*sensor, 2, readBackChannel2) && readBackChannel2.lastValueUInt32 == lastChannel2.lastValueUInt32;
    ToonResultaat(F("RecordRead via Data, temperatuur van de chip (C) = laatste waarde"), channel2ReadBack);

    float channel2Value = NAN;
    const bool channel2SensorReadBack = sensor->RecordRead(2, channel2Value) && channel2Value == lastChannel2.lastValueFloat;
    ToonResultaat(F("RecordRead via DS3231, temperatuur van de chip (C) = laatste waarde"), channel2SensorReadBack);
    channel2ReadBack = channel2ReadBack && channel2SensorReadBack;
  } else {
    GA_SERIAL.println(F("temperatuur van de chip (C): NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel2ReadBack;

  if (storageCorrect && !channel2Measured) {
    GA_SERIAL.println(F("RESULTAAT microSD: NIET GETEST, geen temperatuur van de chip (C) gemeten"));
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
  ToonResultaat(F("DS3231 afmelden"), sensorSignedOff);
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
  ToonResultaat(F("DS3231 op I2C afmelden"), apparaatSignedOff);
  gelukt = gelukt && apparaatSignedOff;

  const bool extenderMCP23S17SignedOff = extenderMCP23S17.afmelden();
  ToonResultaat(F("MCP23S17 afmelden"), extenderMCP23S17SignedOff);
  gelukt = gelukt && extenderMCP23S17SignedOff;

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

  GA_SERIAL.println(F("TEST: Sensor_DS3231_TCA9548A_MCP23S17_MIXED"));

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
    gelukt = extenderMCP23S17.aanmelden();
    ToonResultaat(F("MCP23S17 aanmelden"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderMCP23S17.controleren();
    ToonResultaat(F("MCP23S17 controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderMCP23S17.inpluggen();
    ToonResultaat(F("MCP23S17 inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderMCP23S17.activeren();
    ToonResultaat(F("MCP23S17 activeren"), gelukt);
  }

  if (gelukt) {
    gelukt = apparaat.aanmelden();
    ToonResultaat(F("DS3231 op I2C aanmelden"), gelukt);
  }

  if (gelukt) {
    gelukt = apparaat.controleren();
    ToonResultaat(F("DS3231 op I2C controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = apparaat.inpluggen();
    ToonResultaat(F("DS3231 op I2C inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = apparaat.activeren();
    ToonResultaat(F("DS3231 op I2C activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&apparaat);

  if (gelukt) {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
    if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
    ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

    sensor = GedeeldeBusNewComponent<DS3231>(&apparaat, GedeeldeBusComponent::DS3231, &extenderMCP23S17, static_cast<uint8_t>(ExtenderMCP23S17::ExtenderPins::EP_GPA0));
    ToonResultaat(F("DS3231 aanmelden/controleren/inpluggen/activeren"), sensor != nullptr);
  }

  if (sensor != nullptr) {
    DateTime datumTijd;

    if (!sensor->LeesDatumTijd(datumTijd)) {
      // Nog geen geldige tijd (nieuwe knoopcel of batterijverlies): een keer de compileertijd instellen.
      GA_SERIAL.println(F("KLOK: geen geldige tijd, compileertijd instellen"));
      ToonResultaat(F("ZetDatumTijd"), sensor->ZetDatumTijd(DateTime(F(__DATE__), F(__TIME__))));
    }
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
