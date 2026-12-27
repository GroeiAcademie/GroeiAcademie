# SystemConfig.h

Bronbestand: [`../../src/Configuratie/SystemConfig.h`](../../src/Configuratie/SystemConfig.h)

`SystemConfig.h` bevat de officiële standaardwaarden en fallbackwerking. Maak voor blijvende persoonlijke instellingen een kopie van [`../../src/Configuratie/UserConfig_template.h`](../../src/Configuratie/UserConfig_template.h), noem die kopie `UserConfig.h` en laat ze in `src/Configuratie/` staan.

De laadvolgorde voor de systeemconfiguratie is:

```text
vaste keuzewaarden
-> eventueel UserConfig.h
-> eventueel de persoonlijke componentbestanden (Extenders/Config<NAAM>.h, Sensoren/Config<NAAM>.h, Sturingen/Config<NAAM>.h)
-> officiële fallbackwaarden uit SystemConfig.h
```

De gekozen taal wordt daarna afzonderlijk geladen:

```text
librarycode onder src
-> eventueel UserLibrary_XX.h
-> Library_XX.h als fallback

voorbeeldprogramma's
-> eventueel UserExample_XX.h
-> Examples_XX.h als fallback
```

Iedere gebruikersinstelling uit `UserConfig.h` krijgt voorrang op de fallback uit `SystemConfig.h`. Iedere ontbrekende instelling valt terug op `SystemConfig.h`. De actieve gebruikersbestanden staan in `.gitignore`.

Gewone examples stellen libraryconfiguratie niet rechtstreeks in de `.ino` in. Een globale compilerdefinitie kan een configuratiewaarde vóór `UserConfig.h` vastleggen. Zonder zo'n compilerdefinitie geldt steeds: eventueel `UserConfig.h`, daarna de fallback uit `SystemConfig.h`. `GROEIACADEMIE_IGNORE_USER_CONFIG` kan worden gebruikt voor een gecontroleerde build die het persoonlijke gebruikersbestand en alle persoonlijke componentbestanden bewust overslaat.

## Sjabloonvoorstel, fallback en actieve waarde

Een `Config*_template.h` is uitsluitend een kopieersjabloon: regels als `// #define SENSOR_INMP441_AANTAL 1` zijn **uitgecommentarieerd** en activeren geen sensor. De term *sjabloonvoorstel* in een componenthandleiding geeft daarom geen effectieve standaardwaarde aan. De echte fallback volgt uit de `#ifndef`/`#define`-blokken van `SystemConfig.h` en wordt alleen gebruikt wanneer geen eerdere definitie bestaat.

Voorbeeld uit de huidige code: `ConfigINMP441_template.h` toont `SENSOR_INMP441_AANTAL 1` als uitgecommentarieerd voorstel, maar `SystemConfig.h` gebruikt **0** als fallback. Een actieve definitie in `UserConfig.h`, `ConfigINMP441.h` of via een globale compilerdefinitie kan die fallback vervangen. Voor `EXTENDER_ADS1115_AANTAL` is de fallback juist **1**, terwijl het meegeleverde actieve `ConfigADS1115.h` **0** instelt. Ook bij andere aantallen moeten deze drie niveaus afzonderlijk worden gelezen.

`FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_2` is uitzonderlijk: er bestaat **geen fallbackdefinitie** voor set 2. Zonder expliciete definitie is de tweede set afwezig. Dit volgt uit `SystemConfig.h` en `ConfigFsrRfp_template.h`; de waarde `2` in het sjabloon is alleen een optioneel voorstel.
## Taalkeuze

Selecteer in `UserConfig.h` exact één taal. Zonder `UserConfig.h` gebruikt `SystemConfig.h` standaard Nederlands.

```cpp
#define LANGUAGE_NL
// #define LANGUAGE_DE
// #define LANGUAGE_EN
// #define LANGUAGE_FR
```

Meer dan één actieve taal veroorzaakt bewust een compilerfout. De gekozen taal bepaalt welke `Library_XX.h`- en `Examples_XX.h`-bestanden worden gebruikt. Een aanwezig `UserLibrary_XX.h` wordt vóór `Library_XX.h` geladen. Een aanwezig `UserExample_XX.h` wordt via `src/Configuratie/Examples.h` vóór `Examples_XX.h` geladen.

## DEBUG en TRACE

`DEBUG` en `TRACE` zijn standaard uitgeschakeld. `UserConfig.h` bepaalt of ze actief zijn. `TRACE` schakelt automatisch ook `DEBUG` in.

Wanneer `DEBUG` actief is, voegt de library automatisch `SCREEN_TYPE_SERIAL` toe aan de effectieve `SCREEN_OUTPUT`. De standaard seriële `Screen.Print()`-uitvoer volgt daarbij de bestaande `DEBUG`-werking.

## SCREEN_OUTPUT_CONFIG en SCREEN_OUTPUT

`SCREEN_OUTPUT_CONFIG` is de instelling die de gebruiker vastlegt. `SCREEN_OUTPUT` is de effectieve waarde die de Screen-laag daarvan afleidt.

| Waarde | Uitvoer |
|---:|---|
| 0 | geen uitvoer |
| 1 | Serial |
| 2 | CharacterScreen |
| 3 | Serial + CharacterScreen |
| 4 | PixelScreen |
| 5 | Serial + PixelScreen |
| 6 | CharacterScreen + PixelScreen |
| 7 | Serial + CharacterScreen + PixelScreen |

Meerdere typen worden gecombineerd met `|`, bijvoorbeeld:

```cpp
#define SCREEN_OUTPUT_CONFIG (SCREEN_TYPE_CHARACTER | SCREEN_TYPE_PIXELS)
```

De officiële veilige standaard is:

```cpp
#define SCREEN_OUTPUT_CONFIG SCREEN_TYPE_NONE
```

Kies in `UserConfig.h` bewust de gewenste uitvoertypes. Wat niet in `SCREEN_OUTPUT_CONFIG` geselecteerd wordt, wordt niet gecompileerd. Wanneer `DEBUG` actief is, wordt Serial aanvullend in `SCREEN_OUTPUT` opgenomen.

Voor SerialScreen gelden daarnaast:

| Define | Betekenis |
|---|---|
| `SERIAL_BAUDRATE` | Baudrate voor de seriële uitvoer; standaard `115200UL`. |
| `GA_SERIAL` | Seriële projectabstractie. Zonder redirect: `Serial0` bij `BOARD_ESP32S3_ARDI32` en `BOARD_ESP32S3_DEV`, anders `Serial`. Met `REDIRECT_SERIAL_TO_MICROSD`: `RedirectSerial`. |
| `REDIRECT_SERIAL` | `REDIRECT_SERIAL_NONE` betekent geen redirect. `REDIRECT_SERIAL_TO_MICROSD` leidt `GA_SERIAL` om naar microSD via Recording. |
| `REDIRECT_SERIAL_CONNECT_TIMEOUT_MS` | Schakelaar zonder waarde, verplicht bij `REDIRECT_SERIAL_TO_MICROSD` (anders `#error`): wacht maximaal `SERIAL_CONNECT_TIMEOUT_MS` op Serial in plaats van eindeloos. |
| `REDIRECT_SERIAL_FILE` | Bestandsnaam voor de Serial-redirect; standaard `"serial.log"`. |
| `SERIAL_CONNECT_TIMEOUT_MS` | Maximale wachttijd bij de eerste normale SerialScreen-verbinding; standaard `2000UL`. Na timeout wordt Serial voor die sessie als niet beschikbaar beschouwd en wordt `CRITICAL: SS001` op beschikbare andere schermen/callbacks gemeld. |

## Characterscherm

| Define | Betekenis |
|---|---|
| `I2C_ADDRESS_CHARACTER_SCREEN` | I2C-adres van het characterscherm. |
| `ACTIEF_CHARACTER_SCREEN` | Concreet schermtype: `SCREEN_LCD1602`, `SCREEN_LCD1604`, `SCREEN_LCD2002`, `SCREEN_LCD2004` of `SCREEN_LCD4002`. |
| `GENERAL_MELDING_CRITICAL_LEESTIJD_MS` | Leestijd van een CRITICAL-melding bij de opstart; standaard `30000UL`. Vervangt `FATAL_LEESTIJD_MS`. |
| `GENERAL_MELDING_FATAL_ABORT_PANIC_LEESTIJD_MS` | Leestijd van een FATAL-, ABORT- of PANIC-melding bij de opstart; standaard `30000UL`. Vervangt `FATAL_LEESTIJD_MS`. |
Runtime-meldingen (GB400 tot GB410) gaan alleen naar Serial en hebben geen leestijd; de vroegere `RUNTIME_MELDING_..._LEESTIJD_MS`-defines bestaan niet meer.

## PixelScreen

| Define | Betekenis |
|---|---|
| `ACTIEF_PIXEL_SCREEN` | Concrete resolutie: `SCREEN_128X32`, `SCREEN_128X64`, `SCREEN_128X160`, `SCREEN_240X240`, `SCREEN_240X320`, `SCREEN_320X480` of `SCREEN_480X320`. |
| `ACTIEF_PIXEL_SCREEN_CONTROLLER` | Schermchip van het pixelscherm: `SCREEN_ST7789` (standaard) of `SCREEN_ST7735S` (1,8″-scherm, alleen met `SCREEN_128X160`). Beide werken op dezelfde pinnen (CS, DC, RST en hardware-SPI). |
| `PIXEL_SCREEN_CS` | Chip-selectpin. |
| `PIXEL_SCREEN_DC` | Data/commandpin. |
| `PIXEL_SCREEN_RST` | Resetpin; standaard: `ARDUINO_UNO_SHIELD_PIN_D7`. |
| `PIXEL_SCREEN_ROTATION` | Rotatie 0, 1, 2 of 3. |
| `PIXEL_SCREEN_TEXT_SIZE` | Tekstgrootte voor het ingebouwde vaste Adafruit_GFX-font. |
| `PIXEL_SCREEN_MARGIN` | Minimale vrije ruimte in pixels tussen het tekstgrid en iedere schermrand. |
| `PIXEL_SCREEN_CHARACTER_SPACING` | Extra witruimte in pixels tussen opeenvolgende tekens. |
| `PIXEL_SCREEN_LINE_SPACING` | Extra witruimte in pixels tussen opeenvolgende tekstregels. |
| `PIXEL_SCREEN_TEXT_COLOR` | 16-bits tekstkleur. |
| `PIXEL_SCREEN_BACKGROUND_COLOR` | 16-bits achtergrondkleur. |

Voor een ST7789 op Arduino UNO gebruikt hardware-SPI de officiële functies `MOSI` en `SCK`; op de Uno-shieldheader zijn dit respectievelijk de D11- en D13-posities. Wanneer `SCREEN_TYPE_PIXELS` niet geselecteerd is, is Adafruit_GFX niet nodig en wordt PixelScreen-code niet gecompileerd.

De standaard PixelScreen-laag berekent de bruikbare breedte en hoogte na aftrek van tweemaal `PIXEL_SCREEN_MARGIN`. Het aantal kolommen en regels wordt daarna bepaald met de vaste Adafruit_GFX-karakterafmetingen, `PIXEL_SCREEN_TEXT_SIZE`, `PIXEL_SCREEN_CHARACTER_SPACING` en `PIXEL_SCREEN_LINE_SPACING`. Het resulterende grid wordt binnen de bruikbare ruimte gecentreerd.

De huidige Screen-code gebruikt lifecyclegebonden codes in de reeksen `CS001/101/201/301/401`, `PS001/101/201/301..305/401` en `SS001/101/201/301/302`. Zie [Screen-foutcodes](../Systeem/SCREEN_FOUTCODES.md).

## Data

De vaste Data-keuzewaarden zijn vóór `UserConfig.h` beschikbaar:

```cpp
#define DATA_TYPE_NONE           0x0001
#define DATA_TYPE_DIRECT         0x0002
#define DATA_TYPE_BLUETOOTH_UART 0x0004
#define DATA_TYPE_EEPROM_NATIVE  0x0008
#define DATA_TYPE_EEPROM_I2C     0x0010
#define DATA_TYPE_EEPROM_SPI     0x0020   // nog niet ondersteund in v2.0.0
// 0x0040 vrij: FLASH via I2C
#define DATA_TYPE_FLASH_SPI      0x0080
#define DATA_TYPE_FRAM_I2C       0x0100
#define DATA_TYPE_FRAM_SPI       0x0200   // nog niet ondersteund in v2.0.0
// 0x0400 vrij: microSD via I2C
#define DATA_TYPE_MICROSD_SPI    0x0800
// 0x1000 vrij: RADIO native
// 0x2000 vrij: RADIO via I2C
#define DATA_TYPE_RADIO_SPI      0x4000
```

`DATA_LAYER_CONFIG` bepaalt welke Data-types in deze build aanwezig zijn. Meerdere types worden gecombineerd met `|`. De standaardwaarde is `DATA_TYPE_NONE`. `DATA_TYPE_EEPROM_SPI` en `DATA_TYPE_FRAM_SPI` geven een `#error` zolang ze niet ondersteund zijn.

Voor EEPROM NATIVE geldt:

| Instelling | Betekenis |
|---|---|
| `DATA_LAYER_EEPROM_NATIVE_SIZE` | Bytes voor Data in de native EEPROM van het board, standaard `0`. Verplicht groter dan `0` bij `DATA_TYPE_EEPROM_NATIVE`, anders `#error`. |
| `HX1838_EEPROM_NATIVE_SIZE` | Niet door de gebruiker ingesteld. Het blok vooraan dat HX1838 gebruikt: `3 + 21` = 24 bytes wanneer `HX1838_BRON_CODES_EEPROM_ALTIJD` actief is, anders `0`. Data begint na dit blok. |

Op ESP32 en RP2040 roepen Input en Data `EEPROM.begin()` aan met de som van beide. Op de UNO Q bestaat EEPROM NATIVE niet.

Voor EEPROM I2C geldt:

| Define | Betekenis |
|---|---|
| `DATA_LAYER_EEPROM_I2C_AANTAL` | Aantal EEPROM-instanties. Wanneer niet expliciet ingesteld: 1 als `DATA_TYPE_EEPROM_I2C` actief is, anders 0. |
| `DATA_LAYER_EEPROM_I2C_1_I2C_ADDRESS` | I2C-adres van EEPROM #1, standaard `0x50`. |
| `DATA_LAYER_EEPROM_I2C_2_I2C_ADDRESS` | I2C-adres van EEPROM #2, standaard `0x51`. |

De huidige EEPROM-implementatie gebruikt uitsluitend I2C. SDA en SCL komen uit de bestaande boardconfiguratie.

Voor FLASH geldt:

| Instelling | Betekenis |
|---|---|
| `DATA_LAYER_FLASH_SPI_AANTAL` | Aantal FLASH-instanties. Wanneer niet expliciet ingesteld: 1 als `DATA_TYPE_FLASH_SPI` actief is, anders 0. |
| `DATA_LAYER_FLASH_SPI_1_CS_PIN` | Exclusieve CS-pin van FLASH #1, standaard `HardwareResourcePin::NONE`. |
| `DATA_LAYER_FLASH_SPI_2_CS_PIN` | Exclusieve CS-pin van FLASH #2, standaard `HardwareResourcePin::NONE`. |
| `DATA_LAYER_FLASH_SPI_1_BUFFER_SIZE` / `_2_` | Schrijfbuffer in RAM: `0` (standaard, geen buffer), of minstens `sizeof(int)` (`4` op de ondersteunde 32-bit boards) t/m `256` bytes. Zie `DATA.md`. |

FLASH gebruikt uitsluitend SPI via `Adafruit SPIFlash` (`Adafruit_SPIFlashBase`, zonder cache) met het eigen transport `TransportFLASHviaSPI`. SCK, MISO en MOSI komen uit de bestaande boardconfiguratie.

Voor FRAM geldt:

| Define | Betekenis |
|---|---|
| `DATA_LAYER_FRAM_I2C_AANTAL` | Aantal FRAM-instanties. Wanneer niet expliciet ingesteld: 1 als `DATA_TYPE_FRAM_I2C` actief is, anders 0. |
| `DATA_LAYER_FRAM_I2C_1_I2C_ADDRESS` | I2C-adres van FRAM #1. De fallback in `SystemConfig.h` is `I2C_ADDRESS_NONE`; voor de MB85RC256V wordt in de test `0x50` gebruikt. |
| `DATA_LAYER_FRAM_I2C_2_I2C_ADDRESS` | I2C-adres van FRAM #2. De fallback in `SystemConfig.h` is `I2C_ADDRESS_NONE`. |

De huidige FRAM-implementatie gebruikt uitsluitend I2C via Rob Tillaart `FRAM_I2C` en class `FRAM`. SDA en SCL komen uit de bestaande boardconfiguratie.

Voor microSD geldt:

| Define | Betekenis |
|---|---|
| `DATA_LAYER_MICROSD_SPI_AANTAL` | Aantal microSD-instanties. Wanneer niet expliciet ingesteld: 1 als `DATA_TYPE_MICROSD_SPI` actief is, anders 0. |
| `DATA_LAYER_MICROSD_SPI_1_CS_PIN` | Exclusieve CS-pin van microSD #1, standaard `HardwareResourcePin::NONE`. |
| `DATA_LAYER_MICROSD_SPI_2_CS_PIN` | Exclusieve CS-pin van microSD #2, standaard `HardwareResourcePin::NONE`. |

De huidige microSD-implementatie gebruikt uitsluitend SPI via `SdFat` (`SdFat32`, de "SdFat - Adafruit Fork"). SCK, MISO en MOSI komen uit de bestaande boardconfiguratie.

Voor CS via een Extender (zie `DATA.md`):

| Instelling | Betekenis |
|---|---|
| `DATA_LAYER_FLASH_SPI_<NR>_CS_EXTENDER`, `DATA_LAYER_MICROSD_SPI_<NR>_CS_EXTENDER` | Component van de Extender met CS, bv. `GedeeldeBusComponent::DIGITAL_PINS_PCF8574`. Niet ingesteld = CS op het board. |
| `..._CS_EXTENDER_I2C_ADDRESS` | I2C-adres van die Extender; verplicht samen met de vorige. |
| `GEDEELDE_BUS_MIXED_PINS` | `0` standaard; wordt automatisch `1` zodra een `_CS_EXTENDER` ingesteld is. |

Voor FsrRfp zijn daarnaast beschikbaar:

| Define | Betekenis |
|---|---|
| `FSR_RFP_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1` | `0` = alleen de laatst gemeten waarde per channel; groter dan `0` = RAM-QueueOrStack voor FsrRfp, los van DIRECT (per channel aan te passen met `FSR_RFP_CHANNEL_1..4_DATA_LAYER_QUEUE_OR_STACK_SIZE_SET_1`). |

## Sensoren

| Define | Betekenis |
|---|---|
| `FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1` | Aantal fysiek aangesloten FsrRfp-sensoren: uitsluitend `2` of `4`; een andere waarde veroorzaakt een compilerfout. |
| `FSR_RFP_ADC_PIN_SENSOR_1_SET_1` .. `FSR_RFP_ADC_PIN_SENSOR_4_SET_1` | Standaardkanalen van de vier FsrRfp-sensoren op de ADC-Extender. Bij ADS1115: `static_cast<uint8_t>(ExtenderADS1115::ExtenderPins::EP_AIN0)` tot `EP_AIN3`. Alleen gedefinieerd wanneer `EXTENDER_ADS1115_AANTAL > 0`. |
| `WACHT_LOSLATEN_DELAY_MS` | Pauze in de wachtlus van `WachtTotAlleSensorsLosgelatenVoorTest()`, zodat de I2C-bus naar de ADC-Extender niet onafgebroken bevraagd wordt; standaard `5`. |

FsrRfp meet via de analoge GedeeldeBus-functies van zijn ADC-parent. De `.ino` maakt de ADC-Extender aan en geeft hem als parent door; per FsrRfp-instantie kunnen vier eigen kanalen worden opgegeven. De actuele voorbeelden gebruiken ADS1115, ADS1158, ADS7828 en ADS7953. De standaardkanalen en de verkorte constructor zonder expliciete kanalen worden alleen onder `EXTENDER_ADS1115_AANTAL > 0` aangeboden; voor andere ADC-Extenders worden de kanalen expliciet meegegeven. Bij ADS1115 wordt `I2C_ADDRESS_EXTENDER_ADS1115_1` gebruikt (standaard `0x48`).

## BOARD_VERSION en ADC-resolutie

`BOARD_VERSION` vervangt `UNO_VERSION`. De vaste keuzewaarden zijn vóór `UserConfig.h` beschikbaar:

```cpp
#define BOARD_UNO_R4_MINIMA                1
#define BOARD_UNO_R4_WIFI                  2
#define BOARD_UNO_Q                        7
#define BOARD_ESP32_D1_UNO_R32             5
#define BOARD_ESP32S3_ARDI32               3
#define BOARD_ESP32S3_DEV                  8
#define BOARD_RP2040_CYTRON_MAKER_UNO      4
#define BOARD_STM32F4_NUCLEO64_F401RE      6
```

De gebruiker kiest bijvoorbeeld:

```cpp
#define BOARD_VERSION BOARD_UNO_R4_MINIMA
```

`ADC_BITS` is standaard `15` (ADS1115 single-ended: 0-32767 bruikbaar bereik) en `DELAY_US` standaard `0`: de ADS1115 wacht zelf op de conversie, er komt geen extra wachttijd tussen samples. Beide blijven via `UserConfig.h` aanpasbaar.

`ADC_MAX` en `ADC(x)` worden door `SystemConfig.h` uit `ADC_BITS` afgeleid. `ADC(x)` ondersteunt 10, 12, 14 en 15 bits.

### STM32F4 Nucleo-F401RE: Arduino Uno-shieldheader

Voor `BOARD_STM32F4_NUCLEO64_F401RE` bevat `SystemConfig.h` een actieve mapping voor D0-D13, A0-A5, SDA/SCL en de SPI-functienamen SS/MOSI/MISO/SCK. De standaardwaarden gebruiken de Arduino/STM32duino-namen `D0` t.e.m. `D13`, `A0` t.e.m. `A5`, `SDA`, `SCL`, `SS`, `MOSI`, `MISO` en `SCK`. Iedere `ARDUINO_UNO_SHIELD_PIN_...`-definitie heeft een eigen `#ifndef`, zodat een afwijkende mapping per pin in `UserConfig.h` kan worden opgegeven zonder het volledige boardblok te vervangen.

## DEBUG-macro's

```cpp
GA_DEBUG_PRINT(x)
GA_DEBUG_PRINTLN(x)
GA_DEBUG_PRINTLN2(x, f)
```

Deze macro's verwijzen naar `Serial` wanneer `DEBUG` actief is. De Screen-laag voegt in dat geval automatisch `SCREEN_TYPE_SERIAL` aan de effectieve `SCREEN_OUTPUT` toe.


### WeMos D1 R32 (ESP32-WROOM-32U): officiële Espressif-pinmapping

Gebruik in Arduino IDE:

- Boards Manager package: `esp32 by Espressif Systems`
- Board: `WeMos D1 R32`
- FQBN: `esp32:esp32:d1_uno32`
- automatische boardmacro: `ARDUINO_D1_UNO32`

De specifieke Espressif-boardvariant `d1_uno32` levert zelf de vertaling van de Arduino-headernamen naar de echte ESP32-GPIO's:

| Arduino-header | ESP32 GPIO |
|---|---:|
| D0 / RX | 3 |
| D1 / TX | 1 |
| D2 | 26 |
| D3 | 25 |
| D4 | 17 |
| D5 | 16 |
| D6 | 27 |
| D7 | 14 |
| D8 | 12 |
| D9 | 13 |
| D10 / SS | 5 |
| D11 / MOSI | 23 |
| D12 / MISO | 19 |
| D13 / SCK | 18 |

De analoge header is:

| Arduino-header | ESP32 GPIO | ADC-kanaal |
|---|---:|---|
| A0 | 2 | ADC2_CH2 |
| A1 | 4 | ADC2_CH0 |
| A2 | 35 | ADC1_CH7 |
| A3 | 34 | ADC1_CH6 |
| A4 | 36 | ADC1_CH0 |
| A5 | 39 | ADC1_CH3 |

Op dit board zijn `A4` en `A5` niet dezelfde pinnen als de I2C-functies. De specifieke Espressif-variant definieert `SDA` als GPIO21 en `SCL` als GPIO22. GPIO34, GPIO35, GPIO36 en GPIO39 zijn input-only en hebben geen interne pull-up/pull-down. De ESP32-GPIO's werken op 3,3 V-logica.

`WeMos D1 R32` en `DOIT ESPduino32` zijn afzonderlijke boarddefinities in de Espressif Arduino-core en worden in deze documentatie niet als synoniemen behandeld.

Bron voor de board- en pinmapping: de officiële `boards.txt` en `variants/d1_uno32/pins_arduino.h` van `arduino-esp32` door Espressif Systems.

### BOARD_ESP32_D1_UNO_R32

`BOARD_ESP32_D1_UNO_R32` is het configuratieprofiel voor Arduino Uno R3-vormfactor ESP32-borden. De compilatiematrix gebruikt boardprofiel `WeMos D1 R32` met FQBN `esp32:esp32:d1_uno32`. Dit profiel geldt voor WeMos D1 R32 (ESP32-WROOM-32U) en TTGO D1 R32 (ESP32-WROOM-32U). In de dependencycontrole worden beide gezamenlijk aangeduid als `ESP32-WROOM-32U` en gebruiken ze FQBN `esp32:esp32:d1_uno32`. WeMos D1 R32 (ESP32-WROOM-32U) en TTGO D1 R32 (ESP32-WROOM-32U) zijn geïmplementeerd en getest; andere compatibele varianten blijven afzonderlijk te valideren.


## Officiële Arduino-pincodes en gebruikersafwijkingen

`SystemConfig.h` gebruikt `ARDUINO_UNO_SHIELD_PIN_D0` tot en met `ARDUINO_UNO_SHIELD_PIN_D13` als bordonafhankelijke namen voor de fysieke D0-D13-posities van de Arduino Uno-shieldheader. Voor Uno R4 verwijzen deze standaard naar de D0–D13-aanduidingen van de boardcore. Voor `BOARD_ESP32_D1_UNO_R32` verwijzen ze naar de overeenkomstige `D0` tot en met `D13`-namen van de geselecteerde compatibele boardcore. `PIXEL_SCREEN_DC` en `PIXEL_SCREEN_RST` gebruiken eveneens de shieldnamen; de standaard `PIXEL_SCREEN_RST` is D7. De standaard `HX1838_ONTVANGER_PIN` is D8. `PIXEL_SCREEN_CS` blijft `SS`, omdat dit de officiële SPI-functienaam is. Een afwijkende boardcoremapping kan in `UserConfig.h` per shieldpin worden overschreven.


## GedeeldeBus en Extenders (v2.0.0)

De code in `SystemConfig.h` bevat voor v2.0.0 ook de configuratie van GedeeldeBus-componenten.

In de GedeeldeBus-API gebruiken `HardwareResourceType`-waarden de prefix `RT_`. Echte native `HardwareResourcePin`-waarden gebruiken `NP_`; `HardwareResourcePin::CUSTOM` en `HardwareResourcePin::NONE` blijven als speciale niet-pinwaarden ongewijzigd. De vier groepswaarden van `GedeeldeBusComponent` heten `GC_INPUT`, `GC_SCREEN`, `GC_EXTENDER` en `GC_SENSOR`.

### BOARD_ID

```cpp
#ifndef BOARD_ID
  #define BOARD_ID 1
#endif
```

`BOARD_ID` is een compile-time identificatie en staat los van `BOARD_VERSION`.

### Extenderaantallen

Voor iedere concrete Extender bestaat een `EXTENDER_<NAAM>_AANTAL`. De standaardwaarde is 0, behalve voor `EXTENDER_ADS1115_AANTAL` (standaard 1, zie hieronder). De commentaar in de code markeert 0 of 1 als de standaardroute en `>= 2` als experimenteel.

Een Extender met `EXTENDER_<NAAM>_AANTAL == 0` wordt niet mee gecompileerd. Eén gedeelde codebasis vormt een uitzondering wanneer ze elders effectief nodig is: `ExtenderPCF8574` wanneer `INPUT_KANAAL_CONFIG` `INPUT_TYPE_PCF8574` bevat. `EXTENDER_ADS1115_AANTAL` staat standaard op `1`, omdat FsrRfp via de ADS1115 meet. Zo blijven niet gebruikte Extenders buiten de build.

De huidige aantalmacro's zijn:

```text
EXTENDER_ADS1115_AANTAL
EXTENDER_ADS1158_AANTAL
EXTENDER_ADS7828_AANTAL
EXTENDER_ADS7953_AANTAL
EXTENDER_CD74HC4067_AANTAL
EXTENDER_DS2482_800_AANTAL
EXTENDER_MAX14830_I2C_AANTAL
EXTENDER_MAX14830_SPI_AANTAL
EXTENDER_MCP23017_AANTAL
EXTENDER_PCF8574_AANTAL
EXTENDER_PCF8575_AANTAL
EXTENDER_SC16IS752_I2C_AANTAL
EXTENDER_SC16IS752_SPI_AANTAL
EXTENDER_TCA9548A_AANTAL
```

Afhankelijk van het type worden per instantie I2C-adressen, CS-pinnen en/of controlpinnen gedefinieerd. De concrete defaults en validaties staan in `SystemConfig.h`; deze pagina duplicereert die waarden niet wanneer ze component-specifiek zijn.

### ExtenderPins

`ExtenderPins` zelf worden niet in `SystemConfig.h` gedefinieerd. De geldige resources staan in de concrete `Extender*.h` en gebruiken overal `EP_<pinnaam>`. Zie [GedeeldeBus](../Systeem/GEDEELDEBUS.md).

### ADC en FsrRfp

FsrRfp kiest de ADC via de parent die de `.ino` meegeeft en gebruikt `StartExtenderReadAnalog()`, `ExtenderReadAnalogReady()` en `GetExtenderReadAnalogValue()` van die parent. De ADC-Extender wordt afzonderlijk geactiveerd via zijn `EXTENDER_<NAAM>_AANTAL`. De ingestelde standaardkanalen heten `FSR_RFP_ADC_PIN_SENSOR_1_SET_1` tot en met `FSR_RFP_ADC_PIN_SENSOR_4_SET_1` en zijn gekoppeld aan de verkorte ADS1115-constructor; andere parent-ADC-kanalen worden expliciet aan de constructor meegegeven.


### Runtime-herstel

| Define | Betekenis |
|---|---|
| `RUNTIME_WARNING_OPEENVOLGENDE_FOUTEN_NA_AANTAL` (en `ALERT`, `FAULT`, `CRITICAL`, `FATAL`) | Na zoveel opeenvolgende fouten bereikt een component dat foutniveau; 1 tot 255; standaard 1, 3, 5, 10, 20. |
| `RUNTIME_WARNING_SINDS_EERSTE_FOUT_NA_MS` (en `ALERT`, `FAULT`, `CRITICAL`, `FATAL`) | Na zoveel ms sinds de eerste fout (OF met het aantal); 0 = niet op tijd; standaard 0, 100, 500, 2000, 10000. |
| `RUNTIME_HOOGST_TOEGELATEN_FOUTNIVEAU` | Hoger kan een storing niet stijgen; `ScreenData::TYPE_WARNING` tot `ScreenData::TYPE_FATAL`; standaard `ScreenData::TYPE_FATAL`. |
| `RUNTIME_COMPONENT_UITSCHAKELEN_VANAF_FOUTNIVEAU` | Vanaf dit foutniveau: uitschakelen en herstelpogingen met pauze; standaard `ScreenData::TYPE_CRITICAL`. |
| `RUNTIME_PAUZE_TUSSEN_HERSTELPOGINGEN_MS` | Wachttijd tussen twee herstelpogingen; standaard `100UL`. |
| `I2C_TIMEOUT_PER_TRANSACTIE_US` | Maximale duur van één I2C-transactie (UNO R4); standaard `25000UL`. |
| `EXTENDER_<TYPE>_RUNTIME_DREMPELS_FOUTNIVEAU`, `EXTENDER_<TYPE>_<N>_RUNTIME_DREMPELS_FOUTNIVEAU`, `<SENSOR>_RUNTIME_DREMPELS_FOUTNIVEAU`, `<SENSOR>_CHANNEL_<N>_RUNTIME_DREMPELS_FOUTNIVEAU` | Overrides; bestaan alleen als je ze zet. Waarde: `{ {5 aantallen}, {5 tijden in ms}, hoogst toegelaten foutniveau, uitschakelen vanaf foutniveau }`. Zie [GedeeldeBus](../Systeem/GEDEELDEBUS.md). |

## Data QueueOrStack

De oude instellingen `DATA_LAYER_<TYPE>_<NR>_QUEUE_OR_STACK_SIZE` per Data-instantie zijn verwijderd; de QueueOrStack bestaat alleen per sensor-channel. `DATA_QUEUE_OR_STACK_ACTIEF` wordt automatisch door `SystemConfig.h` afgeleid en wordt niet door de gebruiker ingesteld.
## Sturingen × Extenders

De compileervoorwaarde `GEDEELDE_BUS_EXTENDER_GPIO_ACTIEF` wordt nu ook ingeschakeld wanneer `STURING_A4988_AANTAL > 0` en minstens één van PCF8574, PCF8575, MCP23017 of MCP23S17 actief is. Daardoor kan A4988 de bestaande GedeeldeBus-GPIO-interface gebruiken. Dit verandert de standaardwaarde van `STURING_A4988_AANTAL` niet.

Voor L293D en L298N met `IN1`/`IN2` via een GPIO-Extender en `EN` via PCA9685 is `GEDEELDE_BUS_MIXED_PINS=1` vereist. De bijbehorende testsketches vereisen ook `EXTENDER_PCA9685_AANTAL >= 1` en de gekozen GPIO-Extenderconfiguratie. De actieve configuratiebestanden blijven `Config*.h`, geen `_template.h`.

De concrete compilerdefinities van deze twintig nieuwe tests staan in het bestaande `extras/TestLibrarySturingen-v2.0.0.cmd`.

De afgeleide voorwaarde `GEDEELDE_BUS_EXTENDER_GPIO_ACTIEF` neemt ook L293D en L298N mee wanneer een digitale GPIO-Extender ingeschakeld is. Dat is noodzakelijk voor de nieuwe tweepins digitale aansturing zonder MIXED. Gemengde aansturing met afzonderlijk EN op PCA9685 blijft afhankelijk van `GEDEELDE_BUS_MIXED_PINS=1`.

### Standaardwaarde, eigen override en gecompileerde configuratie

- **Standaardwaarde:** wat `SystemConfig.h` gebruikt als niets anders de waarde zet. Voorbeeld: `EXTENDER_ADS1115_AANTAL` is daar 1.
- **Eigen override:** wat in `UserConfig.h` of in een `Config<NAAM>.h` staat. Voorbeeld: het meegeleverde `ConfigADS1115.h` zet `EXTENDER_ADS1115_AANTAL` op 0.
- **Gecompileerde configuratie:** de waarde die echt meecompileert. Dat is de override als die bestaat, anders de standaardwaarde.
- De testscripts compileren met `GROEIACADEMIE_IGNORE_USER_CONFIG`, dus met de waarden uit de `_template`-bestanden en de standaardwaarden, niet met je eigen configuratie.
