@echo off
:: Keep variables local
SETLOCAL ENABLEDELAYEDEXPANSION

IF "%1"=="" (
	echo Manca FILEFILTER come parametro d'ingresso
	GOTO uscita
)
set "FILEFILTER=%1"

IF "%2"=="" (
	echo Manca SOURCEFOLDER come parametro d'ingresso
	GOTO uscita
)
set /A SOURCEFOLDER=%2

IF "%3"=="" (
	echo Manca DESTFOLDER come parametro d'ingresso
	GOTO uscita
)
set "DESTFOLDER=%3"

set HOME_DIR=C:\prd\quad2\bin\ffmpeg\bin\temp
set LOG_FILE=control_recording.log
::set REDIRECT=nul
set REDIRECT=%HOME_DIR%\%LOG_FILE%
set emptyString=
set /A RET=0
::set OUTPUTDIR=%OUTPUTDIR:\=/%

set /A DAYS=3
set "EXCLUDEFILEFILTER=*.txt"

echo.
echo.
echo %DATE% %TIME% *************** control_recording start **************** >>%REDIRECT% 2>&1

CALL :MOVE_FILES_IN_FOLDER "%SOURCEFOLDER%" "%DESTFOLDER%" "%FILEFILTER%"

::si cancellano i files temporanei + vecchi di 3 gg
CALL :DELETE_FILES_OLDER_THAN_NEW "%DESTFOLDER%" "%FILEFILTER%" 2

::si cancellano i files di grafica + vecchi di 3 gg
::CALL :DELETE_FILES_OLDER_THAN "D:\NotiziariTV\Grafica" "*.bmp" 3


::CALL :DELETE_FILES_OLDER_THAN "C:\prd\TVNews\log" "BKY_srv.log.2* backup_*.zip" 7 "BKY_srv.log"
::CALL :ZIP_DAY_FILES "C:\prd\TVNews\log" "BKY_srv.log.2*" 2
::CALL :MOVE_FILES_IN_DAY_FOLDER "D:\video\SKY\urbano\request" "*.png *.jpg *.avi *.tmp" 1
::CALL :DELETE_FOLDERS_OLDER_THAN "D:\video\SKY\urbano\request" "back*_*" 3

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

SET _options=/MOV /R:0 /W:0 /LOG+:%REDIRECT% /NFL /NDL /XD "%DESTFOLDER%" %EXCLUDEFILEFILTER%
:: /R:n :: number of Retries
:: /W:n :: Wait time between retries
:: /LOG :: Output log file
:: /NFL :: No file logging
:: /NDL :: No dir logging

ROBOCOPY "%SOURCEFOLDER%" "%DESTFOLDER%" %FILEFILTER% %_options% 
GOTO:EOF


:DELETE_FILES_OLDER_THAN_NEW
REM ELIMINA DA UNA CARTELLA I FILES + VECCHI DI UNA CERTA DATA CON UN FILTRO
set "SOURCEFOLDER=%~1"
set "FILEFILTER=%~2"
set /A HOURS=%~3


CALL :FORMATDATESPAN_EUROPA 0
set DESTFOLDER=%SOURCEFOLDER%\temp_%DATESTR%

ECHO moving files (%FILEFILTER% - %HOURS% hours older) from %SOURCEFOLDER% to %DESTFOLDER% >>%REDIRECT% 2>&1

if not exist "%DESTFOLDER%" (
	mkdir "%DESTFOLDER%" >>%REDIRECT% 2>&1
)	

SET _options=/RS /RCY /DB#%HOURS%H  /IN%FILEFILTER%
:: /R:n :: number of Retries
:: /W:n :: Wait time between retries
:: /LOG :: Output log file
:: /NFL :: No file logging
:: /NDL :: No dir logging
:: /NS :: No file sizes
:: /NC :: No file classes
:: /NP :: No progress of the copying operation

"C:\prd\quad2\bin\ffmpeg\bin\temp\XXCOPY.exe" "%SOURCEFOLDER%" "%DESTFOLDER%" %_options% 
ECHO deleting temp directory %DESTFOLDER% >>%REDIRECT% 2>&1
rmdir "%DESTFOLDER%" /S /Q >>%REDIRECT% 2>&1
GOTO:EOF


:DELETE_FILES_OLDER_THAN
REM ELIMINA DA UNA CARTELLA I FILES + VECCHI DI UNA CERTA DATA CON UN FILTRO
set "SOURCEFOLDER=%~1"
set "FILEFILTER=%~2"
set /A DAYS=%~3
IF NOT "%~4" == "%emptyString%" ( 
	set "EXCLUDEFILEFILTER= /XF %~4"		
) ELSE ( 		
	set "EXCLUDEFILEFILTER="
)

CALL :FORMATDATESPAN_EUROPA 0
set DESTFOLDER=%SOURCEFOLDER%\temp_%DATESTR%

ECHO moving files (%FILEFILTER% - %DAYS% days older) from %SOURCEFOLDER% to %DESTFOLDER% >>%REDIRECT% 2>&1

if not exist "%DESTFOLDER%" (
	mkdir "%DESTFOLDER%" >>%REDIRECT% 2>&1
)	
SET /A MINAGE=%DAYS%
SET _what=%FILEFILTER%
SET _options=/MOV /MINAGE:%MINAGE% /R:0 /W:0 /LOG+:%REDIRECT% /NFL /NDL /NS /NC /NP /XD "%DESTFOLDER%" %EXCLUDEFILEFILTER%
:: /R:n :: number of Retries
:: /W:n :: Wait time between retries
:: /LOG :: Output log file
:: /NFL :: No file logging
:: /NDL :: No dir logging
:: /NS :: No file sizes
:: /NC :: No file classes
:: /NP :: No progress of the copying operation

ROBOCOPY "%SOURCEFOLDER%" "%DESTFOLDER%" %_what% %_options% 
ECHO deleting temp directory %DESTFOLDER% >>%REDIRECT% 2>&1
rmdir "%DESTFOLDER%" /S /Q >>%REDIRECT% 2>&1
GOTO:EOF



:DELETE_FOLDERS_OLDER_THAN
REM ELIMINA DA UNA CARTELLA LE SOTTOCARTELLE + VECCHIE DI UNA CERTA DATA CON UN FILTRO
set "SOURCEFOLDER=%~1"
set "FILEFILTER=%~2"
set /A DAYS=%~3

ECHO deleting directories (%FILEFILTER% - %DAYS% days older) from %SOURCEFOLDER% >>%REDIRECT% 2>&1
%HOME_DIR%\FORFILES.exe /P "%SOURCEFOLDER%" /M %FILEFILTER% /D -%DAYS% /C "cmd /c RMDIR @path /S /Q"  >>%REDIRECT% 2>&1
:: if @isdir==TRUE  NON FUNZIONA !!???
GOTO:EOF


:MOVE_FILES_IN_DAY_FOLDER
REM SPOSTA IN UNA CARTELLA DI ARCHIVIO I FILES DI UN CERTO GIORNO CON UN FILTRO
set "SOURCEFOLDER=%~1"
set "FILEFILTER=%~2"
set /A DAYS=%~3
IF NOT "%~4" == "%emptyString%" ( 
	set "EXCLUDEFILEFILTER= /XF %~4"		
) ELSE ( 		
	set "EXCLUDEFILEFILTER="
)
CALL :FORMATDATESPAN_EUROPA -%DAYS%
set DESTFOLDER=%SOURCEFOLDER%\backup_%DATESTR%

ECHO moving files (%FILEFILTER% - %DAYS% days older) from %SOURCEFOLDER% to %DESTFOLDER% >>%REDIRECT% 2>&1

if not exist "%DESTFOLDER%" (
	mkdir "%DESTFOLDER%" >>%REDIRECT% 2>&1
)	
SET /A MAXAGE=%DAYS% + 1
SET /A MINAGE=%DAYS%
SET _options=/MOV /MAXAGE:%MAXAGE% /MINAGE:%MINAGE% /R:0 /W:0 /LOG+:%REDIRECT% /NFL /NDL /XD "%DESTFOLDER%" %EXCLUDEFILEFILTER%
:: /R:n :: number of Retries
:: /W:n :: Wait time between retries
:: /LOG :: Output log file
:: /NFL :: No file logging
:: /NDL :: No dir logging

ROBOCOPY "%SOURCEFOLDER%" "%DESTFOLDER%" %FILEFILTER% %_options% 
GOTO:EOF

:ZIP_DAY_FILES
REM ARCHIVIA, IN UNO ZIP, I FILES DI UNA CARTELLA DI UN CERTO GIORNO CON UN FILTRO
set "SOURCEFOLDER=%~1"
set "FILEFILTER=%~2"
set /A DAYS=%~3
set "EXCLUDEFILEFILTER=%~4"		

CALL :MOVE_FILES_IN_DAY_FOLDER "%SOURCEFOLDER%" "%FILEFILTER%" %DAYS% "%EXCLUDEFILEFILTER%"



%HOME_DIR%\7za.exe a "%DESTFOLDER%.zip" "%DESTFOLDER%\*" 
echo archive of %DESTFOLDER%, result:%ERRORLEVEL% >>%REDIRECT% 2>&1
if exist %DESTFOLDER%.zip (
	REM se lo zip non e' fallito si cancella la cartella
	echo archivio %DESTFOLDER%.zip creato: si procede con la cancellazione della cartella %DESTFOLDER% >>%REDIRECT% 2>&1
	rmdir "%DESTFOLDER%" /S /Q >>%REDIRECT% 2>&1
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
