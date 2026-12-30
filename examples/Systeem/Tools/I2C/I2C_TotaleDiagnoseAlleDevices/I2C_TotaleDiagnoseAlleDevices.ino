// ============================================================================
// Tool: I2C_TotaleDiagnoseAlleDevices
// ============================================================================
// Vergelijkt de aangemelde I2C-adressen met wat er echt op de bus zit.
// De modules worden aangemeld via Screen, FsrRfp en Input.
//
// Aansluiten (LCD met I2C-module, adres 0x27, UNO R4):
//   VCC -> 5V,
//   GND -> GND,
//   SDA -> SDA,
//   SCL -> SCL.
//
// Aansluiten (PCF8574-module voor het keypad, UNO R4):
//   VCC   -> 5V,
//   GND   -> GND,
//   SDA   -> SDA,
//   SCL   -> SCL,
//
//   P0    -> toets 2 van het keypad,
//   P1    -> toets 1 van het keypad,
//   P2    -> toets 4 van het keypad,
//   P3    -> toets 3 van het keypad,
//   P4 tot P7 blijven los,
//   INT   blijft los,
//
//   A0, A1 en A2 -> GND (adres 0x20).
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
//                                                #define KEYPAD_TYPE KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4
//                                                #define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_CHARACTER | SCREEN_TYPE_SERIAL
//   src/Configuratie/Extenders/ConfigADS1115.h:  #define EXTENDER_ADS1115_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_ADS1115_1 0x48
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_ADS1115_AANTAL == 0
  #error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1: FsrRfp meet via een ADS1115-Extender.
#endif

ExtenderADS1115 extenderADS1115(&Native, GedeeldeBusComponent::ADC_ADS1115, I2C_ADDRESS_EXTENDER_ADS1115_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_ADS1115_1_ALERT_RDY, HardwareResourceToegang::GEDEELD);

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

  GA_SERIAL.println(F("TEST: I2C_TotaleDiagnoseAlleDevices"));

  Screen = GedeeldeBusNewComponent<struct Screen>();
  if (Screen == nullptr) { GA_SERIAL.println(F("FOUT: Screen")); while (true) { ; } }

  sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp);
  if (sensorFsrRfpSet1 == nullptr) { GA_SERIAL.println(F("FOUT: FsrRfp")); while (true) { ; } }

  Input = GedeeldeBusNewComponent<struct Input>();
  if (Input == nullptr) { GA_SERIAL.println(F("FOUT: Input")); while (true) { ; } }

  InitialiserenGedeeldeBus(GedeeldeBusType::I2C);
  i2cScanner.begin();

  GA_SERIAL.println(F("I2C TOTAALDIAGNOSE"));
  GA_SERIAL.println(F("=================="));

  uint8_t aantalAangemeld = 0;
  uint8_t aantalAangemeldGevonden = 0;
  uint8_t aantalAangemeldOntbreekt = 0;
  uint8_t aantalOnbekend = 0;
  uint8_t aantalConflicten = 0;

  GA_SERIAL.println();
  GA_SERIAL.println(F("AANGEMELDE DEVICES"));
  GA_SERIAL.println(F("-------------------"));

  const GedeeldeBusNode* node = &Native;

  while (node != nullptr) {
    if (node->gedeeldeIdentiteiten != nullptr && node->aangemeldePinnen.aantalGedeeld == 2 && node->gedeeldeIdentiteiten[0] == HardwareResourceIdentiteit::I2C_SDA && node->gedeeldeIdentiteiten[1] == HardwareResourceIdentiteit::I2C_SCL) {
      const HardwareResourceTypeI2C* i2c = static_cast<const HardwareResourceTypeI2C*>(node);
      const uint8_t adres = i2c->adres;

      aantalAangemeld++;

      const uint16_t ping = i2cScanner.ping(adres);
      const int diagnose = i2cScanner.diag(adres);
      const int32_t tijd = i2cScanner.pingTime(adres);

      if (ping > 0) aantalAangemeldGevonden++;
      else aantalAangemeldOntbreekt++;

      if (node->conflictGevonden) aantalConflicten++;

      GA_SERIAL.print(F("0x"));
      if (adres < 0x10) GA_SERIAL.print('0');
      GA_SERIAL.print(adres, HEX);

      GA_SERIAL.print(F(" component=0x"));
      GA_SERIAL.print(static_cast<uint8_t>(node->component), HEX);

      GA_SERIAL.print(F(" aangemeld="));
      GA_SERIAL.print(node->aangemeld ? F("JA") : F("NEE"));

      GA_SERIAL.print(F(" gecontroleerd="));
      GA_SERIAL.print(node->gecontroleerd ? F("JA") : F("NEE"));

      GA_SERIAL.print(F(" ingeplugd="));
      GA_SERIAL.print(node->ingeplugd ? F("JA") : F("NEE"));

      GA_SERIAL.print(F(" actief="));
      GA_SERIAL.print(node->actief ? F("JA") : F("NEE"));

      GA_SERIAL.print(F(" conflict="));
      GA_SERIAL.print(node->conflictGevonden ? F("JA") : F("NEE"));

      GA_SERIAL.print(F(" ping="));
      GA_SERIAL.print(ping);

      GA_SERIAL.print(F(" diag="));
      GA_SERIAL.print(diagnose);

      GA_SERIAL.print(F(" tijd="));
      GA_SERIAL.print(tijd);
      GA_SERIAL.println(F(" us"));
    }

    node = GedeeldeBusNode::VolgendeInBoom(node, &Native);
  }

  GA_SERIAL.println();
  GA_SERIAL.println(F("FYSIEK GEVONDEN MAAR NIET AANGEMELD"));
  GA_SERIAL.println(F("------------------------------------"));

  for (uint8_t adres = 0x08; adres <= 0x77; adres++) {
    if (i2cScanner.ping(adres) == 0) continue;

    bool aangemeld = false;
    const GedeeldeBusNode* zoekNode = &Native;

    while (zoekNode != nullptr) {
      if (zoekNode->gedeeldeIdentiteiten != nullptr && zoekNode->aangemeldePinnen.aantalGedeeld == 2 && zoekNode->gedeeldeIdentiteiten[0] == HardwareResourceIdentiteit::I2C_SDA && zoekNode->gedeeldeIdentiteiten[1] == HardwareResourceIdentiteit::I2C_SCL) {
        const HardwareResourceTypeI2C* i2c = static_cast<const HardwareResourceTypeI2C*>(zoekNode);

        if (i2c->adres == adres) {
          aangemeld = true;
          break;
        }
      }

      zoekNode = GedeeldeBusNode::VolgendeInBoom(zoekNode, &Native);
    }

    if (!aangemeld) {
      aantalOnbekend++;

      GA_SERIAL.print(F("0x"));
      if (adres < 0x10) GA_SERIAL.print('0');
      GA_SERIAL.println(adres, HEX);
    }
  }

  GA_SERIAL.println();
  GA_SERIAL.println(F("SAMENVATTING"));
  GA_SERIAL.println(F("------------"));

  GA_SERIAL.print(F("Aangemeld: "));
  GA_SERIAL.println(aantalAangemeld);

  GA_SERIAL.print(F("Aangemeld + gevonden: "));
  GA_SERIAL.println(aantalAangemeldGevonden);

  GA_SERIAL.print(F("Aangemeld + ontbreekt: "));
  GA_SERIAL.println(aantalAangemeldOntbreekt);

  GA_SERIAL.print(F("Niet aangemeld + gevonden: "));
  GA_SERIAL.println(aantalOnbekend);

  GA_SERIAL.print(F("GedeeldeBus-conflicten: "));
  GA_SERIAL.println(aantalConflicten);

  GA_SERIAL.print(F("RESULTAAT: "));
  GA_SERIAL.println((aantalAangemeldOntbreekt == 0 && aantalOnbekend == 0 && aantalConflicten == 0) ? F("OK") : F("PROBLEMEN GEVONDEN"));

  GA_SERIAL.println();
  GA_SERIAL.println(F("TEST ONTBREKENDE EXTENDER"));
  GA_SERIAL.println(F("1. JIJ: trek de draad van SDA uit de ADS1115 en druk op reset."));
  GA_SERIAL.println(F("   OK als er CRITICAL verschijnt en daarna FOUT: FsrRfp."));
  GA_SERIAL.println(F("2. JIJ: steek de draad van SDA weer in de ADS1115 en druk op reset."));
  GA_SERIAL.println(F("   OK als er weer RESULTAAT: OK staat."));
}

void loop() {
}
