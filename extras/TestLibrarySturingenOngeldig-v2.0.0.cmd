@echo off
if /I "%~1"=="--TESTLIJST" goto :TESTLIJST
setlocal EnableDelayedExpansion
set "BESTANDSNAAM=TestLibrarySturingenOngeldig-v2.0.0"
set "CONTROLE_MODUS=INCLUDE"
set "CONTROLE_PADEN=examples\Systeem\GedeeldeBus\Sturingen\;"
set "BRON_TEST_SCRIPT=%~dp0TestLibrarySturingen-v2.0.0.cmd"
call "%~dp0TestLibraryCommonOngeldig.cmd" %*
exit /b %errorlevel%

:EXPECT_FAIL
set "TEST_FQBN=arduino:renesas_uno:minima"
set "TEST_BOARD_VERSION=BOARD_UNO_R4_MINIMA"
call "%~dp0TestLibraryCommonOngeldig.cmd" --VOER_DEZE_ONGELDIGE_TEST_UIT
goto :eof

:TESTLIJST
set /A TESTS=0
set /A OK=0
set /A FAIL=0

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_SG90\Sturing_SG90.ino"
set "TEST_NAAM=SG90 zonder PCA9685"
set "TEST_FLAGS=-DEXTENDER_PCA9685_AANTAL=0 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE -DSTURING_SG90_AANTAL=1"
set "VERWACHTE_FOUT=Zet EXTENDER_PCA9685_AANTAL in src/Configuratie/Extenders/ConfigPCA9685.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_Relais\Sturing_Relais.ino"
set "TEST_NAAM=Relais zonder PCF8574"
set "TEST_FLAGS=-DEXTENDER_PCF8574_AANTAL=0 -DGEDEELDE_BUS_MIXED_PINS=1 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE -DSTURING_RELAIS_AANTAL=1"
set "VERWACHTE_FOUT=Zet EXTENDER_PCF8574_AANTAL in src/Configuratie/Extenders/ConfigPCF8574.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_SG90\Sturing_SG90.ino"
set "TEST_NAAM=PCA9685 ondersteunt maximaal 2 instanties"
set "TEST_FLAGS=-DEXTENDER_PCA9685_AANTAL=3 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE -DSTURING_SG90_AANTAL=1"
set "VERWACHTE_FOUT=EXTENDER_PCA9685_AANTAL ondersteunt momenteel maximaal 2 instanties."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_Relais\Sturing_Relais.ino"
set "TEST_NAAM=Relais zonder PCF8574 en mixed pins 0"
set "TEST_FLAGS=-DGEDEELDE_BUS_MIXED_PINS=0 -DEXTENDER_PCF8574_AANTAL=0 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE -DSTURING_RELAIS_AANTAL=1"
set "VERWACHTE_FOUT=Zet EXTENDER_PCF8574_AANTAL in src/Configuratie/Extenders/ConfigPCF8574.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_A4988\Sturing_A4988.ino"
set "TEST_NAAM=A4988 uitgeschakeld"
set "TEST_FLAGS=-DSTURING_A4988_AANTAL=0 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE"
set "VERWACHTE_FOUT=Zet STURING_A4988_AANTAL in src/Configuratie/Sturingen/ConfigA4988.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_L293D\Sturing_L293D.ino"
set "TEST_NAAM=L293D uitgeschakeld"
set "TEST_FLAGS=-DSTURING_L293D_AANTAL=0 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE"
set "VERWACHTE_FOUT=Zet STURING_L293D_AANTAL in src/Configuratie/Sturingen/ConfigL293D.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_L298N\Sturing_L298N.ino"
set "TEST_NAAM=L298N uitgeschakeld"
set "TEST_FLAGS=-DSTURING_L298N_AANTAL=0 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE"
set "VERWACHTE_FOUT=Zet STURING_L298N_AANTAL in src/Configuratie/Sturingen/ConfigL298N.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_MG996R\Sturing_MG996R.ino"
set "TEST_NAAM=MG996R uitgeschakeld"
set "TEST_FLAGS=-DSTURING_MG996R_AANTAL=0 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE"
set "VERWACHTE_FOUT=Zet STURING_MG996R_AANTAL in src/Configuratie/Sturingen/ConfigMG996R.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_Relais\Sturing_Relais.ino"
set "TEST_NAAM=Relais uitgeschakeld"
set "TEST_FLAGS=-DSTURING_RELAIS_AANTAL=0 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE"
set "VERWACHTE_FOUT=Zet STURING_RELAIS_AANTAL in src/Configuratie/Sturingen/ConfigRelais.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_RGBLED\Sturing_RGBLED.ino"
set "TEST_NAAM=RGBLED uitgeschakeld"
set "TEST_FLAGS=-DSTURING_RGBLED_AANTAL=0 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE"
set "VERWACHTE_FOUT=Zet STURING_RGBLED_AANTAL in src/Configuratie/Sturingen/ConfigRGBLED.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_SG90\Sturing_SG90.ino"
set "TEST_NAAM=SG90 uitgeschakeld"
set "TEST_FLAGS=-DSTURING_SG90_AANTAL=0 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE"
set "VERWACHTE_FOUT=Zet STURING_SG90_AANTAL in src/Configuratie/Sturingen/ConfigSG90.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_ULN2003\Sturing_ULN2003.ino"
set "TEST_NAAM=ULN2003 uitgeschakeld"
set "TEST_FLAGS=-DSTURING_ULN2003_AANTAL=0 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE"
set "VERWACHTE_FOUT=Zet STURING_ULN2003_AANTAL in src/Configuratie/Sturingen/ConfigULN2003.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_WS2812\Sturing_WS2812.ino"
set "TEST_NAAM=WS2812 uitgeschakeld"
set "TEST_FLAGS=-DSTURING_WS2812_AANTAL=0 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE"
set "VERWACHTE_FOUT=Zet STURING_WS2812_AANTAL in src/Configuratie/Sturingen/ConfigWS2812.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_MAX7219\Sturing_MAX7219.ino"
set "TEST_NAAM=MAX7219 uitgeschakeld"
set "TEST_FLAGS=-DSTURING_MAX7219_AANTAL=0 -DDATA_LAYER_CONFIG=DATA_TYPE_NONE"
set "VERWACHTE_FOUT=Zet STURING_MAX7219_AANTAL in src/Configuratie/Sturingen/ConfigMAX7219.h op minstens 1 voor deze test."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_A4988_MCP23017_HardwareTest\Sturing_A4988_MCP23017_HardwareTest.ino"
set "TEST_NAAM=DATA_TYPE_BLUETOOTH_UART vereist DATA_LAYER_BLUETOOTH_UART_AANTAL >= 1"
set "TEST_FLAGS=-DDATA_LAYER_CONFIG=DATA_TYPE_BLUETOOTH_UART -DDATA_LAYER_BLUETOOTH_UART_AANTAL=0"
set "VERWACHTE_FOUT=DATA_TYPE_BLUETOOTH_UART vereist DATA_LAYER_BLUETOOTH_UART_AANTAL >= 1."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_A4988_MCP23017_HardwareTest\Sturing_A4988_MCP23017_HardwareTest.ino"
set "TEST_NAAM=DATA_LAYER_BLUETOOTH_UART_AANTAL > 0 vereist DATA_TYPE_BLUETOOTH_UART in DATA_LAYER_CONFIG"
set "TEST_FLAGS=-DDATA_LAYER_CONFIG=DATA_TYPE_EEPROM_NATIVE -DDATA_LAYER_BLUETOOTH_UART_AANTAL=1"
set "VERWACHTE_FOUT=DATA_LAYER_BLUETOOTH_UART_AANTAL > 0 vereist DATA_TYPE_BLUETOOTH_UART in DATA_LAYER_CONFIG."
call :EXPECT_FAIL

set "TEST_INO=examples\Systeem\GedeeldeBus\Sturingen\Sturing_A4988_MCP23017_HardwareTest\Sturing_A4988_MCP23017_HardwareTest.ino"
set "TEST_NAAM=DATA_LAYER_BLUETOOTH_UART_AANTAL ondersteunt momenteel maximaal 1 instantie"
set "TEST_FLAGS=-DDATA_LAYER_CONFIG=DATA_TYPE_BLUETOOTH_UART -DDATA_LAYER_BLUETOOTH_UART_AANTAL=2"
set "VERWACHTE_FOUT=DATA_LAYER_BLUETOOTH_UART_AANTAL ondersteunt momenteel maximaal 1 instantie."
call :EXPECT_FAIL

echo.
echo Totaal !TESTS! - OK !OK! - FOUT !FAIL!
if !FAIL! GTR 0 exit /b 1
exit /b 0
