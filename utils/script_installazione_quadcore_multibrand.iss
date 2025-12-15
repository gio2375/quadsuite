; QUESTO SCRIPT INSTALLA LA PARTE CORE DEL QUAD, CIOE' LE DLL E I FONT

#define public CRISMA      1
;#define public ACSA       1
;#define public AUTOSTRADE 1

#define public HOME_DIR "c:\prd"

#define public VERSIONCORE "0.0.9"
#define public VERSIONCOREEX "0.0.9.1"
; la versione va cambiata anche nelle sezioni [Pre-PostCompile] perche' non supportano le variabili
#define public MVIEWER_VERSION "4.4.2.1"

#if DEFINED(CRISMA) != 0
    #define public APPID            'Crisma Security Display Node Core'
    #define public APPNAME          'Display Node'
    #define public FRIENDLYNAME     'displaynode'
    #define public SHORTCUTNAME     'DisplayNode'
    #define public AppPublisher     'Crisma Security'
    #define public AppPublisherURL  'https://www.crismasecurity.it'
    #define public ICON             'anywall\CrismaSecurity.ico'
#elif DEFINED(ACSA) != 0
    #define public APPID            "Autostrade Tech Quad Viewer Core"
    #define public APPNAME          'Quad Viewer'
    #define public FRIENDLYNAME     'quad2'
    #define public SHORTCUTNAME     'QuadViewer'
    #define public AppPublisher     'Autostrade Tech'
    #define public AppPublisherURL  'http://www.autostrade.it'
    #define public ICON             'input\bin\icon1.ico'
#else
    #define public APPID            "Autostrade Tech Quad Viewer Core"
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

[Setup]
;la minima versione e' Win7
MinVersion=6.1

OutputBaseFilename={#FRIENDLYNAME}core_setup-{#VERSIONCORE}

PrivilegesRequired=lowest
UsePreviousLanguage=no
;
VersionInfoVersion={#VERSIONCOREEX}
VersionInfoDescription={#APPNAME} setup, version {#VERSIONCORE}
;VersionInfoDescription=Quad Core setup, version {#VERSIONCORE}

AppName={#APPID}
; questo e' il nome del programma che compare in "Add or Remove Programs"
AppVerName={#APPID}
AppVersion={#VERSIONCORE}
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
OutputDir=output


; Disable creation of uninstall
Uninstallable=no
; Disable install to "Add or Remove Programs" folder
CreateUninstallRegKey=no

Compression=lzma
SolidCompression=yes

WizardStyle=modern
WindowVisible=yes
WindowShowCaption=no
SetupIconFile={#ICON}
BackColor=$DED6CF
BackColor2=$674614
DisableReadyMemo=yes
DisableReadyPage=yes
AllowCancelDuringInstall=no
DisableFinishedPage=yes

;SignTool=signWithAutostradeTECH.pfx  a che serve firmarlo?
;SignTool=signWithGruppoAutostrade.pfx
;SignedUninstaller=no

[Messages]
;BeveledLabel=[name]
;BeveledLabel={code:GetBeveledLabel}
;BeveledLabel=Autostrade Tech SpA
;WelcomeLabel1=Programma di installazione%n%n[name] versione {#VERSIONCOREEX}
;WelcomeLabel2=[name/ver] sarà installato sul computer.%n%nAssicurarsi che l'applicazione [name/ver] sia chiusa prima di procedere.
ReadyLabel1=Il programma è pronto per iniziare l'installazione nel computer.

[Languages]
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"

[InstallDelete]
; rimuovo le vecchie librerie VLC di xviewer
Type: filesandordirs; Name: "{app}\bin\xviewer\plugins"

; elimino il vecchio ffviewer
Type: files; Name: "{app}\bin\ffviewer\*.dll"
Type: files; Name: "{app}\bin\ffviewer\*.exe"
; Type: filesandordirs; Name: "{app}\..\inst"; 

[Run]
; lancio il setup del mviewer
Filename: "{app}\tmp\mviewer2_setup-{#MVIEWER_VERSION}.exe"; Parameters: "/SP /VERYSILENT /SUPPRESSMSGBOXES /DIR=expand:{app}\bin\mviewer2 ";  Flags: hidewizard


[Files]

; eseguibili "stabili" aggiunti dalla versione 3.3.1 del quad 
Source: "input\bin\background.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\taskkill.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\changeres.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\sleep.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\ShowWindowTaskBar.exe"; DestDir: "{app}\bin"; Flags: ignoreversion

; componenti aggiunti dalla versione 3.4.2
Source: "input\bin\IEBrowser.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\IEBrowser.exe.manifest"; DestDir: "{app}\bin"; Flags: ignoreversion
; componenti aggiunti dalla versione 3.6.2
Source: "input\bin\CtrlManager.exe"; DestDir: "{app}\bin";  Flags: ignoreversion
;componenti aggiunti nella versione 3.6.18
Source: "input\bin\7za.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\forfiles.exe"; DestDir: "{app}\bin"; Flags: ignoreversion

Source: "input\bin\pblicenseconsole.exe"; DestDir: "{app}\bin"; Flags: ignoreversion deleteafterinstall;
Source: "input\bin\*.dll"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\*.bat"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\splash.jpg"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\splash.bmp"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\icon1.ico"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\bin\uninstall.ico"; DestDir: "{app}\bin"; Flags: ignoreversion

; componenti aggiunti dalla versione 3.3.1  
; contiene il php e la parte web
Source: "input\bin\php\php-cgi.exe"; DestDir: "{app}\bin\php"; Flags: ignoreversion
Source: "input\bin\php\php.ini"; DestDir: "{app}\bin\php"; Flags: ignoreversion
Source: "input\bin\php\*.dll"; DestDir: "{app}\bin\php"; Flags: ignoreversion
; MVIEWER2
Source: "input\bin\mviewer2\mviewer2_setup-{#MVIEWER_VERSION}.exe"; DestDir: "{app}\tmp"; Flags: ignoreversion deleteafterinstall

; componenti aggiunti dalla versione 3.5.9
; FFVIEWER
;Source: "input\bin\ffviewer\ffviewer.exe"; DestDir: "{app}\bin\ffviewer";  MinVersion:6.0; Flags: ignoreversion
;Source: "input\bin\ffviewer\*.dll"; DestDir: "{app}\bin\ffviewer"; Flags: ignoreversion
;Source: "input\bin\ffviewer\CALIBRI.TTF"; DestDir: "{app}\bin\ffviewer"; Flags: ignoreversion
;Source: "input\bin\ffviewer\splash.bmp"; DestDir: "{app}\bin\ffviewer"; Flags: ignoreversion

; componenti aggiunti dalla versione 3.6.0
; contiene ffmpeg per il repeater
Source: "input\bin\ffmpeg\*"; DestDir: "{app}\bin\ffmpeg";  Flags: ignoreversion recursesubdirs createallsubdirs

; componenti aggiunti dalla versione 3.6.33
; FFVIEWER2
;Source: "input\bin\ffviewer2\ffviewer2.exe"; DestDir: "{app}\bin\ffviewer";  Flags: ignoreversion
Source: "input\bin\ffviewer2\*.dll"; DestDir: "{app}\bin\ffviewer"; Flags: ignoreversion
Source: "input\bin\ffviewer\CALIBRI.TTF"; DestDir: "{app}\bin\ffviewer"; Flags: ignoreversion
Source: "input\bin\ffviewer\splash.bmp"; DestDir: "{app}\bin\ffviewer"; Flags: ignoreversion


; FONTS
Source: "input\font\*.ttf"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "input\font\*.ttf"; DestDir: "{app}\bin\xviewer"; Flags: ignoreversion

; ICONE
Source: "input\img\*.jpg"; DestDir: "{app}\img"; Flags: ignoreversion
Source: "input\img\*.png"; DestDir: "{app}\img"; Flags: ignoreversion


; RESOURCES
Source: "input\html\*.php"; DestDir: "{app}\html"; Flags: ignoreversion
Source: "input\html\js\*"; DestDir: "{app}\html\js"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "input\html\css\*"; DestDir: "{app}\html\css"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "input\html\style.css"; DestDir: "{app}\html"; Flags: ignoreversion
Source: "input\html\bg.jpg"; DestDir: "{app}\html"; Flags: ignoreversion
Source: "input\html\index.htm"; DestDir: "{app}\html"; Flags: ignoreversion
Source: "input\html\favicon.ico"; DestDir: "{app}\html"; Flags: ignoreversion
Source: "input\html\img\*.gif"; DestDir: "{app}\html\img"; Flags: ignoreversionSource: "input\html\img\*.jpg"; DestDir: "{app}\html\img"; Flags: ignoreversion
Source: "input\html\img\*.png"; DestDir: "{app}\html\img"; Flags: ignoreversion
;componenti aggiunti nella versione 3.6.24
Source: "input\html\clock\*"; DestDir: "{app}\html\clock"; Flags: ignoreversion recursesubdirs createallsubdirs
;componenti aggiunti nella versione 3.6.29
Source: "input\html\record\*"; DestDir: "{app}\html\record"; Flags: ignoreversion recursesubdirs createallsubdirs
;componenti aggiunti nella versione 3.7.3
Source: "input\html\admin\*"; DestDir: "{app}\html\admin"; Flags: ignoreversion recursesubdirs createallsubdirs


; MFC e CRT
Source: "input\bin\Microsoft.VC90.MFC\*.dll"; DestDir: "{app}\bin\Microsoft.VC90.MFC"; Flags: ignoreversion
Source: "input\bin\Microsoft.VC90.MFC\*.manifest"; DestDir: "{app}\bin\Microsoft.VC90.MFC"; Flags: ignoreversion
Source: "input\bin\Microsoft.VC90.CRT\*.dll"; DestDir: "{app}\bin\Microsoft.VC90.CRT"; Flags: ignoreversion
Source: "input\bin\Microsoft.VC90.CRT\*.manifest"; DestDir: "{app}\bin\Microsoft.VC90.CRT"; Flags: ignoreversion

; XVIEWER
; componenti cambiati dalla versione 3.7.9
; prima conteneva librerie VLC 2.0.7
; contiene librerie VLC 3.0.16
;Source: "input\bin\xviewer\xviewer.exe"; DestDir: "{app}\bin\xviewer";  Flags: ignoreversion
Source: "input\bin\xviewer\*.dll"; DestDir: "{app}\bin\xviewer"; Flags: ignoreversion
Source: "input\bin\xviewer\plugins\*"; DestDir: "{app}\bin\xviewer\plugins"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "input\bin\xviewer\splash.bmp"; DestDir: "{app}\bin\xviewer"; Flags: ignoreversion


; NOTE: Don't use "Flags: ignoreversion" on any shared system files


[Code]
var
  Succeeded: Boolean;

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

function BoolToStr(Value: Boolean): String; 
begin
  if Value then
    Result := 'Yes'
  else
    Result := 'No';
end;




procedure InitializeWizard();
begin
  Log('This app will be installed with mode [Aspi='+BoolToStr(isAspiInstalMode())+'][Crisma='+BoolToStr(isCrismaInstalMode())+']');

   WizardForm.BeveledLabel.Caption :='{#AppPublisher}';
   WizardForm.Caption := 'Installazione di {#APPID}';
  
end;

procedure CurPageChanged(CurPageID: Integer);
var
  desc: string;
begin
  if CurPageID = wpReady then
  begin
        WizardForm.ReadyLabel.Caption := '{#APPID} sarà installato sul computer.'+#13#10#13#10+'Assicurarsi che l''applicazione sia chiusa prima di procedere.'+#13#10#13#10+'Seleziona "Installa" per continuare, o "Annulla" per uscire.';
        WizardForm.ReadyLabel.AutoSize := True;
        WizardForm.WelcomeLabel1.Caption := 'Installazione di {#APPID}';
  end;
end;













