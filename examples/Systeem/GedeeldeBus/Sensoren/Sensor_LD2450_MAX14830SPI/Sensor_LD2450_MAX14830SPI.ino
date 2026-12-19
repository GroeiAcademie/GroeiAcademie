// Sensor: LD2450 via MAX14830SPI.
// Bestaande FrameWork-API en bestaande Extenderconstructor uit de actuele broncode.
// Configuratie via UserConfig.h, src/Configuratie/Extenders/ConfigMAX14830I2C.h, src/Configuratie/Extenders/ConfigMAX14830SPI.h en src/Configuratie/Sensoren/ConfigLD2450.h. Voeding, GND en signaalniveau fysiek controleren.
// Hardwarewerking en compilatie zijn nog niet bewezen.
// UART-kanaal 0. De bestaande Sensor-Activeren() stelt de kanaalbaudrate in. Controleer werkelijke moduleklok en RX/TX.

#include <GroeiAcademie.h>

#if SENSOR_LD2450_AANTAL != 1
  #error Zet SENSOR_LD2450_AANTAL in src/Configuratie/Sensoren/ConfigLD2450.h op 1 voor deze test.
#endif
#if DATA_LAYER_CONFIG != DATA_TYPE_NONE
  #error Zet DATA_LAYER_CONFIG op DATA_TYPE_NONE voor deze test.
#endif

#if EXTENDER_MAX14830_BRONKLOK_HZ == 0
  #error Stel EXTENDER_MAX14830_BRONKLOK_HZ in op de werkelijke oscillatorfrequentie van jouw MAX14830-module voordat je deze test uitvoert.
#endif

#if EXTENDER_MAX14830_SPI_AANTAL == 0
  #error Zet EXTENDER_MAX14830_SPI_AANTAL in src/Configuratie/Extenders/ConfigMAX14830SPI.h op minstens 1 voor deze test.
#endif

#if EXTENDER_MAX14830_SPI_AANTAL == 1
ExtenderMAX14830SPI extender(
  &Native,
  GedeeldeBusComponent::UART_MAX14830,
  EXTENDER_MAX14830_SPI_1_CS_PIN, HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, EXTENDER_MAX14830_SPI_1_IRQ
);
#else
ExtenderMAX14830SPI extender(
  &Native,
  GedeeldeBusComponent::UART_MAX14830,
  HardwareResourcePin::NP_SCK, HardwareResourcePin::NP_MISO, HardwareResourcePin::NP_MOSI, 0
);
#endif

LD2450* sensor = nullptr;

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  while (!GA_SERIAL) { ; }
  GA_SERIAL.println(F("TEST: Sensor_LD2450_MAX14830SPI"));
  GA_SERIAL.println(F("MEETTEST: Beweeg en controleer X, Y en afstand uit geldige radarframes."));
  sensor = GedeeldeBusNewComponent<LD2450>(&extender, GedeeldeBusComponent::LD2450, static_cast<uint8_t>(ExtenderMAX14830SPI::ExtenderPins::EP_UART0));
  GA_SERIAL.println(sensor ? F("LIFECYCLE: OK") : F("LIFECYCLE: FOUT"));
}

void loop() {
  if (sensor == nullptr) return;
  float waarde = NAN;
  if (sensor->LeesHoofdwaarde(waarde)) {
    GA_SERIAL.print(F("Afstand dichtstbijzijnde doel (mm): "));
    GA_SERIAL.println(waarde);
    float x = NAN;
    float y = NAN;
    if (sensor->LeesPositie(x, y)) {
      GA_SERIAL.print(F("X (mm): ")); GA_SERIAL.println(x);
      GA_SERIAL.print(F("Y (mm): ")); GA_SERIAL.println(y);
    } else {
      GA_SERIAL.println(F("Positie: GEEN GELDIG DOEL"));
    }
  }
  // Geen volledig ontvangen/valide frame is geen fout in deze loop; volgende iteratie probeert opnieuw.
}
