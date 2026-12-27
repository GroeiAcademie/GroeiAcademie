# Changelog

## 2026-12-27: korte uitleg bovenaan de sketches

- 214 sketches: bovenaan staat alleen nog wat de sketch test, hoe je aansluit, welke configuratie nodig is en wat je vooraf moet weten. Wat de Serial Monitor zelf toont, staat er niet meer dubbel bij.
- `Test_FLASH.ino` en `Test_EEPROM.ino`: de aansluitingen vermelden nu alle modules. Bij `Test_EEPROM.ino` is het adres van de eerste module verbeterd: 0x51.
- Testregister: aansluitingen, configuratie en bediening staan er niet meer dubbel in, het verwijst naar de sketch en de Serial Monitor.
- Enkel commentaar en tekst, de werking blijft gelijk. Niet gecompileerd en niet op hardware getest.

## 2026-12-27: leesbare aansluitingen in elke sketch

- 139 sketches hebben bovenaan een blok `Aansluiten (...)` gekregen, pin per pin, met de pinnen uit de code. Pinnen in lopende tekst zijn daardoor vervangen.
- Heeft een sketch geen aansluitingen nodig, dan staat dat er.
- Verwarrende verwijzingen in `AT24C256.ino` en `NATIVE.ino` zijn weg.
- Enkel commentaar, de werking blijft gelijk. Niet gecompileerd en niet op hardware getest.

## 2026-12-27: uitleg en configuratie van de sketches nagekeken

- `AT24C256.ino` test alleen nog de EEPROM-module. De native EEPROM van het board heeft een eigen sketch: `EEPROM/NATIVE/NATIVE.ino`.
- `microSD.ino`: keuze 3 vergelijkt de gelezen tekst met de geschreven tekst en toont `RESULTAAT: OK` of `RESULTAAT: FOUT`.
- Sketches met de keuze Diagnose vermelden dat `DEBUG` daarvoor aan moet staan.
- Instellingen die een sketch niet gebruikt, zijn uit het blok `Configuratie:` gehaald.
- INMP441 en MS3625: de sketches vermelden op welke boards ze werken.
- De Stimulus-sketches leggen uit wat ze testen. Verkeerde titels en waarschuwingen zijn verbeterd.
- Testregister: `NATIVE.ino` toegevoegd, de uitleg van `AT24C256.ino` en `microSD.ino` aangepast.
- `TestLibraryData-v2.0.0.cmd` compileert de test van de native EEPROM met `NATIVE.ino`.
- Niet gecompileerd en niet op hardware getest.

## 2026-12-27: configuratie bovenaan elke sketch

- Elke sketch noemt bovenaan bij `Configuratie:` alle instellingen die ze nodig heeft, met het bestand waarin ze staan. 185 sketches zijn aangevuld. Heeft een sketch niets nodig, dan staat dat er ook.
- `INPUT_KANAAL_CONFIG` en `SCREEN_OUTPUT_CONFIG` staan in de voorbeelden zonder haakjes, zoals in `UserConfig.h`.
- Enkel commentaar, de werking blijft gelijk.

## 2026-12-27: menu van de sensorsketches

- 205 sketches met een sensor: keuze 3 is nu `Meting (10 seconden)`, keuze 4 `FLASH`, keuze 5 `Geheugen`. De andere keuzes blijven gelijk.
- 11 sketches met FsrRfp vermelden bij Configuratie nu ook `FSR_RFP_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1 8`. Staat die op 0, dan toont de keuze Geheugen "NIET GETEST" in plaats van "FOUT".
- Niet gecompileerd en niet op hardware getest.

## 2026-12-27: DATA_LAYER_CONFIG met en zonder haakjes

- `Data.cpp` en `FsrRfp.h`: meerdere datatypes met `|` in `DATA_LAYER_CONFIG` werken nu ook zonder haakjes eromheen.
- 205 sketches en 2 documenten: het voorbeeld van `DATA_LAYER_CONFIG` staat zonder haakjes, zoals in `UserConfig.h`. Enkel commentaar.
- Niet gecompileerd en niet op hardware getest.

## 2026-12-27: voorbeelden van Data per medium en chip

- `examples/Systeem/Data`: een map per medium, met daarin de sketch met de naam van de chip.
- `EEPROM.ino` heet nu `EEPROM/AT24C256/AT24C256.ino`, `FLASH.ino` nu `FLASH/W25QXX/W25QXX.ino`, `FLASH_StartStopRead.ino` nu `FLASH/W25QXX_StartStopRead/W25QXX_StartStopRead.ino` en `FRAM.ino` nu `FRAM/MB85RC256V/MB85RC256V.ino`.
- `HC05.ino` staat nu in `BLUETOOTH/HC05/` en `NRF24L01.ino` in `RADIO/NRF24L01/`. `microSD.ino` en `microSD_StartStopRead.ino` blijven gelijk.
- De werking van de sketches blijft gelijk. Niet gecompileerd en niet op hardware getest.

## 2026-12-27: RADIO en BLUETOOTH

- NRF24L01 heet als medium voortaan RADIO: `DATA_TYPE_RADIO_SPI`, `DATA_LAYER_RADIO_SPI_...`, `DataRADIOviaSPI`, `RADIOviaSPI`, `DATA_RADIO`, `RADIO.h/.cpp`. De werking blijft gelijk. Pas eigen instellingen in `UserConfig.h` aan.
- Nieuw medium BLUETOOTH voor de HC-05: `DATA_TYPE_BLUETOOTH_UART`, met hetzelfde GB-record van 15 bytes als RADIO.
- Componentcodes van Data: eerst `DATA_DIRECT` (0x15), daarna alfabetisch van `DATA_BLUETOOTH` (0x16) tot `DATA_RADIO` (0x1B). De waarden van `DATA_TYPE_...` volgen dezelfde volgorde.
- `NRF24L01.ino` en `HC05.ino` ontvangen en verzenden, dezelfde sketch op beide boards. `NRF24L01_Ontvanger.ino` vervalt.
- Niet gecompileerd en niet op hardware getest.

## 2026-12-26: PCA9685-uitgang altijd uit na de test

- `Extender_PCA9685.ino`: elke PWM-uitgang gaat na de test uit, ook wanneer het schrijven of teruglezen mislukt.
- `Extender_DS2482v800.ino` en `Extender_TCA9548A.ino`: de beschrijving bovenaan zegt wat op het eerste kanaal en wat op alle kanalen getest wordt.
- Niet gecompileerd en niet op hardware getest.

## 2026-12-26: voorbeelden testen alle kanalen

- Keuze G in de voorbeelden met een menu roept `Diagnose()` op. De voorbeelden zijn zo klaar voor een ingevulde `Diagnose()`.
- De 16 sketches `Extender_<naam>.ino` testen elk kanaal, elke pin en elke PWM-uitgang.
- 93 sensorsketches: `RESULTAAT FLASH` en `RESULTAAT microSD` tonen `NIET GETEST` wanneer een waarde tijdens de opname niet gemeten werd, ook met een QueueOrStack van grootte 0.
- Nieuw getest: `ReadLastBeatIntervalMS()`, `ResettenGedeeldeBus()`, `LeesOntvangenByte()`, `StreamChannelA()`, `StreamChannelB()`, `RedirectSerial::write()`, en bij de MCU6701 ook het kommagetal uit FLASH en microSD.
- Niet gecompileerd en niet op hardware getest.

## 2026-12-26: volledige cyclus in de voorbeelden

- 238 bestaande sketches voor Sensoren, Extenders en Data uitgebreid, zonder nieuwe sketches: elke fase van aanmelden tot afmelden, de meetcyclus en de functies die nog ontbraken.
- Keuzemenu via de seriële monitor. Bij sensoren zijn FLASH (F) en microSD (M) optioneel.
- In 93 sensorsketches lezen F en M ook één kanaal terug van elk ander type (int, float of uint32_t) dan kanaal 1.
- Sensorsketches weigeren `DATA_LAYER_CONFIG` niet meer wanneer die niet op `DATA_TYPE_NONE` staat.
- Voorgestelde CS-pinnen: ADS1158 en ADS7953 op D7, de andere SPI-Extenders op D9. D8 (microSD) en D10 (FLASH) blijven zo vrij.
- Niet gecompileerd en niet op hardware getest.

## 2026-11-09: Sturingen × Extenders, herstel en testregister

- A4988 Native `StopSturing()`: geen onjuiste GPIO-13-grens; `NONE`/dubbele pinnen blijven afgeschermd.
- L293D/L298N Native tweepins PWM: op ESP32 terug naar GPIO-uitgangen vóór digitale richtingswissel en STOP.
- Vier PWM-via-IN-testmappen en `.ino`-bestanden hernoemd naar `Native_PWM_IN`/`PWM_IN`; CMD-testregister en Sturing-documentatie volgen de nieuwe namen.
- Geen fysieke hardwarevalidatie of Arduino-CLI-compilatie uitgevoerd.

- Aanvulling: L293D/L298N ondersteunen ook modules met uitsluitend IN1/IN2: PWM op twee Native- of PCA9685-kanalen, of volledige digitale aansturing via Native/PCF8574/PCF8575/MCP23017/MCP23S17. Afzonderlijke EN- en MIXED-varianten zijn behouden. De drie oude hardwaretestmappen zijn hernoemd; de lifecycle-sketches van L293D/L298N gebruiken nu PCF8574 en de nieuwe digitale en PWM-via-IN-tests zijn in de CMD-testlijst opgenomen.

- L298N controleert nu vóór de activatie of de parent bestaat en actief is; L293D/L298N roepen bij een mislukte PCA9685-schrijfactie ook in het bestaande driekanalenpad `StopSturing()` aan.
- Eerder uitgewerkte aansluitingen behouden: A4988 via Native en vier GPIO-Extenders met optionele `enablePin`; L293D/L298N Native, PCA9685 en gemengde GPIO/PCA9685; MAX7219 Native, volledige GPIO-bitbanging en de ondersteunde gemengde SPI/CS-varianten; ULN2003 Native en vier GPIO-Extenders.
- A4988 heeft de optionele `enablePin` en een aangepaste stopafhandeling; MAX7219 heeft een controle op de Native-parent in het hardware-SPI-pad. De bestaande namen, inclusief de goedgekeurde `extenderPWM_`, blijven behouden.
- Vergeleken met de oorspronkelijke Sturingen-testbasis zijn er 32 extra testsketches en zijn drie bestaande hardwaretests hernoemd. Alle 62 Sturing-sketches staan in `extras/TestLibrarySturingen-v2.0.0.cmd`. De vijf Sturing-documenten en de relevante architectuur-, GedeeldeBus- en configuratiedocumenten zijn bijgewerkt. Arduino-CLI- en fysieke hardwarevalidatie staan nog open.

## 2026-10-31: microSD-uitlijning

- `SENSOR.DAT` wordt geopend met `O_APPEND` in plaats van `O_AT_END` (in `RecordingStart()` en bij het heropenen in `StreamingWrite()`). Na een mislukte `write()` blijven de volgende records uitgelijnd; een half record wordt geen deel van het bestand. Geen bescherming tegen een defecte sector; foutmelding van `write()` en `sync()` blijft open (V109).
- Testregister: handmatige test "microSD schrijffout en uitlijning".

## 2026-10-31: DS3231-afwerking

- DS3231: de bestandsdatum controleert na het lezen of de chip nog antwoordt (zoals `LeesDatumTijd()`); zo niet, dan blijft de standaarddatum van SdFat staan. `ZetDatumTijd()` controleert eerst de beschikbaarheid tijdens het draaien (geen `adjust()` als de DS3231 niet beschikbaar is) en meldt het resultaat van de adrescontrole aan de foutafhandeling van GedeeldeBus, zoals `LeesDatumTijd()`.
- Testregister: de vaste starttekst van de teller vermeldt 266 testen (de teller wordt bij het openen nog altijd opnieuw berekend).

## 2026-10-31: correcties en testen

- **Componentcodes alfabetisch binnen hun groep (nieuwe nummers):** Huidtemperatuur en omgevingsmetingen: `AHT10` 0xC8, `DHT11` 0xCA, `DHT22` 0xCB, `DS18B20` 0xCC, `LM35DZ` 0xCD, `LM75A` 0xCE, `MF52A` 0xCF, `MF52D` 0xD0. Tijd: `DS3231` 0xD8. Ademgeluid en stem: `INMP441` 0x98, `MAX4466` 0x99, `MAX9814` 0x9A, `MS3625` 0x9B. Aanraking, druk en kracht: `PIEZO` 0x83. De code werkt met de namen; het nummer staat in nieuwe records van `SENSOR.DAT`/FLASH en in debugmeldingen. De docs per sensor zijn aangepast.
- DS3231: na `now()` en `adjust()` wordt gecontroleerd of de chip nog antwoordt (patroon van de MPU6500); alleen dat gaat naar de foutafhandeling van GedeeldeBus. Batterijverlies of een ongeldige tijd geeft `false` in `LeesDatumTijd()` zonder busfout. `ZetDatumTijd()` geeft het resultaat van die controle terug. De bestandsdatum vult eerst de standaardwaarden van SdFat in (SdFat initialiseert ze niet) en gebruikt de klok alleen met dezelfde geldigheid als `LeesDatumTijd()`, inclusief batterijverlies. Beperking gedocumenteerd.
- Screen: `Screen::Pixel::Print()` rekent de nieuwe cursorpositie met een breder tussentype; cursorpositie plus tekstlengte boven 255 loopt niet meer over.
- NRF24L01: DATA.md vermeldt expliciet best-effort zonder ontvangstgarantie en de meting van de duur van `write()` (gemiddeld en maximaal).
- Nieuwe voorbeelden BioAmp EXG Pill: `Sensor_BioAmpEXGPill_ECG_Hartslag`, `_EMG_Envelop`, `_EOG_Knipperen`.
- README: overzichtsafbeelding "Sensoren (43)" (`docs/Systeem/Screenshots/`).
- Documentatie teruggezet: `ADS1115.md` (data rate), `AD8232.md` (LO+ en LO-), `VEILIGHEID.md`.
- Testscripts: nieuwe tests voor DS3231, XY-STICK, MS3625 (alleen ESP32-S3), de drie BioAmp-voorbeelden, ISD1820, NRF24L01 (zender en ontvanger), HC-05 (alleen UNO R4), microSD met DS3231 en ST7735S; ongeldige configuraties voor DS3231 (aantal, adres), NRF24L01 (aantal, type, radiokanaal) en de pixelschermcontroller.
- `docs/ARCHITECTURE.md`: nieuwe bestanden opgenomen.

## 2026-10-31: nieuwe hardware uit de Hardware-TODO

- **Hernoemd (geen alias):** `KY015` wordt de familie `DHTxx` (`src/Systeem/Sensor/DHTxx.h/.cpp`). Componentcodes `DHT11` (was `KY015`) en `DHT22` (nieuw); `SENSOR_KY015_AANTAL` wordt `SENSOR_DHT11_AANTAL`, met daarnaast `SENSOR_DHT22_AANTAL`; `ConfigKY015` wordt `ConfigDHTxx`; het voorbeeld `Sensor_KY015` wordt `Sensor_DHTxx`; de doc `KY015.md` wordt `DHTxx.md`. De testscripts Sensoren en SensorenOngeldig testen DHT11 en DHT22.
- Pixelscherm: nieuwe instelling `ACTIEF_PIXEL_SCREEN_CONTROLLER` met `SCREEN_ST7789` (standaard, ongewijzigd) of `SCREEN_ST7735S` (1,8″, alleen met `SCREEN_128X160`, `initR(INITR_BLACKTAB)`).
- Nieuwe sensor `DS3231`: klok met batterijback-up via I2C (`SENSOR_DS3231_AANTAL`, `I2C_ADDRESS_SENSOR_DS3231_1` = 0x68), `LeesDatumTijd()` en `ZetDatumTijd()`, Data-kanalen Unix-tijd en temperatuur. Met microSD krijgen bestanden automatisch de echte bestandsdatum; het recordformaat van `SENSOR.DAT` blijft gelijk. Nieuwe afhankelijkheid: RTClib.
- Nieuw Data-medium `DATA_TYPE_NRF24L01_SPI` (0x2000): `DataNRF24L01viaSPI` (componentcode `DATA_NRF24L01`, 0x1A) stuurt elk GB-record na `StreamingStart()` ook draadloos door (15 bytes, geen auto-ack). Instellingen `DATA_LAYER_NRF24L01_SPI_AANTAL`, `_1_CS_PIN`, `_1_CE_PIN`, `_1_RF_CHANNEL`, `_1_ADRES`. Voorbeelden `NRF24L01` (zender) en `NRF24L01_Ontvanger`. Nieuwe afhankelijkheid: RF24.
- Nieuwe componentcode `MS3625`: MEMS-microfoon via I2S, compatibel met de INMP441 (klasse `INMP441`, alleen ESP32-S3). Voorbeeld `Sensor_MS3625`.
- Nieuwe voorbeelden zonder nieuwe klasse: `Sensor_XYSTICK` (joystick via het ADC-contract van de ADS1115 en een native knop), `Sturing_ISD1820` (opnemen en afspelen met twee keer `Relais`), `Data/HC05` (Bluetooth via `Serial1`).
- Docs: `DHTxx.md`, `DS3231.md`, `DATA.md` (NRF24L01, HC-05, bestandsdatum), `INMP441.md` (MS3625), `Relais.md` (ISD1820), `SCREEN.md` en `Configuratie/SystemConfig.md` (controller), `ARCHITECTURE.md`.

## 2026-10-25: Testscripts

- UNO Q (`arduino:zephyr:unoq`) staat in de testmatrix bij EXPERIMENTAL in plaats van EXTENDED (`TestLibraryCommon.cmd`); de UNO Q wordt nog altijd gecompileerd, maar telt niet mee voor de eindstatus. `docs/HARDWARE_SUPPORT.md` vermeldt de UNO Q als experimenteel.
- `COMPILE_ISSUES.md`: de lokale correctie in Adafruit ST7735 and ST7789 Library voor de STM32 Nucleo F401RE (`wiring_private.h`), met de upstream-meldingen issue #225 en PR #226. `README.md` en `docs/HARDWARE_SUPPORT.md` verwijzen ernaar.
- `TestLibraryCommonOngeldig.cmd`: `cls` vóór het wissen van het logbestand, en per run eigen tijdelijke bestanden (`GA_RUN_ID`), zodat scripts die tegelijk lopen elkaar niet overschrijven.
- Nieuwe tests: GedeeldeBus `Tik_Enkele_Samen_Instortend_Cocktail`; Sensoren `Sensor_RFP602_DIRECT`, `_FLASH` en `_MICROSD`; Tools `I2C_MetenHerstelEnBlokkeertijd`; SensorenOngeldig de oude RFP602-namen; SturingenOngeldig "Relais vereist mixed pins" en "ULN2003 vereist mixed pins"; InputOngeldig en GedeeldeBusOngeldig onbekend invoertype en ongeldige invoertype-combinatie.
- `TestLibraryInputOngeldig-v2.0.0.cmd`: de test "ongeldige invoertype-combinatie" verwacht nu de foutmelding "Geldige INPUT_KANAAL_CONFIG: ...", zodat ook de tweede controle in `Input.h` getest wordt.
- `TestLibrarySturingenOngeldig-v2.0.0.cmd`: de test "PCA9685 ondersteunt maximaal 2 instanties" staat er weer.
- `extras/TestLibraryAllCmdParallel.cmd`: opent de acht testdomeinen als tabs in één Windows Terminal-venster, zonder BOM.
- `.gitattributes`: `*.cmd` en `*.bat` krijgen altijd Windows-regeleinden (CRLF); de zes `.cmd`-bestanden die nog LF hadden, zijn omgezet.

## 2026-10-23: ADS1115 als gewone Extender; ADC_NATIVE en INPUT_TYPE_DIGITAL vervallen

Doel: v2.0.0 wordt de nieuwe basis zonder overbodige v1.1.2-sporen. Het Stimulus Shield v2.0.0 leest het keypad via de PCF8574, zodat acht native pinnen vrij blijven.

- `ADC_NATIVE` (structuur en componentcode `0x25`) en de native analoge leesroute zijn vervallen; `ADC_BITS` is standaard `15` en `DELAY_US` standaard `0`.
- Het begrip ADC-backend is vervallen: `ADC_BACKEND`, `ADC_BACKEND_NATIVE`, `ADC_BACKEND_ADS1115` en `I2C_ADDRESS_ADS1115` bestaan niet meer. Het adres staat bij de Extender: `I2C_ADDRESS_EXTENDER_ADS1115_1` (standaard `0x48`); `EXTENDER_ADS1115_AANTAL` is standaard `1`.
- Het globale object `ADC_ADS1115` en `struct ADC_ADS1115` zijn vervallen. ADS1115 is een gewone Extender: de `.ino` maakt een `ExtenderADS1115` aan en geeft die als parent aan RFP602 door.
- **API-wijziging RFP602:** `RFP602()` en `RFP602(Data*)` zijn vervallen. Nieuw: `RFP602(parent, component[, sensorPin1..4][, Extender])` en dezelfde varianten met `Data*`. Zonder kanalen gelden `RFP602_ADC_PIN_SENSOR_1..4`.
- RFP602 kiest zijn ADC via zijn parent (`ADS1115viaParent()`); is de parent geen ondersteunde ADC-Extender, dan meet RFP602 niets en faalt `Activeren()`. Een andere ADC-Extender ondersteunen vraagt alleen een extra meettak in RFP602, onder `#if EXTENDER_<NAAM>_AANTAL > 0`.
- Hernoemd: `AANTAL_SENSOREN_AANWEZIG` wordt `RFP602_AANTAL_SENSOREN_BESCHIKBAAR`; `ADC_PIN_SENSOR_1..4` wordt `RFP602_ADC_PIN_SENSOR_1..4`, standaard `static_cast<uint8_t>(ExtenderADS1115::ExtenderPins::EP_AIN0)` tot `EP_AIN3`.
- `INPUT_TYPE_DIGITAL`, `InputDigital`, `InputKanaal::DIGITAL` en de `INPUT_KEYPAD_PIN_...`-mapping zijn vervallen; `INPUT_KANAAL_CONFIG` is standaard `INPUT_TYPE_PCF8574`.
- Vervallen voorbeelden: `ADC_Backend_Native`, `InputkanalenDIGITAL`, `InputkanalenDIGITALmetArgumenten`.
- `ADC_Backend_ADS1115` is verplaatst en hernoemd naar `examples/Systeem/GedeeldeBus/Extenders/Extender_ADS1115_Meetkwaliteit/`; de map `examples/Systeem/ADC_Backend/` vervalt. Het testdomein ADC (`TestLibraryADC-v2.0.0.cmd`, `TestLibraryADCOngeldig-v2.0.0.cmd`) vervalt; de gevallen zitten nu in het domein Extenders. De releasevalidatie telt daardoor zeven domeinen (veertien domeincycli).
- Stimulus Shield v2.0.0 is de enige geldige hardwarebron (D044, vervangt D031): de documentatie en tekeningset staan onder `docs/Uitbreidingskaarten/Stimulus Shield v2.0.0/`; de map `Stimulus Shield v1.1.2` vervalt. De SW1-adrestabel volgt nu het schema (1 = VCC `0x49`, 2 = GND `0x48`, 3 = SCL `0x4B`, 4 = SDA `0x4A`).
- Tekeningset Stimulus Shield v2.0.0 vervangen door de gecorrigeerde export van 2026-10-22: U8 HV3 en HV4 zijn nu verbonden met H10 pin 2 (D11 MOSI) en pin 1 (D13 SCK). De PDF heet `Schematic_Stimulus-Shield-GroeiAcademie-FrameWork-v2.0.0_2026-10-22.pdf`.
- DECISION_LOG: D043 en D044 toegevoegd.
- Opkuis voor de RC: ongebruikte `_LCD_ADS1115_FOUT` en `_LCD_ADS1115_NIET_GEVONDEN` verwijderd uit alle taalbestanden; `library.properties` vermeldt GedeeldeBus, Extenders en Sensoren; README noemt 16 Extenders; TODO-notities in de configuratie en bij IN302 herschreven als "MOGELIJKE UITBREIDING NA v2.0.0", "MOGELIJKE ALTERNATIEVE NAMEN" en "Na v2.0.0"; D042 punten (22) en (23) beslist (geen aparte busmelding in v2.0.0, pauze blijft 100 ms).
- `GedeeldeBusComponent` hernummerd: groepen alfabetisch, elke groep begint op een waarde die eindigt op 0 of 5. Bereiken: 0x00-0x0F Input, 0x10-0x1F Output en Data, 0x20-0x7F Extender, 0x80-0xDF Sensor, 0xE0-0xFE Sturing (gereserveerd), 0xFF ROOT. Nieuwe waarden: DigitalPins 0x40-0x43, TCA9548A 0x45, DS2482v800 0x50, PCA9685 0x55, MAX14830 0x65, SC16IS752 0x66, `GC_SENSOR` 0x80, `RFP602` 0xA4 (groep Druk en kracht). Componentcodes worden overal bij naam gebruikt; alleen de hexadecimale DEBUG-uitvoer verandert.
- `INPUT_DIGITAL` (0x01) verwijderd uit `GedeeldeBusComponent`: rest van `INPUT_TYPE_DIGITAL`.
- `docs/HARDWARE_SUPPORT.md`: de tabel met interne ADC-resoluties blijft ter informatie; het FrameWork meet analoog via een ADC-Extender.
- Sensoren en Sturingen transparant inpluggen (V5 en V7 tot V11):
  - V8: `GedeeldeBusNode` kreeg `StartExtenderReadAnalog()`, `IsExtenderReadAnalogReady()` en `GetExtenderReadAnalogValue()`: een child meet via zijn parent-ADC zonder het type te kennen. Het meetbereik gaat mee per meting; de waarde is geschaald naar `ADC_BITS`. Ingevuld in `ExtenderADS1115`.
  - R1 tot R3: `StartExtenderReadAnalog()` geeft een `int8_t` (1 gestart, 0 bezet, -1 hardwarefout, -2 niet ondersteund); bereik 0 controleert alleen. `ExtenderADS1115` weigert een tweede meting zolang de vorige niet opgehaald is (`metingBezig`); `Get` geeft altijd vrij. Alleen -1 telt voor D042. RFP602 start in `Activeren()` geen meting meer.
  - `GetExtenderReadAnalogValue()` geeft nooit een oude registerwaarde als nieuwe meting (eerst `isReady()`); RFP602 onthoudt `laatstePin` alleen na een gestarte meting; de time-out van 150 ms geldt voor de volledige aanvraag.
  - Configuratie per component (F1 tot F7): de instellingen per Extender en per Sensor staan in `src/Configuratie/Extenders/ConfigExtender<NAAM>_template.h` (16) en `src/Configuratie/Sensoren/ConfigRFP602_template.h`, letterlijk verhuisd uit `UserConfig_template.h`. Een persoonlijke kopie zonder `_template` wordt na `UserConfig.h` en vóór de standaardwaarden van `SystemConfig.h` ingelezen, alleen als ze bestaat, en niet bij `GROEIACADEMIE_IGNORE_USER_CONFIG`. `SystemConfig.h` behoudt alle standaardwaarden. De persoonlijke bestanden staan in `.gitignore`. `WACHT_LOSLATEN_DELAY_MS` en `DELAY_US` blijven in `UserConfig.h` onder "STIMULUS". Map `src/Configuratie/Sturingen/` voor later.
  - R5: beperkingen gedocumenteerd in `docs/Systeem/GEDEELDEBUS.md` (herstel alleen I2C, genormaliseerde waarde, digitale functies via `GEDEELDE_BUS_MIXED_PINS`).
  - V5: RFP602 gebruikt die functies; `ADS1115viaParent()` vervalt, en de gain wordt niet meer in `Activeren()` gezet maar per meting. Daarmee kan een tweede Sensortype op dezelfde ADS1115 de gain van RFP602 niet meer wijzigen.
  - V9: `WriteExtenderPWM()` op `GedeeldeBusNode`, ingevuld in `ExtenderPCA9685`; optioneel `EXTENDER_PCA9685_1_PWM_FREQUENTIE` en `EXTENDER_PCA9685_2_PWM_FREQUENTIE`.
  - V7: `ExtenderPCA9685` zet ALLCALL uit (mogelijk conflict met een TCA9548A op 0x70).
  - V10: `ExtenderMCP23S17` vult de drie digitale pinfuncties in, zoals `ExtenderMCP23017`.
  - V11: `StopSturing()` op `GedeeldeBusNode` (standaard leeg), aangeroepen bij uitschakelen tijdens runtime-herstel, bij afmelden en bij een mislukte activatie.
  - G3: `StopSturing()` wordt bij uitval tijdens runtime-herstel ook bij het uitgevallen component zelf aangeroepen, na zijn kinderen.
- RFP602 per set (1a en 1b):
  - **Hernoemd:** de 16 instellingen van RFP602 krijgen `_SET_1`: `RFP602_AANTAL_SENSOREN_BESCHIKBAAR_SET_1`, `RFP602_ADC_PIN_SENSOR_1_SET_1` tot `_4_SET_1`, `RFP602_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1`, `RFP602_CHANNEL_1_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1` tot `CHANNEL_4`, `RFP602_DATA_RECORD_FILE_SET_1`, `RFP602_RUNTIME_DREMPELS_FOUTNIVEAU_SET_1` en `RFP602_CHANNEL_1_RUNTIME_DREMPELS_FOUTNIVEAU_SET_1` tot `CHANNEL_4`. Een oude naam geeft een `#error` met de nieuwe naam.
  - **Hernoemd:** het globale object `sensorRFP602` wordt `sensorRFP602set1`. Een sketch met de oude naam compileert niet meer ("sensorRFP602 was not declared").
  - **Nieuw:** een optionele tweede set. Ze bestaat alleen als `RFP602_AANTAL_SENSOREN_BESCHIKBAAR_SET_2` gedefinieerd is (2 of 4), met dezelfde instellingen op `_SET_2` en het globale object `sensorRFP602set2`. Elke set heeft een eigen ADS1115: set 2 vraagt `EXTENDER_ADS1115_AANTAL` 2. Alle constructors van RFP602 kregen als laatste parameter `uint8_t set = 1`.
  - Elk RFP602-object heeft zijn eigen buffers van de QueueOrStack, nooit gedeeld: `ruweDataQueueOrStackChannel1..4` (was `ruweDataQueueOrStackchannel1..4`). Met set 2 is de grootte per channel de grootste van set 1 en set 2; zonder set 2 is het geheugen ongewijzigd.
  - Een eigen opnamebestand per set kan de Data-laag nog niet: `RFP602_DATA_RECORD_FILE_SET_2` geeft een `#error`.
  - Nieuw voorbeeld `examples/Systeem/GedeeldeBus/Sensoren/Sensor_RFP602_TweeSetsOpTweeADS1115/` en een testgeval in `TestLibrarySensoren-v2.0.0.cmd`.
- `ExtenderPCA9685`: optionele OE-pin `EXTENDER_PCA9685_1_OE_PIN` en `EXTENDER_PCA9685_2_OE_PIN` (noodstop in hardware). De uitgangen gaan pas aan als de chip goed opstartte; `StopSturing()` zet ze uit. De OE-pin wordt niet gereserveerd in de GedeeldeBus.
- `ConfigRFP602_template.h`: het dubbele blok "RFP602 DATA" verwijderd.
- `InputTypes.h`: de twee keypadtypes die nog niet bestaan, staan nu als "MOGELIJKE UITBREIDING NA v2.0.0".
- Testplan ADC-contract (T2): zeven test-sketches onder `examples/Systeem/GedeeldeBus/Sensoren/` (`Sensor_RFP602_Test_OngeldigePin`, `_ADC_Bezet`, `_Hardwarefout`, `_Timeout_Conversie`, `_ZonderGet`, `_VerkeerdeParent`, `_EigenBuffers`) en `examples/Systeem/GedeeldeBus/Extenders/Extender_PCA9685_Test_OE_Pin`, opgenomen in `TestLibrarySensoren-v2.0.0.cmd` en `TestLibraryExtenders-v2.0.0.cmd`.
- `TestLibraryInput-v2.0.0.cmd`: de drie EEPROM-tests van HX1838 slaan de UNO Q over (`arduino:zephyr:unoq`).


## 2026-10-08: Extenders: vaste libraries en documentatie

- `ExtenderADS1115` gebruikt voortaan uitsluitend **Rob Tillaart ADS1X15 0.6.2**; de keuze voor Adafruit ADS1X15 is uit de actuele configuratie en code verwijderd.
- `ExtenderPCF8574` gebruikt voortaan uitsluitend **Rob Tillaart PCF8574 0.4.5**; de keuze tussen eigen driver en Rob Tillaart is uit de actuele configuratie en code verwijderd.
- ADS1115 en PCF8574 erven de publieke API van de gekozen Rob-library rechtstreeks.
- `ExtenderPCF8574::pinMode(ExtenderPins, uint8_t)` blijft als FrameWork-extra behouden.
- De bestaande Rob-Extenders `ExtenderPCF8575`, `ExtenderMCP23017` en `ExtenderTCA9548A` erven eveneens rechtstreeks hun Rob-library.
- Voor alle 14 bestaande Extenders staat de Extenderdocumentatie rechtstreeks onder `docs/Systeem/`.
- Bij library-gebaseerde Extenders verwijst de eigen `.md` expliciet naar de officiële librarydocumentatie voor de volledige publieke API; de FrameWork-documentatie beperkt zich tot integratie en eigen aanvullingen.
- Historische documentatie van eerdere releases, waaronder v1.1.2, blijft historisch ongewijzigd.
- Hardware-/acceptatietests van de nieuwe vaste ADS1115- en PCF8574-keuze blijven nog uit te voeren.

Alle betekenisvolle wijzigingen aan GroeiAcademie FrameWork worden in dit bestand bijgehouden.

Historische secties beschrijven de toestand van die release en kunnen daarom bestandsnamen, paden en API’s noemen die in de huidige beta v2.0.0 niet meer bestaan. De sectie `2.0.0` beschrijft de huidige ontwikkellijn.

De versienummers volgen de versie in `library.properties`.

## [Unreleased]



### GedeeldeBus: compile-time Extenders

- alleen Extenders die via `EXTENDER_<NAAM>_AANTAL` of `INPUT_KANAAL_CONFIG` effectief nodig zijn, worden mee gecompileerd; niet gebruikte Extenderheaders en Extendercode blijven buiten de build;
- `ExtenderPCF8574` blijft beschikbaar voor `INPUT_TYPE_PCF8574`.

### GedeeldeBus: naamgeving

- `GedeeldeBusInitialiseren()` werd eerder hernoemd naar `InitialiserenGedeeldeBus()`; in beta v2.0.0 is GedeeldeBus niet langer een aparte prototype-route maar onderdeel van de normale architectuur.

## 2.0.0

- documentatie opnieuw uit de actuele v2.0.0-code afgeleid: filestructuur, GedeeldeBus-lifecycle, Extenders, `EP_`-resources, RFP602 en de huidige dummy `Diagnose()` zijn met de broncode gelijkgetrokken;

### Data-media: medium en aansluiting (2026-10-17)

- één bit per medium en aansluiting: `DATA_TYPE_EEPROM_NATIVE`, `DATA_TYPE_EEPROM_I2C`, `DATA_TYPE_FLASH_SPI`, `DATA_TYPE_FRAM_I2C`, `DATA_TYPE_MICROSD_SPI`; `DATA_TYPE_EEPROM_SPI` en `DATA_TYPE_FRAM_SPI` gereserveerd (nog `#error`); de oude namen `DATA_TYPE_EEPROM`, `DATA_TYPE_FLASH`, `DATA_TYPE_FRAM` en `DATA_TYPE_MICROSD` verdwijnen; `typesActief` wordt 16 bits;
- alle instellingen krijgen de aansluiting in hun naam, bv. `DATA_LAYER_EEPROM_I2C_1_I2C_ADDRESS`, `DATA_LAYER_FLASH_SPI_1_CS_PIN`; `RFP602_..._DIRECT_QUEUE_OR_STACK_SIZE` wordt `RFP602_..._QUEUE_OR_STACK_SIZE`;
- één bestand per medium met alle aansluitingen; `FRAM_I2C.h/.cpp` wordt `FRAM.h/.cpp`;
- structs `DataEEPROMviaNative`, `DataEEPROMviaI2C`, `DataFLASHviaSPI`, `DataFRAMviaI2C`, `DataMICROSDviaSPI`, `DataDIRECT`; nieuwe component `DATA_DIRECT` (0x19);
- nieuw medium EEPROM NATIVE met `ReadNativeEEPROM()`/`WriteNativeEEPROM()`, `DATA_LAYER_EEPROM_NATIVE_SIZE` en het vaste blok `HX1838_EEPROM_NATIVE_SIZE` (24 bytes);
- Data houdt per medium een lijst van zijn chips bij (`Data->FLASHviaSPI[]` enz.); elke chip wist zijn plaats in zijn destructor;
- DIRECT is een kind van Data; de QueueOrStack werkt los van DIRECT;
- `SensorWrite()`/`SensorRead()` verdwijnen; `StreamingRead()` en `RecordRead()` krijgen het channel mee en vallen terug op `lastValue` van dat channel;
- FLASH: `SPIMemory` vervangen door `Adafruit SPIFlash` (zonder cache, eigen transport `TransportFLASHviaSPI`); compileert nu ook op de UNO R4;
- microSD: `SD` vervangen door `SdFat` (via de "SdFat - Adafruit Fork", zodat FLASH en microSD samen compileren);
- `library.properties`: `SD` en `SPIMemory` weg, `Adafruit SPIFlash` en `SdFat - Adafruit Fork` erbij;
- Data-componentcodes in de volgorde van de bits: `DATA_DIRECT` 0x15, `DATA_EEPROM` 0x16, `DATA_FLASH` 0x17, `DATA_FRAM` 0x18, `DATA_MICROSD` 0x19;
- de nooit gebruikte `DATA_LAYER_<MEDIUM>_<NR>_QUEUE_OR_STACK_SIZE` zijn verwijderd; nieuw: FLASH-schrijfbuffer `DATA_LAYER_FLASH_SPI_<NR>_BUFFER_SIZE` (standaard 0);
- GedeeldeBus: gemengde pinnen (`GEDEELDE_BUS_MIXED_PINS`): per exclusieve pin het board of een Extender; FLASH en microSD kunnen CS op een PCF8574, PCF8575 of MCP23017 hebben (O8).

### Data

- `DATA_TYPE_FRAM` toegevoegd als extra Data-type naast DIRECT, EEPROM, FLASH en microSD;
- `FRAM_I2C` toegevoegd als I2C-child van `Data`, volgens dezelfde bestaande GedeeldeBus-lifecycle als de andere concrete Data-media;
- de implementatie gebruikt Rob Tillaart `FRAM_I2C` en erft rechtstreeks van class `FRAM`; de huidige referentie is MB85RC256V 32 KB;
- `GedeeldeBusComponent::DATA_FRAM` gebruikt componentcode `0x17`;
- `TestLibraryData-v2.0.0.cmd` compileert `examples/Systeem/Data/FRAM/FRAM.ino` met I2C-adres `0x50`; de hardware-stresstest staat in `extras/stress/Test_FRAM/Test_FRAM.ino`;
- `library.properties` bevat `FRAM_I2C` als dependency.

### Screen

- `Screen` is de enige v2.0.0-Screen-architectuur en werkt via de normale v2.0.0-GedeeldeBus-lifecycle; de oude niet-GedeeldeBus-Screen-route is verwijderd;
- alle blijvende Screen-hardware en Screen-status zitten in het `Screen`-object, waaronder `Screen.Character.display`, `Screen.Pixel.display`, `Screen.Pixel.PixelScreen`, callbacks, status en de GedeeldeBus-kinderen;
- `Screen.Character.display` is het concrete `LiquidCrystal_I2C`-object; `Screen.Pixel.display` is het concrete `Adafruit_ST7789`-object; `Screen.Pixel.PixelScreen` blijft voorlopig de `Adafruit_GFX*`-pointer naar dat object tot de definitieve pointernaam is gekozen;
- `Screen` doorloopt de normale GedeeldeBus-lifecycle (`aanmelden()` → `controleren()` → `inpluggen()` → `activeren()`); de geselecteerde Character-, Pixel- en Serial-kinderen worden daarin afzonderlijk verwerkt; fysieke initialisatie gebeurt in de lifecycle van het betreffende kind;
- de afzonderlijke `Adafruit_ST7789 pixelScreen(...)`-constructie, `pixelScreen.init(...)`, `pixelScreen.setRotation(...)` en `PixelScreen = &pixelScreen` verdwijnen uit de Screen-voorbeelden;
- de vijf dubbele Screen-voorbeelden onder `examples/Systeem/GedeeldeBus/` zijn verwijderd; de vijf voorbeelden onder `examples/Systeem/Screen/` gebruiken de v2.0.0-object-API;
- `extras/TestLibraryScreen-v2.0.0.cmd` toegevoegd als tijdelijke, gerichte Screen-test op Arduino UNO R4 Minima.

### Input

- `Input` is de enige v2.0.0-Input-architectuur en werkt via de normale v2.0.0-GedeeldeBus-lifecycle; de oude backward/non-PROTOTYPE-Input-routes zijn verwijderd.
- DIGITAL, PCF8574 en HX1838 worden als GedeeldeBus-kinderen van `Input` ingeplugd; de blijvende Input-status en kanaalstatus zitten in het `Input`-object.
- de publieke Input-aanroepen lopen via het object; de vroegere publieke `InputConfigureren()`-stap is verwijderd en initialisatie gebeurt volledig via de GedeeldeBus-lifecycle; minimale PCF8574/HX1838-hardwarecontrole gebeurt in `Input::inpluggen()` en de overgebleven kanalen worden daarna via `Input::Activeren()` operationeel gemaakt.
- `INPUT_PCF8574` en `EXTENDER_PCF8574` gebruiken dezelfde interne `ExtenderPCF8574`-codebasis; Input gebruikt de PCF8574-functionaliteit via `ExtenderPCF8574`, die rechtstreeks van Rob Tillaart `PCF8574` erft. `library.properties` declareert `PCF8574 (>=0.4.0)` momenteel nog als dependency.
- `GedeeldeBusComponent::INPUT_PCF8574` blijft de exclusieve Input-rol en de shield-pinindeling aanduiden; fysiek telt deze PCF8574 als de eerste gebruikte PCF8574 in de I2C-adresreeks.
- wanneer `INPUT_PCF8574` het standaardadres `0x20` gebruikt, krijgt `EXTENDER_PCF8574_1` standaard `0x21` en `EXTENDER_PCF8574_2` standaard `0x22`.
- de negen dubbele Input-voorbeelden onder `examples/Systeem/GedeeldeBus/` zijn verwijderd; de negen voorbeelden onder `examples/Systeem/Input/` gebruiken de v2.0.0-object-API.
- `extras/TestLibraryInput-v2.0.0.cmd` toegevoegd als tijdelijke, gerichte Input-test op Arduino UNO R4 Minima; deze bevat het relevante Input-deel van `TestLibraryGereleased.cmd` en drie HX1838-tests.

### Stimulus

- `Stimulus` is de enige v2.0.0-Stimulus-objectstructuur; de bestaande meet- en vergelijkingsalgoritmes blijven inhoudelijk behouden.
- de publieke Stimulus-aanroepen en blijvende Stimulus-status lopen via `Stimulus`, waaronder `Stimulus.MeetStimulus(...)`, `Stimulus.MeetStimulusSimultaan(...)`, offsets, marges en tellers.
- `ADC_NATIVE` en `ADC_ADS1115` zijn configureerbare GedeeldeBus-objecten; `sensorRFP602` wordt op de geselecteerde ADC-route ingeplugd en Stimulus leest via `sensorRFP602`.
- bij `ADC_ADS1115` gebruikt `sensorRFP602` hetzelfde `ADC_ADS1115`-object dat van `ExtenderADS1115` erft; een afzonderlijk `Adafruit_ADS1115`-object binnen Stimulus is verwijderd.
- de vijf Stimulus-voorbeelden gebruiken de v2.0.0-object-API van `Screen`, `Input` en `Stimulus`; het dubbele gecombineerde Stimulus-voorbeeld onder `examples/Systeem/GedeeldeBus/` is verwijderd.
- de vijf Stimulus-voorbeelden blijven de actuele v2.0.0-testbasis voor de Stimulus-objectroute; in `extras/` bestaat momenteel geen afzonderlijk `TestLibraryStimulus-v2.0.0.cmd`.
- de eerste RFP602-sensorlaag is toegevoegd als directe, één-op-één omzetting van de bestaande Stimulus-uitlezing;
- `sensorRFP602` wordt als Sensor-kind op de gekozen ADC-extender ingeplugd;
- `sensorRFP602.RawAnalogRead(...)` neemt de directe sample-uitlezing over van `Stimulus.RawAnalogRead(...)`;
- `sensorRFP602.sensorPin[4]` neemt de vier bestaande Stimulus-kanalen over;
- SensorKernel, buffering en andere collectiemodi zijn in deze stap bewust nog niet toegevoegd.

### ADC-laag

- `ADC_NATIVE` en `ADC_ADS1115` zijn de twee exclusieve ADC-routes binnen de v2.0.0-GedeeldeBus-architectuur.
- `ADC_ADS1115` gebruikt rechtstreeks dezelfde `ExtenderADS1115`-codebasis als een gewone ADS1115-extender.
- `ADC_ADS1115` gebruikt standaard `I2C_ADDRESS_ADS1115`; wanneer deze route actief is, schuift `EXTENDER_ADS1115_1` standaard naar het volgende ADS1115-adres en `EXTENDER_ADS1115_2` naar het daaropvolgende adres.
- de twee bestaande voorbeelden onder `examples/Systeem/ADC_Backend/` valideren voortaan het aanmelden, controleren en inpluggen via GedeeldeBus; de sensorlaag wordt in deze stap nog niet gebruikt.
- `extras/TestLibraryADC-v2.0.0.cmd` toegevoegd als tijdelijke, gerichte ADC-test op Arduino UNO R4 Minima.

### GedeeldeBus / Extenders / diagnose

- `GedeeldeBusNewComponent<T>(...)` voert de vaste lifecycle `aanmelden()` → `controleren()` → `inpluggen()` → `activeren()` uit;
- `inpluggen()` is de lifecycle-stap voor het inpluggen en de noodzakelijke basisinitialisatie van resources; in de huidige code zitten sommige concrete hardwarecontroles nog in `Activeren()`;
- `GedeeldeBusNode` bevat onder `DEBUG` een virtuele dummy `Diagnose()` als voorbereide interface voor latere uitgebreide elektronische functietesten;
- de 14 concrete Extenders staan elk in een eigen `.h/.cpp` onder `Systeem/GedeeldeBus`;
- alle waarden van alle `ExtenderPins`-enums gebruiken voortaan consequent `EP_<pinnaam>`; hierdoor botsen fabrikantnamen zoals `GPIO0` niet met bestaande `SystemConfig.h`-macro's;
- de geldige ExtenderPins-bereiken worden door GedeeldeBus gecontroleerd;
- `RFP602` is de eerste concrete Sensor onder `src/Systeem/Sensor/`.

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
