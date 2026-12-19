// ============================================================================
// Sensor: BioAmpEXGPill_EMG_Envelop
// ============================================================================
// Upside Down Labs BioAmp EXG Pill, OUT via ADC (ADS1115 AIN0)
// Bron: https://docs.upsidedownlabs.tech/hardware/bioamp/bioamp-exg-pill/index.html
// Officieel voorbeeld: EMGEnvelop.ino
// Biosignalen: nooit op een persoon testen zonder geschikte elektrische isolatie/veiligheidscontrole (VEILIGHEID.md).
// Aansluiting gebruikte I2C-parent/Extender: SDA -> board-SDA, SCL -> board-SCL; GND -> board-GND.
// UNO R4 Minima/WiFi: fysieke SDA- en SCL-header (bij R4 Minima ook A4=SDA, A5=SCL); UNO Q: board-SDA/SCL.
// ESP32 D1 UNO R32: SDA=GPIO21, SCL=GPIO22 (bestaand FrameWork-boardprofiel).
// ESP32-S3 ARDI-32: SDA=GPIO38, SCL=GPIO39; DEV: SDA=GPIO8, SCL=GPIO9 (FrameWork-profiel).
// RP2040 Cytron Maker UNO: SDA=GPIO20, SCL=GPIO21 (ook Maker/Grove 6).
// STM32 F401RE Nucleo: SDA=PB9, SCL=PB8 (bestaand FrameWork-boardprofiel).
// Voeding VCC en GND volgens het concrete modulebord; controleer I2C-logicaniveau, pull-ups en eventuele levelshifting.
// Bij een analoge sensor is dit de bus van de ADC-Extender, NIET een I2C-aansluiting op de sensor zelf.
// Sluit de analoge sensoruitgang op het in de code/configuratie gebruikte ADC-kanaal aan.
// De analoge sensoruitgang gaat in deze sketch naar ADS1115 AIN0.
// ============================================================================

#include <GroeiAcademie.h>
#if SENSOR_BIOAMPEXGPILL_AANTAL != 1
#error Zet SENSOR_BIOAMPEXGPILL_AANTAL in src/Configuratie/Sensoren/ConfigBioAmpEXGPill.h op 1 voor deze hardwaretest.
#endif
#if SENSOR_BIOAMPEXGPILL_MEETMETHODE != BIOAMPEXGPILL_MEETMETHODE_EMG
#error Zet SENSOR_BIOAMPEXGPILL_MEETMETHODE op BIOAMPEXGPILL_MEETMETHODE_EMG voor deze hardwaretest.
#endif
#if EXTENDER_ADS1115_AANTAL < 1
#error Zet EXTENDER_ADS1115_AANTAL in src/Configuratie/Extenders/ConfigADS1115.h op minstens 1.
#endif
// De ADS1115 haalt hoogstens zoveel metingen per seconde als EXTENDER_ADS1115_DATARATE toelaat (4 = 128 SPS, 5 = 250, 6 = 475, 7 = 860).
#if (EXTENDER_ADS1115_DATARATE == 7 && 500 > 860) || \
    (EXTENDER_ADS1115_DATARATE == 6 && 500 > 475) || \
    (EXTENDER_ADS1115_DATARATE == 5 && 500 > 250) || \
    (EXTENDER_ADS1115_DATARATE == 4 && 500 > 128) || \
    (EXTENDER_ADS1115_DATARATE == 3 && 500 > 64) || \
    (EXTENDER_ADS1115_DATARATE == 2 && 500 > 32) || \
    (EXTENDER_ADS1115_DATARATE == 1 && 500 > 16) || \
    ((EXTENDER_ADS1115_DATARATE < 1 || EXTENDER_ADS1115_DATARATE > 7) && 500 > 8)
#error EXTENDER_ADS1115_DATARATE is te traag voor de vaste EMG-frequentie van 500 Hz; verhoog EXTENDER_ADS1115_DATARATE.
#endif
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE && DATA_LAYER_CONFIG != DATA_TYPE_DIRECT
#error Zet DATA_LAYER_CONFIG op DATA_TYPE_NONE of DATA_TYPE_DIRECT.
#endif
ExtenderADS1115 extenderADS1115(&Native, GedeeldeBusComponent::ADC_ADS1115,
  I2C_ADDRESS_EXTENDER_ADS1115_1, HardwareResourcePin::NP_SDA,
  HardwareResourcePin::NP_SCL, EXTENDER_ADS1115_1_ALERT_RDY,
  HardwareResourceToegang::GEDEELD);
BioAmpEXGPill* sensorBioAmpEXGPill = nullptr;
void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  const unsigned long startTijd = millis();
  while (!GA_SERIAL && millis() - startTijd < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Sensor_BioAmpEXGPill_EMG_Envelop"));
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
  GA_SERIAL.println(Data ? F("DATA: OK") : F("DATA: FOUT"));
  if (Data == nullptr) return;
#else
  GA_SERIAL.println(F("LET OP: extra meetkanalen vereisen DATA_TYPE_DIRECT in UserConfig.h."));
#endif
  sensorBioAmpEXGPill = GedeeldeBusNewComponent<BioAmpEXGPill>(&extenderADS1115,
    GedeeldeBusComponent::BioAmpEXGPill,
    static_cast<uint8_t>(ExtenderADS1115::ExtenderPins::EP_AIN0),
    HardwareResourceToegang::GEDEELD);
  GA_SERIAL.println(sensorBioAmpEXGPill ? F("BioAmpEXGPill lifecycle: OK") : F("BioAmpEXGPill lifecycle: FOUT"));
}
// Per gefilterd sample: de EMG-envelop (voortschrijdend gemiddelde van |EMG|, maal 2), een maat voor spierkracht.
unsigned long tijdstipLaatsteUitvoer = 0;
void loop() {
  if (!sensorBioAmpEXGPill) return;
  float sample;
  if (!sensorBioAmpEXGPill->LeesHoofdwaarde(sample)) return;   // vast ritme: alleen een nieuw sample telt
  float envelop;
  if (!sensorBioAmpEXGPill->LeesEMGEnvelop(envelop)) return;
  // 500 samples per seconde is te veel voor de seriële monitor: om de 20 ms tonen.
  if (millis() - tijdstipLaatsteUitvoer < 20) return;
  tijdstipLaatsteUitvoer = millis();
  GA_SERIAL.println(envelop);
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
  GA_SERIAL.print(F("Via Data, EMG-envelop: "));
  GA_SERIAL.println(sensorBioAmpEXGPill->ReadQueueOrStackFloat(3));
#endif
}
