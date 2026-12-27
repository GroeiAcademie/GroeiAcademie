// ============================================================================
// Sensor: FsrRfp via ADS1115 1 en ADS1115 2, twee sets
// ============================================================================
// Test alle fases, de meetfuncties en Data van de FsrRfp, met een menu.
// ============================================================================
// Aansluiten (FSR400, FSR402 of RFP602, UNO R4):
//   Sensor 1, ene draad    -> 5V,
//   Sensor 1, andere draad -> A0 van de ADS1115 1, en via een weerstand van 10 kOhm naar GND,
//   Sensor 2, ene draad    -> 5V,
//   Sensor 2, andere draad -> A1 van de ADS1115 1, en via een weerstand van 10 kOhm naar GND,
//   Sensor 3, ene draad    -> 5V,
//   Sensor 3, andere draad -> A0 van de ADS1115 2, en via een weerstand van 10 kOhm naar GND,
//   Sensor 4, ene draad    -> 5V,
//   Sensor 4, andere draad -> A1 van de ADS1115 2, en via een weerstand van 10 kOhm naar GND.
//
// Aansluiten (ADS1115-module, UNO R4):
//   VDD  -> 5V,
//   GND  -> GND,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   ADDR -> GND (adres 0x48),
//   ALRT blijft los,
//   A0   -> sensor 1,
//   A1   -> sensor 2.
//
// Aansluiten (ADS1115-module 2, UNO R4):
//   VDD  -> 5V,
//   GND  -> GND,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   ADDR -> VDD (adres 0x49),
//   ALRT blijft los,
//   A0   -> sensor 3,
//   A1   -> sensor 4.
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
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 2
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_2 0x49
//   src/Configuratie/Sensoren/ConfigFsrRfp.h:    #define FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1 2
//                                                #define FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_2 2
//                                                #define FSR_RFP_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1 8   (alleen voor keuze 5)
//   src/Configuratie/UserConfig.h:               #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/UserConfig.h, alleen voor keuze 4, 5 en 6:
//     #define DATA_LAYER_CONFIG DATA_TYPE_DIRECT | DATA_TYPE_FLASH_SPI | DATA_TYPE_MICROSD_SPI
//     #define DATA_LAYER_FLASH_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//     #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS1115_AANTAL < 2
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op 2: elke FsrRfp-set meet via een eigen ADS1115.
#endif

#if !defined(FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_2)
  #error Zet FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_2 op 2 of 4 in src/Configuratie/Sensoren/ConfigFsrRfp.h.
#endif

ExtenderADS1115 extenderADS1115set1(&Native, GedeeldeBusComponent::ADC_ADS1115, I2C_ADDRESS_EXTENDER_ADS1115_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_ADS1115_1_ALERT_RDY, HardwareResourceToegang::GEDEELD);

ExtenderADS1115 extenderADS1115set2(&Native, GedeeldeBusComponent::ADC_ADS1115, I2C_ADDRESS_EXTENDER_ADS1115_2, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_ADS1115_2_ALERT_RDY, HardwareResourceToegang::GEDEELD);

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
  for (uint8_t sensorNummer = 0; sensorNummer < FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1; sensorNummer++) {
    GA_SERIAL.print(F("Set 1 sensor "));
    GA_SERIAL.print(sensorNummer + 1);
    GA_SERIAL.print(F(": "));
    GA_SERIAL.println(sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[sensorNummer]));
  }
  for (uint8_t sensorNummer = 0; sensorNummer < FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_2; sensorNummer++) {
    GA_SERIAL.print(F("Set 2 sensor "));
    GA_SERIAL.print(sensorNummer + 1);
    GA_SERIAL.print(F(": "));
    GA_SERIAL.println(sensorFsrRfpSet2->RawAnalogRead(sensorFsrRfpSet2->sensorPin[sensorNummer]));
  }
  GA_SERIAL.println();
  delay(250);
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  int32_t waarde = 0;
  return sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[0], waarde);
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

  GA_SERIAL.println(F("Set 1"));
  for (uint8_t sensorNummer = 0; sensorNummer < FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1; sensorNummer++) {
    GA_SERIAL.print(F("Druksensor "));
    GA_SERIAL.println(sensorNummer + 1);

    int32_t waarde = 0;
    const bool rawSucceeded = sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[sensorNummer], waarde);
    ToonResultaat(F("RawAnalogRead"), rawSucceeded);
    GA_SERIAL.print(F("Ruwe waarde: "));
    GA_SERIAL.println(waarde);

    // Meetcyclus in stappen: starten, klaar, ophalen.
    const bool started = sensorFsrRfpSet1->StartAnalogRead(sensorFsrRfpSet1->sensorPin[sensorNummer]);
    ToonResultaat(F("StartAnalogRead"), started);
    gelukt = gelukt && rawSucceeded && started;

    if (started) {
      const unsigned long startMS = millis();
      while (!sensorFsrRfpSet1->IsAnalogReadKlaar() && millis() - startMS <= 150UL) { yield(); }

      const bool ready = sensorFsrRfpSet1->IsAnalogReadKlaar();
      ToonResultaat(F("IsAnalogReadKlaar"), ready);

      // 0 is zonder druk een gewone waarde, maar ook het antwoord bij een fout: daarom telt 0 hier niet als fout.
      const int measuredValue = sensorFsrRfpSet1->GetAnalogRead();
      GA_SERIAL.print(F("GetAnalogRead: "));
      GA_SERIAL.println(measuredValue);

      const uint16_t rangeMillivolt = sensorFsrRfpSet1->parent->GetExtenderReadAnalogEffectiefBereikMillivolt();
      ToonResultaat(F("GetExtenderReadAnalogEffectiefBereikMillivolt"), rangeMillivolt > 0);
      GA_SERIAL.print(F("Spanning (mV): "));
      GA_SERIAL.println(static_cast<float>(measuredValue) * rangeMillivolt / static_cast<float>(ADC_MAX));
      gelukt = gelukt && ready && rangeMillivolt > 0;
    }
  }

  GA_SERIAL.println(F("Set 2"));
  for (uint8_t sensorNummer = 0; sensorNummer < FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_2; sensorNummer++) {
    GA_SERIAL.print(F("Druksensor "));
    GA_SERIAL.println(sensorNummer + 1);

    int32_t waarde = 0;
    const bool rawSucceeded = sensorFsrRfpSet2->RawAnalogRead(sensorFsrRfpSet2->sensorPin[sensorNummer], waarde);
    ToonResultaat(F("RawAnalogRead"), rawSucceeded);
    GA_SERIAL.print(F("Ruwe waarde: "));
    GA_SERIAL.println(waarde);

    // Meetcyclus in stappen: starten, klaar, ophalen.
    const bool started = sensorFsrRfpSet2->StartAnalogRead(sensorFsrRfpSet2->sensorPin[sensorNummer]);
    ToonResultaat(F("StartAnalogRead"), started);
    gelukt = gelukt && rawSucceeded && started;

    if (started) {
      const unsigned long startMS = millis();
      while (!sensorFsrRfpSet2->IsAnalogReadKlaar() && millis() - startMS <= 150UL) { yield(); }

      const bool ready = sensorFsrRfpSet2->IsAnalogReadKlaar();
      ToonResultaat(F("IsAnalogReadKlaar"), ready);

      // 0 is zonder druk een gewone waarde, maar ook het antwoord bij een fout: daarom telt 0 hier niet als fout.
      const int measuredValue = sensorFsrRfpSet2->GetAnalogRead();
      GA_SERIAL.print(F("GetAnalogRead: "));
      GA_SERIAL.println(measuredValue);

      const uint16_t rangeMillivolt = sensorFsrRfpSet2->parent->GetExtenderReadAnalogEffectiefBereikMillivolt();
      ToonResultaat(F("GetExtenderReadAnalogEffectiefBereikMillivolt"), rangeMillivolt > 0);
      GA_SERIAL.print(F("Spanning (mV): "));
      GA_SERIAL.println(static_cast<float>(measuredValue) * rangeMillivolt / static_cast<float>(ADC_MAX));
      gelukt = gelukt && ready && rangeMillivolt > 0;
    }
  }

  ToonResultaat(F("RESULTAAT Meting"), gelukt);
}

// Keuze 5: een meting via Data in het geheugen opslaan en teruglezen.
void TestDataDirect() {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE && FSR_RFP_CHANNEL_1_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1 > 0
  if (Data == nullptr) {
    GA_SERIAL.println(F("Data: niet actief"));
    return;
  }

  // Eerst de oude metingen uit de QueueOrStack halen, zodat de volgende waarde de nieuwe meting is.
  while (sensorFsrRfpSet1->ReadQueueOrStackStatus(1) >= 0) { (void)sensorFsrRfpSet1->ReadQueueOrStackValue(1); }

  // Een geslaagde meting schrijft de sensor zelf naar Data met WriteQueueOrStack().
  bool gelukt = ReadOneMeasurement();
  ToonResultaat(F("Meting"), gelukt);

  const int8_t queueStatus = sensorFsrRfpSet1->ReadQueueOrStackStatus(1);
  ToonResultaat(F("WriteQueueOrStack en ReadQueueOrStackStatus"), queueStatus >= 0);
  gelukt = gelukt && queueStatus >= 0;

  for (uint8_t sensorNummer = 1; sensorNummer < sensorFsrRfpSet1->numberOfChannels; sensorNummer++) {
    int32_t waarde = 0;
    if (!sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[sensorNummer], waarde)) gelukt = false;
  }

  for (uint8_t channel = 1; channel <= sensorFsrRfpSet1->numberOfChannels; channel++) {
    GA_SERIAL.print(F("ReadQueueOrStackValue, druksensor "));
    GA_SERIAL.print(channel);
    GA_SERIAL.print(F(": "));
    GA_SERIAL.println(sensorFsrRfpSet1->ReadQueueOrStackValue(channel));
  }

  ToonResultaat(F("RESULTAAT Geheugen"), gelukt);
#elif (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
  GA_SERIAL.println(F("RESULTAAT Geheugen: NIET GETEST, zet FSR_RFP_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1 op 8 in src/Configuratie/Sensoren/ConfigFsrRfp.h"));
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
  const SensorQueueOrStack lastMeasurement = sensorFsrRfpSet1->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->StreamingRead(*sensorFsrRfpSet1, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("StreamingRead via Data = laatste meting"), readBack);

  const bool sensorReadBack = sensorFsrRfpSet1->StreamingRead(1) == lastMeasurement.lastValue;
  ToonResultaat(F("StreamingRead via FsrRfp = laatste meting"), sensorReadBack);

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
  const SensorQueueOrStack lastMeasurement = sensorFsrRfpSet1->QueueOrStack[0];
  SensorQueueOrStack readBackChannel = lastMeasurement;
  readBackChannel.lastValueUInt32 = ~lastMeasurement.lastValueUInt32;
  const bool readBack = Data->RecordRead(*sensorFsrRfpSet1, 1, readBackChannel) && readBackChannel.lastValueUInt32 == lastMeasurement.lastValueUInt32;
  ToonResultaat(F("RecordRead via Data = laatste meting"), readBack);

  const bool sensorReadBack = sensorFsrRfpSet1->RecordRead(1) == lastMeasurement.lastValue;
  ToonResultaat(F("RecordRead via FsrRfp = laatste meting"), sensorReadBack);

  ToonResultaat(F("RESULTAAT microSD"), gelukt && stopped && readBack && sensorReadBack);
#else
  GA_SERIAL.println(F("microSD: niet ingesteld in DATA_LAYER_CONFIG"));
#endif
}

// Keuze 2: Diagnose() van het component oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  if (sensorFsrRfpSet1 != nullptr) sensorFsrRfpSet1->Diagnose();
  if (sensorFsrRfpSet2 != nullptr) sensorFsrRfpSet2->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 7: eerst de sensor, daarna Data, als laatste de Extender.
void TestAfmelden() {
  bool gelukt = true;

  const bool sensorSignedOff1 = sensorFsrRfpSet1->afmelden();
  ToonResultaat(F("FsrRfp set 1 afmelden"), sensorSignedOff1);
  gelukt = gelukt && sensorSignedOff1;

  if (sensorSignedOff1) {
    // afmelden() heeft de sensor verwijderd.
    sensorFsrRfpSet1 = nullptr;
  }

  const bool sensorSignedOff2 = sensorFsrRfpSet2->afmelden();
  ToonResultaat(F("FsrRfp set 2 afmelden"), sensorSignedOff2);
  gelukt = gelukt && sensorSignedOff2;

  if (sensorSignedOff2) {
    // afmelden() heeft de sensor verwijderd.
    sensorFsrRfpSet2 = nullptr;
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

  const bool extenderADS1115set2SignedOff = extenderADS1115set2.afmelden();
  ToonResultaat(F("ADS1115 2 afmelden"), extenderADS1115set2SignedOff);
  gelukt = gelukt && extenderADS1115set2SignedOff;

  const bool extenderADS1115set1SignedOff = extenderADS1115set1.afmelden();
  ToonResultaat(F("ADS1115 1 afmelden"), extenderADS1115set1SignedOff);
  gelukt = gelukt && extenderADS1115set1SignedOff;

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

  GA_SERIAL.println(F("TEST: Sensor_FsrRfp_TweeSetsOpTweeADS1115"));

  bool gelukt = extenderADS1115set1.aanmelden();
  ToonResultaat(F("ADS1115 1 aanmelden"), gelukt);

  if (gelukt) {
    gelukt = extenderADS1115set1.controleren();
    ToonResultaat(F("ADS1115 1 controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderADS1115set1.inpluggen();
    ToonResultaat(F("ADS1115 1 inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderADS1115set1.activeren();
    ToonResultaat(F("ADS1115 1 activeren"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderADS1115set2.aanmelden();
    ToonResultaat(F("ADS1115 2 aanmelden"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderADS1115set2.controleren();
    ToonResultaat(F("ADS1115 2 controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderADS1115set2.inpluggen();
    ToonResultaat(F("ADS1115 2 inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extenderADS1115set2.activeren();
    ToonResultaat(F("ADS1115 2 activeren"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extenderADS1115set2);

  if (gelukt) {
#if (DATA_LAYER_CONFIG) != DATA_TYPE_NONE
    if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
    ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
#endif

    sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115set1, GedeeldeBusComponent::FsrRfp, HardwareResourceToegang::GEDEELD, 1);
    sensorFsrRfpSet2 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115set2, GedeeldeBusComponent::FsrRfp, HardwareResourceToegang::GEDEELD, 2);
    ToonResultaat(F("FsrRfp set 1 aanmelden/controleren/inpluggen/activeren"), sensorFsrRfpSet1 != nullptr);
    ToonResultaat(F("FsrRfp set 2 aanmelden/controleren/inpluggen/activeren"), sensorFsrRfpSet2 != nullptr);
  }

  if (sensorFsrRfpSet1 != nullptr && sensorFsrRfpSet2 != nullptr) {
    ShowConnectedStorage();
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (sensorFsrRfpSet1 != nullptr && sensorFsrRfpSet2 != nullptr && GA_SERIAL.available() > 0) {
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
