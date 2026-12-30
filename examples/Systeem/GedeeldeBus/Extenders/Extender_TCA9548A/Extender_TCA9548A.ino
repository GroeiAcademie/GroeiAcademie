// ============================================================================
// Extender: TCA9548A
// ============================================================================
// Test alle fases en het openen en sluiten van een kanaal van de TCA9548A, met een menu.
// Volledige communicatie op CH0. CH0 tot CH7: alleen openen en het kanaalregister teruglezen.
// Zet geen ander apparaat met adres 0x48 rechtstreeks op SDA en SCL van het board.
//
// Aansluiten (TCA9548A-module, UNO R4):
//   VIN  -> 5V,
//   GND  -> GND,
//   SDA  -> SDA,
//   SCL  -> SCL,
//   RST  -> 5V.
// De test kiest kanaal 0 (selectChannel(0)); op de kanalen hoeft niets aangesloten te zijn.
//
// Aansluiten (ADS1115-module, UNO R4), alleen voor keuze 3:
//   VDD       -> 5V,
//   GND       -> GND,
//   SCL       -> SC0 van de TCA9548A,
//   SDA       -> SD0 van de TCA9548A,
//   ADDR      -> GND (adres 0x48),
//   ALRT      blijft los,
//   A0 tot A3 blijven los.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32: SDA=GPIO21, SCL=GPIO22.
//   ESP32-S3 ARDI-32: SDA=GPIO38, SCL=GPIO39; ESP32-S3 DEV: SDA=GPIO8, SCL=GPIO9.
//   RP2040 Cytron Maker UNO: SDA=GPIO20, SCL=GPIO21.
//   STM32 F401RE Nucleo: SDA=PB9, SCL=PB8.
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigTCA9548A.h:  #define EXTENDER_TCA9548A_AANTAL 1
//   src/Configuratie/Extenders/ConfigTCA9548A.h:  #define I2C_ADDRESS_EXTENDER_TCA9548A_1 0x70
//   src/Configuratie/UserConfig.h:                #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_TCA9548A_AANTAL == 0
  #error Zet EXTENDER_TCA9548A_AANTAL in src/Configuratie/Extenders/ConfigTCA9548A.h op minstens 1 voor deze test.
#endif

#if EXTENDER_TCA9548A_AANTAL == 1
ExtenderTCA9548A extender(&Native, GedeeldeBusComponent::I2C_MULTIPLEXER_TCA9548A, I2C_ADDRESS_EXTENDER_TCA9548A_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_TCA9548A_1_RESET);
#else
ExtenderTCA9548A extender(&Native, GedeeldeBusComponent::I2C_MULTIPLEXER_TCA9548A, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
#endif

// Het I2C-apparaat op kanaal 0: een ADS1115 op adres 0x48.
HardwareResourceTypeI2C channelDevice(&extender, GedeeldeBusComponent::ADC_ADS1115, 0x48, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, HardwareResourceToegang::GEDEELD, 0);

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Kanalen openen en sluiten"));
  GA_SERIAL.println(F("4 = Afmelden"));
}

// Keuze 3: kanaal 0 openen en sluiten, daarna alle kanalen.
void TestChannel() {
  const bool available = extender.ComponentBeschikbaarTijdensRuntime();
  ToonResultaat(F("ComponentBeschikbaarTijdensRuntime"), available);

  // Kanaal 0 openen zoals het FrameWork dat voor een sensor doet: de ADS1115 moet antwoorden.
  const bool opened = extender.SelectAccessForChild(&channelDevice);
  ToonResultaat(F("SelectAccessForChild"), opened);
  Wire.beginTransmission(0x48);
  const bool deviceFound = Wire.endTransmission() == 0;
  if (deviceFound) {
    ToonResultaat(F("ADS1115 antwoordt op kanaal 0"), true);
  } else {
    GA_SERIAL.println(F("ADS1115 op kanaal 0: niet aangesloten"));
  }

  // Kanaal 0 sluiten: de ADS1115 mag niet meer antwoorden.
  extender.ReleaseAccessForChild(&channelDevice);
  Wire.beginTransmission(0x48);
  const bool deviceClosed = Wire.endTransmission() != 0;
  if (deviceFound || !deviceClosed) ToonResultaat(F("ReleaseAccessForChild, ADS1115 antwoordt niet meer"), deviceClosed);

  // Zoals een sensor: het resultaat van de toegang doorgeven aan de runtimecontrole.
  const bool accessSucceeded = extender.ResultaatComponentToegangTijdensRuntimeVerwerken(opened);
  ToonResultaat(F("ResultaatComponentToegangTijdensRuntimeVerwerken"), accessSucceeded);

  // Hetzelfde kanaal via de functies van de library.
  const bool librarySelected = extender.selectChannel(0);
  ToonResultaat(F("selectChannel(0)"), librarySelected);
  extender.ReleaseAccessForChild(&channelDevice);

  // Daarna elk kanaal openen en het kanaalregister van de chip teruglezen.
  bool allChannelsOpened = true;

  for (uint8_t channel = 0; channel < 8; channel++) {
    const bool selected = extender.selectChannel(channel);
    const bool registerRead = Wire.requestFrom(extender.adres, static_cast<uint8_t>(1)) == 1;
    const uint8_t channelRegister = registerRead ? static_cast<uint8_t>(Wire.read()) : 0;
    const bool channelCorrect = selected && registerRead && channelRegister == static_cast<uint8_t>(1U << channel);
    GA_SERIAL.print(F("CH"));
    GA_SERIAL.print(channel);
    GA_SERIAL.println(channelCorrect ? F(" openen: OK") : F(" openen: FOUT"));

    if (!channelCorrect) allChannelsOpened = false;
  }

  extender.ReleaseAccessForChild(&channelDevice);

  const bool gelukt = available && allChannelsOpened && opened && deviceClosed && accessSucceeded && librarySelected;

  if (gelukt && !deviceFound) {
    GA_SERIAL.println(F("RESULTAAT kanaal: NIET GETEST, geen ADS1115 op kanaal 0"));
  } else {
    ToonResultaat(F("RESULTAAT kanaal"), gelukt);
  }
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

  GA_SERIAL.println(F("TEST: Extender_TCA9548A"));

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
      case '3': TestChannel(); break;
      case '4': TestAfmelden(); break;
      default: break;
    }
  }
}
