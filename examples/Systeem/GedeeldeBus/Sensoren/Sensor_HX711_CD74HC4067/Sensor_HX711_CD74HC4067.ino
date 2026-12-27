// ============================================================================
// Sensor: HX711 via CD74HC4067 1 en CD74HC4067 2
// ============================================================================
// Test alle fases, de meetfuncties en Data van de HX711, met een menu.
// ============================================================================
// Aansluiten (HX711-module, UNO R4):
//   VCC              -> 5V,
//   GND              -> GND,
//   DT               -> C0 van de CD74HC4067 1,
//   SCK              -> C0 van de CD74HC4067 2,
//   E+, E-, A+ en A- -> weegcel.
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
//   C0  -> DT van de HX711.
//
// Aansluiten (CD74HC4067-module 2, UNO R4):
//   VCC -> 5V,
//   GND -> GND,
//   S0  -> D4,
//   S1  -> D8,
//   S2  -> A1,
//   S3  -> A2,
//   EN  -> GND (altijd aan),
//   SIG -> A3 (Z),
//   C0  -> SCK van de HX711.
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
//   CS     -> A4 (DATA_LAYER_MICROSD_SPI_1_CS_PIN).
//
// MOSI, MISO en SCK op andere boards, alleen voor keuze 4 en 6:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigCD74HC4067.h:  #define EXTENDER_CD74HC4067_NATIVE_REFERENTIE_MILLIVOLT 5000
//                                                   #define EXTENDER_CD74HC4067_AANTAL 2
//                                                   #define EXTENDER_CD74HC4067_1_S0 HardwareResourcePin::NP_D5
//                                                   #define EXTENDER_CD74HC4067_1_S1 HardwareResourcePin::NP_D6
//                                                   #define EXTENDER_CD74HC4067_1_S2 HardwareResourcePin::NP_D7
//                                                   #define EXTENDER_CD74HC4067_1_S3 HardwareResourcePin::NP_D9
//                                                   #define EXTENDER_CD74HC4067_1_Z HardwareResourcePin::NP_A0
//                                                   #define EXTENDER_CD74HC4067_2_S0 HardwareResourcePin::NP_D4
//                                                   #define EXTENDER_CD74HC4067_2_S1 HardwareResourcePin::NP_D8
//                                                   #define EXTENDER_CD74HC4067_2_S2 HardwareResourcePin::NP_A1
//                                                   #define EXTENDER_CD74HC4067_2_S3 HardwareResourcePin::NP_A2
//                                                   #define EXTENDER_CD74HC4067_2_Z HardwareResourcePin::NP_A3
//   src/Configuratie/Sensoren/ConfigHX711.h:        #define SENSOR_HX711_AANTAL 1
//   src/Configuratie/UserConfig.h:                  #define GEDEELDE_BUS_MIXED_PINS 1
//                                                   #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_A4
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_HX711_AANTAL != 1
  #error Zet SENSOR_HX711_AANTAL in src/Configuratie/Sensoren/ConfigHX711.h op 1 voor deze test.
#endif

#if EXTENDER_CD74HC4067_AANTAL < 2
  #error Zet EXTENDER_CD74HC4067_AANTAL in src/Configuratie/Extenders/ConfigCD74HC4067.h op 2 (experimenteel) voor deze test.
#endif

#if !GEDEELDE_BUS_MIXED_PINS
  #error Zet GEDEELDE_BUS_MIXED_PINS op 1 in UserConfig.h voor deze test.
#endif

#if EXTENDER_CD74HC4067_AANTAL >= 2
ExtenderCD74HC4067 extender(&Native, GedeeldeBusComponent::ADS_MULTIPLEXER_CD74HC4067, 0);
ExtenderCD74HC4067 extenderCD74HC4067_2(&Native, GedeeldeBusComponent::ADS_MULTIPLEXER_CD74HC4067, 1);
#endif

SensorHX711* sensor = nullptr;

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
  if (!sensor->LeesHoofdwaarde(waarde)) return;
  static unsigned long laatsteRapport = 0;
  if (millis() - laatsteRapport < 250UL) return;
  laatsteRapport = millis();
  GA_SERIAL.print(F("Ruwe loadcell-waarde (niet gekalibreerd): "));
  GA_SERIAL.println(waarde);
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

  // Eerst het nulpunt zetten, zonder gewicht op de weegcel.
  const bool tareSucceeded = sensor->Tare();
  ToonResultaat(F("Tare"), tareSucceeded);
  gelukt = gelukt && tareSucceeded;

  float weightGram = NAN;
  bool weightRead = false;
  const unsigned long loopStartMS = millis();

  while (!weightRead && millis() - loopStartMS < 1000UL) {
    weightRead = sensor->ReadWeightGram(weightGram);
    yield();
  }

  GA_SERIAL.print(F("ReadWeightGram, gewicht (gram): "));

  if (weightRead) {
    GA_SERIAL.println(weightGram);
  } else {
    GA_SERIAL.println(F("geen waarde, zet SENSOR_HX711_CALIBRATION_FACTOR op de waarde van jouw weegcel"));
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
  GA_SERIAL.print(F("ReadQueueOrStackFloat, ruwe waarde: "));

  if (isnan(channel1)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel1);
  }

  const float channel2 = sensor->ReadQueueOrStackFloat(2);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, gewicht (gram): "));

  if (isnan(channel2)) {
    GA_SERIAL.println(F("nog geen waarde"));
  } else {
    GA_SERIAL.println(channel2);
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

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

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
  ToonResultaat(F("StreamingRead via HX711 = laatste meting"), sensorReadBack);

  ToonResultaat(F("RESULTAAT FLASH"), gelukt && stopped && readBack && sensorReadBack);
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

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!ReadOneMeasurement()) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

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
  ToonResultaat(F("RecordRead via HX711 = laatste meting"), sensorReadBack);

  ToonResultaat(F("RESULTAAT microSD"), gelukt && stopped && readBack && sensorReadBack);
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
  ToonResultaat(F("HX711 afmelden"), sensorSignedOff);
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

  const bool extenderCD74HC4067_2SignedOff = extenderCD74HC4067_2.afmelden();
  ToonResultaat(F("CD74HC4067 2 afmelden"), extenderCD74HC4067_2SignedOff);
  gelukt = gelukt && extenderCD74HC4067_2SignedOff;

  const bool extenderSignedOff = extender.afmelden();
  ToonResultaat(F("CD74HC4067 1 afmelden"), extenderSignedOff);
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

  GA_SERIAL.println(F("TEST: Sensor_HX711_CD74HC4067"));

  bool gelukt = extender.aanmelden();
  ToonResultaat(F("CD74HC4067 1 aanmelden"), gelukt);

  if (gelukt) {
    gelukt = extender.controleren();
    ToonResultaat(F("CD74HC4067 1 controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.inpluggen();
    ToonResultaat(F("CD74HC4067 1 inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.activeren();
    ToonResultaat(F("CD74HC4067 1 activeren"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderCD74HC4067_2.aanmelden();
    ToonResultaat(F("CD74HC4067 2 aanmelden"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderCD74HC4067_2.controleren();
    ToonResultaat(F("CD74HC4067 2 controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderCD74HC4067_2.inpluggen();
    ToonResultaat(F("CD74HC4067 2 inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderCD74HC4067_2.activeren();
    ToonResultaat(F("CD74HC4067 2 activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extenderCD74HC4067_2);

  if (gelukt) {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
    if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
    ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

    sensor = GedeeldeBusNewComponent<SensorHX711>(&extender, GedeeldeBusComponent::HX711, static_cast<HardwareResourcePin>(static_cast<uint8_t>(ExtenderCD74HC4067::ExtenderPins::EP_Y0)), &extenderCD74HC4067_2, static_cast<HardwareResourcePin>(static_cast<uint8_t>(ExtenderCD74HC4067::ExtenderPins::EP_Y0)));
    ToonResultaat(F("HX711 aanmelden/controleren/inpluggen/activeren"), sensor != nullptr);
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
