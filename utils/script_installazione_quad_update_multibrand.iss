; QUESTO SCRIPT INSTALLA LA PARTE INCREMENTALE DEL QUAD

#define public CRISMA      1
;#define public ACSA       1
;#define public AUTOSTRADE 1

#define public HOME_DIR "c:\prd"

; IMPORTANTE EDITARE QUESTA VOCE CON LA VERSIONE CONTENUTA IN VERSION e in version.h
#define public VERSION "3.7.20"
#define public VERSIONEX "3.7.20.1"
; la versione va cambiata anche nelle sezioni [Pre-PostCompile] perche' non supportano le variabili
#define public MVIEWER_VERSION "4.4.2.1"

;#define public CRLF Str(#13#10)


#if DEFINED(CRISMA) != 0
    #define public APPID            'Crisma Security Display Node'
    #define public APPNAME          'Display Node'
    #define public FRIENDLYNAME     'displaynode'
    #define public SHORTCUTNAME     'DisplayNode'
    #define public AppPublisher     'Crisma Security'
    #define public AppPublisherURL  'https://www.crismasecurity.it'
    #define public ICON             'anywall\CrismaSecurity.ico'
#elif DEFINED(ACSA) != 0
    #define public APPID            "Autostrade Tech Quad Viewer"
    #define public APPNAME          'Quad Viewer'
    #define public FRIENDLYNAME     'quad2'
    #define public SHORTCUTNAME     'QuadViewer'
    #define public AppPublisher     'Autostrade Tech'
    #define public AppPublisherURL  'http://www.autostrade.it'
    #define public ICON             'input\bin\icon1.ico'
#else
    #define public APPID            "Autostrade Tech Quad Viewer"
    #define public APPNAME          'Quad Viewer'
    #define public FRIENDLYNAME     'quad2'
    #define public SHORTCUTNAME     'TELECAMERE'
    #define public AppPublisher     'Autostrade Tech'
    #define public AppPublisherURL  'http://www.autostrade.it'
    #define public ICON             'input\bin\icon1.ico'
#endif

//Set ISPP options
#pragma option -v+
#pragma verboselevel 9


[PreCompile]
; questo batch aggiona il file di versione
Name: "deploy\create_VERSION.bat"; Parameters: "3.7.20"; Flags: abortonerror cmdprompt redirectoutput

[Setup]
;la minima versione e' Win7
MinVersion=6.1
PrivilegesRequiredOverridesAllowed=commandline ;PrivilegesRequired=admin, or lowest
PrivilegesRequired=lowest
UsePreviousLanguage=no
;
OutputBaseFilename={#FRIENDLYNAME}_update-{#VERSION}
;
VersionInfoVersion={#VERSIONEX}
VersionInfoDescription={#APPNAME} update, version {#VERSION}

AppName={#APPID}
; questo e' il nome del programma che compare in "Add or Remove Programs"
AppVerName={#APPID}
AppVersion={#VERSION}
AppId={#APPID}
AppPublisher={#AppPublisher}
AppPublisherURL={#AppPublisherURL}
AppSupportURL={#AppPublisherURL}
AppUpdatesURL={#AppPublisherURL}
AppComments={#APPID}
AppCopyright={#AppPublisher}
DefaultDirName={#HOME_DIR}\{#FRIENDLYNAME}
DisableDirPage=yes
DisableProgramGroupPage=yes
DefaultGroupName={#AppPublisher}
OutputDir=output

; Enable creation of uninstall
Uninstallable=yes
; Enable install to "Add or Remove Programs" folder
CreateUninstallRegKey=yes

Compression=lzma
SolidCompression=yes

WizardStyle=modern
WindowVisible=yes
WindowShowCaption=no
SetupIconFile={#ICON}
UninstallDisplayIcon={app}\bin\icon1.ico
BackColor=$DED6CF
BackColor2=$674614
DisableReadyMemo=yes
DisableReadyPage=no
AllowCancelDuringInstall=no
DisableFinishedPage=yes

;SignTool=signWithAutostradeTECH.pfx
;SignTool=signWithGruppoAutostrade.pfx
;SignedUninstaller=yes
;Encryption=yes

[Messages]
;BeveledLabel=Autostrade Tech SpA
;WelcomeLabel1=Programma di installazione%n%n[name] versione {#VERSIONEX}
;WelcomeLabel2=[name/ver] sarà installato sul computer.%n%nAssicurarsi che l'applicazione [name/ver] sia chiusa prima di procedere.
ReadyLabel1=Il programma è pronto per iniziare l'installazione nel computer.

[Languages]
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"

[UninstallDelete]
Type: filesandordirs; Name: "{app}\bin"
Type: filesandordirs; Name: "{app}\html"
Type: filesandordirs; Name: "{app}\img"
Type: filesandordirs; Name: "{app}\archive"
Type: filesandordirs; Name: "{app}\dat"
Type: filesandordirs; Name: "{app}\log"
Type: filesandordirs; Name: "{app}\record"
Type: filesandordirs; Name: "{app}\status"
Type: filesandordirs; Name: "{app}\temp"
Type: files; Name: "{app}\VERSION"
Type: filesandordirs; Name: "{app}"

Type: files; Name: "{autostartup}\{#FRIENDLYNAME}_star*.lnk"; 
Type: files; Name: "{autodesktop}\{#SHORTCUTNAME}*.lnk"; 
Type: filesandordirs; Name: "{group} {#APPNAME}"; 



[InstallDelete]
; elimino le vecchie entry nel menu
Type: filesandordirs; Name: "{group}\{#APPNAME}"; 
Type: files; Name: "{autodesktop}\TELECAMER*.lnk" ;
Type: files; Name: "{app}\bin\quad2_start.bat"; Check: isCrismaInstalMode;
Type: files; Name: "{app}\bin\quad2_stop.bat"; Check: isCrismaInstalMode;

; elimino i vecchi setup
;Type: files; Name: "{app}\..\inst\quad2_*.exe"

[Run]
; lancio il setup del mviewer
;Filename: "{app}\tmp\mviewer2_update-{#MVIEWER_VERSION}.exe"; Parameters: "/SP /SILENT /SUPPRESSMSGBOXES /DIR=expand:{app}\bin\mviewer2 ";  Flags: hidewizard


;; ste fave hanno disabilitato il firewall !!!Filename: "{sys}\netsh.exe"; Parameters: "firewall advfirewall firewall add rule name=""QuadManager"" dir=in action=allow program=""{app}\bin\QuadManager.exe"" enable=yes profile=any protocol=any edge=deferuser"; StatusMsg: "Enabling input QuadManager application"; Flags: runhidden; Check: IsAdminLoggedOn;
Filename: "{sys}\netsh.exe"; Parameters: "firewall advfirewall firewall add rule name=""QuadManager"" dir=out action=allow program=""{app}\bin\QuadManager.exe"" enable=yes profile=any protocol=any edge=deferuser"; StatusMsg: "Enabling output QuadManager application"; Flags: runhidden; Check: IsAdminLoggedOn;
Filename: "{sys}\netsh.exe"; Parameters: "firewall advfirewall firewall add rule name=""xviewer"" dir=in action=allow program=""{app}\bin\xviewer\xviewer.exe"" enable=yes profile=any protocol=any edge=deferuser"; StatusMsg: "Enabling input QuadManager application"; Flags: runhidden; Check: IsAdminLoggedOn;
Filename: "{sys}\netsh.exe"; Parameters: "firewall advfirewall firewall add rule name=""xviewer"" dir=out action=allow program=""{app}\bin\xviewer\xviewer.exe"" enable=yes profile=any protocol=any edge=deferuser"; StatusMsg: "Enabling output QuadManager application"; Flags: runhidden; Check: IsAdminLoggedOn;
Filename: "{sys}\netsh.exe"; Parameters: "firewall advfirewall firewall add rule name=""ffviewer2"" dir=in action=allow program=""{app}\bin\ffviewer\ffviewer2.exe"" enable=yes profile=any protocol=any edge=deferuser"; StatusMsg: "Enabling input QuadManager application"; Flags: runhidden; Check: IsAdminLoggedOn;
Filename: "{sys}\netsh.exe"; Parameters: "firewall advfirewall firewall add rule name=""ffviewer2"" dir=out action=allow program=""{app}\bin\ffviewer\ffviewer2.exe"" enable=yes profile=any protocol=any edge=deferuser"; StatusMsg: "Enabling output QuadManager application"; Flags: runhidden; Check: IsAdminLoggedOn;



[Files]

Source: "anywall\bin\displaynode_start.bat"; DestDir: "{app}\bin"; Flags: ignoreversion; Check: isCrismaInstalMode;
Source: "anywall\bin\displaynode_stop.bat"; DestDir: "{app}\bin"; Flags: ignoreversion; Check: isCrismaInstalMode;

Source: "input\VERSION"; DestDir: "{app}"; Flags: ignoreversion
Source: "input\bin\QuadManager.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\CtrlManager.exe"; DestDir: "{app}\bin";  Flags: ignoreversion
Source: "input\bin\libcurl.dll"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\web.server.pem"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\FileUploader.exe"; DestDir: "{app}\bin";  Flags: ignoreversion


; FFVIEWER2
Source: "input\bin\ffviewer2\ffviewer2.exe"; DestDir: "{app}\bin\ffviewer";  Flags: ignoreversion

; scheduler
Source: "input\bin\SchedulerManager.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\SchedulerManager.exe.manifest"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\dat\scheduler.conf"; DestDir: "{app}\dat"; Flags: onlyifdoesntexist 

; setup del mviewer2
;Source: "input\bin\mviewer2\mviewer2_update-{#MVIEWER_VERSION}.exe"; DestDir: "{app}\tmp"; Flags: ignoreversion deleteafterinstall

; XVIEWER
Source: "input\bin\xviewer\xviewer.exe"; DestDir: "{app}\bin\xviewer";  Flags: ignoreversion

; SPLASH TECH PER CILE
Source: "anywall\Tech\splash_acsa4.bmp"; DestDir: "{app}\bin"; DestName: "splash.bmp"; Flags: ignoreversion; Check: isAcsaInstalMode;
Source: "anywall\Tech\splash_acsa4.bmp"; DestDir: "{app}\bin\xviewer"; DestName: "splash.bmp"; Flags: ignoreversion ; Check: isAcsaInstalMode;
Source: "anywall\Tech\splash_acsa4.bmp"; DestDir: "{app}\bin\mviewer2"; DestName: "splash.bmp"; Flags: ignoreversion ; Check: isAcsaInstalMode;
Source: "anywall\Tech\splash_acsa4.bmp"; DestDir: "{app}\bin\ffviewer"; DestName: "splash.bmp"; Flags: ignoreversion; Check: isAcsaInstalMode;
Source: "anywall\Tech\splash_acsa4.jpg"; DestDir: "{app}\bin"; DestName: "splash.jpg"; Flags: ignoreversion ; Check: isAcsaInstalMode;
Source: "anywall\Tech\splash_acsa4.jpg"; DestDir: "{app}\bin\mviewer2"; DestName: "splash.jpg"; Flags: ignoreversion ; Check: isAcsaInstalMode;
Source: "anywall\Tech\splash_acsa4.jpg"; DestDir: "{app}\img"; DestName: "viewer.jpg"; Flags: ignoreversion; Check: isAcsaInstalMode;
Source: "anywall\Tech\splash_acsa4.jpg"; DestDir: "{app}\html\img"; DestName: "viewer.jpg"; Flags: ignoreversion ; Check: isAcsaInstalMode;

; SPLASH CRISMA
Source: "anywall\splashDisplayNode.bmp"; DestDir: "{app}\bin"; DestName: "splash.bmp"; Flags: ignoreversion; Check: isCrismaInstalMode;
Source: "anywall\splashDisplayNode.bmp"; DestDir: "{app}\bin\xviewer"; DestName: "splash.bmp"; Flags: ignoreversion; Check: isCrismaInstalMode;
Source: "anywall\splashDisplayNode.bmp"; DestDir: "{app}\bin\mviewer2"; DestName: "splash.bmp"; Flags: ignoreversion; Check: isCrismaInstalMode;
Source: "anywall\splashDisplayNode.bmp"; DestDir: "{app}\bin\ffviewer"; DestName: "splash.bmp"; Flags: ignoreversion; Check: isCrismaInstalMode;
Source: "anywall\splashDisplayNode.jpg"; DestDir: "{app}\bin"; DestName: "splash.jpg"; Flags: ignoreversion; Check: isCrismaInstalMode;
Source: "anywall\splashDisplayNode.jpg"; DestDir: "{app}\bin\mviewer2"; DestName: "splash.jpg"; Flags: ignoreversion; Check: isCrismaInstalMode;
Source: "anywall\splashDisplayNode.jpg"; DestDir: "{app}\img"; DestName: "viewer.jpg"; Flags: ignoreversion; Check: isCrismaInstalMode;
Source: "anywall\splashDisplayNode.jpg"; DestDir: "{app}\html\img"; DestName: "viewer.jpg"; Flags: ignoreversion; Check: isCrismaInstalMode;



;ICONE
Source: "{#ICON}"; DestDir: "{app}\bin"; DestName: "icon1.ico"; Flags: ignoreversion;
Source: "{#ICON}"; DestDir: "{app}\html"; DestName: "favicon.ico"; Flags: ignoreversion; 

[INI]
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "homeDir"; String: "{app}/"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "logFile"; String: "log/quadmanager.log"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "logLevel"; String: "6"; Flags: createkeyifdoesntexist

Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "webPort"; String: "80"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "webAddress"; String: ""; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "hwAcceleration"; String: "1"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "hwaccel"; String: "auto"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "cgRenderer"; String: "auto"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "hideTaskBar"; String: "1"; Flags: createkeyifdoesntexist

Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "checkUpdatePath"; String: "{app}/../version_updater/bin/check_for_update.bat"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "webPhp"; String: "{app}/bin/php/php-cgi.exe"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "webRoot"; String: "{app}/html/"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "transportProtocol"; String: "udp"; Flags: createkeyifdoesntexist
; stavolta_lo_salto Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "changeResolution"; String: "0"; Flags: createkeyifdoesntexist
; stavolta_lo_salto Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "killBrowser"; String: "0"; Flags: createkeyifdoesntexist
; stavolta_lo_salto 
; stavolta_lo_salto Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "showBackground"; String: "0"; Flags: createkeyifdoesntexist
; stavolta_lo_salto Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "labelRtsp"; String: "1"
; Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "labelFont"; String: "2"
; stavolta_lo_salto Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "labelRgb"; String: "207,214,222"; Flags: createkeyifdoesntexist
; stavolta_lo_salto Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "labelRgbShadow"; String: "10,36,53"; Flags: createkeyifdoesntexist
; stavolta_lo_salto Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "labelRgbBg"; String: "20,70,103"; Flags: createkeyifdoesntexist
; stavolta_lo_salto Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "labelPolicy"; String: "3"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "browserParams"; String: "--user-data-dir={drive:{app}}\prd\GoogleChromePortable\User_Data --disk-cache-dir={drive:{app}}\prd\GoogleChromePortable\User_Cache --kiosk --load-extension=""{drive:{app}}/prd/GoogleChromePortable/Extensions/acdablfhjbhkjbcifldncdkmlophfgda/1.0.3_0/""  -disable-appcontainer --no-pings --system-developer-mode --no-default-browser-check --disable-features=TranslateUI --disable-session-crashed-bubble --disable-breakpad --disable-device-discovery-notifications --disable-sync --disable-sync-backup --disable-sync-rollback --disable-infobars --check-for-update-interval=315360000 --app=""$URL"""; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "browserPath"; String: "{drive:{app}}\prd\GoogleChromePortable\App\Chrome-bin\chrome.exe"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "browserExternal"; String: "0"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "browserType"; String: "internal"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "browserChrome"; String: "{drive:{app}}\prd\GoogleChromePortable\App\Chrome-bin\chrome.exe --user-data-dir={drive:{app}}\prd\GoogleChromePortable\User_Data --disk-cache-dir={drive:{app}}\prd\GoogleChromePortable\User_Cache --kiosk --load-extension=""{drive:{app}}/prd/GoogleChromePortable/Extensions/acdablfhjbhkjbcifldncdkmlophfgda/1.0.3_0/""  -disable-appcontainer --no-pings --system-developer-mode --no-default-browser-check --disable-features=TranslateUI --disable-session-crashed-bubble --disable-breakpad --disable-device-discovery-notifications --disable-sync --disable-sync-backup --disable-sync-rollback --disable-infobars --check-for-update-interval=315360000 --app=""$URL"""; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "browserIE"; String: ""; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "browserFirefox"; String: ""; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "browserQT"; String: ""; Flags: createkeyifdoesntexist


Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "ctrlAuthType"; String: "1"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "ctrlAuthLocalUser"; String: "admin"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "ctrlAuthLocalPwd"; String: "AOQaf"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "ctrlAuthRemoteLogon"; String: "http://bvwsrv/BVW/autenticazioneQuad.do?xml=1"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "ctrlAuthRemoteLogonParams"; String: "j_username=$USER$&j_password=$PASSWORD$"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "offsetX"; String: "0"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "offsetY"; String: "0"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "quadSizeW"; String: "-1"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "quadSizeH"; String: "-1"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "hideLabelOnVideowall"; String: "0"; Flags: createkeyifdoesntexist
Filename: "{app}\dat\quad2.conf"; Section: "GENERAL"; Key: "desktopSenderParams"; String: "-v 0 -re -fflags +genpts+igndts -max_delay 10 -avoid_negative_ts 1 -f gdigrab -draw_mouse 1 -offset_x $GRAB_X$ -offset_y $GRAB_Y$ -video_size $GRAB_W$x$GRAB_H$ -i desktop -an -s $WIDTH$x$HEIGHT$ -c:v libx264 -preset ultrafast -tune zerolatency -tune fastdecode -threads 0 -r $FPS$ -g $GOP$ -keyint_min $GOP$ -sc_threshold 0 -x264opts no-mbtree:bframes=1 -b:v $BITRATE$k -pix_fmt yuv420p -f mpegts udp://$VIDEO_ADDRESS$:$VIDEO_PORT$?pkt_size=1316"


[Icons]
; crea il collegamento a quad2_start.bat in esecuzione automatica
; (il nome del link in esecuzione automatica deve corrispondere a quello lanciato da riavvio.vbs nel pacchetto downloader)
;Name: "{commonstartup}\quad2_start.bat"; Filename: "{app}\bin\quad2_start.bat"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin" ; Flags: runminimized ; Check: (IsAdmin) and  FileNotExistsCheck(ExpandConstant('{commonstartup}\quad2_start.bat.lnk'))
;Name: "{userstartup}\quad2_start.bat"; Filename: "{app}\bin\quad2_start.bat"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin" ; Flags: runminimized ; Check: (not IsAdmin) and  FileNotExistsCheck(ExpandConstant('{userstartup}\quad2_start.bat.lnk'))
Name: "{autostartup}\{#FRIENDLYNAME}_start.bat"; Filename: "{app}\bin\{#FRIENDLYNAME}_start.bat"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin" ; Flags: runminimized ; Check: CheckStartupLink();

; crea il collegamento a quad2_start.bat sul desktop
;Name: "{commondesktop}\TELECAMERE"; Filename: "{app}\bin\quad2_start.bat"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin" ; Flags: runminimized ; Check: (IsAdmin) and  FileNotExistsCheck(ExpandConstant('{commondesktop}\TELECAMERE.lnk'))
;Name: "{userdesktop}\TELECAMERE"; Filename: "{app}\bin\quad2_start.bat"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin" ; Flags: runminimized ; Check: (not IsAdmin) and  FileNotExistsCheck(ExpandConstant('{userdesktop}\TELECAMERE.lnk'))
Name: "{autodesktop}\{#SHORTCUTNAME}"; Filename: "{app}\bin\{#FRIENDLYNAME}_start.bat"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin" ; Flags: runminimized ; Check: CheckDesktopLink();

; crea il collegamento nel menu start
Name: "{group} {#APPNAME}\Start {#APPNAME}"; Filename: "{app}\bin\{#FRIENDLYNAME}_start.bat"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin"  ; Flags: runminimized ; Check: not CheckInstallFilesOnly;
Name: "{group} {#APPNAME}\Stop {#APPNAME}"; Filename: "{app}\bin\{#FRIENDLYNAME}_stop.bat"; WorkingDir: "{app}\bin" ; Check: not CheckInstallFilesOnly; 
Name: "{group} {#APPNAME}\Show Windows Task Bar"; Filename: "{app}\bin\ShowTaskBar.bat"; WorkingDir: "{app}\bin" ; Check: not CheckInstallFilesOnly; 
Name: "{group} {#APPNAME}\Uninstall"; Filename: "{uninstallexe}";  IconFilename: "{app}\bin\uninstall.ico"; Check: not CheckInstallFilesOnly;



[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\Windows Error Reporting"; ValueType: dword;  ValueName: "Disabled" ;  ValueData: "1" ; Flags: dontcreatekey noerror  
Root: HKCU; Subkey: "Software\Microsoft\Windows\Windows Error Reporting"; ValueType: dword;  ValueName: "DontShowUI" ;  ValueData: "1" ; Flags: dontcreatekey noerror
Root: HKA; Subkey: "Software\Microsoft\Internet Explorer\MAIN\FeatureControl\FEATURE_BROWSER_EMULATION";  ValueType: dword;  ValueName: "IEBrowser.exe" ;  ValueData: "9000" ; Flags: uninsdeletekey

;; in fase di disinstallazione elimina la chiave di verifica 
Root: HKCU; Subkey: "Software\Classes\PBCmdLine"; Flags: uninsdeletekey dontcreatekey noerror

;

[Code]
var
  Succeeded: Boolean;
  installPath: String;
  appAlreadyInstalled, appInstalledAsAdmin: Boolean;
  installFilesOnly: Boolean;

procedure UpdateVersionFile(versionFilePath: String; versionNumber: String);                                                                                                                                                                         
var                                                                                                                                                                                                            
  SaveStringToFileResult: Boolean;
begin 
  {si scrive la versione corrente nel file VERSION}
  SaveStringToFileResult := SaveStringToFile(versionFilePath, versionNumber, False);
(*
  if (SaveStringToFileResult = False) then                                                                                                                                                                          
    begin   
      MsgBox('Si e'' verificato un errore durante l''installazione. Scrittura in [' + versionFilePath + '] fallita.\n Contattare un amministratore.', mbError, MB_OK);                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       
    end       
*)                                                                                                                                                                                                       
end; 

function BoolToStr(Value: Boolean): String; 
begin
  if Value then
    Result := 'Yes'
  else
    Result := 'No';
end;

function BackslashToSlash(const S: String): String;
var
  I: Integer;
begin
  Result := S;
  I := 1;
  while I <= Length(Result) do
  begin
    if Result[I] = '\' then
      Result[I] := '/';
    // Go to the next character. But do not simply increment I by 1.
    // Increment by CharLength() in case Result[I] is a double-byte character.
    I := I + CharLength(Result, I);
  end;
end;


function FileNotExistsCheck(FileName: String): Boolean;
var
  S: String;
begin
  S := BackslashToSlash(FileName);

  if (FileExists(S)) then
  begin   
    Result := False;
    Exit;                                                                                                       
  end;                                                                                                                                                                                                      
  Result := True; 
end;


function CheckStartupLink(): Boolean;
begin
  if (installFilesOnly) then
  begin 
    Log('Startup link skipped: install only files ');  
    Result := False;
    Exit;                                                                                                       
  end;

  if (not FileNotExistsCheck(ExpandConstant('{autostartup}\{#FRIENDLYNAME}_start.bat.lnk'))) then
  begin 
    Log('Startup link skipped: '+ExpandConstant('{autostartup}\{#FRIENDLYNAME}_start.bat.lnk')+' already present');  
    Result := False;
    Exit;                                                                                                       
  end;

  if ((IsAdminInstallMode) and (not FileNotExistsCheck(ExpandConstant('{userstartup}\{#FRIENDLYNAME}_start.bat.lnk')))) then
  begin
    Log('Local startup link skipped: '+ExpandConstant('{userstartup}\{#FRIENDLYNAME}_start.bat.lnk')+' already present');   
    Result := False;
    Exit;                                                                                                       
  end;
  Log('Startup link installed on '+ExpandConstant('{autostartup}\{#FRIENDLYNAME}_start.bat.lnk'));                                                                                                                                                                                                        
  Result := True; 
end;

function CheckDesktopLink(): Boolean;
begin
  if (installFilesOnly) then
  begin 
    Log('Desktop link skipped: install only files ');  
    Result := False;
    Exit;                                                                                                       
  end;

  if (not FileNotExistsCheck(ExpandConstant('{autodesktop}\{#SHORTCUTNAME}.lnk'))) then
  begin 
    Log('Desktop link skipped: '+ExpandConstant('{autodesktop}\{#SHORTCUTNAME}.lnk')+' already present');  
    Result := False;
    Exit;                                                                                                       
  end;

  if ((IsAdminInstallMode) and (not FileNotExistsCheck(ExpandConstant('{userdesktop}\{#SHORTCUTNAME}.lnk')))) then
  begin
    Log('Local desktop link skipped: '+ExpandConstant('{userdesktop}\{#SHORTCUTNAME}.lnk')+' already present');   
    Result := False;
    Exit;                                                                                                       
  end;
  Log('Desktop link installed on '+ExpandConstant('{autodesktop}\{#SHORTCUTNAME}.lnk'));                                                                                                                                                                                                        
  Result := True; 
end;

function CheckInstallFilesOnly(): Boolean;
begin
  Result := installFilesOnly;
end;


function isAspiInstalMode(): Boolean;
begin
#if DEFINED(CRISMA) != 0
    Result := False;
#elif DEFINED(ACSA) != 0
    Result := False;
#else
    Result := True;    
#endif
end;

function isAspiOrAcsaInstalMode(): Boolean;
begin
#if DEFINED(CRISMA) != 0
    Result := False;
#elif DEFINED(ACSA) != 0
    Result := True;
#else
    Result := True;    
#endif
end;

function isAcsaInstalMode(): Boolean;
begin
#if DEFINED(CRISMA) != 0
    Result := False;
#elif DEFINED(ACSA) != 0
    Result := True;
#else
    Result := False;    
#endif
end;

function isCrismaInstalMode(): Boolean;
begin
#if DEFINED(CRISMA) != 0
    Result := True;
#elif DEFINED(ACSA) != 0
    Result := False;
#else
    Result := False;    
#endif
end;

procedure DetectInstallInfo();
var
  sRegistryPath: string;
  sInstallPathString: String;
  sInstallUserString: String;
  sFilesOnlyParam: String;
begin
  sRegistryPath := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{#APPID}_is1'; { Your App GUID/ID }
  sInstallPathString := WizardDirValue();
  sInstallUserString := '??';
  if not RegQueryStringValue(HKLM, sRegistryPath, 'Inno Setup: App Path', sInstallPathString) then
    begin
      if RegQueryStringValue(HKCU, sRegistryPath, 'Inno Setup: App Path', sInstallPathString) then
        begin
          RegQueryStringValue(HKCU, sRegistryPath, 'Inno Setup: User', sInstallUserString);
          Log('App installed as <'+sInstallUserString+'> (Non Administrative Install Mode) on '+sInstallPathString);
          appAlreadyInstalled := True;
          appInstalledAsAdmin := False;
        end
      else
        begin
          Log('App NOT installed');
          appAlreadyInstalled := False;
          appInstalledAsAdmin := False;
        end
    end
  else
    begin
      RegQueryStringValue(HKLM, sRegistryPath, 'Inno Setup: User', sInstallUserString);
      Log('App installed as <'+sInstallUserString+'> (Administrative Install Mode) on '+sInstallPathString);
      appAlreadyInstalled := True;
      appInstalledAsAdmin := True;
    end;
  installPath := sInstallPathString;

  sFilesOnlyParam := expandconstant('{param:FILESONLY|bho}');
  if (CompareText(sFilesOnlyParam, 'bho') = 0)   then
    begin
      installFilesOnly := False;
      Log('no FILESONLY param startup so we create links');
    end
  else
    begin
      installFilesOnly := True;   
      Log('App installed with FILESONLY param so we copy files only');  
    end;
end;

// UpdateReadyMemo funziona solo se si abilita il ReadyMemo
function UpdateReadyMemo(Space, NewLine, MemoUserInfoInfo, MemoDirInfo, MemoTypeInfo,
  MemoComponentsInfo, MemoGroupInfo, MemoTasksInfo: String): String;
var
  S: String;
begin
  Log('UpdateReadyMemo entry');
  { Fill the 'Ready Memo' with the normal settings and the custom settings }
  S := '';
  S := S + 'Il programma è pronto per iniziare l''installazione di ';
  if (isCrismaInstalMode()) then
    begin
      S := S + 'Crisma Security Display Node';
    end
   else
    begin
     S := S + 'Autostrade Tech Quad';
    end;
  S := S + ' nel computer.' + NewLine;
  S := S + 'Assicurarsi che l''applicazione sia chiusa prima di procedere.' + NewLine;
  S := S + 'Selezionare "Avanti" per continuare, o "Annulla" per uscire.';
  Result := S;
end;


procedure InitializeWizard();
begin
  DetectInstallInfo();
  Log('This app will be installed on '+installPath+' [IsAdminInstallMode='+BoolToStr(IsAdminInstallMode())+'][IsAdminLoggedOn='+BoolToStr(IsAdmin())+']');
  Log('This app will be installed with mode [Aspi='+BoolToStr(isAspiInstalMode())+'][Crisma='+BoolToStr(isCrismaInstalMode())+']');

   WizardForm.BeveledLabel.Caption :='{#AppPublisher}';
   WizardForm.Caption := 'Installazione di {#APPID}';

//  ExtractTemporaryFile(WizardImageFile);
//  WizardForm.WizardBitmapImage2.Bitmap.LoadFromFile(ExpandConstant('{tmp}\'+WizardImageFile));
//  WizardForm.WizardBitmapImage2.Align := alClient;

end;

procedure CurPageChanged(CurPageID: Integer);
begin
  if CurPageID = wpReady then
  begin
        WizardForm.ReadyLabel.Caption := '{#APPID} sarà installato sul computer.'+#13#10#13#10+'Assicurarsi che l''applicazione sia chiusa prima di procedere.'+#13#10#13#10+'Seleziona "Installa" per continuare, o "Annulla" per uscire.';
        WizardForm.ReadyLabel.AutoSize := True;
        WizardForm.WelcomeLabel1.Caption := 'Installazione di {#APPID}';
  end;
end;


procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssInstall then
  begin
    Log('CurStepChanged --> ssInstall');
  end;
  if CurStep = ssDone then
  begin
    Log('CurStepChanged --> ssDone');
    Succeeded := True;
  end;
  if CurStep = ssPostInstall then
  begin
    Log('CurStepChanged --> ssPostInstall');
  end;
end;


