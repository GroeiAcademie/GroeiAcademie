# C55 (C69): bewijs op je echte gegevens, zonder iets te wijzigen.
# Maakt per board de deeldatabases en de samenstelling in een tijdelijke map uit je bestaande snapshots,
# en vergelijkt die byte voor byte met de bestaande boarddatabase uit release\<versie>\database\B0x.
# Gebruik direct na een geslaagde run zonder wijzigingen sindsdien, anders zijn verschillen te verwachten.
param(
    [string[]]$Boards = @('B01', 'B02', 'B03', 'B04', 'B05', 'B06', 'B07', 'B08')
)
$ErrorActionPreference = 'Stop'
$extras = $PSScriptRoot
$script = Join-Path $extras 'CppcheckBijwerken.ps1'
$lokale = Join-Path $extras 'LokalePaden.cmd'
$domeinen = @('Data', 'Extenders', 'GedeeldeBus', 'Input', 'Screen', 'Sensoren', 'Sturingen', 'Tools', 'Foutinjecties')
$Boards = @($Boards | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim().ToUpperInvariant() } | Where-Object { $_ })

# Dezelfde samenvoegcode als Cppcheck_ALL_BOARD.ps1, letterlijk daaruit geladen.
$ast = [System.Management.Automation.Language.Parser]::ParseFile((Join-Path $extras 'Cppcheck_ALL_BOARD.ps1'), [ref]$null, [ref]$null)
foreach ($naam in @('utf8', 'voegDelenSamen')) {
    $toewijzing = $ast.Find({ param($a) $a -is [System.Management.Automation.Language.AssignmentStatementAst] -and $a.Left.Extent.Text -eq ('$' + $naam) }, $false)
    if (-not $toewijzing) { throw "Samenvoegcode niet gevonden in Cppcheck_ALL_BOARD.ps1: $naam" }
    Invoke-Expression $toewijzing.Extent.Text
}

$regels = @(& $env:ComSpec /d /c "call `"$lokale`" >nul && set" 2>&1)
if ($LASTEXITCODE -ne 0) { throw 'LokalePaden.cmd kan niet worden ingelezen.' }
foreach ($regel in $regels) {
    if ($regel -match '^(CCPCHECK_DATA_PATH|CLI_PATH|CPPCHECK_PATH)=(.*)$') { [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2], 'Process') }
}
if (-not $env:CCPCHECK_DATA_PATH) { throw 'CCPCHECK_DATA_PATH ontbreekt in LokalePaden.cmd.' }
$release = @(Get-Content -LiteralPath (Join-Path (Split-Path -Parent $extras) 'library.properties') -Encoding UTF8 |
    Where-Object { $_ -match '^version\s*=' } | ForEach-Object { ($_ -replace '^version\s*=\s*', '').Trim() })
if ($release.Count -ne 1) { throw 'library.properties moet precies één version-regel bevatten.' }
$releasemap = Join-Path (Join-Path $env:CCPCHECK_DATA_PATH 'release') $release[0]
$snapshots = Join-Path (Join-Path $env:CCPCHECK_DATA_PATH 'snapshots') 'Gewoon'

# Vingerafdruk van alles wat dit script niet mag wijzigen: boarddatabase, Board.csv en de snapshotbestanden van dat board.
$vingerafdrukGegevens = {
    param([string]$Board, [object[]]$Rijen)
    @(
        foreach ($pad in @((Join-Path (Join-Path (Join-Path $releasemap 'database') $Board) 'compile_commands.json'), (Join-Path (Join-Path (Join-Path $releasemap 'rapporten') $Board) 'Board.csv'))) {
            $pad + ':' + (Get-FileHash -LiteralPath $pad -Algorithm SHA256).Hash
        }
        foreach ($rij in $Rijen) {
            foreach ($naam in @('metadata.json', 'compile_commands.json')) {
                $pad = Join-Path (Join-Path $snapshots $rij.Hash) $naam
                $bestand = Get-Item -LiteralPath $pad -ErrorAction SilentlyContinue
                if ($bestand) { $pad + ':' + (Get-FileHash -LiteralPath $pad -Algorithm SHA256).Hash + ':' + $bestand.LastWriteTimeUtc.Ticks } else { $pad + ':ONTBREEKT' }
            }
        }
    ) -join "`n"
}
# Eerste verschillende byte, met wat tekst errond, voor de diagnose.
$eersteVerschil = {
    param([string]$A, [string]$B)
    $sa = [System.IO.File]::OpenRead($A); $sb = [System.IO.File]::OpenRead($B)
    try {
        $ba = [byte[]]::new(1048576); $bb = [byte[]]::new(1048576); $positie = [long]0
        while ($true) {
            $na = $sa.Read($ba, 0, $ba.Length); $nb = $sb.Read($bb, 0, $bb.Length)
            $n = [Math]::Min($na, $nb)
            for ($i = 0; $i -lt $n; $i++) { if ($ba[$i] -ne $bb[$i]) { return $positie + $i } }
            if ($na -ne $nb) { return $positie + $n }
            if ($na -eq 0) { return -1 }
            $positie += $n
        }
    } finally { $sa.Dispose(); $sb.Dispose() }
}
$fragment = {
    param([string]$Pad, [long]$Positie)
    $s = [System.IO.File]::OpenRead($Pad)
    try {
        $begin = [Math]::Max([long]0, $Positie - 150); [void]$s.Seek($begin, 'Begin')
        $buffer = [byte[]]::new(300); $n = $s.Read($buffer, 0, 300)
        $utf8.GetString($buffer, 0, $n)
    } finally { $s.Dispose() }
}

$resultaten = @()
foreach ($board in $Boards) {
    $start = Get-Date
    $rijen = @(Import-Csv -LiteralPath (Join-Path (Join-Path (Join-Path $releasemap 'rapporten') $board) 'Board.csv') -Encoding UTF8)
    $bestaand = Join-Path (Join-Path (Join-Path $releasemap 'database') $board) 'compile_commands.json'
    if ($rijen.Count -eq 0 -or -not (Test-Path -LiteralPath $bestaand -PathType Leaf)) { throw "Board.csv of boarddatabase ontbreekt voor $board." }
    Write-Host "`n=== $board | $($rijen[0].Fqbn) | $($rijen[0].Board) | $($rijen.Count) configuraties ===" -ForegroundColor Cyan
    $voor = & $vingerafdrukGegevens $board $rijen
    $tijdelijk = Join-Path $env:TEMP ('GA_Vergelijk_' + $board + '_' + [guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $tijdelijk -Force | Out-Null
    $deelmappen = @()
    foreach ($domein in $domeinen) {
        $hashes = @($rijen | Where-Object { $_.Domein -eq $domein } | Select-Object -ExpandProperty Hash -Unique)
        if ($hashes.Count -eq 0) { continue }
        $deelmap = Join-Path $tijdelijk $domein
        New-Item -ItemType Directory -Path $deelmap -Force | Out-Null
        Write-Host "[$board] deeldatabase $domein : $($hashes.Count) configuraties"
        & $script -Finalize -ProefHashes ($hashes -join ',') -OutputDatabase (Join-Path $deelmap 'compile_commands.json') -Sleutelbestand (Join-Path $deelmap 'sleutels.txt') *>&1 |
            Tee-Object -FilePath (Join-Path $tijdelijk ("Database_$domein.log")) | Out-Null
        if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath (Join-Path $deelmap 'compile_commands.json') -PathType Leaf)) { throw "Deeldatabase mislukt: $board | $domein. Zie $tijdelijk" }
        $deelmappen += $deelmap
    }
    $nieuw = Join-Path $tijdelijk 'compile_commands.json'
    $aantal = & $voegDelenSamen $deelmappen $nieuw
    $gelijk = (Get-FileHash -LiteralPath $nieuw -Algorithm SHA256).Hash -eq (Get-FileHash -LiteralPath $bestaand -Algorithm SHA256).Hash
    $na = & $vingerafdrukGegevens $board $rijen
    $ongewijzigd = ($voor -ceq $na)
    $duur = (Get-Date) - $start
    if ($gelijk) {
        Write-Host "[$board] GELIJK: byte voor byte, $aantal compileropdrachten, $('{0:hh\:mm\:ss}' -f $duur)." -ForegroundColor Green
        Remove-Item -LiteralPath $tijdelijk -Recurse -Force
    } else {
        $positie = & $eersteVerschil $bestaand $nieuw
        Write-Host "[$board] VERSCHIL vanaf byte $positie. Tijdelijke map behouden: $tijdelijk" -ForegroundColor Red
        Write-Host "  bestaand: $(& $fragment $bestaand $positie)"
        Write-Host "  nieuw   : $(& $fragment $nieuw $positie)"
    }
    if (-not $ongewijzigd) { Write-Host "[$board] LET OP: bestaande gegevens veranderden tijdens de vergelijking. Liep er intussen een andere run?" -ForegroundColor Red }
    $resultaten += [pscustomobject]@{ Board = $board; Configuraties = $rijen.Count; Compileropdrachten = $aantal; Gelijk = $gelijk; GegevensOngewijzigd = $ongewijzigd; Duur = ('{0:hh\:mm\:ss}' -f $duur) }
}
Write-Host "`n=== RESULTAAT ===" -ForegroundColor Cyan
$resultaten | Format-Table -AutoSize | Out-Host
if (@($resultaten | Where-Object { -not $_.Gelijk -or -not $_.GegevensOngewijzigd }).Count -gt 0) { exit 1 }
Write-Host 'Alle gevraagde boards gelijk en je bestaande gegevens ongewijzigd.' -ForegroundColor Green
