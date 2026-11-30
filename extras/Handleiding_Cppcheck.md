# Handleiding Cppcheck (C55, vanaf 38CA)

Alles gebeurt in PowerShell, in de map `extras` van GroeiAcademie.

## 1. Welk commando wanneer

| Wat je wilt | Commando |
|---|---|
| Gewone run (meestal) | `.\Cppcheck_ALL_BOARD.cmd` |
| Alle onbewezen snapshots opnieuw compileren (lang, een etmaal of meer) | `powershell -NoProfile -ExecutionPolicy Bypass -File .\Cppcheck_ALL_BOARD.ps1 -SnapshotsHerbouwen Alle` |
| Eén of enkele domeinen opnieuw compileren | `powershell -NoProfile -ExecutionPolicy Bypass -File .\Cppcheck_ALL_BOARD.ps1 -SnapshotsHerbouwen Data,Sensoren` |
| Welke versie staat er? | `Select-String -Path .\*.ps1 -Pattern '^# Versie:' \| ForEach-Object { $_.Filename + ' ' + $_.Line }` |
| Waar staat de run? | `Get-Content C:\DATA\ccpcheck\release\2.0.0\rapporten\Tijden.log -Tail 5` |

Domeinen: Data, Extenders, GedeeldeBus, Input, Screen, Sensoren, Sturingen, Tools, Foutinjecties.

## 2. Wat wijzigen kost

| Je wijzigt | Gevolg |
|---|---|
| Niets | gewone run, ongeveer 1u15 à 1u45 |
| Code in `src`, scripts in `extras`, documentatie | niets extra |
| Een voorbeeld-`.ino` | alleen die sketch wordt opnieuw gecompileerd |
| Een `#include`- of `#define`-regel in `src` | het script vraagt wat je wilt (zie 3) |
| De Arduino-installatie (boardpakket, bibliotheek, `arduino-cli`) | het script vraagt wat je wilt (zie 3) |

## 3. De keuze bij een gewijzigde bouwomgeving

Het script toont:

```
  1 = aanvaarden: niets opnieuw compileren, resultaat ONBEWEZEN
  2 = herbouwen: alle onbewezen configuraties opnieuw compileren (kan een etmaal of langer duren)
  3 = stoppen
```

- **1 kiezen** bij een kleine wijziging: een andere waarde van een `#define`, een `#include` van een header die al bestond.
- **2 kiezen** bij een nieuwe bibliotheek, een `#if` rond een hele module, of vóór een release.
- Bij twijfel: **1**. Zie je daarna `missingInclude` in het rapport, herbouw dan dat domein.

## 4. Meldingen

| Melding | Betekenis | Wat je doet |
|---|---|---|
| `Run klaar \| bewezen herkomst` | alles gecompileerd onder de huidige installatie | niets |
| `Run klaar \| ONBEWEZEN \| N configuraties` | N snapshots zijn van vóór een wijziging; de rapporten zijn bruikbaar | niets, of later herbouwen |
| `poging N mislukt, opnieuw` | toevallige compilatiefout, het script probeert opnieuw (tot 3 keer) | niets |
| `geslaagd bij poging N` | de nieuwe poging lukte | niets |
| `Een of meer snapshotfasen zijn mislukt` | een compilatie mislukte ook na de nieuwe pogingen | zie 5 |
| `Steekproef wijkt af` | een bewaarde snapshot verschilt van een nieuwe compilatie | stuur de melding door |
| `Bouwomgeving gewijzigd tijdens de run` | er veranderde iets aan de installatie terwijl de run liep | niets installeren tijdens een run, en opnieuw starten |

## 5. Als een run stopt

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

## 6. Nooit doen

- **Nooit Enter** in een gestopte boardtab (`B0x` in de titel). Dat start de tab alleen opnieuw, zonder hoofdvenster. Sluit hem.
- Geen scripts kopiëren of Arduino bijwerken terwijl een run loopt.
- Geen twee runs tegelijk starten.

## 7. Duur (ESP32 bepaalt het einde)

| Run | Duur |
|---|---|
| Gewone run zonder wijziging | ongeveer 1u15 à 1u45 |
| Eén klein domein herbouwen (Data) | ongeveer 3 uur |
| Sensoren herbouwen | ongeveer 21 uur |
| Alles herbouwen | ongeveer 42 uur |
