@echo off

:: VARIABILI DI AMBIENTE
set PACKAGES_DIR=C:\prd
set PACKAGE_NAME=version_updater
::set HOME_DIR=%PACKAGES_DIR%\%PACKAGE_NAME%
set HOME_DIR=..
set TEMP_DIR=%HOME_DIR%\tmp
set TEMP_DIR2=%HOME_DIR%\tmp_downloader
set LOG_DIR=%HOME_DIR%\log
set START_APP_NAME=start_app.exe
set INSTALLER_NAME=instdownloader.bat
set LOG_FILE=%LOG_DIR%\installer.log
::set REDIRECT=nul
set REDIRECT=%LOG_FILE%

title QuadXCore-PreInstaller

echo Preparazione all'installazione pacchetto quad2core 

:: se non esiste crea la directory temporanea per l'installazione
if not exist %TEMP_DIR2% mkdir %TEMP_DIR2% >>%REDIRECT% 2>&1

echo cancello tutti i files da %TEMP_DIR2%
for %%j in (%TEMP_DIR2%\*) do ( del /F %%j >>%REDIRECT% 2>&1 )

echo copio tutti i files da %TEMP_DIR% a %TEMP_DIR2%
for %%j in (%TEMP_DIR%\*) do ( copy %%j %TEMP_DIR2% >>%REDIRECT% 2>&1 ) 
::echo copio anche %START_APP_NAME%
::copy %START_APP_NAME% %TEMP_DIR2% >>%REDIRECT% 2>&1

echo adesso si lancia il vero installatore
%START_APP_NAME% -p "%TEMP_DIR2%\%INSTALLER_NAME%" -a -w 5  >>%REDIRECT% 2>&1


:: si esce	

:: obbligatorio !!
exit
