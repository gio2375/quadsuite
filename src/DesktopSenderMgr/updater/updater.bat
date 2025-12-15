@echo off
set SCRIPT_DIR=%~dp0
:: ci si posiziona nella cartella del batch
cd %~dp0

IF "%1"=="" (
	echo Manca il setup di aggiornamento
	GOTO uscita
)

set SETUP_EXE=%1
set CLOSECMD=%2
set LOG_FILE=%3

IF "%LOG_FILE%"=="" (
	set LOG_FILE=DesktopSender_Updater.log
)


set installerShellTitle=DesktopSender-Updater
title %installerShellTitle%
set emptyString=
set desktop_sender_PID=
set desktop_sender_EXE=DesktopSenderMgr.exe


set REDIRECT=nul
::set REDIRECT=%LOG_FILE%

echo %date% %Time% SETUP_EXE: %SETUP_EXE% >>%REDIRECT% 2>&1
echo %date% %Time% CLOSECMD: %CLOSECMD% >>%REDIRECT% 2>&1
echo %date% %Time% LOG_FILE: %LOG_FILE% >>%REDIRECT% 2>&1


for /f "tokens=2" %%a in ('tasklist /v ^| findstr /c:"%desktop_sender_EXE%"') do set desktop_sender_PID=%%a
echo %date% %Time% PID desktop_sender %desktop_sender_PID% >>%REDIRECT% 2>&1


IF NOT .%CLOSECMD%==. ( 
	echo in attesa di chiusura del desktop_sender via http [%CLOSECMD%]... >>%REDIRECT% 2>&1
	curl --connect-timeout 2 --max-time 3 --retry 1 %CLOSECMD% >>%REDIRECT% 2>&1
	sleep 1
)

set desktop_sender_PID=
for /f "tokens=2" %%a in ('tasklist /v ^| findstr /c:"%desktop_sender_EXE%"') do set desktop_sender_PID=%%a

IF NOT .%desktop_sender_PID%==. ( 
	:: se fosse ancora presente, si killa la shell di lancio del desktop_sender
	echo in attesa di chiusura del desktop_sender via kill...
	taskkill /FI "PID eq %desktop_sender_PID%" /IM cmd.exe /F >>%REDIRECT% 2>&1
	sleep 1
)

echo in attesa di chiusura degli applicativi collegati... >>%REDIRECT% 2>&1

taskkill /IM DesktopSenderMgr.exe /F >>%REDIRECT% 2>&1
taskkill /IM WindowSearch.exe /F >>%REDIRECT% 2>&1
taskkill /IM fffmpeg.exe /F >>%REDIRECT% 2>&1

sleep 1


echo %date% %Time%  Installazione aggiornamento desktop_sender in corso ... [%SETUP_EXE%] >>%REDIRECT% 2>&1
start "" /WAIT %SETUP_EXE% >>%REDIRECT% 2>&1
echo %date% %Time% installazione completata >>%REDIRECT% 2>&1

sleep 1	
echo adesso si riavvia il desktop_sender..
cd ..\bin

start "" DesktopSenderMgr.exe >>%REDIRECT% 2>&1
sleep 1	

:: per completare il tutto si fa sparire le prove (o quasi)
:: se esiste la directory temporanea per l'installazione la cancella con tutti i files
(goto) 2>nul & rmdir /S /Q "%SCRIPT_DIR%"
::if exist %SCRIPT_DIR% rmdir /S /Q %SCRIPT_DIR%  >>NUL 2>&1


GOTO uscita




:: si esce	
: uscita
:: obbligatorio !!
exit



