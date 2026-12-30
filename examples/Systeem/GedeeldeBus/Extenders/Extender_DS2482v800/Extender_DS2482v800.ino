// ============================================================================
// Extender: DS2482v800
// ============================================================================
// Test alle fases en de 1-Wire-functies van de DS2482v800, met een menu.
// Volledige 1-Wire-communicatie op IO0. IO0 tot IO7: alleen kiezen en een resetpuls.
// ============================================================================
// Aansluiten (DS2482-800-module, UNO R4):
//   VCC             -> 5V,
//   GND             -> GND,
//   SDA             -> SDA,
//   SCL             -> SCL,
//   AD0, AD1 en AD2 -> GND (adres 0x18),
//   IO0             -> DQ van de DS18B20.
//
// Aansluiten (DS18B20, UNO R4):
//   GND -> GND,
//   DQ  -> IO0 van de DS2482-800, met een weerstand van 4,7 kOhm naar 5V,
//   VDD -> 5V.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
// ============================================================================
// Configuratie:
//   src/Configuratie/Extenders/ConfigDS2482v800.h:  #define EXTENDER_DS2482_800_AANTAL 1
//                                                   #define I2C_ADDRESS_EXTENDER_DS2482_800_1 0x18
//   src/Configuratie/UserConfig.h:                  #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_DS2482_800_AANTAL == 0
  #error Zet EXTENDER_DS2482_800_AANTAL in src/Configuratie/Extenders/ConfigDS2482v800.h op minstens 1 voor deze test.
#endif

#if EXTENDER_DS2482_800_AANTAL == 1
ExtenderDS2482v800 extender(&Native, GedeeldeBusComponent::ONE_WIRE_DS2482v800, I2C_ADDRESS_EXTENDER_DS2482_800_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL);
#else
ExtenderDS2482v800 extender(&Native, GedeeldeBusComponent::ONE_WIRE_DS2482v800, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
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
  GA_SERIAL.println(F("3 = 1-Wire"));
  GA_SERIAL.println(F("4 = Afmelden"));
}

// Keuze 3: 1-Wire.
void TestOneWire() {
  const bool available = extender.ComponentBeschikbaarTijdensRuntime();
  ToonResultaat(F("ComponentBeschikbaarTijdensRuntime"), available);

  // Dezelfde bus via de functies van de library.
  const bool librarySelected = extender.selectChannel(0);
  ToonResultaat(F("selectChannel(0)"), librarySelected);
  GA_SERIAL.print(F("OneWireReset: "));
  const bool oneWireAanwezig = extender.OneWireReset();
  GA_SERIAL.println(oneWireAanwezig ? F("DEVICE") : F("GEEN DEVICE"));

  bool channelSelected = false;
  bool commandWritten = false;
  bool deviceSucceeded = false;

  if (oneWireAanwezig) {
    channelSelected = extender.ExtenderOneWireSelectChannel(0);
    ToonResultaat(F("ExtenderOneWireSelectChannel"), channelSelected);

    const bool searchReset = extender.ExtenderOneWireSearchReset();
    ToonResultaat(F("ExtenderOneWireSearchReset"), searchReset);

    uint8_t foundAddress[8] = {0};
    const bool found = extender.ExtenderOneWireSearch(foundAddress);
    ToonResultaat(F("ExtenderOneWireSearch"), found);

    const bool present = extender.ExtenderOneWireReset();
    ToonResultaat(F("ExtenderOneWireReset"), present);

    // 0x33 = READ ROM: de sensor stuurt zijn eigen adres terug. Dat moet gelijk zijn aan het gevonden adres.
    commandWritten = extender.ExtenderOneWireWriteByte(0x33);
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

    deviceSucceeded = channelSelected && searchReset && found && present && commandWritten && addressEqual;
  }

  // Daarna elk kanaal kiezen en zoeken of er een sensor antwoordt.
  bool allChannelsSelected = true;

  for (uint8_t channel = 0; channel < 8; channel++) {
    const bool selected = extender.ExtenderOneWireSelectChannel(channel);
    const bool sensorPresent = selected && extender.ExtenderOneWireReset();
    GA_SERIAL.print(F("IO"));
    GA_SERIAL.print(channel);
    GA_SERIAL.print(selected ? F(" kiezen: OK") : F(" kiezen: FOUT"));
    GA_SERIAL.println(sensorPresent ? F(", 1-Wire-sensor gevonden") : F(", geen 1-Wire-sensor"));

    if (!selected) allChannelsSelected = false;
  }

  if (!oneWireAanwezig && available && librarySelected && allChannelsSelected) {
    GA_SERIAL.println(F("RESULTAAT 1-Wire: NIET GETEST, geen 1-Wire-sensor op IO0"));
    return;
  }

  const bool succeeded = allChannelsSelected && deviceSucceeded;

  // Zoals een sensor: het resultaat van de toegang doorgeven aan de runtimecontrole.
  const bool accessSucceeded = extender.ResultaatComponentToegangTijdensRuntimeVerwerken(channelSelected && commandWritten);
  ToonResultaat(F("ResultaatComponentToegangTijdensRuntimeVerwerken"), accessSucceeded);

  ToonResultaat(F("RESULTAAT 1-Wire"), available && librarySelected && succeeded && accessSucceeded);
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

// Keuze 4.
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

  GA_SERIAL.println(F("TEST: Extender_DS2482v800"));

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

  if (gelukt) {
    gelukt = extender.selectChannel(0);
    ToonResultaat(F("selectChannel(0)"), gelukt);
  }

  if (gelukt) {
    const bool oneWireAanwezig = extender.OneWireReset();
    GA_SERIAL.print(F("OneWireReset: "));
    GA_SERIAL.println(oneWireAanwezig ? F("DEVICE") : F("GEEN DEVICE"));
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
      case '4': TestAfmelden(); break;
      default: break;
    }
  }
}
