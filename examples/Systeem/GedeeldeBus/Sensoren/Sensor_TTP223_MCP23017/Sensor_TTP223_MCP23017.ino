// ============================================================================
// Sensor: TTP223 via MCP23017
// ============================================================================
// Test alle fases, de meetfuncties en Data van de TTP223, met een menu.
// Raak de sensor tijdens keuze 3 kort, lang en twee keer na elkaar aan.
// ============================================================================
// Aansluiten (TTP223-module, UNO R4):
//   VCC -> 5V,
//   GND -> GND,
//   SIG -> GPA0 van de MCP23017.
//
// Aansluiten (MCP23017-module, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SCL          -> SCL,
//   SDA          -> SDA,
//   A0, A1 en A2 -> GND (adres 0x20),
//   RESET        -> 5V (altijd hoog),
//   INTA         blijft los,
//   INTB         blijft los,
//   GPA0         -> SIG van de TTP223.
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
//   src/Configuratie/Extenders/ConfigMCP23017.h:  #define EXTENDER_MCP23017_AANTAL 1
//                                                 #define I2C_ADDRESS_EXTENDER_MCP23017_1 0x20
//   src/Configuratie/Sensoren/ConfigTTP223.h:     #define SENSOR_TTP223_AANTAL 1
//   src/Configuratie/UserConfig.h:                #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_TTP223_AANTAL != 1
  #error Zet SENSOR_TTP223_AANTAL in src/Configuratie/Sensoren/ConfigTTP223.h op 1 voor deze test.
#endif

#if EXTENDER_MCP23017_AANTAL == 0
  #error Zet EXTENDER_MCP23017_AANTAL in src/Configuratie/Extenders/ConfigMCP23017.h op minstens 1 voor deze test.
#endif

#if EXTENDER_MCP23017_AANTAL == 1
ExtenderMCP23017 extender(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23017, I2C_ADDRESS_EXTENDER_MCP23017_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_MCP23017_1_INTA, EXTENDER_MCP23017_1_INTB, EXTENDER_MCP23017_1_RESET);
#else
ExtenderMCP23017 extender(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23017, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
#endif

TTP223* sensor = nullptr;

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
  float status = NAN;
  uint32_t aantal = 0;
  unsigned long duur = 0;
  if (sensor->LeesHoofdwaarde(status)) {
    sensor->LeesAantalAanrakingen(aantal);
    sensor->LeesLaatsteAanraakduur(duur);
    static unsigned long laatsteRapport = 0;
    if (millis() - laatsteRapport >= 200) {
      laatsteRapport = millis();
      GA_SERIAL.print(F("aanraakstatus=")); GA_SERIAL.print(status);
      GA_SERIAL.print(F(" aantal=")); GA_SERIAL.print(aantal);
      GA_SERIAL.print(F(" duur_ms=")); GA_SERIAL.println(duur);
    }
  }
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  float waarde = NAN;
  const unsigned long startMS = millis();

  while (millis() - startMS < 1000UL) {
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

  // LeesAantalAanrakingen().
  uint32_t aantalAanrakingen = 0;
  const bool aantalAanrakingenSucceeded = sensor->LeesAantalAanrakingen(aantalAanrakingen);
  GA_SERIAL.print(F("LeesAantalAanrakingen, aantal aanrakingen: "));

  if (aantalAanrakingenSucceeded) {
    GA_SERIAL.println(aantalAanrakingen);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

  // LeesLaatsteAanraakduur().
  unsigned long laatsteAanraakduur = 0;
  const bool laatsteAanraakduurSucceeded = sensor->LeesLaatsteAanraakduur(laatsteAanraakduur);
  GA_SERIAL.print(F("LeesLaatsteAanraakduur, duur van de laatste aanraking (ms): "));

  if (laatsteAanraakduurSucceeded) {
    GA_SERIAL.println(laatsteAanraakduur);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

  // LeesTotaleAanraakduur().
  unsigned long totaleAanraakduur = 0;
  const bool totaleAanraakduurSucceeded = sensor->LeesTotaleAanraakduur(totaleAanraakduur);
  GA_SERIAL.print(F("LeesTotaleAanraakduur, totale aanraakduur (ms): "));

  if (totaleAanraakduurSucceeded) {
    GA_SERIAL.println(totaleAanraakduur);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

  // LeesTijdTussenAanrakingen().
  unsigned long tijdTussenAanrakingen = 0;
  const bool tijdTussenAanrakingenSucceeded = sensor->LeesTijdTussenAanrakingen(tijdTussenAanrakingen);
  GA_SERIAL.print(F("LeesTijdTussenAanrakingen, tijd tussen twee aanrakingen (ms): "));

  if (tijdTussenAanrakingenSucceeded) {
    GA_SERIAL.println(tijdTussenAanrakingen);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

  // LeesAanraakfrequentie().
  float aanraakfrequentie = NAN;
  const bool aanraakfrequentieSucceeded = sensor->LeesAanraakfrequentie(aanraakfrequentie);
  GA_SERIAL.print(F("LeesAanraakfrequentie, aanraakfrequentie: "));

  if (aanraakfrequentieSucceeded) {
    GA_SERIAL.println(aanraakfrequentie);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

  // LeesAantalKorteAanrakingen().
  uint32_t aantalKorteAanrakingen = 0;
  const bool aantalKorteAanrakingenSucceeded = sensor->LeesAantalKorteAanrakingen(aantalKorteAanrakingen);
  GA_SERIAL.print(F("LeesAantalKorteAanrakingen, aantal korte aanrakingen: "));

  if (aantalKorteAanrakingenSucceeded) {
    GA_SERIAL.println(aantalKorteAanrakingen);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

  // LeesAantalLangeAanrakingen().
  uint32_t aantalLangeAanrakingen = 0;
  const bool aantalLangeAanrakingenSucceeded = sensor->LeesAantalLangeAanrakingen(aantalLangeAanrakingen);
  GA_SERIAL.print(F("LeesAantalLangeAanrakingen, aantal lange aanrakingen: "));

  if (aantalLangeAanrakingenSucceeded) {
    GA_SERIAL.println(aantalLangeAanrakingen);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

  // LeesAantalDubbeleAanrakingen().
  uint32_t aantalDubbeleAanrakingen = 0;
  const bool aantalDubbeleAanrakingenSucceeded = sensor->LeesAantalDubbeleAanrakingen(aantalDubbeleAanrakingen);
  GA_SERIAL.print(F("LeesAantalDubbeleAanrakingen, aantal dubbele aanrakingen: "));

  if (aantalDubbeleAanrakingenSucceeded) {
    GA_SERIAL.println(aantalDubbeleAanrakingen);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

  // LeesTijdstipLaatsteAanraking().
  unsigned long tijdstipLaatsteAanraking = 0;
  const bool tijdstipLaatsteAanrakingSucceeded = sensor->LeesTijdstipLaatsteAanraking(tijdstipLaatsteAanraking);
  GA_SERIAL.print(F("LeesTijdstipLaatsteAanraking, tijdstip van de laatste aanraking (ms): "));

  if (tijdstipLaatsteAanrakingSucceeded) {
    GA_SERIAL.println(tijdstipLaatsteAanraking);
  } else {
    GA_SERIAL.println(F("nog geen geldige waarde"));
  }

  // LeesTijdstipLaatsteLoslaten().
  unsigned long tijdstipLaatsteLoslaten = 0;
  const bool tijdstipLaatsteLoslatenSucceeded = sensor->LeesTijdstipLaatsteLoslaten(tijdstipLaatsteLoslaten);
  GA_SERIAL.print(F("LeesTijdstipLaatsteLoslaten, tijdstip van het laatste loslaten (ms): "));

  if (tijdstipLaatsteLoslatenSucceeded) {
    GA_SERIAL.println(tijdstipLaatsteLoslaten);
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
  while (sensor->ReadQueueOrStackStatus(1) >= 0) { (void)sensor->ReadQueueOrStackFloat(1); }

  // Een geslaagde meting schrijft de sensor zelf naar Data met WriteQueueOrStack().
  bool gelukt = ReadOneMeasurement();
  ToonResultaat(F("Meting"), gelukt);

  const int8_t queueStatus = sensor->ReadQueueOrStackStatus(1);
  ToonResultaat(F("WriteQueueOrStack en ReadQueueOrStackStatus"), queueStatus >= 0);
  gelukt = gelukt && queueStatus >= 0;

  const float channel1 = sensor->ReadQueueOrStackFloat(1);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, aangeraakt (0 of 1): "));

  if (isnan(channel1)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel1);
  }

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, aantal aanrakingen: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(2));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, duur van de laatste aanraking (ms): "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(3));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, totale aanraakduur (ms): "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(4));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, tijd tussen twee aanrakingen (ms): "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(5));

  const float channel6 = sensor->ReadQueueOrStackFloat(6);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, aanraakfrequentie: "));

  if (isnan(channel6)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel6);
  }

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, aantal korte aanrakingen: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(7));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, aantal lange aanrakingen: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(8));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, aantal dubbele aanrakingen: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(9));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, tijdstip van de laatste aanraking (ms): "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(10));

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, tijdstip van het laatste loslaten (ms): "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(11));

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
  const uint32_t previousValueChannel2 = sensor->QueueOrStack[1].lastValueUInt32;
  sensor->QueueOrStack[1].lastValueUInt32 = noNewValueMarker;

  // Ook het aantal aanrakingen in de opname zetten.
  uint32_t touchCount = 0;
  (void)sensor->LeesAantalAanrakingen(touchCount);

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

  float sensorValue = NAN;
  const bool sensorReadBack = sensor->StreamingRead(1, sensorValue) && sensorValue == lastMeasurement.lastValueFloat;
  ToonResultaat(F("StreamingRead via TTP223 = laatste meting"), sensorReadBack);

  // Kanaal 2 heeft een ander type (uint32_t): ook dat teruglezen.
  bool channel2ReadBack = true;

  if (channel2Measured) {
    const SensorQueueOrStack lastChannel2 = sensor->QueueOrStack[1];
    SensorQueueOrStack readBackChannel2 = lastChannel2;
    readBackChannel2.lastValueUInt32 = ~lastChannel2.lastValueUInt32;
    channel2ReadBack = Data->StreamingRead(*sensor, 2, readBackChannel2) && readBackChannel2.lastValueUInt32 == lastChannel2.lastValueUInt32;
    ToonResultaat(F("StreamingRead via Data, aantal aanrakingen = laatste waarde"), channel2ReadBack);

    uint32_t channel2Value = 0;
    const bool channel2SensorReadBack = sensor->StreamingRead(2, channel2Value) && channel2Value == lastChannel2.lastValueUInt32;
    ToonResultaat(F("StreamingRead via TTP223, aantal aanrakingen = laatste waarde"), channel2SensorReadBack);
    channel2ReadBack = channel2ReadBack && channel2SensorReadBack;
  } else {
    GA_SERIAL.println(F("aantal aanrakingen: NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel2ReadBack;

  if (storageCorrect && !channel2Measured) {
    GA_SERIAL.println(F("RESULTAAT FLASH: NIET GETEST, geen aantal aanrakingen gemeten"));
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

  // Ook het aantal aanrakingen in de opname zetten.
  uint32_t touchCount = 0;
  (void)sensor->LeesAantalAanrakingen(touchCount);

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

  float sensorValue = NAN;
  const bool sensorReadBack = sensor->RecordRead(1, sensorValue) && sensorValue == lastMeasurement.lastValueFloat;
  ToonResultaat(F("RecordRead via TTP223 = laatste meting"), sensorReadBack);

  // Kanaal 2 heeft een ander type (uint32_t): ook dat teruglezen.
  bool channel2ReadBack = true;

  if (channel2Measured) {
    const SensorQueueOrStack lastChannel2 = sensor->QueueOrStack[1];
    SensorQueueOrStack readBackChannel2 = lastChannel2;
    readBackChannel2.lastValueUInt32 = ~lastChannel2.lastValueUInt32;
    channel2ReadBack = Data->RecordRead(*sensor, 2, readBackChannel2) && readBackChannel2.lastValueUInt32 == lastChannel2.lastValueUInt32;
    ToonResultaat(F("RecordRead via Data, aantal aanrakingen = laatste waarde"), channel2ReadBack);

    uint32_t channel2Value = 0;
    const bool channel2SensorReadBack = sensor->RecordRead(2, channel2Value) && channel2Value == lastChannel2.lastValueUInt32;
    ToonResultaat(F("RecordRead via TTP223, aantal aanrakingen = laatste waarde"), channel2SensorReadBack);
    channel2ReadBack = channel2ReadBack && channel2SensorReadBack;
  } else {
    GA_SERIAL.println(F("aantal aanrakingen: NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel2ReadBack;

  if (storageCorrect && !channel2Measured) {
    GA_SERIAL.println(F("RESULTAAT microSD: NIET GETEST, geen aantal aanrakingen gemeten"));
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
  ToonResultaat(F("TTP223 afmelden"), sensorSignedOff);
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
  ToonResultaat(F("MCP23017 afmelden"), extenderSignedOff);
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

  GA_SERIAL.println(F("TEST: Sensor_TTP223_MCP23017"));

  bool gelukt = extender.aanmelden();
  ToonResultaat(F("MCP23017 aanmelden"), gelukt);

  if (gelukt) {
    gelukt = extender.controleren();
    ToonResultaat(F("MCP23017 controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.inpluggen();
    ToonResultaat(F("MCP23017 inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.activeren();
    ToonResultaat(F("MCP23017 activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);

  if (gelukt) {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
    if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
    ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

    sensor = GedeeldeBusNewComponent<TTP223>(&extender, GedeeldeBusComponent::TTP223, static_cast<HardwareResourcePin>(static_cast<uint8_t>(ExtenderMCP23017::ExtenderPins::EP_GPA0)));
    ToonResultaat(F("TTP223 aanmelden/controleren/inpluggen/activeren"), sensor != nullptr);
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
