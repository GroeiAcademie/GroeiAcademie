// ============================================================================
// Extender: PCA9685, test OE-pin bij uitval (T2-10)
// ============================================================================
// De OE-pin (EXTENDER_PCA9685_1_OE_PIN) zet alle 16 uitgangen in één keer uit, ook als de I2C-bus hangt.
// Werkwijze: laat de sketch lopen (LED brandt half), maak de PCA9685 los (SDA of voeding van de logica) tot hij uitgeschakeld is, en sluit hem daarna terug aan.
// Verwacht: OE-pin LOW zolang alles werkt; HIGH zodra de PCA9685 uitgeschakeld is; na herstel weer LOW.
// De OE-pin wordt exclusief geclaimd in GedeeldeBus; kies een vrije, ondersteunde boardpin.
//
// Aansluiten (PCA9685-module, adres 0x40, UNO R4):
//   GND  -> GND,
//   OE   -> D7 (EXTENDER_PCA9685_1_OE_PIN),
//   SCL  -> SCL,
//   SDA  -> SDA,
//   VCC  -> 5V,
//   V+   blijft los.
//
// Aansluiten (LED met weerstand van 220 Ω, PCA9685-module):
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
//   src/Configuratie/Extenders/ConfigPCA9685.h:  #define EXTENDER_PCA9685_1_OE_PIN 7
//   src/Configuratie/UserConfig.h:               #define DEBUG   (alleen voor de keuze Diagnose)
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_PCA9685_AANTAL != 1
  #error Zet EXTENDER_PCA9685_AANTAL in src/Configuratie/Extenders/ConfigPCA9685.h op 1 voor deze test.
#endif
#if !defined(EXTENDER_PCA9685_1_OE_PIN)
  #error Zet EXTENDER_PCA9685_1_OE_PIN op een vrije pin van het board voor deze test.
#endif

ExtenderPCA9685 extender(&Native, GedeeldeBusComponent::PWM_PCA9685, I2C_ADDRESS_EXTENDER_PCA9685_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL);

int vorigeOePin = -1;   // -1 = nog niets gemeld

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void ShowHelp() {
  GA_SERIAL.println();
  GA_SERIAL.println(F("Test: de OE-pin zet de LED uit wanneer de PCA9685 uitvalt, en weer aan na het herstel."));
  GA_SERIAL.println(F("Jij: maak SDA los en sluit SDA weer aan wanneer het gevraagd wordt. Kijk naar de LED."));
  GA_SERIAL.println(F("1 = Help"));
  GA_SERIAL.println(F("2 = Diagnose"));
  GA_SERIAL.println(F("3 = Meting"));
  GA_SERIAL.println(F("4 = Afmelden"));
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

// Keuze 3: de OE-pin volgen terwijl SDA losgemaakt en weer aangesloten wordt.
void TestMeasurement() {
  vorigeOePin = -1;
  bool switchedOff = false;
  bool recovered = false;
  unsigned long startMS = millis();

  while (!recovered && millis() - startMS < 60000UL) {
    extender.WriteExtenderPWM(0, 2048);   // met runtime-herstel (D042)
    const int oePin = digitalRead(EXTENDER_PCA9685_1_OE_PIN);

    if (oePin != vorigeOePin) {
      GA_SERIAL.print(extender.actief ? F("PCA9685 actief: ja, ") : F("PCA9685 actief: nee, "));

      if (oePin == HIGH) {
        GA_SERIAL.println(F("OE-pin HIGH: de LED is uit. Sluit SDA weer aan."));
        switchedOff = true;
      } else if (!switchedOff) {
        GA_SERIAL.println(F("OE-pin LOW: de LED brandt. Maak SDA los."));
      } else {
        GA_SERIAL.println(F("OE-pin LOW: de LED brandt. HERSTEL BEVESTIGD."));
        recovered = true;
      }

      vorigeOePin = oePin;
      startMS = millis();
    }

    delay(200);
  }

  ToonResultaat(F("RESULTAAT Meting"), recovered);
}

// Keuze 4.
void TestAfmelden() {
  bool gelukt = true;

  const bool extenderSignedOff = extender.afmelden();
  ToonResultaat(F("PCA9685 afmelden"), extenderSignedOff);

  ToonResultaat(F("RESULTAAT afmelden"), gelukt && extenderSignedOff);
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
  GA_SERIAL.println(F("TEST: Extender_PCA9685_Test_OE_Pin"));

  const bool gelukt = extender.aanmelden() && extender.controleren() && extender.inpluggen() && extender.activeren();
  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);
  ToonResultaat(F("PCA9685 aanmelden/controleren/inpluggen/activeren"), gelukt);

  if (gelukt) {
    ShowHelp();
  } else {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
  }
}

void loop() {
  if (extender.aangemeld && extender.ingeplugd && GA_SERIAL.available() > 0) {
    const char choice = static_cast<char>(GA_SERIAL.read());

    switch (choice) {
      case '1': ShowHelp(); break;
      case '2': TestDiagnose(); break;
      case '3': TestMeasurement(); break;
      case '4': TestAfmelden(); break;
      default: break;
    }
  }
}
