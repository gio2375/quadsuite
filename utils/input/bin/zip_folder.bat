@echo off
:: Keep variables local
SETLOCAL ENABLEDELAYEDEXPANSION

set HOME_DIR=.
set LOG_FILE=ZIP_FOLDER.log
set REDIRECT=nul
::set REDIRECT=%HOME_DIR%\%LOG_FILE%
set emptyString=

echo %DATE% %TIME% *************** ZIP_FOLDER start **************** >>%REDIRECT% 2>&1
echo %DATE% %TIME% %1  %2  %3  >>%REDIRECT% 2>&1

set SOURCEFILE="..\status"
set SOURCEFOLDER="..\status"
set DESTFOLDER="..\archive\status\abc"
IF "%1"=="unzip" (
	IF NOT "%2"=="" (
		set "SOURCEFILE=%~2"
	)
	echo %DATE% %TIME% src = %SOURCEFILE% >>%REDIRECT% 2>&1
	IF NOT "%3"=="" (
		set "DESTFOLDER=%~3"
	)
	echo %DATE% %TIME% dst = %DESTFOLDER% >>%REDIRECT% 2>&1

::	CALL :UNZIP_FILE "%SOURCEFILE%" "%DESTFOLDER%"
	CALL :UNZIP_FILE "%~2" "%~3"
	GOTO:USCITA
)

IF NOT "%2"=="" (
	set "SOURCEFOLDER=%~2"
)
echo %DATE% %TIME% src = %SOURCEFOLDER% >>%REDIRECT% 2>&1
IF NOT "%3"=="" (
	set "DESTFOLDER=%~3"
)
echo %DATE% %TIME% dst = %DESTFOLDER% >>%REDIRECT% 2>&1

echo.
echo.

::CALL :COPY_FILES_IN_A_FOLDER "%SOURCEFOLDER%" "%DESTFOLDER%"

CALL :ZIP_FOLDER "%DESTFOLDER%"


::pause >nul

:USCITA
echo %DATE% %TIME% *************** ZIP_FOLDER exit **************** >>%REDIRECT% 2>&1

exit /B %ERRORLEVEL%





:: ****************************************************************************************************
:: ****************************************************************************************************
:: ************ FUNZIONI ******************************************************************************
:: ****************************************************************************************************
:: ****************************************************************************************************

:ZIP_FOLDER
REM ARCHIVIA, IN UNO ZIP, I FILES DI UNA CARTELLA
set "DESTFOLDER=%~1"

%HOME_DIR%\7za.exe a -aoa -y "%DESTFOLDER%.zip" "%DESTFOLDER%" 
echo archive of %DESTFOLDER%, result:%ERRORLEVEL% >>%REDIRECT% 2>&1
if exist "%DESTFOLDER%.zip" (
	REM se lo zip non e' fallito si cancella la cartella
	echo archivio %DESTFOLDER%.zip creato: si procede con la cancellazione della cartella %DESTFOLDER% >>%REDIRECT% 2>&1
	rmdir "%DESTFOLDER%" /S /Q >>%REDIRECT% 2>&1
)	
GOTO:EOF


:UNZIP_FILE
set "SOURCEFILE=%~1"
set "DESTFOLDER=%~2"

IF "%DESTFOLDER:~-1%"=="\" SET DESTFOLDER=%DESTFOLDER:~0,-1%
IF "%DESTFOLDER:~-1%"=="/" SET DESTFOLDER=%DESTFOLDER:~0,-1%

%HOME_DIR%\7za.exe x "%SOURCEFILE%"  -o"%DESTFOLDER%" -r -y -aoa
echo unzip of %SOURCEFILE% into dir %DESTFOLDER%, result:%ERRORLEVEL% >>%REDIRECT% 2>&1
GOTO:EOF




:COPY_FILES_IN_A_FOLDER
REM COPIA IN UNA CARTELLA DI ARCHIVIO I FILES DI UN CERTA CARTELLA
set "SOURCEFOLDER=%~1"
set "DESTFOLDER=%~2"

ECHO copy files from %SOURCEFOLDER% to %DESTFOLDER% >>%REDIRECT% 2>&1

if exist "%DESTFOLDER%" (
	rmdir "%DESTFOLDER%" /S /Q >>%REDIRECT% 2>&1
)	

SET _options=/R:0 /W:0 /LOG+:%REDIRECT% /NFL /NDL 
:: /R:n :: number of Retries
:: /W:n :: Wait time between retries
:: /LOG :: Output log file
:: /NFL :: No file logging
:: /NDL :: No dir logging

ROBOCOPY "%SOURCEFOLDER%" "%DESTFOLDER%" %_options% 
GOTO:EOF
