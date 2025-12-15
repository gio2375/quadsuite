@echo off
:: Keep variables local
SETLOCAL ENABLEDELAYEDEXPANSION
:: questo batch installa il pacchetto quad2 con il downloader ..
set VERSION=
set SERVER=



set THIS_HOSTNAME=
:: recupera il nome host della macchina
for /F "" %%i in ('hostname') do set THIS_HOSTNAME=%%i

set installerShellTitle=DisplayNodeDownloader-Installer
title %installerShellTitle%
set myPid=
set displaynode_shellPid=
set version_updater_shellPid=
set check_for_update_shellPid=
set emptyString=
set displaynode_PID=

set PACKAGES_DIR=C:\prd
set PACKAGE_NAME=version_updater
::set HOME_DIR=%PACKAGES_DIR%\%PACKAGE_NAME%
set HOME_DIR=..
set TEMP_DIR=%HOME_DIR%\tmp
set TEMP_DIR2=%HOME_DIR%\tmp_downloader
set INSTALL_DIR=%HOME_DIR%\inst_tmp
set LOG_DIR=%HOME_DIR%\log
set LOG_FILE=%LOG_DIR%\installer.log
::set REDIRECT=nul
set REDIRECT=%LOG_FILE%
set FORCE_REBOOT_FILE=force.reboot
set START_APP_NAME=start_app.exe


cd %TEMP_DIR2%
:: nella directory ci DEVE essere il file VERSION con la versione da installare
for /F "" %%i in ( VERSION ) do ( 
	set VERSION=%%i
)

IF NOT "%VERSION%" == "%emptyString%" (
	echo %date% %Time% Installazione pacchetto displaynode versione %VERSION% >>%REDIRECT%
) ELSE (
	echo Installazione pacchetto displaynode interrotta: versione da installare non trovata. 
	echo %date% %Time% Installazione pacchetto displaynode interrotta: versione da installare non trovata.>>%REDIRECT%
	sleep 10
	exit
)

set SETUP_EXE=displaynode_downloader-%VERSION%.exe	


:: nella directory ci puo' essere il file SERVER con il server da dove scaricare
IF exist SERVER (
	for /F "" %%i in ( SERVER ) do ( 
		set SERVER=%%i
	)
)
IF NOT "%SERVER%" == "%emptyString%" (
	set SETUP_EXE=displaynode_downloader-%VERSION%.exe /server=%SERVER%
)


set "images=cmd.exe"
set /a N_INSTANCE=0
for %%i in (%images%) do (
	echo si cerca displaynode_start dentro %%i  >>%REDIRECT% 2>&1 
   for /f "tokens=2 delims=," %%a in ('tasklist /fi "imagename eq %%i" /v /fo:csv /nh ^| findstr /r "displaynode_start"') do (
	set /a N_INSTANCE=N_INSTANCE + 1
	echo trovata istanza numero !N_INSTANCE! con pid= %%a  >>%REDIRECT% 2>&1  
   )
)


IF NOT "%THIS_HOSTNAME%" == "%emptyString%" ( 
	echo in attesa di chiusura del displaynode via http [http://%THIS_HOSTNAME%:80/exit?value=-1]... >>%REDIRECT% 2>&1
	curl --connect-timeout 2 --max-time 3 --retry 1 http://%THIS_HOSTNAME%:80/exit?value=-1 >>%REDIRECT% 2>&1
	sleep 4
)

for %%i in (%images%) do (
	:: vediamo se c'e' ancora la shell
   for /f "tokens=2 delims=," %%a in ('tasklist /fi "imagename eq %%i" /v /fo:csv /nh ^| findstr /r "displaynode_start"') do (
	set displaynode_shellPid=%%a  
	echo trovata ancora una istanza attiva con pid= %%a  >>%REDIRECT% 2>&1
   )
)
IF NOT "%displaynode_shellPid%" == "%emptyString%" ( 
	:: se fosse ancora presente, si prova la mossa disperata di chiamare su localhost
	echo in attesa di chiusura disperata del displaynode via http [http://127.0.0.1:80/exit?value=-1]... >>%REDIRECT% 2>&1
	curl --connect-timeout 2 --max-time 3 --retry 1 http://127.0.0.1:80/exit?value=-1 >>%REDIRECT% 2>&1
	sleep 4
)


echo chiusura di tutti gli applicativi collegati... >>%REDIRECT% 2>&1

for %%i in (%images%) do (
   for /f "tokens=2 delims=," %%a in ('tasklist /fi "imagename eq %%i" /v /fo:csv /nh ^| findstr /r "displaynode_start"') do taskkill /pid %%a  >>%REDIRECT% 2>&1
)
taskkill /IM QuadManager.exe /F >>%REDIRECT% 2>&1
taskkill /IM background.exe /F >>%REDIRECT% 2>&1
taskkill /IM mviewer.exe /F >>%REDIRECT% 2>&1
taskkill /IM IEBrowser.exe /F >>%REDIRECT% 2>&1
taskkill /IM MBrowser.exe /F >>%REDIRECT% 2>&1
taskkill /IM xviewer.exe /F >>%REDIRECT% 2>&1
taskkill /IM ffviewer.exe /F >>%REDIRECT% 2>&1
taskkill /IM ffviewer2.exe /F >>%REDIRECT% 2>&1
taskkill /IM ShowWindowTaskBar.exe /F >>%REDIRECT% 2>&1
taskkill /IM CtrlManager.exe /F >>%REDIRECT% 2>&1
taskkill /IM SchedulerManager.exe /F >>%REDIRECT% 2>&1
wmic process where 'processgroup=\"quad\"' call terminate >>%REDIRECT% 2>&1

::taskkill /IM chrome.exe /F >>%REDIRECT% 2>&1

sleep 2


echo %date% %Time%  Installazione di %SETUP_EXE% in corso ... >>%REDIRECT% 2>&1
start /WAIT %SETUP_EXE% /silent /sp /suppressmsgboxes /LOG="%LOG_DIR%\displaynode_downloader-%VERSION%.log" >>%REDIRECT% 2>&1
echo %date% %Time% installazione completata >>%REDIRECT% 2>&1

IF exist %FORCE_REBOOT_FILE% (
	echo adesso si riavvia il sistema..
	echo %date% %Time% Si richiede il reboot del sistema %VERSION% >>%REDIRECT% 2>&1
	shutdown -r -t 10 -f -c "Installazione completata. Reboot in corso..."
	
	:: per completare il tutto si fa sparire le prove (o quasi)
	:: se esiste la directory temporanea per l'installazione la cancella con tutti i files
	if exist %TEMP_DIR2% rmdir /S /Q %TEMP_DIR2%  >>%REDIRECT% 2>&1	
	:: obbligatorio !!
	exit
)

IF %N_INSTANCE% GTR 1 (
	echo %date% %Time% Rilevate piu' istanze: si richiede il reboot del sistema %VERSION% >>%REDIRECT% 2>&1
	shutdown -r -t 10 -f -c "Installazione completata. Reboot in corso..."
	
	:: per completare il tutto si fa sparire le prove (o quasi)
	:: se esiste la directory temporanea per l'installazione la cancella con tutti i files
	if exist %TEMP_DIR2% rmdir /S /Q %TEMP_DIR2%  >>%REDIRECT% 2>&1	
	:: obbligatorio !!
	exit	
)

echo adesso si riavvia il quad senza vbscript..  >>%REDIRECT% 2>&1
::wscript //e:vbscript "riavvio.vbs"

set STARTUSERPATH=%APPDATA%\Microsoft\Windows\Start Menu\Programs\Startup
set STARTALLUSERPATH=%ProgramData%\Microsoft\Windows\Start Menu\Programs\Startup
set LINK_NAME=displaynode_start.bat.lnk
IF exist "%STARTALLUSERPATH%\%LINK_NAME%" (
	echo si lancia il quad dallo startup all users >>%REDIRECT% 2>&1
	%START_APP_NAME% -p "%STARTALLUSERPATH%\%LINK_NAME%" -a -w 1  >>%REDIRECT% 2>&1
) ELSE (
	IF exist "%STARTUSERPATH%\%LINK_NAME%" (
		echo si lancia il quad dallo startup utente >>%REDIRECT% 2>&1
		%START_APP_NAME% -p "%STARTUSERPATH%\%LINK_NAME%" -a -w 1  >>%REDIRECT% 2>&1
	) ELSE (
		echo il path %STARTALLUSERPATH%\%LINK_NAME% non esiste >>%REDIRECT% 2>&1
		echo il path %STARTUSERPATH%\%LINK_NAME% non esiste >>%REDIRECT% 2>&1
		echo %date% %Time% non so come far ripartire il quad: devo fare il reboot della macchina >>%REDIRECT% 2>&1
		shutdown -r -t 10 -f -c "Installazione completata. Reboot in corso..."
		if exist %TEMP_DIR2% rmdir /S /Q %TEMP_DIR2%  >>%REDIRECT% 2>&1
		exit
	)
)


sleep 15	

:: per completare il tutto si fa sparire le prove (o quasi)
:: se esiste la directory temporanea per l'installazione la cancella con tutti i files
if exist %TEMP_DIR2% rmdir /S /Q %TEMP_DIR2%  >>%REDIRECT% 2>&1


for /f "tokens=2" %%a in ('tasklist /v ^| findstr /c:"QuadManager.exe"') do set displaynode_shellPid=%%a
IF "%displaynode_shellPid%" == "%emptyString%" ( 
	echo %date% %Time% il displaynode non e' ripartito: devo fare il reboot della macchina >>%REDIRECT% 2>&1
	shutdown -r -t 10 -f -c "Installazione completata. Reboot in corso..."
	sleep 3
)	


:: obbligatorio !!
exit



:: http://versionsrv/get_package_list.php?path=dt6/displaynode/&hostname=d0610040&username=viabilita&password=viabilita