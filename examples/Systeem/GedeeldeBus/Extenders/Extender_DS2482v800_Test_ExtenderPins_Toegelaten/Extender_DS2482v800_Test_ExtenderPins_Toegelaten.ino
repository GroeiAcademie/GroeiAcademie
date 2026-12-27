// ============================================================================
// ExtenderDS2482v800: Test ExtenderPins Toegelaten
// ============================================================================
// Test alle ExtenderPins die deze extender momenteel aanbiedt.
// Er wordt niets ingeplugd of geactiveerd: je hebt geen module nodig.
//
// Aansluiten: geen aansluitingen.
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigDS2482v800.h:  #define EXTENDER_DS2482_800_AANTAL 1
//                                                   #define I2C_ADDRESS_EXTENDER_DS2482_800_1 0x18
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_DS2482_800_AANTAL == 0
  #error Zet EXTENDER_DS2482_800_AANTAL in src/Configuratie/Extenders/ConfigDS2482v800.h op minstens 1 voor deze test.
#endif

#if EXTENDER_DS2482_800_AANTAL == 1
ExtenderDS2482v800 extender(
  &Native,
  GedeeldeBusComponent::ONE_WIRE_DS2482v800,
  I2C_ADDRESS_EXTENDER_DS2482_800_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL
);
#else
ExtenderDS2482v800 extender(
  &Native,
  GedeeldeBusComponent::ONE_WIRE_DS2482v800,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0
);
#endif

uint8_t ExtenderPins[] = {
  static_cast<uint8_t>(ExtenderDS2482v800::ExtenderPins::EP_IO0),
  static_cast<uint8_t>(ExtenderDS2482v800::ExtenderPins::EP_IO1),
  static_cast<uint8_t>(ExtenderDS2482v800::ExtenderPins::EP_IO2),
  static_cast<uint8_t>(ExtenderDS2482v800::ExtenderPins::EP_IO3),
  static_cast<uint8_t>(ExtenderDS2482v800::ExtenderPins::EP_IO4),
  static_cast<uint8_t>(ExtenderDS2482v800::ExtenderPins::EP_IO5),
  static_cast<uint8_t>(ExtenderDS2482v800::ExtenderPins::EP_IO6),
  static_cast<uint8_t>(ExtenderDS2482v800::ExtenderPins::EP_IO7)
};

GedeeldeBusNode SensorTest(
  &extender,
  { nullptr, 0, ExtenderPins, sizeof(ExtenderPins) / sizeof(ExtenderPins[0]) },
  GedeeldeBusComponent::GC_SENSOR,
  HardwareResourceToegang::GEDEELD
);

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Extender_DS2482v800_Test_ExtenderPins_Toegelaten"));

  GA_SERIAL.println(F("=== ExtenderDS2482v800 ExtenderPins Toegelaten ==="));

  bool gelukt = extender.aanmelden();
  if (gelukt) gelukt = extender.controleren();
  GA_SERIAL.print(F("Extender aanmelden/controleren: "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));

  if (gelukt) {
    gelukt = SensorTest.aanmelden();
    GA_SERIAL.print(F("Sensor aanmelden: "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
  }

  if (gelukt) {
    gelukt = SensorTest.controleren();
    GA_SERIAL.print(F("Alle ExtenderPins toegelaten: "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&SensorTest);
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}

void loop() {
}
