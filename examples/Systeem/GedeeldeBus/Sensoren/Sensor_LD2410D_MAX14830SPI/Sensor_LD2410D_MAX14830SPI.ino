// Sensor: LD2410D via MAX14830SPI.
// Bestaande FrameWork-API en bestaande Extenderconstructor uit de actuele broncode.
// Configuratie via UserConfig.h, src/Configuratie/Extenders/ConfigMAX14830I2C.h, src/Configuratie/Extenders/ConfigMAX14830SPI.h en src/Configuratie/Sensoren/ConfigLD2410D.h. Voeding, GND en signaalniveau fysiek controleren.
// Hardwarewerking en compilatie zijn nog niet bewezen.
// UART-kanaal 0. De bestaande Sensor-Activeren() stelt de kanaalbaudrate in. Controleer werkelijke moduleklok en RX/TX.

#include <GroeiAcademie.h>

#if SENSOR_LD2410D_AANTAL != 1
  #error Zet SENSOR_LD2410D_AANTAL in src/Configuratie/Sensoren/ConfigLD2410D.h op 1 voor deze test.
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

LD2410D* sensor = nullptr;

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  while (!GA_SERIAL) { ; }
  GA_SERIAL.println(F("TEST: Sensor_LD2410D_MAX14830SPI"));
  GA_SERIAL.println(F("MEETTEST: Beweeg, sta stil en verlaat het bereik; controleer geldige radarframes."));
  sensor = GedeeldeBusNewComponent<LD2410D>(&extender, GedeeldeBusComponent::LD2410D, static_cast<uint8_t>(ExtenderMAX14830SPI::ExtenderPins::EP_UART0), static_cast<uint8_t>(ExtenderMAX14830SPI::ExtenderPins::EP_GPIO0));   // OUT op GPIO0
  GA_SERIAL.println(sensor ? F("LIFECYCLE: OK") : F("LIFECYCLE: FOUT"));
}

void loop() {
  if (sensor == nullptr) return;
  // OUT (aanwezigheid) via GPIO0 van dezelfde Extender.
  {
    static unsigned long laatsteRapport = 0;
    if (millis() - laatsteRapport >= 500UL) {
      laatsteRapport = millis();
      bool toestand = false;
      if (sensor->ReadOUT(toestand)) {
        GA_SERIAL.print(F("OUT: "));
        GA_SERIAL.println(toestand);
      } else {
        GA_SERIAL.println(F("OUT: UITLEESFOUT"));
      }
    }
  }
  float waarde = NAN;
  if (sensor->LeesHoofdwaarde(waarde)) {
    GA_SERIAL.print(F("Aanwezigheid (0=geen, 1=beweging, 2=stil, 3=beide): "));
    GA_SERIAL.println(waarde);

  }
  // Geen volledig ontvangen/valide frame is geen fout in deze loop; volgende iteratie probeert opnieuw.
}
