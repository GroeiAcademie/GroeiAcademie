// ============================================================================
// ExtenderTCA9548A: Test ExtenderPins Toegelaten
// ============================================================================
// Test alle ExtenderPins die deze extender momenteel aanbiedt: kanaal 0 tot 7 (SD0/SC0 tot SD7/SC7).
// De test gebruikt alleen aanmelden() en controleren(); er wordt geen hardware ingeplugd of geactiveerd.
//
// Aansluiten (TCA9548A-module, UNO R4), niet nodig voor deze test, mag aangesloten blijven:
//   VIN  -> 5V,
//   GND  -> GND,
//   SDA  -> SDA,
//   SCL  -> SCL,
//   RST  -> 5V.
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigTCA9548A.h:  #define EXTENDER_TCA9548A_AANTAL 1
//   src/Configuratie/Extenders/ConfigTCA9548A.h:  #define I2C_ADDRESS_EXTENDER_TCA9548A_1 0x70
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_TCA9548A_AANTAL == 0
  #error Zet EXTENDER_TCA9548A_AANTAL in src/Configuratie/Extenders/ConfigTCA9548A.h op minstens 1 voor deze test.
#endif

#if EXTENDER_TCA9548A_AANTAL == 1
ExtenderTCA9548A extender(
  &Native,
  GedeeldeBusComponent::I2C_MULTIPLEXER_TCA9548A,
  I2C_ADDRESS_EXTENDER_TCA9548A_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_TCA9548A_1_RESET
);
#else
ExtenderTCA9548A extender(
  &Native,
  GedeeldeBusComponent::I2C_MULTIPLEXER_TCA9548A,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0
);
#endif

uint8_t ExtenderPins[] = {
  static_cast<uint8_t>(ExtenderTCA9548A::ExtenderPins::EP_CH0),
  static_cast<uint8_t>(ExtenderTCA9548A::ExtenderPins::EP_CH1),
  static_cast<uint8_t>(ExtenderTCA9548A::ExtenderPins::EP_CH2),
  static_cast<uint8_t>(ExtenderTCA9548A::ExtenderPins::EP_CH3),
  static_cast<uint8_t>(ExtenderTCA9548A::ExtenderPins::EP_CH4),
  static_cast<uint8_t>(ExtenderTCA9548A::ExtenderPins::EP_CH5),
  static_cast<uint8_t>(ExtenderTCA9548A::ExtenderPins::EP_CH6),
  static_cast<uint8_t>(ExtenderTCA9548A::ExtenderPins::EP_CH7)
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
  GA_SERIAL.println(F("TEST: Extender_TCA9548A_Test_ExtenderPins_Toegelaten"));

  GA_SERIAL.println(F("=== ExtenderTCA9548A ExtenderPins Toegelaten ==="));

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
