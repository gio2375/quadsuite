@echo off

set ISCC="C:\Program Files (x86)\Inno Setup 6\iscc.exe"


ECHO building core..                                       
%ISCC% "script_installazione_quadcore_multibrand.iss"
ECHO building update..                                       
%ISCC% "script_installazione_quad_update_multibrand.iss"
ECHO building full..                                       
%ISCC% "script_installazione_quad_full_multibrand.iss"
ECHO building downloader..                                       
%ISCC% "script_installazione_quad_downloader_multibrand.iss"


ECHO.
           
ECHO finito                                       

pause >nul
exit

