@echo off
:: Keep variables local
SETLOCAL ENABLEDELAYEDEXPANSION

IF "%1"=="" (
	echo Manca FILEFILTER come parametro d'ingresso
	GOTO uscita
)
set "FILEFILTER=%1"
set FILEFILTER=%FILEFILTER:/=\%

IF "%2"=="" (
	echo Manca SOURCEFOLDER come parametro d'ingresso
	GOTO uscita
)
set "SOURCEFOLDER=%2"
set SOURCEFOLDER=%SOURCEFOLDER:/=\%

IF "%3"=="" (
	echo Manca DESTFOLDER come parametro d'ingresso
	GOTO uscita
)
set "DESTFOLDER=%3"
set DESTFOLDER=%DESTFOLDER:/=\%

set SCRIPT_DIR=%~dp0
set LOG_FILE=control_recording.log
set REDIRECT=nul
::set REDIRECT=%SOURCEFOLDER%\%LOG_FILE%
set emptyString=
set /A RET=0
::set OUTPUTDIR=%OUTPUTDIR:\=/%

set /A DAYS=3
set "EXCLUDEFILEFILTER=*.txt"

echo.
echo.
echo %DATE% %TIME% *************** control_recording start **************** >>%REDIRECT% 2>&1

::CALL :MOVE_FILES_IN_FOLDER "%SOURCEFOLDER%" "%DESTFOLDER%" "%FILEFILTER%"
CALL :MOVE_VIDEOS "%SOURCEFOLDER%" "%DESTFOLDER%" "%FILEFILTER%"

::pause >nul


set /A RET=%ERRORLEVEL%
echo %DATE% %TIME% *************** control_recording exit **************** >>%REDIRECT% 2>&1


:: si esce	
: uscita
::PAUSE > NUL
:: obbligatorio !!
exit /B %RET%





:: ****************************************************************************************************
:: ****************************************************************************************************
:: ************ FUNZIONI ******************************************************************************
:: ****************************************************************************************************
:: ****************************************************************************************************
:MOVE_FILES_IN_FOLDER
REM SPOSTA IN UNA CARTELLA DI ARCHIVIO I FILES CON UN FILTRO
set "SOURCEFOLDER=%~1"
set "DESTFOLDER=%~2"
set "FILEFILTER=%~3"
IF NOT "%~4" == "%emptyString%" ( 
	set "EXCLUDEFILEFILTER= /XF %~4"		
) ELSE ( 		
	set "EXCLUDEFILEFILTER="
)

ECHO moving files (%FILEFILTER%) from %SOURCEFOLDER% to %DESTFOLDER% >>%REDIRECT% 2>&1

if not exist "%DESTFOLDER%" (
	mkdir "%DESTFOLDER%" >>%REDIRECT% 2>&1
)	

MOVE /Y "%SOURCEFOLDER%%FILEFILTER%" "%DESTFOLDER%"
GOTO:EOF



:MOVE_VIDEOS
REM SPOSTA IN UNA CARTELLA DI ARCHIVIO I FILES CON UN FILTRO
set "SOURCEFOLDER=%~1"
set SOURCEFOLDER2=%SOURCEFOLDER:"=%
set "DESTFOLDER=%~2"
set DESTFOLDER=%DESTFOLDER:"=%
set "FILEFILTER=%~3"
::Set FILEFILTER=%FILEFILTER:"=%
for %%i in ("%SOURCEFOLDER%%FILEFILTER%") do (
	if not exist "%DESTFOLDER%%%~ni.mp4" (
		echo "%DESTFOLDER%%%~ni.mp4" non esiste  >>%REDIRECT% 2>&1
		%SCRIPT_DIR%\ffmpeg\bin\fffmpeg.exe -i "%%i" -c:v copy -an -movflags faststart -y "%DESTFOLDER%%%~ni.mp4"
		DEL %%i >>%REDIRECT% 2>&1
	) else (
		echo "%DESTFOLDER%%%~ni.mp4" esiste: lo cancello >>%REDIRECT% 2>&1
		DEL %%i >>%REDIRECT% 2>&1
	)
)
GOTO:EOF


:FORMATDATESPAN_EUROPA
REM FORMATTA LA DATA IN FORMATO EUROPEO CON UNO SPAN
CALL :DATETOJULIAN_EUROPE %DATE%
SET /A NEWDATE=JDN+%1
CALL :JULIANTODATE_EUROPE %NEWDATE%
GOTO:EOF


:DATETOJULIAN_EUROPE
REM CONVERT DATE TO JULIAN DAY NUMBER
REM ANTONIO PEREZ AYALA
REM GET DAY, MONTH, YEAR VALUES
FOR /F "TOKENS=1-3 DELIMS=/" %%A IN ("%1") DO SET DD=%%A& SET MM=%%B& SET YY=%%C
REM ELIMINATE LEFT ZEROS
SET /A DD=10%DD% %% 100, MM=10%MM% %% 100
REM CALCULATE JULIAN DAY NUMBER
IF %MM% LSS 3 SET /A MM+=12, YY-=1
SET /A A=YY/100, B=A/4, C=2-A+B, E=36525*(YY+4716)/100, F=306*(MM+1)/10, JDN=C+DD+E+F-1524
GOTO:EOF


:JULIANTODATE_EUROPE
REM CONVERT JULIAN DAY NUMBER TO DAY, MONTH, YEAR
REM ANTONIO PEREZ AYALA
SET /A W=(%1*100-186721625)/3652425, X=W/4, A=%1+1+W-X, B=A+1524, C=(B*100-12210)/36525, D=36525*C/100, E=(B-D)*10000/306001, F=306001*E/10000, DD=B-D-F, MM=E-1, YY=C-4716
IF %MM% GTR 12 SET /A MM-=12, YY+=1
REM INSERT LEFT ZEROS, IF NEEDED
IF %DD% LSS 10 SET DD=0%DD%
IF %MM% LSS 10 SET MM=0%MM%
REM SHOW THE DATE
SET  DATESTR=%YY%_%MM%_%DD%
GOTO:EOF


:FORMATDATESPAN_AMERICA
echo "DATE=%DATE%"
echo "SPAN=%1"
CALL :DATETOJULIAN_AMERICA %DATE%
SET /A NEWDATE=JDN+%1
CALL :JULIANTODATE_AMERICA %NEWDATE%
GOTO:EOF

:DATETOJULIAN_AMERICA
REM CONVERT DATE TO JULIAN DAY NUMBER
REM ANTONIO PEREZ AYALA
REM GET MONTH, DAY, YEAR VALUES
FOR /F "TOKENS=1-3 DELIMS=/" %%A IN ("%1") DO SET MM=%%A& SET DD=%%B& SET YY=%%C
REM ELIMINATE LEFT ZEROS
SET /A DD=10%DD% %% 100, MM=10%MM% %% 100
REM CALCULATE JULIAN DAY NUMBER
IF %MM% LSS 3 SET /A MM+=12, YY-=1
SET /A A=YY/100, B=A/4, C=2-A+B, E=36525*(YY+4716)/100, F=306*(MM+1)/10, JDN=C+DD+E+F-1524
GOTO:EOF


:JULIANTODATE_AMERICA
REM CONVERT JULIAN DAY NUMBER TO MONTH, DAY, YEAR
REM ANTONIO PEREZ AYALA
SET /A W=(%1*100-186721625)/3652425, X=W/4, A=%1+1+W-X, B=A+1524, C=(B*100-12210)/36525, D=36525*C/100, E=(B-D)*10000/306001, F=306001*E/10000, DD=B-D-F, MM=E-1, YY=C-4716
IF %MM% GTR 12 SET /A MM-=12, YY+=1
REM INSERT LEFT ZEROS, IF NEEDED
IF %DD% LSS 10 SET DD=0%DD%
IF %MM% LSS 10 SET MM=0%MM%
REM SHOW THE DATE
SET  DATESTR=%YY%_%MM%_%DD%
GOTO:EOF
