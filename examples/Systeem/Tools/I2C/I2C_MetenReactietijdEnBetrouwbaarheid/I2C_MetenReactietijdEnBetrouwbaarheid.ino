// ============================================================================
// Tool: I2C_MetenReactietijdEnBetrouwbaarheid
// ============================================================================
// Meet de reactietijd en betrouwbaarheid van op de GedeeldeBus aangemelde I2C-devices.
// Voert herhaalde pings uit en rapporteert geslaagde en mislukte metingen.
// Testconfiguratie: I2C-shield met CharacterScreen, PCF8574 en ADS1115.
// De shieldcomponenten worden voor de diagnose aangemeld via Screen, FsrRfp en Input, op dezelfde manier als in Tik_Enkele_Samen_Instortend_Cocktail.
//
// Aansluiten (LCD met I2C-module, adres 0x27, UNO R4):
//   VCC -> 5V,
//   GND -> GND,
//   SDA -> SDA,
//   SCL -> SCL.
//
// Aansluiten (PCF8574-module voor het keypad, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   A0, A1 en A2 -> GND (adres 0x20),
//   INT          blijft los.
//
// Aansluiten (membraankeypad met 4 toetsen, KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4):
//   toets 1 -> P1 van de PCF8574,
//   toets 2 -> P0 van de PCF8574,
//   toets 3 -> P3 van de PCF8574,
//   toets 4 -> P2 van de PCF8574,
//   GND     -> GND.
//
// Aansluiten (FSR402 of RFP602, UNO R4):
//   Sensor 1, ene draad    -> 5V,
//   Sensor 1, andere draad -> A0 van de ADS1115, en via een weerstand van 10 kOhm naar GND,
//   Sensor 2, ene draad    -> 5V,
//   Sensor 2, andere draad -> A1 van de ADS1115, en via een weerstand van 10 kOhm naar GND.
//
// Aansluiten (ADS1115-module, UNO R4):
//   VDD  -> 5V,
//   GND  -> GND,
//   SCL  -> SCL,
//   SDA  -> SDA,
//   ADDR -> GND (adres 0x48),
//   ALRT blijft los,
//   A0   -> sensor 1,
//   A1   -> sensor 2.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie:
//   src/Configuratie/UserConfig.h:               #define INPUT_KANAAL_CONFIG INPUT_TYPE_PCF8574
//                                                #define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_CHARACTER | SCREEN_TYPE_SERIAL
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS1115_AANTAL == 0
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1: FsrRfp meet via een ADS1115-Extender.
#endif

ExtenderADS1115 extenderADS1115(
  &Native, GedeeldeBusComponent::ADC_ADS1115,
  I2C_ADDRESS_EXTENDER_ADS1115_1,
  HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL,
  EXTENDER_ADS1115_1_ALERT_RDY,
  HardwareResourceToegang::GEDEELD
);

#include <I2C_SCANNER.h>

I2C_SCANNER i2cScanner;

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: I2C_MetenReactietijdEnBetrouwbaarheid"));

  Screen = GedeeldeBusNewComponent<struct Screen>();
  if (Screen == nullptr) { GA_SERIAL.println(F("FOUT: Screen")); while (true) { ; } }

  sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp);
  if (sensorFsrRfpSet1 == nullptr) { GA_SERIAL.println(F("FOUT: FsrRfp")); while (true) { ; } }

  Input = GedeeldeBusNewComponent<struct Input>();
  if (Input == nullptr) { GA_SERIAL.println(F("FOUT: Input")); while (true) { ; } }

  InitialiserenGedeeldeBus(GedeeldeBusType::I2C);
  i2cScanner.begin();

  GA_SERIAL.println(F("I2C REACTIETIJD EN BETROUWBAARHEID"));
  GA_SERIAL.println(F("----------------------------------"));

  const GedeeldeBusNode* node = &Native;

  while (node != nullptr) {
    if (
      node->gedeeldeIdentiteiten != nullptr &&
      node->aangemeldePinnen.aantalGedeeld == 2 &&
      node->gedeeldeIdentiteiten[0] == HardwareResourceIdentiteit::I2C_SDA &&
      node->gedeeldeIdentiteiten[1] == HardwareResourceIdentiteit::I2C_SCL
    ) {
      const HardwareResourceTypeI2C* i2c = static_cast<const HardwareResourceTypeI2C*>(node);
      const uint8_t adres = i2c->adres;

      const uint16_t pogingen = 10000;
      const uint16_t gelukt = i2cScanner.ping(adres, pogingen);

      int32_t minimum = 2147483647L;
      int32_t maximum = 0;
      int64_t totaal = 0;
      uint16_t tijdGelukt = 0;
      uint16_t tijdMislukt = 0;

      for (uint8_t teller = 0; teller < 20; teller++) {
        const int32_t tijd = i2cScanner.pingTime(adres);

        if (tijd >= 0) {
          if (tijd < minimum) minimum = tijd;
          if (tijd > maximum) maximum = tijd;
          totaal += tijd;
          tijdGelukt++;
        } else {
          tijdMislukt++;
        }
      }

      GA_SERIAL.print(F("Adres: 0x"));
      if (adres < 0x10) GA_SERIAL.print('0');
      GA_SERIAL.println(adres, HEX);

      GA_SERIAL.print(F("Pogingen: "));
      GA_SERIAL.println(pogingen);

      GA_SERIAL.print(F("Geslaagd: "));
      GA_SERIAL.println(gelukt);

      GA_SERIAL.print(F("Mislukt: "));
      GA_SERIAL.println(pogingen - gelukt);

      if (tijdGelukt > 0) {
        GA_SERIAL.print(F("Minimum: "));
        GA_SERIAL.print(minimum);
        GA_SERIAL.println(F(" us"));

        GA_SERIAL.print(F("Maximum: "));
        GA_SERIAL.print(maximum);
        GA_SERIAL.println(F(" us"));

        GA_SERIAL.print(F("Gemiddeld: "));
        GA_SERIAL.print(static_cast<int32_t>(totaal / tijdGelukt));
        GA_SERIAL.println(F(" us"));
      }

      GA_SERIAL.print(F("PingTime mislukt: "));
      GA_SERIAL.println(tijdMislukt);

      GA_SERIAL.println();
    }

    node = GedeeldeBusNode::VolgendeInBoom(node, &Native);
  }
}

void loop() {
}
