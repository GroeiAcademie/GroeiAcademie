// ============================================================================
// Sturing: ULN2003_PCF8575_HardwareTest
// ============================================================================
// Test een 28BYJ-48-stappenmotor via de ULN2003.
// Laat de motor vrij draaien en maak nooit een draad van de motor los of vast onder spanning.
// De HIGH van een PCF8575 is zwak: draait de motor niet, gebruik dan de SN74AHCT125N hieronder.
// Bij een board van 3,3V (ESP32, RP2040, STM32): gebruik een niveauomzetter op SDA en SCL.
//
// Aansluiten (ULN2003-module, UNO R4):
//   IN1          -> P00 van de PCF8575,
//   IN2          -> P01 van de PCF8575,
//   IN3          -> P02 van de PCF8575,
//   IN4          -> P03 van de PCF8575,
//   +            -> + van een externe voeding van 5V,
//   -            -> - van de externe voeding, en GND,
//   motorstekker -> 28BYJ-48-stappenmotor.
//
// Aansluiten (PCF8575-module, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   A0, A1 en A2 -> GND (adres 0x20),
//   INT          blijft los,
//   P00          -> IN1 van de ULN2003,
//   P01          -> IN2 van de ULN2003,
//   P02          -> IN3 van de ULN2003,
//   P03          -> IN4 van de ULN2003.
//
// Aansluiten (SN74AHCT125N, DIP-14, alleen als de motor niet draait):
//   1A (pin 2)               -> P00 van de PCF8575 (in plaats van IN1 van de ULN2003),
//   2A (pin 5)               -> P01 van de PCF8575 (in plaats van IN2 van de ULN2003),
//   3A (pin 9)               -> P02 van de PCF8575 (in plaats van IN3 van de ULN2003),
//   4A (pin 12)              -> P03 van de PCF8575 (in plaats van IN4 van de ULN2003),
//   1Y (pin 3)               -> IN1 van de ULN2003,
//   2Y (pin 6)               -> IN2 van de ULN2003,
//   3Y (pin 8)               -> IN3 van de ULN2003,
//   4Y (pin 11)              -> IN4 van de ULN2003,
//   VCC (pin 14)             -> 5V,
//   GND (pin 7)              -> GND,
//   /OE (pin 1, 4, 10 en 13) -> samen via een weerstand van 10 kOhm naar 5V, en via een schakelaar naar GND.
//   Zet ook een weerstand van 10 kOhm tussen elke ingang IN1 tot IN4 van de ULN2003 en GND.
//   Laat de schakelaar open bij het opstarten. Sluit hem pas na "LEVENSCYCLUS: OK" in de Serial Monitor.
//   Open hem weer voor je reset of uitschakelt.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigPCF8575.h:  #define EXTENDER_PCF8575_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_PCF8575_1 0x20
//   src/Configuratie/Sturingen/ConfigULN2003.h:  #define STURING_ULN2003_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>
#if STURING_ULN2003_AANTAL == 0
  #error Zet STURING_ULN2003_AANTAL in src/Configuratie/Sturingen/ConfigULN2003.h op minstens 1 voor deze test.
#endif
#if EXTENDER_PCF8575_AANTAL == 0
  #error Zet EXTENDER_PCF8575_AANTAL in src/Configuratie/Extenders/ConfigPCF8575.h op minstens 1 voor deze test.
#endif

ExtenderPCF8575* extenderPCF8575 = nullptr;
ULN2003* uln2003 = nullptr;

StappenmotorBesturing* motorBesturing = nullptr;

bool testActief = false;
bool startGelukt = false;
bool testGestopt = false;
String invoer;
uint8_t testStap = 0;
uint8_t testFase = 0;
uint16_t stappenGedaan = 0;
unsigned long testStartMS = 0;
unsigned long laatsteStapMS = 0;

void toonStartInstructies() {
  GA_SERIAL.println(F("HARDWARETEST: Sturing_ULN2003_PCF8575_HardwareTest"));
  GA_SERIAL.println(F("BEGELEIDE STAPPENMOTORTEST. Sluit de motor veilig aan en maak het mechanisme vrij."));
  GA_SERIAL.println(F("Bij ULN2003 stopt STOP de stapcommando's; schakel de motorvoeding uit voordat je bedrading wijzigt."));
  GA_SERIAL.println(F("Elke stap start pas na '1' + Enter. STOP + Enter onderbreekt de test."));
  GA_SERIAL.println(F("Controleer de beweging fysiek; een geslaagde functieaanroep bewijst geen motorbeweging."));
}

void toonTestInstructies() {
  GA_SERIAL.println();
  switch (testStap) {
    case 0: GA_SERIAL.println(F("TEST 1: StartMotor + VoerEenStapUit. Verwacht: een stap; markeer de motoras om kleine beweging te herkennen.")); break;
    case 1: GA_SERIAL.println(F("TEST 2: StartMotor + VoerMeerdereStappenUit(4). Verwacht: vier stappen; markeer de motoras om kleine beweging te herkennen.")); break;
    case 2: GA_SERIAL.println(F("TEST 3: DraairichtingOmkeren + 80 losse motorstappen. Verwacht: beweging in de andere draairichting, met tussenpozen.")); break;
    case 3: GA_SERIAL.println(F("TEST 4: StartMotor, stappen, PauzeerMotor, HervatMotor, resterende stappen. Verwacht: beweging - stilstand - beweging.")); break;
    default: GA_SERIAL.println(F("ALLE STAPPENMOTORFUNCTIES AANGEROEPEN. Controleer zelf het fysieke resultaat.")); return;
  }
  GA_SERIAL.println(F("Controleer de ruimte rond de motor. Typ 1 + Enter om deze test te starten."));
}

void toonFunctieResultaat(bool ok) { GA_SERIAL.println(ok ? F("FUNCTIEAANROEP: OK (geen bevestiging van fysieke beweging)") : F("FUNCTIEAANROEP: FOUT")); }

void rondTestAf(bool ok) {
  motorBesturing->StopMotor();
  GA_SERIAL.println(F("MOTOR: STOP aangeroepen. De motor krijgt geen nieuwe stappen."));
  toonFunctieResultaat(ok);
  testActief = false;

  if (!ok) {
    testGestopt = true;
    GA_SERIAL.println(F("TEST GESTOPT NA FOUT. Controleer hardware, herstart Arduino."));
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
  GA_SERIAL.println(F("TEST: Sturing_ULN2003_PCF8575_HardwareTest"));
  extenderPCF8575 = GedeeldeBusNewComponent<ExtenderPCF8575>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8575, I2C_ADDRESS_EXTENDER_PCF8575_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8575_1_INT);
  if (extenderPCF8575 != nullptr) uln2003 = GedeeldeBusNewComponent<ULN2003>(extenderPCF8575, 0, 1, 2, 3);
  if (uln2003 != nullptr) motorBesturing = new StappenmotorBesturing(*uln2003);
  startGelukt = uln2003 != nullptr && motorBesturing != nullptr;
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
      GA_SERIAL.println(F("NOODSTOP: geen nieuwe stappen. Controleer of de aandrijving veilig is; herstart Arduino om opnieuw te testen."));
      return;
    }
    if (invoer == "1" && startGelukt && !testGestopt) {
      if (testActief && testStap == 3 && testFase == 1) {
        const bool ok = motorBesturing->HervatMotor();
        GA_SERIAL.println(F("HervatMotor(): uitvoering gevraagd, resterende motorstappen volgen."));
        toonFunctieResultaat(ok);

        if (!ok) {
          rondTestAf(false);
          return;
        }

        testFase = 2;
        laatsteStapMS = millis();
        return;
      }

      if (testActief) {
        GA_SERIAL.println(F("TEST BEZIG. Gebruik STOP voor een onderbreking."));
        return;
      }

      if (testStap >= 4) {
        toonTestInstructies();
        return;
      }

      GA_SERIAL.print(F("START TEST ")); GA_SERIAL.println(testStap + 1);
      testStartMS = millis();
      laatsteStapMS = millis();
      stappenGedaan = 0;
      testFase = 0;
      bool ok = motorBesturing->StartMotor();
      if (ok && testStap == 0) ok = motorBesturing->VoerEenStapUit();
      if (ok && testStap == 1) ok = motorBesturing->VoerMeerdereStappenUit(4);
      if (ok && testStap == 2) ok = motorBesturing->DraairichtingOmkeren();

      if (!ok) {
        rondTestAf(false);
        return;
      }

      testActief = true;
      GA_SERIAL.println(F("FUNCTIEAANROEP: OK. Test loopt; de motor wordt nadien gestopt."));
      return;
    }
    GA_SERIAL.println(F("Geen geldige opdracht. Typ 1 + Enter voor de aangekondigde test, of STOP + Enter."));
  }
  if (!testActief) return;
  const unsigned long nu = millis();

  if (testStap < 2) {
    if (nu - testStartMS >= 2000UL) rondTestAf(true);
    return;
  }

  if (testStap == 2) {
    if (nu - laatsteStapMS < 50UL) return;
    laatsteStapMS = nu;

    if (!motorBesturing->VoerEenStapUit()) {
      rondTestAf(false);
      return;
    }

    if (++stappenGedaan >= 80) rondTestAf(true);
    return;
  }
  if (testStap == 3 && testFase == 1) return;
  if (nu - laatsteStapMS < 50UL) return;
  laatsteStapMS = nu;

  if (!motorBesturing->VoerEenStapUit()) {
    rondTestAf(false);
    return;
  }

  ++stappenGedaan;
  if (testFase == 0 && stappenGedaan == 30) {
    const bool ok = motorBesturing->PauzeerMotor();
    GA_SERIAL.println(F("PauzeerMotor(): stappen onderbroken; reeds uitgevoerde stappen zijn niet fysiek gemeten."));
    toonFunctieResultaat(ok);

    if (!ok) {
      rondTestAf(false);
      return;
    }

    testFase = 1;
    GA_SERIAL.println(F("Motor staat stil. Typ 1 + Enter om de resterende 50 stappen te hervatten."));
  }
  if (testFase == 2 && stappenGedaan >= 80) rondTestAf(true);
}
