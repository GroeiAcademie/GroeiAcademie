// ============================================================================
// Sensor: TTP223_Metingen
// ============================================================================
// Hardwaretest voor TTP223_Metingen binnen de bestaande Sensor-architectuur.
// Configuratie: Zet SENSOR_TTP223_AANTAL op 1 in de bestaande configuratie om deze sketch te testen.
// Serial toont aanraakstatus, aantal gebeurtenissen en duur.
// Signaaluitgang van de sensor -> fysieke Arduino D2 (NP_D2); GND gemeenschappelijk.
// VCC en eventuele levelshifting volgens de concrete module-uitvoering.
// ============================================================================

#include <GroeiAcademie.h>
#if SENSOR_TTP223_AANTAL == 0
#error Zet SENSOR_TTP223_AANTAL op 1 in src/Configuratie/Sensoren/ConfigTTP223.h om deze sketch te testen.
#endif
TTP223* sensorAanraking = nullptr;
void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Sensor_TTP223_Metingen"));
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>(DATA_LAYER_CONFIG);
  GA_SERIAL.println(Data ? F("DATA: OK") : F("DATA: FOUT"));
  if (Data == nullptr) return;
#else
  GA_SERIAL.println(F("LET OP: extra meetkanalen vereisen DATA_TYPE_DIRECT in UserConfig.h."));
#endif
  sensorAanraking = GedeeldeBusNewComponent<TTP223>(&Native, GedeeldeBusComponent::TTP223, HardwareResourcePin::NP_D2);
  GA_SERIAL.println(sensorAanraking ? F("TTP223 SENSOR: OK") : F("TTP223 SENSOR: FOUT"));
}
void loop() {
  if (!sensorAanraking) return;
  float status = NAN;
  uint32_t aantal = 0;
  unsigned long duur = 0;
  if (sensorAanraking->LeesHoofdwaarde(status)) {
    sensorAanraking->LeesAantalAanrakingen(aantal);
    sensorAanraking->LeesLaatsteAanraakduur(duur);
    static unsigned long laatsteRapport = 0;
    if (millis() - laatsteRapport >= 200) {
      laatsteRapport = millis();
      GA_SERIAL.print(F("aanraakstatus=")); GA_SERIAL.print(status);
      GA_SERIAL.print(F(" aantal=")); GA_SERIAL.print(aantal);
      GA_SERIAL.print(F(" duur_ms=")); GA_SERIAL.println(duur);
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
      GA_SERIAL.print(F("Via Data, aanraakstatus: "));
      GA_SERIAL.println(sensorAanraking->ReadQueueOrStackFloat(1));
      GA_SERIAL.print(F("Via Data, aantal: "));
      GA_SERIAL.println(sensorAanraking->ReadQueueOrStackUInt32(2));
      GA_SERIAL.print(F("Via Data, duur_ms: "));
      GA_SERIAL.println(sensorAanraking->ReadQueueOrStackUInt32(3));
#endif
    }
  }
}
