// ============================================================================
// Sensor: AD8232 via ADS1115
// ============================================================================
// Test alle fases, de meetfuncties en Data van de AD8232, met een menu.
// Biosignalen: nooit op een persoon testen zonder geschikte elektrische isolatie/veiligheidscontrole.
// Zonder elektroden testen: verbind D2 en D3 met GND in plaats van met LO+ en LO-.
// ============================================================================
// Aansluiten (AD8232-module CJMCU-8232, UNO R4):
//   SDN    blijft los,
//   LO+    -> D2,
//   LO-    -> D3,
//   OUTPUT -> A0 van de ADS1115,
//   3.3V   -> 3,3V,
//   GND    -> GND.
//
// Aansluiten (ADS1115-module, UNO R4):
//   VDD    -> 5V,
//   GND    -> GND,
//   SCL    -> SCL,
//   SDA    -> SDA,
//   ADDR   -> GND (adres 0x48),
//   ALRT   blijft los,
//   A0     -> OUTPUT van de AD8232,
//   A1     blijft los,
//   A2     blijft los,
//   A3     blijft los.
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
//   src/Configuratie/Sensoren/ConfigAD8232.h:    #define SENSOR_AD8232_AANTAL 1
//   src/Configuratie/UserConfig.h:               #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if SENSOR_AD8232_AANTAL != 1
  #error Zet SENSOR_AD8232_AANTAL in src/Configuratie/Sensoren/ConfigAD8232.h op 1 voor deze hardwaretest.
#endif

#if EXTENDER_ADS1115_AANTAL < 1
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1.
#endif

ExtenderADS1115 extenderADS1115(&Native, GedeeldeBusComponent::ADC_ADS1115, I2C_ADDRESS_EXTENDER_ADS1115_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_ADS1115_1_ALERT_RDY, HardwareResourceToegang::GEDEELD);
AD8232* sensorAD8232 = nullptr;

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

// Keuze 3: alle meetfuncties.
void TestMeasurement() {
  GA_SERIAL.println(F("JIJ: doe deze keuze ook met een losse elektrode. Zonder elektroden: zet D2 op 3,3V en D3 op GND, en daarna D2 op GND en D3 op 3,3V."));
  bool electrodesOff = false;
  bool gelukt = sensorAD8232->ReadElectrodesOff(electrodesOff);
  ToonResultaat(F("ReadElectrodesOff"), gelukt);

  if (electrodesOff) {
    int32_t refusedValue = 0;
    const bool rawRefused = !sensorAD8232->RawAnalogRead(refusedValue);
    ToonResultaat(F("RawAnalogRead weigert"), rawRefused);

    const bool startRefused = !sensorAD8232->StartAnalogRead();
    ToonResultaat(F("StartAnalogRead weigert"), startRefused);

    if (!startRefused) {
      // Een gestarte meting altijd afwachten en ophalen: dat geeft de ADC weer vrij.
      const unsigned long readStartMS = millis();

      while (!sensorAD8232->IsAnalogReadKlaar() && millis() - readStartMS < 100UL) {
        yield();
      }

      ToonResultaat(F("Toch gestarte meting klaar binnen 100 ms"), sensorAD8232->IsAnalogReadKlaar());
      (void)sensorAD8232->GetAnalogRead();
    }

    ToonResultaat(F("RESULTAAT Elektrode los"), gelukt && rawRefused && startRefused);

    GA_SERIAL.println(F("Elektrode los: er wordt niet gemeten. Verbind de elektroden en druk opnieuw op 3."));
    return;
  }

  // Meting in één keer.
  int32_t waarde = 0;
  const bool rawSucceeded = sensorAD8232->RawAnalogRead(waarde);
  ToonResultaat(F("RawAnalogRead"), rawSucceeded);
  GA_SERIAL.print(F("Ruwe ECG-ADC-sample (niet gekalibreerd): "));
  GA_SERIAL.println(waarde);
  gelukt = gelukt && rawSucceeded;

  // Meetcyclus in stappen: starten, klaar, ophalen.
  const bool started = sensorAD8232->StartAnalogRead();
  ToonResultaat(F("StartAnalogRead"), started);
  gelukt = gelukt && started;

  if (started) {
    const unsigned long startMS = millis();
    while (!sensorAD8232->IsAnalogReadKlaar() && millis() - startMS <= 150UL) { yield(); }

    const bool ready = sensorAD8232->IsAnalogReadKlaar();
    ToonResultaat(F("IsAnalogReadKlaar"), ready);

    // GetAnalogRead() geeft 0 bij een fout.
    const int measuredValue = sensorAD8232->GetAnalogRead();
    ToonResultaat(F("GetAnalogRead"), measuredValue > 0);

    const uint16_t rangeMillivolt = extenderADS1115.GetExtenderReadAnalogEffectiefBereikMillivolt();
    ToonResultaat(F("GetExtenderReadAnalogEffectiefBereikMillivolt"), rangeMillivolt >= SENSOR_AD8232_ADC_BEREIK_MILLIVOLT);
    GA_SERIAL.print(F("Spanning (mV): "));
    GA_SERIAL.println(static_cast<float>(measuredValue) * rangeMillivolt / static_cast<float>(ADC_MAX));
    gelukt = gelukt && ready && measuredValue > 0 && rangeMillivolt >= SENSOR_AD8232_ADC_BEREIK_MILLIVOLT;
  }

  // Zo vaak mogelijk oproepen: de functie neemt zelf een sample op het vaste ritme (SENSOR_AD8232_SAMPLE_RATE_HZ).
  GA_SERIAL.println(F("Hartslag meten gedurende 10 seconden..."));
  float beatsPerMinute = NAN;
  bool heartRateValid = false;
  const unsigned long startMS = millis();

  while (millis() - startMS < 10000UL) {
    heartRateValid = sensorAD8232->ReadHeartRateBeatsPerMinute(beatsPerMinute);
    yield();
  }

  GA_SERIAL.print(F("Hartslag (BPM): "));

  if (heartRateValid) {
    GA_SERIAL.println(beatsPerMinute);
  } else {
    GA_SERIAL.println(F("geen geldige hartslag (normaal zonder elektroden)"));
  }

  // De tijd tussen de laatste twee slagen: bijvoorbeeld 800 ms is 75 slagen per minuut.
  uint32_t beatIntervalMS = 0;
  const bool beatIntervalRead = sensorAD8232->heartRateFromBeats.ReadLastBeatIntervalMS(beatIntervalMS);
  GA_SERIAL.print(F("ReadLastBeatIntervalMS, tijd tussen de laatste twee slagen (ms): "));

  if (beatIntervalRead) {
    GA_SERIAL.println(beatIntervalMS);
  } else {
    GA_SERIAL.println(F("geen geldige hartslag"));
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
  while (sensorAD8232->ReadQueueOrStackStatus(1) >= 0) { (void)sensorAD8232->ReadQueueOrStackValue(1); }

  // RawAnalogRead() schrijft een geslaagde meting zelf naar Data met WriteQueueOrStack().
  int32_t waarde = 0;
  bool gelukt = sensorAD8232->RawAnalogRead(waarde);
  ToonResultaat(F("Meting"), gelukt);

  const int8_t queueStatus = sensorAD8232->ReadQueueOrStackStatus(1);
  ToonResultaat(F("WriteQueueOrStack en ReadQueueOrStackStatus"), queueStatus >= 0);

  const int readValue = sensorAD8232->ReadQueueOrStackValue(1);
  const bool valueEqual = readValue == static_cast<int>(waarde);
  ToonResultaat(F("ReadQueueOrStackValue = laatste meting"), valueEqual);
  gelukt = gelukt && queueStatus >= 0 && valueEqual;

  const float beatsPerMinute = sensorAD8232->ReadQueueOrStackFloat(2);
  GA_SERIAL.print(F("ReadQueueOrStackFloat, hartslag (BPM): "));

  if (isnan(beatsPerMinute)) {
    GA_SERIAL.println(F("nog geen hartslag gemeten, doe eerst keuze 3"));
  } else {
    GA_SERIAL.println(beatsPerMinute);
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
  const uint32_t previousValueChannel2 = sensorAD8232->QueueOrStack[1].lastValueUInt32;
  sensorAD8232->QueueOrStack[1].lastValueUInt32 = noNewValueMarker;

  // Hartslag meten gedurende 10 seconden: elke geldige hartslag gaat naar de opname.
  GA_SERIAL.println(F("Hartslag meten gedurende 10 seconden..."));
  float beatsPerMinute = NAN;
  const unsigned long recordStartMS = millis();

  while (millis() - recordStartMS < 10000UL) {
    (void)sensorAD8232->ReadHeartRateBeatsPerMinute(beatsPerMinute);
    yield();
  }

  int32_t lastMeasuredValue = 0;

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!sensorAD8232->RawAnalogRead(lastMeasuredValue)) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

  const bool channel2Measured = sensorAD8232->QueueOrStack[1].lastValueUInt32 != noNewValueMarker;
  if (!channel2Measured) sensorAD8232->QueueOrStack[1].lastValueUInt32 = previousValueChannel2;

  Data->StreamingStop();
  const bool stopped = !Data->streamingActief && !Data->streamingWriteFailed;
  ToonResultaat(F("StreamingStop zonder schrijffout"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  SensorQueueOrStack readBackChannel = sensorAD8232->QueueOrStack[0];
  readBackChannel.lastValue = static_cast<int>(lastMeasuredValue) + 1;
  const bool readBack = Data->StreamingRead(*sensorAD8232, 1, readBackChannel) && readBackChannel.lastValue == static_cast<int>(lastMeasuredValue);
  ToonResultaat(F("StreamingRead via Data = laatste meting"), readBack);

  const bool sensorReadBack = sensorAD8232->StreamingRead(1) == static_cast<int>(lastMeasuredValue);
  ToonResultaat(F("StreamingRead via AD8232 = laatste meting"), sensorReadBack);

  // Kanaal 2 heeft een ander type (float): ook dat teruglezen.
  bool channel2ReadBack = true;

  if (channel2Measured) {
    const SensorQueueOrStack lastChannel2 = sensorAD8232->QueueOrStack[1];
    SensorQueueOrStack readBackChannel2 = lastChannel2;
    readBackChannel2.lastValueUInt32 = ~lastChannel2.lastValueUInt32;
    channel2ReadBack = Data->StreamingRead(*sensorAD8232, 2, readBackChannel2) && readBackChannel2.lastValueUInt32 == lastChannel2.lastValueUInt32;
    ToonResultaat(F("StreamingRead via Data, hartslag (BPM) = laatste waarde"), channel2ReadBack);

    float channel2Value = NAN;
    const bool channel2SensorReadBack = sensorAD8232->StreamingRead(2, channel2Value) && channel2Value == lastChannel2.lastValueFloat;
    ToonResultaat(F("StreamingRead via AD8232, hartslag (BPM) = laatste waarde"), channel2SensorReadBack);
    channel2ReadBack = channel2ReadBack && channel2SensorReadBack;
  } else {
    GA_SERIAL.println(F("hartslag (BPM): NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel2ReadBack;

  if (storageCorrect && !channel2Measured) {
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
  const uint32_t previousValueChannel2 = sensorAD8232->QueueOrStack[1].lastValueUInt32;
  sensorAD8232->QueueOrStack[1].lastValueUInt32 = noNewValueMarker;

  // Hartslag meten gedurende 10 seconden: elke geldige hartslag gaat naar de opname.
  GA_SERIAL.println(F("Hartslag meten gedurende 10 seconden..."));
  float beatsPerMinute = NAN;
  const unsigned long recordStartMS = millis();

  while (millis() - recordStartMS < 10000UL) {
    (void)sensorAD8232->ReadHeartRateBeatsPerMinute(beatsPerMinute);
    yield();
  }

  int32_t lastMeasuredValue = 0;

  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!sensorAD8232->RawAnalogRead(lastMeasuredValue)) gelukt = false;
    delay(20);
  }

  ToonResultaat(F("5 metingen"), gelukt);

  const bool channel2Measured = sensorAD8232->QueueOrStack[1].lastValueUInt32 != noNewValueMarker;
  if (!channel2Measured) sensorAD8232->QueueOrStack[1].lastValueUInt32 = previousValueChannel2;

  const bool stopped = Data->RecordingStop();
  ToonResultaat(F("RecordingStop"), stopped);

  // Een kopie met bewust een andere waarde: alleen een echte teruglezing maakt ze juist.
  SensorQueueOrStack readBackChannel = sensorAD8232->QueueOrStack[0];
  readBackChannel.lastValue = static_cast<int>(lastMeasuredValue) + 1;
  const bool readBack = Data->RecordRead(*sensorAD8232, 1, readBackChannel) && readBackChannel.lastValue == static_cast<int>(lastMeasuredValue);
  ToonResultaat(F("RecordRead via Data = laatste meting"), readBack);

  const bool sensorReadBack = sensorAD8232->RecordRead(1) == static_cast<int>(lastMeasuredValue);
  ToonResultaat(F("RecordRead via AD8232 = laatste meting"), sensorReadBack);

  // Kanaal 2 heeft een ander type (float): ook dat teruglezen.
  bool channel2ReadBack = true;

  if (channel2Measured) {
    const SensorQueueOrStack lastChannel2 = sensorAD8232->QueueOrStack[1];
    SensorQueueOrStack readBackChannel2 = lastChannel2;
    readBackChannel2.lastValueUInt32 = ~lastChannel2.lastValueUInt32;
    channel2ReadBack = Data->RecordRead(*sensorAD8232, 2, readBackChannel2) && readBackChannel2.lastValueUInt32 == lastChannel2.lastValueUInt32;
    ToonResultaat(F("RecordRead via Data, hartslag (BPM) = laatste waarde"), channel2ReadBack);

    float channel2Value = NAN;
    const bool channel2SensorReadBack = sensorAD8232->RecordRead(2, channel2Value) && channel2Value == lastChannel2.lastValueFloat;
    ToonResultaat(F("RecordRead via AD8232, hartslag (BPM) = laatste waarde"), channel2SensorReadBack);
    channel2ReadBack = channel2ReadBack && channel2SensorReadBack;
  } else {
    GA_SERIAL.println(F("hartslag (BPM): NIET GETEST, tijdens de opname niet gemeten"));
  }

  const bool storageCorrect = gelukt && stopped && readBack && sensorReadBack && channel2ReadBack;

  if (storageCorrect && !channel2Measured) {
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
  if (sensorAD8232 != nullptr) sensorAD8232->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 7: eerst de sensor, daarna Data, als laatste de Extender.
void TestAfmelden() {
  bool gelukt = sensorAD8232->afmelden();
  ToonResultaat(F("AD8232 afmelden"), gelukt);

  if (gelukt) {
    // afmelden() heeft de sensor verwijderd.
    sensorAD8232 = nullptr;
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

  const bool extenderSignedOff = extenderADS1115.afmelden();
  ToonResultaat(F("ADS1115 afmelden"), extenderSignedOff);

  ToonResultaat(F("RESULTAAT afmelden"), gelukt && extenderSignedOff);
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

  GA_SERIAL.println(F("TEST: Sensor_AD8232"));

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

    sensorAD8232 = GedeeldeBusNewComponent<AD8232>(&extenderADS1115, GedeeldeBusComponent::AD8232, static_cast<uint8_t>(ExtenderADS1115::ExtenderPins::EP_AIN0), HardwareResourcePin::NP_D2, HardwareResourcePin::NP_D3, HardwareResourceToegang::GEDEELD);
    ToonResultaat(F("AD8232 aanmelden/controleren/inpluggen/activeren"), sensorAD8232 != nullptr);
  }

  if (sensorAD8232 != nullptr) {
    ShowConnectedStorage();
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (sensorAD8232 != nullptr && GA_SERIAL.available() > 0) {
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
