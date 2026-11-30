# Handleiding Cppcheck

Alles gebeurt in PowerShell, in de map `extras` van GroeiAcademie.

## 1. Welk commando wanneer

| Wat je wilt | Commando |
|---|---|
| Gewone run (meestal) | `.\Cppcheck_ALL_BOARD.cmd` |
| Kort alle opties tonen | `.\Cppcheck_ALL_BOARD.cmd --help` (ook `-h` of `/?`) |
| Alle onbewezen snapshots opnieuw compileren (lang, een etmaal of meer) | `powershell -NoProfile -ExecutionPolicy Bypass -File .\Cppcheck_ALL_BOARD.ps1 -SnapshotsHerbouwen Alle` |
| Eén of enkele domeinen opnieuw compileren | `powershell -NoProfile -ExecutionPolicy Bypass -File .\Cppcheck_ALL_BOARD.ps1 -SnapshotsHerbouwen Data,Sensoren` |
| Waar staat de run? | `Get-Content C:\DATA\ccpcheck\release\2.0.0\rapporten\Tijden.log -Tail 5` |
| Mailwachtwoord instellen of proefmail sturen | `.\CppcheckMailWachtwoordInstellen.cmd` |

Domeinen: Data, Extenders, GedeeldeBus, Input, Screen, Sensoren, Sturingen, Tools, Foutinjecties.

## 2. Wat wijzigen kost

| Je wijzigt | Gevolg |
|---|---|
| Niets | geldige snapshots, deeldatabases en boarddatabases kunnen worden hergebruikt; een nieuwe steekproef blijft mogelijk |
| Gewone implementatiecode in `src`, scripts in `extras` of documentatie | geen automatische volledige snapshot-herbouw enkel door deze wijziging; wijzigingen aan `#include`/`#define` en de bouwomgeving worden afzonderlijk gecontroleerd |
| Een voorbeeld-`.ino` | de gewijzigde configuraties worden opnieuw gecompileerd wanneer hun hash wijzigt |
| Een `#include`- of `#define`-regel in `src` | het script vraagt wat je wilt (zie 3) |
| De Arduino-installatie (boardpakket, bibliotheek, `arduino-cli`) | het script vraagt wat je wilt (zie 3) |
| `LokalePaden.cmd`: commentaar of een `MAIL_`-regel | niets extra |
| `LokalePaden.cmd`: een pad of een andere instelling | het script vraagt wat je wilt (zie 3), en alles wordt één keer opnieuw samengevoegd (ongeveer 3u30) |
| `CppcheckBijwerken.ps1` | alles wordt één keer opnieuw samengevoegd (ongeveer 3u30) |

## 3. De keuze bij een gewijzigde bouwomgeving

Je krijgt een mail (zie 8) en het script toont in het hoofdvenster:

```
  1 = aanvaarden: niets opnieuw compileren, resultaat ONBEWEZEN
  2 = herbouwen: alle onbewezen configuraties opnieuw compileren (kan een etmaal of langer duren)
  3 = stoppen
```

- **1 kiezen** bij een kleine wijziging: een andere waarde van een `#define`, een `#include` van een header die al bestond, een wijziging in `LokalePaden.cmd`.
- **2 kiezen** bij een nieuwe bibliotheek, een `#if` rond een hele module, of vóór een release.
- Bij twijfel over aantoonbare correctheid: **2** (herbouwen). **1** laat de run bewust met de status `ONBEWEZEN` doorgaan; dat is geen gevalideerde release-uitkomst. Een relevante foutmelding zoals `missingInclude` vraagt gericht onderzoek en zo nodig een herbouw van het betrokken domein.

## 4. Hergebruik van snapshots en databases

De gewone run werkt met negen testdomeinen en acht boardconfiguraties. Per board controleert `Cppcheck_ALL_BOARD.ps1` eerst of de snapshotfasen bij de actuele context passen. Bij ontbrekende of afwijkende snapshots wordt het betrokken domein opnieuw verwerkt.

Een reeds samengestelde boarddatabase wordt **alleen** hergebruikt wanneer de snapshotcontrole én de controle van de onderliggende deeldatabases en hun samenstelling slagen. Daarbij worden de bestaande sleutels, vingerafdrukken en bestandsinhoud gecontroleerd. Een bestaande database wordt dus niet alleen wegens zijn aanwezigheid als geldig beschouwd.

Als de boarddatabase geldig is en de vorige analyse bij dezelfde broncontext slaagde, kan ook het eerdere Cppcheck-resultaat worden hergebruikt. Een gewijzigde beoordelingslijst werkt alleen het leesbare rapport opnieuw bij; de oorspronkelijke XML-analyse wordt daarvoor niet gewijzigd.

Bij een ongeldige database wordt eerst per domein nagegaan of de deeldatabase kan worden hergebruikt. Alleen de ontbrekende of ongeldige delen worden opnieuw samengesteld, waarna de boarddatabase wordt opgebouwd. Alle acht boarddatabases moeten klaar zijn voordat de parallelle Cppcheck-analyses beginnen.

De standaardsteekproef is één overgeslagen configuratie per board en per domein (`-SteekproefPerDomein 1`). Een steekproefcontrole is afzonderlijk van het hergebruik: ook bij een hergebruikte boardanalyse kan een steekproeftab draaien. `-SteekproefPerDomein 0` schakelt de steekproef uit. Een afwijkende steekproef wordt als fout gemeld.

**Let op:** de scripts in deze ZIP bevatten geen parameter `-BronRun`. Gebruik die parameter dus niet. Historische of eerder besproken migratievoorstellen zijn geen onderdeel van deze handleiding zolang ze niet in de huidige scripts staan.

## 5. Meldingen

| Melding | Betekenis | Wat je doet |
|---|---|---|
| `Run klaar \| bewezen herkomst` | alles gecompileerd onder de huidige installatie | niets |
| `Run klaar \| ONBEWEZEN \| N configuraties` | N snapshots zijn van vóór een wijziging; de rapporten zijn bruikbaar | niets, of later herbouwen |
| `poging N mislukt, opnieuw` | toevallige compilatiefout, het script probeert opnieuw (tot 3 keer) | niets |
| `geslaagd bij poging N` | de nieuwe poging lukte | niets |
| `Een of meer snapshotfasen zijn mislukt` | een compilatie mislukte ook na de nieuwe pogingen | zie 5 |
| `Steekproef wijkt af` | een bewaarde snapshot verschilt van een nieuwe compilatie | stuur de melding door |
| `Bouwomgeving gewijzigd tijdens de run` | er veranderde iets aan de installatie terwijl de run liep | niets installeren tijdens een run, en opnieuw starten |
| `Mail \| ... \| verstuurd` | de mail is vertrokken | niets |
| `Mail \| ... \| niet verstuurd: ... ontbreekt in LokalePaden.cmd` | de `MAIL_`-regels zijn leeg | niets, of de regels invullen (zie 8) |
| `Mail \| ... \| mislukt: ...` | de mail kon niet vertrekken; de run loopt gewoon verder | de regel doorsturen |

## 6. Als een run stopt

1. Kijk per board wat er gebeurde:
   ```powershell
   foreach ($b in 'B01','B02','B03','B04','B05','B06','B07','B08') {
       $s = @(Get-Content "C:\DATA\ccpcheck\release\2.0.0\rapporten\$b\status.txt" -Encoding UTF8)
       "$b | $($s[0]) | $($s[1])"
   }
   ```
2. Eén board met een echte reden, de rest `Centrale samenvoeging mislukt`: alleen dat ene board telt.
3. Sluit **alle** Cppcheck-vensters en tabs.
4. Start **hetzelfde commando** opnieuw. Wat al klaar is, wordt overgeslagen.

## 7. Nooit doen

- **Nooit Enter** in een gestopte boardtab (`B0x` in de titel). Dat start de tab alleen opnieuw, zonder hoofdvenster. Sluit hem.
- Geen scripts kopiëren of Arduino bijwerken terwijl een run loopt.
- Geen twee runs tegelijk starten.

## 8. Duur (richtwaarden; geen tijdsgarantie)

| Run | Duur |
|---|---|
| Gewone run zonder wijziging | afhankelijk van hergebruik, steekproef, configuraties en machine |
| Eén klein domein herbouwen (Data) | kan meerdere uren duren |
| Sensoren herbouwen | kan aanzienlijk langer duren |
| Alles herbouwen | kan zeer lang duren |

## 9. Mail

Je krijgt een mail op drie momenten:

| Wanneer | Onderwerp |
|---|---|
| Het script wacht op je keuze (zie 3) | `Cppcheck wacht op je keuze (1, 2 of 3)` |
| De run is klaar | `Cppcheck klaar (ONBEWEZEN)` of `Cppcheck klaar (bewezen herkomst)` |
| De run stopt of mislukt | `Cppcheck mislukt of gestopt`, met de reden |

**Instellen (één keer per server):**

1. Vul in `LokalePaden.cmd` de vier regels in: `MAIL_SERVER`, `MAIL_POORT`, `MAIL_AFZENDER`, `MAIL_ONTVANGER`.
2. Start `.\CppcheckMailWachtwoordInstellen.cmd`. Het vraagt het wachtwoord van `MAIL_AFZENDER` (je ziet sterretjes) en bewaart het versleuteld in Windows Referentiebeheer onder `GROEI-ACADEMIE-mail`. Daarna stuurt het een proefmail.
3. Verwacht: `Mail | Cppcheck proefmail | verstuurd`.

**Goed om te weten:**

- Zijn de `MAIL_`-regels leeg, dan wordt er niet gemaild en loopt alles gewoon.
- Het wachtwoord staat nooit in een bestand, in een logboek of op het scherm.
- De mail gaat via STARTTLS met de certificaatcontrole van Windows en meldt zich aan met AUTH PLAIN.
- Een mislukte mail stopt de run nooit. De reden staat in `Tijden.log`.
- Wijzig je `LokalePaden.cmd`, zie 2.

## 10. Alle Cppcheck-bestanden in extras

| Bestand | Wat | Wanneer gebruiken | Commando |
|---|---|---|---|
| `Cppcheck_ALL_BOARD.cmd` | start de gewone run; met `--help` toont het kort alle opties | meestal | `.\Cppcheck_ALL_BOARD.cmd` |
| `Cppcheck_ALL_BOARD.ps1` | het eigenlijke script van de run, met de opties uit 1 | voor herbouwen (zie 1) | zie 1 |
| `CppcheckBijwerken.ps1` | compileert de snapshots en voegt samen; wordt door `Cppcheck_ALL_BOARD.ps1` gebruikt | nooit rechtstreeks | geen |
| `CppcheckBijwerken.cmd` | de oudere keten zonder boardtabs: alles in één venster, één gezamenlijke database | niet meer nodig; `Cppcheck_ALL_BOARD.cmd` vervangt het | `.\CppcheckBijwerken.cmd` |
| `CppcheckMailWachtwoordInstellen.cmd` | mailwachtwoord bewaren en proefmail sturen | één keer per server, of bij een nieuw wachtwoord | `.\CppcheckMailWachtwoordInstellen.cmd` |
| `CppcheckOudeDataOpruimen.cmd` | ruimt oude releases en ongebruikte snapshots op; toont eerst wat, en verwijdert pas na het intikken van `VERWIJDEREN` | als `C:\DATA\ccpcheck` te groot wordt; nooit tijdens een run | `.\CppcheckOudeDataOpruimen.cmd` |
| `CppcheckOudeDataOpruimen.ps1` | het eigenlijke script van het opruimen | via het .cmd-bestand | geen |
| `CppcheckSamenstellingVergelijken.ps1` | controleert dat het samenvoegen per domein byte voor byte hetzelfde geeft als de bestaande boarddatabase; wijzigt niets | direct na een geslaagde run, na een wijziging aan het samenvoegen | `powershell -NoProfile -ExecutionPolicy Bypass -File .\CppcheckSamenstellingVergelijken.ps1 -Boards B01` |
| `CppcheckTijdenUitlezen.ps1` | toont de tijden van vorige runs; wijzigt niets | om te zien waar de tijd zat | `powershell -NoProfile -ExecutionPolicy Bypass -File .\CppcheckTijdenUitlezen.ps1` |
| `Cppcheck_BOARD_PROEF.ps1` | korte proef met één sketch (`I2C_Scan.ino`) op alle boards | om snel te zien of de keten werkt | `powershell -NoProfile -ExecutionPolicy Bypass -File .\Cppcheck_BOARD_PROEF.ps1` |
| `CppcheckBeoordeeld.txt` | de lijst met beoordeelde meldingen; bepaalt het leesbare rapport | bijwerken wanneer je meldingen beoordeelt | geen |
| `LokalePaden.cmd` | jouw lokale paden en mailinstellingen; wordt nooit gedeeld | invullen bij installatie; zie 2 bij wijzigen | geen |
| `LokalePaden_template.cmd` | het sjabloon voor `LokalePaden.cmd`, zonder eigen gegevens | kopiëren naar `LokalePaden.cmd` op een nieuwe machine | geen |
| | `Handleiding_Cppcheck.md` | deze handleiding | | |
