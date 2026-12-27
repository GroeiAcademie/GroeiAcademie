// ============================================================================
// Foutinjectie: DS2482_GeenSensor
// ============================================================================
// Negatieve One-Wire-contracttest: DS2482-800 is aangesloten, maar het
// opgegeven 1-Wire-channel heeft GEEN DS18B20. Verwijder de DS18B20 voor setup.
// Verwacht: bridge actief, DS18B20::Activeren() geeft false.
//
// Aansluiten (DS2482-800-module, UNO R4):
//   VCC             -> 5V,
//   GND             -> GND,
//   SDA             -> SDA,
//   SCL             -> SCL,
//   AD0, AD1 en AD2 -> GND (adres 0x18),
//   IO0 tot IO7     blijft los.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigDS2482v800.h:  #define EXTENDER_DS2482_800_AANTAL 1
//                                                   #define I2C_ADDRESS_EXTENDER_DS2482_800_1 0x18
//   src/Configuratie/Sensoren/ConfigDS18B20.h:      #define SENSOR_DS18B20_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>
#if EXTENDER_DS2482_800_AANTAL != 1 || SENSOR_DS18B20_AANTAL == 0
#error Vereist EXTENDER_DS2482_800_AANTAL=1 in src/Configuratie/Extenders/ConfigDS2482v800.h en SENSOR_DS18B20_AANTAL=1 in src/Configuratie/Sensoren/ConfigDS18B20.h.
#endif
ExtenderDS2482v800 bridge(
  &Native, GedeeldeBusComponent::ONE_WIRE_DS2482v800,
  I2C_ADDRESS_EXTENDER_DS2482_800_1,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL);
DS18B20 sensor(&bridge, GedeeldeBusComponent::DS18B20,
                static_cast<HardwareResourcePin>(0));
void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Hardwaretest_Foutinjectie_DS2482_GeenSensor"));
  bool gelukt = bridge.aanmelden();
  if (gelukt) gelukt = bridge.controleren();
  if (gelukt) gelukt = bridge.inpluggen();
  if (gelukt) gelukt = bridge.activeren();
  if (!gelukt) { GA_SERIAL.println(F("RESULTAAT: FOUT (bridge)")); return; }
  const bool geenSensor = !sensor.Activeren();
  GA_SERIAL.println(geenSensor ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}
void loop() {}
