@echo off
set ROOT=%~dp0

IF "%1"=="" (
	echo Manca la versione come parametro d'ingresso
	GOTO uscita
)
:: VARIABILI DI AMBIENTE
set VERSION=%1

CALL :CREA_PACCHETTO quad2
CALL :CREA_PACCHETTO displaynode


:: si esce	
: uscita
::PAUSE > NUL
:: obbligatorio !!
exit


:CREA_PACCHETTO
cd %ROOT%
set APPNAME=%1
set SETUP_DIR=downloader_%APPNAME%
set SETUP_NAME=..\..\output\%APPNAME%_downloader-%VERSION%.exe
set PACKAGE_NAME=..\..\output\%APPNAME%-inst-%VERSION%.zip
set COMPRESS_APP_NAME=C:\Program Files\7-Zip\7z.exe
set VERSION_FILE=
::set REDIRECT=nul

:: se non esiste la directory esce
if not exist %SETUP_DIR% (
	echo La cartella %SETUP_DIR% non esiste: il pacchetto %APPNAME% non puo' essere creato
	GOTO:EOF
)
cd %SETUP_DIR%
:: se non esiste il setup esce
if not exist %SETUP_NAME% (
	echo Il setup %SETUP_NAME% non esiste: il pacchetto %APPNAME% non puo' essere creato
	GOTO:EOF
)
echo Creazione pacchetto %APPNAME% %VERSION% 

echo adesso preparo il file di versione VERSION
echo.
echo %VERSION%> VERSION

echo adesso si lancia la compressione

"%COMPRESS_APP_NAME%" a -tzip %PACKAGE_NAME% -i!* %SETUP_NAME%
GOTO:EOF