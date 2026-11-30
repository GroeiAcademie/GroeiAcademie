@echo off
:: Versie: C55_45CA
setlocal
cd /d "%~dp0"
if /I "%~1"=="--help" goto hulp
if /I "%~1"=="-h" goto hulp
if "%~1"=="/?" goto hulp
if not exist "%~dp0Cppcheck_ALL_BOARD.ps1" (
    echo Cppcheck_ALL_BOARD.ps1 ontbreekt in extras.
    exit /b 1
)
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Cppcheck_ALL_BOARD.ps1"
if errorlevel 1 exit /b 1
exit /b 0

:hulp
echo Cppcheck_ALL_BOARD.cmd               gewone run
echo Cppcheck_ALL_BOARD.cmd --help        deze uitleg
echo.
echo Herbouwen (via PowerShell):
echo   powershell -NoProfile -ExecutionPolicy Bypass -File .\Cppcheck_ALL_BOARD.ps1 -SnapshotsHerbouwen Alle
echo   powershell -NoProfile -ExecutionPolicy Bypass -File .\Cppcheck_ALL_BOARD.ps1 -SnapshotsHerbouwen Data,Sensoren
echo   Domeinen: Data Extenders GedeeldeBus Input Screen Sensoren Sturingen Tools Foutinjecties
echo.
echo Bij een gewijzigde bouwomgeving vraagt het script: 1 = aanvaarden, 2 = herbouwen, 3 = stoppen.
echo.
echo CppcheckMailWachtwoordInstellen.cmd  mailwachtwoord instellen en proefmail sturen
echo CppcheckOudeDataOpruimen.cmd         oude releases en snapshots opruimen
echo.
echo Meer uitleg: Handleiding_Cppcheck.md
exit /b 0
