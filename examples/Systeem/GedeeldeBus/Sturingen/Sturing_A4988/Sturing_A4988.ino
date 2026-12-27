// ============================================================================
// Sturing: A4988
// ============================================================================
// Maakt de A4988 aan. De motor beweegt niet.
// Motorvoeding: 8 V tot 35 V, met een condensator dicht bij VMOT.
// Stel de stroomlimiet van de A4988 in op je motor, voor je de motorvoeding aansluit.
// Laat de motor vrij draaien en maak nooit een draad van de motor los of vast onder spanning.
//
// Aansluiten (A4988-module, UNO R4):
//   VDD              -> 5V,
//   GND (naast VDD)  -> GND,
//   STEP             -> D6,
//   DIR              -> D7,
//   ENABLE           -> GND (altijd aan),
//   RESET            -> SLEEP (verbind deze twee met elkaar),
//   MS1, MS2 en MS3  blijft los,
//   VMOT             -> motorvoeding + (8 tot 35 V),
//   GND (naast VMOT) -> motorvoeding - en GND,
//   1A en 1B         -> eerste spoel van de stappenmotor,
//   2A en 2B         -> tweede spoel van de stappenmotor.
//
// D6 en D7 op andere boards:
//   UNO R4 Minima/WiFi en UNO Q: D6 en D7.
//   ESP32 D1 UNO R32: D6=GPIO27, D7=GPIO14.
//   ESP32-S3 ARDI-32: D6=GPIO9, D7=GPIO14; ESP32-S3 DEV: D6=GPIO3, D7=GPIO14.
//   RP2040 Cytron Maker UNO: D6=GPIO6, D7=GPIO7.
//   STM32 F401RE Nucleo: D6=PB10, D7=PA8.
//
// Configuratie:
//   src/Configuratie/Sturingen/ConfigA4988.h:  #define STURING_A4988_AANTAL 1
// ============================================================================

#include <GroeiAcademie.h>
#if STURING_A4988_AANTAL == 0
  #error Zet STURING_A4988_AANTAL in src/Configuratie/Sturingen/ConfigA4988.h op minstens 1 voor deze test.
#endif


A4988* a4988 = nullptr;
void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Sturing_A4988"));
  a4988 = GedeeldeBusNewComponent<A4988>(&Native, HardwareResourcePin::NP_D6, HardwareResourcePin::NP_D7);
  bool gelukt = a4988 != nullptr;
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}
void loop() {}
