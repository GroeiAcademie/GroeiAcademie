// ============================================================================
// Tool: I2C_TestenKloksnelhedenAangemeldeDevices
// ============================================================================
// Test op de GedeeldeBus aangemelde I2C-devices op verschillende I2C-kloksnelheden.
// Toont per snelheid ping, diagnosecode en reactietijd per device.
// Testconfiguratie: I2C-shield met CharacterScreen, PCF8574 en ADS1115.
// De shieldcomponenten worden voor de diagnose aangemeld via Screen, FsrRfp en Input,
// op dezelfde manier als in Tik_Enkele_Samen_Instortend_Cocktail.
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
  GA_SERIAL.println(F("TEST: I2C_TestenKloksnelhedenAangemeldeDevices"));

  Screen = GedeeldeBusNewComponent<struct Screen>();
  if (Screen == nullptr) { GA_SERIAL.println(F("FOUT: Screen")); while (true) { ; } }

  sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp);
  if (sensorFsrRfpSet1 == nullptr) { GA_SERIAL.println(F("FOUT: FsrRfp")); while (true) { ; } }

  Input = GedeeldeBusNewComponent<struct Input>();
  if (Input == nullptr) { GA_SERIAL.println(F("FOUT: Input")); while (true) { ; } }

  InitialiserenGedeeldeBus(GedeeldeBusType::I2C);
  i2cScanner.begin();

  GA_SERIAL.println(F("I2C BUSSNELHEDEN"));
  GA_SERIAL.println(F("----------------"));

  const uint32_t snelheden[] = {
    100000UL,
    200000UL,
    400000UL
  };

  for (uint8_t snelheidIndex = 0; snelheidIndex < 3; snelheidIndex++) {
    const uint32_t snelheid = snelheden[snelheidIndex];

    i2cScanner.setClock(snelheid);

    GA_SERIAL.print(F("Snelheid: "));
    GA_SERIAL.print(snelheid);
    GA_SERIAL.println(F(" Hz"));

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

        const uint16_t ping = i2cScanner.ping(adres);
        const int diagnose = i2cScanner.diag(adres);
        const int32_t tijd = i2cScanner.pingTime(adres);

        GA_SERIAL.print(F("0x"));
        if (adres < 0x10) GA_SERIAL.print('0');
        GA_SERIAL.print(adres, HEX);

        GA_SERIAL.print(F("  ping="));
        GA_SERIAL.print(ping);

        GA_SERIAL.print(F("  diag="));
        GA_SERIAL.print(diagnose);

        GA_SERIAL.print(F("  tijd="));
        GA_SERIAL.print(tijd);
        GA_SERIAL.println(F(" us"));
      }

      node = GedeeldeBusNode::VolgendeInBoom(node, &Native);
    }

    GA_SERIAL.println();
  }

  i2cScanner.setClock(100000UL);
}

void loop() {
}
