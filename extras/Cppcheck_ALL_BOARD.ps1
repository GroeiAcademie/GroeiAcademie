# Versie: C55_49CA
# Volledige Cppcheck-controle van de bestaande negen gewone testdomeinen.
# Acht boardconfiguraties in acht Windows Terminal-tabs. Geen bestaande scripts wijzigen.
param(
    [switch]$Child,
    [string]$Resultaatmap,
    # Aantal overgeslagen configuraties per board en per domein dat elke run volledig opnieuw gecompileerd en vergeleken wordt. 0 = uit.
    [ValidateRange(0, 1000)]
    [int]$SteekproefPerDomein = 1,
    # Bewust doorgaan met snapshots waarvan de bouwomgeving niet bewezen is. Het resultaat heet dan ONBEWEZEN.
    [switch]$BouwomgevingAanvaarden,
    # De onbewezen configuraties van deze domeinen opnieuw compileren. Alle = alle domeinen.
    [string[]]$SnapshotsHerbouwen = @(),
    # Boardtab die uitsluitend de steekproef uitvoert, voor een board dat verder volledig hergebruikt wordt.
    [switch]$AlleenSteekproef,
    # Het mailwachtwoord één keer veilig bewaren in Windows Referentiebeheer (via CppcheckMailWachtwoordInstellen.cmd).
    [switch]$MailWachtwoordInstellen
)

Clear-Host
$ErrorActionPreference = 'Stop'
$extras = $PSScriptRoot
$script = Join-Path $extras 'CppcheckBijwerken.ps1'
$lokale = Join-Path $extras 'LokalePaden.cmd'
$domeinen = @('Data', 'Extenders', 'GedeeldeBus', 'Input', 'Screen', 'Sensoren', 'Sturingen', 'Tools', 'Foutinjecties')
$cppcheckArgumenten = @('--platform=unix32', '--enable=all', '--check-level=exhaustive', '--inline-suppr', '--xml', '--xml-version=2')
$bronExtensies = @('.ino', '.pde', '.h', '.hh', '.hpp', '.hxx', '.cpp', '.c', '.cc', '.cxx', '.tpp', '.ipp', '.inc')
$utf8 = [System.Text.UTF8Encoding]::new($false)
# LokalePaden.cmd telt alleen mee met de regels die iets instellen. Commentaar, lege regels en MAIL_-regels tellen niet mee.
$lokalePadenHash = {
    $regels = @([System.IO.File]::ReadAllLines($lokale, $utf8) | ForEach-Object { $_.Trim() } |
        Where-Object { $_ -and $_ -notmatch '^(::|rem(\s|$))' -and $_ -notmatch '^set\s+"?MAIL_' })
    [BitConverter]::ToString(([System.Security.Cryptography.SHA256]::Create()).ComputeHash($utf8.GetBytes($regels -join "`n"))).Replace('-', '')
}

# Melding per mail. Van en naar support@groeiacademie.be via mail.groeiacademie.be, poort 587, STARTTLS met certificaatcontrole.
# Het wachtwoord staat versleuteld in Windows Referentiebeheer (item GROEI-ACADEMIE-mail), nooit in een bestand, logboek of op het scherm.
# Een mislukte mail stopt de run nooit; de reden komt in Tijden.log.
if (-not ('GaReferentiebeheer' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class GaReferentiebeheer {
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    private struct CREDENTIAL {
        public int Flags; public int Type; public string TargetName; public string Comment;
        public System.Runtime.InteropServices.ComTypes.FILETIME LastWritten;
        public int CredentialBlobSize; public IntPtr CredentialBlob; public int Persist;
        public int AttributeCount; public IntPtr Attributes; public string TargetAlias; public string UserName;
    }
    [DllImport("advapi32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern bool CredRead(string target, int type, int flags, out IntPtr credential);
    [DllImport("advapi32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern bool CredWrite(ref CREDENTIAL credential, int flags);
    [DllImport("advapi32.dll")]
    private static extern void CredFree(IntPtr credential);
    public static string Lees(string target) {
        IntPtr p;
        if (!CredRead(target, 1, 0, out p)) { return null; }
        try {
            CREDENTIAL c = (CREDENTIAL)Marshal.PtrToStructure(p, typeof(CREDENTIAL));
            return Marshal.PtrToStringUni(c.CredentialBlob, c.CredentialBlobSize / 2);
        } finally { CredFree(p); }
    }
    public static void Schrijf(string target, string gebruiker, string geheim) {
        byte[] bytes = System.Text.Encoding.Unicode.GetBytes(geheim);
        CREDENTIAL c = new CREDENTIAL();
        c.Type = 1; c.TargetName = target; c.UserName = gebruiker; c.Persist = 2;
        c.CredentialBlobSize = bytes.Length;
        c.CredentialBlob = Marshal.AllocCoTaskMem(bytes.Length);
        try {
            Marshal.Copy(bytes, 0, c.CredentialBlob, bytes.Length);
            if (!CredWrite(ref c, 0)) { throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error()); }
        } finally {
            Marshal.FreeCoTaskMem(c.CredentialBlob);
            Array.Clear(bytes, 0, bytes.Length);
        }
    }
}
'@
}
$stuurMelding = {
    param([string]$Onderwerp, [string]$Tekst)
    # Het mailgesprek zelf voeren, zoals smtplib in Python: STARTTLS met certificaatcontrole en AUTH PLAIN.
    # Instellingen uit LokalePaden.cmd: MAIL_SERVER, MAIL_POORT, MAIL_AFZENDER, MAIL_ONTVANGER.
    $uitkomst = ''
    $verbinding = $null
    $kanaal = $null
    $wachtwoord = $null
    try {
        if (-not ($env:MAIL_SERVER -and $env:MAIL_POORT -and $env:MAIL_AFZENDER -and $env:MAIL_ONTVANGER)) {
            $uitkomst = 'niet verstuurd: MAIL_SERVER, MAIL_POORT, MAIL_AFZENDER of MAIL_ONTVANGER ontbreekt in LokalePaden.cmd'
        } else {
            $wachtwoord = [GaReferentiebeheer]::Lees('GROEI-ACADEMIE-mail')
            if (-not $wachtwoord) {
                $uitkomst = 'niet verstuurd: geen mailwachtwoord ingesteld (CppcheckMailWachtwoordInstellen.cmd)'
            } else {
                $lees = {
                    param($Lezer)
                    $regels = @()
                    do {
                        $regel = $Lezer.ReadLine()
                        if ($null -eq $regel) { throw 'verbinding door de mailserver verbroken' }
                        $regels += $regel
                    } while ($regel.Length -ge 4 -and $regel[3] -eq '-')
                    $regels
                }
                $opdracht = {
                    param($Schrijver, $Lezer, [string]$Regel, [string[]]$Verwacht, [string]$Stap)
                    if ($Regel) { $Schrijver.Write($Regel + "`r`n"); $Schrijver.Flush() }
                    $antwoord = @(& $lees $Lezer)
                    if ($antwoord[-1].Length -lt 3 -or $antwoord[-1].Substring(0, 3) -notin $Verwacht) { throw ($Stap + ': ' + ($antwoord -join ' | ')) }
                    $antwoord
                }
                $verbinding = [System.Net.Sockets.TcpClient]::new()
                $poging = $verbinding.BeginConnect($env:MAIL_SERVER, [int]$env:MAIL_POORT, $null, $null)
                if (-not $poging.AsyncWaitHandle.WaitOne(30000)) { throw "geen verbinding met $($env:MAIL_SERVER):$($env:MAIL_POORT) binnen 30 s" }
                $verbinding.EndConnect($poging)
                $verbinding.ReceiveTimeout = 30000
                $verbinding.SendTimeout = 30000
                $kanaal = $verbinding.GetStream()
                $ascii = [System.Text.Encoding]::ASCII
                $lezer = [System.IO.StreamReader]::new($kanaal, $ascii)
                $schrijver = [System.IO.StreamWriter]::new($kanaal, $ascii)
                [void](& $opdracht $schrijver $lezer '' @('220') 'begroeting')
                [void](& $opdracht $schrijver $lezer ('EHLO ' + [System.Net.Dns]::GetHostName()) @('250') 'EHLO')
                [void](& $opdracht $schrijver $lezer 'STARTTLS' @('220') 'STARTTLS')
                # Certificaatcontrole van Windows: keten en servernaam. Een ongeldig certificaat breekt het versturen af.
                $beveiligd = [System.Net.Security.SslStream]::new($kanaal, $false)
                $beveiligd.AuthenticateAsClient($env:MAIL_SERVER, $null, [System.Security.Authentication.SslProtocols]::Tls12, $true)
                $kanaal = $beveiligd
                $lezer = [System.IO.StreamReader]::new($kanaal, $ascii)
                $schrijver = [System.IO.StreamWriter]::new($kanaal, $ascii)
                $mogelijkheden = @(& $opdracht $schrijver $lezer ('EHLO ' + [System.Net.Dns]::GetHostName()) @('250') 'EHLO na STARTTLS')
                $aanmelden = @($mogelijkheden | Where-Object { $_ -match '^250[- ]AUTH[ =]' }) -join ' '
                $sleutel = [Convert]::ToBase64String([System.Text.Encoding]::UTF8.GetBytes("`0" + $env:MAIL_AFZENDER + "`0" + $wachtwoord))
                try {
                    [void](& $opdracht $schrijver $lezer ('AUTH PLAIN ' + $sleutel) @('235') 'aanmelden')
                } catch {
                    throw ($_.Exception.Message + ' | aangeboden door de server: ' + $(if ($aanmelden) { $aanmelden } else { 'geen AUTH' }))
                } finally {
                    $sleutel = $null
                }
                [void](& $opdracht $schrijver $lezer ('MAIL FROM:<' + $env:MAIL_AFZENDER + '>') @('250') 'afzender')
                [void](& $opdracht $schrijver $lezer ('RCPT TO:<' + $env:MAIL_ONTVANGER + '>') @('250', '251') 'ontvanger')
                [void](& $opdracht $schrijver $lezer 'DATA' @('354') 'DATA')
                $inhoud = $Tekst + "`r`n`r`nComputer: " + $env:COMPUTERNAME + "`r`nTijd: " + (Get-Date).ToString('yyyy-MM-dd HH:mm:ss')
                $bericht = @(
                    'From: ' + $env:MAIL_AFZENDER
                    'To: ' + $env:MAIL_ONTVANGER
                    'Subject: =?utf-8?B?' + [Convert]::ToBase64String([System.Text.Encoding]::UTF8.GetBytes($Onderwerp)) + '?='
                    'Date: ' + [DateTime]::UtcNow.ToString('ddd, dd MMM yyyy HH:mm:ss', [System.Globalization.CultureInfo]::InvariantCulture) + ' +0000'
                    'MIME-Version: 1.0'
                    'Content-Type: text/plain; charset=utf-8'
                    'Content-Transfer-Encoding: base64'
                    ''
                ) + @([regex]::Matches([Convert]::ToBase64String([System.Text.Encoding]::UTF8.GetBytes($inhoud)), '.{1,76}') | ForEach-Object { $_.Value }) + @('.')
                [void](& $opdracht $schrijver $lezer ($bericht -join "`r`n") @('250') 'versturen')
                try { [void](& $opdracht $schrijver $lezer 'QUIT' @('221') 'afsluiten') } catch { }
                $uitkomst = 'verstuurd'
            }
        }
    } catch {
        $uitkomst = 'mislukt: ' + $_.Exception.GetBaseException().Message
    } finally {
        $wachtwoord = $null
        if ($null -ne $kanaal) { $kanaal.Dispose() }
        if ($null -ne $verbinding) { $verbinding.Dispose() }
    }
    if ($tijdenlog) { try { & $schrijfTijd $tijdenlog "Mail | $Onderwerp | $uitkomst" } catch { } } else { Write-Host "Mail | $Onderwerp | $uitkomst" }
}
# De mailinstellingen uit LokalePaden.cmd, zodat ook het instellen van het wachtwoord en de proefmail ze kennen.
$lokaleMail = { foreach ($regel in @(& $env:ComSpec /d /c "call `"$lokale`" >nul && set" 2>&1)) { if ([string]$regel -match '^(MAIL_SERVER|MAIL_POORT|MAIL_AFZENDER|MAIL_ONTVANGER)=(.*)$') { [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2], 'Process') } } }
if ($MailWachtwoordInstellen) {
    & $lokaleMail
    if (-not $env:MAIL_AFZENDER) { Write-Host 'MAIL_AFZENDER ontbreekt in LokalePaden.cmd. Vul eerst MAIL_SERVER, MAIL_POORT, MAIL_AFZENDER en MAIL_ONTVANGER in.' -ForegroundColor Red; exit 1 }
    $invoer = Read-Host ('Wachtwoord van ' + $env:MAIL_AFZENDER) -AsSecureString
    $bstr = [System.Runtime.InteropServices.Marshal]::SecureStringToBSTR($invoer)
    try {
        [GaReferentiebeheer]::Schrijf('GROEI-ACADEMIE-mail', $env:MAIL_AFZENDER, [System.Runtime.InteropServices.Marshal]::PtrToStringBSTR($bstr))
    } finally {
        [System.Runtime.InteropServices.Marshal]::ZeroFreeBSTR($bstr)
    }
    Write-Host 'Wachtwoord bewaard in Windows Referentiebeheer onder GROEI-ACADEMIE-mail. Proefmail versturen...'
    & $stuurMelding 'Cppcheck proefmail' 'De mail vanaf deze server werkt.'
    exit 0
}

# Begin- en eindtijd per fase en per domein, op het scherm en in Tijden.log.
$schrijfTijd = {
    param([string]$Logbestand, [string]$Tekst)
    $regel = (Get-Date).ToString('yyyy-MM-dd HH:mm:ss') + ' | ' + $Tekst
    Write-Host $regel -ForegroundColor DarkGray
    if ($Logbestand) { Add-Content -LiteralPath $Logbestand -Value $regel -Encoding UTF8 }
}
$tekstHash = {
    param([string]$Tekst)
    $sha = [System.Security.Cryptography.SHA256]::Create()
    try { -join ($sha.ComputeHash($utf8.GetBytes($Tekst)) | ForEach-Object { $_.ToString('x2') }) } finally { $sha.Dispose() }
}

# Een deeldatabase is alleen geldig als de status overeenkomt met de vingerafdruk én met de echte bestanden op schijf.
$controleerDeel = {
    param([string]$Deelmap, [string]$Vingerafdruk)
    $statuspad = Join-Path $Deelmap 'status.txt'
    $deeldatabase = Join-Path $Deelmap 'compile_commands.json'
    $sleutels = Join-Path $Deelmap 'sleutels.txt'
    if (-not (Test-Path -LiteralPath $statuspad -PathType Leaf) -or -not (Test-Path -LiteralPath $deeldatabase -PathType Leaf) -or
        -not (Test-Path -LiteralPath $sleutels -PathType Leaf)) { return $false }
    $status = @(Get-Content -LiteralPath $statuspad -Encoding UTF8)
    return ($status.Count -ge 4 -and $status[0] -eq 'OK' -and $status[1] -eq $Vingerafdruk -and
        $status[2] -eq (Get-FileHash -LiteralPath $deeldatabase -Algorithm SHA256).Hash -and
        $status[3] -eq (Get-FileHash -LiteralPath $sleutels -Algorithm SHA256).Hash)
}
# Vingerafdruk van een deeldatabase: domeincontext, Arduino-installatie en per configuratie grootte en schrijftijd van de snapshotbestanden.
$berekenDeelvingerafdruk = {
    param([string]$Domeincontext, [string]$Installatie, [string[]]$Hashes, [string]$Snapshotbasis)
    & $tekstHash ((@(
        'Domeincontext:' + $Domeincontext
        'Installatie:' + $Installatie
        'Framework:' + (Split-Path -Parent $extras)
        foreach ($hash in @($Hashes | Sort-Object)) {
            $regel = $hash
            foreach ($naam in @('metadata.json', 'compile_commands.json')) {
                $bestand = Get-Item -LiteralPath (Join-Path (Join-Path $Snapshotbasis $hash) $naam) -ErrorAction SilentlyContinue
                $regel += if ($bestand) { ':' + $bestand.Length + ':' + $bestand.LastWriteTimeUtc.Ticks } else { ':ONTBREEKT' }
            }
            $regel
        }
    )) -join "`n")
}
# De samenstelling van de boarddatabase volgt uit de hashes van de deeldatabases, in de vaste domeinvolgorde.
$berekenSamenstelling = {
    param([object[]]$Delen)
    & $tekstHash ((@($Delen | ForEach-Object {
        $status = @(Get-Content -LiteralPath (Join-Path $_.Deelmap 'status.txt') -Encoding UTF8)
        # De hash van de deeldatabase én van sleutels.txt, want de sleutels bepalen volgorde en ontdubbeling.
        (Split-Path -Leaf $_.Deelmap) + ':' + $status[2] + ':' + $status[3]
    })) -join "`n")
}
$controleerSamenstelling = {
    param([string]$Boardmap, [object[]]$Delen)
    if ($Delen.Count -eq 0) { return $false }
    foreach ($deel in $Delen) {
        if (-not (& $controleerDeel $deel.Deelmap $deel.Vingerafdruk)) { return $false }
    }
    $statuspad = Join-Path $Boardmap 'samenstelling.txt'
    $boarddatabase = Join-Path $Boardmap 'compile_commands.json'
    if (-not (Test-Path -LiteralPath $statuspad -PathType Leaf) -or -not (Test-Path -LiteralPath $boarddatabase -PathType Leaf)) { return $false }
    $status = @(Get-Content -LiteralPath $statuspad -Encoding UTF8)
    return ($status.Count -ge 3 -and $status[0] -eq 'OK' -and $status[1] -eq (& $berekenSamenstelling $Delen) -and
        $status[2] -eq (Get-FileHash -LiteralPath $boarddatabase -Algorithm SHA256).Hash)
}
# Veilig wegschrijven: eerst een tijdelijk bestand, daarna vervangen.
$schrijfVeilig = {
    param([string]$Pad, [string[]]$Regels)
    $tijdelijk = $Pad + '.' + [guid]::NewGuid().ToString('N') + '.tmp'
    [System.IO.File]::WriteAllLines($tijdelijk, $Regels, $utf8)
    if (Test-Path -LiteralPath $Pad -PathType Leaf) {
        [System.IO.File]::Replace($tijdelijk, $Pad, [System.Management.Automation.Language.NullString]::Value)
    } else {
        [System.IO.File]::Move($tijdelijk, $Pad)
    }
}
# De deeldatabases samenvoegen in de volgorde van de configuratiehashes, met dezelfde ontdubbeling als één volledige samenvoeging.
$voegDelenSamen = {
    param([string[]]$Deelmappen, [string]$Doel)
    $tijdelijk = $Doel + '.' + [guid]::NewGuid().ToString('N') + '.tmp'
    $lezers = @()
    $writer = $null
    $aantal = 0
    try {
        foreach ($deelmap in $Deelmappen) {
            $lezer = [pscustomobject]@{
                Database = [System.IO.StreamReader]::new((Join-Path $deelmap 'compile_commands.json'), $utf8)
                Sleutels = [System.IO.StreamReader]::new((Join-Path $deelmap 'sleutels.txt'), $utf8)
                Hash = $null; Sleutel = $null; Opdracht = $null; Deelmap = $deelmap
            }
            $lezers += $lezer
            if ($lezer.Database.ReadLine() -ne '[') { throw "Deeldatabase begint niet met '[': $deelmap" }
        }
        $volgende = {
            param($Lezer)
            $regel = $Lezer.Sleutels.ReadLine()
            if ($null -eq $regel) {
                if ($Lezer.Database.ReadLine() -ne ']' -or $null -ne $Lezer.Database.ReadLine()) { throw "Deeldatabase en sleutelbestand verschillen: $($Lezer.Deelmap)" }
                $Lezer.Hash = $null
                return
            }
            $delen = $regel.Split("`t")
            $opdracht = $Lezer.Database.ReadLine()
            if ($delen.Count -ne 2 -or $null -eq $opdracht -or $opdracht -eq ']') { throw "Deeldatabase en sleutelbestand verschillen: $($Lezer.Deelmap)" }
            $Lezer.Hash = $delen[0]
            $Lezer.Sleutel = $delen[1]
            $Lezer.Opdracht = if ($opdracht.EndsWith(',')) { $opdracht.Substring(0, $opdracht.Length - 1) } else { $opdracht }
        }
        foreach ($lezer in $lezers) { & $volgende $lezer }
        $gezien = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::Ordinal)
        $bronnen = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
        $writer = [System.IO.StreamWriter]::new($tijdelijk, $false, $utf8)
        $writer.Write('[')
        while ($true) {
            $kleinste = $null
            foreach ($lezer in $lezers) {
                if ($null -eq $lezer.Hash) { continue }
                if ($null -eq $kleinste) { $kleinste = $lezer; continue }
                $vergelijking = [string]::CompareOrdinal($lezer.Hash, $kleinste.Hash)
                if ($vergelijking -eq 0 -and -not [object]::ReferenceEquals($lezer, $kleinste)) { throw "Configuratie in twee deeldatabases: $($lezer.Hash)" }
                if ($vergelijking -lt 0) { $kleinste = $lezer }
            }
            if ($null -eq $kleinste) { break }
            if ($gezien.Add($kleinste.Sleutel)) {
                if ($aantal -gt 0) { $writer.Write(',') }
                $writer.Write($kleinste.Opdracht)
                $aantal++
                $bestand = [regex]::Match($kleinste.Opdracht, '"file":"((?:[^"\\]|\\.)*)"')
                if ($bestand.Success) { [void]$bronnen.Add([regex]::Unescape($bestand.Groups[1].Value).Replace('\', '/')) }
            }
            & $volgende $kleinste
        }
        $writer.Write(']')
        $writer.Flush()
        $writer.Dispose()
        $writer = $null
        foreach ($lezer in $lezers) { $lezer.Database.Dispose(); $lezer.Sleutels.Dispose() }
        $lezers = @()
        if ($aantal -eq 0) { throw "Geen compileropdrachten in de deeldatabases voor $Doel" }
        # Dezelfde dekking als bij een volledige samenvoeging: elk src/*.cpp staat als file in de boarddatabase.
        $ontbrekend = @(Get-ChildItem -LiteralPath (Join-Path (Split-Path -Parent $extras) 'src') -Recurse -File -Filter '*.cpp' |
            Where-Object { -not $bronnen.Contains($_.FullName.Replace('\', '/')) })
        if ($ontbrekend.Count -gt 0) {
            foreach ($ontbrekendBestand in $ontbrekend) { Write-Host "[CCPCHECK_PROBLEEM] FrameWork-.cpp niet in de boarddatabase: $($ontbrekendBestand.FullName)" }
            throw "$($ontbrekend.Count) FrameWork-.cpp-bestand(en) ontbreken in de boarddatabase $Doel."
        }
        if (Test-Path -LiteralPath $Doel -PathType Leaf) {
            [System.IO.File]::Replace($tijdelijk, $Doel, [System.Management.Automation.Language.NullString]::Value)
        } else {
            [System.IO.File]::Move($tijdelijk, $Doel)
        }
        $aantal
    } finally {
        if ($null -ne $writer) { $writer.Dispose() }
        foreach ($lezer in $lezers) { $lezer.Database.Dispose(); $lezer.Sleutels.Dispose() }
        if (Test-Path -LiteralPath $tijdelijk) { Remove-Item -LiteralPath $tijdelijk -Force }
    }
}
# JSON in een vaste vorm, met de sleutels op elk niveau gesorteerd, zodat alleen inhoud telt.
$canoniekeJson = {
    param($Waarde)
    if ($null -eq $Waarde) { return 'null' }
    if ($Waarde -is [System.Management.Automation.PSCustomObject]) {
        return '{' + (@($Waarde.PSObject.Properties | Sort-Object -Property Name | ForEach-Object {
            (ConvertTo-Json -InputObject ([string]$_.Name) -Compress) + ':' + (& $canoniekeJson $_.Value)
        }) -join ',') + '}'
    }
    if ($Waarde -is [System.Collections.IEnumerable] -and $Waarde -isnot [string]) {
        return '[' + (@($Waarde | ForEach-Object { & $canoniekeJson $_ }) -join ',') + ']'
    }
    ConvertTo-Json -InputObject $Waarde -Compress
}
# Inhoudshash van een reeks bestanden. Regel per bestand: pad en SHA-256 van de inhoud.
# Met $hashcache wordt een bestand alleen opnieuw gelezen als zijn grootte of schrijftijd veranderde. De uitkomst is dezelfde als zonder cache.
$hashcache = $null
$bestandenHash = {
    param([string[]]$Bestanden)
    $sha = [System.Security.Cryptography.SHA256]::Create()
    try {
        & $tekstHash ((@($Bestanden | Sort-Object -Unique | ForEach-Object {
            $info = [System.IO.FileInfo]::new($_)
            $sleutel = [string]$info.Length + '|' + [string]$info.LastWriteTimeUtc.Ticks + '|'
            $bewaard = if ($null -ne $hashcache) { [string]$hashcache[$_] } else { '' }
            if ($bewaard -and $bewaard.StartsWith($sleutel)) {
                $_ + ':' + $bewaard.Substring($sleutel.Length)
            } else {
                $stroom = [System.IO.File]::OpenRead($_)
                try { $inhoud = [BitConverter]::ToString($sha.ComputeHash($stroom)).Replace('-', '') } finally { $stroom.Dispose() }
                if ($null -ne $hashcache) { $hashcache[$_] = $sleutel + $inhoud }
                $_ + ':' + $inhoud
            }
        })) -join "`n")
    } finally {
        $sha.Dispose()
    }
}
# Vingerafdruk van de bouwomgeving. Uitvoer [0] = volledige bouwomgeving, [1] = alleen de Arduino-installatie.
# Volledig: #-regels in src, LokalePaden.cmd en de installatie. Installatie: arduino-cli, geïnstalleerde boardpakketten en bibliotheken,
# CLI-instellingen, en op inhoud: alle bestanden in de bibliotheekmappen, in cores en variants, platform.txt, boards.txt en de .local.txt-varianten,
# en de vereiste toolmappen (installed.json en ctags). Niets uit de snapshots, zodat een herbouw de vingerafdruk niet verandert.
$bouwomgevingLezen = {
    param([string]$Logbestand)
    $framework = Split-Path -Parent $extras
    $begin = Get-Date
    $cliJson = {
        param([string]$Opdracht)
        $oudeErrorActionPreference = $ErrorActionPreference
        try {
            $ErrorActionPreference = 'Continue'
            $uitvoer = @(& $env:CLI_PATH @($Opdracht.Split(' ') + @('--json')) 2>&1 | ForEach-Object { [string]$_ }) -join "`n"
            if ($LASTEXITCODE -ne 0) { throw "arduino-cli $Opdracht --json mislukt: $uitvoer" }
        } finally {
            $ErrorActionPreference = $oudeErrorActionPreference
        }
        ConvertFrom-Json -InputObject $uitvoer
    }
    $kern = & $cliJson 'core list'
    $bibliotheken = & $cliJson 'lib list'
    $configuratie = & $cliJson 'config dump'
    # Alleen geïnstalleerde versies tellen, niet 'de nieuwste beschikbare' uit de index.
    $platformen = @(
        foreach ($platform in @(if ($kern.PSObject.Properties['platforms']) { $kern.platforms } else { $kern })) {
            if ($null -eq $platform) { continue }
            $versie = if ($platform.PSObject.Properties['installed_version']) { $platform.installed_version } else { $platform.installed }
            [pscustomobject]@{ Id = [string]$platform.id; Versie = [string]$versie }
        }
    )
    $instellingen = if ($configuratie.PSObject.Properties['config']) { $configuratie.config } else { $configuratie }
    $datamap = [string]$instellingen.directories.data
    if (-not $datamap) { $datamap = [string](& $cliJson 'config get directories.data') }
    $gebruikersmap = [string]$instellingen.directories.user
    if (-not $gebruikersmap) { $gebruikersmap = [string](& $cliJson 'config get directories.user') }
    $ingebouwd = if ($instellingen.directories -and $instellingen.directories.PSObject.Properties['builtin'] -and $instellingen.directories.builtin.PSObject.Properties['libraries']) { [string]$instellingen.directories.builtin.libraries } else { '' }
    if (-not $datamap -or -not (Test-Path -LiteralPath $datamap -PathType Container)) { throw "Datamap van arduino-cli niet gevonden via config dump: '$datamap'" }
    $alleBestanden = { param([string]$Map) if (Test-Path -LiteralPath $Map -PathType Container) { [System.IO.Directory]::EnumerateFiles($Map, '*', [System.IO.SearchOption]::AllDirectories) } }

    $platformmappen = @(foreach ($platform in $platformen) {
        $pakketId = $platform.Id.Split(':')
        $platformmap = [System.IO.Path]::Combine($datamap, 'packages', $pakketId[0], 'hardware', $pakketId[1], $platform.Versie)
        if (-not (Test-Path -LiteralPath $platformmap -PathType Container)) { throw "Boardpakket $($platform.Id) $($platform.Versie) niet gevonden: $platformmap" }
        [pscustomobject]@{ Id = $platform.Id; Versie = $platform.Versie; Map = $platformmap }
    })
    # Bibliotheken: sketchbook, ingebouwd en per boardpakket; alle bestanden, zonder uitzondering, op inhoud.
    $bibliotheekmappen = @(@((Join-Path $gebruikersmap 'libraries'), $ingebouwd) + @($platformmappen | ForEach-Object { Join-Path $_.Map 'libraries' }) | Where-Object { $_ })
    # De eigen map GroeiAcademie telt niet mee. De #-regels in src en de sketches worden apart bewaakt; de rest bepaalt de compileeropdrachten niet.
    $eigenMap = $framework.TrimEnd('\', '/') + [System.IO.Path]::DirectorySeparatorChar
    $bibliotheekbestanden = @(@(foreach ($map in $bibliotheekmappen) { & $alleBestanden $map }) | Where-Object { -not $_.StartsWith($eigenMap, [System.StringComparison]::OrdinalIgnoreCase) })
    $bibliotheekHash = & $bestandenHash $bibliotheekbestanden
    $tussen = Get-Date
    if ($Logbestand) { & $schrijfTijd $Logbestand ("Bouwomgeving | bibliotheken | $($bibliotheekbestanden.Count) bestanden | {0:n1} s" -f ($tussen - $begin).TotalSeconds) }
    # Boardpakketten: cores en variants (alle bestanden) en de instellingsbestanden.
    $pakketbestanden = @(foreach ($platform in $platformmappen) {
        foreach ($naam in @('platform.txt', 'boards.txt', 'platform.local.txt', 'boards.local.txt')) {
            $pad = Join-Path $platform.Map $naam
            if (Test-Path -LiteralPath $pad -PathType Leaf) { $pad }
        }
        foreach ($sub in @('cores', 'variants')) { & $alleBestanden (Join-Path $platform.Map $sub) }
    })
    $pakketHash = & $bestandenHash $pakketbestanden
    $tussen2 = Get-Date
    if ($Logbestand) { & $schrijfTijd $Logbestand ("Bouwomgeving | boardpakketten | $($pakketbestanden.Count) bestanden | {0:n1} s" -f ($tussen2 - $tussen).TotalSeconds) }
    # Tools: uit installed.json van elk boardpakket (huidige installatie), plus ctags.
    # De tools die de huidige installatie vereist. Ontbreekt er een, dan stopt de run, ook bij een aanvaarde bouwomgeving.
    $vereisteToolmappen = [System.Collections.Generic.List[string]]::new()
    foreach ($platform in $platformmappen) {
        $installatiebestand = Join-Path $platform.Map 'installed.json'
        if (-not (Test-Path -LiteralPath $installatiebestand -PathType Leaf)) { throw "Tools van boardpakket $($platform.Id) niet te bepalen: installed.json ontbreekt in $($platform.Map)" }
        $geinstalleerd = ConvertFrom-Json -InputObject ([System.IO.File]::ReadAllText($installatiebestand, $utf8))
        # Alleen het onderdeel van exact dit boardpakket: leverancier, architectuur en geïnstalleerde versie.
        $pakketId = $platform.Id.Split(':')
        $onderdelen = @(foreach ($pakket in @($geinstalleerd.packages | Where-Object { $null -ne $_ -and [string]$_.name -eq $pakketId[0] })) {
            @($pakket.platforms | Where-Object { $null -ne $_ -and [string]$_.architecture -eq $pakketId[1] -and [string]$_.version -eq $platform.Versie })
        })
        if ($onderdelen.Count -ne 1) { throw "Tools van boardpakket $($platform.Id) $($platform.Versie) niet te bepalen: $($onderdelen.Count) overeenkomende onderdelen in $installatiebestand, verwacht 1." }
        $tools = @($onderdelen[0].toolsDependencies | Where-Object { $null -ne $_ })
        if ($tools.Count -eq 0) { throw "Tools van boardpakket $($platform.Id) $($platform.Versie) niet te bepalen: geen toolsDependencies in $installatiebestand." }
        foreach ($tool in $tools) {
            if (-not $tool.packager -or -not $tool.name -or -not $tool.version) { throw "Onvolledige toolafhankelijkheid voor boardpakket $($platform.Id) in $installatiebestand." }
            $vereisteToolmappen.Add([System.IO.Path]::Combine($datamap, 'packages', [string]$tool.packager, 'tools', [string]$tool.name, [string]$tool.version))
        }
    }
    foreach ($ctags in @(Get-ChildItem -LiteralPath ([System.IO.Path]::Combine($datamap, 'packages', 'builtin', 'tools', 'ctags')) -Directory -ErrorAction SilentlyContinue)) { $vereisteToolmappen.Add($ctags.FullName) }
    if (@($vereisteToolmappen | Where-Object { $_ -like '*ctags*' }).Count -eq 0) { throw "Vereiste tool ctags ontbreekt in $([System.IO.Path]::Combine($datamap, 'packages', 'builtin', 'tools', 'ctags'))" }
    foreach ($map in $vereisteToolmappen) {
        if (-not (Test-Path -LiteralPath $map -PathType Container)) { throw "Vereiste toolmap ontbreekt: $map" }
    }
    $toolregels = @(foreach ($map in @($vereisteToolmappen | Sort-Object -Unique)) {
        $map + ':' + (& $bestandenHash @(& $alleBestanden $map))
    })
    if ($Logbestand) { & $schrijfTijd $Logbestand ("Bouwomgeving | tools | $(@($vereisteToolmappen | Sort-Object -Unique).Count) mappen | {0:n1} s" -f ((Get-Date) - $tussen2).TotalSeconds) }

    $installatie = & $tekstHash ((@(
        'CLI:' + (Get-FileHash -LiteralPath $env:CLI_PATH -Algorithm SHA256).Hash
        'Boardpakketten:' + (@($platformen | ForEach-Object { $_.Id + '@' + $_.Versie } | Sort-Object) -join ';')
        'Bibliotheken:' + (@(@(if ($bibliotheken.PSObject.Properties['installed_libraries']) { $bibliotheken.installed_libraries } else { $bibliotheken }) |
            Where-Object { $null -ne $_ } | ForEach-Object { [string]$_.library.name + '@' + [string]$_.library.version + '@' + [string]$_.library.install_dir } | Sort-Object) -join ';')
        'Instellingen:' + (& $tekstHash (& $canoniekeJson $instellingen))
        'Bibliotheekbestanden:' + $bibliotheekHash
        'Boardpakketbestanden:' + $pakketHash
        $toolregels
    )) -join "`n")
    & $tekstHash ((@(
        Get-ChildItem -LiteralPath (Join-Path $framework 'src') -Recurse -File |
            Where-Object { $_.Extension -in $bronExtensies } | Sort-Object FullName | ForEach-Object {
                $_.FullName.Substring($framework.Length + 1) + ':' + (& $tekstHash ((@(
                    [regex]::Matches([System.IO.File]::ReadAllText($_.FullName, $utf8), '(?m)^[ \t]*#(?:[^\r\n]*\\\r?\n)*[^\r\n]*') | ForEach-Object { $_.Value.Replace("`r", '') }
                )) -join "`n"))
            }
        'LokalePaden:' + (& $lokalePadenHash)
        'Installatie:' + $installatie
    )) -join "`n")
    $installatie
    if ($Logbestand) { & $schrijfTijd $Logbestand ("Bouwomgeving | totaal | {0:n1} s" -f ((Get-Date) - $begin).TotalSeconds) }
}
# Een XML-commentaar ONBEWEZEN direct na de XML-declaratie zetten of weghalen. Veilig via een tijdelijk bestand.
$markeerRapport = {
    param([string]$Rapport, [string]$Reden)
    $tekst = [System.IO.File]::ReadAllText($Rapport, $utf8)
    $nieuw = [regex]::Replace($tekst, '(?m)^<!-- ONBEWEZEN:[^\r\n]*-->\r?\n', '')
    if ($Reden) {
        $regel = '<!-- ONBEWEZEN: ' + $Reden.Replace('--', '-') + ' -->'
        $einde = $nieuw.IndexOf("`n")
        if ($nieuw.StartsWith('<?xml') -and $einde -ge 0) {
            $nieuw = $nieuw.Substring(0, $einde + 1) + $regel + $(if ($nieuw.Substring(0, $einde + 1).EndsWith("`r`n")) { "`r`n" } else { "`n" }) + $nieuw.Substring($einde + 1)
        } else {
            $nieuw = $regel + "`n" + $nieuw
        }
    }
    if ($nieuw -ceq $tekst) { return }
    $tijdelijk = $Rapport + '.' + [guid]::NewGuid().ToString('N') + '.tmp'
    [System.IO.File]::WriteAllText($tijdelijk, $nieuw, $utf8)
    [xml]$controle = [System.IO.File]::ReadAllText($tijdelijk, $utf8)
    [System.IO.File]::Replace($tijdelijk, $Rapport, [System.Management.Automation.Language.NullString]::Value)
}

# Bij een opstartfout in een tab ook een statusbestand achterlaten.
try {
if (-not (Test-Path -LiteralPath $script -PathType Leaf)) { throw 'CppcheckBijwerken.ps1 ontbreekt in extras.' }
if (-not (Test-Path -LiteralPath $lokale -PathType Leaf)) { throw 'LokalePaden.cmd ontbreekt in extras.' }

# Zelfde bestaande padinstellingen als de geslaagde BOARD_PROEF, ook opnieuw in elke tab.
$regels = @(& $env:ComSpec /d /c "call `"$lokale`" >nul && set" 2>&1)
if ($LASTEXITCODE -ne 0) { throw 'LokalePaden.cmd kan niet worden ingelezen.' }
foreach ($regel in $regels) {
    if ($regel -match '^(CCPCHECK_DATA_PATH|CLI_PATH|CPPCHECK_PATH|MAIL_SERVER|MAIL_POORT|MAIL_AFZENDER|MAIL_ONTVANGER)=(.*)$') {
        [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2], 'Process')
    }
}
foreach ($naam in @('CCPCHECK_DATA_PATH', 'CLI_PATH', 'CPPCHECK_PATH')) {
    if (-not [Environment]::GetEnvironmentVariable($naam, 'Process')) { throw "Bestaande instelling ontbreekt: $naam" }
}
if (-not (Test-Path -LiteralPath $env:CLI_PATH -PathType Leaf)) {
    if (Test-Path -LiteralPath ($env:CLI_PATH + '.exe') -PathType Leaf) { $env:CLI_PATH += '.exe' }
    else { throw "Arduino CLI ontbreekt: $env:CLI_PATH" }
}
if (-not (Test-Path -LiteralPath $env:CPPCHECK_PATH -PathType Leaf)) { throw "Cppcheck ontbreekt: $env:CPPCHECK_PATH" }
$opslag = Join-Path $env:CCPCHECK_DATA_PATH 'snapshots'
# Eén resultatenmap en cache per versie; de waarde komt uitsluitend uit library.properties.
$release = @(Get-Content -LiteralPath (Join-Path (Split-Path -Parent $extras) 'library.properties') -Encoding UTF8 |
    Where-Object { $_ -match '^version\s*=' } | ForEach-Object { ($_ -replace '^version\s*=\s*', '').Trim() })
if ($release.Count -ne 1) { throw 'library.properties moet precies één version-regel bevatten.' }
$release = $release[0]
if ($release -notmatch '^[0-9]+\.[0-9]+\.[0-9]+(?:[-+][0-9A-Za-z.-]+)?$') { throw 'Ongeldige version in library.properties.' }
} catch {
    if ($Child -and $Resultaatmap -and (Test-Path -LiteralPath $Resultaatmap -PathType Container)) {
        Set-Content -LiteralPath (Join-Path $Resultaatmap 'status.txt') -Value @('MISLUKT', $_.Exception.Message) -Encoding UTF8
    }
    throw
}

if (-not $Child) {
    # Slechts één uitvoering per release; Windows geeft het slot vrij bij procesbeëindiging.
    $uitvoeringsslot = [System.Threading.Mutex]::new($false, 'Local\GroeiAcademieAllBoards_' + $release)
    if (-not $uitvoeringsslot.WaitOne(0)) {
        $uitvoeringsslot.Dispose()
        throw "Er loopt al een Cppcheck-uitvoering voor release $release."
    }
    try {
    # Drie actuele broncontexten: snapshots, Cppcheck-analyse en beoordelingen.
    $berekenBroncontext = {
        $bestandsregels = @(
            Get-ChildItem -LiteralPath (Join-Path (Split-Path -Parent $extras) 'examples') -Recurse -File |
                Where-Object { $_.Extension -in @('.ino', '.pde', '.h', '.hh', '.hpp', '.hxx', '.cpp', '.c', '.cc', '.cxx', '.tpp', '.ipp', '.inc') } |
                Sort-Object FullName | ForEach-Object { $_.FullName + ':' + (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash }
            Get-ChildItem -LiteralPath $extras -File |
                Where-Object { $_.Name -like 'TestLibrary*.cmd' -or $_.Name -in @('CppcheckBijwerken.ps1') } |
                Sort-Object Name | ForEach-Object { $_.Name + ':' + (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash }
            'LokalePaden.cmd:' + (& $lokalePadenHash)
            'CLI:' + $env:CLI_PATH + ':' + (Get-FileHash -LiteralPath $env:CLI_PATH -Algorithm SHA256).Hash
        )
        $snapshotcontext = [BitConverter]::ToString(([System.Security.Cryptography.SHA256]::Create()).ComputeHash(
            [System.Text.Encoding]::UTF8.GetBytes(($bestandsregels -join "`n")))).Replace('-', '').ToLowerInvariant()
        $bestandsregels = @(
            Get-ChildItem -LiteralPath (Join-Path (Split-Path -Parent $extras) 'src') -Recurse -File |
                Where-Object { $_.Extension -in @('.ino', '.pde', '.h', '.hh', '.hpp', '.hxx', '.cpp', '.c', '.cc', '.cxx', '.tpp', '.ipp', '.inc') } |
                Sort-Object FullName | ForEach-Object { $_.FullName + ':' + (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash }
            'SnapshotContext:' + $snapshotcontext
            'Cppcheck:' + $env:CPPCHECK_PATH + ':' + (Get-FileHash -LiteralPath $env:CPPCHECK_PATH -Algorithm SHA256).Hash
            'CppcheckArgumenten:' + ($cppcheckArgumenten -join ' ')
            'Library:' + (Get-FileHash -LiteralPath (Join-Path (Split-Path -Parent $extras) 'library.properties') -Algorithm SHA256).Hash
        )
        $snapshotcontext
        [BitConverter]::ToString(([System.Security.Cryptography.SHA256]::Create()).ComputeHash(
            [System.Text.Encoding]::UTF8.GetBytes(($bestandsregels -join "`n")))).Replace('-', '').ToLowerInvariant()
        (Get-FileHash -LiteralPath (Join-Path $extras 'CppcheckBeoordeeld.txt') -Algorithm SHA256).Hash
    }
    $broncontextBijStart = @(& $berekenBroncontext)
    if ($broncontextBijStart.Count -ne 3) { throw 'Broncontext kan niet gecontroleerd worden.' }

    # Alleen de bestaande testlijsten lezen; hier worden nog geen builds uitgevoerd.
    $rijen = @(
        foreach ($domein in $domeinen) {
            Write-Host "[SELECTIE] $domein" -ForegroundColor Cyan
            $uitvoer = @(& powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $script -TestScript $domein -SnapshotRoot $opslag -ListHashes -Finalize 2>&1)
            if ($LASTEXITCODE -ne 0) { throw "Hashselectie mislukt voor ${domein}: $($uitvoer -join '; ')" }
            foreach ($regel in $uitvoer) {
                $delen = ([string]$regel).Trim() -split '\|', 4
                if ($delen.Count -ne 4 -or $delen[0] -notmatch '^[0-9a-f]{64}$') {
                    throw "Ongeldige configuratieregel voor ${domein}: $regel"
                }
                [pscustomobject]@{
                    Domein = $domein
                    Hash = $delen[0]
                    Ino = $delen[1]
                    Fqbn = $delen[2]
                    Board = $delen[3]
                }
            }
        }
    )
    if ($rijen.Count -eq 0) { throw 'Geen testconfiguraties gevonden. Er wordt niets gestart.' }
    # De verwachte compileerargumenten per configuratie, met dezelfde code als de compilatie.
    $verwachteArgumenten = @{}
    foreach ($domein in $domeinen) {
        $uitvoer = @(& powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $script -TestScript $domein -SnapshotRoot $opslag -ListHashes -ListArgumenten 2>&1)
        if ($LASTEXITCODE -ne 0) { throw "Compileerargumenten opvragen mislukt voor ${domein}: $($uitvoer -join '; ')" }
        foreach ($regel in $uitvoer) {
            $delen = ([string]$regel).Trim() -split '\|'
            if ($delen.Count -ne 2 -or $delen[0] -notmatch '^[0-9a-f]{64}$' -or $delen[1] -notmatch '^[0-9a-f]{64}$') { throw "Ongeldige argumentregel voor ${domein}: $regel" }
            $verwachteArgumenten[$delen[0]] = $delen[1]
        }
    }
    $rijen = @($rijen | Sort-Object -Property Hash -Unique)
    $groepen = @($rijen | Group-Object -Property { $_.Fqbn + '|' + $_.Board } | Sort-Object Name)
    $fqbnAantal = @($rijen | Select-Object -ExpandProperty Fqbn -Unique).Count
    Write-Host "Gevonden: $($rijen.Count) configuraties uit $($domeinen.Count) testdomeinen, $fqbnAantal FQBN's, $($groepen.Count) boardvarianten."
    if ($fqbnAantal -ne 7 -or $groepen.Count -ne 8) {
        throw 'Niet de verwachte zeven FQBNs en acht boardconfiguraties. Geen tabs gestart.'
    }
    if (-not (Get-Command 'wt.exe' -ErrorAction SilentlyContinue)) {
        throw 'Windows Terminal (wt.exe) ontbreekt. Geen tabs gestart.'
    }

    $basis = Join-Path $env:CCPCHECK_DATA_PATH 'release'
    $map = Join-Path (Join-Path $basis $release) 'rapporten'
    $databaseBasis = Join-Path (Join-Path $basis $release) 'database'
    New-Item -ItemType Directory -Path $map -Force | Out-Null
    New-Item -ItemType Directory -Path $databaseBasis -Force | Out-Null
    $rijen | Export-Csv -LiteralPath (Join-Path $map 'Selectie.csv') -NoTypeInformation -Encoding UTF8
    Write-Host "Resultatenmap: $map"
    $tijdenlog = Join-Path $map 'Tijden.log'
    Add-Content -LiteralPath $tijdenlog -Value '' -Encoding UTF8
    & $schrijfTijd $tijdenlog "Run start | $($rijen.Count) configuraties | steekproef $SteekproefPerDomein per board en per domein"
    # Nieuwe release zonder aanvaarde bouwomgeving: de bouwomgeving, de hashcache en de databases van de vorige release overnemen. De gewone controles beslissen daarna wat geldig blijft.
    if (-not (Test-Path -LiteralPath (Join-Path $map 'Bouwomgeving.txt') -PathType Leaf) -and @(Get-ChildItem -LiteralPath $databaseBasis -Force).Count -eq 0) {
        $vorigeBouwomgevingPad = @(Get-ChildItem -LiteralPath $basis -Directory | Where-Object { $_.Name -ne $release } |
            ForEach-Object { Get-Item -LiteralPath (Join-Path (Join-Path $_.FullName 'rapporten') 'Bouwomgeving.txt') -ErrorAction SilentlyContinue } |
            Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1)
        if ($vorigeBouwomgevingPad.Count -eq 1) {
            $vorigeReleaseMap = Split-Path -Parent $vorigeBouwomgevingPad[0].DirectoryName
            Copy-Item -LiteralPath $vorigeBouwomgevingPad[0].FullName -Destination (Join-Path $map 'Bouwomgeving.txt')
            if (Test-Path -LiteralPath (Join-Path $vorigeBouwomgevingPad[0].DirectoryName 'Hashcache.txt') -PathType Leaf) {
                Copy-Item -LiteralPath (Join-Path $vorigeBouwomgevingPad[0].DirectoryName 'Hashcache.txt') -Destination (Join-Path $map 'Hashcache.txt')
            }
            Get-ChildItem -LiteralPath (Join-Path $vorigeReleaseMap 'database') -Force -ErrorAction SilentlyContinue | Copy-Item -Destination $databaseBasis -Recurse
            & $schrijfTijd $tijdenlog "Nieuwe release | bouwomgeving, hashcache en databases overgenomen van release $(Split-Path -Leaf $vorigeReleaseMap)"
        }
    }

    # Snapshotcontext per board en per domein. Gedeelde bestanden tellen voor elk domein mee.
    $framework = Split-Path -Parent $extras
    # Hashcache laden; na elke berekening van de vingerafdruk bewaren.
    $hashcachePad = Join-Path $map 'Hashcache.txt'
    $hashcache = @{}
    if (Test-Path -LiteralPath $hashcachePad -PathType Leaf) {
        foreach ($regel in [System.IO.File]::ReadAllLines($hashcachePad, $utf8)) {
            $delen = $regel.Split("`t")
            if ($delen.Count -eq 2) { $hashcache[$delen[0]] = $delen[1] }
        }
    }
    $bouwomgevingBijStart = @(& $bouwomgevingLezen $tijdenlog)
    & $schrijfVeilig $hashcachePad @($hashcache.GetEnumerator() | ForEach-Object { $_.Key + "`t" + $_.Value })
    $bouwomgeving = $bouwomgevingBijStart[0]
    $installatie = $bouwomgevingBijStart[1]
    $voorbeeldbestanden = @(
        Get-ChildItem -LiteralPath (Join-Path $framework 'examples') -Recurse -File |
            Where-Object { $_.Extension -in $bronExtensies } | Sort-Object FullName |
            ForEach-Object { [pscustomobject]@{ Pad = $_.FullName; Regel = $_.FullName + ':' + (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash } }
    )
    $sketchmappen = @($rijen | ForEach-Object { Split-Path -Parent (Join-Path $framework $_.Ino) } | Sort-Object -Unique)
    $regelsPerSketchmap = @{}
    foreach ($sketchmap in $sketchmappen) {
        $regelsPerSketchmap[$sketchmap] = @($voorbeeldbestanden | Where-Object {
            $_.Pad.StartsWith($sketchmap + [System.IO.Path]::DirectorySeparatorChar, [System.StringComparison]::OrdinalIgnoreCase)
        } | ForEach-Object { $_.Regel })
    }
    $gedeeldeRegels = @(
        $voorbeeldbestanden | Where-Object {
            $pad = $_.Pad
            @($sketchmappen | Where-Object { $pad.StartsWith($_ + [System.IO.Path]::DirectorySeparatorChar, [System.StringComparison]::OrdinalIgnoreCase) }).Count -eq 0
        } | ForEach-Object { 'Gedeeld:' + $_.Regel }
        foreach ($naam in @('TestLibraryCommon.cmd', 'CppcheckBijwerken.ps1')) {
            $naam + ':' + (Get-FileHash -LiteralPath (Join-Path $extras $naam) -Algorithm SHA256).Hash
        }
        'LokalePaden.cmd:' + (& $lokalePadenHash)
        'CLI:' + $env:CLI_PATH + ':' + (Get-FileHash -LiteralPath $env:CLI_PATH -Algorithm SHA256).Hash
    )
    $berekenDomeincontext = {
        param([string]$Domein, [object[]]$Boardrijen)
        $domeinrijen = @($Boardrijen | Where-Object { $_.Domein -eq $Domein })
        & $tekstHash ((@(
            $gedeeldeRegels
            'Test:' + (Get-FileHash -LiteralPath (Join-Path $extras ('TestLibrary' + $Domein + '-v2.0.0.cmd')) -Algorithm SHA256).Hash
            foreach ($sketchmap in @($domeinrijen | ForEach-Object { Split-Path -Parent (Join-Path $framework $_.Ino) } | Sort-Object -Unique)) {
                $regelsPerSketchmap[$sketchmap]
            }
            $domeinrijen | Sort-Object Hash | ForEach-Object { $_.Hash + '|' + $_.Ino + '|' + $_.Fqbn + '|' + $_.Board }
        )) -join "`n")
    }

    # De bouwomgeving tegenover de laatst aanvaarde. Onbekend of gewijzigd: stoppen, tenzij bewust aanvaard of alles herbouwd wordt.
    $bouwomgevingPad = Join-Path $map 'Bouwomgeving.txt'
    $aanvaardeBouwomgeving = if (Test-Path -LiteralPath $bouwomgevingPad -PathType Leaf) { [string]@(Get-Content -LiteralPath $bouwomgevingPad -Encoding UTF8)[0] } else { '' }
    $herbouwDomeinen = @($SnapshotsHerbouwen | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
    foreach ($waarde in $herbouwDomeinen) {
        if ($waarde -ne 'Alle' -and $waarde -notin $domeinen) { throw "Onbekend domein bij -SnapshotsHerbouwen: $waarde" }
    }
    if ('Alle' -in $herbouwDomeinen) { $herbouwDomeinen = $domeinen }
    if ($aanvaardeBouwomgeving -ne $bouwomgeving -and -not $BouwomgevingAanvaarden -and @($domeinen | Where-Object { $_ -notin $herbouwDomeinen }).Count -gt 0) {
        # Kiezen met een cijfer. Zonder iemand aan het toetsenbord: stoppen zoals voorheen.
        $keuze = ''
        if ([Environment]::UserInteractive -and -not [Console]::IsInputRedirected) {
            Write-Host ''
            Write-Host 'De bouwomgeving is onbekend of gewijzigd sinds de laatst aanvaarde run.' -ForegroundColor Yellow
            Write-Host '  1 = aanvaarden: niets opnieuw compileren, resultaat ONBEWEZEN'
            Write-Host '  2 = herbouwen: alle onbewezen configuraties opnieuw compileren (kan een etmaal of langer duren)'
            Write-Host '  3 = stoppen'
            & $stuurMelding 'Cppcheck wacht op je keuze (1, 2 of 3)' 'De bouwomgeving is onbekend of gewijzigd sinds de laatst aanvaarde run. Het script wacht in het hoofdvenster op je keuze: 1 = aanvaarden, 2 = herbouwen, 3 = stoppen.'
            do { $keuze = ([string](Read-Host 'Keuze (1, 2 of 3)')).Trim() } while ($keuze -notin @('1', '2', '3'))
        }
        if ($keuze -eq '1') {
            $BouwomgevingAanvaarden = $true
        } elseif ($keuze -eq '2') {
            $herbouwDomeinen = $domeinen
        } else {
        & $schrijfTijd $tijdenlog 'GESTOPT | bouwomgeving onbekend of gewijzigd'
        throw ('De bouwomgeving is onbekend of gewijzigd sinds de laatst aanvaarde run (#-regels in src, arduino-cli, boardpakketten, bibliotheken, CLI-instellingen of LokalePaden.cmd). ' +
            'De bestaande snapshots zijn daardoor niet bewezen. Kies bewust: -BouwomgevingAanvaarden (doorgaan, resultaat ONBEWEZEN) of -SnapshotsHerbouwen Alle (alles opnieuw compileren, kan dagen duren).')
        }
    }
    if ($BouwomgevingAanvaarden -and $aanvaardeBouwomgeving -ne $bouwomgeving) { & $schrijfTijd $tijdenlog 'Bouwomgeving bewust aanvaard | resultaat blijft ONBEWEZEN tot herbouw' }
    if ($herbouwDomeinen.Count -gt 0) { & $schrijfTijd $tijdenlog "Herbouw gevraagd | $($herbouwDomeinen -join ', ')" }
    # Onder een gewijzigde bouwomgeving is de bestaande gewone zip een historisch resultaat. Meteen hernoemen, met tijdstip.
    if ($aanvaardeBouwomgeving -ne $bouwomgeving) {
        $gewoneZip = Join-Path $map 'Cppcheck_8_Boards.zip'
        if (Test-Path -LiteralPath $gewoneZip -PathType Leaf) {
            $historischeZip = Join-Path $map ('Cppcheck_8_Boards_VORIGE_BOUWOMGEVING_' + (Get-Date).ToString('yyyyMMdd-HHmm') + '.zip')
            if (Test-Path -LiteralPath $historischeZip) { $historischeZip = Join-Path $map ('Cppcheck_8_Boards_VORIGE_BOUWOMGEVING_' + (Get-Date).ToString('yyyyMMdd-HHmmss') + '.zip') }
            Move-Item -LiteralPath $gewoneZip -Destination $historischeZip
            & $schrijfTijd $tijdenlog "Historische zip bewaard | $(Split-Path -Leaf $historischeZip)"
        }
        & $schrijfVeilig (Join-Path $map 'Onbewezen.txt') @('ONBEWEZEN: run gestart onder een gewijzigde of onbekende bouwomgeving. Het resultaat van deze run wordt aan het einde bepaald.')
    }
    $steekproefTabs = @()

    try {
        $processen = @()
        $nummer = 0
        # Status van de uitvoering bewaren, ook als Windows na deze stap herstart.
        Set-Content -LiteralPath (Join-Path $map 'status.txt') -Value @('VERZAMELEN', $broncontextBijStart[0], $broncontextBijStart[1], $broncontextBijStart[2]) -Encoding UTF8
        foreach ($groep in $groepen) {
            $nummer++
            $doelmap = Join-Path $map ('B{0:d2}' -f $nummer)
            New-Item -ItemType Directory -Path $doelmap -Force | Out-Null
            $voorbeeld = $groep.Group | Select-Object -First 1
            $groep.Group | Export-Csv -LiteralPath (Join-Path $doelmap 'Board.csv') -NoTypeInformation -Encoding UTF8
            $vorigeBoardstatus = if (Test-Path -LiteralPath (Join-Path $doelmap 'status.txt') -PathType Leaf) {
                @(Get-Content -LiteralPath (Join-Path $doelmap 'status.txt') -Encoding UTF8)
            } else { @() }
            # Per domein een snapshotcontext. Alleen domeinen waarvan de context wijzigde, gaan opnieuw door fase 1.
            $domeincontexten = @(
                foreach ($domein in $domeinen) {
                    $aantal = @($groep.Group | Where-Object { $_.Domein -eq $domein }).Count
                    if ($aantal -eq 0) { continue }
                    [pscustomobject]@{ Domein = $domein; Context = (& $berekenDomeincontext $domein $groep.Group); Aantal = $aantal
                        Herbouwen = ($domein -in $herbouwDomeinen); Bouwomgeving = $bouwomgeving }
                }
            )
            $domeincontexten | Export-Csv -LiteralPath (Join-Path $doelmap 'Domeincontexten.csv') -NoTypeInformation -Encoding UTF8
            # Een ontbrekende snapshot of een gevraagde herbouw stuurt het domein terug naar fase 1.
            foreach ($context in $domeincontexten) {
                $ontbrekend = @($groep.Group | Where-Object { $_.Domein -eq $context.Domein } | Where-Object {
                    $snapshotmap = Join-Path (Join-Path $opslag 'Gewoon') $_.Hash
                    -not (Test-Path -LiteralPath (Join-Path $snapshotmap 'metadata.json') -PathType Leaf) -or
                        -not (Test-Path -LiteralPath (Join-Path $snapshotmap 'compile_commands.json') -PathType Leaf)
                }).Count
                $okBestand = Join-Path $doelmap ('Snapshots_' + $context.Domein + '.ok')
                if (($ontbrekend -gt 0 -or $context.Herbouwen) -and (Test-Path -LiteralPath $okBestand)) { Remove-Item -LiteralPath $okBestand -Force }
                if ($ontbrekend -gt 0) { & $schrijfTijd $tijdenlog "Fase 1 Snapshots | B$('{0:d2}' -f $nummer) | $($context.Domein) | $ontbrekend snapshot(s) ontbreken, domein opnieuw" }
            }
            $teVerzamelen = @($domeincontexten | Where-Object {
                $okBestand = Join-Path $doelmap ('Snapshots_' + $_.Domein + '.ok')
                -not (Test-Path -LiteralPath $okBestand -PathType Leaf) -or @(Get-Content -LiteralPath $okBestand -Encoding UTF8)[0] -ne $_.Context
            })
            $snapshotsGeldig = ($teVerzamelen.Count -eq 0)
            $databaseMap = Join-Path $databaseBasis ('B{0:d2}' -f $nummer)
            New-Item -ItemType Directory -Path $databaseMap -Force | Out-Null
            $database = Join-Path $databaseMap 'compile_commands.json'
            # De boarddatabase is geldig als alle deeldatabases en de samenstelling kloppen met de bestanden op schijf.
            $databaseGeldig = $snapshotsGeldig -and (& $controleerSamenstelling $databaseMap @(
                foreach ($context in $domeincontexten) {
                    $hashes = @($groep.Group | Where-Object { $_.Domein -eq $context.Domein } | Select-Object -ExpandProperty Hash -Unique)
                    [pscustomobject]@{ Deelmap = (Join-Path $databaseMap $context.Domein)
                        Vingerafdruk = (& $berekenDeelvingerafdruk $context.Context $installatie $hashes (Join-Path $opslag 'Gewoon')) }
                }
            ))
            $databaseGeldig = [bool]$databaseGeldig
            $cppcheckGeldig = $databaseGeldig -and $vorigeBoardstatus.Count -ge 3 -and $vorigeBoardstatus[0] -eq 'OK' -and $vorigeBoardstatus[1] -eq $broncontextBijStart[1] -and
                (Test-Path -LiteralPath (Join-Path $doelmap 'Cppcheck.xml') -PathType Leaf) -and
                (Test-Path -LiteralPath (Join-Path $doelmap 'Cppcheck.ino-regels.txt') -PathType Leaf)
            $processen += [pscustomobject]@{
                Fqbn = $voorbeeld.Fqbn; Board = $voorbeeld.Board; Map = $doelmap
                Proces = $null; DatabaseGeldig = $databaseGeldig
            }
            if ($cppcheckGeldig) {
                # Beoordelingen beïnvloeden uitsluitend het leesbare rapport, niet de XML-analyse.
                if ($vorigeBoardstatus[2] -ne $broncontextBijStart[2]) {
                    & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $script -RapportInoRegels (Join-Path $doelmap 'Cppcheck.xml') -OutputDatabase $database -BeoordeeldeMeldingen (Join-Path $extras 'CppcheckBeoordeeld.txt') 2>&1 |
                        Tee-Object -FilePath (Join-Path $doelmap 'InoRegels.log')
                    if ($LASTEXITCODE -ne 0) { throw "Rapport bijwerken mislukt: $($voorbeeld.Board)." }
                    Set-Content -LiteralPath (Join-Path $doelmap 'status.txt') -Value @('OK', $broncontextBijStart[1], $broncontextBijStart[2]) -Encoding UTF8
                }
                Write-Host "Hergebruikt $nummer/$($groepen.Count): $($voorbeeld.Board) | Cppcheck klaar"
                # Ook een volledig hergebruikt board krijgt zijn steekproef, in een aparte boardtab.
                if ($SteekproefPerDomein -gt 0) {
                    $steekproefStatus = Join-Path $doelmap 'SteekproefStatus.txt'
                    if (Test-Path -LiteralPath $steekproefStatus) { Remove-Item -LiteralPath $steekproefStatus -Force }
                    $titel = 'B{0:d2} steekproef {1} ({2})' -f $nummer, $voorbeeld.Fqbn, $voorbeeld.Board
                    $argumenten = '-w 0 new-tab --title "{0}" -d "{1}" powershell.exe -NoExit -NoProfile -ExecutionPolicy Bypass -File "{2}" -Child -AlleenSteekproef -Resultaatmap "{3}" -SteekproefPerDomein {4}' -f $titel, $extras, $PSCommandPath, $doelmap, $SteekproefPerDomein
                    [void](Start-Process -FilePath 'wt.exe' -ArgumentList $argumenten -WorkingDirectory $extras -PassThru)
                    $steekproefTabs += $doelmap
                }
                continue
            }
            # Wis geen bestaande databases of rapporten. Markeer uitsluitend de benodigde fase.
            if ($snapshotsGeldig) {
                Set-Content -LiteralPath (Join-Path $doelmap 'status.txt') -Value @('SNAPSHOTS', $broncontextBijStart[0]) -Encoding UTF8
            } else {
                Set-Content -LiteralPath (Join-Path $doelmap 'status.txt') -Value 'VERZAMELEN' -Encoding UTF8
            }
            $titel = 'B{0:d2} {1} ({2})' -f $nummer, $voorbeeld.Fqbn, $voorbeeld.Board
            $argumenten = '-w 0 new-tab --title "{0}" -d "{1}" powershell.exe -NoExit -NoProfile -ExecutionPolicy Bypass -File "{2}" -Child -Resultaatmap "{3}" -SteekproefPerDomein {4}' -f $titel, $extras, $PSCommandPath, $doelmap, $SteekproefPerDomein
            $proces = Start-Process -FilePath 'wt.exe' -ArgumentList $argumenten -WorkingDirectory $extras -PassThru
            $processen[-1].Proces = $proces
            Write-Host "Gestart $nummer/$($groepen.Count): $($voorbeeld.Fqbn) | $($voorbeeld.Board) | $($groep.Count) configuraties"
        }

        Write-Host "`nSnapshots: geldige fasen hergebruiken; wachten op ontbrekende snapshotfasen."
        & $schrijfTijd $tijdenlog 'Fase 1 Snapshots | wachten op de boardtabs | start'
        do {
            $gereed = @($processen | Where-Object {
                (Test-Path -LiteralPath (Join-Path $_.Map 'status.txt') -PathType Leaf) -and
                (@(Get-Content -LiteralPath (Join-Path $_.Map 'status.txt') -Encoding UTF8)[0] -in @('SNAPSHOTS', 'OK', 'MISLUKT'))
            }).Count
            if ($gereed -lt $processen.Count) { Start-Sleep -Seconds 2 }
        } while ($gereed -lt $processen.Count)
        if (@($processen | Where-Object { @(Get-Content -LiteralPath (Join-Path $_.Map 'status.txt') -Encoding UTF8)[0] -eq 'MISLUKT' }).Count -gt 0) {
            throw 'Een of meer snapshotfasen zijn mislukt. Samenvoegen niet gestart.'
        }
        & $schrijfTijd $tijdenlog 'Fase 1 Snapshots | wachten op de boardtabs | klaar'

        # Centraal en na alle snapshots: uitsluitend ontbrekende of verouderde deeldatabases samenvoegen.
        foreach ($item in $processen) {
            $boardnaam = Split-Path -Leaf $item.Map
            if ($item.DatabaseGeldig) {
                Write-Host "[$($item.Fqbn) | $($item.Board)] Bestaande database hergebruikt." -ForegroundColor Green
                & $schrijfTijd $tijdenlog "Fase 2 Samenvoegen | $boardnaam | hergebruikt"
                continue
            }
            $boardrijen = @(Import-Csv -LiteralPath (Join-Path $item.Map 'Board.csv') -Encoding UTF8)
            $contexten = @(Import-Csv -LiteralPath (Join-Path $item.Map 'Domeincontexten.csv') -Encoding UTF8)
            $boardmap = Join-Path $databaseBasis $boardnaam
            $database = Join-Path $boardmap 'compile_commands.json'
            $delen = @(
                foreach ($context in $contexten) {
                    $hashes = @($boardrijen | Where-Object { $_.Domein -eq $context.Domein } | Select-Object -ExpandProperty Hash -Unique)
                    [pscustomobject]@{ Deelmap = (Join-Path $boardmap $context.Domein)
                        Vingerafdruk = (& $berekenDeelvingerafdruk $context.Context $installatie $hashes (Join-Path $opslag 'Gewoon'))
                        Hashes = $hashes; Domein = $context.Domein }
                }
            )
            foreach ($deel in $delen) {
                if (& $controleerDeel $deel.Deelmap $deel.Vingerafdruk) {
                    & $schrijfTijd $tijdenlog "Fase 2 Samenvoegen | $boardnaam | $($deel.Domein) | hergebruikt"
                    continue
                }
                New-Item -ItemType Directory -Path $deel.Deelmap -Force | Out-Null
                $deeldatabase = Join-Path $deel.Deelmap 'compile_commands.json'
                $sleutels = Join-Path $deel.Deelmap 'sleutels.txt'
                & $schrijfTijd $tijdenlog "Fase 2 Samenvoegen | $boardnaam | $($deel.Domein) | start | $($deel.Hashes.Count) configuraties"
                & $script -Finalize -ProefHashes ($deel.Hashes -join ',') -OutputDatabase $deeldatabase -Sleutelbestand $sleutels *>&1 |
                    Tee-Object -FilePath (Join-Path $item.Map ('Database_' + $deel.Domein + '.log'))
                if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $deeldatabase -PathType Leaf) -or -not (Test-Path -LiteralPath $sleutels -PathType Leaf) -or
                    -not [bool](Select-String -LiteralPath (Join-Path $item.Map ('Database_' + $deel.Domein + '.log')) -Pattern 'Samenvoegen OK:' -SimpleMatch -Quiet)) {
                    throw "Samenvoegen van de deeldatabase mislukt: $($item.Fqbn) | $($item.Board) | $($deel.Domein)."
                }
                # Pas na de controle van beide bestanden de status OK schrijven.
                $aantalOpdrachten = @(Get-Content -LiteralPath $sleutels -Encoding UTF8).Count
                if (@(Get-Content -LiteralPath $deeldatabase -Encoding UTF8).Count -ne $aantalOpdrachten + 2) {
                    throw "Deeldatabase en sleutelbestand verschillen: $($deel.Deelmap)"
                }
                & $schrijfVeilig (Join-Path $deel.Deelmap 'status.txt') @('OK', $deel.Vingerafdruk,
                    (Get-FileHash -LiteralPath $deeldatabase -Algorithm SHA256).Hash, (Get-FileHash -LiteralPath $sleutels -Algorithm SHA256).Hash, [string]$aantalOpdrachten)
                & $schrijfTijd $tijdenlog "Fase 2 Samenvoegen | $boardnaam | $($deel.Domein) | klaar | $aantalOpdrachten compileropdrachten"
            }
            if (& $controleerSamenstelling $boardmap $delen) {
                & $schrijfTijd $tijdenlog "Fase 2 Samenstellen | $boardnaam | hergebruikt"
                continue
            }
            & $schrijfTijd $tijdenlog "Fase 2 Samenstellen | $boardnaam | start | $($delen.Count) deeldatabases"
            $aantalOpdrachten = & $voegDelenSamen @($delen | ForEach-Object { $_.Deelmap }) $database
            & $schrijfVeilig (Join-Path $boardmap 'samenstelling.txt') @('OK', (& $berekenSamenstelling $delen), (Get-FileHash -LiteralPath $database -Algorithm SHA256).Hash)
            Set-Content -LiteralPath (Join-Path $item.Map 'Database.log') -Value "[CCPCHECK] Samenvoegen OK: $($boardrijen.Count) actuele hashes, $aantalOpdrachten compileropdrachten, samengesteld uit $($delen.Count) deeldatabases." -Encoding UTF8
            & $schrijfTijd $tijdenlog "Fase 2 Samenstellen | $boardnaam | klaar | $aantalOpdrachten compileropdrachten"
        }

        # Pas als alle acht databases klaar zijn, mogen de acht analyses starten.
        Set-Content -LiteralPath (Join-Path $map 'status.txt') -Value @('OK', $broncontextBijStart[0], $broncontextBijStart[1], $broncontextBijStart[2]) -Encoding UTF8
        Write-Host "`nAcht databases samengevoegd. De boardtabs voeren Cppcheck parallel uit."
        & $schrijfTijd $tijdenlog 'Fase 3 Cppcheck | wachten op de boardtabs | start'
        do {
            $gereed = @($processen | Where-Object {
                (Test-Path -LiteralPath (Join-Path $_.Map 'status.txt') -PathType Leaf) -and
                (@(Get-Content -LiteralPath (Join-Path $_.Map 'status.txt') -Encoding UTF8)[0] -in @('OK', 'MISLUKT'))
            }).Count
            if ($gereed -lt $processen.Count) { Start-Sleep -Seconds 2 }
        } while ($gereed -lt $processen.Count)
        & $schrijfTijd $tijdenlog 'Fase 3 Cppcheck | wachten op de boardtabs | klaar'
        if ($steekproefTabs.Count -gt 0) {
            & $schrijfTijd $tijdenlog "Steekproef | wachten op $($steekproefTabs.Count) steekproeftab(s) van hergebruikte boards | start"
            do {
                $gereed = @($steekproefTabs | Where-Object {
                    (Test-Path -LiteralPath (Join-Path $_ 'SteekproefStatus.txt') -PathType Leaf) -and
                    (@(Get-Content -LiteralPath (Join-Path $_ 'SteekproefStatus.txt') -Encoding UTF8)[0] -in @('OK', 'MISLUKT'))
                }).Count
                if ($gereed -lt $steekproefTabs.Count) { Start-Sleep -Seconds 2 }
            } while ($gereed -lt $steekproefTabs.Count)
            $misluktTabs = @($steekproefTabs | Where-Object { @(Get-Content -LiteralPath (Join-Path $_ 'SteekproefStatus.txt') -Encoding UTF8)[0] -eq 'MISLUKT' })
            if ($misluktTabs.Count -gt 0) { throw "Steekproef mislukt of afwijkend: $($misluktTabs -join ', '). Zie SteekproefStatus.txt en Steekproef_<Domein>.log." }
            & $schrijfTijd $tijdenlog 'Steekproef | steekproeftabs | klaar'
        }
        # Ook de bouwomgeving mag tijdens de run niet gewijzigd zijn.
        $bouwomgevingBijEinde = @(& $bouwomgevingLezen $tijdenlog)
        & $schrijfVeilig $hashcachePad @($hashcache.GetEnumerator() | ForEach-Object { $_.Key + "`t" + $_.Value })
        if ($bouwomgevingBijEinde.Count -ne 2 -or $bouwomgevingBijEinde[0] -ne $bouwomgeving -or $bouwomgevingBijEinde[1] -ne $installatie) {
            throw 'Bouwomgeving gewijzigd tijdens de run (#-regels in src, arduino-cli, boardpakketten, bibliotheken, CLI-instellingen of LokalePaden.cmd). Rapporten niet als actueel bundelen.'
        }

        # Geen succesvolle run claimen als de bronnen tijdens de uitvoering gewijzigd zijn.
        $broncontextBijEinde = @(& $berekenBroncontext)
        if ($broncontextBijEinde.Count -ne 3 -or $broncontextBijEinde[0] -ne $broncontextBijStart[0] -or
            $broncontextBijEinde[1] -ne $broncontextBijStart[1] -or $broncontextBijEinde[2] -ne $broncontextBijStart[2]) {
            throw 'Bron of Cppcheck-configuratie gewijzigd tijdens de run. Rapporten niet als actueel bundelen.'
        }

        Write-Host "`n=== CPPCHECK ALL_BOARDS RESULTATEN ==="
        $mislukt = 0
        $overzicht = @(
            foreach ($item in $processen) {
                $status = @(Get-Content -LiteralPath (Join-Path $item.Map 'status.txt') -Encoding UTF8)[0]
                if ($status -ne 'OK') { $mislukt++ }
                Write-Host "$($item.Fqbn) | $($item.Board) | $status | $($item.Map)"
                [pscustomobject]@{ Fqbn = $item.Fqbn; Board = $item.Board; Status = $status; Map = $item.Map }
            }
        )
        $overzicht | Export-Csv -LiteralPath (Join-Path $map 'Resultaten.csv') -NoTypeInformation -Encoding UTF8
        Write-Host "Alle rapporten: $map"
        if ($mislukt -gt 0) { throw "$mislukt van de acht boardconfiguraties mislukt. Zie de afzonderlijke logs." }

        # Per configuratie bewezen = gemaakt na een echte compilatie onder de huidige bouwomgeving (velden in metadata.json).
        $onbewezenTotaal = 0
        $onbewezenOverzicht = @()
        foreach ($item in $processen) {
            $boardnaam = Split-Path -Leaf $item.Map
            $perDomein = [ordered]@{}
            foreach ($rij in @(Import-Csv -LiteralPath (Join-Path $item.Map 'Board.csv') -Encoding UTF8)) {
                $metadataPad = Join-Path (Join-Path (Join-Path $opslag 'Gewoon') $rij.Hash) 'metadata.json'
                $tekst = if (Test-Path -LiteralPath $metadataPad -PathType Leaf) { [System.IO.File]::ReadAllText($metadataPad, $utf8) } else { '' }
                $omgeving = [regex]::Match($tekst, '"bouwomgeving"\s*:\s*"([0-9a-f]{64})"')
                $argumenten = [regex]::Match($tekst, '"compileArgumenten"\s*:\s*"([0-9a-f]{64})"')
                # Exacte gelijkheid met de actuele compileerargumenten, niet alleen de aanwezigheid van het veld.
                $bewezen = $omgeving.Success -and $omgeving.Groups[1].Value -eq $bouwomgeving -and
                    $argumenten.Success -and $verwachteArgumenten.ContainsKey($rij.Hash) -and $argumenten.Groups[1].Value -eq $verwachteArgumenten[$rij.Hash]
                if (-not $bewezen) {
                    if (-not $perDomein.Contains($rij.Domein)) { $perDomein[$rij.Domein] = 0 }
                    $perDomein[$rij.Domein]++
                }
            }
            $aantalOnbewezen = 0
            foreach ($waarde in $perDomein.Values) { $aantalOnbewezen += $waarde }
            $onbewezenTotaal += $aantalOnbewezen
            $boardOnbewezen = Join-Path $item.Map 'Onbewezen.txt'
            if ($aantalOnbewezen -gt 0) {
                $reden = "$aantalOnbewezen configuraties niet bewezen (niet gecompileerd onder de huidige bouwomgeving met de huidige compileerargumenten)"
                $regels = @("ONBEWEZEN: $reden. Herbouw met -SnapshotsHerbouwen <Domein> of Alle.") + @($domeinen | Where-Object { $perDomein.Contains($_) } | ForEach-Object { "$_ : $($perDomein[$_])" })
                & $schrijfVeilig $boardOnbewezen $regels
                & $markeerRapport (Join-Path $item.Map 'Cppcheck.xml') $reden
                $onbewezenOverzicht += "$boardnaam | $($item.Fqbn) | $($item.Board) | " + (@($domeinen | Where-Object { $perDomein.Contains($_) } | ForEach-Object { "$_ $($perDomein[$_])" }) -join ', ')
            } else {
                if (Test-Path -LiteralPath $boardOnbewezen) { Remove-Item -LiteralPath $boardOnbewezen -Force }
                & $markeerRapport (Join-Path $item.Map 'Cppcheck.xml') $null
            }
        }
        $releaseOnbewezen = Join-Path $map 'Onbewezen.txt'
        if ($onbewezenTotaal -gt 0) {
            & $schrijfVeilig $releaseOnbewezen (@("ONBEWEZEN: $onbewezenTotaal van $($rijen.Count) configuraties niet bewezen (niet gecompileerd onder de huidige bouwomgeving met de huidige compileerargumenten).") + $onbewezenOverzicht)
        } elseif (Test-Path -LiteralPath $releaseOnbewezen) {
            Remove-Item -LiteralPath $releaseOnbewezen -Force
        }

        # Pas na acht geslaagde analyses de 16 rapporten bundelen, zonder databases of logs.
        # Een onbewezen resultaat krijgt een eigen zipnaam en de Onbewezen.txt-bestanden; de andere zip verdwijnt.
        $gewoneZip = Join-Path $map 'Cppcheck_8_Boards.zip'
        $onbewezenZip = Join-Path $map 'Cppcheck_8_Boards_ONBEWEZEN.zip'
        $zip = if ($onbewezenTotaal -gt 0) { $onbewezenZip } else { $gewoneZip }
        $andereZip = if ($onbewezenTotaal -gt 0) { $gewoneZip } else { $onbewezenZip }
        if (Test-Path -LiteralPath ($zip + '.tmp')) { Remove-Item -LiteralPath ($zip + '.tmp') -Force }
        $bestanden = @(
            foreach ($nummer in 1..8) {
                $board = 'B{0:d2}' -f $nummer
                foreach ($naam in @('Cppcheck.xml', 'Cppcheck.ino-regels.txt', 'Onbewezen.txt')) {
                    $bron = Join-Path (Join-Path $map $board) $naam
                    if ($naam -eq 'Onbewezen.txt' -and -not (Test-Path -LiteralPath $bron -PathType Leaf)) { continue }
                    if (-not (Test-Path -LiteralPath $bron -PathType Leaf)) { throw "Bestand ontbreekt voor ZIP: $bron" }
                    [pscustomobject]@{ Bron = $bron; Naam = "$board/$naam" }
                }
            }
            if ($onbewezenTotaal -gt 0) { [pscustomobject]@{ Bron = $releaseOnbewezen; Naam = 'Onbewezen.txt' } }
        )
        Add-Type -AssemblyName System.IO.Compression
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $archief = [System.IO.Compression.ZipFile]::Open(($zip + '.tmp'), [System.IO.Compression.ZipArchiveMode]::Create)
        try {
            foreach ($bestand in $bestanden) {
                [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archief, $bestand.Bron, $bestand.Naam, [System.IO.Compression.CompressionLevel]::Optimal)
            }
        } finally {
            $archief.Dispose()
        }
        $controle = [System.IO.Compression.ZipFile]::OpenRead(($zip + '.tmp'))
        try {
            if ($controle.Entries.Count -ne $bestanden.Count) { throw "ZIP bevat $($controle.Entries.Count) bestanden in plaats van $($bestanden.Count)." }
        } finally {
            $controle.Dispose()
        }
        if (Test-Path -LiteralPath $zip -PathType Leaf) {
            [System.IO.File]::Replace(($zip + '.tmp'), $zip, [System.Management.Automation.Language.NullString]::Value)
        } else {
            Move-Item -LiteralPath ($zip + '.tmp') -Destination $zip -ErrorAction Stop
        }
        if (Test-Path -LiteralPath $andereZip) { Remove-Item -LiteralPath $andereZip -Force }
        # De aanvaarde bouwomgeving pas vastleggen nadat de zip gemaakt, gecontroleerd en vervangen is.
        & $schrijfVeilig $bouwomgevingPad @($bouwomgeving, $installatie)
        # Pas na een bewezen run met een gecontroleerde gewone zip de historische zips van andere releases opruimen.
        if ($onbewezenTotaal -eq 0) {
            foreach ($releaseMap in @(Get-ChildItem -LiteralPath $basis -Directory | Where-Object { $_.Name -ne $release })) {
                $andereRapporten = Join-Path $releaseMap.FullName 'rapporten'
                if (-not (Test-Path -LiteralPath $andereRapporten -PathType Container)) { continue }
                foreach ($oud in @(Get-ChildItem -LiteralPath $andereRapporten -File | Where-Object { $_.Name -match '^Cppcheck_8_Boards_VORIGE_BOUWOMGEVING_\d{8}-\d{4}(\d{2})?\.zip$' })) {
                    Remove-Item -LiteralPath $oud.FullName -Force
                    & $schrijfTijd $tijdenlog "Opgeruimd | release $($releaseMap.Name) | $($oud.Name)"
                }
            }
        }
        Write-Host "ZIP OK: $($bestanden.Count) rapportbestanden | $zip" -ForegroundColor Green
        if ($onbewezenTotaal -gt 0) {
            Write-Host "ONBEWEZEN: $onbewezenTotaal van $($rijen.Count) configuraties niet bewezen (niet gecompileerd onder de huidige bouwomgeving met de huidige compileerargumenten). Zie $releaseOnbewezen" -ForegroundColor Red
            & $schrijfTijd $tijdenlog "Run klaar | ONBEWEZEN | $onbewezenTotaal configuraties"
            & $stuurMelding 'Cppcheck klaar (ONBEWEZEN)' "Run klaar | ONBEWEZEN | $onbewezenTotaal van $($rijen.Count) configuraties niet bewezen.`r`nRapporten: $zip"
        } else {
            Write-Host 'BEWEZEN HERKOMST: alle snapshots gecompileerd onder de huidige bouwomgeving met de huidige compileerargumenten. Geen integriteitscontrole van de snapshotbestanden.' -ForegroundColor Green
            & $schrijfTijd $tijdenlog 'Run klaar | bewezen herkomst (bouwomgeving en compileerargumenten), geen integriteitscontrole van de snapshotbestanden'
            & $stuurMelding 'Cppcheck klaar (bewezen herkomst)' "Run klaar | bewezen herkomst.`r`nRapporten: $zip"
        }
        Write-Host 'Acht volledige Cppcheck-runs technisch afgerond; inhoudelijke meldingen staan in de XML-rapporten.'
        return
    } catch {
        # Geef wachtende boardtabs ook bij een fout in het hoofdscript vrij.
        Set-Content -LiteralPath (Join-Path $map 'status.txt') -Value @('MISLUKT', $broncontextBijStart[0], $broncontextBijStart[1], $broncontextBijStart[2]) -Encoding UTF8
        & $schrijfTijd $tijdenlog "Run mislukt | $($_.Exception.Message)"
        throw
    }
    } catch {
        # Elke stop van het hoofdscript, ook vóór de boardtabs, geeft een mail.
        & $stuurMelding 'Cppcheck mislukt of gestopt' ("Reden: " + $_.Exception.Message)
        throw
    } finally {
        $uitvoeringsslot.ReleaseMutex()
        $uitvoeringsslot.Dispose()
    }
}

# De child draait per unieke FQBN + BOARD_VERSION in zijn eigen Terminal-tab.
try {
    if (-not $Resultaatmap -or -not (Test-Path -LiteralPath $Resultaatmap -PathType Container)) { throw 'Resultatenmap ontbreekt.' }
    $rijen = @(Import-Csv -LiteralPath (Join-Path $Resultaatmap 'Board.csv') -Encoding UTF8)
    if ($rijen.Count -eq 0) { throw 'Board.csv bevat geen configuraties.' }
    $fqbn = $rijen[0].Fqbn
    $board = $rijen[0].Board
    if (@($rijen | Where-Object { $_.Fqbn -ne $fqbn -or $_.Board -ne $board }).Count -ne 0) {
        throw 'Board.csv bevat meer dan een boardconfiguratie.'
    }

    $nummer = 0
    $boardnaam = Split-Path -Leaf $Resultaatmap
    $tijdenlog = Join-Path $Resultaatmap 'Tijden.log'
    Add-Content -LiteralPath $tijdenlog -Value '' -Encoding UTF8
    $startBoardtab = Get-Date
    & $schrijfTijd $tijdenlog "Boardtab start | $boardnaam | $fqbn | $board"
    # Alleen de domeinen waarvan de snapshotcontext wijzigde opnieuw door fase 1. Het .ok-bestand volgt pas na succes.
    $contexten = @(Import-Csv -LiteralPath (Join-Path $Resultaatmap 'Domeincontexten.csv') -Encoding UTF8)
    if ($AlleenSteekproef) { $nummer = $rijen.Count }
    foreach ($domein in @(if (-not $AlleenSteekproef) { $domeinen })) {
        $selectie = @($rijen | Where-Object { $_.Domein -eq $domein } | Select-Object -ExpandProperty Hash -Unique)
        if ($selectie.Count -eq 0) { continue }
        $nummer += $selectie.Count
        $context = @($contexten | Where-Object { $_.Domein -eq $domein })
        if ($context.Count -ne 1) { throw "Snapshotcontext ontbreekt voor domein $domein." }
        $okBestand = Join-Path $Resultaatmap ('Snapshots_' + $domein + '.ok')
        if ((Test-Path -LiteralPath $okBestand -PathType Leaf) -and @(Get-Content -LiteralPath $okBestand -Encoding UTF8)[0] -eq $context[0].Context) {
            Write-Host "[$fqbn | $board] Snapshots $domein : ongewijzigd, hergebruikt." -ForegroundColor Green
            & $schrijfTijd $tijdenlog "Fase 1 Snapshots | $boardnaam | $domein | hergebruikt | $($selectie.Count) configuraties"
            continue
        }
        if (Test-Path -LiteralPath $okBestand) { Remove-Item -LiteralPath $okBestand -Force }
        $hashes = $selectie -join ','
        Write-Host "[$fqbn | $board] Snapshots $domein : $($selectie.Count) configuraties" -ForegroundColor Cyan
        & $schrijfTijd $tijdenlog "Fase 1 Snapshots | $boardnaam | $domein | start | $($selectie.Count) configuraties"
        # De bouwomgeving gaat mee voor Capture; bij een gevraagde herbouw ook -SnapshotsHerbouwen.
        $herbouwArgumenten = @('-Bouwomgeving', $context[0].Bouwomgeving)
        if ($context[0].Herbouwen -eq 'True') { $herbouwArgumenten += '-SnapshotsHerbouwen' }
        & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $script -TestScript $domein -SnapshotRoot $opslag -CliPath $env:CLI_PATH -ProefHashes $hashes @herbouwArgumenten 2>&1 |
            Tee-Object -FilePath (Join-Path $Resultaatmap ("Snapshots_$domein.log"))
        if ($LASTEXITCODE -ne 0) { throw "Snapshotopbouw mislukt in domein $domein." }
        $nieuw = @(Select-String -LiteralPath (Join-Path $Resultaatmap ("Snapshots_$domein.log")) -Pattern '| nieuw |' -SimpleMatch).Count
        Set-Content -LiteralPath $okBestand -Value $context[0].Context -Encoding UTF8
        & $schrijfTijd $tijdenlog "Fase 1 Snapshots | $boardnaam | $domein | klaar | $nieuw opnieuw gecompileerd"
    }
    if ($nummer -ne $rijen.Count) { throw "Aantal snapshots verschilt van selectie: $nummer / $($rijen.Count)." }

    # Steekproef. Per domein een overgeslagen configuratie volledig opnieuw compileren in een tijdelijke map en vergelijken.
    if ($SteekproefPerDomein -gt 0) {
        $framework = Split-Path -Parent $extras
        $padpatroon = {
            param([string]$Pad)
            (@($Pad.TrimEnd('\', '/') -split '[\\/]+' | ForEach-Object { [regex]::Escape($_) }) -join '(?:\\\\|\\|/)+')
        }
        $normaliseer = {
            param([string]$Tekst, [string]$Map)
            $Tekst = [regex]::Replace($Tekst, (& $padpatroon $Map), '<SNAPSHOT>', [System.Text.RegularExpressions.RegexOptions]::IgnoreCase)
            [regex]::Replace($Tekst, 'GA_Ccpcheck_[0-9a-f]{32}', 'GA_Ccpcheck_<BOUWMAP>', [System.Text.RegularExpressions.RegexOptions]::IgnoreCase).Replace("`r`n", "`n")
        }
        $vergelijkSnapshot = {
            param([string]$Bewaard, [string]$Nieuw)
            $verschillen = [System.Collections.Generic.List[string]]::new()
            $lijst = {
                param([string]$Map)
                @(Get-ChildItem -LiteralPath $Map -Recurse -File | ForEach-Object { $_.FullName.Substring($Map.Length + 1).Replace('\', '/') } | Sort-Object)
            }
            $bewaardeBestanden = & $lijst $Bewaard
            $nieuweBestanden = & $lijst $Nieuw
            foreach ($verschil in @(Compare-Object -ReferenceObject $bewaardeBestanden -DifferenceObject $nieuweBestanden)) {
                $verschillen.Add($(if ($verschil.SideIndicator -eq '<=') { 'alleen in bewaarde snapshot: ' } else { 'alleen in nieuwe compilatie: ' }) + $verschil.InputObject)
            }
            foreach ($bestand in @($bewaardeBestanden | Where-Object { $_ -in $nieuweBestanden })) {
                $a = [System.IO.File]::ReadAllText((Join-Path $Bewaard $bestand), $utf8)
                $b = [System.IO.File]::ReadAllText((Join-Path $Nieuw $bestand), $utf8)
                if ($bestand -eq 'metadata.json') {
                    $a = ConvertFrom-Json -InputObject $a
                    $b = ConvertFrom-Json -InputObject $b
                    foreach ($veld in @('testscript', 'test', 'testNaam', 'flags', 'fqbn', 'boardVersion', 'mode', 'compileResult', 'databaseBeschikbaar', 'sketchHash')) {
                        if ([string]$a.$veld -cne [string]$b.$veld) { $verschillen.Add("metadata.json: $veld verschilt") }
                    }
                    continue
                }
                $a = & $normaliseer $a $Bewaard
                $b = & $normaliseer $b $Nieuw
                if ($bestand -eq 'compile_commands.json') {
                    # Arduino-cli schrijft de opdrachten niet altijd in dezelfde volgorde; gesorteerd vergelijken.
                    $a = (@((ConvertFrom-Json -InputObject $a) | ForEach-Object { ConvertTo-Json -InputObject $_ -Compress -Depth 5 }) | Sort-Object -CaseSensitive) -join "`n"
                    $b = (@((ConvertFrom-Json -InputObject $b) | ForEach-Object { ConvertTo-Json -InputObject $_ -Compress -Depth 5 }) | Sort-Object -CaseSensitive) -join "`n"
                }
                if ($a -cne $b) { $verschillen.Add("inhoud verschilt: $bestand") }
            }
            $verschillen.ToArray()
        }
        $steekproefUitgevoerd = 0
        $steekproefZonderKandidaten = 0
        foreach ($domein in $domeinen) {
            # Alleen configuraties die deze run niet opnieuw gecompileerd werden.
            $kandidaten = @($rijen | Where-Object { $_.Domein -eq $domein } | Select-Object -ExpandProperty Hash -Unique | Where-Object {
                $metadata = Get-Item -LiteralPath (Join-Path (Join-Path (Join-Path $opslag 'Gewoon') $_) 'metadata.json') -ErrorAction SilentlyContinue
                $metadata -and $metadata.LastWriteTime -lt $startBoardtab
            } | Sort-Object)
            if ($kandidaten.Count -eq 0) {
                if (@($rijen | Where-Object { $_.Domein -eq $domein }).Count -gt 0) { $steekproefZonderKandidaten++ }
                continue
            }
            # Vaste beurtrol: na de laatst gecontroleerde hash verder, aan het einde opnieuw vooraan.
            $beurtrolBestand = Join-Path $Resultaatmap ('Steekproef_' + $domein + '.txt')
            $laatste = if (Test-Path -LiteralPath $beurtrolBestand -PathType Leaf) { @(Get-Content -LiteralPath $beurtrolBestand -Encoding UTF8)[0] } else { '' }
            $volgorde = @(@($kandidaten | Where-Object { [string]::CompareOrdinal($_, $laatste) -gt 0 }) + @($kandidaten | Where-Object { [string]::CompareOrdinal($_, $laatste) -le 0 }))
            foreach ($hash in @($volgorde | Select-Object -First $SteekproefPerDomein)) {
                $tijdelijkeRoot = Join-Path $env:TEMP ('GA_Steekproef_' + [guid]::NewGuid().ToString('N'))
                & $schrijfTijd $tijdenlog "Steekproef | $boardnaam | $domein | $hash | start"
                & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $script -TestScript $domein -SnapshotRoot $tijdelijkeRoot -CliPath $env:CLI_PATH -ProefHashes $hash -Bouwomgeving $contexten[0].Bouwomgeving 2>&1 |
                    Tee-Object -FilePath (Join-Path $Resultaatmap ('Steekproef_' + $domein + '.log'))
                if ($LASTEXITCODE -ne 0) { throw "Steekproef kon niet compileren: $domein | $hash. Tijdelijke map behouden: $tijdelijkeRoot" }
                $verschillen = @(& $vergelijkSnapshot (Join-Path (Join-Path $opslag 'Gewoon') $hash) (Join-Path (Join-Path $tijdelijkeRoot 'Gewoon') $hash))
                if ($verschillen.Count -gt 0) {
                    # Geen verouderde gegevens als geldig beschouwen: het domein verliest zijn .ok en de run stopt.
                    $okBestand = Join-Path $Resultaatmap ('Snapshots_' + $domein + '.ok')
                    if (Test-Path -LiteralPath $okBestand) { Remove-Item -LiteralPath $okBestand -Force }
                    foreach ($verschil in $verschillen) { Write-Host "[STEEKPROEF] $domein | $hash | $verschil" -ForegroundColor Red }
                    & $schrijfTijd $tijdenlog "Steekproef | $boardnaam | $domein | $hash | AFWIJKING | $($verschillen.Count) verschillen"
                    throw "Steekproef wijkt af: $domein | $hash. Bewaarde snapshot: $(Join-Path (Join-Path $opslag 'Gewoon') $hash). Nieuwe compilatie: $(Join-Path (Join-Path $tijdelijkeRoot 'Gewoon') $hash)."
                }
                Remove-Item -LiteralPath $tijdelijkeRoot -Recurse -Force
                Set-Content -LiteralPath $beurtrolBestand -Value $hash -Encoding UTF8
                $steekproefUitgevoerd++
                & $schrijfTijd $tijdenlog "Steekproef | $boardnaam | $domein | $hash | gelijk"
            }
        }
        # Wat echt gecontroleerd werd. Een aanvullende controle, geen bewijs van geldigheid.
        & $schrijfTijd $tijdenlog "Steekproef | $boardnaam | samenvatting | $steekproefUitgevoerd uitgevoerd en gelijk | $steekproefZonderKandidaten domein(en) zonder kandidaten"
    }
    if ($AlleenSteekproef) {
        Set-Content -LiteralPath (Join-Path $Resultaatmap 'SteekproefStatus.txt') -Value 'OK' -Encoding UTF8
        Write-Host "[$fqbn | $board] Steekproef klaar. Board verder volledig hergebruikt." -ForegroundColor Green
        exit 0
    }

    $releasemap = Split-Path -Parent (Split-Path -Parent $Resultaatmap)
    $database = Join-Path (Join-Path (Join-Path $releasemap 'database') (Split-Path -Leaf $Resultaatmap)) 'compile_commands.json'
    $rapport = Join-Path $Resultaatmap 'Cppcheck.xml'
    # Cache per release uit library.properties, ook in de boardtab.
    $cache = Join-Path (Join-Path $releasemap 'cache') (($fqbn -replace '[:\\/]', '_') + '_' + $board)
    New-Item -ItemType Directory -Path $cache -Force | Out-Null
    $hashes = (@($rijen | Select-Object -ExpandProperty Hash -Unique) -join ',')

    # Wacht tot het hoofdscript alle acht databases achter elkaar heeft samengevoegd.
    $releasestatus = @(Get-Content -LiteralPath (Join-Path (Split-Path -Parent $Resultaatmap) 'status.txt') -Encoding UTF8)
    if ($releasestatus.Count -lt 4) { throw 'Release-context ontbreekt vóór samenvoegen.' }
    Set-Content -LiteralPath (Join-Path $Resultaatmap 'status.txt') -Value @('SNAPSHOTS', $releasestatus[1]) -Encoding UTF8
    Write-Host "[$fqbn | $board] Snapshots klaar. Wachten op centrale samenvoeging." -ForegroundColor Cyan
    & $schrijfTijd $tijdenlog "Fase 2 | $boardnaam | wachten op centrale samenvoeging"
    do {
        if (Test-Path -LiteralPath (Join-Path (Split-Path -Parent $Resultaatmap) 'status.txt') -PathType Leaf) {
            $releasestatus = @(Get-Content -LiteralPath (Join-Path (Split-Path -Parent $Resultaatmap) 'status.txt') -Encoding UTF8)[0]
            if ($releasestatus -eq 'MISLUKT') { throw 'Centrale samenvoeging mislukt.' }
            if ($releasestatus -eq 'OK') { break }
        }
        Start-Sleep -Seconds 2
    } while ($true)
    if (-not (Test-Path -LiteralPath $database -PathType Leaf)) { throw 'Boarddatabase ontbreekt na centrale samenvoeging.' }

    Write-Host "[$fqbn | $board] Volledige Cppcheck-analyse" -ForegroundColor Cyan
    & $schrijfTijd $tijdenlog "Fase 3 Cppcheck | $boardnaam | start"
    & $env:CPPCHECK_PATH "--project=$database" "--cppcheck-build-dir=$cache" @cppcheckArgumenten "--output-file=$rapport" 2>&1 |
        Tee-Object -FilePath (Join-Path $Resultaatmap 'Cppcheck.stdout.log')
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $rapport -PathType Leaf)) { throw 'Cppcheck kon geen geldig XML-rapport maken.' }
    & $schrijfTijd $tijdenlog "Fase 3 Cppcheck | $boardnaam | klaar"

    Write-Host "[$fqbn | $board] Originele .ino-regelnummers" -ForegroundColor Cyan
    & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $script -RapportInoRegels $rapport -OutputDatabase $database -BeoordeeldeMeldingen (Join-Path $extras 'CppcheckBeoordeeld.txt') 2>&1 |
        Tee-Object -FilePath (Join-Path $Resultaatmap 'InoRegels.log')
    if ($LASTEXITCODE -ne 0) { throw 'Omzetten van .ino-regelnummers mislukt.' }

    [xml]$xml = Get-Content -LiteralPath $rapport -Raw -Encoding UTF8
    $meldingen = @($xml.results.errors.error | Where-Object { $null -ne $_ })
    $fouten = @($meldingen | Where-Object { $_.severity -eq 'error' }).Count
    $releasestatus = @(Get-Content -LiteralPath (Join-Path (Split-Path -Parent $Resultaatmap) 'status.txt') -Encoding UTF8)
    if ($releasestatus.Count -lt 4) { throw 'Release-context ontbreekt na Cppcheck.' }
    Set-Content -LiteralPath (Join-Path $Resultaatmap 'status.txt') -Value @('OK', $releasestatus[2], $releasestatus[3]) -Encoding UTF8
    Write-Host "[$fqbn | $board] KLAAR: $nummer configuraties, $($meldingen.Count) meldingen, $fouten errors." -ForegroundColor Green
} catch {
    $foutmelding = $_.Exception.Message
    if ($Resultaatmap -and (Test-Path -LiteralPath $Resultaatmap -PathType Container)) {
        # Een steekproeftab laat de status van het hergebruikte board ongemoeid.
        $statusNaam = if ($AlleenSteekproef) { 'SteekproefStatus.txt' } else { 'status.txt' }
        Set-Content -LiteralPath (Join-Path $Resultaatmap $statusNaam) -Value @('MISLUKT', $foutmelding) -Encoding UTF8
    }
    Write-Host "[ALL_BOARDS] MISLUKT: $foutmelding" -ForegroundColor Red
    exit 1
}
