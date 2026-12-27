// ============================================================================
// Tool: I2C_DiagnoseDS2482v800
// ============================================================================
// Diagnoseert de DS2482v800 op de GedeeldeBus en test elk van de acht 1-Wire-kanalen.
// Toont I2C-diagnose van de bridge en zoekt per kanaal naar 1-Wire-devices.
// Configuratie gebeurt via src/Configuratie/Extenders/ConfigDS2482v800.h: EXTENDER_DS2482_800_AANTAL 1 en #define I2C_ADDRESS_EXTENDER_DS2482_800_1 0x18
//
// Aansluiten (DS2482-800-module, UNO R4):
//   VCC             -> 5V,
//   GND             -> GND,
//   SDA             -> SDA,
//   SCL             -> SCL,
//   AD0, AD1 en AD2 -> GND (adres 0x18),
//   IO0 tot IO7     -> DQ van de 1-Wire-sensoren die je wilt vinden.
//
// Aansluiten (1-Wire-sensor, bv. DS18B20, UNO R4):
//   GND -> GND,
//   DQ  -> IO0 van de DS2482v800, met een weerstand van 4,7 kOhm naar 5V,
//   VDD -> 5V.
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
// ============================================================================

#include <GroeiAcademie.h>
#include <I2C_SCANNER.h>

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

I2C_SCANNER i2cScanner;

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: I2C_DiagnoseDS2482v800"));

  GA_SERIAL.println(F("I2C DIAGNOSE DS2482v800"));
  GA_SERIAL.println(F("-----------------------"));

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

  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);

  if (!gelukt) {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
    return;
  }

  i2cScanner.begin();

  GA_SERIAL.print(F("Adres DS2482v800: 0x"));
  if (extender.adres < 0x10) GA_SERIAL.print('0');
  GA_SERIAL.println(extender.adres, HEX);

  GA_SERIAL.print(F("Ping: "));
  GA_SERIAL.println(i2cScanner.ping(extender.adres));

  GA_SERIAL.print(F("Diag: "));
  GA_SERIAL.println(i2cScanner.diag(extender.adres));

  GA_SERIAL.print(F("PingTime: "));
  GA_SERIAL.print(i2cScanner.pingTime(extender.adres));
  GA_SERIAL.println(F(" us"));

  for (uint8_t teller = 0; teller < 8; teller++) {
    GA_SERIAL.println();
    GA_SERIAL.print(F("Kanaal: "));
    GA_SERIAL.println(teller);

    gelukt = extender.selectChannel(teller);
    GA_SERIAL.print(F("selectChannel: "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));

    if (!gelukt) continue;

    gelukt = extender.OneWireReset();
    GA_SERIAL.print(F("OneWireReset: "));
    GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));

    GA_SERIAL.print(F("presencePulseDetected: "));
    GA_SERIAL.println(extender.presencePulseDetected() ? F("JA") : F("NEE"));

    GA_SERIAL.print(F("shortDetected: "));
    GA_SERIAL.println(extender.shortDetected() ? F("JA") : F("NEE"));

    GA_SERIAL.print(F("logicLevel: "));
    GA_SERIAL.println(extender.logicLevel() ? F("HOOG") : F("LAAG"));

    GA_SERIAL.print(F("is1WBusy: "));
    GA_SERIAL.println(extender.is1WBusy() ? F("JA") : F("NEE"));

    extender.OneWireSearchReset();

    uint8_t adres[8];
    uint8_t aantal = 0;

    while (extender.OneWireSearch(adres)) {
      GA_SERIAL.print(F("1-Wire adres: "));

      for (uint8_t byteNumber = 0; byteNumber < 8; byteNumber++) {
        if (adres[byteNumber] < 0x10) GA_SERIAL.print('0');
        GA_SERIAL.print(adres[byteNumber], HEX);
      }

      GA_SERIAL.println();
      aantal++;
    }

    GA_SERIAL.print(F("Aantal 1-Wire-devices: "));
    GA_SERIAL.println(aantal);
  }

  GA_SERIAL.println();
  GA_SERIAL.println(F("RESULTAAT: OK"));
}

void loop() {
}
