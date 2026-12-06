# GroeiAcademie FrameWork

**Exacte lokale correcties in externe libraries:** zie [`COMPILE_ISSUES.md`](COMPILE_ISSUES.md).

> Waar subjectieve ervaringen en objectief meetbare vaardigheden elkaar ontmoeten.

![GROEI ACADEMIE FrameWork - v2.0.0](docs/Systeem/Screenshots/GROEI%20ACADEMIE%20FrameWork%20-%20v2.0.0.jpg)

*Eén library, de ondersteunde Arduino Uno R3-vormfactorborden, en alle schermen, keypads, afstandsbedieningen, Extenders en sensoren die v2.0.0 ondersteunt.*

![GroeiAcademie FrameWork v2.0.0 - Sensoren (43)](docs/Systeem/Screenshots/GroeiAcademie%20FrameWork%20v2.0.0%20-%20Sensoren%20%2843%29.png)

Het GroeiAcademie FrameWork is een modulaire Arduino-library voor het meten, oefenen en onderzoeken van menselijke vaardigheden. Beta v2.0.0 bouwt de gedeelde basis rond **GedeeldeBus**, **Screen**, **Input**, **Extenders**, **Sensoren** en de toepassing **Stimulus**.

> **Meten is Weten, in plaats van Denken te Weten.**

## Help mee: test v2.0.0-beta.1

De eerste publieke beta van v2.0.0 is uit: [v2.0.0-beta.1](https://github.com/GroeiAcademie/GroeiAcademie/releases/tag/v2.0.0-beta.1). De architectuur staat, en de automatische controles zijn geslaagd: compilaties en Cppcheck op 8 boards. Nu volgt het belangrijkste werk: testen op echte hardware.

Het testregister [`extras/GA_v2.0.0_RC1_SOFTWARE_HARDWARE_EN_STRESS_TESTING.html`](extras/GA_v2.0.0_RC1_SOFTWARE_HARDWARE_EN_STRESS_TESTING.html) bevat 478 testen in 12 rubrieken, van GedeeldeBus en I²C tot Sensoren, Sturingen en een stresstest. Je hebt geen volledige opstelling nodig: kies één rubriek of één sensor die je hebt, voer de testen uit en stuur je ingevuld register terug.

- Testers en bijdragers: zie [`CONTRIBUTING.md`](CONTRIBUTING.md).
- Sponsors en donaties, bijvoorbeeld boards, sensoren en meetapparatuur: zie [`SPONSORS.md`](SPONSORS.md).

## Waarom we beta v2.0.0 bouwen

Versie 1.x heeft bewezen dat het GroeiAcademie FrameWork op meerdere Arduino Uno R3-vormfactorborden kan werken met Stimulus, Screen en Input. Tegelijk werd duidelijk dat de oorspronkelijke structuur te klein werd voor de volgende stap: meerdere hardwarebronnen, extenders en sensoren moeten naast elkaar kunnen bestaan zonder dat ieder subsysteem zelf pinnen, bussen, adressen en initialisatie beheert.

Daarom is **v2.0.0 een architecturale herbouw**. GedeeldeBus wordt de neutrale laag die hardware-resources registreert, controleert en volgens één lifecycle inplugt en activeert. Screen, Input, Extenders, Sensoren en toepassingsgebieden blijven zelfstandige, los te testen onderdelen; concrete hardwarekennis blijft zoveel mogelijk bij de component die eigenaar is van die hardware.

De beta-fase is bedoeld om deze nieuwe basis eerst grondig te valideren vóór v2.0.0 stabiel wordt verklaard. De nadruk ligt nu op:

- één lifecycle voor GedeeldeBus-componenten: `aanmelden()` → `controleren()` → `inpluggen()` → `activeren()`;
- centrale controle op Native resources, I2C-adressen en resources van Extenders;
- dezelfde architectuur voor `Screen`, `Input`, Extenders en Sensoren;
- expliciete `ExtenderPins` met de naamgeving `EP_<pinnaam>`;
- `Diagnose()` is als DEBUG-only virtuele hook voorbereid; concrete elektronische diagnoses moeten nog per component worden gebouwd;
- eerst architectuur- en conflicttesten, daarna elektronische functietesten en tenslotte praktijktesten met echte sensoren en randapparatuur.

**Beta v2.0.0 bevat ten opzichte van v1.1.2 een herwerkte GedeeldeBus-architectuur met concrete Extenders, Sensoren, Sturingen en Data. De actuele werking staat in de componenthandleidingen; de definitieve releaseverschillen staan in `CHANGELOG.md`.**

## Waar het FrameWork naartoe groeit

Het GroeiAcademie FrameWork vormt één uitbreidbaar framework waarin software, elektronica, hardware, sensormetingen, biofeedback, onderzoek, onderwijs en toepassingen binnen Neuro-Linguïstisch Programmeren samenkomen.

Dit project heeft als doel om fysiologische en gedragsmatige reacties zo betrouwbaar mogelijk te meten, te kalibreren, te combineren en begrijpelijk terug te koppelen. Daarbij staat de individuele gebruiker centraal. Het systeem vertrekt niet uitsluitend van gemiddelden, maar leert hoe één persoon reageert, herstelt en evolueert.

Het project wordt vanaf v1.0.0 publiek ontwikkeld als open-sourceproject. Bijdragen uit code, documentatie, vertaling, elektronica, hardware, testen, onderzoek, meetprotocollen en communitywerk zijn welkom. De maintainers bewaken de architectuur, kwaliteit, licentie, onafhankelijkheid en samenhang van het project.

## Functionele ROADMAP

1. **Aanraking, capacitieve bediening en gebruikersinput**
2. **Aanwezigheid, afstand en locatie**
3. **Ademhaling**
4. **Baseline bepalen**
5. **Betrouwbaarheid van metingen bepalen**
6. **Beweging, houding en lichaamsbeweging**
7. **Bio-elektrische en biopotentiële signalen**
8. **Druk, kracht en aanraking**
9. **Effect van interventies objectiveren**
10. **Emoties kalibreren**
11. **Evolutie over langere termijn volgen**
12. **Gepersonaliseerde biofeedback**
13. **Hartslag, HRV en hartcoherentie**
14. **Herinnering, beleving en emotionele respons**
15. **Herstelvermogen meten**
16. **Huidgeleiding en autonome activatie**
17. **Huidtemperatuur en omgevingsmetingen**
18. **Individuele fysiologische profielen opbouwen**
19. **Omgevingsfactoren**
20. **Rapportering en vergelijking**
21. **Sensorfusie**
22. **Stem en ademgeluid**
23. **Stressrespons meten**
24. **Visuele observatie en pupilgedrag**

De volledige functionele ROADMAP staat in [de roadmap](docs/ROADMAP.md).


## Prototype Stimulus

![GROEI ACADEMIE FrameWork - Prototype Stimulus](docs/Systeem/Screenshots/GROEI%20ACADEMIE%20FrameWork%20-%20Protottype.jpg)

Op deze foto zie je het eerdere prototype op **breadboard van het Stimulus v1.1.2-shield**, de voorganger van het huidige Stimulus Shield v2.0.0.

## Stimulus Shield v2.0.0

![Stimulus Shield v2.0.0](docs/Uitbreidingskaarten/Stimulus%20Shield%20v2.0.0/Schematic_Stimulus-Shield-%28GroeiAcademie-FrameWork%29-v2.0.0_2026-10-22.png)

Op deze afbeelding zie je het **elektronische schema** van het Stimulus Shield v2.0.0. Het brengt de aansluitingen voor de Stimulus-toepassing samen op één uitbreidingskaart: vier FSR402/RFP602-sensoren via een ADS1115, keypad via een PCF8574, HX1838 IR Receiver, CharacterScreen via I2C en PixelScreen via SPI.

## Ondersteunde boards

![GROEI ACADEMIE FrameWork - Boards](docs/Systeem/Screenshots/GROEI%20ACADEMIE%20FrameWork%20-%20Board.JPG)

Op deze foto zie je een aantal gebruikte **Arduino Uno R3-vormfactorborden**. Voor de actuele test- en ondersteuningsstatus per board, zie [Hardwareondersteuning](docs/HARDWARE_SUPPORT.md).

## Inputkanalen

![GROEI ACADEMIE FrameWork - Input](docs/Systeem/Screenshots/GROEI%20ACADEMIE%20FrameWork%20-%20Input.JPG)

Op deze foto zie je de reeds geteste drukknoppen, membranen en afstandsbedieningen. Via het **User Defined Matrix-mechanisme** kunnen we wellicht alle gangbare varianten ondersteunen.

## Schermen

![GROEI ACADEMIE FrameWork - Screen](docs/Systeem/Screenshots/GROEI%20ACADEMIE%20FrameWork%20-%20Screen.JPG)

Op deze foto zie je de geteste schermen, die slechts enkele voorbeelden zijn van de vele mogelijke **Character- en PixelScreens**.

## Huidige status

- versie: `2.0.0` (beta, in ontwikkeling);
- de actuele boardconstanten en hun volgorde staan in `src/Configuratie/SystemConfig.h`, inclusief `BOARD_UNO_Q` en `BOARD_ESP32S3_DEV`;
- voor `BOARD_STM32F4_NUCLEO64_F401RE` is de Arduino Uno-shieldheader-mapping D0-D13, A0-A5, SDA/SCL en SPI nu actief in `SystemConfig.h` en per pin overschrijfbaar via `UserConfig.h`;
- `BOARD_STM32F4_NUCLEO64_F401RE` is hardwarematig getest met CharacterDisplay, ADS1115, PCF8574, PixelScreen en HX1838; selecteer in Arduino IDE **Nucleo-64** met part number **Nucleo F401RE** (`STMicroelectronics:stm32:Nucleo_64:pnum=NUCLEO_F401RE`); details en de vereiste PixelScreen/Adafruit-patch staan in `docs/HARDWARE_SUPPORT.md`;
- de standaard HX1838-pin is `D8` en de standaard PixelScreen-resetpin is `D7`;
- hardwarestatus: negen fysieke boards, waarvan acht **geïmplementeerd en getest** en de Arduino UNO Q **EXPERIMENTAL**; zie `docs/HARDWARE_SUPPORT.md` en `extras/TESTRESULTATEN.md` voor de exacte status per board;
- ontwikkelfase: beta;
- huidige implementatie: GedeeldeBus met Native resources, Screen, Input, Extenders, Sensoren (waaronder `FsrRfp`) en de Stimulusmodule;
- HX1838 met `HX1838_BRON_CODES_DEFINE` is released;
- `HX1838_TOETSENINDELING_REMOTE_USER_DEFINED` laat binnen deze DEFINE-route een eigen afstandsbediening toe via een configureerbaar aantal toetsen en opschriftkoppeling in `UserConfig.h`; de 8-bit commandcodes kunnen via `HX1838_GENERIEK_CODES` worden opgegeven of automatisch worden gekalibreerd wanneer die define ontbreekt;
- deze HX1838-route is hardwarematig bevestigd met beide ontvangstbackends: TinyIRReceiver (`HX1838_USE_TINYIRRECEIVER_INSTEAD_OF_IRREMOTE = 1`) en IRremote (`HX1838_USE_TINYIRRECEIVER_INSTEAD_OF_IRREMOTE = 0`);
- de EEPROM-gebaseerde HX1838-routes blijven experimenteel;
- de interne releasetests lopen via 9 gewone en 9 Ongeldig-domeinscripts, zie `extras/TESTEN.md`; de definitieve releaseresultaten worden vastgelegd in `extras/TESTRESULTATEN.md`;
- Arduino LINT wordt afzonderlijk geregistreerd in `extras/TESTRESULTATEN.md`;
- licentie: GNU LGPL v3.0-or-later, zie [LICENSE](LICENSE) en [LICENSE.md](LICENSE.md).

De actuele status van de geïmplementeerde en geplande toepassingsgebieden staat in [docs/Toepassingsgebieden/MODULES.md](docs/Toepassingsgebieden/MODULES.md).

## Installatie

### Via ZIP in Arduino IDE

1. Download een release-ZIP van de repository.
2. Open Arduino IDE.
3. Kies **Sketch > Include Library > Add .ZIP Library**.
4. Selecteer de ZIP.
5. Open daarna een voorbeeld via **File > Examples > GroeiAcademie FrameWork**.

### Handmatig

Plaats de map `GroeiAcademie` in de `libraries`-map van de ingestelde Arduino-sketchbooklocatie. De gebruikelijke standaardlocaties zijn:

```text
Linux:   ~/Arduino/libraries/GroeiAcademie/

macOS:   ~/Documents/Arduino/libraries/GroeiAcademie/
macOS:   /Users/<gebruikersnaam>/Documents/Arduino/libraries/GroeiAcademie/

Windows: Documents/Arduino/libraries/GroeiAcademie/
Windows: C:\Users\<gebruikersnaam>\Documents\Arduino\libraries\GroeiAcademie\
```

Herstart Arduino IDE na de installatie.

### ESP32-borden in Arduino Uno R3-vormfactor

Installeer via Arduino Boards Manager `esp32 by Espressif Systems` en selecteer daarna het boardprofiel `WeMos D1 R32`. De compilatietests gebruiken FQBN `esp32:esp32:d1_uno32`. Dit boardprofiel wordt gebruikt voor WeMos D1 R32 (ESP32-WROOM-32U) en TTGO D1 R32 (ESP32-WROOM-32U), gezamenlijk aangeduid als `ESP32-WROOM-32U` in de dependencycontrole en verzorgt de juiste omzetting van Arduino-pinnamen zoals `A0` naar de overeenkomstige ESP32-GPIO-pinnen. Een toolpakket zoals `esp32:esp-rv32@2601` wordt automatisch met het ESP32-boardpakket geïnstalleerd en wordt niet als Arduino Uno R3-vormfactorbord geselecteerd.

## Kwaliteitscontrole

Elke officiële release van deze library wordt vóór publicatie met de meegeleverde Windows-releasetests gevalideerd. `extras/LokalePaden.cmd` is machinespecifiek en staat in `.gitignore`; ook `src/Configuratie/UserConfig.h` valt onder de lokale configuratie. Beide bestanden zijn in deze interne werk-ZIP aanwezig. Een distributie-/releasepakket moet deze lokale bestanden afzonderlijk uitsluiten; `.gitignore` verwijdert ze niet automatisch uit een handmatig gemaakte ZIP. `extras/LokalePaden_template.cmd` en de gedeelde testscripts horen bij de library.

De validatie omvat:

- Arduino LINT (Library Manager)
- volledige gereleasete regressie op Arduino UNO R4 Minima en een minimale gerichte regressie op de overige boards;
- `extras/TestLibraryAllCmdParallel.cmd` voor de parallelle uitvoering van de bestaande domeinscripts, met `extras/TestLibraryGenereerTESTRESULTATEN.cmd` voor de samenvatting; de 9 gewone en 9 Ongeldig-domeinscripts staan volledig in [`extras/TESTEN.md`](extras/TESTEN.md), waaronder `TestLibraryGedeeldeBus-v2.0.0.cmd`;
- afzonderlijke HX1838-validatie met geldige en bewust ongeldige configuraties;
- menu-/functiekoppeling via `MappingTussenToetsaanslagEnUitTeVoerenFunctie`; één vaste mapping en meerdere expliciet doorgegeven mappings gebruiken dezelfde `UitVoerenFunctieVolgensMappingMetToetsAanslag()`-API; een volledig apart, tweede type, `MappingTussenToetsaanslagEnUitTeVoerenFunctieMetArgumenten`, geeft daarnaast een `void*`-argument door aan de gekoppelde functie, zonder het eerste type te raken;
- Arduino Uno R4 Minima;
- Arduino Uno R4 WiFi;
- WeMos D1 R32 (ESP32-WROOM-32U) en TTGO D1 R32 (ESP32-WROOM-32U) via `esp32:esp32:d1_uno32`;
- Arduino UNO Q via `arduino:zephyr:unoq`;
- Paradisetronic ESP32-S3 UNO (ESP32-S3-WROOM-1) en SB Components Ardi-32 (ESP32-S3-WROOM-1) via `esp32:esp32:esp32s3`;
- Cytron Maker UNO RP2040 en STM32F4 Nucleo-F401RE via hun eigen acceptatieprofielen;
- minimale acceptatiecompilaties voor de experimentele boardprofielen, zonder invloed op PASS/FAIL van de officieel ondersteunde boards.

Meer informatie:

- [Testprocedure](extras/TESTEN.md)
- [Testresultaten](extras/TESTRESULTATEN.md)

## Afhankelijkheden

De volledige lijst van gedeclareerde afhankelijkheden staat in het veld `depends` van [`library.properties`](library.properties). Dit is de bron van waarheid voor alle externe libraries en hun eventuele minimumversies, waaronder `PCF8574 (>=0.4.5)`. De lijst omvat onder meer de Screen-, Input-, Extender-, Sensor-, Sturingen- en Data-afhankelijkheden, inclusief `SdFat - Adafruit Fork`, `Adafruit SPIFlash`, `Adafruit NeoPixel` en `MD_MAX72XX`.

Niet iedere build gebruikt al deze libraries. `SCREEN_OUTPUT_CONFIG`, `INPUT_KANAAL_CONFIG` en de `EXTENDER_<NAAM>_AANTAL`-waarden bepalen welke onderdelen werkelijk worden gecompileerd. Niet gebruikte Extenders worden niet mee gecompileerd; `ExtenderPCF8574` blijft beschikbaar wanneer Input via PCF8574 actief is. De fallbackwaarde voor `EXTENDER_ADS1115_AANTAL` in `SystemConfig.h` is `1`, omdat FsrRfp via de ADS1115-Extender meet; de meegeleverde actieve `ConfigADS1115.h` zet deze waarde echter op `0`, zolang geen eerdere definitie voorrang krijgt.

## Configuratie

De configuratie- en taalbestanden zijn:

```text
src/Configuratie/SystemConfig.h
src/Configuratie/UserConfig_template.h
src/Configuratie/Extenders/Config<NAAM>_template.h
src/Configuratie/Sensoren/Config<NAAM>_template.h
src/Configuratie/Sturingen/Config<NAAM>_template.h
src/Configuratie/Examples.h
src/Configuratie/StimulusConfig.h

src/Language/Examples_XX.h
src/Language/Library_XX.h
src/Language/UserExample_XX_template.h
src/Language/UserLibrary_XX_template.h
```

Kopieer `UserConfig_template.h` vóór gebruik naar `UserConfig.h` wanneer je blijvende persoonlijke instellingen nodig hebt. Zonder `UserConfig.h` gebruikt de library de standaardwaarden uit `SystemConfig.h`. Kopieer voor persoonlijke voorbeeldteksten `UserExample_XX_template.h` naar `UserExample_XX.h` en voor persoonlijke libraryteksten `UserLibrary_XX_template.h` naar `UserLibrary_XX.h`. De actieve gebruikersbestanden blijven naast hun templates staan, worden vóór de overeenkomstige officiële fallbackwaarden geladen en staan in `.gitignore`. `src/Configuratie/Examples.h` blijft de wrapper waarmee de voorbeeldprogramma's de gekozen `UserExample_XX.h` en `Examples_XX.h` laden.

Wanneer je een eigen `UserConfig.h` gebruikt, controleer daarin vóór compilatie minstens:

- `DEBUG`;
- `SCREEN_OUTPUT_CONFIG`;
- `SERIAL_BAUDRATE` en `SERIAL_CONNECT_TIMEOUT_MS` wanneer Serial-uitvoer gebruikt wordt;
- `INPUT_KANAAL_CONFIG`;
- `KEYPAD_TYPE` en, bij een UserDefined-keypad, alle vereiste `KEYPAD_GENERIEK_...`-instellingen;
- `I2C_ADDRESS_PCF8574` wanneer `INPUT_TYPE_PCF8574` gebruikt wordt;
- `I2C_ADDRESS_CHARACTER_SCREEN`;
- `ACTIEF_CHARACTER_SCREEN`;
- `ACTIEF_PIXEL_SCREEN` en `ACTIEF_PIXEL_SCREEN_CONTROLLER`;
- `ACTIEF_PIXEL_SCREEN_INVERSIE` (alleen ST7789, standaard `1`);
- `PIXEL_SCREEN_CS`, `PIXEL_SCREEN_DC` en `PIXEL_SCREEN_RST`;
- `PIXEL_SCREEN_ROTATION`, `PIXEL_SCREEN_TEXT_SIZE`, `PIXEL_SCREEN_MARGIN`, `PIXEL_SCREEN_CHARACTER_SPACING` en `PIXEL_SCREEN_LINE_SPACING`;
- `PIXEL_SCREEN_TEXT_COLOR` en `PIXEL_SCREEN_BACKGROUND_COLOR`;
- `FSR_RFP_AANTAL_SENSOREN_BESCHIKBAAR_SET_1` en de FsrRfp-kanalen uit `ConfigFsrRfp.h`;
- `EXTENDER_ADS1115_AANTAL` en `I2C_ADDRESS_EXTENDER_ADS1115_1`;
- `BOARD_VERSION`.





## Snel starten

Gebruik bij voorkeur de publieke hoofdheader:

```cpp
#include <GroeiAcademie.h>
```

Beschikbare voorbeelden:

```text
examples/
├── Systeem/
│   ├── Data/
│   │   ├── EEPROM/
│   │   ├── FLASH/
│   │   ├── FRAM/
│   │   └── microSD/
│   ├── GedeeldeBus/
│   │   ├── Extenders/
│   │   │   ├── Extender_ADS1115/ + 2 ExtenderPins-tests
│   │   │   ├── Extender_ADS1115_Meetkwaliteit/
│   │   │   ├── Extender_ADS1158/ + 2 ExtenderPins-tests
│   │   │   ├── Extender_ADS7828/ + 2 ExtenderPins-tests
│   │   │   ├── Extender_ADS7953/ + 2 ExtenderPins-tests
│   │   │   ├── Extender_CD74HC4067/ + 2 ExtenderPins-tests
│   │   │   ├── Extender_DS2482v800/ + 2 ExtenderPins-tests
│   │   │   ├── Extender_MAX14830_I2C/ + 2 ExtenderPins-tests
│   │   │   ├── Extender_MAX14830_SPI/ + 2 ExtenderPins-tests
│   │   │   ├── Extender_MCP23017/ + 2 ExtenderPins-tests
│   │   │   ├── Extender_PCF8574/ + 2 ExtenderPins-tests
│   │   │   ├── Extender_PCF8575/ + 2 ExtenderPins-tests
│   │   │   ├── Extender_SC16IS752_I2C/ + 2 ExtenderPins-tests
│   │   │   ├── Extender_SC16IS752_SPI/ + 2 ExtenderPins-tests
│   │   │   └── Extender_TCA9548A/ + 2 ExtenderPins-tests
│   │   └── Sensoren/
│   │       └── Sensor_FsrRfp/
│   ├── Input/
│   │   ├── InputkanalenHX1838/
│   │   ├── InputkanalenHX1838UserDefined/
│   │   ├── InputkanalenHX1838metArgumenten/
│   │   ├── InputkanalenPCF8574/
│   │   ├── InputkanalenPCF8574UserDefinedDirect/
│   │   ├── InputkanalenPCF8574UserDefinedMatrix/
│   │   └── InputkanalenPCF8574metArgumenten/
│   └── Screen/
│       ├── Callback_CharacterScreen/
│       ├── Callback_PixelScreen/
│       ├── Default_CharacterScreen/
│       ├── Default_CharacterScreen_PixelScreen/
│       └── Default_PixelScreen/
└── Toepassingsgebieden/
    └── Stimulus/
        ├── Scenario1_EnkelTik/
        ├── Scenario2_Simultaan/
        ├── Scenario3_Ineenstortend/
        ├── Scenario4_Cocktail/
        └── Tik_Enkele_Samen_Instortend_Cocktail/
```

`Extender_ADS1115_Meetkwaliteit` is bewust zelfstandig gehouden en gebruikt niet de volledige Stimulus-librarylogica. Het meet de vier ingangen van de ADS1115-Extender (gemiddelde, standaardafwijking, minimum, maximum) en dient als hardwarevalidatie, niet als gewoon gebruikersvoorbeeld. Zie [Stimulus Shield v2.0.0](docs/Uitbreidingskaarten/Stimulus%20Shield%20v2.0.0/Stimulus-Shield-%28GroeiAcademie-FrameWork%29-v2.0.0.md) en [Handleiding Stimulus Shield v2.0.0](docs/Uitbreidingskaarten/Stimulus%20Shield%20v2.0.0/Handleiding-Stimulus-Shield-%28GroeiAcademie-FrameWork%29-v2.0.0.md). De overige voorbeelden (`Scenario*`, `Tik_Enkele_Samen_Instortend_Cocktail`) volgen wel de normale Stimulus-library-aanpak.

## Librarystructuur

```text
GroeiAcademie/
├── src/
│   ├── GroeiAcademie.h
│   ├── Input.h
│   ├── Screen.h
│   ├── Stimulus.h
│   ├── SystemConfig.h
│   ├── Configuratie/
│   ├── Language/
│   ├── Systeem/
│   │   ├── Data/              # Data en de opslagmedia
│   │   ├── Extender/          # 16 concrete Extender .h/.cpp-paren
│   │   ├── GedeeldeBus/       # GedeeldeBus.h/.cpp
│   │   ├── Input/             # Input.h, Input.cpp, InputTypes.h
│   │   ├── Screen/            # Screen.h, Screen.cpp, ScreenTypes.h
│   │   ├── Sensor/            # Sensoren en gedeelde sensorfuncties
│   │   └── Sturing/           # Concrete Sturingen
│   └── Toepassingsgebieden/
│       └── Stimulus/          # Stimulus.h/.cpp
├── examples/
│   ├── Systeem/
│   │   ├── GedeeldeBus/
│   │   │   ├── Extenders/
│   │   │   └── Sensoren/
│   │   ├── Input/
│   │   └── Screen/
│   └── Toepassingsgebieden/Stimulus/
├── docs/
├── extras/
├── library.properties
├── keywords.txt
└── README.md
```

Zie [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) voor verantwoordelijkheden en publieke headers.

### Meerdere ScreenCallbacks

Een CharacterScreen-callback en een PixelScreen-callback mogen tegelijk geregistreerd zijn. Ze kunnen dezelfde informatie synchroon weergeven of elk een ander doel hebben. De library dwingt geen synchronisatie tussen beide callbacks af. Wanneer beide callbacks tegelijk actief zijn, is de gebruiker verantwoordelijk voor de gewenste synchronisatie, de onderlinge timing en het voorkomen dat `delayTime` of `delayTussenPaginas` door beide callbacks wordt uitgevoerd.

## Elektronische schema's

De centrale schema-index staat in [docs/Toepassingsgebieden/MODULES.md](docs/Toepassingsgebieden/MODULES.md). Het actuele Stimulus Shield voor deze release is [Stimulus Shield v2.0.0](docs/Uitbreidingskaarten/Stimulus%20Shield%20v2.0.0/Stimulus-Shield-%28GroeiAcademie-FrameWork%29-v2.0.0.md): sensoren via ADS1115, keypad via PCF8574, HX1838 DATA op D8 en PixelScreen RST op D7.

Voor de huidige Stimulusmodule bevat [docs/Toepassingsgebieden/Stimulus/README.md](docs/Toepassingsgebieden/Stimulus/README.md):

- het tekstuele aansluitschema;
- de pinbezetting;
- voeding en massa;
- aandachtspunten voor druksensoren;
- de relatie met `SystemConfig.h`.

De volledige hardwarebasis en de bijbehorende JSON-, PDF-, PNG- en SVG-schema-exporten staan onder Stimulus Shield v2.0.0. [Stimulus Shield v2.0.0](docs/Uitbreidingskaarten/Stimulus%20Shield%20v2.0.0/Stimulus-Shield-%28GroeiAcademie-FrameWork%29-v2.0.0.md) beschrijft de hardware; de [hardwarevalidatie v2.0.0](docs/Uitbreidingskaarten/Stimulus%20Shield%20v2.0.0/Handleiding-Stimulus-Shield-%28GroeiAcademie-FrameWork%29-v2.0.0.md) hoort daarbij.

## Geplande uitbreidingen

Aangevraagde en goedgekeurde uitbreidingen voor volgende releases staan in [de roadmap](docs/ROADMAP.md).

## Documentatie

- [Project Constitution](PROJECT_CONSTITUTION.md)
- [Architectuur](docs/ARCHITECTURE.md)
- [GedeeldeBus](docs/Systeem/GEDEELDEBUS.md)
- [Configuratie](docs/Configuratie/README.md)
- [Data](docs/Systeem/DATA.md)
- [Extenders](docs/Systeem/Extender/)
- [Sensoren](docs/Systeem/Sensor/)
- [Sturingen](docs/Systeem/Sturing/)
- [Input](docs/Systeem/INPUT.md)
- [Screen](docs/Systeem/SCREEN.md)
- [Screen-foutcodes](docs/Systeem/SCREEN_FOUTCODES.md)
- [Toepassingsgebieden en schema-index](docs/Toepassingsgebieden/MODULES.md)
- [Sensorinventaris](docs/Toepassingsgebieden/SENSOR_INVENTARIS.md)
- [Stimulus](docs/Toepassingsgebieden/Stimulus/README.md)
- [Hardwareondersteuning](docs/HARDWARE_SUPPORT.md)
- [Wetenschappelijke integriteit](docs/SCIENTIFIC_INTEGRITY.md)
- [Communitygids](docs/COMMUNITY_GUIDE.md)
- [Terminologie](docs/TERMINOLOGY.md)
- [Beslissingslogboek](docs/DECISION_LOG.md)
- [Roadmap](docs/ROADMAP.md)
- [Bijdragen](CONTRIBUTING.md)
- [Beveiligingsbeleid](SECURITY.md)

## Belangrijke grenzen

- ADC-waarden zijn zonder afzonderlijke kalibratie geen absolute krachtwaarden.
- Fysiologische signalen bewijzen niet automatisch een specifieke emotie of mentale toestand.
- Het framework is geen medisch hulpmiddel.
- Controleer altijd voeding, bedrading en componentdatasheets.

Zie [DISCLAIMER.md](DISCLAIMER.md).
