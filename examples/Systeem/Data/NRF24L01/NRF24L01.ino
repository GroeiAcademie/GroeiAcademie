// ============================================================================
// Data: NRF24L01 (zender)
// ============================================================================
// Elke meting die naar Data gaat, wordt als GB-record van 15 bytes ook draadloos verstuurd.
// Meetbron in deze test: een DHT11 of DHT22 op D2. Ontvangen: NRF24L01_Ontvanger op een tweede Arduino.
// Test alle fases, versturen en stoppen, met een menu. Keuze 4 verzendt 5 metingen.
//
// Aansluiten (NRF24L01-module, 2 rijen van 4 pinnen, UNO R4):
//   Bovenste rij:
//     IRQ  blijft los,
//     MOSI -> D11,
//     CSN  -> D6 (DATA_LAYER_NRF24L01_SPI_1_CS_PIN),
//     VCC  -> 3,3V (condensator van 10 µF tot 100 µF tussen VCC en GND).
//   Onderste rij:
//     MISO -> D12,
//     SCK  -> D13,
//     CE   -> D5 (DATA_LAYER_NRF24L01_SPI_1_CE_PIN),
//     GND  -> GND.
//
// Aansluiten (DHT11- of DHT22-module, UNO R4):
//   VCC  -> 5V,
//   DATA -> D2,
//   GND  -> GND.
//
// Configuratie:
//   src/Configuratie/UserConfig.h:            #define DATA_LAYER_CONFIG DATA_TYPE_NRF24L01_SPI
//   src/Configuratie/UserConfig.h:            #define DATA_LAYER_NRF24L01_SPI_1_CS_PIN HardwareResourcePin::NP_D6
//   src/Configuratie/UserConfig.h:            #define DATA_LAYER_NRF24L01_SPI_1_CE_PIN HardwareResourcePin::NP_D5
//   src/Configuratie/Sensoren/ConfigDHTxx.h:  #define SENSOR_DHT11_AANTAL 1   (of SENSOR_DHT22_AANTAL 1, niet beide)
// ============================================================================

#include <GroeiAcademie.h>

#if !((DATA_LAYER_CONFIG) & DATA_TYPE_NRF24L01_SPI)
  #error Voeg DATA_TYPE_NRF24L01_SPI toe aan DATA_LAYER_CONFIG voor deze test.
#endif
#if SENSOR_DHT11_AANTAL + SENSOR_DHT22_AANTAL != 1
  #error Zet SENSOR_DHT11_AANTAL of SENSOR_DHT22_AANTAL in src/Configuratie/Sensoren/ConfigDHTxx.h op 1 (niet beide) voor deze test.
#endif
#if SENSOR_DHT22_AANTAL == 1
const GedeeldeBusComponent fysiekType = GedeeldeBusComponent::DHT22;
#else
const GedeeldeBusComponent fysiekType = GedeeldeBusComponent::DHT11;
#endif

DHTxx* sensor = nullptr;

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Geheugen: data opslaan en lezen"));
  GA_SERIAL.println(F("4 = Metingen verzenden"));
  GA_SERIAL.println(F("5 = Afmelden"));
}

// Een geslaagde meting. false = geen geldige meting binnen de wachttijd.
bool ReadOneMeasurement() {
  float waarde = NAN;
  const unsigned long startMS = millis();

  while (millis() - startMS < 5000UL) {
    if (sensor->LeesHoofdwaarde(waarde)) return true;
    yield();
  }

  return false;
}

// Een meting: de sensor schrijft ze naar Data, en dus ook naar de radio.
void ShowMeasurements() {
  float temperatuur;
  // Een geslaagde meting schrijft temperatuur en vochtigheid naar Data, en dus ook naar de radio.
  if (sensor->LeesHoofdwaarde(temperatuur)) {
    GA_SERIAL.print(F("Verstuurd: "));
    GA_SERIAL.println(temperatuur);
  } else {
    GA_SERIAL.println(F("Meting: FOUT"));
  }
}

// Keuze 4.
void TestStreaming() {
  Data->StreamingStart();
  const bool started = Data->streamingActief;
  ToonResultaat(F("StreamingStart"), started);

  for (uint8_t teller = 0; teller < 5; teller++) {
    ShowMeasurements();
    delay(2000);   // DHT22: hooguit een meting per 2 seconden
  }

  Data->StreamingStop();
  const bool stopped = !Data->streamingActief;
  ToonResultaat(F("StreamingStop"), stopped);

  // VrijgevenRuntime(): na de stop is de radio weer vrij voor een andere node.
  const bool reserved = Data->NRF24L01viaSPI[0]->ReserveerRuntime(Data);
  const bool released = Data->NRF24L01viaSPI[0]->VrijgevenRuntime(Data);
  ToonResultaat(F("ReserveerRuntime en VrijgevenRuntime"), reserved && released);

  ToonResultaat(F("RESULTAAT verzenden"), started && stopped && reserved && released);
}

// Keuze 3: een meting via Data in het geheugen opslaan en teruglezen.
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
  GA_SERIAL.print(F("ReadQueueOrStackFloat, vochtigheid (%): "));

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

// Keuze 2: Diagnose() van het component oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  if (Data != nullptr) Data->Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 5.
void TestAfmelden() {
  bool gelukt = true;

  const bool sensorSignedOff = sensor->afmelden();
  ToonResultaat(F("Sensor afmelden"), sensorSignedOff);
  gelukt = gelukt && sensorSignedOff;

  if (sensorSignedOff) {
    // afmelden() heeft de sensor verwijderd.
    sensor = nullptr;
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

  GA_SERIAL.println(F("TEST: NRF24L01"));

  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_TYPE_NRF24L01_SPI);
  const bool radioFound = Data != nullptr && Data->NRF24L01viaSPI[0] != nullptr;
  ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), radioFound);

  if (radioFound) {
    sensor = GedeeldeBusNewComponent<DHTxx>(&Native, fysiekType, HardwareResourcePin::NP_D2);
    ToonResultaat(F("Sensor aanmelden/controleren/inpluggen/activeren"), sensor != nullptr);
  }

  if (sensor != nullptr) {
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (Data != nullptr && sensor != nullptr && GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());

    switch (choice) {
      case '1': ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestDataDirect(); break;
      case '4': TestStreaming(); break;
      case '5': TestAfmelden(); break;
      default: break;
    }
  }
}
