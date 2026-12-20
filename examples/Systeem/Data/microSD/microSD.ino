// ============================================================================
// Data: microSD
// ============================================================================
// Basis-lifecycletest voor Data microSD SPI.
// ============================================================================
// Sluit één van de twee microSD-modules aan (beide gebruiken CS D8).
//
// Aansluiten (MicroSD Card Adapter: HW-125, UNO R4):
//   GND  -> GND,
//   VCC  -> 5V,
//   MISO -> D12,
//   MOSI -> D11,
//   SCK  -> D13,
//   CS   -> D8 (DATA_LAYER_MICROSD_SPI_1_CS_PIN).
//
// Of aansluiten (Adafruit Micro-SD Breakout board+, UNO R4):
//   5V   -> 5V,
//   3V   blijft los,
//   GND  -> GND,
//   CLK  -> D13 (SCK),
//   DO   -> D12 (MISO),
//   DI   -> D11 (MOSI),
//   CS   -> D8 (DATA_LAYER_MICROSD_SPI_1_CS_PIN),
//   CD   blijft los.
// ============================================================================

#include <GroeiAcademie.h>

#if !((DATA_LAYER_CONFIG) & DATA_TYPE_MICROSD_SPI)
  #error Voeg DATA_TYPE_MICROSD_SPI toe aan DATA_LAYER_CONFIG voor deze test.
#endif

#if DATA_LAYER_MICROSD_SPI_AANTAL < 1
  #error Zet DATA_LAYER_MICROSD_SPI_AANTAL op minstens 1 voor deze test.
#endif

#ifdef DATA_LAYER_MICROSD_SPI_1_CS_EXTENDER
// CS via een Extender: de gekozen Extender moet werken vóór Data.
GedeeldeBusNode* extenderCS = nullptr;
#endif

void ToonResultaat(const __FlashStringHelper* stap, bool gelukt) {
  GA_SERIAL.print(stap);
  GA_SERIAL.print(F(": "));
  GA_SERIAL.println(gelukt ? F("OK") : F("FOUT"));
}

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: microSD"));

#ifdef DATA_LAYER_MICROSD_SPI_1_CS_EXTENDER
#if EXTENDER_PCF8574_AANTAL > 0
  if (DATA_LAYER_MICROSD_SPI_1_CS_EXTENDER == GedeeldeBusComponent::DIGITAL_PINS_PCF8574) extenderCS = GedeeldeBusNewComponent<ExtenderPCF8574>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, I2C_ADDRESS_EXTENDER_PCF8574_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8574_1_INT);
#endif

#if EXTENDER_PCF8575_AANTAL > 0
  if (DATA_LAYER_MICROSD_SPI_1_CS_EXTENDER == GedeeldeBusComponent::DIGITAL_PINS_PCF8575) extenderCS = GedeeldeBusNewComponent<ExtenderPCF8575>(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8575, I2C_ADDRESS_EXTENDER_PCF8575_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8575_1_INT);
#endif

#if EXTENDER_MCP23017_AANTAL > 0
  if (DATA_LAYER_MICROSD_SPI_1_CS_EXTENDER == GedeeldeBusComponent::DIGITAL_PINS_MCP23017) extenderCS = GedeeldeBusNewComponent<ExtenderMCP23017>(&Native, GedeeldeBusComponent::DIGITAL_PINS_MCP23017, I2C_ADDRESS_EXTENDER_MCP23017_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_MCP23017_1_INTA, EXTENDER_MCP23017_1_INTB, EXTENDER_MCP23017_1_RESET);
#endif

  ToonResultaat(F("Extender voor CS"), extenderCS != nullptr);
#endif

  if (Data == nullptr) Data = GedeeldeBusNewComponent<struct Data>();
  ToonResultaat(F("Data aanmelden/controleren/inpluggen/activeren"), Data != nullptr);

  if (Data == nullptr) {
    GA_SERIAL.println(F("RESULTAAT: FOUT"));
    return;
  }

  struct DataMICROSDviaSPI* microSD = Data->MICROSDviaSPI[0];

  if (microSD == nullptr) {
    GA_SERIAL.println(F("microSD: FOUT"));
    return;
  }

  File32 myFile = microSD->open("test.txt", O_RDWR | O_CREAT | O_AT_END);
  if (myFile) {
    myFile.println("testing 1, 2, 3.");
    myFile.close();
  } else {
    GA_SERIAL.println(F("Schrijven: FOUT"));
    return;
  }

  myFile = microSD->open("test.txt", O_RDONLY);
  if (myFile) {
    while (myFile.available()) {
      GA_SERIAL.write(myFile.read());
    }
    myFile.close();
  } else {
    GA_SERIAL.println(F("Lezen: FOUT"));
  }
}

void loop() {}
