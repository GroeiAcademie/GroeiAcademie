// ============================================================================
// Data: HC-05 (Bluetooth)
// ============================================================================
// De HC-05 gedraagt zich als een seriële poort: wat je naar GA_SENSOR_SERIAL schrijft,
// komt draadloos aan op een gsm of pc (seriële Bluetooth-app of seriële monitor).
// Geen eigen klasse nodig.
//
// Spanningsdeler voor RX (D1 geeft 5 V, de RX van de HC-05 verwacht 3,3 V):
//   RX van de HC-05 ──┬── 1 kΩ ── D1
//                     │
//                    2 kΩ
//                     │
//                    GND
//
// Aansluiten (HC-05-module, UNO R4):
//   STATE blijft los,
//   RX    -> D1 (TX van Serial1) via de spanningsdeler,
//   TX    -> D0 (RX van Serial1),
//   GND   -> GND,
//   +5V   -> 5V,
//   EN*   blijft los.
//
// RX-pin / TX-pin van GA_SENSOR_SERIAL op andere boards (src/Configuratie/SystemConfig.h):
//   UNO Q, ESP32-S3 ARDI-32, RP2040 Cytron Maker UNO: D0 / D1
//   ESP32 D1 UNO R32 en ESP32-S3 DEV: D2 / D3
//   STM32 F401RE Nucleo: D2 / D8
//
// Standaardsnelheid van de HC-05: 9600 baud.
// UNO Q: bij elke reset stuurt Zephyr een opstartmelding over Serial1; die komt ook op de gsm.
// Via een UART-Extender (SC16IS752, MAX14830) kan hetzelfde met GetExtenderStream() en StartExtenderUART().
// Classic Bluetooth: werkt niet met een iPhone.
//
// Configuratie: geen.
//
// WAT JE MOET DOEN:
//   1. Upload HC05.ino en open de Serial Monitor van de UNO R4.
//   2. Koppel de laptop met "HC-05": in Windows via Instellingen, Bluetooth en apparaten, Apparaat toevoegen. De code is 1234, anders 0000.
//   3. Open een tweede Arduino IDE. Kies bij Hulpmiddelen, Poort een van de nieuwe COM-poorten van de HC-05, en open Serial Monitor op 9600 baud.
//      Verschijnt er niets, kies dan de andere nieuwe COM-poort.
//   4. Stuur tekst vanuit de tweede Arduino IDE.
//
// TE CONTROLEREN:
//   1. In de Serial Monitor van de UNO R4: "TEST: HC05" en "HC-05: GA_SENSOR_SERIAL gestart".
//   2. In het tweede venster: elke seconde "GroeiAcademie: 1", "GroeiAcademie: 2", enzovoort.
//   3. De tekst uit het tweede venster verschijnt in de Serial Monitor van de UNO R4.
//   4. De LED van de HC-05 knippert traag zodra er verbinding is.
//
// OPMERKING:
//   - Werkt alleen de richting van de laptop naar de UNO, en komt er niets op de laptop:
//     kijk de spanningsdeler op RX na. RX moet op het knooppunt zitten, en de 2 kΩ moet naar GND gaan.
//   - Krijg je rare tekens op de laptop: zet die Serial Monitor op 9600 baud.
// ============================================================================

#include <GroeiAcademie.h>

#if BOARD_VERSION == BOARD_STM32F4_NUCLEO64_F401RE
// De STM32-core maakt standaard alleen Serial aan.
// Daarom maakt dit sketch Serial1 aan op de pinnen van GA_SENSOR_SERIAL.
Uart Serial1(NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_RX), NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_TX));
#endif

const unsigned long baudHC05 = 9600;
unsigned long tijdLaatsteBericht = 0;

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  const unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: HC05"));
  #if defined(ARDUINO_ARCH_ESP32)
  GA_SENSOR_SERIAL.begin(baudHC05, SERIAL_8N1, NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_RX), NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_TX));
  #else
  GA_SENSOR_SERIAL.begin(baudHC05);
  #endif
  GA_SERIAL.println(F("HC-05: GA_SENSOR_SERIAL gestart"));
}

void loop() {
  // Elke seconde een bericht naar de gsm.
  if (millis() - tijdLaatsteBericht >= 1000UL) {
    tijdLaatsteBericht = millis();
    GA_SENSOR_SERIAL.print(F("GroeiAcademie: "));
    GA_SENSOR_SERIAL.println(millis() / 1000UL);
  }
  // Wat de gsm stuurt, verschijnt in de seriële monitor.
  while (GA_SENSOR_SERIAL.available()) GA_SERIAL.write(GA_SENSOR_SERIAL.read());
}
