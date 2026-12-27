// ============================================================================
// Sturing: L293D_MCP23S17_Digitaal_HardwareTest
// ============================================================================
// Test een gelijkstroommotor via de L293D: draairichting, zonder snelheidsregeling (geen PWM).
// Sluit de motor nooit rechtstreeks aan op een Extender of op een pin van het board.
// Laat de motor vrij draaien en maak nooit een draad van de motor los of vast onder spanning.
// Hou een schakelaar in de motorvoeding bij de hand: valt de Extender weg, dan werkt STOP niet meer.
//
// Aansluiten (L293D, losse chip met 16 pinnen, UNO R4):
//   IN1 (pin 2)              -> GPA0 van de MCP23S17,
//   IN2 (pin 7)              -> GPA1 van de MCP23S17,
//   1,2EN (pin 1)            -> 5V (altijd aan),
//   OUT1 (pin 3)             -> eerste draad van de motor,
//   OUT2 (pin 6)             -> tweede draad van de motor,
//   VCC1 (pin 16)            -> 5V,
//   VCC2 (pin 8)             -> motorvoeding +,
//   GND (pin 4, 5, 12 en 13) -> GND en motorvoeding -.
//   Bij een module of shield: volg de namen IN1, IN2, EN, OUT1 en OUT2 op de print.
//
// Aansluiten (MCP23S17-module, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   CS           -> D10 (EXTENDER_MCP23S17_1_CS_PIN),
//   SCK          -> D13,
//   SI           -> D11 (MOSI),
//   SO           -> D12 (MISO),
//   A0, A1 en A2 -> GND,
//   RESET        -> 5V (altijd hoog),
//   INTA         blijft los,
//   INTB         blijft los,
//   GPA0         -> IN1 van de L293D,
//   GPA1         -> IN2 van de L293D.
//
// MOSI, MISO en SCK op andere boards:
//   ESP32 D1 UNO R32:         MOSI = GPIO23, MISO = GPIO19, SCK = GPIO18
//   ESP32-S3 ARDI-32 en DEV:  MOSI = GPIO11, MISO = GPIO13, SCK = GPIO12
//   RP2040 Cytron Maker UNO:  MOSI = GPIO11, MISO = GPIO12, SCK = GPIO10
//   STM32 F401RE Nucleo:      MOSI = PA7,    MISO = PA6,    SCK = PA5
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigMCP23S17.h:  #define EXTENDER_MCP23S17_AANTAL 1
//                                                 #define EXTENDER_MCP23S17_1_CS_PIN HardwareResourcePin::NP_D10
//   src/Configuratie/Sturingen/ConfigL293D.h:     #define STURING_L293D_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>
#if STURING_L293D_AANTAL == 0
  #error Zet STURING_L293D_AANTAL in src/Configuratie/Sturingen/ConfigL293D.h op minstens 1 voor deze test.
#endif
#if EXTENDER_MCP23S17_AANTAL == 0
  #error Activeer MCP23S17 voor deze volledig digitale test.
#endif

ExtenderMCP23S17* extenderMCP23S17 = nullptr;
L293D* l293d = nullptr;

DCmotorBesturing* motorBesturing = nullptr;

bool testActief = false;
bool startGelukt = false;
bool testGestopt = false;
String invoer;
uint8_t testStap = 0;
uint8_t testFase = 0;
unsigned long testStartMS = 0;

void toonStartInstructies() {
  GA_SERIAL.println(F("HARDWARETEST: Sturing_L293D_MCP23S17_Digitaal_HardwareTest"));
  GA_SERIAL.println(F("BEGELEIDE DC-MOTORTEST. Zet de motor stevig vast en houd bewegende onderdelen vrij."));
  GA_SERIAL.println(F("Volledige digitale aansturing (4095), zonder snelheidsregeling."));
  GA_SERIAL.println(F("Elke beweging start pas na '1' + Enter. STOP + Enter schakelt de IN1/IN2 LOW."));
  GA_SERIAL.println(F("Controleer de beweging fysiek; een geslaagde functieaanroep bewijst geen motorbeweging."));
}

void toonTestInstructies() {
  GA_SERIAL.println();
  switch (testStap) {
    case 0: GA_SERIAL.println(F("TEST 1: StelDraairichtingEnSnelheidIn(vooruit,4095), StartMotor. Verwacht: circa 2 seconden in beginrichting.")); break;
    case 1: GA_SERIAL.println(F("TEST 2: StelSnelheidIn(4095), BeweegVooruit. Verwacht: circa 2 seconden vooruit.")); break;
    case 2: GA_SERIAL.println(F("TEST 3: StelSnelheidIn(4095), BeweegAchteruit. Verwacht: circa 2 seconden achteruit.")); break;
    case 3: GA_SERIAL.println(F("TEST 4: PauzeerMotor en HervatMotor. Eerst 0,8 seconde bewegen, dan wachten op 1 voor hervatten.")); break;
    case 4: GA_SERIAL.println(F("TEST 5: DraairichtingOmkeren terwijl motor gestopt is, daarna StartMotor. Verwacht: omgekeerde draairichting.")); break;
    case 5: GA_SERIAL.println(F("TEST 6: StelSnelheidIn tijdens beweging. Verwacht: na 0,8 seconde digitale aansturing blijft maximaal.")); break;
    default: GA_SERIAL.println(F("ALLE DC-MOTORFUNCTIES AANGEROEPEN. Controleer zelf het fysieke resultaat.")); return;
  }
  GA_SERIAL.println(F("Controleer de motorruimte. Typ 1 + Enter om deze test te starten."));
}

void toonFunctieResultaat(bool ok) { GA_SERIAL.println(ok ? F("FUNCTIEAANROEP: OK (geen toerental- of positiefeedback)") : F("FUNCTIEAANROEP: FOUT")); }

void rondTestAf(bool ok) {
  motorBesturing->StopMotor();
  GA_SERIAL.println(F("MOTOR: STOP aangeroepen; IN1/IN2 LOW gevraagd."));
  toonFunctieResultaat(ok);
  testActief = false;

  if (!ok) {
    testGestopt = true;
    GA_SERIAL.println(F("TEST GESTOPT NA FOUT. Controleer hardware en herstart Arduino."));
    return;
  }

  ++testStap;
  toonTestInstructies();
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Sturing_L293D_MCP23S17_Digitaal_HardwareTest"));
  extenderMCP23S17 = GedeeldeBusNewComponent<ExtenderMCP23S17>(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23S17, EXTENDER_MCP23S17_1_CS_PIN, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI);
  if (extenderMCP23S17 != nullptr) l293d = GedeeldeBusNewComponent<L293D>(extenderMCP23S17, 0, 1);
  if (l293d != nullptr) motorBesturing = new DCmotorBesturing(*l293d);
  startGelukt = l293d != nullptr && motorBesturing != nullptr;
  if (startGelukt) motorBesturing->StopMotor();
  GA_SERIAL.println(startGelukt ? F("LEVENSCYCLUS: OK. BEGINSTATUS: MOTOR GESTOPT.") : F("LEVENSCYCLUS: FOUT. GEEN TEST UITVOEREN."));
  toonStartInstructies();
  if (startGelukt) toonTestInstructies();
}

void loop() {
  if (GA_SERIAL.available()) {
    invoer = GA_SERIAL.readStringUntil('\n');
    invoer.trim();
    invoer.toUpperCase();
    if (invoer == "STOP") {
      if (startGelukt) motorBesturing->StopMotor();
      testActief = false;
      testGestopt = true;
      GA_SERIAL.println(F("STOP: IN1/IN2 LOW. Herstart Arduino voor een nieuwe test."));
      return;
    }
    if (invoer == "1" && startGelukt && !testGestopt) {
      if (testActief && testStap == 3 && testFase == 1) {
        const bool ok = motorBesturing->HervatMotor();
        GA_SERIAL.println(F("HervatMotor(): oude richting en PWM opnieuw gevraagd."));
        toonFunctieResultaat(ok);

        if (!ok) {
          rondTestAf(false);
          return;
        }

        testFase = 2;
        testStartMS = millis();
        return;
      }

      if (testActief) {
        GA_SERIAL.println(F("TEST BEZIG. Wacht op automatische stop of typ STOP."));
        return;
      }

      if (testStap >= 6) {
        toonTestInstructies();
        return;
      }

      GA_SERIAL.print(F("START TEST ")); GA_SERIAL.println(testStap + 1);
      bool ok = false;
      switch (testStap) {
        case 0: ok = motorBesturing->StelDraairichtingEnSnelheidIn(true, 4095) && motorBesturing->StartMotor(); break;
        case 1: ok = motorBesturing->StelSnelheidIn(4095) && motorBesturing->BeweegVooruit(); break;
        case 2: ok = motorBesturing->StelSnelheidIn(4095) && motorBesturing->BeweegAchteruit(); break;
        case 3: ok = motorBesturing->StelDraairichtingEnSnelheidIn(true, 4095) && motorBesturing->StartMotor(); break;
        case 4: ok = motorBesturing->StelDraairichtingEnSnelheidIn(true, 4095) && motorBesturing->DraairichtingOmkeren() && motorBesturing->StartMotor(); break;
        case 5: ok = motorBesturing->StelDraairichtingEnSnelheidIn(true, 4095) && motorBesturing->StartMotor(); break;
      }

      if (!ok) {
        rondTestAf(false);
        return;
      }

      testActief = true;
      testFase = 0;
      testStartMS = millis();
      GA_SERIAL.println(F("FUNCTIEAANROEP: OK. Beweging heeft een automatische stoptijd."));
      return;
    }
    GA_SERIAL.println(F("Geen geldige opdracht. Typ 1 + Enter, of STOP + Enter."));
  }
  if (!testActief) return;
  const unsigned long verstreken = millis() - testStartMS;
  if (testStap == 3 && testFase == 1) return;
  if (testStap == 3 && testFase == 0 && verstreken >= 4095UL) {
    const bool ok = motorBesturing->PauzeerMotor();
    GA_SERIAL.println(F("PauzeerMotor(): IN1/IN2 LOW, richting/snelheid intern bewaard."));
    toonFunctieResultaat(ok);

    if (!ok) {
      rondTestAf(false);
      return;
    }

    testFase = 1;
    GA_SERIAL.println(F("Motor is gepauzeerd. Typ 1 + Enter om de bewaarde beweging te hervatten."));
    return;
  }
  if (testStap == 5 && testFase == 0 && verstreken >= 4095UL) {
    const bool ok = motorBesturing->StelSnelheidIn(4095);
    GA_SERIAL.println(F("StelSnelheidIn(4095): digitale volledige aansturing opnieuw gevraagd, fysieke snelheid onbekend."));
    toonFunctieResultaat(ok);

    if (!ok) {
      rondTestAf(false);
      return;
    }

    testFase = 2;
  }
  if (verstreken >= 2000UL) rondTestAf(true);
}
