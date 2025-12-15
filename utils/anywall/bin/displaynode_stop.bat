@echo off
set REDIRECT=nul
set STOP_FILE=stop.file

echo in attesa di chiusura del Display Node...
echo 'si esce' >%STOP_FILE%

::non sempre funziona
::taskkill /F /FI "WindowTitle eq displaynode_star*" >%REDIRECT% 2>&1
::set "images=notepad.exe,calc.exe,winword.exe,excel.exe"
set "images=cmd.exe"
for %%i in (%images%) do (
   for /f "tokens=2 delims=," %%a in ('tasklist /fi "imagename eq %%i" /v /fo:csv /nh ^| findstr /r "displaynode_start"') do taskkill /pid %%a
)
taskkill /IM QuadManager.exe /F >%REDIRECT% 2>&1
taskkill /IM background.exe /F >%REDIRECT% 2>&1
taskkill /IM mviewer.exe /F >%REDIRECT% 2>&1
taskkill /IM IEBrowser.exe /F >%REDIRECT% 2>&1
taskkill /IM xviewer.exe /F >%REDIRECT% 2>&1
taskkill /IM ffviewer.exe /F >%REDIRECT% 2>&1
taskkill /IM ffviewer2.exe /F >%REDIRECT% 2>&1
wmic process where 'processgroup=\"quad\"' call terminate

::   da abilitare alla bisogna
::taskkill /IM chrome.exe /F >%REDIRECT% 2>&1


ShowWindowTaskBar.exe -show >%REDIRECT% 2>&1

:: obbligatorio !!
exit

