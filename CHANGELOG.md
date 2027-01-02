# Changelog

Alle wijzigingen die je als gebruiker van het GroeiAcademie FrameWork merkt.

## 2.0.0

Nieuwe basis. Sketches voor 1.1.2 werken niet zonder aanpassing: zie "Overstappen van 1.1.2" en "Vervallen". Gebruikte je al een beta van 2.0.0, zie dan "Hernoemd tijdens de beta's".

### Nieuw

- **GedeeldeBus**: elk component meldt zich aan en het FrameWork controleert pinnen, adressen en conflicten voor het start: `GedeeldeBusNewComponent<...>()`.
- **Herstel tijdens het draaien**: valt een I2C-component weg, dan meldt het FrameWork dat (WARNING tot FATAL), schakelt het uit en start het weer zodra het antwoordt.
- **Foutcodes**: elke melding heeft een code, bv. `CRITICAL: GB302`. Zie `docs/Systeem/SCREEN_FOUTCODES.md`.
- **16 Extenders**: ADS1115, ADS1158, ADS7828, ADS7953, CD74HC4067, DS2482-800, MAX14830 (I2C en SPI), MCP23017, MCP23S17, PCA9685, PCF8574, PCF8575, SC16IS752 (I2C en SPI) en TCA9548A.
- **Sensoren**: 43 sensoren, voor onder andere beweging, hartslag, huidtemperatuur, geluid, druk, afstand en licht.
- **Sturingen**: A4988, ISD1820, L293D, L298N, MAX7219, MG996R, Relais, RGB-led, SG90, ULN2003 en WS2812.
- **Data**: metingen bewaren op EEPROM, FLASH, FRAM en microSD, of draadloos versturen via BLUETOOTH (HC-05) en RADIO (NRF24L01).
- **Klok**: met een DS3231 krijgen bestanden op microSD de juiste datum.
- **Pixelscherm** ST7735S (1,8 inch) naast ST7789.
- **Instellingen per component** in een eigen bestand onder `src/Configuratie/Extenders`, `Sensoren` en `Sturingen`.
- **I2C-tools** om modules te zoeken, te testen en te diagnosticeren, onder `examples/Systeem/Tools/I2C`.
- **Voorbeelden** met een menu in de Serial Monitor. Elke sketch vermeldt bovenaan de aansluitingen en de configuratie.
- **UNO Q** is experimenteel.

### Overstappen van 1.1.2

- Functies horen nu bij een object:
  - `PrintToScreen(...)` wordt `Screen->Print(...)`
  - `UitVoerenFunctieVolgensMappingMetToetsAanslag(...)` wordt `Input->UitVoerenFunctieVolgensMappingMetToetsAanslag(...)`
  - `ResetAlleTellers()` wordt `Stimulus.ResetAlleTellers()`, zo ook de andere functies van Stimulus
- `AANTAL_SENSOREN_AANWEZIG` wordt `FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1`.
- `PIN_SENSOR_1` tot `PIN_SENSOR_4` worden `FSR_RFP_ADC_PIN_SENSOR_1_SET_1` tot `FSR_RFP_ADC_PIN_SENSOR_4_SET_1`.
- `I2C_ADDRESS_ADS1115` wordt `I2C_ADDRESS_EXTENDER_ADS1115_1`.
- De druksensoren RFP602, FSR400 en FSR402 heten samen `FsrRfp` en meten via een ADC-Extender, standaard de ADS1115.
- `INPUT_KANAAL_CONFIG` is standaard `INPUT_TYPE_PCF8574` (was `INPUT_TYPE_DIGITAL`).
- `ADC_BITS` is standaard `15` en `DELAY_US` standaard `0`.
- Het Stimulus Shield v2.0.0 vervangt v1.1.2.
- Library `ADS1X15` van Rob Tillaart vervangt `Adafruit ADS1X15`.

### GedeeldeBus

- Elk component doorloopt altijd dezelfde stappen: `aanmelden()`, `controleren()`, `inpluggen()` en `activeren()`.
- Alleen de Extenders die je instelt met `EXTENDER_<NAAM>_AANTAL` of `INPUT_KANAAL_CONFIG` worden mee gecompileerd.
- Gemengde pinnen met `GEDEELDE_BUS_MIXED_PINS`: per exclusieve pin kies je het board of een Extender. FLASH en microSD kunnen CS zo op een PCF8574, PCF8575 of MCP23017 hebben.
- `StopSturing()` wordt aangeroepen bij uitval tijdens het draaien, bij afmelden en bij een mislukte activatie, ook bij het uitgevallen component zelf.
- Beperking: het herstel tijdens het draaien werkt alleen voor I2C.
- `Diagnose()` bestaat bij elk component als `DEBUG` aan staat, maar doet nog niets.
- Componentcodes zijn hernummerd per groep: 0x00-0x0F Input, 0x10-0x1F Output en Data, 0x20-0x7F Extender, 0x80-0xDF Sensor, 0xE0-0xFE Sturing, 0xFF ROOT. Gebruik de namen, geen vaste getallen.
- `GedeeldeBusInitialiseren()` heet `InitialiserenGedeeldeBus()`.

### Extenders

- ADS1115, PCF8574, PCF8575, MCP23017 en TCA9548A erven rechtstreeks van de library van Rob Tillaart: alle functies van die library blijven bruikbaar. De keuze tussen twee libraries of een eigen driver is vervallen.
- `ExtenderPCF8574::pinMode(ExtenderPins, uint8_t)` is een aanvulling van het FrameWork.
- Alle pinnamen van Extenders beginnen met `EP_`, bv. `EP_AIN0`. Het FrameWork controleert of een pin bij die Extender bestaat.
- Analoog meten via elke ADC-Extender met dezelfde functies: `StartExtenderReadAnalog()`, `IsExtenderReadAnalogReady()` en `GetExtenderReadAnalogValue()`.
  - `StartExtenderReadAnalog()` geeft 1 (gestart), 0 (bezet), -1 (hardwarefout) of -2 (niet ondersteund).
  - Elke meting geeft haar eigen meetbereik mee: twee sensoren op dezelfde ADS1115 wijzigen elkaars bereik niet.
  - Een tweede meting wordt geweigerd zolang de vorige niet opgehaald is, en een oude waarde telt nooit als nieuwe meting.
- PWM via `WriteExtenderPWM()` op de PCA9685.
- PCA9685:
  - optionele frequentie met `EXTENDER_PCA9685_1_PWM_FREQUENTIE` en `EXTENDER_PCA9685_2_PWM_FREQUENTIE`
  - optionele OE-pin als noodstop met `EXTENDER_PCA9685_1_OE_PIN` en `EXTENDER_PCA9685_2_OE_PIN`: de uitgangen gaan pas aan als de chip goed opstartte, en `StopSturing()` zet ze uit. De OE-pin wordt exclusief gereserveerd.
  - ALLCALL staat uit, zodat de chip niet botst met een TCA9548A op 0x70
- MCP23S17: lezen, schrijven en instellen van pinnen zoals bij de MCP23017.
- SC16IS752 (I2C en SPI): `StartExtenderUART()` stelt naast de baudrate ook FIFO en 8 databits, geen pariteit, 1 stopbit in.

### Sensoren

- FsrRfp (RFP602, FSR400 en FSR402):
  - de parent is een ADC-Extender. Zonder geldige ADC-Extender meet de sensor niets en mislukt het activeren.
  - optionele tweede set met `FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_2` en `sensorFsrRfpSet2`, op een tweede ADS1115
  - elk object heeft eigen buffers, `ruweDataQueueOrStackChannel1` tot `ruweDataQueueOrStackChannel4`
  - een meting wacht hoogstens 150 ms op de ADC
- DHTxx: DHT11 en DHT22, met `SENSOR_DHT11_AANTAL` en `SENSOR_DHT22_AANTAL`.
- DS3231: klok met batterij via I2C (0x68), met `LeesDatumTijd()` en `ZetDatumTijd()`.
  - batterijverlies of een ongeldige tijd geeft `false`, zonder busfout. Alleen een chip die niet antwoordt, telt als busfout.
  - `ZetDatumTijd()` meldt of de chip na het instellen nog antwoordt
  - antwoordt de klok niet of is de tijd ongeldig, dan krijgen bestanden op microSD de standaarddatum van SdFat
- MS3625: MEMS-microfoon via I2S, compatibel met de INMP441, alleen op de ESP32-S3.
- BioAmp EXG Pill: voorbeelden voor hartslag (ECG), spieractiviteit (EMG) en knipperen (EOG).
- XY-STICK: voorbeeld van een joystick via de ADS1115.
- Componentcodes van de sensoren zijn alfabetisch per groep hernummerd. Het nummer staat in nieuwe records van `SENSOR.DAT` en FLASH.

### Sturingen

- A4988: Native of via PCF8574, PCF8575, MCP23017 en MCP23S17, met een optionele `enablePin`. Mislukt de STEP-puls via een Extender, dan stopt de sturing.
- L293D en L298N:
  - Native, via de PCA9685, of gemengd: IN1 en IN2 via een GPIO-Extender en EN via de PCA9685
  - modules met alleen IN1 en IN2: PWM op twee pinnen (Native of PCA9685), of digitaal aan en uit via Native, PCF8574, PCF8575, MCP23017 en MCP23S17
  - op ESP32 worden de PWM-pinnen weer gewone uitgangen voor een richtingswissel en voor STOP
  - mislukt het schrijven naar de PCA9685, dan volgt `StopSturing()`
  - het activeren mislukt als de parent niet bestaat of niet actief is
- MAX7219: Native, volledig via een GPIO-Extender, of gemengd met alleen CS op een PCF8574, PCF8575 of MCP23017.
- ULN2003: Native of via PCF8574, PCF8575, MCP23017 en MCP23S17.
- ISD1820: opnemen en afspelen met twee keer `Relais`.

### Data

- Elk medium heeft een eigen datatype per aansluiting: `DATA_TYPE_EEPROM_NATIVE`, `DATA_TYPE_EEPROM_I2C`, `DATA_TYPE_FLASH_SPI`, `DATA_TYPE_FRAM_I2C`, `DATA_TYPE_MICROSD_SPI`, `DATA_TYPE_RADIO_SPI` en `DATA_TYPE_BLUETOOTH_UART`. `DATA_TYPE_EEPROM_SPI` en `DATA_TYPE_FRAM_SPI` werken nog niet en geven een `#error`.
- Meerdere datatypes combineer je met `|` in `DATA_LAYER_CONFIG`, met of zonder haakjes.
- Ook de instellingen hebben de aansluiting in hun naam, bv. `DATA_LAYER_EEPROM_I2C_1_I2C_ADDRESS` en `DATA_LAYER_FLASH_SPI_1_CS_PIN`.
- EEPROM NATIVE: de EEPROM van het board zelf, met `ReadNativeEEPROM()`, `WriteNativeEEPROM()` en `DATA_LAYER_EEPROM_NATIVE_SIZE`. De eerste 24 bytes zijn voor de codes van de HX1838, als die ze gebruikt.
- FRAM: MB85RC256V (32 KB) via I2C.
- FLASH: library `Adafruit SPIFlash` in plaats van `SPIMemory`, daardoor ook op de UNO R4. Optionele schrijfbuffer met `DATA_LAYER_FLASH_SPI_1_BUFFER_SIZE` (standaard 0).
- microSD: library `SdFat - Adafruit Fork` in plaats van `SD`, zodat FLASH en microSD samen compileren.
- microSD: na een mislukte schrijfactie zoekt `RecordRead()` naar het volgende juiste record.
- RADIO (NRF24L01): stuurt elk record van 15 bytes draadloos door, zonder ontvangstbevestiging. Een ontvangen record is dus niet gegarandeerd. Instellingen: `DATA_LAYER_RADIO_SPI_1_CS_PIN`, `DATA_LAYER_RADIO_SPI_1_CE_PIN`, `DATA_LAYER_RADIO_SPI_1_RF_CHANNEL` en `DATA_LAYER_RADIO_SPI_1_ADRES`.
- BLUETOOTH (HC-05): stuurt hetzelfde record van 15 bytes door, met `DATA_LAYER_BLUETOOTH_UART_1_BAUDRATE` (standaard 9600). De module gebruikt de UART van de sensoren: een sensor op dezelfde pinnen wordt geweigerd.
- Ontvangen via BLUETOOTH en RADIO: `StreamingReceiveStart()`, `StreamingReceive()` en `StreamingReceiveStop()`. Een tweede board ontvangt zo de records zonder eigen code.
- `StreamingRead()` en `RecordRead()` krijgen het channel mee. Is er niets te lezen, dan krijg je de laatste waarde van dat channel.
- De QueueOrStack werkt los van `DATA_TYPE_DIRECT`.
- De waarden van `DATA_TYPE_...` en de componentcodes van Data zijn gewijzigd: `DATA_DIRECT` (0x15), daarna alfabetisch van `DATA_BLUETOOTH` (0x16) tot `DATA_RADIO` (0x1B). Gebruik de namen, geen vaste getallen.

### Screen, Input en Stimulus

- Screen, Input en Stimulus werken via GedeeldeBus. Hun schermen, kanalen, status en tellers zitten in het object.
- Het scherm wordt in de sketch niet meer zelf aangemaakt of gestart: `Adafruit_ST7789 pixelScreen(...)`, `pixelScreen.init(...)` en `pixelScreen.setRotation(...)` vallen weg.
- Kies de schermchip met `ACTIEF_PIXEL_SCREEN_CONTROLLER`: `SCREEN_ST7789` (standaard) of `SCREEN_ST7735S` (alleen met `SCREEN_128X160`).
- Pixelscherm: een lange tekst laat de cursorpositie niet meer overlopen boven 255.
- Input en de Extender PCF8574 gebruiken dezelfde code. De PCF8574 van Input telt als een eigen component.
- De metingen en vergelijkingen van Stimulus zijn gebleven. Stimulus leest de druksensoren via `sensorFsrRfpSet1`.

### Stimulus Shield v2.0.0

- Het keypad gaat via de PCF8574, zodat acht pinnen van het board vrij blijven.
- Adres van de ADS1115 kiezen met SW1: 1 = VCC `0x49`, 2 = GND `0x48` (standaard), 3 = SCL `0x4B`, 4 = SDA `0x4A`.
- Schema van 2026-10-22: U8 HV3 en HV4 zijn verbonden met H10 pin 2 (D11 MOSI) en pin 1 (D13 SCK).

### Configuratie

- Je eigen kopie van een configuratiebestand, zonder `_template` in de naam, wordt automatisch gelezen als ze bestaat. Ze komt na `UserConfig.h` en voor de standaardwaarden van `SystemConfig.h`.
- Je eigen kopieën staan in `.gitignore` en komen dus niet op GitHub.

### Libraries

- Erbij: `Adafruit SPIFlash`, `SdFat - Adafruit Fork`, `FRAM_I2C`, `RF24`, `RTClib` en de libraries van de Extenders en de sensoren. De volledige lijst staat in `library.properties`.
- `SD` en `SPIMemory` zijn niet meer nodig.
- STM32 Nucleo F401RE: de library Adafruit ST7735 and ST7789 heeft een lokale correctie nodig. Zie `COMPILE_ISSUES.md`.

### Voorbeelden

- 238 sketches voor Sensoren, Extenders en Data doorlopen de volledige cyclus: aanmelden, meten, afmelden en alle functies, via een menu in de Serial Monitor.
- Sensoren: keuze 3 = `Meting (10 seconden)`, 4 = `FLASH`, 5 = `Geheugen`. Bij MR60BHA2 en SCD41 duurt de meting 30 seconden. Keuze G roept `Diagnose()` op, daarvoor moet `DEBUG` aan staan.
- 93 sensorsketches lezen FLASH en microSD ook terug per type (int, float, uint32_t), en tonen `NIET GETEST` als een waarde niet gemeten werd.
- Sensorsketches weigeren `DATA_LAYER_CONFIG` niet meer als die niet op `DATA_TYPE_NONE` staat.
- De sketches met FsrRfp vermelden welke grootte van QueueOrStack nodig is.
- De 16 sketches `Extender_<naam>.ino` testen elk kanaal, elke pin en elke PWM-uitgang.
- `Extender_PCA9685.ino`: elke PWM-uitgang gaat na de test uit, ook na een fout.
- `Extender_SC16IS752_I2C.ino`: keuze 6 = `Herstel testen`, keuze 7 = afmelden. Na het herstel controleert de sketch of de baudrate opnieuw gezet is.
- `Extender_SC16IS752_I2C.ino` en `Extender_SC16IS752_SPI.ino`: de UART-test werkt met een DS18B20 op kanaal A en TXB met RXB verbonden op kanaal B.
- Voorgestelde CS-pinnen: ADS1158 en ADS7953 op D7, de andere SPI-Extenders op D9. D8 (microSD) en D10 (FLASH) blijven vrij.
- Data heeft een map per medium en chip: `EEPROM/AT24C256/`, `EEPROM/NATIVE/`, `FLASH/W25QXX/`, `FLASH/W25QXX_StartStopRead/`, `FRAM/MB85RC256V/`, `BLUETOOTH/HC05/`, `RADIO/NRF24L01/` en `microSD/`.
- `HC05.ino` en `NRF24L01.ino` verzenden en ontvangen met de functies van Data: dezelfde sketch op beide boards.
- `microSD.ino`: keuze 3 vergelijkt de gelezen tekst met de geschreven tekst en toont OK of FOUT.
- `AT24C256.ino` en `NATIVE.ino` schrijven eerst een andere waarde, zodat het resultaat van een vorige test niet meetelt.
- FsrRfp: testen voor een ongeldige pin, een bezette ADC, een hardwarefout, een time-out, een verkeerde parent en eigen buffers.
- Ook getest: `ReadLastBeatIntervalMS()`, `ResettenGedeeldeBus()`, `LeesOntvangenByte()`, `StreamChannelA()`, `StreamChannelB()`, `RedirectSerial::write()` en het kommagetal van de MCU6701 uit FLASH en microSD.
- INMP441 en MS3625: de sketches vermelden op welke boards ze werken.
- Sturingen: 70 sketches, met een hardwaretest per aansluiting. Nieuw is `Sturing_Relais_SC16IS752I2C_HardwareTest.ino`.
- Gecombineerde testen: `Hardwaretest_ScreenInputSensorSturing.ino`, `Hardwaretest_SensorSturing.ino`, `Hardwaretest_SensorStuurtServo.ino`, `Hardwaretest_InputRelais.ino`, `Hardwaretest_LangdurigeTest.ino` en `Hardwaretest_HerhaaldePowerCycle.ino`.
- `Hardwaretest_StopSturing_NietActief.ino` test met relais, A4988 en WS2812 of een geweigerde sturing een andere met rust laat.
- `Extender_PCF8574_TweeModules.ino` test of twee PCF8574-modules elkaar niet storen.
- De relaistesten met terugmelding tonen FAIL als het contact niet te lezen is, en kijken het contact ook na bij de start en na STOP.
- De L293D-hardwaretesten met PCF8574 melden ook een fout wanneer `StopMotor()` mislukt.
- Foutinjecties met een fase REFERENTIE, STORING en HERSTEL (19 sketches): de opdrachten op het scherm zeggen per fase wat je doet en wanneer je drukt.
- `Extender_ADS1115_Meetkwaliteit` vervangt het voorbeeld `ADC_Backend_ADS1115`.

### Testen

- Testscripts per domein: Data, Extenders, Foutinjecties, GedeeldeBus, Input, Screen, Sensoren, Sturingen en Tools. Elk domein heeft ook een script met ongeldige configuraties, die een fout moeten geven.
- `TestLibraryAllCmdParallel.cmd` opent alle testdomeinen als tabs in één venster van Windows Terminal. Scripts die tegelijk lopen, overschrijven elkaar niet.
- `TestLibraryGenereerTESTRESULTATEN.cmd` toont altijd het resultaat en welke testen opnieuw moeten.
- De UNO Q wordt mee gecompileerd, maar telt niet mee voor de eindstatus.
- Testregister voor de testen op hardware, in `extras`. Aansluitingen, configuratie en bediening staan in de sketch.
- Hardware-stresstesten voor EEPROM, FLASH, FRAM en microSD onder `extras/stress`. Het adres van de eerste module in `Test_EEPROM.ino` is verbeterd naar 0x51.

### Opgelost in beta.3

- Een geweigerde sturing (bv. GB101 of GB102) schakelt een andere sturing op dezelfde pinnen of hetzelfde adres niet meer uit.
- HX1838: een pin zonder interrupt wordt nu ook op de UNO R4 gemeld, met IN304.
- HX1838 met TinyIRReceiver: de ontvanger start met `initPCIInterruptForTinyIRReceiver()`, de huidige naam in de library IRremote.
- De docs van de SC16IS752 vermelden dat `peek()` niet betrouwbaar is met versie 1.0.0 van de library van Appnostic.
- `DATA.md` vermeldt bij EEPROM, FLASH en microSD met welke chip of module ze werken.

### Hernoemd tijdens de beta's

Oude namen werken niet meer.

- RADIO (NRF24L01):
  - `DATA_TYPE_NRF24L01_SPI` wordt `DATA_TYPE_RADIO_SPI`
  - `DATA_LAYER_NRF24L01_SPI_...` wordt `DATA_LAYER_RADIO_SPI_...`
  - `DataNRF24L01viaSPI` wordt `DataRADIOviaSPI`, `NRF24L01viaSPI` wordt `RADIOviaSPI` en `DATA_NRF24L01` wordt `DATA_RADIO`
  - `NRF24L01.h/.cpp` wordt `RADIO.h/.cpp`
- Data:
  - `DATA_TYPE_EEPROM`, `DATA_TYPE_FLASH`, `DATA_TYPE_FRAM` en `DATA_TYPE_MICROSD` krijgen de aansluiting in hun naam, bv. `DATA_TYPE_FLASH_SPI`
  - `FRAM_I2C.h/.cpp` wordt `FRAM.h/.cpp`
- FsrRfp:
  - `RFP602_...` wordt `FSR_RFP_...` met `_SET_1` achteraan, bv. `RFP602_AANTAL_SENSOREN_BESCHIKBAAR` wordt `FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1`
  - `RFP602` wordt `FsrRfp` en `sensorRFP602` of `sensorRFP602set1` wordt `sensorFsrRfpSet1`
  - `ConfigRFP602_template.h` wordt `ConfigFsrRfp_template.h`
  - de voorbeelden `Sensor_RFP602...` worden `Sensor_FsrRfp...`
- DHTxx: `KY015` wordt `DHT11`, `SENSOR_KY015_AANTAL` wordt `SENSOR_DHT11_AANTAL` en `Sensor_KY015` wordt `Sensor_DHTxx`.
- Voorbeelden van Data:
  - `EEPROM.ino` wordt `AT24C256.ino`
  - `FLASH.ino` wordt `W25QXX.ino` en `FLASH_StartStopRead.ino` wordt `W25QXX_StartStopRead.ino`
  - `FRAM.ino` wordt `MB85RC256V.ino`

### Vervallen

- Arduino UNO R3 (`BOARD_UNO_R3`): te weinig geheugen.
- `INPUT_TYPE_DIGITAL`: toetsen rechtstreeks op de pinnen van het board, met `PIN_TOETS_1` tot `PIN_TOETS_4` en `KEYPAD_PIN_...`.
- Druksensoren rechtstreeks op de analoge pinnen: `ADC_BACKEND`, `ADC_BACKEND_NATIVE` en `ADC_BACKEND_ADS1115`.
- `ScreensConfigureren()`, `InputConfigureren()` en `InitialiseerADS1115()`: het component start zichzelf.
- `GEDEELDE_BUS_PROTOTYPE`: GedeeldeBus is nu altijd actief.
- De voorbeelden `ADC_Backend_Native`, `InputkanalenDIGITAL` en `InputkanalenDIGITALmetArgumenten`.
- Alleen in de beta's: `ADC_NATIVE`, `ADC_ADS1115` als los object, `SensorWrite()`, `SensorRead()` en het voorbeeld `NRF24L01_Ontvanger.ino`.

## 1.1.2

### Boardnamen en Arduino Uno-shieldpinmapping

- de vier aanvullende boardconstanten gebruiken vanaf v1.1.2 consequent de canonieke architectuur- en boardfamilienamen `BOARD_ESP32_D1_UNO_R32`, `BOARD_ESP32S3_ARDI32`, `BOARD_RP2040_CYTRON_MAKER_UNO` en `BOARD_STM32F4_NUCLEO64_F401RE`, met behoud van hun bestaande numerieke waarden;
- alle code, testscripts, voorbeelden en Markdowndocumentatie in het pakket zijn naar deze vier namen bijgewerkt;
- `BOARD_STM32F4_NUCLEO64_F401RE` heeft nu een actieve Arduino Uno-shieldheader-mapping voor D0-D13, A0-A5, SDA/SCL en SS/MOSI/MISO/SCK; iedere `ARDUINO_UNO_SHIELD_PIN_...`-fallback is afzonderlijk met `#ifndef` beschermd zodat `UserConfig.h` per pin kan overschrijven;
- de Cytron Maker UNO RP2040- en Ardi32-header-mapping blijven expliciet per board vastgelegd; de WeMos/TTGO D1 R32 (ESP32-WROOM-32U)-route gebruikt de `D0`-t.e.m.-`D13`-namen van de geselecteerde Espressif-boardvariant;
- generieke `GPIO0` t.e.m. `GPIO49`-labels zijn centraal in `SystemConfig.h` beschikbaar gemaakt voor leesbare board-specifieke mappings;
- referentiebestanden voor de STM32 Nucleo-F401RE, Cytron Maker UNO RP2040 en Arduino UNO R4 Minima zijn toegevoegd onder `docs/ArduinoUnoVormfactorBoards/`.
- hardwarevalidatiestatus bijgewerkt: WeMos D1 R32 (ESP32-WROOM-32U) en TTGO D1 R32 (ESP32-WROOM-32U) zijn hardwarematig getest en succesvol; Cytron Maker UNO RP2040 is hardwarematig getest en succesvol, behalve PixelScreen.

### Configuratie en Input

- `SystemConfig.h` is structureel herschikt zodat de officiële fallbackinstellingen dezelfde logische secties volgen als `UserConfig_template.h`; de gebruikersconfiguratie blijft vóór de fallbacks geladen en afzonderlijke instellingen blijven met `#ifndef` overschrijfbaar;
- `UserConfig_template.h` is overeenkomstig uitgebreid en geordend zodat de actuele instelbare waarden en board-/pinmapping zichtbaar naast de officiële `SystemConfig.h`-structuur staan;
- de compile-time controle op een HX1838-ontvangerpin die samenvalt met een PixelScreen-pin meldt nu per concreet conflict een gerichte `#warning` (MOSI, MISO, SCK, CS, DC of RST) in plaats van één gecombineerde `#error`;

### Stimulus Shield v1.1.2

- de foutieve voorgangers zijn uit de actuele release verwijderd;
- uitsluitend de tekeningset en documentatie onder `docs/Uitbreidingskaarten/Stimulus Shield v1.1.2/` gelden als hardwarebron;
- HX1838 DATA gebruikt Arduino Uno-shieldpin `D8`;
- PixelScreen RST gebruikt Arduino Uno-shieldpin `D7`.

## 1.1.1

### HX1838

- HX1838 gaat voor `HX1838_BRON_CODES = HX1838_BRON_CODES_DEFINE` van experimenteel in v1.1.0 naar released in v1.1.1; de EEPROM-gebaseerde routes `HX1838_BRON_CODES_EEPROM_ALTIJD` en `HX1838_BRON_CODES_EEPROM_WANNEER_GEEN_DEFINE` blijven experimenteel;
- `HX1838_TOETSENINDELING_REMOTE_USER_DEFINED` toegevoegd binnen de released DEFINE-route: `HX1838_GENERIEK_AANTAL_TOETSEN` en `HX1838_GENERIEK_KEY_LAYOUT` worden in `UserConfig.h` ingesteld; de 8-bit commandcodes kunnen via `HX1838_GENERIEK_CODES` worden opgegeven of, wanneer deze define ontbreekt, automatisch worden gekalibreerd; deze UserDefined-toetsenindeling ondersteunt in v1.1.1 bewust alleen `HX1838_BRON_CODES_DEFINE`, niet de experimentele EEPROM-routes;
- standaard `HX1838_ONTVANGER_PIN` gewijzigd naar Arduino Uno-shieldpin `D12`;
- `HX1838_BRON_CODES = HX1838_BRON_CODES_DEFINE` is hardwarematig getest en werkend met `HX1838_USE_TINYIRRECEIVER_INSTEAD_OF_IRREMOTE = 1` (TinyIRReceiver) én `= 0` (IRremote), telkens met de HX1838-ontvanger op D12;
- de HX1838-debuguitvoer gebruikt eigen `GA_DEBUG_PRINT`, `GA_DEBUG_PRINTLN` en `GA_DEBUG_PRINTLN2`-macro's, zodat TinyIRReceiver/IRremote de GroeiAcademie-debugmacro's niet meer kunnen verwijderen via hun interne `#undef DEBUG_PRINT`/`#undef DEBUG_PRINTLN`;
- de testindeling is opgesplitst volgens regressierisico: `TestLibraryGereleased.cmd` voert op Arduino UNO R4 Minima de volledige gereleasete regressiematrix uit en op de overige boards een minimale gerichte regressietest; `TestLibraryNieuw.cmd` test de volledige nieuwe HX1838-matrix op alle vier officiële en alle drie acceptatieboards, terwijl `TestLibraryNieuwOngeldig.cmd` de ongeldige HX1838-configuraties controleert;
- DIGITAL-, PCF8574-, UserDefined- en bestaande Input/Stimulus-tests zijn van de nieuwe Input-matrix naar de gereleasete regressietests verplaatst; HX1838 blijft voor v1.1.1 in de nieuwe testcyclus;
- `extras/TestLibraryGereleasedVolledigeRegresietesten.cmd` toegevoegd als afzonderlijke volledige regressietest: `ALLES` dekt de gereleasete testbasis van `TestLibraryGereleased.cmd` uit v1.1.0 plus de stabiele niet-HX1838-dekking van `TestLibraryNieuw.cmd` uit v1.1.0; de HX1838-v1.1.1-tests blijven in `TestLibraryNieuw.cmd`. De volledige regressie kan ook per `Screen`, `Input`, `Stimulus` of combinatie worden uitgevoerd en maakt geen deel uit van de vier releasecompilecycli van `TestLibraryStatusReport.cmd`.

## 1.1.0

### Gedeelde bus-eigendom (voor release toegevoegd, geen API-wijziging)

- nieuw `Systeem/GedeeldeBus`-bestand toegevoegd: neutrale, gedeelde Wire(I2C)/SPI-initialisatie, onafhankelijk van Input/Screen/Stimulus;
- `Screen.cpp`, `Input.cpp` (PCF8574-tak) en `Stimulus.cpp` (`InitialiseerADS1115()`) riepen voorheen elk apart `Wire.begin()` aan, met identieke maar afzonderlijk onderhouden board-specifieke logica (ARDI32 gebruikt aparte SDA/SCL-pinnen); dit is nu gecentraliseerd via `GedeeldeBusInitialiseren()`, gedragsbehoudend;
- concreet risico verholpen: bij gelijktijdig gebruik van bijvoorbeeld Input met PCF8574 én een I2C-scherm was er voorheen geen garantie op conflictvrije businitialisatie;
- ARDI32-pinmapping (`ARDI32_GPIOxx`-constanten in `SystemConfig.h`) geverifieerd tegen het officiële Ardi-32-schema (SB Components), niet langer uitgecommentarieerde, onbevestigde `TODO`-waarden;
- `BOARD_ID` toegevoegd aan `SystemConfig.h`, met voorbeeldregel in `UserConfig_template.h`: generieke, per-fysiek-bord-identiteit, vooruitziend, nog zonder functioneel effect in deze versie;
- `docs/Pilots/` toegevoegd, met een aankondiging van de experimentele v1.2.0-Sensoren-kernel-pilot en een oproep aan bijdragers om mee na te denken over de nog openstaande architecturale vragen;
- `CONTRIBUTING.md`: korte verwijzing naar `docs/Pilots/` toegevoegd.

### Input-laag

- nieuwe gedeelde `System/Input`-laag toegevoegd naast Screen;
- `INPUT_KANAAL_CONFIG` als bitmask met `INPUT_TYPE_NONE`, `INPUT_TYPE_DIGITAL`, `INPUT_TYPE_PCF8574` en `INPUT_TYPE_HX1838`;
- `KEYPAD_TYPE` toegevoegd voor de fysiek gebruikte keypadindeling;
- publieke `InputKanaal`, `InputResultaat`, `InputResultaten` en `StatusOpvragenToetsAanslagen` toegevoegd;
- publieke `OpvragenHuidigeToetsAanslag(bool wachten = true)` toegevoegd met Tik-compatibele blokkerende werking;
- publieke `OpvragenHuidigeToetsAanslagen(bool wachten = true, byte aantalSimultaan = 1)` voorbereid; in v1.1.0 is `MAX_AANTAL_SIMULTANE_TOETSAANSLAGEN` nog `1` en geeft een andere waarde `NIET_GEIMPLEMENTEERD`;
- functiekoppeling via `OpzoekenUitTeVoerenFunctieViaOpschriftToetsAanslag()` toegevoegd;
- `MappingTussenToetsaanslagEnUitTeVoerenFunctie` koppelt een toetsopschrift rechtstreeks aan een functiepointer; het eerder overbodige tekstveld voor de functienaam is niet opgenomen in de definitieve v1.1.0-API;
- `UitVoerenFunctieVolgensMappingMetToetsAanslag()` toegevoegd: één vaste mapping kan zonder mappingparameter gebruikt worden, terwijl meerdere menu's dezelfde publieke functienaam gebruiken door de gewenste mapping-array mee te geven; de arraylengte wordt daarbij compile-time afgeleid;
- `InputFunctieMetArgumenten`/`MappingTussenToetsaanslagEnUitTeVoerenFunctieMetArgumenten` toegevoegd: volledig apart, tweede type naast `InputFunctie`/`MappingTussenToetsaanslagEnUitTeVoerenFunctie`, met een `void* argumenten`-veld dat aan de gekoppelde functie wordt doorgegeven; raakt het eerste type op geen enkele manier;
- `KEYPAD_TYPE_USER_DEFINED_DIRECT`/`KEYPAD_TYPE_USER_DEFINED_MATRIX` toegevoegd, experimenteel, enkel bij `INPUT_TYPE_PCF8574`: laat toe een nieuw, fysiek keypad te testen zonder de bibliotheek zelf aan te passen, door pinnen, `KEYPAD_GENERIEK_OUTPUT_LEVEL_WHEN_KEY_PRESSED` en de opschriftkoppeling volledig in `UserConfig.h` in te stellen; ontbrekende, vereiste instellingen geven een leesbare `#error`-tekst tijdens het compileren;
- `KEYPAD_TYPE_MEMBRAAN_DIRECT_1x4` is de standaard keypadindeling wanneer geen `KEYPAD_TYPE` is opgegeven;
- DIGITAL-pinmapping per `KEYPAD_TYPE` toegevoegd: drukknop-direct, drukknop-matrix en TTP224 gebruiken standaard D2,D3,D4,D5; de twee membraan-directtypes behouden D3,D2,D5,D4; bestaande `PIN_TOETS_1..4` blijven als backward-compatibilitylaag ondersteund;
- PCF8574-backend toegevoegd met canoniek I2C-adres `I2C_ADDRESS_PCF8574`; referentie-/testmodule OTRONIC OT8980;
- HX1838-backend toegevoegd met configureerbare 17- en 21-toetsenindelingen en configureerbare codebron via `HX1838_BRON_CODES`; HX1838 bevindt zich in v1.1.0 nog in experimentele fase;
- Input-gerelateerde Arduino IDE-keywords en dependencies `PCF8574 (>=0.4.0)` en `IRremote` toegevoegd.

### Input-tests

- interne maintainer-tests toegevoegd voor geldige Input-configuraties en de Input-testvoorbeelden;
- interne negatieve tests toegevoegd voor configuraties die bewust door compile-time validatie geweigerd moeten worden;
- de vier compilecycli worden afzonderlijk uitgevoerd en hun logs worden daarna samengevoegd tot één statusrapport; de gedeelde Windows-testscripts en `LokalePaden_template.cmd` worden mee gepubliceerd, alleen het machinespecifieke `extras/LokalePaden.cmd` blijft via `.gitignore` lokaal;
- officiële boards en experimentele acceptatieboards worden afzonderlijk gerapporteerd; acceptatieresultaten beïnvloeden het officiële release-PASS/FAIL niet.

### Boards en hardware

- boardindeling uitgebreid met `BOARD_ESP32S3_ARDI32`, `BOARD_RP2040_CYTRON_MAKER_UNO` en `BOARD_STM32F4_NUCLEO64_F401RE` als experimentele v1.1.0-ondersteuning;
- het Stimulus Shield v1.1.0-schema en de bijhorende documentatie bevatten de PCF8574-uitbreiding naast het bestaande directe keymatrixpad;
- de nieuwe boards blijven in acceptatiefase tot hun fysieke hardwarevalidatie is afgerond.

### Correcties vóór publicatie

- uitgebreide non-blocking Input verwerkt de debounce-/stabiele toestand nu ook bij `wachten=false`; de timeouttimer wordt in `InputConfigureren()` gestart en `TIMEOUT_GEEN_INVOER` blijft ook via `OpvragenHuidigeToetsAanslagen()` zichtbaar;
- UserDefined-keypadvoorbeelden vereisen hun volledige `KEYPAD_GENERIEK_...`-configuratie op buildniveau (`UserConfig.h` in normaal gebruik) en gebruiken hun expliciete `mappingTestMenu` correct;
- generieke UserDefined-keypads krijgen compile-time controles op layoutlengte, pinbereik, dubbele pinnen en overlappende rij-/kolompinnen;
- runtimefouten van de PCF8574 worden gelatcht en gemeld; HX1838-kalibratie en -verificatie hebben een configureerbare timeout;
- CharacterScreen-autodetectie slaat het geconfigureerde PCF8574-inputadres over; `SCREEN_TYPE_SERIAL` blijft gekoppeld aan de bestaande `DEBUG`-werking van de Screen-laag;
- `MeetStimulus()` kan niet meer onbeperkt wachten op een reeds ingedrukte sensor; simultane meting onderscheidt een geforceerd niet-loslaten van normaal loslaten en synchronisatiestatistieken gebruiken alleen daadwerkelijk gestarte sensoren;
- berekeningen met `MARGE_FACTOR` vallen bij een ongeldige waarde terug op `DEFAULT_MARGE_FACTOR`;
- de negatieve compiletests verifiëren de verwachte `#error`-tekst, de mappingcontrole gebruikt volledige opschriftlijsten en automatische boarddetectie krijgt afzonderlijke compiledekking.

### Documentatie

- `README.md`, `docs/ARCHITECTURE.md`, `docs/ROADMAP.md`, `docs/Systeem/INPUT.md`, `docs/Configuratie/UserConfig.md`, `extras/TESTEN.md` en de Stimulus Shield v1.1.0-documentatie afgestemd op de Input-laag en v1.1.0-status.

## 1.0.4

### Screen-laag: CharacterScreen-configuratie, symmetrisch met PixelScreen

- **Nieuw:** `CharacterScreenConfigureren()`: doet een echte I2C-handdruk vóór `lcd.init()`/`lcd.backlight()`, symmetrisch met de bestaande `PixelScreenConfigureren()`. Vervangt de rechtstreekse `lcd.init(); lcd.backlight();`-aanroepen in alle betrokken voorbeelden;
- **Nieuw:** `ScreensConfigureren()`: optionele gemakslaag die, aan de hand van `SCREEN_OUTPUT`, automatisch enkel de nodige configuratiefunctie(s) aanroept. Geen deprecatie van `CharacterScreenConfigureren()`/`PixelScreenConfigureren()`, die blijven de granulaire, expliciete route (zie `docs/DECISION_LOG.md`, D022);
- **Nieuw:** `CHARACTERSCREEN_I2C_ADRES_MODUS` (0/1/2, standaard `1`): laat `CharacterScreenConfigureren()` een kort lijstje bekende I2C-adressen aftasten wanneer het geconfigureerde `I2C_ADRES` niet reageert, met per modus een ander gevolg (geen scan / scan + rapporteren / scan + automatisch herbouwen). Zie `docs/DECISION_LOG.md`, D023, en de impact-tabel in `UserConfig_template.h`;
- **Breaking change, bewust aanvaard:** de impliciete auto-configuratie van het pixelscherm (`if (pixelScreenGeselecteerd && pixelScreenStatus.pixelScreenActief) PixelScreenConfigureren();`) is volledig verwijderd, zonder fallback. Een sketch die vandaag werkt zonder expliciete `PixelScreenConfigureren()`-aanroep, werkt na deze update niet meer. Aanvaard omdat er nog geen gekende externe gebruikers zijn (zelfde redenering als D020);
- `PrintToScreenIntern()` toont voortaan, maximaal één keer, een duidelijke foutmelding (`CS000`/`PS000` bij een vergeten configuratie-aanroep, de opgeslagen foutcode bij een mislukte configuratie) in plaats van de aanroep stil te laten mislukken;
- nieuwe foutcodes `_FATAL_CS000`, `_FATAL_CS001`, `_FATAL_CS002` en `_FATAL_PS000` toegevoegd aan de vier taalbestanden; bestaande `_FATAL_PS001`–`_FATAL_PS004` ongewijzigd;
- `PixelScreenFoutmeldingWeergeven()` gebruikt voortaan enkel een reeds geconfigureerd en werkend characterscherm als terugvalpad (voorheen onvoorwaardelijk); nieuwe, symmetrische `CharacterScreenFoutmeldingWeergeven()` doet hetzelfde in de andere richting;
- **Vereist een volledige nieuwe testronde** (niet overgenomen van v1.0.0): dit wijzigt echt gedrag, in tegenstelling tot v1.0.2/v1.0.3. Resultaten volgen in `extras/TESTRESULTATEN.md` zodra de compilatiematrix op echte hardware is uitgevoerd: inclusief empirische bevestiging van de placement-new (modus 2) op AVR;
- **Bugfix tijdens eigen validatie ontdekt (vóór publicatie):** `PixelScreenConfigureren()` zette `pixelScreenActief` niet op `true` bij een geslaagde configuratie, waardoor `PrintToScreenIntern()` een geslaagde pixelscherm-configuratie als mislukt beschouwde. Bij CHARACTER+PIXELS samen leidde dit tot een lege foutmelding op het characterscherm en geen enkele uitvoer op het pixelscherm. Gecorrigeerd vóór release;
- `docs/Systeem/PIXELSCREEN_FOUTCODES.md` hernoemd naar `docs/Systeem/SCREEN_FOUTCODES.md` en aangevuld met `CS000`, `CS001`, `CS002` en `PS000`: voorheen enkel PS001–PS004 gedocumenteerd, waardoor de nieuwe CharacterScreen-foutcodes nergens terug te vinden waren voor wie de "ZOEK DIT NU OP"-instructie opvolgde;
- **Naar aanleiding van code review, vóór publicatie:** het configuratiecontroleblok in `PrintToScreenIntern()` geldt voortaan enkel voor de ingebouwde hardware: is er een callback geregistreerd, dan wordt die niet langer geblokkeerd wanneer de ingebouwde hardware niet geconfigureerd is (zie `docs/DECISION_LOG.md`, D024);
- **Naar aanleiding van code review, vóór publicatie:** `PixelScreenPrint()` tekent niet langer buiten het berekende grid: tekst die niet meer past binnen de resterende kolommen/regels wordt afgekapt in plaats van zichtbaar buiten het grid getekend; `cursorRegel` wordt begrensd zodat opeenvolgende te lange teksten nooit onder het grid kunnen belanden;
- **Nieuw:** `CharacterScreenConfigureren()`, `PixelScreenConfigureren()` en `ScreensConfigureren()` krijgen een optionele `opnieuwProberen`-parameter (standaard `false`, dus geen enkel bestaand voorbeeld hoeft aangepast). Enkel bij expliciet `true` wordt een eerder gecontroleerde configuratie opnieuw geprobeerd: nuttig na een fysieke aansluiting tijdens het draaien, zonder reset van de microcontroller. Niet bedoeld om automatisch (bv. in `loop()`) aan te roepen: elke poging doet een echte I2C-transactie.

## 1.0.3

### Documentatie

- terminologie consequent gemaakt: "board"/"moederbord" vervangen door de volledige, exacte term "Arduino Uno R3-vormfactorbord(en)" doorheen de documentatie, met uitzondering van Arduino's eigen productterminologie (`Arduino Boards Manager`, `boardprofiel`) en de al bestaande vaste samenstelling "ESP32-borden in Arduino Uno R3-vormfactor";
- `SPONSORS.md`: nieuwe kandidaat-Arduino Uno R3-vormfactorborden toegevoegd (Cytron Maker UNO RP2040, SB Components Ardi32, STM32 Nucleo-F401RE);
- `docs/ROADMAP.md`: statustabellen toegevoegd voor Arduino Uno R3-vormfactorborden en sensoren, met verwijzing naar `SPONSORS.md`;
- `docs/Toepassingsgebieden/SENSOR_INVENTARIS.md`: piëzo-ademhalingsband toegevoegd; referentie-/validatie-apparaten (NeuroSky MindWave Mobile 2, Mindfield eSense, MindFlex) apart van kandidaat-sensoren vermeld;
- `docs/HARDWARE_SUPPORT.md`: tabel met interne ADC-resolutie per Arduino Uno R3-vormfactorbord toegevoegd;
- geen codewijziging: gebruikt ongewijzigd de codebasis van v1.0.2.

## 1.0.2

### Screen- en Stimulus-laag: API-oppervlak verkleind

- twaalf functies die uitsluitend intern als bouwsteen dienden, zijn niet langer publiek gedeclareerd (interne/`static` zichtbaarheid): `BepaalAantalSensorenSynchroon()`, `BerekenEindStimulus()`, `InitialiseerSensorStart()`, `MaakSensorMask()`, `MaakSynchronisatieProfielAlleSensoren()`, `ResetStimulusProfiel()`, `ResetSynchronisatieProfiel()`, `VerwerkSensor()`, `PixelScreenClear()`, `PixelScreenSetCursor()`, `PixelScreenPrint()` en `PixelScreenFoutmeldingWeergeven()`;
- geen van deze wijzigingen raakt een bestaand voorbeeld: alle twaalf functies werden al uitsluitend intern gebruikt, nooit door een `.ino`;
- `MaakSynchronisatieProfiel()` blijft bewust publiek, als voorbereide bouwsteen voor toekomstige paarsgewijze synchronisatie (zie `docs/DECISION_LOG.md`, D020);
- geen functionele of gedragswijziging: enkel de zichtbaarheid van deze functies is aangepast;
- dit was een bewuste, eenmalige correctie van het te ruime v1.0.0-API-oppervlak, uitgevoerd terwijl er nog geen gekende externe gebruikers waren.

## 1.0.1

### Documentatie

- documentatie onderling afgestemd op de actuele v1.0.1-status;
- foutieve compilatiecijfers gecorrigeerd naar 188 uitgevoerde compilaties, 184 succesvolle compilaties, 4 gekende -geheugenbeperkingen en 0 onverwachte compilatiefouten;
- boardprofiel `esp32:esp32:d1_uno32` verduidelijkt voor WeMos D1 R32 (ESP32-WROOM-32U), TTGO D1 R32 (ESP32-WROOM-32U) en compatibele ESP32-borden in Arduino Uno R3-vormfactor;
- status van WeMos D1 R32 (ESP32-WROOM-32U) overal gelijkgetrokken: compileert sinds v1.0.0, hardwarematig nog niet bevestigd;
- fysieke teststatus van TTGO D1 R32 (ESP32-WROOM-32U) en andere compatibele borden onderscheiden van het gedeelde boardprofiel;
- Arduino Library Manager-status bijgewerkt nadat de aanmelding werd geaccepteerd;
- achterhaalde v1.0.0-pre-releasepunten in de ROADMAP vervangen door de voltooide releasestatus;
- gebroken links in het rootbestand `GOVERNANCE.md` gecorrigeerd;
- `SENSOR_INVENTARIS.md` toegevoegd aan de architectuur- en documentatie-indexen;
- handmatige installatiepaden verduidelijkt per besturingssysteem en Arduino-sketchbooklocatie;
- projectnaam consequent geschreven als `GroeiAcademie FrameWork`;
- losse `#define`-regels in Markdown correct als code weergegeven.

## 1.0.0: eerste publieke alpha-release

### Screen-laag

- `PrintToScreen()` uitgebreid tot vier tekstregels met `delayTussenPaginas`;
- `ScreenCallback` ontvangt de volledige schermopdracht;
- character- en pixelcallbacks worden elk maximaal één keer per `PrintToScreen()`-aanroep uitgevoerd;
- standaardondersteuning voor LCD1602, LCD1604, LCD2002, LCD2004 en LCD4002;
- documentatie van de Screen-laag;
- compile-time PixelScreen-ondersteuning via `SCREEN_TYPE_PIXELS`;
- algemene `Adafruit_GFX* PixelScreen`-koppeling toegevoegd, zodat de concrete displaydriver in het voorbeeld of de toepassing blijft;
- ondersteunde PixelScreen-resoluties en rotatie 0 tot en met 3 toegevoegd;
- standaard PixelScreen-uitvoer voor `ScreenData::TYPE_NONE` toegevoegd;
- afzonderlijke `CharacterScreenCallback` en `PixelScreenCallback` toegevoegd;
- `ScreenData` met informatie-, interactie-, fout-, diagnose- en inhoudstypen toegevoegd;
- `PixelScreenConfigureren()`, `PixelScreenClear()`, `PixelScreenSetCursor()`, `PixelScreenPrint()` en foutafhandeling toegevoegd;
- voorbeelden toegevoegd voor standaard CharacterScreen, standaard PixelScreen, gecombineerde standaarduitvoer en PixelScreen-callback;
- `SCREEN_OUTPUT` en de waarden 0 tot en met 7 gedocumenteerd;
- debuguitvoer beperkt tot builds waarin zowel `DEBUG` als `SCREEN_TYPE_SERIAL` actief zijn;
- alle relevante Markdownbestanden afgestemd op de nieuwe en hernoemde voorbeelden;
- `ScreenTypes.h` toegevoegd zodat schermtypes en schermresoluties vóór `SystemConfig.h` beschikbaar zijn;
- `delayTussenPaginas` wordt bij gelijktijdige standaarduitvoer naar CharacterScreen en PixelScreen slechts één keer uitgevoerd;
- de Background-hulpfunctie heet `PrintToScreenBackground()`;
- `SCREEN_OUTPUT_CONFIG` gebruikt `SCREEN_TYPE_NONE` als veilige standaard;
- voorbeeldcontroles gebruiken `SCREEN_OUTPUT_CONFIG` voor de expliciete gebruikerskeuze;

### Configuratie, boards en taal

- `UserConfig_template.h` bevat alle in deze release rechtstreeks instelbare gebruikersparameters en wordt als `UserConfig.h` vóór de fallbackwaarden uit `SystemConfig.h` geladen;
- `UNO_VERSION` vervangen door `BOARD_VERSION`, met afzonderlijke keuzewaarden voor UNO R4 Minima, UNO R4 WiFi en WeMos D1 R32 (ESP32-WROOM-32U);
- 12-bit ADC-schaling toegevoegd voor WeMos D1 R32 (ESP32-WROOM-32U); de Stimulusvoorbeelden passen `analogReadResolution(ADC_BITS)` nu toe bij 12 en 14 bits;
- `src/Configuratie/Examples.h` behoudt zijn naam en laadt per gekozen taal eerst een eventueel `UserExample_XX.h` en daarna `Examples_XX.h`;
- `UserExample_XX_template.h` en `UserLibrary_XX_template.h` zijn voor NL, DE, EN en FR toegevoegd onder `src/Language/`; actieve gebruikersbestanden blijven in dezelfde map;
- `UserLibrary_XX.h` wordt vóór `Library_XX.h` geladen; de officiële configuratiewaarden en taaldefines zijn afzonderlijk als fallback beschermd;
- vaste numerieke waarden voor `ADC_BACKEND_...` en `BOARD_...` zijn uit `UserConfig_template.h` verwijderd; de gebruiker kiest alleen de vaste namen;
- `DEBUG` en `TRACE` worden uitsluitend via `UserConfig.h` geactiveerd; `TRACE` activeert automatisch `DEBUG`;
- gewone examples stellen libraryconfiguratie niet rechtstreeks in de `.ino` in; persoonlijke instellingen worden vanuit `UserConfig.h` geladen en ontbrekende waarden vallen terug op `SystemConfig.h`; globale compilerdefinities kunnen voor gecontroleerde builds vóór deze configuratie worden vastgelegd;
- `FATAL_ZOEK_OP` is verplaatst van `Screen.h` naar de vier `Library_XX.h`-bestanden en de vier `UserLibrary_XX_template.h`-bestanden;
- status van UNO R4 Minima en UNO R4 WiFi verduidelijkt;
- WeMos D1 R32 (ESP32-WROOM-32U)-pintoewijzing toegevoegd aan `ADC_Validatie_Native`;

### Stimulus en ADC

- `ADC_BACKEND` (`ADC_BACKEND_NATIVE` / `ADC_BACKEND_ADS1115`) toegevoegd in `SystemConfig.h`, naast de bestaande `BOARD_VERSION`-keuze;
- `ADC_BITS`/`DELAY_US` uitgebreid met een derde geval voor de ADS1115-backend, zodat bestaande drempel- en margeberekeningen (via de `ADC(x)`-macro) automatisch correct herschalen;
- nieuwe, backend-afhankelijke `RawAnalogRead()` in `Stimulus.cpp`, die alle drie bestaande directe `analogRead()`-aanroepen vervangt (`AnalogReadMetGekorigeerdeOffsets()`, `BepaalSensorOffsets()`, en de wegwerp-meting bij kanaalwissel in `MeetStimulus()`);
- instelbare `WACHT_LOSLATEN_DELAY_MS` in `WachtTotAlleSensorsLosgelatenVoorTest()`, om onafgebroken I2C-bevraging te vermijden wanneer `ADC_BACKEND_ADS1115` actief is;
- I2C-adres `0x48` gereserveerd voor de Stimulus-ADS1115, afgestemd op de geplande emotiemeetmodule (die `0x49`/`0x4A` zal gebruiken) om adresconflicten te vermijden bij gestapelde shields;
- twee validatiescripts toegevoegd: `ADC_Validatie_Native` en `ADC_Validatie_ADS1115`;
- samengesteld Stimulusvoorbeeld hernoemd naar `Tik_Enkele_Samen_Instortend_Cocktail`;
- TRACE-metingen gebruiken `RawAnalogRead()` en behouden daardoor de geselecteerde ADC-backend;
- ADS1115-adreskeuze in `ADC_Validatie_ADS1115` gecorrigeerd van H7 naar SW1;
- de verplichte dependencies in `library.properties` zijn aangevuld met Adafruit GFX Library, Adafruit ST7735 and ST7789 Library en Adafruit ADS1X15;

### Hardware en elektronische schema's

- documentatie voor elektronische schema's per toepassingsgebied toegevoegd;
- elektronisch schema en pinbezetting voor de ADS1115-variant van Stimulus toegevoegd onder `docs/Uitbreidingskaarten/Stimulus Shield v1.0.0/`;
- hardwaredocumentatie voor H5, H6 en H7 toegevoegd;
- hardwaredocumentatie en schema uitgebreid met TFT-SPI, levelshifter en draadbruggen;
- een hardwarevalidatieprogramma toegevoegd voor de specifieke UNO R4-shieldhardware;
- een validatieprotocol toegevoegd met testvolgorde en goedkeuringscriteria;
- hardwarevalidatie compileert optionele hardware en de bijbehorende libraries alleen wanneer de overeenkomstige validatiekeuze actief is;
- `Handleiding-GroeiAcademie-Stimulus-Hardware-Validatie-v1.0.0.md` toegevoegd;

### Tests en validatie

- compilatie gecontroleerd voor Arduino UNO R4 Minima en UNO R4 WiFi;
- Arduino LINT uitgevoerd zonder fouten, met één bekende onschadelijke waarschuwing.
- alle `.cmd`-testscripts werken vanuit de hoofdmap van de library, ook wanneer ze vanuit `extras` worden gestart;
- testscripts uitgebreid met WeMos D1 R32 (ESP32-WROOM-32U), schone sequentiële compilatie, Arduino LINT-status en afzonderlijke registratie van de vier gekende -geheugenbeperkingen;

### Documentatie, structuur en licentie

- alle `*.md`-bestanden in lijn gebracht met de definitieve keuze van de licentie: GNU LGPL v3.0-or-later;
- `library.properties` gecorrigeerd naar `license=LGPL-3.0-or-later` (stond nog op GPL);
- `LICENSE.md` aangevuld met een paragraaf over de merknaam: "GroeiAcademie" valt als handelsnaam/merk niet onder de LGPL;
- verouderde verwijzingen naar `lib/` vervangen door de werkelijke Arduino-librarystructuur onder `src/`;
- gebroken interne links naar `STIMULUS.md` gecorrigeerd naar het werkelijke pad `Toepassingsgebieden/Stimulus/README.md`;
- huidige en geplande modules duidelijker van elkaar onderscheiden;
- installatie-, configuratie- en gebruiksinformatie uitgebreid;
- documentatieverwijzingen afgestemd op de werkelijk opgenomen v1.0.0-bestanden;
- achtergebleven `.bak`-bestanden zijn verwijderd.
