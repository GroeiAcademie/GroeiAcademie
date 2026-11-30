@echo off
:: Versie: C55_41CA
:: Eenmalig per server: het wachtwoord van support@groeiacademie.be versleuteld bewaren in Windows Referentiebeheer (item GROEI-ACADEMIE-mail).
:: Het wachtwoord wordt gevraagd zonder het te tonen en komt nooit in een bestand. Daarna volgt een proefmail.
setlocal
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Cppcheck_ALL_BOARD.ps1" -MailWachtwoordInstellen
if errorlevel 1 exit /b 1
exit /b 0
