; QUESTO SCRIPT INSTALLA IL PACCHETTO COMPLETO DEL QUAD

#define public CRISMA      1
;#define public ACSA       1
;#define public AUTOSTRADE 1

#define public HOME_DIR "c:\prd"


; IMPORTANTE EDITARE QUESTA VOCE CON LA VERSIONE CONTENUTA IN VERSION e in version.h
#define public VERSION "3.7.20"
#define public VERSIONEX "3.7.20.1"
#define public VERSIONCORE "0.0.9"
#define public VERSIONPATCH "3.6.900"
#define public VERSIONUPDATER "1.7.0"


#if DEFINED(CRISMA) != 0
    #define public APPID            'Crisma Security Display Node'
    #define public APPNAME          'Display Node'
    #define public FRIENDLYNAME     'displaynode'
    #define public COREFRIENDLYNAME 'displaynodecore'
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

[Setup]
;la minima versione e' Win7
MinVersion=6.1

OutputBaseFilename={#FRIENDLYNAME}_setup-{#VERSION}
;
PrivilegesRequiredOverridesAllowed=commandline 
PrivilegesRequired=lowest
;
VersionInfoVersion={#VERSIONEX}
VersionInfoDescription={#APPNAME} setup, version {#VERSION}

AppName={#APPID}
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
DisableDirPage=no
DisableProgramGroupPage=yes
DefaultGroupName={#AppPublisher}
OutputDir=output

; Disable creation of uninstall
Uninstallable=no
; Disable install to "Add or Remove Programs" folder
CreateUninstallRegKey=no

Compression=lzma
SolidCompression=yes

WindowVisible=yes
WindowShowCaption=no
SetupIconFile={#ICON}
WizardImageFile=autostradeTECH.bmp
BackColor=$DED6CF
BackColor2=$674614
DisableReadyMemo=yes
DisableReadyPage=yes
AllowCancelDuringInstall=no
DisableFinishedPage=yes

SetupLogging=yes

;SignTool=signWithAutostradeTECH.pfx
;SignedUninstaller=no

[Messages]
BeveledLabel={#AppPublisher}
WelcomeLabel1=Programma di installazione%n%n[name] versione {#VERSIONEX}
WelcomeLabel2=[name/ver] sarà installato sul computer.%n%nAssicurarsi che l'applicazione [name/ver] sia chiusa prima di procedere.


[Languages]
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"

[CustomMessages]
italian.FullInstallation=Installazione completa
italian.CustomInstallation=Altra istanza
italian.Core=Pacchetto principale
italian.Update=Risorse
italian.Settings=Impostazioni generali
italian.CustomSettings=Impostazioni altra istanza
italian.ConfigPageTitle=Configurazione del Display Node
italian.ConfigPageSubTitle=Impostazione parametri di configurazione
italian.ConfigPageMsg=Inserire il numero di istanza e la porta di ascolto del web-server, poi premere Avanti.italian.CoordPageMsg=Inserire la posizione e le dimensioni del monitor, poi premere Avanti.
italian.ConfigPageInstance=Numero istanza:
italian.ConfigPagePort=Porta di ascolto del web-server:
italian.ConfigPageX=Coordinata X del monitor:
italian.ConfigPageY=Coordinata Y del monitor:
italian.ConfigPageW=Larghezza del monitor:
italian.ConfigPageH=Altezza del monitor:
italian.ConfigPageMsgInstance=Il numero di istanza deve essere maggiore o uguale a 2.
italian.ConfigPageMsgPort=La porta di ascolto del web-server deve essere un numero valido.
italian.ConfigPageMsgX=La coordinata X del monitor deve essere un numero valido.
italian.ConfigPageMsgY=La coordinata Y del monitor deve essere un numero valido.
italian.ConfigPageMsgW=La larghezza del monitor deve essere un numero valido.
italian.ConfigPageMsgH=L'altezza del monitor deve essere un numero valido.


en.FullInstallation=Full installation
en.CustomInstallation=Other instance installation
en.Core=Core package files
en.Update=Resources
en.Settings=General settings
en.CustomSettings=Other instance settings
en.ConfigPageTitle=Display Node Setup
en.ConfigPageSubTitle=Configuration parameters
en.ConfigPageMsg=Enter the instance number and the listening port of the web-server, then click Next.
en.CoordPageMsg=Enter the monitor location and size, then click Next.
en.ConfigPageInstance=Instance number:
en.ConfigPagePort=Webserver port:
en.ConfigPageX=Left monitor coord:
en.ConfigPageY=Top monitor coord:
en.ConfigPageW=Monitor width:
en.ConfigPageH=Monitor height:
en.ConfigPageMsgInstance=The instance must be a number equal or greater than 2.
en.ConfigPageMsgPort=The web-server port must be a valid number.
en.ConfigPageMsgX=The left coord must be a valid number.
en.ConfigPageMsgY=The top coord must be a valid number.
en.ConfigPageMsgW=The width must be a valid number.
en.ConfigPageMsgH=The height must be a valid number.


es.FullInstallation=Instalación Completa
es.CustomInstallation=Instalación otra instancia
es.Core=Paquete principal
es.Update=Archivos de recursos
es.Settings=Configuración general
es.CustomSettings=Configuraciones otra instancia
es.ConfigPageTitle=Configuración del monitor
es.ConfigPageSubTitle=Configurando los parámetros
es.ConfigPageMsg=Ingrese el número de instancia y el puerto de escucha del servidor web, luego presiona Siguiente.
es.CoordPageMsg=Ingrese la ubicación y el tamaño del monitor, luego presiona Siguiente.
es.ConfigPageInstance=Número de instancia:
es.ConfigPagePort=Puerto de escucha del servidor web:
es.ConfigPageX=Coordenadas X:
es.ConfigPageY=Coordenadas Y:
es.ConfigPageW=Ancho del monitor:
es.ConfigPageH=Altura del monitor:
es.ConfigPageMsgInstance=El número de instancia debe ser mayor o igual a 2.
es.ConfigPageMsgPort=El puerto de escucha del servidor web debe ser un número válido.
es.ConfigPageMsgX=La coordenada X del monitor debe ser un número válido.
es.ConfigPageMsgY=La coordenada Y del monitor debe ser un número válido.
es.ConfigPageMsgW=El ancho del monitor debe ser un número válido.
es.ConfigPageMsgH=La altura del monitor debe ser un número válido.


[Types]
Name: "full"; Description: "{cm:FullInstallation}"
Name: "custom"; Description: "{cm:CustomInstallation}"; Flags: iscustom 


[Components]
Name: "core"; Description: "{cm:Core}"; Types: full; Flags: fixed
Name: "update"; Description: "{cm:Update}"; Types: full; Flags: fixed
Name: "settings"; Description: "{cm:Settings}"; Types: full; Flags: fixed
Name: "custom"; Description: "{cm:CustomSettings}"; Types: custom; Flags: fixed

[Run]
; lancio il setup del core
Filename: "{app}\tmp\{#FRIENDLYNAME}core_setup-{#VERSIONCORE}.exe"; Parameters: {code:GetRunParams};  Flags: hidewizard; Components: core

; lancio il setup del update
Filename: "{app}\tmp\{#FRIENDLYNAME}_update-{#VERSION}.exe"; Parameters: {code:GetRunParams};  Flags: hidewizard; Components: update

; lancio il setup della patch
;Filename: "{app}\tmp\quad2_patch-{#VERSIONPATCH}.exe"; Parameters: "/SP /SILENT /SUPPRESSMSGBOXES /DIR=expand:{app} /LANG=expand:{language} ";  Flags: hidewizard; Components: update


[Dirs]
Name: "{app}\tmp"; Flags: uninsalwaysuninstall deleteafterinstall

[Files]
Source: "output\{#FRIENDLYNAME}_update-{#VERSION}.exe"; DestDir: "{app}\tmp"; Flags: ignoreversion deleteafterinstall; Components: update
Source: "output\{#FRIENDLYNAME}core_setup-{#VERSIONCORE}.exe"; DestDir: "{app}\tmp"; Flags: ignoreversion deleteafterinstall; Components: core
Source: "input\bin\quad2_start.bat"; DestDir: "{app}\bin";  DestName: quad2_start_{code:GetConfig|instance}.bat; Flags: ignoreversion; Components: custom; Check: isAspiOrAcsaInstalMode;
Source: "anywall\bin\displaynode_start.bat"; DestDir: "{app}\bin";  DestName: displaynode_start_{code:GetConfig|instance}.bat; Flags: ignoreversion; Components: custom; Check: isCrismaInstalMode;


Source: "autostradeTECH.bmp"; DestDir: "{app}"; Flags: ignoreversion deleteafterinstall

Source: "anywall\licenza\expired_license_ita.bmp"; DestDir: "{app}\img"; DestName: expired_license.bmp; Languages: italian; Components: update
Source: "anywall\licenza\expired_license_eng.bmp"; DestDir: "{app}\img"; DestName: expired_license.bmp; Languages: en; Components: update
Source: "anywall\licenza\expired_license_esp.bmp"; DestDir: "{app}\img"; DestName: expired_license.bmp; Languages: es; Components: update
Source: "anywall\licenza\expiring_license_ita.bmp"; DestDir: "{app}\img"; DestName: expiring_license.bmp; Languages: italian; Components: update
Source: "anywall\licenza\expiring_license_eng.bmp"; DestDir: "{app}\img"; DestName: expiring_license.bmp; Languages: en; Components: update
Source: "anywall\licenza\expiring_license_esp.bmp"; DestDir: "{app}\img"; DestName: expiring_license.bmp; Languages: es; Components: update

;Source: "output\quad2_patch-{#VERSIONPATCH}.exe"; DestDir: "{app}\tmp"; Flags: ignoreversion deleteafterinstall; Components: update

; NOTE: Don't use "Flags: ignoreversion" on any shared system files


[INI]
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "webPort"; String: "{code:GetConfig|port}"; Flags: createkeyifdoesntexist; Components: custom
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "instance"; String: "{code:GetConfig|instance}"; Flags: createkeyifdoesntexist; Components: customFilename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "logFile"; String: "log/quadmanager2_{code:GetConfig|instance}.log"; Flags: createkeyifdoesntexist; Components: custom
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "startViewersPort"; String: "{code:GetConfig|startViewersPort}"; Flags: createkeyifdoesntexist; Components: custom
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "startRepeatersInputPort"; String: "{code:GetConfig|startRepeatersInputPort}"; Flags: createkeyifdoesntexist; Components: custom
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "startRepeatersOutputPort"; String: "{code:GetConfig|startRepeatersOutputPort}"; Flags: createkeyifdoesntexist; Components: custom
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "desktopSenderOutputPort"; String: "{code:GetConfig|desktopSenderOutputPort}"; Flags: createkeyifdoesntexist; Components: custom
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "ctrlAuthType"; String: "1"; Flags: createkeyifdoesntexist; Components: custom
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "ctrlAuthLocalUser"; String: "admin"; Flags: createkeyifdoesntexist; Components: custom
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "ctrlAuthLocalPwd"; String: "AOQaf"; Flags: createkeyifdoesntexist; Components: custom
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "offsetX"; String: "{code:GetConfig|x}"; Flags: createkeyifdoesntexist; Components: custom
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "offsetY"; String: "{code:GetConfig|y}"; Flags: createkeyifdoesntexist; Components: custom
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "quadSizeW"; String: "{code:GetConfig|w}"; Flags: createkeyifdoesntexist; Components: custom
Filename: "{app}\dat\quad2_{code:GetConfig|instance}.conf"; Section: "GENERAL"; Key: "quadSizeH"; String: "{code:GetConfig|h}"; Flags: createkeyifdoesntexist; Components: custom

[Icons]
; crea il collegamento a quad2_start.bat in esecuzione automatica
; (il nome del link in esecuzione automatica deve corrispondere a quello lanciato da riavvio.vbs nel pacchetto downloader)
;Name: "{userstartup}\quad2_start_{code:GetConfig|instance}.bat"; Filename: "{app}\bin\quad2_start_{code:GetConfig|instance}.bat"; Parameters: "..\dat\quad2_{code:GetConfig|instance}.conf  {code:GetConfig|instance}"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin" ; Flags: runminimized ; Check: (not IsAdmin) and FileNotExistsCheck(ExpandConstant('{userstartup}\quad2_start_{code:GetConfig|instance}.bat.lnk')); Components: custom
;Name: "{commonstartup}\quad2_start_{code:GetConfig|instance}.bat"; Filename: "{app}\bin\quad2_start_{code:GetConfig|instance}.bat"; Parameters: "..\dat\quad2_{code:GetConfig|instance}.conf  {code:GetConfig|instance}"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin" ; Flags: runminimized ; Check: (IsAdmin) and FileNotExistsCheck(ExpandConstant('{commonstartup}\quad2_start_{code:GetConfig|instance}.bat.lnk')) and FileNotExistsCheck(ExpandConstant('{userstartup}\quad2_start_{code:GetConfig|instance}.bat.lnk')); Components: custom
Name: "{autostartup}\{#FRIENDLYNAME}_start_{code:GetConfig|instance}.bat"; Filename: "{app}\bin\{#FRIENDLYNAME}_start_{code:GetConfig|instance}.bat"; Parameters: "..\dat\quad2_{code:GetConfig|instance}.conf  {code:GetConfig|instance}"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin" ; Flags: runminimized; Components: custom ; Check: CheckStartupLink();

; crea il collegamento a quad2_start.bat sul desktop
;Name: "{userdesktop}\TELECAMERE_{code:GetConfig|instance}"; Filename: "{app}\bin\quad2_start_{code:GetConfig|instance}.bat"; Parameters: "..\dat\quad2_{code:GetConfig|instance}.conf  {code:GetConfig|instance}"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin" ; Flags: runminimized ; Check: (not IsAdmin) and FileNotExistsCheck(ExpandConstant('{userdesktop}\TELECAMERE_{code:GetConfig|instance}.lnk')) ; Components: custom
;Name: "{commondesktop}\TELECAMERE_{code:GetConfig|instance}"; Filename: "{app}\bin\quad2_start_{code:GetConfig|instance}.bat"; Parameters: "..\dat\quad2_{code:GetConfig|instance}.conf  {code:GetConfig|instance}"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin" ; Flags: runminimized ; Check: (IsAdmin) and FileNotExistsCheck(ExpandConstant('{commondesktop}\TELECAMERE_{code:GetConfig|instance}.lnk')) and FileNotExistsCheck(ExpandConstant('{userdesktop}\TELECAMERE_{code:GetConfig|instance}.lnk')) ; Components: custom
Name: "{autodesktop}\{#SHORTCUTNAME}_{code:GetConfig|instance}"; Filename: "{app}\bin\{#FRIENDLYNAME}_start_{code:GetConfig|instance}.bat"; Parameters: "..\dat\quad2_{code:GetConfig|instance}.conf  {code:GetConfig|instance}"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin" ; Flags: runminimized; Components: custom ; Check: CheckDesktopLink();

; crea il collegamento nel menu start
;Name: "{group} Quad Viewer\Quad Start - instance n. {code:GetConfig|instance}"; Filename: "{app}\bin\quad2_start_{code:GetConfig|instance}.bat"; Parameters: "..\dat\quad2_{code:GetConfig|instance}.conf  {code:GetConfig|instance}"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin"  ; Flags: runminimized  ; Components: custom 
Name: "{group} {#APPNAME}\Start instance n. {code:GetConfig|instance}"; Filename: "{app}\bin\{#FRIENDLYNAME}_start_{code:GetConfig|instance}.bat"; Parameters: "..\dat\quad2_{code:GetConfig|instance}.conf  {code:GetConfig|instance}"; IconFilename: "{app}\bin\icon1.ico"; WorkingDir: "{app}\bin"  ; Flags: runminimized; Components: custom ; Check: not CheckInstallFilesOnly;



[Code]
var 
  ConfigPage: TInputQueryWizardPage;
  ConfigPageID: Integer;
  CoordPage: TInputQueryWizardPage;
  CoordPageID: Integer;
  NewInstanceNumber: Integer;
  NewInstanceX: Integer;
  NewInstanceY: Integer;
  NewInstanceW: Integer;
  NewInstanceH: Integer;
  installPath: String;
  appAlreadyInstalled, appInstalledAsAdmin: Boolean;
  installFilesOnly: Boolean;

function GetWizardPageName(PageID: Integer): String;
begin
 if PageID = wpWelcome then
    Result := 'wpWelcome'
  else if PageID = wpLicense then
    Result := 'wpLicense'
  else if PageID = wpPassword then
    Result := 'wpPassword'
  else if PageID = wpInfoBefore then
    Result := 'wpInfoBefore'
  else if PageID = wpUserInfo then
    Result := 'wpUserInfo'
  else if PageID = wpSelectDir then
    Result := 'wpSelectDir'
  else if PageID = wpSelectComponents then
    Result := 'wpSelectComponents'
  else if PageID = wpSelectProgramGroup then
    Result := 'wpSelectProgramGroup'
  else if PageID = wpSelectTasks then
    Result := 'wpSelectTasks'
  else if PageID = wpReady then
    Result := 'wpReady'
  else if PageID = wpPreparing then
    Result := 'wpPreparing'
  else if PageID = wpInstalling then
    Result := 'wpInstalling'
  else if PageID = wpInfoAfter then
    Result := 'wpInfoAfter'
  else if PageID = wpFinished then
    Result := 'wpFinished'
//  else if PageID = UsagePage then
//    Result := 'UsagePage'
  else if PageID = ConfigPageID then
    Result := 'ConfigPage'
  else 
    Result := 'unknown'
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
//  if (CompareText(sFilesOnlyParam, 'bho') = 0)   then
  if (WizardSilent())   then
    begin
      installFilesOnly := True;
      Log('App installed in silent mode so we copy files only');
    end
  else
    begin
      installFilesOnly := False;    
      Log('App installed in interactive mode so we create links'); 
    end;
end;

procedure InitializeWizard;
begin
DetectInstallInfo();

Log('ActiveLanguage='+ActiveLanguage);
  { Create the pages }
  ConfigPage := CreateInputQueryPage(wpSelectComponents, ExpandConstant('{cm:ConfigPageTitle}'), ExpandConstant('{cm:ConfigPageSubTitle}'), ExpandConstant('{cm:ConfigPageMsg}'));
  ConfigPage.Add(ExpandConstant('{cm:ConfigPageInstance}'), False);
  ConfigPage.Add(ExpandConstant('{cm:ConfigPagePort}'), False);

  ConfigPageID := ConfigPage.ID;


  CoordPage := CreateInputQueryPage(ConfigPage.ID, ExpandConstant('{cm:ConfigPageTitle}'), ExpandConstant('{cm:ConfigPageSubTitle}'), ExpandConstant('{cm:ConfigPageMsg}'));
  CoordPage.Add(ExpandConstant('{cm:ConfigPageX}'), False);
  CoordPage.Add(ExpandConstant('{cm:ConfigPageY}'), False);
  CoordPage.Add(ExpandConstant('{cm:ConfigPageW}'), False);
  CoordPage.Add(ExpandConstant('{cm:ConfigPageH}'), False);

  CoordPageID := CoordPage.ID;  

  { Set default values }
  ConfigPage.Values[0] := '2';
  ConfigPage.Values[1] := '81';
  CoordPage.Values[0] := '0';
  CoordPage.Values[1] := '0';
  CoordPage.Values[2] := '800';
  CoordPage.Values[3] := '600';

  Log('InitializeWizard - created ConfigPage --> '+ GetWizardPageName(ConfigPage.ID) + Format(' [PageID %d] ', [ConfigPage.ID]));
end;


procedure RegisterPreviousData(PreviousDataKey: Integer);
begin
  { Store the settings so we can restore them next time }
  SetPreviousData(PreviousDataKey, 'instance', ConfigPage.Values[0]);
  SetPreviousData(PreviousDataKey, 'port', ConfigPage.Values[1]);
end;


function ShouldSkipPage(PageID: Integer): Boolean;
begin
//Log('WizardSetupType = '+ WizardSetupType(false) + Format(' [ShouldSkipPage %d] ', [PageID])+Format('[ConfigPageID %d]', [ConfigPageID])+Format('[IsComponentSelected(custom) = %d]', [IsComponentSelected('custom')]));
Log('ShouldSkipPage = '+ GetWizardPageName(PageID) + Format(' [PageID %d] ', [PageID]));
//Log('WizardSetupType = '+ WizardSetupType(false) + Format('ShouldSkipPage %d ConfigPageID=%d IsComponentSelected(custom) = %d', PageID, ConfigPageID, [IsComponentSelected('custom')]));
Log('WizardSetupType = '+ WizardSetupType(false));
  { initialize result to not skip any page (not necessary, but safer) }
  Result := False;

  { if the page that is asked to be skipped is your custom page, then... }

  if ((PageID = ConfigPageID) or (PageID = CoordPageID)) then
  { if the component is not selected, skip the page }
  begin
    if (WizardSetupType(false) <> 'custom') then
    begin
      Result := True;
    end;
  end;    
end;
 procedure CurPageChanged(CurPageID: Integer);
begin
  { Called after a new wizard page (specified by CurPageID) is shown. }
  Log('CurPageChanged = '+ GetWizardPageName(CurPageID) + Format(' [CurPageID %d] ', [CurPageID]));
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  I: Integer;
begin
  { Validate certain pages before allowing the user to proceed }  Log('NextButtonClick = '+ GetWizardPageName(CurPageID) + Format(' [CurPageID %d] ', [CurPageID]));
  Result := True;
  if CurPageID = ConfigPage.ID then begin
    I := StrToIntDef( ConfigPage.Values[0], 0 );
    {validate the instance}
    if I < 2 then begin
      MsgBox('{cm:ConfigPageMsgInstance}', mbError, MB_OK);
      Result := False;
    end else begin
      NewInstanceNumber := I;
      {validate the port}
      I := StrToIntDef( ConfigPage.Values[1], 0 );
      if I = 0 then begin
        MsgBox('{cm:ConfigPageMsgPort}', mbError, MB_OK);
        Result := False;
      end;
    end;
  end else if CurPageID = CoordPage.ID then begin
    I := StrToIntDef( CoordPage.Values[0], -10000 );
    {validate the x coord}
    if I = -10000 then begin
      MsgBox('{cm:ConfigPageMsgX}', mbError, MB_OK);
      Result := False;
    end else begin
      NewInstanceX := I;
      I := StrToIntDef( CoordPage.Values[1], -10000 );
      {validate the y coord}
      if I = -10000 then begin
        MsgBox('{cm:ConfigPageY}', mbError, MB_OK);
        Result := False;
      end else begin
        NewInstanceY := I;
        I := StrToIntDef( CoordPage.Values[2], -10000 );
        {validate the w coord}
        if I < 0 then begin
          MsgBox('{cm:ConfigPageW}', mbError, MB_OK);
          Result := False;
        end else begin
          NewInstanceW := I;
          I := StrToIntDef( CoordPage.Values[3], -10000 );
          {validate the h coord}
          if I < 0 then begin
            MsgBox('{cm:ConfigPageH}', mbError, MB_OK);
            Result := False;
          end else begin
            NewInstanceH := I;

          end;
        end;
      end;
    end;
  end;
end;

function GetConfig(Param: String): String;
begin
  { Return a config values }
  { Could also be split into separate functions }
  if Param = 'instance' then
    Result := ConfigPage.Values[0]
  else if Param = 'port' then
    Result := ConfigPage.Values[1]
  else if Param = 'x' then
    Result := CoordPage.Values[0]
  else if Param = 'y' then
    Result := CoordPage.Values[1]
  else if Param = 'w' then
    Result := CoordPage.Values[2]
  else if Param = 'h' then
    Result := CoordPage.Values[3]
  else if Param = 'startViewersPort' then
  begin
    Result := IntToStr(19080 + (NewInstanceNumber * 1000));
  end
  else if Param = 'startRepeatersInputPort' then
  begin
    Result := IntToStr(19100 + (NewInstanceNumber * 1000));
  end
  else if Param = 'startRepeatersOutputPort' then
  begin
    Result := IntToStr(19160 + (NewInstanceNumber * 1000));
  end
  else if Param = 'desktopSenderOutputPort' then
  begin
    Result := IntToStr(19098 + (NewInstanceNumber * 1000));
  end;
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

function GetRunParams(Value: string): string;
var
  base: String;
begin
  base := '/SP /SILENT /SUPPRESSMSGBOXES /DIR='+ExpandConstant('{app}')+' /LANG='+ExpandConstant('{language}')+' /LOG';

  if (appInstalledAsAdmin) then
  begin
    if (IsAdmin()) then
    begin
      //se è già installata e siamo admin
      Result := base+' /ALLUSERS ';
    end
    else
    begin
      //se è già installata ma NON siamo admin, si installano solo i files
      Result := base+' /CURRENTUSER /FILESONLY=1';
    end
  end
  else
  begin
    if (appAlreadyInstalled) then
    begin
      if (IsAdmin()) then
      begin
        Result := base+' /CURRENTUSER ';
      end
      else
      begin
  //      Result := base+' /CURRENTUSER /FILESONLY=1';
        Result := base+' /CURRENTUSER';
      end
    end
    else
    begin
      if (IsAdmin()) then
      begin
        Result := base+' /ALLUSERS ';
      end
      else
      begin
        Result := base+' /CURRENTUSER';
      end
    end;
  end;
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


function CheckStartupLink(): Boolean;
var
  instance: String;
begin
  if (installFilesOnly) then
  begin 
    Log('Startup link skipped: install only files ');  
    Result := False;
    Exit;                                                                                                       
  end;
  instance := GetConfig('instance');
  if (not FileNotExistsCheck(ExpandConstant('{autostartup}\{#FRIENDLYNAME}_start_'+instance+'.bat.lnk'))) then
  begin 
    Log('Startup link skipped: '+ExpandConstant('{autostartup}\{#FRIENDLYNAME}_start_'+instance+'.bat.lnk')+' already present');  
    Result := False;
    Exit;                                                                                                       
  end;

  if ((IsAdminInstallMode) and (not FileNotExistsCheck(ExpandConstant('{userstartup}\{#FRIENDLYNAME}_start_'+instance+'.bat.lnk')))) then
  begin
    Log('Local startup link skipped: '+ExpandConstant('{userstartup}\{#FRIENDLYNAME}_start_'+instance+'.bat.lnk')+' already present');   
    Result := False;
    Exit;                                                                                                       
  end;
  Log('Startup link installed on '+ExpandConstant('{autostartup}\{#FRIENDLYNAME}_start_'+instance+'.bat.lnk'));                                                                                                                                                                                                        
  Result := True; 
end;

function CheckDesktopLink(): Boolean;
var
  instance: String;
begin
  if (installFilesOnly) then
  begin 
    Log('Desktop link skipped: install only files ');  
    Result := False;
    Exit;                                                                                                       
  end;
  instance := GetConfig('instance');
  if (not FileNotExistsCheck(ExpandConstant('{autodesktop}\{#SHORTCUTNAME}_'+instance+'.lnk'))) then
  begin 
    Log('Desktop link skipped: '+ExpandConstant('{autodesktop}\{#SHORTCUTNAME}_'+instance+'.lnk')+' already present');  
    Result := False;
    Exit;                                                                                                       
  end;

  if ((IsAdminInstallMode) and (not FileNotExistsCheck(ExpandConstant('{userdesktop}\{#SHORTCUTNAME}_'+instance+'.lnk')))) then
  begin
    Log('Local desktop link skipped: '+ExpandConstant('{userdesktop}\{#SHORTCUTNAME}_'+instance+'.lnk')+' already present');   
    Result := False;
    Exit;                                                                                                       
  end;
  Log('Desktop link installed on '+ExpandConstant('{autodesktop}\{#SHORTCUTNAME}_'+instance+'.lnk'));                                                                                                                                                                                                        
  Result := True; 
end;

function CheckInstallFilesOnly(): Boolean;
begin
  Result := installFilesOnly;
end;
