// ============================================================================
// Extender: PCA9685
// ============================================================================
// Test alle fases en PWM van de PCA9685, met een menu.
// Keuze 5 zet alle uitgangen uit: de LED moet dan uitgaan.
// Keuze 3 zet elke uitgang even half aan: sluit alleen de LED aan, geen motor.
//
// Aansluiten (PCA9685-module, adres 0x40, UNO R4):
//   GND  -> GND,
//   OE   blijft los,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   VCC  -> 5V,
//   V+   blijft los.
//
// Aansluiten (LED met weerstand van 220 Ω, PCA9685-module), alleen voor keuze 3 en 4:
//   PWM van uitgang 0 -> weerstand -> lange poot van de LED, korte poot van de LED -> GND.
//
// SDA en SCL op andere boards:
//   UNO R4 Minima/WiFi: fysieke SDA- en SCL-header (bij R4 Minima ook A4=SDA, A5=SCL); UNO Q: board-SDA/SCL.
//   ESP32 D1 UNO R32: SDA=GPIO21, SCL=GPIO22.
//   ESP32-S3 ARDI-32: SDA=GPIO38, SCL=GPIO39; DEV: SDA=GPIO8, SCL=GPIO9.
//   RP2040 Cytron Maker UNO: SDA=GPIO20, SCL=GPIO21 (ook Maker/Grove 6).
//   STM32 F401RE Nucleo: SDA=PB9, SCL=PB8.
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigPCA9685.h:  #define EXTENDER_PCA9685_AANTAL 1
//   src/Configuratie/Extenders/ConfigPCA9685.h:  #define I2C_ADDRESS_EXTENDER_PCA9685_1 0x40
//   src/Configuratie/UserConfig.h:               #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_PCA9685_AANTAL == 0
  #error Zet EXTENDER_PCA9685_AANTAL in src/Configuratie/Extenders/ConfigPCA9685.h op minstens 1 voor deze test.
#endif

#if EXTENDER_PCA9685_AANTAL == 1
ExtenderPCA9685 extender(&Native, GedeeldeBusComponent::PWM_PCA9685, I2C_ADDRESS_EXTENDER_PCA9685_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL);
#else
ExtenderPCA9685 extender(&Native, GedeeldeBusComponent::PWM_PCA9685, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0);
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
  GA_SERIAL.println(F("3 = PWM-uitgangen aan- en uitzetten"));
  GA_SERIAL.println(F("4 = LED half aan, met herstel na een losse draad"));
  GA_SERIAL.println(F("5 = Afmelden"));
}

// Heeft de tester een toets ingedrukt? Het regeleinde van de Serial Monitor telt niet mee.
bool StopRequested() {
  while (GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());
    if (choice != '\r' && choice != '\n') return true;
  }

  return false;
}

// Keuze 3: PWM op uitgang 0, daarna alle uitgangen.
void TestPWM() {
  const bool available = extender.ComponentBeschikbaarTijdensRuntime();
  ToonResultaat(F("ComponentBeschikbaarTijdensRuntime"), available);

  uint16_t frequency = 0;
  const bool frequencyRead = extender.ReadExtenderPWMFrequency(frequency);
  ToonResultaat(F("ReadExtenderPWMFrequency"), frequencyRead);
  GA_SERIAL.print(F("PWM-frequentie (Hz): "));
  GA_SERIAL.println(frequency);

  const bool halfWritten = extender.WriteExtenderPWM(static_cast<uint8_t>(ExtenderPCA9685::ExtenderPins::EP_PWM0), 2048);
  ToonResultaat(F("WriteExtenderPWM 2048, half aan"), halfWritten);
  delay(1000);

  const bool offWritten = extender.WriteExtenderPWM(static_cast<uint8_t>(ExtenderPCA9685::ExtenderPins::EP_PWM0), 0);
  ToonResultaat(F("WriteExtenderPWM 0, uit"), offWritten);
  delay(1000);

  // Daarna elke uitgang: half aan, het register teruglezen en weer uit.
  bool allOutputsCorrect = true;

  for (uint8_t output = 0; output < 16; output++) {
    uint16_t onTime = 0;
    uint16_t offTime = 0;
    const bool outputWritten = extender.WriteExtenderPWM(output, 2048);
    const bool outputRead = extender.getPWM(output, &onTime, &offTime) == 0 && onTime == 0 && offTime == 2048;
    const bool outputOff = extender.WriteExtenderPWM(output, 0);
    const bool outputCorrect = outputWritten && outputRead && outputOff;
    GA_SERIAL.print(F("PWM"));
    GA_SERIAL.print(output);
    GA_SERIAL.println(outputCorrect ? F(", register: OK") : F(", register: FOUT"));

    if (!outputCorrect) allOutputsCorrect = false;
  }

  // Dezelfde uitgang via de functie van de library. Ze blijft half aan: keuze 5 zet ze uit via StopSturing().
  const bool librarySucceeded = extender.setPWM(0, 0, 0) == 0 && extender.setPWM(0, 0, 2048) == 0;
  ToonResultaat(F("setPWM"), librarySucceeded);

  // Zoals een sensor: het resultaat van de toegang doorgeven aan de runtimecontrole.
  const bool accessSucceeded = extender.ResultaatComponentToegangTijdensRuntimeVerwerken(librarySucceeded);
  ToonResultaat(F("ResultaatComponentToegangTijdensRuntimeVerwerken"), accessSucceeded);

  ToonResultaat(F("RESULTAAT PWM"), available && frequencyRead && halfWritten && offWritten && allOutputsCorrect && librarySucceeded && accessSucceeded);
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

// Keuze 5.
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

  GA_SERIAL.println(F("TEST: Extender_PCA9685"));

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

  if (gelukt) gelukt = (extender.setPWM(0, 0, 0) == 0);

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
      case '3': TestPWM(); break;
      case '4':
        GA_SERIAL.println(F("De LED brandt half. Maak SDA los tot CRITICAL: GB400 verschijnt. Sluit SDA dan weer aan: er moet HERSTEL: OK verschijnen. Druk een toets om te stoppen."));
        // Runtime-herstel bij een eigen oproep van de library: zelf ComponentBeschikbaarTijdensRuntime() en
        // ResultaatComponentToegangTijdensRuntimeVerwerken() oproepen. Dan herstelt de PCA9685 vanzelf na een los contact.
        while (!StopRequested()) {
          const bool wasActive = extender.actief;
          if (!extender.ComponentBeschikbaarTijdensRuntime()) continue;
          const bool gelukt = (extender.setPWM(0, 0, 2048) == 0);
          extender.ResultaatComponentToegangTijdensRuntimeVerwerken(gelukt);
          if (!wasActive) ToonResultaat(F("HERSTEL"), gelukt);
          delay(1000);
        }
        
        break;
      case '5': TestAfmelden(); break;
      default: break;
    }
  }
}
