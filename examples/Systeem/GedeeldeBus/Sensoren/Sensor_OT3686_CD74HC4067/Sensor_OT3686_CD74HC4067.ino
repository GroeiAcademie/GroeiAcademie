// ============================================================================
// Sensor: OT3686 via CD74HC4067
// ============================================================================
// Test alle fases, de meetfuncties en Data van de OT3686, met een menu.
// ============================================================================
// Aansluiten (OT3686-module, UNO R4):
//   VCC -> 5V,
//   GND -> GND,
//   DO  -> C0 van de CD74HC4067.
//
// Aansluiten (CD74HC4067-module, UNO R4):
//   VCC -> 5V,
//   GND -> GND,
//   S0  -> D5,
//   S1  -> D6,
//   S2  -> D7,
//   S3  -> D9,
//   EN  -> GND (altijd aan),
//   SIG -> A0 (Z),
//   C0  -> DO van de OT3686.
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
//   src/Configuratie/Extenders/ConfigCD74HC4067.h:  #define EXTENDER_CD74HC4067_NATIVE_REFERENTIE_MILLIVOLT 5000
//                                                   #define EXTENDER_CD74HC4067_AANTAL 1
//                                                   #define EXTENDER_CD74HC4067_1_S0 HardwareResourcePin::NP_D5
//                                                   #define EXTENDER_CD74HC4067_1_S1 HardwareResourcePin::NP_D6
//                                                   #define EXTENDER_CD74HC4067_1_S2 HardwareResourcePin::NP_D7
//                                                   #define EXTENDER_CD74HC4067_1_S3 HardwareResourcePin::NP_D9
//                                                   #define EXTENDER_CD74HC4067_1_Z HardwareResourcePin::NP_A0
//   src/Configuratie/Sensoren/ConfigOT3686.h:       #define SENSOR_OT3686_AANTAL 1
//   src/Configuratie/UserConfig.h:                  #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_OT3686_AANTAL != 1
  #error Zet SENSOR_OT3686_AANTAL in src/Configuratie/Sensoren/ConfigOT3686.h op 1 voor deze test.
#endif

#if EXTENDER_CD74HC4067_AANTAL == 0
  #error Zet EXTENDER_CD74HC4067_AANTAL in src/Configuratie/Extenders/ConfigCD74HC4067.h op minstens 1 voor deze test.
#endif

#if EXTENDER_CD74HC4067_AANTAL == 1
ExtenderCD74HC4067 extender(&Native, GedeeldeBusComponent::ADS_MULTIPLEXER_CD74HC4067, EXTENDER_CD74HC4067_1_S0, EXTENDER_CD74HC4067_1_S1, EXTENDER_CD74HC4067_1_S2, EXTENDER_CD74HC4067_1_S3, EXTENDER_CD74HC4067_1_EN, EXTENDER_CD74HC4067_1_Z);
#else
ExtenderCD74HC4067 extender(&Native, GedeeldeBusComponent::ADS_MULTIPLEXER_CD74HC4067, 0);
#endif

OT3686* sensor = nullptr;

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
  float venster = NAN, periode = NAN;
  uint32_t aantal = 0;
  bool toestand = false;
  sensor->LeesRPMViaTijdvenster(venster);
  static unsigned long laatsteRapport = 0;
  if (millis() - laatsteRapport < 250) return;
  laatsteRapport = millis();
  sensor->LeesRPMViaPeriode(periode);
  sensor->LeesAantalPulsen(aantal);
  sensor->LeesDigitaleToestand(toestand);
  GA_SERIAL.print(F("DO=")); GA_SERIAL.print(toestand);
  GA_SERIAL.print(F(" pulsen=")); GA_SERIAL.print(aantal);
  GA_SERIAL.print(F(" RPM_venster=")); GA_SERIAL.print(venster);
  GA_SERIAL.print(F(" RPM_periode=")); GA_SERIAL.println(periode);
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
  GA_SERIAL.print(F("Via Data, RPM_venster: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackFloat(1));
  GA_SERIAL.print(F("Via Data, RPM_periode: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackFloat(2));
  GA_SERIAL.print(F("Via Data, pulsen: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(3));
  GA_SERIAL.print(F("Via Data, DO: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackValue(4));
#endif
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

  // LeesRPMViaTijdvenster().
  float valueRPMViaTijdvenster = NAN;
  const bool valueRPMViaTijdvensterSucceeded = sensor->LeesRPMViaTijdvenster(valueRPMViaTijdvenster);
  ToonResultaat(F("LeesRPMViaTijdvenster"), valueRPMViaTijdvensterSucceeded);
  GA_SERIAL.print(F("toerental (RPM): "));
  GA_SERIAL.println(valueRPMViaTijdvenster);
  gelukt = gelukt && valueRPMViaTijdvensterSucceeded;

  // LeesRPMViaPeriode().
  float valueRPMViaPeriode = NAN;
  const bool valueRPMViaPeriodeSucceeded = sensor->LeesRPMViaPeriode(valueRPMViaPeriode);
  GA_SERIAL.print(F("LeesRPMViaPeriode, toerental uit een puls (RPM): "));

  if (valueRPMViaPeriodeSucceeded) {
    GA_SERIAL.println(valueRPMViaPeriode);
  } else {
    GA_SERIAL.println(F("nog geen twee pulsen"));
  }

  // LeesAantalPulsen().
  uint32_t aantalPulsen = 0;
  const bool aantalPulsenSucceeded = sensor->LeesAantalPulsen(aantalPulsen);
  ToonResultaat(F("LeesAantalPulsen"), aantalPulsenSucceeded);
  GA_SERIAL.print(F("aantal pulsen: "));
  GA_SERIAL.println(aantalPulsen);
  gelukt = gelukt && aantalPulsenSucceeded;

  // LeesDigitaleToestand().
  bool digitaleToestand = false;
  const bool digitaleToestandSucceeded = sensor->LeesDigitaleToestand(digitaleToestand);
  ToonResultaat(F("LeesDigitaleToestand"), digitaleToestandSucceeded);
  GA_SERIAL.print(F("toestand van de sleuf: "));
  GA_SERIAL.println(digitaleToestand);
  gelukt = gelukt && digitaleToestandSucceeded;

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

  float rotationsPerMinute = NAN;
  bool slotState = false;
  (void)sensor->LeesRPMViaPeriode(rotationsPerMinute);
  (void)sensor->LeesDigitaleToestand(slotState);

  const float channel1 = sensor->ReadQueueOrStackFloat(1);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, toerental (RPM): "));

  if (isnan(channel1)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel1);
  }

  const float channel2 = sensor->ReadQueueOrStackFloat(2);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, toerental uit een puls (RPM): "));

  if (isnan(channel2)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel2);
  }

  GA_SERIAL.print(F("ReadQueueOrStackUInt32, aantal pulsen: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackUInt32(3));

  GA_SERIAL.print(F("ReadQueueOrStackValue, toestand van de sleuf: "));
  GA_SERIAL.println(sensor->ReadQueueOrStackValue(4));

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
  const uint32_t previousValueChannel4 = sensor->QueueOrStack[3].lastValueUInt32;
  sensor->QueueOrStack[3].lastValueUInt32 = noNewValueMarker;

  float rotationsPerMinute = NAN;
  bool slotState = false;
  (void)sensor->LeesRPMViaPeriode(rotationsPerMinute);
  (void)sensor->LeesDigitaleToestand(slotState);

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

  const bool channel3Measured = sensor->QueueOrStack[2].lastValueUInt32 != noNewValueMarker;
  if (!channel3Measured) sensor->QueueOrStack[2].lastValueUInt32 = previousValueChannel3;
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
  ToonResultaat(F("StreamingRead via OT3686 = laatste meting"), sensorReadBack);

  // Kanaal 3 heeft een ander type (uint32_t): ook dat teruglezen.
  bool channel3ReadBack = true;

  if (channel3Measured) {
    const SensorQueueOrStack lastChannel3 = sensor->QueueOrStack[2];
    SensorQueueOrStack readBackChannel3 = lastChannel3;
    readBackChannel3.lastValueUInt32 = ~lastChannel3.lastValueUInt32;
    channel3ReadBack = Data->StreamingRead(*sensor, 3, readBackChannel3) && readBackChannel3.lastValueUInt32 == lastChannel3.lastValueUInt32;
    ToonResultaat(F("StreamingRead via Data, aantal pulsen = laatste waarde"), channel3ReadBack);

    uint32_t channel3Value = 0;
    const bool channel3SensorReadBack = sensor->StreamingRead(3, channel3Value) && channel3Value == lastChannel3.lastValueUInt32;
    ToonResultaat(F("StreamingRead via OT3686, aantal pulsen = laatste waarde"), channel3SensorReadBack);
    channel3ReadBack = channel3ReadBack && channel3SensorReadBack;
  } else {
    GA_SERIAL.println(F("aantal pulsen: NIET GETEST, tijdens de opname niet gemeten"));
  }

  // Kanaal 4 heeft een ander type (int): ook dat teruglezen.
  bool channel4ReadBack = true;

  if (channel4Measured) {
    const SensorQueueOrStack lastChannel4 = sensor->QueueOrStack[3];
    SensorQueueOrStack readBackChannel4 = lastChannel4;
    readBackChannel4.lastValueUInt32 = ~lastChannel4.lastValueUInt32;
    channel4ReadBack = Data->StreamingRead(*sensor, 4, readBackChannel4) && readBackChannel4.lastValueUInt32 == lastChannel4.lastValueUInt32;
    ToonResultaat(F("StreamingRead via Data, toestand van de sleuf = laatste waarde"), channel4ReadBack);

    const bool channel4SensorReadBack = sensor->StreamingRead(4) == lastChannel4.lastValue;
    ToonResultaat(F("StreamingRead via OT3686, toestand van de sleuf = laatste waarde"), channel4SensorReadBack);
    channel4ReadBack = channel4ReadBack && channel4SensorReadBack;
  } else {
    GA_SERIAL.println(F("toestand van de sleuf: NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel3ReadBack && channel4ReadBack;

  if (storageCorrect && !channel3Measured) {
    GA_SERIAL.println(F("RESULTAAT FLASH: NIET GETEST, geen aantal pulsen gemeten"));
  } else if (storageCorrect && !channel4Measured) {
    GA_SERIAL.println(F("RESULTAAT FLASH: NIET GETEST, geen toestand van de sleuf gemeten"));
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
  const uint32_t previousValueChannel4 = sensor->QueueOrStack[3].lastValueUInt32;
  sensor->QueueOrStack[3].lastValueUInt32 = noNewValueMarker;

  float rotationsPerMinute = NAN;
  bool slotState = false;
  (void)sensor->LeesRPMViaPeriode(rotationsPerMinute);
  (void)sensor->LeesDigitaleToestand(slotState);

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

  const bool channel3Measured = sensor->QueueOrStack[2].lastValueUInt32 != noNewValueMarker;
  if (!channel3Measured) sensor->QueueOrStack[2].lastValueUInt32 = previousValueChannel3;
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
  ToonResultaat(F("RecordRead via OT3686 = laatste meting"), sensorReadBack);

  // Kanaal 3 heeft een ander type (uint32_t): ook dat teruglezen.
  bool channel3ReadBack = true;

  if (channel3Measured) {
    const SensorQueueOrStack lastChannel3 = sensor->QueueOrStack[2];
    SensorQueueOrStack readBackChannel3 = lastChannel3;
    readBackChannel3.lastValueUInt32 = ~lastChannel3.lastValueUInt32;
    channel3ReadBack = Data->RecordRead(*sensor, 3, readBackChannel3) && readBackChannel3.lastValueUInt32 == lastChannel3.lastValueUInt32;
    ToonResultaat(F("RecordRead via Data, aantal pulsen = laatste waarde"), channel3ReadBack);

    uint32_t channel3Value = 0;
    const bool channel3SensorReadBack = sensor->RecordRead(3, channel3Value) && channel3Value == lastChannel3.lastValueUInt32;
    ToonResultaat(F("RecordRead via OT3686, aantal pulsen = laatste waarde"), channel3SensorReadBack);
    channel3ReadBack = channel3ReadBack && channel3SensorReadBack;
  } else {
    GA_SERIAL.println(F("aantal pulsen: NIET GETEST, tijdens de opname niet gemeten"));
  }

  // Kanaal 4 heeft een ander type (int): ook dat teruglezen.
  bool channel4ReadBack = true;

  if (channel4Measured) {
    const SensorQueueOrStack lastChannel4 = sensor->QueueOrStack[3];
    SensorQueueOrStack readBackChannel4 = lastChannel4;
    readBackChannel4.lastValueUInt32 = ~lastChannel4.lastValueUInt32;
    channel4ReadBack = Data->RecordRead(*sensor, 4, readBackChannel4) && readBackChannel4.lastValueUInt32 == lastChannel4.lastValueUInt32;
    ToonResultaat(F("RecordRead via Data, toestand van de sleuf = laatste waarde"), channel4ReadBack);

    const bool channel4SensorReadBack = sensor->RecordRead(4) == lastChannel4.lastValue;
    ToonResultaat(F("RecordRead via OT3686, toestand van de sleuf = laatste waarde"), channel4SensorReadBack);
    channel4ReadBack = channel4ReadBack && channel4SensorReadBack;
  } else {
    GA_SERIAL.println(F("toestand van de sleuf: NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel3ReadBack && channel4ReadBack;

  if (storageCorrect && !channel3Measured) {
    GA_SERIAL.println(F("RESULTAAT microSD: NIET GETEST, geen aantal pulsen gemeten"));
  } else if (storageCorrect && !channel4Measured) {
    GA_SERIAL.println(F("RESULTAAT microSD: NIET GETEST, geen toestand van de sleuf gemeten"));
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
  ToonResultaat(F("OT3686 afmelden"), sensorSignedOff);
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

  GA_SERIAL.println(F("TEST: Sensor_OT3686_CD74HC4067"));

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

    sensor = GedeeldeBusNewComponent<OT3686>(&extender, GedeeldeBusComponent::OT3686, static_cast<HardwareResourcePin>(static_cast<uint8_t>(ExtenderCD74HC4067::ExtenderPins::EP_Y0)));
    ToonResultaat(F("OT3686 aanmelden/controleren/inpluggen/activeren"), sensor != nullptr);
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
