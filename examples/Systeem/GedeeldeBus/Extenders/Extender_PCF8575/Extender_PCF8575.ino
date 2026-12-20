// ============================================================================
// Extender: PCF8575
// ============================================================================
// Driver-/lifecycletest voor ExtenderPCF8575.
// Test: aanmelden() -> controleren() -> inpluggen() -> activeren() en daarna minimaal één echte driverfunctie.
//
// Aansluiten (PCF8575-module, UNO R4):
//   GND  -> GND,
//   VCC  -> 5V,
//   SDA  -> SDA,
//   SCL  -> SCL,
//   INT  blijft los,
//   P00-P07 en P10-P17 blijven los (de test schrijft 0xFFFF en leest alle 16 pinnen terug).
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32: SDA=GPIO21, SCL=GPIO22.
//   ESP32-S3 ARDI-32: SDA=GPIO38, SCL=GPIO39; ESP32-S3 DEV: SDA=GPIO8, SCL=GPIO9.
//   RP2040 Cytron Maker UNO: SDA=GPIO20, SCL=GPIO21.
//   STM32 F401RE Nucleo: SDA=PB9, SCL=PB8.
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigPCF8575.h:  #define EXTENDER_PCF8575_AANTAL 1
//   src/Configuratie/Extenders/ConfigPCF8575.h:  #define I2C_ADDRESS_EXTENDER_PCF8575_1 0x20
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_PCF8575_AANTAL == 0
  #error Zet EXTENDER_PCF8575_AANTAL in src/Configuratie/Extenders/ConfigPCF8575.h op minstens 1 voor deze test.
#endif

#if EXTENDER_PCF8575_AANTAL == 1
ExtenderPCF8575 extender(
  &Native,
  GedeeldeBusComponent::DIGITAL_PINS_PCF8575,
  I2C_ADDRESS_EXTENDER_PCF8575_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8575_1_INT
);
#else
ExtenderPCF8575 extender(
  &Native,
  GedeeldeBusComponent::DIGITAL_PINS_PCF8575,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0
);
#endif

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Extender_PCF8575"));

  GA_SERIAL.println(F("=== ExtenderPCF8575 driver-/lifecycletest ==="));

  bool gelukt = extender.aanmelden();
  GA_SERIAL.print(F("aanmelden: "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));

  if (gelukt) {
    gelukt = extender.controleren();
    GA_SERIAL.print(F("controleren: "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
  }

  if (gelukt) {
    gelukt = extender.inpluggen();
    GA_SERIAL.print(F("inpluggen: "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
  }

  if (gelukt) {
    gelukt = extender.activeren();
    GA_SERIAL.print(F("activeren: "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
  }

  if (gelukt) {
    extender.write16(0xFFFF);
    const uint16_t waarde = extender.read16();
    GA_SERIAL.print(F("write16/read16: 0x"));
    GA_SERIAL.println(waarde, HEX);
  }

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}

void loop() {
}
