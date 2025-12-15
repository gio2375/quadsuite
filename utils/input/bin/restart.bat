@echo off
set REDIRECT=nul

echo in attesa di chiusura del quad2...
::sleep 4
taskkill /IM QuadManager.exe /F >%REDIRECT% 2>&1
taskkill /IM background.exe /F >%REDIRECT% 2>&1
taskkill /IM mviewer.exe /F >%REDIRECT% 2>&1
taskkill /IM IEBrowser.exe /F >%REDIRECT% 2>&1
taskkill /IM xviewer.exe /F >%REDIRECT% 2>&1

echo adesso si riavvia.. 
sleep 4


:: obbligatorio !!
exit