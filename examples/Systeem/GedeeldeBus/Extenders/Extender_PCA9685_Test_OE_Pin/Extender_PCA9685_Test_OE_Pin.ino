// ============================================================================
// Extender: PCA9685, test OE-pin bij uitval (T2-10)
// ============================================================================
// De OE-pin (EXTENDER_PCA9685_1_OE_PIN) zet alle 16 uitgangen in één keer uit, ook als de I2C-bus hangt.
// Werkwijze: laat de sketch lopen (LED brandt half), maak de PCA9685 los (SDA of voeding van de logica) tot hij uitgeschakeld is, en sluit hem daarna terug aan.
// Verwacht: OE-pin LOW zolang alles werkt; HIGH zodra de PCA9685 uitgeschakeld is; na herstel weer LOW.
// De OE-pin wordt exclusief geclaimd in GedeeldeBus; kies een vrije, ondersteunde boardpin.
//
// Aansluiten (PCA9685-module, adres 0x40, UNO R4):
//   GND  -> GND,
//   OE   -> D7 (EXTENDER_PCA9685_1_OE_PIN),
//   SCL  -> SCL,
//   SDA  -> SDA,
//   VCC  -> 5V,
//   V+   blijft los.
//
// Aansluiten (LED met weerstand van 220 Ω, PCA9685-module):
//   PWM van uitgang 0 -> weerstand -> lange poot van de LED, korte poot van de LED -> GND.
//
// SDA en SCL op andere boards:
//   UNO R4 Minima/WiFi: fysieke SDA- en SCL-header (bij R4 Minima ook A4=SDA, A5=SCL); UNO Q: board-SDA/SCL.
//   ESP32 D1 UNO R32: SDA=GPIO21, SCL=GPIO22.
//   ESP32-S3 ARDI-32: SDA=GPIO38, SCL=GPIO39; DEV: SDA=GPIO8, SCL=GPIO9.
//   RP2040 Cytron Maker UNO: SDA=GPIO20, SCL=GPIO21 (ook Maker/Grove 6).
//   STM32 F401RE Nucleo: SDA=PB9, SCL=PB8.
//
// Configuratie:
//   src/Configuratie/Extenders/ConfigPCA9685.h:  #define EXTENDER_PCA9685_AANTAL 1
//   src/Configuratie/Extenders/ConfigPCA9685.h:  #define I2C_ADDRESS_EXTENDER_PCA9685_1 0x40
//   src/Configuratie/Extenders/ConfigPCA9685.h:  #define EXTENDER_PCA9685_1_OE_PIN 7
// ============================================================================

#include <GroeiAcademie.h>

#if EXTENDER_PCA9685_AANTAL != 1
  #error Zet EXTENDER_PCA9685_AANTAL in src/Configuratie/Extenders/ConfigPCA9685.h op 1 voor deze test.
#endif
#if !defined(EXTENDER_PCA9685_1_OE_PIN)
  #error Zet EXTENDER_PCA9685_1_OE_PIN op een vrije pin van het board voor deze test.
#endif

ExtenderPCA9685 extender(&Native, GedeeldeBusComponent::PWM_PCA9685, I2C_ADDRESS_EXTENDER_PCA9685_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL);

int vorigeOePin = -1;   // -1 = nog niets gemeld

void setup() {
  GA_SERIAL.begin(SERIAL_BAUDRATE);
  #if defined(DEBUG)
  while (!GA_SERIAL) { ; }
  #else
  const unsigned long startTijd = millis();
  while (!GA_SERIAL && (millis() - startTijd) < SERIAL_CONNECT_TIMEOUT_MS) { ; }
  #endif
  GA_SERIAL.println(F("TEST: Extender_PCA9685_Test_OE_Pin"));

  const bool gelukt = extender.aanmelden() && extender.controleren() && extender.inpluggen() && extender.activeren();
  GedeeldeBusPrintEnVerwijderTijdelijkeConflicten(&extender);
  GA_SERIAL.println(gelukt ? F("RESULTAAT: OK") : F("RESULTAAT: FOUT"));
}

void loop() {
  extender.WriteExtenderPWM(0, 2048);   // met runtime-herstel (D042)
  const int oePin = digitalRead(EXTENDER_PCA9685_1_OE_PIN);

  if (oePin != vorigeOePin) {
    GA_SERIAL.print(extender.actief ? F("PCA9685 actief: ja, ") : F("PCA9685 actief: nee, "));
    if (oePin == HIGH) GA_SERIAL.println(F("OE-pin HIGH: de LED is uit. Sluit SDA weer aan."));
    else if (vorigeOePin == -1) GA_SERIAL.println(F("OE-pin LOW: de LED brandt. Maak SDA los."));
    else GA_SERIAL.println(F("OE-pin LOW: de LED brandt. HERSTEL BEVESTIGD."));
    vorigeOePin = oePin;
  }

  delay(200);
}