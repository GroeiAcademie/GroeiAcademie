// ============================================================================
// Sensor Mixed Pins
// ============================================================================
// Voorbeeld van een sensor met pinnen op het board en op een Extender: D2 en D3 op het board, P0 en P1 op een PCF8574.
// Een tweede sensor gebruikt P2 en P3 van dezelfde PCF8574. De twee mogen elkaar niet storen.
//
// Aansluiten (PCF8574-module, UNO R4):
//   VCC          -> 5V,
//   GND          -> GND,
//   SDA          -> SDA,
//   SCL          -> SCL,
//   A0, A1 en A2 -> GND (adres 0x20),
//   INT          blijft los,
//   P0           -> P1 (met een draad),
//   P2           -> P3 (met een draad).
//
// Aansluiten (draad op het board, UNO R4):
//   D2 -> D3.
//
// SDA en SCL op andere boards:
//   ESP32 D1 UNO R32:         SDA = GPIO21, SCL = GPIO22
//   ESP32-S3 ARDI-32:         SDA = GPIO38, SCL = GPIO39
//   ESP32-S3 DEV:             SDA = GPIO8,  SCL = GPIO9
//   RP2040 Cytron Maker UNO:  SDA = GPIO20, SCL = GPIO21
//   STM32 F401RE Nucleo:      SDA = PB9,    SCL = PB8
//
// Configuratie:
//   src/Configuratie/UserConfig.h:               #define GEDEELDE_BUS_MIXED_PINS 1
//   src/Configuratie/Extenders/ConfigPCF8574.h:  #define EXTENDER_PCF8574_AANTAL 1
//                                                #define I2C_ADDRESS_EXTENDER_PCF8574_1 0x20
// ============================================================================

#include <GroeiAcademie.h>

#if !GEDEELDE_BUS_MIXED_PINS
  #error Zet GEDEELDE_BUS_MIXED_PINS op 1 voor dit voorbeeld.
#endif

#if EXTENDER_PCF8574_AANTAL < 1
  #error Zet EXTENDER_PCF8574_AANTAL in src/Configuratie/Extenders/ConfigPCF8574.h op minstens 1 voor dit voorbeeld.
#endif

// De Extender: zoals altijd een gewoon component onder Native.
ExtenderPCF8574 extenderA(&Native, GedeeldeBusComponent::DIGITAL_PINS_PCF8574, I2C_ADDRESS_EXTENDER_PCF8574_1, HardwareResourcePin::NP_SDA, HardwareResourcePin::NP_SCL, EXTENDER_PCF8574_1_INT);

// De sensor: hangt onder Native (niet onder de Extender), want hij heeft ook pinnen op het board.
struct MixedSensor : Sensor {
  uint8_t exclusief_[4];
  GedeeldeBusNode* ownerClaims[4];   // per exclusieve pin: nullptr = het board, anders de Extender waarop die pin zit

  MixedSensor(GedeeldeBusNode* parent, GedeeldeBusNode* extender)
    : Sensor(parent, { nullptr, 0, exclusief_, 4 }, GedeeldeBusComponent::GC_SENSOR) {
    exclusief_[0] = static_cast<uint8_t>(HardwareResourcePin::NP_D2);                 ownerClaims[0] = nullptr;
    exclusief_[1] = static_cast<uint8_t>(HardwareResourcePin::NP_D3);                 ownerClaims[1] = nullptr;
    exclusief_[2] = static_cast<uint8_t>(ExtenderPCF8574::ExtenderPins::EP_P0);       ownerClaims[2] = extender;
    exclusief_[3] = static_cast<uint8_t>(ExtenderPCF8574::ExtenderPins::EP_P1);       ownerClaims[3] = extender;
    ownerClaim = ownerClaims;   // vanaf hier controleert GedeeldeBus elke pin in zijn eigen gebied
  }

  // Eén pin schrijven, waar die ook zit. index = plaats in exclusief_[]. false = de Extender nam het niveau niet aan.
  bool WriteSensorPin(uint8_t index, uint8_t niveau) {
    if (ownerClaims[index] != nullptr) {
      return ownerClaims[index]->WriteExtenderPin(exclusief_[index], niveau);
    }

    digitalWrite(NativeArduinoPinVan(static_cast<HardwareResourcePin>(exclusief_[index])), niveau);
    return true;
  }

  // Eén pin lezen, waar die ook zit.
  uint8_t ReadSensorPin(uint8_t index) {
    if (ownerClaims[index] != nullptr) return ownerClaims[index]->ReadExtenderPin(exclusief_[index]);
    return digitalRead(NativeArduinoPinVan(static_cast<HardwareResourcePin>(exclusief_[index])));
  }

  // Inpluggen: de Extender moet al werken; daarna de richting van elke pin zetten.
  bool inpluggen() override {
    if (ingeplugd) return true;

    for (uint8_t index = 0; index < 4; index++) {
      if (ownerClaims[index] != nullptr && !ownerClaims[index]->actief) return false;
    }

    if (!Sensor::inpluggen()) return false;

    // D2 en EP_P0 als uitgang, D3 en EP_P1 als ingang.
    pinMode(NativeArduinoPinVan(HardwareResourcePin::NP_D2), OUTPUT);
    pinMode(NativeArduinoPinVan(HardwareResourcePin::NP_D3), INPUT);
    // Mislukt een pinrichting, dan is de sensor niet ingeplugd: een volgende poging begint opnieuw.
    ingeplugd = ownerClaims[2]->SetExtenderPinMode(exclusief_[2], OUTPUT) && ownerClaims[3]->SetExtenderPinMode(exclusief_[3], INPUT);
    return ingeplugd;
  }
};

MixedSensor mixedSensorPins(&Native, &extenderA);

// Een tweede sensor op dezelfde PCF8574: P2 als uitgang, P3 als ingang.
struct ExtenderSensor : Sensor {
  uint8_t exclusief_[2];

  ExtenderSensor(GedeeldeBusNode* parent) : Sensor(parent, { nullptr, 0, exclusief_, 2 }, GedeeldeBusComponent::GC_SENSOR) {
    exclusief_[0] = static_cast<uint8_t>(ExtenderPCF8574::ExtenderPins::EP_P2);
    exclusief_[1] = static_cast<uint8_t>(ExtenderPCF8574::ExtenderPins::EP_P3);
  }

  bool Activeren() override {
    return parent->SetExtenderPinMode(exclusief_[0], OUTPUT) && parent->SetExtenderPinMode(exclusief_[1], INPUT);
  }
};

ExtenderSensor extenderSensorPins(&extenderA);

// Alle uitgangen zetten en alle ingangen nalezen. Elke sensor krijgt een eigen niveau.
bool TestBothSensors(uint8_t mixedLevel, uint8_t extenderLevel) {
  const bool mixedWritten = mixedSensorPins.WriteSensorPin(0, mixedLevel) && mixedSensorPins.WriteSensorPin(2, mixedLevel);
  const bool extenderWritten = extenderA.WriteExtenderPin(extenderSensorPins.exclusief_[0], extenderLevel);

  const uint8_t readD3 = mixedSensorPins.ReadSensorPin(1);
  const uint8_t readP1 = mixedSensorPins.ReadSensorPin(3);
  const uint8_t readP3 = extenderA.ReadExtenderPin(extenderSensorPins.exclusief_[1]);

  GA_SERIAL.print(F("Sensor 1 op "));
  GA_SERIAL.print(mixedLevel);
  GA_SERIAL.print(F(": D3 = "));
  GA_SERIAL.print(readD3);
  GA_SERIAL.print(F("   EP_P1 = "));
  GA_SERIAL.print(readP1);
  GA_SERIAL.print(F("   Sensor 2 op "));
  GA_SERIAL.print(extenderLevel);
  GA_SERIAL.print(F(": EP_P3 = "));
  GA_SERIAL.println(readP3);

  return mixedWritten && extenderWritten && readD3 == mixedLevel && readP1 == mixedLevel && readP3 == extenderLevel;
}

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
  GA_SERIAL.println(F("TEST: Sensor_MixedPins"));

  // Eerst de Extender, dan de sensor: de sensor gebruikt pinnen van die Extender.
  ToonResultaat(F("Extender A"), extenderA.aanmelden() && extenderA.controleren() && extenderA.inpluggen() && extenderA.activeren());
  ToonResultaat(F("Sensor Mixed Pins"), mixedSensorPins.aanmelden() && mixedSensorPins.controleren() && mixedSensorPins.inpluggen() && mixedSensorPins.activeren());
  ToonResultaat(F("Sensor op de Extender"), extenderSensorPins.aanmelden() && extenderSensorPins.controleren() && extenderSensorPins.inpluggen() && extenderSensorPins.activeren());

  if (!mixedSensorPins.actief || !extenderSensorPins.actief) {
    ToonResultaat(F("RESULTAAT Twee sensoren"), false);
    return;
  }

  // Elke combinatie van hoog en laag: alleen zo zie je dat de ene sensor de andere niet stoort.
  bool gelukt = TestBothSensors(HIGH, LOW);
  gelukt = TestBothSensors(LOW, HIGH) && gelukt;
  gelukt = TestBothSensors(HIGH, HIGH) && gelukt;
  gelukt = TestBothSensors(LOW, LOW) && gelukt;
  ToonResultaat(F("RESULTAAT Twee sensoren"), gelukt);
}

void loop() {
  if (!mixedSensorPins.actief) return;

  const bool highWritten = mixedSensorPins.WriteSensorPin(0, HIGH) &&   // D2 op het board
                           mixedSensorPins.WriteSensorPin(2, HIGH);     // EP_P0 op de PCF8574

  GA_SERIAL.print(F("D3 = "));
  GA_SERIAL.print(mixedSensorPins.ReadSensorPin(1));
  GA_SERIAL.print(F("   EP_P1 = "));
  GA_SERIAL.println(mixedSensorPins.ReadSensorPin(3));

  delay(500);
  const bool lowWritten = mixedSensorPins.WriteSensorPin(0, LOW) && mixedSensorPins.WriteSensorPin(2, LOW);

  if (!highWritten || !lowWritten) {
    GA_SERIAL.println(F("Schrijven: FOUT"));
  }
  delay(500);
}
