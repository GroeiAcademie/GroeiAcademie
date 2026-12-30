// ============================================================================
// Tool: I2C_MetenHerstelEnBlokkeertijd
// ============================================================================
// Meet hoe lang het FrameWork blokkeert bij elke toegang, ook tijdens een storing en tijdens het herstel.
// Voor testprotocol stabiliteit S1, S4 en S6, kolom "Blokkeertijd".
// Meet de ADS1115, de PCF8574 van het keypad en het scherm.
// Zet DEBUG aan om ook de meldingen van het herstel in twee stappen te zien, niet TRACE.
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

#ifndef I2C_HERSTELTEST_TUSSENTIJD_TOEGANGEN_MS
  #define I2C_HERSTELTEST_TUSSENTIJD_TOEGANGEN_MS 200UL
#endif

#ifndef I2C_HERSTELTEST_RAPPORT_ELKE_MS
  #define I2C_HERSTELTEST_RAPPORT_ELKE_MS 1000UL
#endif

// Per bron: de langste duur, de som van alle duren en het aantal toegangen sinds het vorige rapport.
struct BlokkeertijdPerBron {
  unsigned long langsteDuurUS = 0;
  unsigned long totaleDuurUS = 0;
  uint16_t aantalToegangen = 0;
};

BlokkeertijdPerBron blokkeertijdMetingADS1115;
#if ((INPUT_KANAAL_CONFIG) & INPUT_TYPE_PCF8574)
BlokkeertijdPerBron blokkeertijdKeypadscanPCF8574;
#endif

unsigned long tijdstipVorigeToegang = 0;
unsigned long tijdstipVorigRapport = 0;
unsigned long aantalRapporten = 0;

void DuurVanToegangBijhouden(BlokkeertijdPerBron& bron, unsigned long startUS) {
  const unsigned long duurUS = micros() - startUS;
  if (duurUS > bron.langsteDuurUS) bron.langsteDuurUS = duurUS;
  bron.totaleDuurUS += duurUS;
  bron.aantalToegangen++;
}

void RapportRegelTonen(const __FlashStringHelper* naamBron, BlokkeertijdPerBron& bron) {
  GA_SERIAL.print(naamBron);
  GA_SERIAL.print(F(": langste "));
  GA_SERIAL.print(bron.langsteDuurUS / 1000.0, 2);
  GA_SERIAL.print(F(" ms, gemiddeld "));
  GA_SERIAL.print(bron.aantalToegangen > 0 ? (bron.totaleDuurUS / bron.aantalToegangen) / 1000.0 : 0.0, 2);
  GA_SERIAL.print(F(" ms, toegangen "));
  GA_SERIAL.println(bron.aantalToegangen);
  bron = BlokkeertijdPerBron();
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);

#if defined(DEBUG)
  while (!GA_SERIAL) { ; }
#else
  const unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
#endif

  GA_SERIAL.println(F("TEST: I2C_MetenHerstelEnBlokkeertijd"));

  Screen = GedeeldeBusNewComponent<struct Screen>();
  if (Screen == nullptr) { GA_SERIAL.println(F("FOUT: Screen")); while (true) { ; } }

  sensorFsrRfpSet1 = GedeeldeBusNewComponent<struct FsrRfp>(&extenderADS1115, GedeeldeBusComponent::FsrRfp);
  if (sensorFsrRfpSet1 == nullptr) GA_SERIAL.println(F("FOUT: FsrRfp (ADS1115 wordt niet gemeten)"));

#if ((INPUT_KANAAL_CONFIG) & INPUT_TYPE_PCF8574)
  Input = GedeeldeBusNewComponent<struct Input>();
  if (Input == nullptr) GA_SERIAL.println(F("FOUT: Input (keypadscan wordt niet gemeten)"));
#endif

  GA_SERIAL.println(F("I2C HERSTEL EN BLOKKEERTIJD"));
  GA_SERIAL.println(F("---------------------------"));
  GA_SERIAL.print(F("Toegang elke ")); GA_SERIAL.print(I2C_HERSTELTEST_TUSSENTIJD_TOEGANGEN_MS);
  GA_SERIAL.print(F(" ms, rapport elke ")); GA_SERIAL.print(I2C_HERSTELTEST_RAPPORT_ELKE_MS); GA_SERIAL.println(F(" ms"));
  Screen->Print("Hersteltest", "gestart");
}

void loop() {
  const unsigned long nu = millis();

  if (nu - tijdstipVorigeToegang >= I2C_HERSTELTEST_TUSSENTIJD_TOEGANGEN_MS) {
    tijdstipVorigeToegang = nu;

    if (sensorFsrRfpSet1 != nullptr) {
      const unsigned long startUS = micros();
      sensorFsrRfpSet1->RawAnalogRead(sensorFsrRfpSet1->sensorPin[0]);
      DuurVanToegangBijhouden(blokkeertijdMetingADS1115, startUS);
    }

#if ((INPUT_KANAAL_CONFIG) & INPUT_TYPE_PCF8574)
    if (Input != nullptr) {
      const unsigned long startUS = micros();
      Input->OpvragenHuidigeToetsAanslag(false);   // één scan, niet wachten
      DuurVanToegangBijhouden(blokkeertijdKeypadscanPCF8574, startUS);
    }
#endif
  }

  if (nu - tijdstipVorigRapport >= I2C_HERSTELTEST_RAPPORT_ELKE_MS) {
    tijdstipVorigRapport = nu;
    aantalRapporten++;

    GA_SERIAL.print(F("Rapport ")); GA_SERIAL.println(aantalRapporten);
    RapportRegelTonen(F("  ADS1115 (FsrRfp-meting)"), blokkeertijdMetingADS1115);
#if ((INPUT_KANAAL_CONFIG) & INPUT_TYPE_PCF8574)
    RapportRegelTonen(F("  PCF8574 (keypadscan)"), blokkeertijdKeypadscanPCF8574);
#endif

    // Ook het scherm meten: Print() test eerst het LCD (runtime-herstel) en schrijft dan. Een volgende Print() na een hotplug toont S6.
    const unsigned long startUS = micros();
    Screen->Print("Hersteltest", String(aantalRapporten));
    GA_SERIAL.print(F("  Screen->Print(): "));
    GA_SERIAL.print((micros() - startUS) / 1000.0, 2);
    GA_SERIAL.println(F(" ms"));

    if (aantalRapporten == 5) GA_SERIAL.println(F("JIJ: trek de draad van SDA uit de ADS1115. Druk daarna 1 + Enter."));
    if (aantalRapporten == 10) GA_SERIAL.println(F("JIJ: steek de draad van SDA weer in de ADS1115. Druk daarna 1 + Enter."));

    if (aantalRapporten == 5 || aantalRapporten == 10) {
      while (GA_SERIAL.available()) GA_SERIAL.read();
      while (GA_SERIAL.read() != '1') { ; }
    }

    if (aantalRapporten == 15) {
      GA_SERIAL.println(F("KLAAR. OK als je eerst CRITICAL zag en daarna GB407. Anders FOUT."));
      while (true) { ; }
    }
  }
}