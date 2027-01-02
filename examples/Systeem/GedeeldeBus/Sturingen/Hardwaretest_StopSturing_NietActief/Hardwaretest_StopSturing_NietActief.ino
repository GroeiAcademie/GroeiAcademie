// ============================================================================
// Sturing: StopSturing_NietActief
// ============================================================================
// Test of een geweigerde sturing de pinnen van een andere sturing ongemoeid laat, en of een mislukte activering veilig eindigt.
// Drie delen na elkaar: relais, A4988 en WS2812. Elk deel test twee objecten op dezelfde pinnen.
//
// Aansluiten (relais en A4988, UNO R4):
//   D3, D4, D5 en D7 blijven los: de ino leest de pinnen zelf na.
//
// Aansluiten (WS2812-matrix, UNO R4):
//   DIN (niet DOUT) -> D6,
//   +5V             -> + van een externe voeding van 5V,
//   GND             -> - van de externe voeding, en GND.
//
// Configuratie:
//   src/Configuratie/UserConfig.h:              #define GEDEELDE_BUS_FOUTINJECTIE 1
//   src/Configuratie/Sturingen/ConfigA4988.h:   #define STURING_A4988_AANTAL 1
//   src/Configuratie/Sturingen/ConfigRelais.h:  #define STURING_RELAIS_AANTAL 1
//   src/Configuratie/Sturingen/ConfigWS2812.h:  #define STURING_WS2812_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>

#if !GEDEELDE_BUS_FOUTINJECTIE
  #error Zet GEDEELDE_BUS_FOUTINJECTIE op 1 in UserConfig.h voor deze test (testingang).
#endif

#if STURING_A4988_AANTAL == 0
  #error Zet STURING_A4988_AANTAL in src/Configuratie/Sturingen/ConfigA4988.h op minstens 1 voor deze test.
#endif

#if STURING_RELAIS_AANTAL == 0
  #error Zet STURING_RELAIS_AANTAL in src/Configuratie/Sturingen/ConfigRelais.h op minstens 1 voor deze test.
#endif

#if STURING_WS2812_AANTAL == 0
  #error Zet STURING_WS2812_AANTAL in src/Configuratie/Sturingen/ConfigWS2812.h op minstens 1 voor deze test.
#endif

const uint8_t relaisPin = NativeArduinoPinVan(HardwareResourcePin::NP_D7);
const uint8_t stepPin = NativeArduinoPinVan(HardwareResourcePin::NP_D3);
const uint8_t enablePin = NativeArduinoPinVan(HardwareResourcePin::NP_D5);

// Telt hoe vaak StopSturing() opgeroepen wordt. Aan de pinnen alleen zie je dat niet: Activeren() zet ze zelf ook al veilig.
uint8_t stopCount = 0;

struct CountingA4988 : A4988 {
  using A4988::A4988;

  void StopSturing() override {
    stopCount++;
    A4988::StopSturing();
  }
};

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

// Een vraag aan de tester. true = ja.
bool AskTester(const __FlashStringHelper* question) {
  GA_SERIAL.println(question);
  GA_SERIAL.println(F("1 = Ja, 2 = Neen"));

  while (true) {
    const char choice = static_cast<char>(GA_SERIAL.read());

    if (choice == '1') {
      return true;
    }

    if (choice == '2') {
      return false;
    }

    yield();
  }
}

// Relais B vraagt de pin van relais A. Relais A moet aan blijven.
bool TestRelais() {
  GA_SERIAL.println(F("--- Relais ---"));
  Relais* relaisA = GedeeldeBusNewComponent<Relais>(&Native, static_cast<uint8_t>(HardwareResourcePin::NP_D7), HIGH);
  const bool started = relaisA != nullptr && relaisA->setRelayStatusOnOff(true) && digitalRead(relaisPin) == HIGH;
  ToonResultaat(F("Relais A aan, D7 is HIGH"), started);

  if (!started) {
    return false;
  }

  GA_SERIAL.println(F("Hieronder hoort FATAL: GB101 te komen."));
  Relais* relaisB = GedeeldeBusNewComponent<Relais>(&Native, static_cast<uint8_t>(HardwareResourcePin::NP_D7), HIGH);
  const bool refused = relaisB == nullptr;
  ToonResultaat(F("Relais B geweigerd"), refused);

  const bool untouched = digitalRead(relaisPin) == HIGH;
  ToonResultaat(F("Relais A nog aan, D7 is HIGH"), untouched);

  const bool signedOff = relaisA->afmelden() && digitalRead(relaisPin) == LOW;
  ToonResultaat(F("Relais A afmelden, D7 is LOW"), signedOff);
  return refused && untouched && signedOff;
}

// A4988 B vraagt de pinnen van A4988 A. De motor van A moet bekrachtigd blijven: ENABLE is LOW.
bool TestA4988() {
  GA_SERIAL.println(F("--- A4988 ---"));
  A4988* a4988A = GedeeldeBusNewComponent<A4988>(&Native, HardwareResourcePin::NP_D3, HardwareResourcePin::NP_D4, HardwareResourcePin::NP_D5);
  const bool started = a4988A != nullptr && a4988A->VoerEenStapUit(true) && digitalRead(enablePin) == LOW;
  ToonResultaat(F("A4988 A bekrachtigd, D5 is LOW"), started);

  if (!started) {
    return false;
  }

  GA_SERIAL.println(F("Hieronder hoort FATAL: GB101 te komen."));
  A4988* a4988B = GedeeldeBusNewComponent<A4988>(&Native, HardwareResourcePin::NP_D3, HardwareResourcePin::NP_D4, HardwareResourcePin::NP_D5);
  const bool refused = a4988B == nullptr;
  ToonResultaat(F("A4988 B geweigerd"), refused);

  const bool untouched = digitalRead(enablePin) == LOW;
  ToonResultaat(F("A4988 A nog bekrachtigd, D5 is LOW"), untouched);

  const bool signedOff = a4988A->afmelden() && digitalRead(enablePin) == HIGH;
  ToonResultaat(F("A4988 A afmelden, D5 is HIGH"), signedOff);

  // Nu de activering zelf laten mislukken. StopSturing() moet dan opgeroepen worden en de pinnen moeten weer vrij zijn.
  foutinjectieComponent = GedeeldeBusComponent::A4988;
  foutinjectieStap = FoutinjectieStap::ACTIVEREN;
  stopCount = 0;
  CountingA4988* a4988C = GedeeldeBusNewComponent<CountingA4988>(&Native, HardwareResourcePin::NP_D3, HardwareResourcePin::NP_D4, HardwareResourcePin::NP_D5);
  foutinjectieStap = FoutinjectieStap::GEEN;
  const bool cleanedUp = a4988C == nullptr && stopCount > 0;
  ToonResultaat(F("A4988 C, activering mislukt: StopSturing() opgeroepen"), cleanedUp);

  const bool safeAfterFailure = digitalRead(enablePin) == HIGH && digitalRead(stepPin) == LOW;
  ToonResultaat(F("A4988 C, activering mislukt: D5 is HIGH en D3 is LOW"), safeAfterFailure);

  A4988* a4988D = GedeeldeBusNewComponent<A4988>(&Native, HardwareResourcePin::NP_D3, HardwareResourcePin::NP_D4, HardwareResourcePin::NP_D5);
  const bool pinsReleased = a4988D != nullptr && a4988D->afmelden();
  ToonResultaat(F("A4988 D start op dezelfde pinnen"), pinsReleased);
  return refused && untouched && signedOff && cleanedUp && safeAfterFailure && pinsReleased;
}

// WS2812 B vraagt de pin van WS2812 A. De led van A moet blijven branden. De ino kan dat niet zelf zien.
bool TestWS2812() {
  GA_SERIAL.println(F("--- WS2812 ---"));
  WS2812* ws2812A = GedeeldeBusNewComponent<WS2812>(&Native, HardwareResourcePin::NP_D6);
  const bool started = ws2812A != nullptr && ws2812A->setPixelColor(0, 0, 0x000020);
  ToonResultaat(F("WS2812 A, eerste led aan"), started);

  if (!started) {
    return false;
  }

  const bool ledSeen = AskTester(F("Brandt de eerste led blauw?"));

  GA_SERIAL.println(F("Hieronder hoort FATAL: GB101 te komen."));
  WS2812* ws2812B = GedeeldeBusNewComponent<WS2812>(&Native, HardwareResourcePin::NP_D6);
  const bool refused = ws2812B == nullptr;
  ToonResultaat(F("WS2812 B geweigerd"), refused);

  const bool untouched = AskTester(F("Brandt de eerste led nog altijd blauw?"));
  const bool signedOff = ws2812A->afmelden() && AskTester(F("Is de led nu uit?"));
  ToonResultaat(F("WS2812 A afmelden, led uit"), signedOff);

  // Nu de activering zelf laten mislukken. De led moet uit blijven, en de pin moet weer vrij zijn.
  foutinjectieComponent = GedeeldeBusComponent::WS2812;
  foutinjectieStap = FoutinjectieStap::ACTIVEREN;
  WS2812* ws2812C = GedeeldeBusNewComponent<WS2812>(&Native, HardwareResourcePin::NP_D6);
  foutinjectieStap = FoutinjectieStap::GEEN;
  const bool ledsOff = ws2812C == nullptr && AskTester(F("Zijn alle leds uit?"));
  ToonResultaat(F("WS2812 C, activering mislukt: leds uit"), ledsOff);

  WS2812* ws2812D = GedeeldeBusNewComponent<WS2812>(&Native, HardwareResourcePin::NP_D6);
  const bool pinReleased = ws2812D != nullptr && ws2812D->afmelden();
  ToonResultaat(F("WS2812 D start op dezelfde pin"), pinReleased);
  return ledSeen && refused && untouched && signedOff && ledsOff && pinReleased;
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  const unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif

  GA_SERIAL.println(F("TEST: Hardwaretest_StopSturing_NietActief"));
  const bool relaisOK = TestRelais();
  ToonResultaat(F("RESULTAAT Relais"), relaisOK);

  const bool a4988OK = TestA4988();
  ToonResultaat(F("RESULTAAT A4988"), a4988OK);

  const bool ws2812OK = TestWS2812();
  ToonResultaat(F("RESULTAAT WS2812"), ws2812OK);

  ToonResultaat(F("RESULTAAT StopSturing"), relaisOK && a4988OK && ws2812OK);
}

void loop() {
}
