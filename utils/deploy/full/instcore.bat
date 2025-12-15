@echo off
:: questo batch installa il pacchetto quad2 full, senza fare controlli su versioni presenti, necessarie, core, milestones, ..
set VERSION=3.3.1
set CORE_VERSION=0.0.1

set SETUP_EXE=quad2_setup-%VERSION%.exe
set CONFFILE=c:\prd\quad2\dat\quad2.conf
:: leggo l'indirizzo di ascolto del quad
set webAddress=
for /F "" %%i in ('findstr "webAddress=" %CONFFILE%') do set %%i

set THIS_HOSTNAME=
:: recupera il nome host della macchina
for /F "" %%i in ('hostname') do set THIS_HOSTNAME=%%i

set installerShellTitle=QuadXCore-Installer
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
set TEMP_DIR2=%HOME_DIR%\tmp_core
set INSTALL_DIR=%HOME_DIR%\inst_tmp
set LOG_DIR=%HOME_DIR%\log
set LOG_FILE=%LOG_DIR%\install_quad2core.log
::set REDIRECT=nul
set REDIRECT=%LOG_FILE%

echo Installazione pacchetto quad2 %VERSION% 
echo %date% %Time% Installazione pacchetto quad2 versione %VERSION% >%REDIRECT%

cd %TEMP_DIR2%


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
echo %date% %Time% PID quad2_start %quad2_shellPid% >>%REDIRECT% 2>&1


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


echo adesso si riavvia il quad..
sleep 1
cd c:\prd\quad2\bin\
start /min quad2_start.bat


sleep 5

:: per completare il tutto si fa sparire le prove (o quasi)
:: se esiste la directory temporanea per l'installazione la cancella con tutti i files
if exist %TEMP_DIR2% rmdir /S /Q %TEMP_DIR2%  >>%REDIRECT% 2>&1
	


:: obbligatorio !!
exit


:: http://versionsrv/get_package_list.php?path=dt6/quad2/&hostname=d0610040&username=viabilita&password=viabilita