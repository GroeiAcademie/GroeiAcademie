// ============================================================================
// Extender: PCA9685, test OE-pin bij uitval (T2-10)
// ============================================================================
// De OE-pin (EXTENDER_PCA9685_1_OE_PIN) zet alle 16 uitgangen in één keer uit, ook als de I2C-bus hangt.
// Aansluiten: de OE-pin van het board naar OE van de PCA9685; een LED (met weerstand) op PWM-uitgang 0.
// Werkwijze: laat de sketch lopen (LED brandt half), maak de PCA9685 los (SDA of voeding van de logica)
// tot hij uitgeschakeld is, en sluit hem daarna terug aan.
// Verwacht: OE-pin LOW zolang alles werkt; HIGH zodra de PCA9685 uitgeschakeld is; na herstel weer LOW.
// De OE-pin wordt exclusief geclaimd in GedeeldeBus; kies een vrije, ondersteunde boardpin.
// Aansluiting gebruikte I2C-parent/Extender: SDA -> board-SDA, SCL -> board-SCL; GND -> board-GND.
// UNO R4 Minima/WiFi: fysieke SDA- en SCL-header (bij R4 Minima ook A4=SDA, A5=SCL); UNO Q: board-SDA/SCL.
// ESP32 D1 UNO R32: SDA=GPIO21, SCL=GPIO22 (bestaand FrameWork-boardprofiel).
// ESP32-S3 ARDI-32: SDA=GPIO38, SCL=GPIO39; DEV: SDA=GPIO8, SCL=GPIO9 (FrameWork-profiel).
// RP2040 Cytron Maker UNO: SDA=GPIO20, SCL=GPIO21 (ook Maker/Grove 6).
// STM32 F401RE Nucleo: SDA=PB9, SCL=PB8 (bestaand FrameWork-boardprofiel).
// Voeding VCC en GND volgens het concrete modulebord; controleer I2C-logicaniveau, pull-ups en eventuele levelshifting.
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_PCA9685_AANTAL != 1
  #error Zet EXTENDER_PCA9685_AANTAL in src/Configuratie/Extenders/ConfigPCA9685.h op 1 voor deze test.
#endif
#if !defined(EXTENDER_PCA9685_1_OE_PIN)
  #error Zet EXTENDER_PCA9685_1_OE_PIN op een vrije pin van het board voor deze test.
#endif

ExtenderPCA9685 extender(&Native, GedeeldeBusComponent::PWM_PCA9685, I2C_ADDRESS_EXTENDER_PCA9685_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL);

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  const unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Extender_PCA9685_Test_OE_Pin"));

  GA_SERIAL.println(F("=== PCA9685 test OE-pin bij uitval (T2-10) ==="));
  const bool gelukt = extender.aanmelden() && extender.controleren() && extender.inpluggen() && extender.activeren();
  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}

void loop() {
  const bool gelukt = extender.WriteExtenderPWM(0, 2048);   // met runtime-herstel (D042)
  GA_SERIAL.print(millis());
  GA_SERIAL.print(F(" ms | PWM 0 gezet: "));
  GA_SERIAL.print(gelukt ? F("ja") : F("nee"));
  GA_SERIAL.print(F(" | PCA9685 actief: "));
  GA_SERIAL.print(extender.actief ? F("ja") : F("nee"));
  GA_SERIAL.print(F(" | opeenvolgende fouten: "));
  GA_SERIAL.print(static_cast<int>(extender.toestandTijdensRuntime.aantalOpeenvolgendeFouten));
  GA_SERIAL.print(F(" | OE-pin: "));
  GA_SERIAL.println(digitalRead(EXTENDER_PCA9685_1_OE_PIN) == HIGH ? F("HIGH (uitgangen uit)") : F("LOW (uitgangen aan)"));
  delay(200);
}
