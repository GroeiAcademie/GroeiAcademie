# C55 stap 1: alleen lezen. Toont uit de bestaande bestanden waar de tijd van de vorige runs zat.
# Er wordt niets gewijzigd, gecompileerd of samengevoegd.
$ErrorActionPreference = 'Stop'
$extras = $PSScriptRoot
$lokale = Join-Path $extras 'LokalePaden.cmd'
$domeinen = @('Data', 'Extenders', 'GedeeldeBus', 'Input', 'Screen', 'Sensoren', 'Sturingen', 'Tools', 'Foutinjecties')

$regels = @(& $env:ComSpec /d /c "call `"$lokale`" >nul && set" 2>&1)
if ($LASTEXITCODE -ne 0) { throw 'LokalePaden.cmd kan niet worden ingelezen.' }
foreach ($regel in $regels) {
    if ($regel -match '^CCPCHECK_DATA_PATH=(.*)$') { $env:CCPCHECK_DATA_PATH = $Matches[1] }
}
if (-not $env:CCPCHECK_DATA_PATH) { throw 'CCPCHECK_DATA_PATH ontbreekt in LokalePaden.cmd.' }
$release = @(Get-Content -LiteralPath (Join-Path (Split-Path -Parent $extras) 'library.properties') -Encoding UTF8 |
    Where-Object { $_ -match '^version\s*=' } | ForEach-Object { ($_ -replace '^version\s*=\s*', '').Trim() })
if ($release.Count -ne 1) { throw 'library.properties moet precies één version-regel bevatten.' }
$rapporten = Join-Path (Join-Path (Join-Path $env:CCPCHECK_DATA_PATH 'release') $release[0]) 'rapporten'
$snapshots = Join-Path (Join-Path $env:CCPCHECK_DATA_PATH 'snapshots') 'Gewoon'
if (-not (Test-Path -LiteralPath $rapporten -PathType Container)) { throw "Geen rapporten voor release $($release[0]): $rapporten" }
$tijd = { param($t) if ($null -eq $t) { '' } else { $t.ToString('yyyy-MM-dd HH:mm') } }
$duur = { param($a, $b) if ($null -eq $a -or $null -eq $b) { '' } else { $s = ($b - $a); '{0}u{1:d2}' -f [int][math]::Floor($s.TotalHours), $s.Minutes } }

Write-Host "`n=== FASE 1: SNAPSHOTS PER BOARD EN PER DOMEIN (laatste run per domein) ===" -ForegroundColor Cyan
Write-Host 'Duur = tijd tussen het einde van het vorige domein en het einde van dit domein, binnen dezelfde boardtab.'
$fase1 = @(
    foreach ($nummer in 1..8) {
        $board = 'B{0:d2}' -f $nummer
        $map = Join-Path $rapporten $board
        if (-not (Test-Path -LiteralPath $map -PathType Container)) { continue }
        $vorige = $null
        foreach ($domein in $domeinen) {
            $log = Get-Item -LiteralPath (Join-Path $map "Snapshots_$domein.log") -ErrorAction SilentlyContinue
            if (-not $log) { continue }
            $samenvatting = @(Select-String -LiteralPath $log.FullName -Pattern '\[CCPCHECK\] \w+ : (\d+) nieuw, (\d+) hergebruikt, (\d+) mislukt' | Select-Object -Last 1)
            [pscustomobject]@{
                Board = $board; Domein = $domein; Einde = (& $tijd $log.LastWriteTime)
                Duur = $(if ($vorige -and ($log.LastWriteTime - $vorige).TotalHours -lt 72 -and $log.LastWriteTime -ge $vorige) { & $duur $vorige $log.LastWriteTime } else { 'onbekend' })
                Nieuw = $(if ($samenvatting) { $samenvatting[0].Matches[0].Groups[1].Value } else { '' })
                Hergebruikt = $(if ($samenvatting) { $samenvatting[0].Matches[0].Groups[2].Value } else { '' })
                Mislukt = $(if ($samenvatting) { $samenvatting[0].Matches[0].Groups[3].Value } else { '' })
            }
            $vorige = $log.LastWriteTime
        }
    }
)
if ($fase1.Count) { $fase1 | Format-Table -AutoSize | Out-Host } else { Write-Host 'Geen Snapshots_<Domein>.log gevonden.' }

Write-Host "=== COMPILATIETIJD PER CONFIGURATIE (uit de schrijftijden van metadata.json) ===" -ForegroundColor Cyan
Write-Host 'Mediaan van de tijd tussen twee opeenvolgende snapshots van hetzelfde board, alleen tussenpozen onder 15 minuten.'
$compilatie = @(
    foreach ($nummer in 1..8) {
        $board = 'B{0:d2}' -f $nummer
        $csv = Join-Path (Join-Path $rapporten $board) 'Board.csv'
        if (-not (Test-Path -LiteralPath $csv -PathType Leaf)) { continue }
        $rijen = @(Import-Csv -LiteralPath $csv -Encoding UTF8)
        $tijden = @($rijen | ForEach-Object {
            $bestand = Get-Item -LiteralPath (Join-Path (Join-Path $snapshots $_.Hash) 'metadata.json') -ErrorAction SilentlyContinue
            if ($bestand) { $bestand.LastWriteTime }
        } | Sort-Object)
        $tussenpozen = @($(for ($i = 1; $i -lt $tijden.Count; $i++) {
            $s = ($tijden[$i] - $tijden[$i - 1]).TotalSeconds
            if ($s -gt 0 -and $s -lt 900) { $s }
        }) | Sort-Object)
        [pscustomobject]@{
            Board = $board; Fqbn = $rijen[0].Fqbn; BoardVersie = $rijen[0].Board; Configuraties = $rijen.Count; Snapshots = $tijden.Count
            Oudste = (& $tijd ($tijden | Select-Object -First 1)); Nieuwste = (& $tijd ($tijden | Select-Object -Last 1))
            SecondenPerCompilatie = $(if ($tussenpozen.Count) { [int]$tussenpozen[[int][math]::Floor($tussenpozen.Count / 2)] } else { '' })
            Metingen = $tussenpozen.Count
        }
    }
)
$compilatie | Format-Table -AutoSize | Out-Host

Write-Host "=== FASE 2 EN 3: SAMENVOEGEN EN CPPCHECK (laatste run) ===" -ForegroundColor Cyan
Write-Host 'Het samenvoegen gebeurt na elkaar, B01 tot B08. Duur samenvoegen = einde van dit board min einde van het vorige.'
$vorige = $null
$fase23 = @(
    foreach ($nummer in 1..8) {
        $board = 'B{0:d2}' -f $nummer
        $map = Join-Path $rapporten $board
        if (-not (Test-Path -LiteralPath $map -PathType Container)) { continue }
        $log = Get-Item -LiteralPath (Join-Path $map 'Database.log') -ErrorAction SilentlyContinue
        $cppcheck = Get-Item -LiteralPath (Join-Path $map 'Cppcheck.stdout.log') -ErrorAction SilentlyContinue
        $migratie = $log -and [bool](Select-String -LiteralPath $log.FullName -Pattern 'bij migratie' -SimpleMatch -Quiet)
        [pscustomobject]@{
            Board = $board
            EindeSamenvoegen = $(if ($log) { & $tijd $log.LastWriteTime } else { '' })
            DuurSamenvoegen = $(if ($migratie) { 'migratie, geen meting' } elseif ($log -and $vorige -and $log.LastWriteTime -ge $vorige -and ($log.LastWriteTime - $vorige).TotalHours -lt 72) { & $duur $vorige $log.LastWriteTime } else { 'onbekend' })
            EindeCppcheck = $(if ($cppcheck) { & $tijd $cppcheck.LastWriteTime } else { '' })
        }
        if ($log) { $vorige = $log.LastWriteTime }
    }
)
$fase23 | Format-Table -AutoSize | Out-Host
Write-Host 'Tijden die bij een migratie of een kopie herschreven zijn, tonen geen echte duur. Vanaf C55 schrijft elke run de exacte tijden in rapporten\Tijden.log en rapporten\B0x\Tijden.log.'
