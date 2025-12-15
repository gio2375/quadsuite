@echo off

IF "%1"=="" (
	echo Manca la versione come parametro d'ingresso
	GOTO uscita
)

set VERSION=%1
set INPUT_DIR=..\input

echo Aggiorno il file di versione VERSION con %VERSION% 
:: se non esiste la directory esce
if not exist %INPUT_DIR% (
	echo La cartella %INPUT_DIR% non esiste
	PAUSE > NUL
	goto uscita
)
cd %INPUT_DIR%
echo %VERSION%> VERSION


:: si esce	
: uscita
::PAUSE > NUL
exit
