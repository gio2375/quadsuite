@echo off
:: tool per avvio
title quadtemp_starttemp

set STOP_FILE=stop.file
set PAUSE_FILE=pause.file
set EXTRA_BATCH=start_extra.bat

set CONFFILE=..\dat\quad2.conf
IF NOT "%1"=="" (
	set CONFFILE=%1
)

set INSTANCE=_0
IF NOT "%2"=="" (
	set INSTANCE=_%2
)

set emptyString=
set quad2_startShellTitle=quad2_start%INSTANCE%
set quad2_start_shellPid=

for /f "tokens=2" %%a in ('tasklist /v ^| findstr /c:"%quad2_startShellTitle%"') do set quad2_start_shellPid=%%a
IF NOT "%quad2_start_shellPid%" == "%emptyString%" ( 
	:: se fosse presente una altra istanza, si avverte e poi si esce
	echo e' presente un'altra istanza del Quad [title=%quad2_startShellTitle%] [PID=%quad2_start_shellPid%], esco..
	sleep 15
::	pause > nul
	exit
)

title %quad2_startShellTitle%

:: se esiste il file di stop, cancellalo
if exist %STOP_FILE% del /F %STOP_FILE% >> nul

:: se esiste il file di pause, cancellalo
if exist %PAUSE_FILE% del /F %PAUSE_FILE% >> nul


:: if exist %EXTRA_BATCH% start /min %EXTRA_BATCH%


sleep 2

:start_cycle

:: se esiste il file di pause, si va in pausa
if exist %PAUSE_FILE% goto pause_cycle

:: se esiste il file di stop, si cancella e si esce
if exist %STOP_FILE% goto del_stop

:: se esiste il batch aggiuntivo lo eseguo e aspetto l'uscita
if exist %EXTRA_BATCH% start /wait /min %EXTRA_BATCH%


QuadManager.exe -f %CONFFILE%  >nul 2>&1

echo QuadManager return code: %errorlevel%

if "%errorlevel%"=="1" (
	echo restart program
	goto start_cycle
)
if "%errorlevel%"=="102" (
	echo Configuration not loaded: try to restart
	sleep 4
	goto start_cycle
)
if "%errorlevel%"=="9020" (
	echo "Impossible to run the specified program (QuadManager.exe)"
	goto error_step
)

echo exit from program
sleep 2
exit

:del_stop
del /F %STOP_FILE% >> nul 2>&1
exit


:pause_cycle
sleep 10
if exist %PAUSE_FILE% goto pause_cycle
goto start_cycle

:error_step
pause > nul 
exit