# Testresultaten

Dit document registreert bestaande validatieresultaten en hun bewijskracht. Een eerder gemelde compilatie-uitkomst is niet automatisch bewijs voor de huidige bronbestanden of een geslaagde fysieke hardwaretest.

## Bewaarde historische meting

| Versie | Datum | Arduino LINT | Compilaties | OK | Verwachte geheugenbeperkingen | Onverwachte fouten | Bewijsstatus |
|---|---|---|---:|---:|---:|---:|---|
| v2.0.0-beta.2 | 01-01-2027 | GESLAAGD | 3373 | 3373 | 0 | 0 | GESLAAGD |
| v2.0.0-beta.1 | 04-12-2026 | GESLAAGD | 3380 | 3380 | 0 | 0 | Eerder geregistreerde uitkomst; onderliggende logs hier niet opnieuw gevalideerd |

Deze registratie is een historische meting. Zij bewijst **niet** dat elke later gewijzigde `.ino`, `.h`, `.cpp`, elk board en de hardwarefuncties opnieuw met dezelfde uitkomst zijn getest. De eerdere vermelding van een andere meetdatum en een ander aantal compilaties was intern tegenstrijdig en is daarom niet langer als verklaring van deze tabel opgenomen.

## Nog te valideren tegen de actuele bron

- GedeeldeBus-lifecycle, foutafhandeling en resourceconflicten.
- Screen en Input met de werkelijk gebruikte configuratie.
- Extenders, afzonderlijk en in de relevante parent-child-combinaties.
- Sensoren en Sturingen met fysieke meting of actie, naast compilatie.
- Data-verwerking en opslag, inclusief herstart en foutpaden.
- Parallelle board-, regressie- en Cppcheck-runs op de werkelijke testinstallatie.
- 16 concrete Extenders en hun `ExtenderPins::EP\_<pinnaam>`-resourcebereiken.
- De huidige Sensorimplementaties, waaronder FsrRfp via een ADC-Extender en de recent gewijzigde meerfasige I²C-sensorlezingen.
- DEBUG-only `Diagnose()` is als lege virtuele hook aanwezig; concrete Diagnose-tests zijn nog niet geïmplementeerd.

De concrete uitgevoerde fysieke testen en hun bewijs horen in het afzonderlijke HTML-testregister onder `extras/`. Een test wordt hier niet als geslaagd beschouwd enkel omdat een eerdere compilatie geslaagd was.
