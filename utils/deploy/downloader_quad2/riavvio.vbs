Dim objShell : Set objShell = Wscript.CreateObject("Wscript.Shell")
dirPath = objShell.SpecialFolders("Startup")
objShell.CurrentDirectory = dirPath
' il nome del link in esecuzione automatica deve corrispondere a quello installato
Call objShell.Run("%comspec% /C quad2_start.bat.lnk", 2, False)
' objShell.Exec("%comspec% /C quad2_start.bat.lnk")
' set objShell=nothing 
' WScript.Quit(0)