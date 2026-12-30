// ============================================================================
// Extender: SC16IS752 SPI
// ============================================================================
// Test alle fases, de digitale pinnen, UART en 1-Wire van de SC16IS752 SPI, met een menu.
// Keuze 3 en keuze 5 werken met dezelfde aansluiting: de DS18B20 op TXA en RXA, en TXB verbonden met RXB.
// Keuze 3 vraagt een DS18B20 met een diode en een weerstand van 4,7 kOhm: zie de tekening hieronder.
// Zet bij EXTENDER_SC16IS752_BRONKLOK_HZ de frequentie van het kristal op jouw module. 14745600UL is een voorbeeld.
// De test van de digitale pinnen (keuze 4) zet elke pin even laag en hoog: sluit daar niets op aan.
//
// Aansluiten (WCMCU-752-module ~ SC16IS752, SPI, UNO R4):
//   VCC      -> 5V,
//   GND      -> GND,
//   RESET    blijft los,
//   A0/CS    -> D10 (EXTENDER_SC16IS752_SPI_1_CS_PIN),
//   A1/SI    -> D11 (MOSI),
//   NC/SO    -> D12 (MISO),
//   IRQ      blijft los,
//   I2C/SPI  -> GND (SPI),
//   SCL/SCLK -> D13 (SCK),
//   SDA/VSS  -> GND,
//
//   TXA      -> DAT van de DS18B20, via de diode,
//   RXA      -> DAT van de DS18B20, rechtstreeks,
//   RTSA     blijft los,
//   CTSA     blijft los,
//   TXB      -> RXB,
//   RXB      -> TXB,
//   RTSB     blijft los,
//   CTSB     blijft los,
//
//   GP7 tot GP0 blijven los.
//
// Aansluiten (DS18B20), voor keuze 3 en keuze 5:
//   GND -> GND,
//   DAT -> RXA van de WCMCU-752-module, rechtstreeks,
//   DAT -> TXA van de WCMCU-752-module, via een Schottky-diode (bv. BAT85 of 1N5819), met het streepje aan de kant van TXA,
//   DAT -> 3,3V, via een weerstand van 4,7 kOhm,
//   VDD -> 3,3V.
//
//   3,3V ---[4,7 kOhm]---+--- DAT van de DS18B20
//                        |
//                        +--- RXA
//                        |
//                        +---|>|--- TXA
//                           diode, streepje aan de kant van TXA
//
//   Verbind TXA niet rechtstreeks met DAT: dan kan de sensor niet antwoorden.
//
// MOSI, MISO en SCK op andere boards:
//   UNO R4 Minima/WiFi: MOSI=D11 (COPI), MISO=D12 (CIPO), SCK=D13.
//   ESP32 D1 UNO R32: MOSI=GPIO23, MISO=GPIO19, SCK=GPIO18.
//   ESP32-S3 ARDI-32/DEV: MOSI=GPIO11, MISO=GPIO13, SCK=GPIO12.
//   RP2040 Cytron Maker UNO: MOSI=GPIO11, MISO=GPIO12, SCK=GPIO10.
//   STM32 F401RE Nucleo: MOSI=PA7, MISO=PA6, SCK=PA5.
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigSC16IS752SPI.h:  #define EXTENDER_SC16IS752_SPI_AANTAL 1
//   src/Configuratie/Extenders/ConfigSC16IS752SPI.h:  #define EXTENDER_SC16IS752_SPI_1_CS_PIN HardwareResourcePin::NP_D10
//   src/Configuratie/UserConfig.h:                    #define GEDEELDE_BUS_MIXED_PINS 1   (alleen voor de test van de digitale pinnen)
//                                                     #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_SC16IS752_SPI_AANTAL == 0
  #error Zet EXTENDER_SC16IS752_SPI_AANTAL in src/Configuratie/Extenders/ConfigSC16IS752SPI.h op minstens 1 voor deze test.
#endif

#if EXTENDER_SC16IS752_SPI_AANTAL == 1
ExtenderSC16IS752SPI extender(&Native, GedeeldeBusComponent::UART_SC16IS752, EXTENDER_SC16IS752_SPI_1_CS_PIN, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, EXTENDER_SC16IS752_SPI_1_IRQ, EXTENDER_SC16IS752_SPI_1_RESET);
#else
ExtenderSC16IS752SPI extender(&Native, GedeeldeBusComponent::UART_SC16IS752, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, 0);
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
  GA_SERIAL.println(F("3 = 1-Wire via UART A (sluit een DS18B20 aan op TXA en RXA, zie de kop van deze sketch)"));
  GA_SERIAL.println(F("4 = Digitale pinnen schrijven en lezen"));
  GA_SERIAL.println(F("5 = UART: data verzenden en ontvangen (DS18B20 op TXA en RXA, en TXB verbonden met RXB, zie de kop van deze sketch)"));
  GA_SERIAL.println(F("6 = Afmelden"));
}

// Keuze 4: digitale pinnen.
void TestPins() {
#if GEDEELDE_BUS_EXTENDER_GPIO_ACTIEF
  const uint8_t pin = static_cast<uint8_t>(ExtenderSC16IS752SPI::ExtenderPins::EP_GPIO0);

  const bool outputSet = extender.SetExtenderPinMode(pin, OUTPUT);
  ToonResultaat(F("SetExtenderPinMode OUTPUT"), outputSet);

  const bool lowWritten = extender.WriteExtenderPin(pin, LOW);
  ToonResultaat(F("WriteExtenderPin LOW"), lowWritten);

  const bool lowRead = extender.ReadExtenderPin(pin) == LOW;
  ToonResultaat(F("ReadExtenderPin = LOW"), lowRead);

  const bool highWritten = extender.WriteExtenderPin(pin, HIGH);
  ToonResultaat(F("WriteExtenderPin HIGH"), highWritten);

  const bool highRead = extender.ReadExtenderPin(pin) == HIGH;
  ToonResultaat(F("ReadExtenderPin = HIGH"), highRead);

  // Weer als ingang achterlaten.
  const bool inputSet = extender.SetExtenderPinMode(pin, INPUT);
  ToonResultaat(F("SetExtenderPinMode INPUT"), inputSet);

  // Daarna elke pin: laag en hoog zetten, teruglezen en weer als ingang achterlaten.
  bool allPinsCorrect = true;

  for (uint8_t index = 0; index < 8; index++) {
    const uint8_t testPin = pin + index;
    const bool pinOutput = extender.SetExtenderPinMode(testPin, OUTPUT);
    const bool pinLow = extender.WriteExtenderPin(testPin, LOW) && extender.ReadExtenderPin(testPin) == LOW;
    const bool pinHigh = extender.WriteExtenderPin(testPin, HIGH) && extender.ReadExtenderPin(testPin) == HIGH;
    const bool pinInput = extender.SetExtenderPinMode(testPin, INPUT);
    const bool pinCorrect = pinOutput && pinLow && pinHigh && pinInput;
    GA_SERIAL.print(F("GPIO"));
    GA_SERIAL.print(index);
    GA_SERIAL.println(pinCorrect ? F(": OK") : F(": FOUT"));

    if (!pinCorrect) allPinsCorrect = false;
  }

  ToonResultaat(F("RESULTAAT pinnen"), outputSet && lowWritten && lowRead && highWritten && highRead && inputSet && allPinsCorrect);
#else
  GA_SERIAL.println(F("Pinnen: niet ingesteld, zet GEDEELDE_BUS_MIXED_PINS op 1 in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 5: UART. TXA is via de diode van de DS18B20 met RXA verbonden, TXB met een draad met RXB.
// Eén UART-kanaal: twee bytes versturen en via de draad terug ontvangen.
bool TestUARTchannel(uint8_t channel) {
  GA_SERIAL.print(F("UART-kanaal "));
  GA_SERIAL.println(channel);

  const bool uartStarted = extender.StartExtenderUART(channel, 9600UL);
  ToonResultaat(F("StartExtenderUART"), uartStarted);

  Stream* stream = extender.GetExtenderStream(channel);
  ToonResultaat(F("GetExtenderStream"), stream != nullptr);

  if (!uartStarted || stream == nullptr) {
    return false;
  }

  // Hoogstens 128 oude bytes weggooien, zodat alleen de echo van deze test overblijft.
  for (uint8_t teller = 0; teller < 128 && stream->available() > 0; teller++) { (void)stream->read(); }

  const bool written = stream->write(static_cast<uint8_t>(0x55)) == 1 && stream->write(static_cast<uint8_t>(0xAA)) == 1;
  ToonResultaat(F("write, 2 bytes"), written);

  stream->flush();
  GA_SERIAL.println(F("flush: uitgevoerd"));
  delay(20);

  const bool twoAvailable = stream->available() == 2;
  ToonResultaat(F("available = 2"), twoAvailable);

  const int firstByte = stream->read();
  const int secondByte = stream->read();
  const bool readCorrect = firstByte == 0x55 && secondByte == 0xAA;
  ToonResultaat(F("read = verstuurde bytes"), readCorrect);

  return written && twoAvailable && readCorrect;
}

void TestUART() {
  bool gelukt = true;

  for (uint8_t channel = 0; channel < 2; channel++) {
    if (!TestUARTchannel(channel)) gelukt = false;
  }

  // StreamChannelA() en StreamChannelB() geven dezelfde poorten als GetExtenderStream().
  const bool streamsCorrect = &extender.StreamChannelA() == extender.GetExtenderStream(0) && &extender.StreamChannelB() == extender.GetExtenderStream(1);
  ToonResultaat(F("StreamChannelA en StreamChannelB"), streamsCorrect);
  gelukt = gelukt && streamsCorrect;

  ToonResultaat(F("RESULTAAT UART"), gelukt);
}

// Keuze 3: 1-Wire via UART A.
void TestOneWire() {
  const bool channelSelected = extender.ExtenderOneWireSelectChannel(0);
  ToonResultaat(F("ExtenderOneWireSelectChannel"), channelSelected);

  const bool searchReset = extender.ExtenderOneWireSearchReset();
  ToonResultaat(F("ExtenderOneWireSearchReset"), searchReset);

  uint8_t foundAddress[8] = {0};
  const bool found = extender.ExtenderOneWireSearch(foundAddress);
  ToonResultaat(F("ExtenderOneWireSearch"), found);

  const bool present = extender.ExtenderOneWireReset();
  ToonResultaat(F("ExtenderOneWireReset"), present);

  // 0x33 = READ ROM: de sensor stuurt zijn eigen adres terug. Dat moet gelijk zijn aan het gevonden adres.
  const bool commandWritten = extender.ExtenderOneWireWriteByte(0x33);
  ToonResultaat(F("ExtenderOneWireWriteByte"), commandWritten);

  uint8_t readAddress[8] = {0};
  bool bytesRead = true;

  for (uint8_t index = 0; index < 8; index++) {
    if (!extender.ExtenderOneWireReadByte(&readAddress[index])) bytesRead = false;
  }

  ToonResultaat(F("ExtenderOneWireReadByte"), bytesRead);

  bool addressEqual = found && bytesRead;
  GA_SERIAL.print(F("Adres van het 1-Wire-apparaat: "));

  for (uint8_t index = 0; index < 8; index++) {
    if (readAddress[index] < 0x10) GA_SERIAL.print('0');
    GA_SERIAL.print(readAddress[index], HEX);
    GA_SERIAL.print(' ');
    if (readAddress[index] != foundAddress[index]) addressEqual = false;
  }

  GA_SERIAL.println();
  ToonResultaat(F("Gelezen adres = gevonden adres"), addressEqual);
  ToonResultaat(F("RESULTAAT 1-Wire"), channelSelected && searchReset && found && present && commandWritten && addressEqual);
}

// Keuze 2: Diagnose() van het component oproepen. Die functie bestaat alleen met DEBUG.
void TestDiagnose() {
#ifdef DEBUG
  extender.Diagnose();
  GA_SERIAL.println(F("Diagnose: opgeroepen"));
#else
  GA_SERIAL.println(F("Diagnose: NIET GETEST, zet DEBUG aan in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 6.
void TestAfmelden() {
  ToonResultaat(F("RESULTAAT afmelden"), extender.afmelden());
  GA_SERIAL.println(F("Druk op de resetknop van het board om opnieuw te beginnen."));
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

#if defined(DEBUG)
  while (!GA_SERIAL) { ; }
#else
  const unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
#endif

  GA_SERIAL.println(F("TEST: Extender_SC16IS752_SPI"));
  GA_SERIAL.println(F("=== ExtenderSC16IS752SPI lifecycle- en drivertest ==="));

  bool gelukt = extender.aanmelden();
  ToonResultaat(F("aanmelden"), gelukt);

  if (gelukt) {
    gelukt = extender.controleren();
    ToonResultaat(F("controleren"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.inpluggen();
    ToonResultaat(F("inpluggen"), gelukt);
  }

  if (gelukt) {
    gelukt = extender.activeren();
    ToonResultaat(F("activeren"), gelukt);
  }

  // Echte driverfunctie: channel A op 9600 baud zetten; schrijft het scratchpad-register van de chip en leest het terug.
  if (gelukt) {
    gelukt = extender.StartExtenderUART(0, 9600);
    ToonResultaat(F("StartExtenderUART(0, 9600)"), gelukt);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);
  ToonResultaat(F("RESULTAAT"), gelukt);

  if (gelukt) ShowHelp();
}

void loop() {
  if (extender.aangemeld && extender.ingeplugd && GA_SERIAL.available() > 0) {
    switch (GA_SERIAL.read()) {
      case '1': ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestOneWire(); break;
      case '4': TestPins(); break;
      case '5': TestUART(); break;
      case '6': TestAfmelden(); break;
      default: break;
    }
  }
}