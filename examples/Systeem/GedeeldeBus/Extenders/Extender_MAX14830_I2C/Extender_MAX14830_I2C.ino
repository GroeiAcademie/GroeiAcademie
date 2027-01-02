// ============================================================================
// Extender: MAX14830 I2C
// ============================================================================
// Test alle fases, de digitale pinnen, UART en 1-Wire van de MAX14830 I2C, met een menu.
// Let op: de MAX14830 werkt op 3,3V. Gebruik bij een board van 5V een niveauomzetter.
// Zet bij EXTENDER_MAX14830_BRONKLOK_HZ de frequentie van het kristal op jouw module. 3686400 is een voorbeeld.
// Verbind voor keuze 5 elke TX met zijn eigen RX, met 4 draden. Haal de draad van TX0 weg voor keuze 3.
// Keuze 3 vraagt een DS18B20 met een diode en een weerstand van 4,7 kOhm: zie de tekening hieronder.
// De test van de digitale pinnen (keuze 4) zet elke pin even laag en hoog: sluit daar niets op aan.
// ============================================================================
// Aansluiten (MAX14830-module, I2C, UNO R4):
//   VCC      -> 3,3V,
//   GND      -> GND,
//   SDA      -> SDA,
//   SCL      -> SCL,
//   A0 en A1 -> GND (adres 0x6C),
//   IRQ      blijft los,
//   TX0      -> RX0 (alleen voor keuze 5),
//   TX1      -> RX1 (alleen voor keuze 5),
//   TX2      -> RX2 (alleen voor keuze 5),
//   TX3      -> RX3 (alleen voor keuze 5),
//   GPIO0    blijft los.
//
// Aansluiten (DS18B20), alleen voor keuze 3:
//   GND -> GND,
//   DQ  -> RX0 van de MAX14830, rechtstreeks,
//   DQ  -> TX0 van de MAX14830, via een Schottky-diode (bv. BAT85 of 1N5819), met het streepje aan de kant van TX0,
//   DQ  -> 3,3V, via een weerstand van 4,7 kOhm,
//   VDD -> 3,3V.
//
//   3,3V ---[4,7 kOhm]---+--- DQ van de DS18B20
//                        |
//                        +--- RX0
//                        |
//                        +---|>|--- TX0
//                          diode, streepje aan de kant van TX0
//
//   Verbind TX0 niet rechtstreeks met DQ: dan kan de sensor niet antwoorden.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigMAX14830I2C.h:  #define EXTENDER_MAX14830_BRONKLOK_HZ 3686400
//                                                    #define EXTENDER_MAX14830_BRONKLOK_KRISTAL 1
//                                                    #define EXTENDER_MAX14830_I2C_AANTAL 1
//                                                    #define I2C_ADDRESS_EXTENDER_MAX14830_I2C_1 0x6C
//   src/Configuratie/UserConfig.h:                   #define GEDEELDE_BUS_MIXED_PINS 1
//                                                    #define DEBUG   (alleen voor de keuze Diagnose)
//   GEDEELDE_BUS_MIXED_PINS is alleen nodig voor de test van de digitale pinnen.
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_MAX14830_BRONKLOK_HZ == 0
  #error Stel EXTENDER_MAX14830_BRONKLOK_HZ in op de werkelijke oscillatorfrequentie van jouw MAX14830-module voordat je deze test uitvoert.
#endif

#if EXTENDER_MAX14830_I2C_AANTAL == 0
  #error Zet EXTENDER_MAX14830_I2C_AANTAL in src/Configuratie/Extenders/ConfigMAX14830I2C.h op minstens 1 voor deze test.
#endif

#if EXTENDER_MAX14830_I2C_AANTAL == 1
ExtenderMAX14830I2C extender(&Native, GedeeldeBusComponent::UART_MAX14830, I2C_ADDRESS_EXTENDER_MAX14830_I2C_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_MAX14830_I2C_1_IRQ);
#else
ExtenderMAX14830I2C extender(&Native, GedeeldeBusComponent::UART_MAX14830, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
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
  GA_SERIAL.println(F("3 = 1-Wire via UART 0 (sluit een DS18B20 aan op TX0 en RX0, zie de kop van deze sketch)"));
  GA_SERIAL.println(F("4 = Digitale pinnen schrijven en lezen"));
  GA_SERIAL.println(F("5 = UART: data verzenden en ontvangen (verbind TX0 met RX0 tot TX3 met RX3)"));
  GA_SERIAL.println(F("6 = Afmelden"));
}

// Keuze 4: digitale pinnen.
void TestPins() {
#if GEDEELDE_BUS_EXTENDER_GPIO_ACTIEF
  const uint8_t pin = static_cast<uint8_t>(ExtenderMAX14830I2C::ExtenderPins::EP_GPIO0);

  const bool available = extender.ComponentBeschikbaarTijdensRuntime();
  ToonResultaat(F("ComponentBeschikbaarTijdensRuntime"), available);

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

  // Zoals een sensor: het resultaat van de toegang doorgeven aan de runtimecontrole.
  const bool accessSucceeded = extender.ResultaatComponentToegangTijdensRuntimeVerwerken(outputSet && lowWritten && highWritten && inputSet);
  ToonResultaat(F("ResultaatComponentToegangTijdensRuntimeVerwerken"), accessSucceeded);

  // Daarna elke pin: laag en hoog zetten, teruglezen en weer als ingang achterlaten.
  bool allPinsCorrect = true;

  for (uint8_t index = 0; index < 16; index++) {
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

  ToonResultaat(F("RESULTAAT pinnen"), available && accessSucceeded && outputSet && lowWritten && lowRead && highWritten && highRead && inputSet && allPinsCorrect);
#else
  GA_SERIAL.println(F("Pinnen: niet ingesteld, zet GEDEELDE_BUS_MIXED_PINS op 1 in src/Configuratie/UserConfig.h"));
#endif
}

// Keuze 5: UART, verbind elke TX met zijn eigen RX (TX0 met RX0 tot TX3 met RX3).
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

  // Niets naar de Serial Monitor tussen write() en flush(): dat kost tijd, en dan zijn de bytes al weg voor flush() begint.
  const bool stillSending = stream->available() < 2;
  const unsigned long flushStartUS = micros();
  stream->flush();
  const unsigned long flushUS = micros() - flushStartUS;
  const bool receivedAfterFlush = stream->available() == 2;
  ToonResultaat(F("write, 2 bytes"), written);
  GA_SERIAL.print(F("flush, duur (us): "));
  GA_SERIAL.println(flushUS);

  if (!written) {
    ToonResultaat(F("RESULTAAT flush"), false);
  } else if (stillSending) {
    ToonResultaat(F("RESULTAAT flush"), receivedAfterFlush);
  } else {
    GA_SERIAL.println(F("RESULTAAT flush: NIET GETEST, de 2 bytes waren al verzonden voor flush() begon"));
  }

  delay(20);

  const bool twoAvailable = stream->available() == 2;
  ToonResultaat(F("available = 2"), twoAvailable);

  const bool peekCorrect = stream->peek() == 0x55;
  ToonResultaat(F("peek = eerste byte"), peekCorrect);

  const int firstByte = stream->read();
  const int secondByte = stream->read();
  const bool readCorrect = firstByte == 0x55 && secondByte == 0xAA;
  ToonResultaat(F("read = verstuurde bytes"), readCorrect);

  return written && receivedAfterFlush && twoAvailable && peekCorrect && readCorrect;
}

void TestUART() {
  bool gelukt = true;

  for (uint8_t channel = 0; channel < 4; channel++) {
    if (!TestUARTchannel(channel)) gelukt = false;
  }

  ToonResultaat(F("RESULTAAT UART"), gelukt);
}

// Keuze 3: 1-Wire via UART 0.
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

  GA_SERIAL.println(F("TEST: Extender_MAX14830_I2C"));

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

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);
  ToonResultaat(F("RESULTAAT"), gelukt);

  if (gelukt) {
    ShowHelp();
  }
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
