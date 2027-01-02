// ============================================================================
// Sensor: DS3231
// ============================================================================
// Test alle fases, de meetfuncties en Data van de DS3231, met een menu.
// ============================================================================
// Aansluiten (DS3231-module, UNO R4):
//   32K blijft los,
//   SQW blijft los,
//   SCL -> SCL,
//   SDA -> SDA,
//   VCC -> 5V,
//   GND -> GND.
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
//   src/Configuratie/Sensoren/ConfigDS3231.h:  #define SENSOR_DS3231_AANTAL 1
//                                              #define I2C_ADDRESS_SENSOR_DS3231_1 0x68
//   src/Configuratie/UserConfig.h:             #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_DS3231_AANTAL != 1
#error SENSOR_DS3231_AANTAL in src/Configuratie/Sensoren/ConfigDS3231.h moet 1 zijn voor deze hardwaretest.
#endif

HardwareResourceTypeI2C apparaat(&Native, GedeeldeBusComponent::DS3231, I2C_ADDRESS_SENSOR_DS3231_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, HardwareResourceToegang::GEDEELD);
DS3231* klok = nullptr;
void ToonDatumTijd(const DateTime& datumTijd) {
 char tekst[20];
 snprintf(tekst, sizeof(tekst), "%04u-%02u-%02u %02u:%02u:%02u", datumTijd.year(), datumTijd.month(), datumTijd.day(), datumTijd.hour(), datumTijd.minute(), datumTijd.second());
 GA_SERIAL.println(tekst);
}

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
  GA_SERIAL.println(F("7 = MicroSD: datum van een bestand"));
  GA_SERIAL.println(F("8 = Afmelden"));
}

// De metingen van deze sketch: keuze 3 herhaalt dit 10 seconden.
void ShowMeasurements() {
 DateTime datumTijd;
 if (klok->LeesDatumTijd(datumTijd)) ToonDatumTijd(datumTijd);
 else GA_SERIAL.println(F("KLOK: FOUT"));
 delay(1000);
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  DateTime datumTijd;
  return klok->LeesDatumTijd(datumTijd);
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
  const bool timeRead = klok->LeesDatumTijd(datumTijd);
  const bool timeSet = timeRead && klok->ZetDatumTijd(datumTijd);
  ToonResultaat(F("ZetDatumTijd"), timeSet);

  DateTime readBackTime;
  const bool timeCorrect = klok->LeesDatumTijd(readBackTime) && readBackTime.unixtime() - datumTijd.unixtime() <= 2UL;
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
  while (klok->ReadQueueOrStackStatus(1) >= 0) { (void)klok->ReadQueueOrStackUInt32(1); }

  // Een geslaagde meting schrijft de sensor zelf naar Data met WriteQueueOrStack().
  bool gelukt = ReadOneMeasurement();
  ToonResultaat(F("Meting"), gelukt);

  const int8_t queueStatus = klok->ReadQueueOrStackStatus(1);
  ToonResultaat(F("WriteQueueOrStack en ReadQueueOrStackStatus"), queueStatus >= 0);
  gelukt = gelukt && queueStatus >= 0;

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, Unix-tijd: "));
  GA_SERIAL.println(klok->ReadQueueOrStackUInt32(1));

  const float channel2 = klok->ReadQueueOrStackFloat(2);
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
  const uint32_t previousValueChannel2 = klok->QueueOrStack[1].lastValueUInt32;
  klok->QueueOrStack[1].lastValueUInt32 = noNewValueMarker;

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

  const bool channel2Measured = klok->QueueOrStack[1].lastValueUInt32 != noNewValueMarker;
  if (!channel2Measured) klok->QueueOrStack[1].lastValueUInt32 = previousValueChannel2;

  Data->StreamingStop();
  const bool stopped = !Data->streamingActief && !Data->streamingWriteFailed;
  ToonResultaat(F("StreamingStop zonder schrijffout"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  const SensorQueueOrStack lastMeasurement = klok->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->StreamingRead(*klok, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("StreamingRead via Data = laatste meting"), readBack);

  uint32_t sensorValue = 0;
  const bool sensorReadBack = klok->StreamingRead(1, sensorValue) && sensorValue == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("StreamingRead via DS3231 = laatste meting"), sensorReadBack);

  // Kanaal 2 heeft een ander type (float): ook dat teruglezen.
  bool channel2ReadBack = true;

  if (channel2Measured) {
    const SensorQueueOrStack lastChannel2 = klok->QueueOrStack[1];
    SensorQueueOrStack readBackChannel2 = lastChannel2;
    readBackChannel2.lastValueUInt32 = ~lastChannel2.lastValueUInt32;
    channel2ReadBack = Data->StreamingRead(*klok, 2, readBackChannel2) && readBackChannel2.lastValueUInt32 == lastChannel2.lastValueUInt32;
    ToonResultaat(F("StreamingRead via Data, temperatuur van de chip (C) = laatste waarde"), channel2ReadBack);

    float channel2Value = NAN;
    const bool channel2SensorReadBack = klok->StreamingRead(2, channel2Value) && channel2Value == lastChannel2.lastValueFloat;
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
  const uint32_t previousValueChannel2 = klok->QueueOrStack[1].lastValueUInt32;
  klok->QueueOrStack[1].lastValueUInt32 = noNewValueMarker;

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

  const bool channel2Measured = klok->QueueOrStack[1].lastValueUInt32 != noNewValueMarker;
  if (!channel2Measured) klok->QueueOrStack[1].lastValueUInt32 = previousValueChannel2;

  const bool stopped = Data->RecordingStop();
  ToonResultaat(F("RecordingStop"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  const SensorQueueOrStack lastMeasurement = klok->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->RecordRead(*klok, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("RecordRead via Data = laatste meting"), readBack);

  uint32_t sensorValue = 0;
  const bool sensorReadBack = klok->RecordRead(1, sensorValue) && sensorValue == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("RecordRead via DS3231 = laatste meting"), sensorReadBack);

  // Kanaal 2 heeft een ander type (float): ook dat teruglezen.
  bool channel2ReadBack = true;

  if (channel2Measured) {
    const SensorQueueOrStack lastChannel2 = klok->QueueOrStack[1];
    SensorQueueOrStack readBackChannel2 = lastChannel2;
    readBackChannel2.lastValueUInt32 = ~lastChannel2.lastValueUInt32;
    channel2ReadBack = Data->RecordRead(*klok, 2, readBackChannel2) && readBackChannel2.lastValueUInt32 == lastChannel2.lastValueUInt32;
    ToonResultaat(F("RecordRead via Data, temperatuur van de chip (C) = laatste waarde"), channel2ReadBack);

    float channel2Value = NAN;
    const bool channel2SensorReadBack = klok->RecordRead(2, channel2Value) && channel2Value == lastChannel2.lastValueFloat;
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

// Antwoordt de DS3231? Zo blijft een busfout iets anders dan een klok zonder geldige tijd.
bool IsClockPresent() {
  Wire.beginTransmission(apparaat.adres);
  return Wire.endTransmission() == 0;
}

// Keuze 7: een bestand maken en zijn datum vergelijken met de klok. Zonder geldige tijd hoort er de standaarddatum van SdFat te staan.
void TestFileDate() {
#if ((DATA_LAYER_CONFIG) & DATA_TYPE_MICROSD_SPI)
  if (Data == nullptr || Data->MICROSDviaSPI[0] == nullptr) {
    GA_SERIAL.println(F("microSD: niet aangesloten"));
    return;
  }

  GA_SERIAL.println(F("JIJ: doe deze keuze ook een keer met SDA van de DS3231-module los. Maak SDA pas los als het menu er staat."));
  const bool presentBefore = IsClockPresent();
  DateTime timeBefore;
  const bool validBefore = klok->LeesDatumTijd(timeBefore);

  File32 file = Data->MICROSDviaSPI[0]->open("DATUM.TXT", O_WRONLY | O_CREAT | O_TRUNC);
  uint16_t fileDate = 0;
  uint16_t fileTime = 0;
  const bool byteWritten = file && file.write('1') == 1;
  const bool fileClosed = file && file.close();   // ook sluiten als het schrijven mislukte
  const bool fileWritten = byteWritten && fileClosed;
  ToonResultaat(F("DATUM.TXT schrijven en sluiten"), fileWritten);

  // Opnieuw openen: de datum moet in de map op het kaartje staan, niet alleen in het open bestand.
  file = Data->MICROSDviaSPI[0]->open("DATUM.TXT", O_RDONLY);
  const bool dateRead = file && file.getModifyDateTime(&fileDate, &fileTime);

  if (file) {
    file.close();
  }

  ToonResultaat(F("DATUM.TXT opnieuw openen en datum lezen"), dateRead);
  const bool fileOK = fileWritten && dateRead;

  DateTime timeAfter;
  const bool validAfter = klok->LeesDatumTijd(timeAfter);
  const bool presentAfter = IsClockPresent();

  GA_SERIAL.print(F("Datum van DATUM.TXT: "));
  GA_SERIAL.print(FS_DAY(fileDate));
  GA_SERIAL.print('-');
  GA_SERIAL.print(FS_MONTH(fileDate));
  GA_SERIAL.print('-');
  GA_SERIAL.println(FS_YEAR(fileDate));

  if (validBefore && validAfter) {
    // Een bestand bewaart de tijd per 2 seconden: daarom de klok voor en na op dezelfde manier omzetten.
    const uint32_t before = (static_cast<uint32_t>(FS_DATE(timeBefore.year(), timeBefore.month(), timeBefore.day())) << 16) | FS_TIME(timeBefore.hour(), timeBefore.minute(), timeBefore.second());
    const uint32_t after = (static_cast<uint32_t>(FS_DATE(timeAfter.year(), timeAfter.month(), timeAfter.day())) << 16) | FS_TIME(timeAfter.hour(), timeAfter.minute(), timeAfter.second());
    const uint32_t stored = (static_cast<uint32_t>(fileDate) << 16) | fileTime;
    ToonResultaat(F("RESULTAAT Bestandsdatum, zelfde als de klok"), fileOK && stored >= before && stored <= after);
  } else if (!fileOK) {
    ToonResultaat(F("RESULTAAT Bestandsdatum"), false);
  } else if (presentBefore && presentAfter && !validBefore && !validAfter) {
    ToonResultaat(F("RESULTAAT Bestandsdatum, klok antwoordt maar heeft geen geldige tijd"), fileDate == FS_DEFAULT_DATE && fileTime == FS_DEFAULT_TIME);
  } else if (!presentBefore && !presentAfter) {
    ToonResultaat(F("RESULTAAT Bestandsdatum, klok antwoordt niet"), fileDate == FS_DEFAULT_DATE && fileTime == FS_DEFAULT_TIME);
  } else {
    GA_SERIAL.println(F("RESULTAAT Bestandsdatum: NIET GETEST, de klok veranderde tijdens de test"));
  }
#else
  GA_SERIAL.println(F("RESULTAAT Bestandsdatum: NIET GETEST, zet DATA_TYPE_MICROSD_SPI in DATA_LAYER_CONFIG"));
#endif
}

// Keuze 2: Diagnose() van het component oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  if (klok != nullptr) klok->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 8: eerst de sensor, daarna Data.
void TestAfmelden() {
  bool gelukt = true;

  const bool sensorSignedOff = klok->afmelden();
  ToonResultaat(F("DS3231 afmelden"), sensorSignedOff);
  gelukt = gelukt && sensorSignedOff;

  if (sensorSignedOff) {
    // afmelden() heeft de sensor verwijderd.
    klok = nullptr;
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

  GA_SERIAL.println(F("TEST: Sensor_DS3231"));

  bool gelukt = apparaat.aanmelden();
  ToonResultaat(F("DS3231 op I2C aanmelden"), gelukt);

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

    klok = GedeeldeBusNewComponent<DS3231>(&apparaat,GedeeldeBusComponent::DS3231);
    ToonResultaat(F("DS3231 aanmelden/controleren/inpluggen/activeren"), klok != nullptr);
  }

  if (klok != nullptr) {
    DateTime datumTijd;

    if (!klok->LeesDatumTijd(datumTijd)) {
      // Nog geen geldige tijd (nieuwe knoopcel of batterijverlies): een keer de compileertijd instellen.
      GA_SERIAL.println(F("KLOK: geen geldige tijd"));
      GA_SERIAL.println(F("1 = Compileertijd instellen"));
      GA_SERIAL.println(F("2 = Zonder geldige tijd verder, alleen voor keuze 7"));
      char choice = '0';

      while (choice != '1' && choice != '2') {
        choice = static_cast<char>(GA_SERIAL.read());
        yield();
      }

      if (choice == '1') {
        ToonResultaat(F("ZetDatumTijd"), klok->ZetDatumTijd(DateTime(F(__DATE__), F(__TIME__))));
      }
    }
  }

  if (klok != nullptr) {
    ShowConnectedStorage();
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (klok != nullptr && GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());

    switch (choice) {
      case '1': ShowConnectedStorage(); ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestMeasurement(); break;
      case '4': TestDataFLASH(); break;
      case '5': TestDataDirect(); break;
      case '6': TestDataMicroSD(); break;
      case '7': TestFileDate(); break;
      case '8': TestAfmelden(); break;
      default: break;
    }
  }
}
