// ============================================================================
// Extender: TCA9548A_Test_GedeeldChannelAdresconflict
// ============================================================================
// Test zonder hardwaretransacties: twee gelijke I2C-adressen (0x48) op verschillende
// TCA9548A-channels (0 en 1) toegelaten, hetzelfde adres op hetzelfde channel (0) geweigerd.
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
  #error Stel EXTENDER_TCA9548A_AANTAL in src/Configuratie/Extenders/ConfigTCA9548A.h op minstens 1 voor deze test.
#endif

#if EXTENDER_TCA9548A_AANTAL == 1
ExtenderTCA9548A multiplexer(
  &Native, GedeeldeBusComponent::I2C_MULTIPLEXER_TCA9548A,
  I2C_ADDRESS_EXTENDER_TCA9548A_1, HardwareResourcePin::NP_SDA,
  HardwareResourcePin::NP_SCL, EXTENDER_TCA9548A_1_RESET
);
#else
ExtenderTCA9548A multiplexer(
  &Native, GedeeldeBusComponent::I2C_MULTIPLEXER_TCA9548A,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, 0
);
#endif

HardwareResourceTypeI2C sensorChannel0(
  &multiplexer, GedeeldeBusComponent::GC_SENSOR, 0x48,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL,
  HardwareResourceToegang::GEDEELD, 0
);
HardwareResourceTypeI2C sensorChannel1(
  &multiplexer, GedeeldeBusComponent::GC_SENSOR, 0x48,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL,
  HardwareResourceToegang::GEDEELD, 1
);
HardwareResourceTypeI2C sensorDubbelChannel0(
  &multiplexer, GedeeldeBusComponent::GC_SENSOR, 0x48,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL,
  HardwareResourceToegang::GEDEELD, 0
);

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Extender_TCA9548A_Test_GedeeldChannelAdresconflict"));
  bool basis = multiplexer.aanmelden();
  if (basis) basis = multiplexer.controleren();
  bool eerste = basis && sensorChannel0.aanmelden();
  if (eerste) eerste = sensorChannel0.controleren();
  bool tweede = eerste && sensorChannel1.aanmelden();
  if (tweede) tweede = sensorChannel1.controleren();
  bool derde = tweede && sensorDubbelChannel0.aanmelden();
  if (derde) derde = sensorDubbelChannel0.controleren();

  GA_SERIAL.print(F("TCA channels 0 en 1, zelfde adres: "));
  GA_SERIAL.println(tweede ? F("OK") : F("FOUT"));
  GA_SERIAL.print(F("TCA channel 0 dubbel adres, verwacht GB102: "));
  GA_SERIAL.println(!derde && tweede ? F("GEWEIGERD (code controleren)") : F("ONVERWACHT"));
  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&sensorDubbelChannel0);
  GA_SERIAL.println((tweede && !derde) ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}
void loop() {}
