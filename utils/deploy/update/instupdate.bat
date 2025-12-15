@echo off
:: questo batch installa il pacchetto quad2 update.
:: prima di installare effettua alcuni controlli su versioni presenti, necessarie, core, milestones, ..
set VERSION=3.3.3
set NEEDED_VERSION=3.3.1
set NEEDED_CORE_VERSION=0.0.1
set CURRENT_VERSION=
set CURRENT_CORE_VERSION=

set installerShellTitle=QuadX-Installer
title %installerShellTitle%
set myPid=
set quad2_shellPid=
set version_updater_shellPid=
set check_for_update_shellPid=
set emptyString=
set quad2_PID=

set PACKAGES_DIR=C:\prd
set PACKAGE_NAME=version_updater
set HOME_DIR=%PACKAGES_DIR%\%PACKAGE_NAME%
set TEMP_DIR=%HOME_DIR%\tmp
set TEMP_DIR2=%HOME_DIR%\tmp_update
set INSTALL_DIR=%HOME_DIR%\inst_tmp
set LOG_DIR=%HOME_DIR%\log
set LOG_FILE=%LOG_DIR%\install_quad2update.log
::set REDIRECT=nul
set REDIRECT= %LOG_FILE%

:: ci si sposta sulla cartella di lavoro, altrimenti le sleep non funzionano
cd %TEMP_DIR2%


echo %date% %Time% Praparazione all'installazione aggiornamento quad2 versione %VERSION% >%REDIRECT%


:: ****************************************************************************
:: *************CONTROLLI DI VERSIONE******************************************
:: ****************************************************************************
set QUAD_DIR=%PACKAGES_DIR%\quad2
set QUAD_CORE_DIR=%PACKAGES_DIR%\quad2core
set VERSION_FILE=%QUAD_DIR%\VERSION
set CORE_VERSION_FILE=%QUAD_CORE_DIR%\VERSION



:: se non esistono i file di versione si esce
if not exist %VERSION_FILE% (
	echo %date% %Time% non esiste il file di versione %VERSION_FILE% >>%REDIRECT%
	goto uscita
) 	
if not exist %CORE_VERSION_FILE% (
	echo %date% %Time% non esiste il file di versione %CORE_VERSION_FILE% >>%REDIRECT%
	goto uscita
) 

:: leggo le versioni dei pacchetti
set /p CURRENT_VERSION= <%VERSION_FILE%
set /p CURRENT_CORE_VERSION= <%CORE_VERSION_FILE%
sleep 1
echo %date% %Time% CURRENT_VERSION=%CURRENT_VERSION% >>%REDIRECT% 2>&1
echo %date% %Time% CURRENT_CORE_VERSION=%CURRENT_CORE_VERSION% >>%REDIRECT% 2>&1



:: se non esistono le versioni si esce
IF "%CURRENT_VERSION%" == "%emptyString%" ( 
	echo %date% %Time% non esiste la versione del quad in %CORE_VERSION_FILE% >>%REDIRECT% 2>&1
	goto uscita
)
IF "%CURRENT_CORE_VERSION%" == "%emptyString%" ( 
	echo %date% %Time% non esiste la versione del quad2core in %CORE_VERSION_FILE% >>%REDIRECT% 2>&1
	goto uscita
)

:: se le versioni non sono del livello adeguato si esce
IF "%CURRENT_VERSION%" LSS "%NEEDED_VERSION%" ( 
	echo %date% %Time% la versione attuale del quad [%CURRENT_VERSION%] non e' sufficiente per essere installata: richiesta [%NEEDED_VERSION%] >>%REDIRECT% 2>&1
	goto uscita
)
IF "%CURRENT_CORE_VERSION%" == "%emptyString%" ( 
	echo %date% %Time% la versione attuale del quad2core [%CURRENT_CORE_VERSION%] non e' sufficiente per essere installata: richiesta [%NEEDED_CORE_VERSION%] >>%REDIRECT% 2>&1
	goto uscita
)
echo %date% %Time% versione attuale del quad:[%CURRENT_VERSION%] - del quad2core [%CURRENT_CORE_VERSION%]; possiamo installare >>%REDIRECT% 2>&1
:: ****************************************************************************
:: ************* FINE DEI CONTROLLI *******************************************
:: ****************************************************************************

set SETUP_EXE=quad2_update-%VERSION%.exe
set CONFFILE=c:\prd\quad2\dat\quad2.conf
:: leggo l'indirizzo di ascolto del quad
set webAddress=
for /F "" %%i in ('findstr "webAddress=" %CONFFILE%') do set %%i

set THIS_HOSTNAME=
:: recupera il nome host della macchina
for /F "" %%i in ('hostname') do set THIS_HOSTNAME=%%i



echo %date% %Time% Installazione aggiornamento del pacchetto quad2 %VERSION% 




for /f "tokens=2" %%a in ('tasklist /v ^| findstr /c:"QuadManager.exe"') do set quad2_PID=%%a
echo %date% %Time% PID quad2 %quad2_PID% >>%REDIRECT% 2>&1


IF NOT "%webAddress%" == "%emptyString%" ( 
	echo in attesa di chiusura normale del quad2 via http [http://%webAddress%:80/exit?value=-1]... 
	curl --connect-timeout 2 --max-time 3 --retry 1 http://%webAddress%:80/exit?value=-1 >>%REDIRECT% 2>&1
	sleep 4		
) ELSE ( 		
	echo in attesa di chiusura di emergenza del quad2 via http [http://%THIS_HOSTNAME%:80/exit?value=-1]... 
	curl --connect-timeout 2 --max-time 3 --retry 1 http://%THIS_HOSTNAME%:80/exit?value=-1 >>%REDIRECT% 2>&1
	sleep 4
)

for /f "tokens=2" %%a in ('tasklist /v ^| findstr /c:"quad2_start"') do set quad2_shellPid=%%a
IF NOT "%quad2_shellPid%" == "%emptyString%" ( 
	:: se fosse ancora presente, si prova la mossa disperata di chiamare su localhost
	echo in attesa di chiusura disperata del quad2 via http [http://127.0.0.1:80/exit?value=-1]... 
	curl --connect-timeout 2 --max-time 3 --retry 1 http://127.0.0.1:80/exit?value=-1 >>%REDIRECT% 2>&1
	sleep 4
)

for /f "tokens=2" %%a in ('tasklist /v ^| findstr /c:"quad2_start"') do set quad2_shellPid=%%a
echo PID quad2_start %quad2_shellPid% >>%REDIRECT% 2>&1


IF NOT "%quad2_shellPid%" == "%emptyString%" ( 
	:: se fosse ancora presente, si killa la shell di lancio del quad
	echo in attesa di chiusura del quad2 via kill...
	taskkill /FI "PID eq %quad2_shellPid%" /IM cmd.exe /F >>%REDIRECT% 2>&1
	sleep 3
)

echo in attesa di chiusura degli applicativi collegati...

taskkill /IM QuadManager.exe /F >>%REDIRECT% 2>&1
taskkill /IM background.exe /F >>%REDIRECT% 2>&1
taskkill /IM my_browser.exe /F >>%REDIRECT% 2>&1
taskkill /IM ShowWindowsBar.exe /F >>%REDIRECT% 2>&1
taskkill /IM mviewer.exe /F >>%REDIRECT% 2>&1
:: se e' stato gia' installato l'ultimo pacchetto..
taskkill /IM ShowWindowTaskBar.exe /F >>%REDIRECT% 2>&1
taskkill /IM MBrowser.exe /F >>%REDIRECT% 2>&1
taskkill /IM xviewer.exe /F >>%REDIRECT% 2>&1
taskkill /IM ffviewer.exe /F >>%REDIRECT% 2>&1
taskkill /IM ffviewer2.exe /F >>%REDIRECT% 2>&1



echo - Installazione quad2_setup-%VERSION% in corso ...
sleep 2

%SETUP_EXE% /verysilent >>%REDIRECT% 2>&1
echo installazione completata


echo adesso si riavvia il quad.. >>%REDIRECT% 2>&1
sleep 1
cd c:\prd\quad2\bin\
start /min quad2_start.bat


sleep 5

:uscita

sleep 1
:: si esce dalla cartella temporanea di lavoro, altrimenti la cancellazione non funziona
cd %HOME_DIR%

:: per completare il tutto si fa sparire le prove (o quasi)
:: se esiste la directory temporanea per l'installazione la cancella con tutti i files
if exist %TEMP_DIR2% rmdir /S /Q %TEMP_DIR2%  >>%REDIRECT% 2>&1
	

:: obbligatorio !!
exit


:: http://versionsrv/get_package_list.php?path=dt6/quad2/&hostname=d0610040&username=viabilita&password=viabilita