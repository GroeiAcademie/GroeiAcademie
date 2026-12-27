// ============================================================================
// Tool: I2C_DiagnoseAangemeldeDevices   
// ============================================================================
// Diagnoseert alle I2C-devices die op de GedeeldeBus zijn aangemeld.
// Toont GedeeldeBus-status, ping, diagnosecode en reactietijd per device.
// Testconfiguratie: I2C-shield met CharacterScreen, PCF8574 en ADS1115.
// De shieldcomponenten worden voor de diagnose aangemeld via Screen, FsrRfp en Input, op dezelfde manier als in Tik_Enkele_Samen_Instortend_Cocktail.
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
  GA_SERIAL.println(F("TEST: I2C_DiagnoseAangemeldeDevices"));

  Screen = GedeeldeBusNewComponent<struct Screen>();
  if (Screen == nullptr) { GA_SERIAL.println(F("FOUT: Screen")); while (true) { ; } }

  sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp);
  if (sensorFsrRfpSet1 == nullptr) { GA_SERIAL.println(F("FOUT: FsrRfp")); while (true) { ; } }

  Input = GedeeldeBusNewComponent<struct Input>();
  if (Input == nullptr) { GA_SERIAL.println(F("FOUT: Input")); while (true) { ; } }

  InitialiserenGedeeldeBus(GedeeldeBusType::I2C);
  i2cScanner.begin();

  GA_SERIAL.println(F("I2C DIAGNOSE AANGEMELDE DEVICES"));
  GA_SERIAL.println(F("--------------------------------"));

  const GedeeldeBusNode* node = &Native;
  uint8_t aantal = 0;

  while (node != nullptr) {
    if (
      node->gedeeldeIdentiteiten != nullptr &&
      node->aangemeldePinnen.aantalGedeeld == 2 &&
      node->gedeeldeIdentiteiten[0] == HardwareResourceIdentiteit::I2C_SDA &&
      node->gedeeldeIdentiteiten[1] == HardwareResourceIdentiteit::I2C_SCL
    ) {
      const HardwareResourceTypeI2C* i2c = static_cast<const HardwareResourceTypeI2C*>(node);
      const uint8_t adres = i2c->adres;

      GA_SERIAL.print(F("Adres: 0x"));
      if (adres < 0x10) GA_SERIAL.print('0');
      GA_SERIAL.println(adres, HEX);

      GA_SERIAL.print(F("Component: 0x"));
      GA_SERIAL.println(static_cast<uint8_t>(node->component), HEX);

      GA_SERIAL.print(F("Aangemeld: "));
      GA_SERIAL.println(node->aangemeld ? F("JA") : F("NEE"));

      GA_SERIAL.print(F("Gecontroleerd: "));
      GA_SERIAL.println(node->gecontroleerd ? F("JA") : F("NEE"));

      GA_SERIAL.print(F("Ingeplugd: "));
      GA_SERIAL.println(node->ingeplugd ? F("JA") : F("NEE"));

      GA_SERIAL.print(F("Actief: "));
      GA_SERIAL.println(node->actief ? F("JA") : F("NEE"));

      GA_SERIAL.print(F("Conflict: "));
      GA_SERIAL.println(node->conflictGevonden ? F("JA") : F("NEE"));

      const uint16_t ping = i2cScanner.ping(adres);
      const int diagnose = i2cScanner.diag(adres);
      const int32_t tijd = i2cScanner.pingTime(adres);

      GA_SERIAL.print(F("Ping: "));
      GA_SERIAL.println(ping);

      GA_SERIAL.print(F("Diag: "));
      GA_SERIAL.println(diagnose);

      GA_SERIAL.print(F("PingTime: "));
      GA_SERIAL.print(tijd);
      GA_SERIAL.println(F(" us"));

      GA_SERIAL.println();
      aantal++;
    }

    node = GedeeldeBusNode::VolgendeInBoom(node, &Native);
  }

  GA_SERIAL.print(F("Aantal aangemelde I2C-devices: "));
  GA_SERIAL.println(aantal);
}

void loop() {
}
