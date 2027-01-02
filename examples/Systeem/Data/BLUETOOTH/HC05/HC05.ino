// ============================================================================
// Data: BLUETOOTH, met de module HC-05
// ============================================================================
// Elke meting die naar Data gaat, wordt als GB-record van 15 bytes ook draadloos verstuurd.
// Zet deze sketch op twee boards, elk met een HC-05: board A verzendt (keuze 5), board B ontvangt (keuze 4).
// Kies eerst 4 op board B, daarna 5 op board A.
// Testen met een andere computer kan ook: koppel die met de HC-05 en open daar Serial Monitor op de COM-poort van de HC-05, 9600 baud.
// Meetbron: een DHT11 of DHT22 op D4 van board A. Board B heeft geen DHT nodig.
// De twee HC-05's moeten eenmalig aan elkaar gekoppeld zijn met AT-commando's: een als master, een als slave.
//
// Spanningsdeler voor RX (D1 geeft 5 V, de RX van de HC-05 verwacht 3,3 V):
//   RX van de HC-05 ──┬── 1 kΩ ── D1
//                     │
//                    2 kΩ
//                     │
//                    GND
//
// Aansluiten (HC-05-module, UNO R4):
//   STATE blijft los,
//   RX    -> D1 (TX van Serial1) via de spanningsdeler,
//   TX    -> D0 (RX van Serial1),
//   GND   -> GND,
//   +5V   -> 5V,
//   EN*   blijft los.
//
// RX-pin / TX-pin van GA_SENSOR_SERIAL op andere boards (src/Configuratie/SystemConfig.h):
//   UNO Q, ESP32-S3 ARDI-32, RP2040 Cytron Maker UNO: D0 / D1
//   ESP32 D1 UNO R32 en ESP32-S3 DEV: D2 / D3
//   STM32 F401RE Nucleo: D2 / D8
//
// Aansluiten (DHT11- of DHT22-module, UNO R4):
//   VCC  -> 5V,
//   DATA -> D4,
//   GND  -> GND.
//
// Configuratie:
//   src/Configuratie/UserConfig.h:            #define DATA_LAYER_CONFIG DATA_TYPE_BLUETOOTH_UART
//                                             #define DEBUG   (alleen voor de keuze Diagnose)
//   src/Configuratie/Sensoren/ConfigDHTxx.h:  #define SENSOR_DHT11_AANTAL 1   (of SENSOR_DHT22_AANTAL 1, niet beide)
//
//
// Testen met een andere computer (Windows met Bluetooth), zonder tweede board:
//   De HC-05 moet een slave zijn, zo komt hij uit de fabriek.
//   1. Upload deze sketch en open Serial Monitor van dit board.
//   2. Andere computer: Instellingen, Bluetooth en apparaten, Apparaat toevoegen, kies HC-05.
//      Code: 1234, lukt dat niet: 0000.
//   3. Andere computer: open Arduino IDE en kies bij Hulpmiddelen, Poort een van de nieuwe COM-poorten.
//   4. Andere computer: open daar Serial Monitor op 9600 baud.
//      De LED van de HC-05 knippert traag zodra er verbinding is.
//      Is er geen verbinding: kies de andere nieuwe COM-poort.
//   5. Verzenden: druk 5 op dit board.
//      De andere computer toont elke 2 seconden "GroeiAcademie: " met de temperatuur, met vreemde tekens ertussen. Druk een toets om te stoppen.
//   6. Ontvangen: druk 4 op dit board en verstuur een tekst vanaf de andere computer.
//      Die tekst verschijnt in Serial Monitor van dit board. Druk een toets om te stoppen.
//
// Testen van StreamingReceive() met twee boards:
//   Board B: druk 6 en laat dat lopen. Board A: druk daarna 5.
//   Board B toont telkens de temperatuur van board A. De tekst "GroeiAcademie: " wordt overgeslagen.
// ============================================================================

#include <GroeiAcademie.h>

#if BOARD_VERSION == BOARD_STM32F4_NUCLEO64_F401RE
// De STM32-core maakt standaard alleen Serial aan.
// Daarom maakt dit sketch Serial1 aan op de pinnen van GA_SENSOR_SERIAL.
Uart Serial1(NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_RX), NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_TX));
#endif

#if !((DATA_LAYER_CONFIG) & DATA_TYPE_BLUETOOTH_UART)
  #error Voeg DATA_TYPE_BLUETOOTH_UART toe aan DATA_LAYER_CONFIG voor deze test.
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
  GA_SERIAL.println(F("3 = Data opslaan en lezen"));
  GA_SERIAL.println(F("4 = Ontvangen"));
  GA_SERIAL.println(F("5 = Verzenden"));
  GA_SERIAL.println(F("6 = Ontvangen met StreamingReceive"));
  GA_SERIAL.println(F("7 = Afmelden"));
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

// Een meting: de sensor schrijft ze naar Data, en dus ook naar de HC-05.
void ShowMeasurements() {
  float temperatuur;
  // Een geslaagde meting schrijft temperatuur en vochtigheid naar Data, en dus ook naar de HC-05.
  if (sensor->LeesHoofdwaarde(temperatuur)) {
    GA_SERIAL.print(F("Verstuurd: "));
    GA_SERIAL.println(temperatuur);
    Data->BLUETOOTHviaUART[0]->poort->println();
    Data->BLUETOOTHviaUART[0]->poort->print(F("GroeiAcademie: "));
    Data->BLUETOOTHviaUART[0]->poort->println(temperatuur);
  } else {
    GA_SERIAL.println(F("Meting: FOUT"));
  }
}

// Een ontvangen record tonen. false = ongeldig record.
bool ShowRecord(const uint8_t* record) {
  uint8_t controle = 0;
  for (uint8_t index = 0; index < 14; ++index) controle ^= record[index];

  if (record[0] != 0x47 || record[1] != 0x42 || controle != record[14]) {
    GA_SERIAL.println(F("Ongeldig record"));
    return false;
  }

  const uint16_t component = static_cast<uint16_t>(record[2] | (record[3] << 8));
  GA_SERIAL.print(F("Component 0x"));
  GA_SERIAL.print(component, HEX);
  GA_SERIAL.print(F(", channel "));
  GA_SERIAL.print(record[8]);
  GA_SERIAL.print(F(": "));

  if (record[9] == 1) {
    float waarde;
    memcpy(&waarde, record + 10, 4);
    GA_SERIAL.println(waarde);
  } else if (record[9] == 2) {
    uint32_t waarde;
    memcpy(&waarde, record + 10, 4);
    GA_SERIAL.println(waarde);
  } else {
    int32_t waarde;
    memcpy(&waarde, record + 10, 4);
    GA_SERIAL.println(waarde);
  }

  return true;
}

// Heeft de tester een toets ingedrukt? Het regeleinde van de Serial Monitor telt niet mee.
bool StopRequested() {
  while (GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());
    if (choice != '\r' && choice != '\n') return true;
  }

  return false;
}

// Keuze 4: elk ontvangen record tonen, tot de tester een toets indrukt.
void TestReceive() {
  Stream* poort = Data->BLUETOOTHviaUART[0]->poort;
  while (poort->available() > 0) { (void)poort->read(); }
  GA_SERIAL.println(F("Ontvangen... Druk een toets om te stoppen."));

  uint8_t record[15];
  uint8_t recordIndex = 0;
  uint32_t receivedCount = 0;
  bool gelukt = true;

  while (!StopRequested()) {
    if (poort->available() > 0) {
      record[recordIndex++] = static_cast<uint8_t>(poort->read());

      // Een record begint met "GB". Zolang dat niet klopt, opnieuw zoeken.
      if (recordIndex == 1 && record[0] != 0x47) {
        GA_SERIAL.write(record[0]);
        recordIndex = 0;
      } else if (recordIndex == 2 && record[1] != 0x42) {
        GA_SERIAL.write(record[0]);
        if (record[1] != 0x47) GA_SERIAL.write(record[1]);
        recordIndex = record[1] == 0x47 ? 1 : 0;
      } else if (recordIndex == sizeof(record)) {
        recordIndex = 0;
        receivedCount++;

        if (!ShowRecord(record)) gelukt = false;
      }
    }

    yield();
  }

  GA_SERIAL.print(F("Ontvangen records: "));
  GA_SERIAL.println(receivedCount);

  if (receivedCount == 0) {
    GA_SERIAL.println(F("Geen records van een ander board. Staat je tekst van de andere computer hierboven, dan is ontvangen OK."));
  } else {
    ToonResultaat(F("RESULTAAT ontvangen"), gelukt);
  }
}

// Keuze 6: elk record ontvangen met de functies van Data, tot de tester een toets indrukt.
void TestStreamingReceive() {
  const bool started = Data->StreamingReceiveStart();
  ToonResultaat(F("StreamingReceiveStart"), started);

  if (!started) {
    ToonResultaat(F("RESULTAAT StreamingReceive"), false);
    return;
  }

  GA_SERIAL.println(F("Ontvangen... Druk een toets om te stoppen."));
  uint32_t receivedCount = 0;
  bool gelukt = true;
  uint8_t record[15];

  while (!StopRequested()) {
    if (Data->StreamingReceive(record)) {
      receivedCount++;

      if (!ShowRecord(record)) {
        gelukt = false;
      }
    }

    yield();
  }

  Data->StreamingReceiveStop();
  GA_SERIAL.print(F("Ontvangen records: "));
  GA_SERIAL.println(receivedCount);

  if (gelukt && receivedCount == 0) {
    GA_SERIAL.println(F("RESULTAAT StreamingReceive: NIET GETEST, geen record ontvangen"));
  } else {
    ToonResultaat(F("RESULTAAT StreamingReceive"), gelukt);
  }
}

// Keuze 5: elke 2 seconden een meting verzenden, tot de tester een toets indrukt.
void TestStreaming() {
  if (sensor == nullptr) {
    GA_SERIAL.println(F("DHT: niet aangesloten"));
    return;
  }

  Data->StreamingStart();
  const bool started = Data->streamingActief;
  ToonResultaat(F("StreamingStart"), started);

  GA_SERIAL.println(F("Verzenden... Druk een toets om te stoppen."));

  while (!StopRequested()) {
    ShowMeasurements();
    delay(2000);   // DHT22: hooguit een meting per 2 seconden
  }

  Data->StreamingStop();
  const bool stopped = !Data->streamingActief;
  ToonResultaat(F("StreamingStop"), stopped);

  // VrijgevenRuntime(): na de stop is de HC-05 weer vrij voor een andere node.
  const bool reserved = Data->BLUETOOTHviaUART[0]->ReserveerRuntime(Data);
  const bool released = Data->BLUETOOTHviaUART[0]->VrijgevenRuntime(Data);
  ToonResultaat(F("ReserveerRuntime en VrijgevenRuntime"), reserved && released);

  if (started && stopped && reserved && released) {
    GA_SERIAL.println(F("Verzonden. Kijk op de andere computer of \"GroeiAcademie: ...\" verschijnt."));
  } else {
    GA_SERIAL.println(F("RESULTAAT verzenden: FOUT"));
  }
}

// Keuze 3: een meting via Data in het geheugen opslaan en teruglezen.
void TestDataDirect() {
  if (sensor == nullptr) {
    GA_SERIAL.println(F("DHT: niet aangesloten"));
    return;
  }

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

  ToonResultaat(F("RESULTAAT data opslaan en lezen"), gelukt);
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

// Keuze 7.
void TestAfmelden() {
  bool gelukt = true;

  if (sensor != nullptr) {
    const bool sensorSignedOff = sensor->afmelden();
    ToonResultaat(F("Sensor afmelden"), sensorSignedOff);
    gelukt = gelukt && sensorSignedOff;

    if (sensorSignedOff) {
      // afmelden() heeft de sensor verwijderd.
      sensor = nullptr;
    }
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

  GA_SERIAL.println(F("TEST: HC05"));

  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_TYPE_BLUETOOTH_UART);
  const bool moduleFound = Data != nullptr && Data->BLUETOOTHviaUART[0] != nullptr;
  ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), moduleFound);

  if (moduleFound) {
    sensor = GedeeldeBusNewComponent<DHTxx>(&Native, fysiekType, HardwareResourcePin::NP_D4);
    ToonResultaat(F("Sensor aanmelden/controleren/inpluggen/activeren"), sensor != nullptr);
  }

  // Zonder DHT kan het board nog altijd ontvangen.
  if (moduleFound) {
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (Data != nullptr && GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());

    switch (choice) {
      case '1': ShowHelp(); break;
      case '2': GA_SERIAL.println(F("\n2 = Diagnose")); TestDiagnose(); break;
      case '3': GA_SERIAL.println(F("\n3 = Data opslaan en lezen")); TestDataDirect(); break;
      case '4': GA_SERIAL.println(F("\n4 = Ontvangen")); TestReceive(); break;
      case '5': GA_SERIAL.println(F("\n5 = Verzenden")); TestStreaming(); break;
      case '6': GA_SERIAL.println(F("\n6 = Ontvangen met StreamingReceive")); TestStreamingReceive(); break;
      case '7': GA_SERIAL.println(F("\n7 = Afmelden")); TestAfmelden(); break;
      default: break;
    }
  }
}