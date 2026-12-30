// ============================================================================
// Data: microSD, starten, stoppen, opnieuw starten en teruglezen
// ============================================================================
// Test de volledige opnameketen van de microSD in één sketch.
// Stap 1: StreamingStart(), metingen, RecordingStop() met zijn resultaat, de laatste meting teruglezen met RecordRead().
// Stap 2: opnieuw StreamingStart() na RecordingStop(); de opname moet weer lopen.
// Stap 3: RecordingStop() en de laatste meting van stap 2 teruglezen met RecordRead().
// RESULTAAT: OK alleen als elke meting lukte, elke RecordingStop() true gaf en elke teruglezing de laatste meting teruggaf.
// Geeft de sensor in stap 1 en stap 2 dezelfde waarde, dan bewijst stap 3 de opslag, maar niet dat de tweede opname nieuw is.
// Seriële uitvoer naar de kaart: zet in src/Configuratie/UserConfig.h #define REDIRECT_SERIAL REDIRECT_SERIAL_TO_MICROSD.
// De sketch test dan alleen RedirectSerial::write(): de tekst komt in serial.log op de kaart en het resultaat in de seriële monitor.
// ============================================================================
// Sluit één van de twee microSD-modules aan (beide gebruiken CS D8).
//
// Aansluiten (MicroSD Card Adapter: HW-125, UNO R4):
//   GND  -> GND,
//   VCC  -> 5V,
//   MISO -> D12,
//   MOSI -> D11,
//   SCK  -> D13,
//   CS   -> D8 (DATA_LAYER_MICROSD_SPI_1_CS_PIN).
//
// Of aansluiten (Adafruit Micro-SD Breakout board+, UNO R4):
//   5V   -> 5V,
//   3V   blijft los,
//   GND  -> GND,
//   CLK  -> D13 (SCK),
//   DO   -> D12 (MISO),
//   DI   -> D11 (MOSI),
//   CS   -> D8 (DATA_LAYER_MICROSD_SPI_1_CS_PIN),
//   CD   blijft los.
//
// Aansluiten (ADS1115-module, UNO R4):
//   VDD  -> 5V,
//   GND  -> GND,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   ADDR -> GND (adres 0x48),
//   ALRT blijft los,
//   A0   -> RFP602 sensor 1 (spanningsdeler),
//   A1   -> RFP602 sensor 2 (spanningsdeler).
//
// Configuratie:
//   src/Configuratie/UserConfig.h:  #define DATA_LAYER_CONFIG DATA_TYPE_MICROSD_SPI
//   src/Configuratie/UserConfig.h:  #define DATA_LAYER_MICROSD_SPI_1_CS_PIN HardwareResourcePin::NP_D8
//                                   #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/Sensoren/ConfigFsrRfp.h:  #define FSR_RFP_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1 8   (alleen voor keuze 4)
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS1115_AANTAL == 0
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1: FsrRfp meet via een ADS1115-Extender.
#endif

ExtenderADS1115 extenderADS1115(&Native, GedeeldeBusComponent::ADC_ADS1115, I2C_ADDRESS_EXTENDER_ADS1115_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_ADS1115_1_ALERT_RDY, HardwareResourceToegang::GEDEELD);

#if !((DATA_LAYER_CONFIG) & DATA_TYPE_MICROSD_SPI)
  #error Voeg DATA_TYPE_MICROSD_SPI toe aan DATA_LAYER_CONFIG voor deze test.
#endif

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Data twee keer opslaan en lezen"));
  GA_SERIAL.println(F("4 = Geheugen: data opslaan en lezen"));
  GA_SERIAL.println(F("5 = Afmelden"));
}

// Een geslaagde meting. false = geen geldige meting.
bool ReadOneMeasurement() {
  int32_t waarde = 0;
  return sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[0], waarde);
}

// Bij de start en met keuze 3.
void TestDataMicroSD() {
  bool gelukt = true;
  int32_t lastMeasuredValue = 0;   // de laatste geslaagde meting
  SensorQueueOrStack readBackChannel;   // de kopie die Data vult bij het teruglezen

  // Stap 1: eerste opname.
  Data->StreamingStart();
  ToonResultaat(F("Stap 1: opname gestart"), Data->recordingActief);
  gelukt = gelukt && Data->recordingActief;
  // Vijf metingen van sensor 1; de sensor geeft ze door aan Data.
  // Elke meting moet lukken; de laatste wordt daarna teruggelezen.
  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[0], lastMeasuredValue)) gelukt = false;
    delay(20);
  }
  if (Data->RecordingStop()) {
    GA_SERIAL.println(F("Stap 1: RecordingStop: OK"));
  } else {
    GA_SERIAL.println(F("Stap 1: RecordingStop: FOUT"));
    gelukt = false;
  }
  // Teruglezen via Data, in een kopie van channel 1 met een andere waarde.
  // Alleen een gevonden record geeft dan de laatste meting terug.
  readBackChannel = sensorFsrRfpSet1->QueueOrStack[0];
  readBackChannel.lastValue = static_cast<int>(lastMeasuredValue) + 1;
  if (Data->RecordRead(*sensorFsrRfpSet1, 1, readBackChannel) && readBackChannel.lastValue == static_cast<int>(lastMeasuredValue)) {
    GA_SERIAL.println(F("Stap 1: RecordRead = laatste meting: OK"));
  } else {
    GA_SERIAL.println(F("Stap 1: RecordRead = laatste meting: FOUT"));
    gelukt = false;
  }

  // Stap 2: opnieuw starten na RecordingStop(); de microSD-opname moet weer lopen.
  Data->StreamingStart();
  ToonResultaat(F("Stap 2: opname opnieuw gestart"), Data->recordingActief);
  gelukt = gelukt && Data->recordingActief;
  // Vijf metingen van sensor 1; de sensor geeft ze door aan Data.
  // Elke meting moet lukken; de laatste wordt daarna teruggelezen.
  for (uint8_t teller = 0; teller < 5; teller++) {
    if (!sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[0], lastMeasuredValue)) gelukt = false;
    delay(20);
  }

  // Stap 3: stoppen en teruglezen.
  if (Data->RecordingStop()) {
    GA_SERIAL.println(F("Stap 3: RecordingStop: OK"));
  } else {
    GA_SERIAL.println(F("Stap 3: RecordingStop: FOUT"));
    gelukt = false;
  }
  // Nu moet de laatste meting van stap 2 terugkomen.
  // Teruglezen via Data, in een kopie van channel 1 met een andere waarde.
  // Alleen een gevonden record geeft dan de laatste meting terug.
  readBackChannel = sensorFsrRfpSet1->QueueOrStack[0];
  readBackChannel.lastValue = static_cast<int>(lastMeasuredValue) + 1;
  if (Data->RecordRead(*sensorFsrRfpSet1, 1, readBackChannel) && readBackChannel.lastValue == static_cast<int>(lastMeasuredValue)) {
    GA_SERIAL.println(F("Stap 3: RecordRead = laatste meting: OK"));
  } else {
    GA_SERIAL.println(F("Stap 3: RecordRead = laatste meting: FOUT"));
    gelukt = false;
  }

  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}

// Keuze 4: een meting via Data in het geheugen opslaan en teruglezen.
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

// Keuze 2: Diagnose() van het component oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  if (Data != nullptr) Data->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

#if REDIRECT_SERIAL == REDIRECT_SERIAL_TO_MICROSD
// Een regel naar serial.log schrijven. Het resultaat gaat rechtstreeks naar Serial, dus naar de seriële monitor.
void TestRedirectSerial() {
  Serial.begin(SERIAL_BAUDRATE);
  const unsigned long startTijd = millis();
  while (!Serial && millis() - startTijd < 5000UL) { ; }

  const bool byteWritten = RedirectSerial().write(static_cast<uint8_t>('*')) == 1;
  Serial.println(byteWritten ? F("RedirectSerial::write: OK") : F("RedirectSerial::write: FOUT"));

  const bool lineWritten = GA_SERIAL.println(F(" TEST: microSD_StartStopRead, seriële uitvoer naar de kaart")) > 0;
  Serial.println(lineWritten ? F("println naar serial.log: OK") : F("println naar serial.log: FOUT"));
  Serial.println(byteWritten && lineWritten ? F("RESULTAAT serial.log: OK") : F("RESULTAAT serial.log: FOUT"));
  Serial.println(F("Open serial.log op een computer: de laatste regel begint met een sterretje."));
}
#endif

// Keuze 5.
void TestAfmelden() {
  bool gelukt = true;

  const bool sensorSignedOff = sensorFsrRfpSet1->afmelden();
  ToonResultaat(F("Sensor afmelden"), sensorSignedOff);
  gelukt = gelukt && sensorSignedOff;

  if (sensorSignedOff) {
    // afmelden() heeft de sensor verwijderd.
    sensorFsrRfpSet1 = nullptr;
  }

  if (Data != nullptr) {
    const bool dataSignedOff = Data->afmelden();
    ToonResultaat(F("Data afmelden"), dataSignedOff);
    gelukt = gelukt && dataSignedOff;

    if (dataSignedOff) {
      // afmelden() heeft Data verwijderd.
      Data = nullptr;
    }
  }

  const bool extenderSignedOff = extenderADS1115.afmelden();
  ToonResultaat(F("ADS1115 afmelden"), extenderSignedOff);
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

  GA_SERIAL.println(F("TEST: microSD_StartStopRead"));

  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_TYPE_MICROSD_SPI);
  ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);
  if (Data != nullptr) {
    sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp, Data);
    ToonResultaat(F("Sensor aanmelden/controleren/inpluggen/activeren"), sensorFsrRfpSet1 != nullptr);
  }

#if REDIRECT_SERIAL == REDIRECT_SERIAL_TO_MICROSD
  TestRedirectSerial();
#endif

  if (Data != nullptr && sensorFsrRfpSet1 != nullptr) {
#if REDIRECT_SERIAL == REDIRECT_SERIAL_NONE
    TestDataMicroSD();
#endif
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
#if REDIRECT_SERIAL == REDIRECT_SERIAL_NONE   // het menu leest van de seriële monitor, dat kan niet via de kaart
  if (Data != nullptr && sensorFsrRfpSet1 != nullptr && GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());

    switch (choice) {
      case '1': ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestDataMicroSD(); break;
      case '4': TestDataDirect(); break;
      case '5': TestAfmelden(); break;
      default: break;
    }
  }
#endif
}
