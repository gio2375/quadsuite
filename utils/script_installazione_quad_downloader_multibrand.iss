; QUESTO SCRIPT PRODUCE UN SETUP CHE SCARICA LA VERSIONE GIUSTA DELLA APP

;#define public CRISMA      1
;#define public ACSA       1
#define public AUTOSTRADE 1

#define public HOME_DIR "c:\prd"

#if DEFINED(CRISMA) != 0
  #define public DONWLOADURL      "http://versionsrv/get_package.php?path=displaynode&filename="
  #define public FRIENDLYNAME     'displaynode'
  #define public APPID            'Crisma Security Display Node'
  #define public APPNAME          'Display Node'
  #define public SHORTCUTNAME     'DisplayNode'
  #define public AppPublisher     'Crisma Security'
  #define public AppPublisherURL  'https://www.crismasecurity.it'
  #define public ICON             'anywall\CrismaSecurity.ico'
#elif DEFINED(ACSA) != 0
  #define public DONWLOADURL      "http://versionsrv/get_package.php?path=quad2&filename="
  #define public FRIENDLYNAME     'quad2'
  #define public APPID            "Autostrade Tech Quad Viewer"
  #define public APPNAME          'Quad Viewer'
  #define public SHORTCUTNAME     'QuadViewer'
  #define public AppPublisher     'Autostrade Tech'
  #define public AppPublisherURL  'http://www.autostrade.it'
  #define public ICON             'input\bin\icon1.ico'
#else
  #define public DONWLOADURL      "http://versionsrv/get_package.php?path=quad2&filename="
  #define public FRIENDLYNAME     'quad2'
  #define public APPID            "Autostrade Tech Quad Viewer"
  #define public APPNAME          'Quad Viewer'
  #define public SHORTCUTNAME     'TELECAMERE'
  #define public AppPublisher     'Autostrade Tech'
  #define public AppPublisherURL  'http://www.autostrade.it'
  #define public ICON             'input\bin\icon1.ico'
#endif


; NOK
;#define public DONWLOADURL "ftp://bvw:bvw@bvwtst/dat/"
;#define public DONWLOADURL "ftp://viabilita:viabilita@versionsrv.gruppo.autostrade.it:21/quad2/"
; #define public DONWLOADURL "ftp://viabilita:viabilita@100.53.12.20/quad2/"
; #define public DONWLOADURL "http://versionsrv.gruppo.autostrade.it/get_package.php?path=quad2&filename="
; #define public DONWLOADURL "ftp://viabilita:viabilita@ss0611001:21/quad2/"

; IMPORTANTE EDITARE QUESTA VOCE CON LA VERSIONE CONTENUTA IN VERSION
; la versione va cambiata anche nelle sezioni [Pre-PostCompile] perche' non supportano le variabili
#define public VERSION "3.7.20"
#define public VERSIONEX "3.7.20.1"
#define public MINVERSIONFORUPDATE "3.7.19"

#define public VCREDIST_PKG "vcredist2008SP1_x86.exe"

[PostCompile]
Name: "deploy\Crea_pacchetto_downloader.bat"; Parameters: "3.7.20 "; Flags: abortonerror cmdprompt redirectoutput

[Setup]
;dato che in XP sp2 mancano le dll relative a VC9
;la minima versione e' Win7
MinVersion=6.1
OutputBaseFilename={#FRIENDLYNAME}_downloader-{#VERSION}
;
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
AppComments={#APPID} setup
AppCopyright={#AppPublisher}
DefaultDirName={#HOME_DIR}\{#FRIENDLYNAME}
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputDir=output

UsePreviousAppDir=yes
; Disable creation of uninstall
Uninstallable=no
; Disable install to "Add or Remove Programs" folder
CreateUninstallRegKey=no

Compression=lzma
SolidCompression=yes

WindowVisible=yes
WindowShowCaption=no
SetupIconFile={#ICON}
BackColor=$DED6CF
BackColor2=$674614
DisableReadyMemo=yes
DisableReadyPage=yes
AllowCancelDuringInstall=no
DisableFinishedPage=yes

;SignTool=signWithAutostradeTECH.pfx
;SignedUninstaller=no

[Messages]
;BeveledLabel={#AppPublisher}
;WelcomeLabel1=Programma di installazione%n%n[name] versione {#VERSIONEX}
;WelcomeLabel2=[name/ver] sarà installato sul computer.%n%nAssicurarsi che l'applicazione [name/ver] sia chiusa prima di procedere.
ReadyLabel1=Il programma è pronto per iniziare l'installazione nel computer.



[Languages]
Name: "it"; MessagesFile: "compiler:Languages\Italian.isl"


#pragma include __INCLUDE__ + ";" + ReadReg(HKLM, "Software\Mitrich Software\Inno Download Plugin", "InstallDir")
#include <idp.iss>
#include <idplang\Italian.iss>

[Code]
#IFDEF UNICODE
  #DEFINE AW "W"
#ELSE
  #DEFINE AW "A"
#ENDIF
type
  INSTALLSTATE = Longint;
const
  INSTALLSTATE_INVALIDARG = -2;  // An invalid parameter was passed to the function.
  INSTALLSTATE_UNKNOWN = -1;     // The product is neither advertised or installed.
  INSTALLSTATE_ADVERTISED = 1;   // The product is advertised but not installed.
  INSTALLSTATE_ABSENT = 2;       // The product is installed for a different user.
  INSTALLSTATE_DEFAULT = 5;      // The product is installed for the current user.

  VC_2005_REDIST_X86 = '{A49F249F-0C91-497F-86DF-B2585E8E76B7}';
  VC_2005_REDIST_X64 = '{6E8E85E8-CE4B-4FF5-91F7-04999C9FAE6A}';
  VC_2005_REDIST_IA64 = '{03ED71EA-F531-4927-AABD-1C31BCE8E187}';
  VC_2005_SP1_REDIST_X86 = '{7299052B-02A4-4627-81F2-1818DA5D550D}';
  VC_2005_SP1_REDIST_X64 = '{071C9B48-7C32-4621-A0AC-3F809523288F}';
  VC_2005_SP1_REDIST_IA64 = '{0F8FB34E-675E-42ED-850B-29D98C2ECE08}';
  VC_2005_SP1_ATL_SEC_UPD_REDIST_X86 = '{837B34E3-7C30-493C-8F6A-2B0F04E2912C}';
  VC_2005_SP1_ATL_SEC_UPD_REDIST_X64 = '{6CE5BAE9-D3CA-4B99-891A-1DC6C118A5FC}';
  VC_2005_SP1_ATL_SEC_UPD_REDIST_IA64 = '{85025851-A784-46D8-950D-05CB3CA43A13}';

  VC_2008_REDIST_X86 = '{FF66E9F6-83E7-3A3E-AF14-8DE9A809A6A4}';
  VC_2008_REDIST_X64 = '{350AA351-21FA-3270-8B7A-835434E766AD}';
  VC_2008_REDIST_IA64 = '{2B547B43-DB50-3139-9EBE-37D419E0F5FA}';
  VC_2008_SP1_REDIST_X86 = '{9A25302D-30C0-39D9-BD6F-21E6EC160475}';
  VC_2008_SP1_REDIST_X64 = '{8220EEFE-38CD-377E-8595-13398D740ACE}';
  VC_2008_SP1_REDIST_IA64 = '{5827ECE1-AEB0-328E-B813-6FC68622C1F9}';
  VC_2008_SP1_ATL_SEC_UPD_REDIST_X86 = '{1F1C2DFC-2D24-3E06-BCB8-725134ADF989}';
  VC_2008_SP1_ATL_SEC_UPD_REDIST_X64 = '{4B6C7001-C7D6-3710-913E-5BC23FCE91E6}';
  VC_2008_SP1_ATL_SEC_UPD_REDIST_IA64 = '{977AD349-C2A8-39DD-9273-285C08987C7B}';
  VC_2008_SP1_MFC_SEC_UPD_REDIST_X86 = '{9BE518E6-ECC6-35A9-88E4-87755C07200F}';
  VC_2008_SP1_MFC_SEC_UPD_REDIST_X64 = '{5FCE6D76-F5DC-37AB-B2B8-22AB8CEDB1D4}';
  VC_2008_SP1_MFC_SEC_UPD_REDIST_IA64 = '{515643D1-4E9E-342F-A75A-D1F16448DC04}';

  VC_2010_REDIST_X86 = '{196BB40D-1578-3D01-B289-BEFC77A11A1E}';
  VC_2010_REDIST_X64 = '{DA5E371C-6333-3D8A-93A4-6FD5B20BCC6E}';
  VC_2010_REDIST_IA64 = '{C1A35166-4301-38E9-BA67-02823AD72A1B}';
  VC_2010_SP1_REDIST_X86 = '{F0C3E5D1-1ADE-321E-8167-68EF0DE699A5}';
  VC_2010_SP1_REDIST_X64 = '{1D8E6291-B0D5-35EC-8441-6616F567A0F7}';
  VC_2010_SP1_REDIST_IA64 = '{88C73C1C-2DE5-3B01-AFB8-B46EF4AB41CD}';



function GetNumber(var temp: String): Integer;
  var
  part: String;
  pos1: Integer;
  begin
  if Length(temp) = 0 then
  begin
    Result := -1;
    Exit;
  end;
  pos1 := Pos('.', temp);
  if (pos1 = 0) then
    begin
      Result := StrToInt(temp);
      temp := '';
    end
  else
    begin
      part := Copy(temp, 1, pos1 - 1);
      temp := Copy(temp, pos1 + 1, Length(temp));
      Result := StrToInt(part);
    end;
end;

function CompareInner(var temp1, temp2: String): Integer;
  var
  num1, num2: Integer;
  begin
  num1 := GetNumber(temp1);
  num2 := GetNumber(temp2);
  if (num1 = -1) or (num2 = -1) then
    begin
      Result := 0;
      Exit;
    end;
  if (num1 > num2) then
    begin
      Result := 1;
    end
  else if (num1 < num2) then
    begin
      Result := -1;
    end
  else
    begin
      Result := CompareInner(temp1, temp2);
    end;
end;

function CompareVersion(str1, str2: String): Integer;
  var
  temp1, temp2: String;
  begin
  temp1 := str1;
  temp2 := str2;
  Result := CompareInner(temp1, temp2);
end; 


procedure ExitProcess(exitCode:integer);
  external 'ExitProcess@kernel32.dll stdcall';
 
var
  appNeedToBeInstalled: Boolean;
  vcredistNeedToBeInstalled: Boolean;
  setupToBeDownloaded, setupDownloadUrl, setupDownloadedPath: String;
  vcredistDownloadUrl, vcredistDownloadedPath: String;
  canShowMsgBoxes : boolean;
  installPath: String;
  appAlreadyInstalled, appInstalledAsAdmin: Boolean;

function MsiQueryProductState(szProduct: string): INSTALLSTATE; 
  external 'MsiQueryProductState{#AW}@msi.dll stdcall';

function VCVersionInstalled(const ProductID: string): Boolean;
begin
  Result := MsiQueryProductState(ProductID) = INSTALLSTATE_DEFAULT;
end;

function VCRedistNeedsInstall: Boolean;
begin
  // here the Result must be True when you need to install your VCRedist
  // or False when you don't need to, so now it's upon you how you build
  // this statement, the following won't install your VC redist only when
  // the Visual C++ 2008 Redist (x86) and Visual C++ 2008 SP1 Redist(x86)
  // are installed for the current user
//  Result := not (VCVersionInstalled(VC_2008_REDIST_X86) and  VCVersionInstalled(VC_2008_SP1_REDIST_X86));
  Result := not (VCVersionInstalled(VC_2008_SP1_REDIST_X86));
end;  

procedure DetectIfIsSilent();
var
j: Cardinal;
begin
  Log('--> DetectIfIsSilent ');
  canShowMsgBoxes := true;
  for j := 1 to ParamCount do
    begin
      if ((CompareText(ParamStr(j),'/silent') = 0) or (CompareText(ParamStr(j),'/verysilent') = 0))  then
        begin
          canShowMsgBoxes := false
          break;
        end
    end; 
end;

procedure DetectIfVCRedistNeedsInstall();
var
S: Cardinal;
begin
  Log('--> DetectIfVCRedistNeedsInstall ');
  S := GetWindowsVersion();
  // check for Vista or later
  if (S >= $06000000) 
  then
    begin
      Log('MSVC already installed on Windows ver. '+GetWindowsVersionString());
      vcredistNeedToBeInstalled := False;
      Exit;
    end
  else
    begin
      if ( VCRedistNeedsInstall() ) then
        begin
          Log('MSVC NOT installed on Windows ver. '+GetWindowsVersionString());
          vcredistNeedToBeInstalled := True;
          vcredistDownloadUrl := '{#DONWLOADURL}{#VCREDIST_PKG}';
          vcredistDownloadedPath := expandconstant('{src}\{#VCREDIST_PKG}');
        end
      else
        begin
          Log('MSVC redist already installed on Windows ver. '+GetWindowsVersionString());
          vcredistNeedToBeInstalled := False;
        end
    end

end;

function BoolToStr(Value: Boolean): String; 
begin
  if Value then
    Result := 'Yes'
  else
    Result := 'No';
end;

procedure Alert(msg: String);                                                                                                                                                                         
begin 
    Log(msg);
    if ( canShowMsgBoxes ) then
    begin
      SuppressibleMsgBox(msg, mbInformation, MB_OK, IDYES);
    end                                                                                                                                                                                                    
end; 
   
procedure DetectInstallInfo();
var
  sRegistryPath: string;
  sInstallPathString: String;
  sInstallUserString: String;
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
end;
     
procedure InitializeWizard();
var
  oldVersion, versionFile, downloadDir, server: String;  
  oldVersionAnsi: AnsiString; 
  CompareVersionResult, resultCode: Integer;
begin
  DetectInstallInfo();
  Log('This app will be installed on '+installPath+' [IsAdminInstallMode='+BoolToStr(IsAdminInstallMode())+'][IsAdminLoggedOn='+BoolToStr(IsAdmin())+']');
  
  versionFile := installPath+'\VERSION';
  downloadDir := installPath+'\inst_tmp\';
  appNeedToBeInstalled := True;
  vcredistNeedToBeInstalled := False;
  setupToBeDownloaded := '{#FRIENDLYNAME}_setup-{#VERSION}.exe';

  DetectIfIsSilent();


//  DetectIfVCRedistNeedsInstall();

  if (appAlreadyInstalled) then
  begin
    Log('now LoadStringFromFile from '+versionFile);
    if not ( LoadStringFromFile(versionFile, oldVersionAnsi) ) then
    begin
      Log('File di versione '+versionFile+' non trovato: si esce');
      if (( canShowMsgBoxes = false ) or ( MsgBox('File di versione non trovato. Uscire dall''installazione?', mbConfirmation, MB_YESNO) = IDYES )) then
        begin
          Abort(); 
          Exit; 
        end;
    end
    else
    begin
      Log('LoadStringFromFile ok');
      oldVersion := String(oldVersionAnsi);
      Log('versione attuale: '+oldVersion);
      oldVersion := Trim(oldVersion);
      Log('versione attuale trimmata: '+oldVersion);
      {si compara la versione installata con quella da installare, nel caso si esce}
//      CompareVersionResult := CompareStr(oldVersion, '{#VERSION}');
      CompareVersionResult := CompareVersion(oldVersion, '{#VERSION}');
      Log('CompareVersion ritorna: '+IntToStr(CompareVersionResult));
      if ((CompareVersionResult = 0) or (CompareVersionResult > 0)) then                                                                                                                                                                                                                                                                                                                                   
        begin  
          Alert('Una versione uguale o superiore [' + oldVersion + '] dell''applicazione risulta installata.');
          Abort(); 
          Exit;                                                                                                                                                                                     
        end;                                                                                                                                                                                                     

      {adesso si va a vedere se fare un setup completo o un aggiornamento}
//      CompareVersionResult := CompareStr(oldVersion, '{#MINVERSIONFORUPDATE}');
      CompareVersionResult := CompareVersion(oldVersion, '{#MINVERSIONFORUPDATE}');
      if (CompareVersionResult < 0) then                                                                                                                                                                          
        begin   
          {se la versione attuale è minore della versione minima per fare un update}
          appNeedToBeInstalled := True; 
          setupToBeDownloaded := '{#FRIENDLYNAME}_setup-{#VERSION}.exe';  
          Log('setupToBeDownloaded={#FRIENDLYNAME}_setup-{#VERSION}.exe'); 
        end                                                                                                                                                                                                       
      else
        begin
          {se la versione attuale è maggiore della versione minima per fare un update}
          appNeedToBeInstalled := False;
          setupToBeDownloaded := '{#FRIENDLYNAME}_update-{#VERSION}.exe'; 
          Log('setupToBeDownloaded={#FRIENDLYNAME}_update-{#VERSION}.exe');   
        end;
    end
  end;

  server := expandconstant('{param:server|bho}');
  if (CompareText(server,'bho') = 0)   then
    begin
      setupDownloadUrl := '{#DONWLOADURL}' + setupToBeDownloaded;
    end
  else
    begin
      setupDownloadUrl := 'http://' + server + '/get_package.php?path={#FRIENDLYNAME}&filename=' + setupToBeDownloaded;     
    end;
  Log('download from '+setupDownloadUrl);
  setupDownloadedPath := expandconstant('{src}\') + setupToBeDownloaded;

end; 



procedure CurStepChanged(CurStep: TSetupStep);
var
  resultCode: Integer;
  Size: Integer;
  needReboot: Boolean;
  logdir: String;
  installmodeString: String;
begin
    needReboot := False;
    if CurStep = ssInstall then 
     begin
      Log('CurStepChanged --> ssInstall');
      Log('--> installPath '+installPath);
      Log('--> WizardDirValue '+WizardDirValue());
      Log('--> ExpandConstant '+ExpandConstant('{app}'));
     end;
    if CurStep = ssDone then 
     begin
      Log('CurStepChanged --> ssDone');
     end;

    if CurStep = ssPostInstall then 
     begin
      Log('CurStepChanged --> ssPostInstall');
      if ( canShowMsgBoxes ) then
        begin
          idpSetOption('ErrorDialog','FileList');
        end
      else
        begin
          idpSetOption('ErrorDialog','None');  
        end; 
      idpSetOption('AllowContinue','0');
      idpSetOption('DetailedMode','1');
      idpSetOption('UserAgent','QuadDownloader/{#VERSION}');
      idpSetOption('ConnectTimeout','5000');
      idpSetOption('ReceiveTimeout','90000');
      idpSetOption('InvalidCert', 'ignore');
      idpSetOption('RetryButton', '0');

  //    idpSetOption('ProxyMode','Direct');
{
commento
}
      if ( vcredistNeedToBeInstalled ) then
        begin
          Log('avvio download da '+vcredistDownloadUrl+' --> '+vcredistDownloadedPath);
          if idpDownloadFile(vcredistDownloadUrl, vcredistDownloadedPath) then
          begin
              Log('Download effettuato, avvio setup '+vcredistDownloadedPath);
              if Exec(vcredistDownloadedPath, '/q:a /c:"msiexec /i vcredist.msi /qb! /l*v '+vcredistDownloadedPath+'.log"', '', SW_SHOW, ewWaitUntilTerminated, ResultCode) then
              begin
                Alert('Installazione runtime Visual C++ 2008 SP1 eseguita con successo');
                needReboot := True;                   
              end
              else begin
                Alert('Installazione runtime Visual C++ 2008 SP1 fallita ['+IntToStr(ResultCode)+']');       
              end;
          end
        end;

//      MsgBox('sto per scaricare ['+setupDownloadUrl+']-->['+setupDownloadedPath+']', mbInformation, MB_OK);
      Log('avvio download da '+setupDownloadUrl+' --> '+setupDownloadedPath);

      logdir := installPath+'\log\';
{
      if ( DirExists( logdir ) = False ) then
      begin
        Log('La cartella '+logdir+' non esiste: il log sara'' salvato in '+WizardDirValue()+'\log\');
//        logdir := '{src}\';        logdir := installPath+'\log\';
      end;
 }

      if (appInstalledAsAdmin) then
      begin
        if (IsAdmin()) then
        begin
          installmodeString := ' /ALLUSERS ';
        end
        else
        begin
          installmodeString := ' /CURRENTUSER /FILESONLY=1';
        end
      end
      else
      begin
        if (IsAdmin()) then
        begin
          installmodeString := ' /CURRENTUSER ';
        end
        else
        begin
          installmodeString := ' /CURRENTUSER /FILESONLY=1';
        end
      end;

      if idpDownloadFile(setupDownloadUrl, setupDownloadedPath) then
      begin
          Log('Download effettuato, avvio setup '+setupDownloadedPath+' /SILENT /SP /SUPPRESSMSGBOXES /DIR="'+installPath+'" /LOG="'+logdir+setupToBeDownloaded+'.log"'+installmodeString);
          if Exec(setupDownloadedPath, '/SILENT /SP /SUPPRESSMSGBOXES /DIR="'+installPath+'" /LOG="'+logdir+setupToBeDownloaded+'.log"'+installmodeString, '', SW_SHOW, ewWaitUntilTerminated, ResultCode) then
          begin
            if ( ResultCode = 0 ) then
            begin
              Alert('Aggiornamento del software eseguito con successo [result: '+IntToStr(ResultCode)+']');
            end
            else begin
              Alert('Aggiornamento fallito ['+IntToStr(ResultCode)+']['+SysErrorMessage(ResultCode)+']');       
            end;                                 
          end
          else begin
            Alert('Aggiornamento fallito ['+IntToStr(ResultCode)+']['+SysErrorMessage(ResultCode)+']');       
          end;
      end
      else begin
        Log('idpDownloadFile fallito; provo ad usare un metodo alternativo (wget)');
  //"C:\prd\TVNews\bin\wget\wget.exe" --glob=off --restrict-file-names=nocontrol --connect-timeout=10 --read-timeout=350 --tries=1 --waitretry=1 --limit-rate 1500K --no-http-keep-alive -O "%FILEPATHTEMP%" --no-cache http://%C_VSR%/open_mp4.php?filename=%REMOTEPATH%   
  //"C:\software\utility\curl\curl-7.19.1\curl.exe" --globoff -o "{TEMPDIR}{FILETITLE}.mp4" --url "http://{C_MPR}/MPRConsole/open_mp4.php?uuid={UUID}"

        if Exec(expandconstant('{src}\wget.exe'), '--glob=off --restrict-file-names=nocontrol --connect-timeout=10 --read-timeout=350 --tries=1 --waitretry=1 --limit-rate 1500K --no-http-keep-alive -O "'+setupDownloadedPath+'" --no-cache '+setupDownloadUrl, '', SW_HIDE, ewWaitUntilTerminated, ResultCode) then
        begin
          Log('wget eseguito con successo');  
          if FileSize(setupDownloadedPath, Size) then
            begin
              Log('avvio setup '+setupDownloadedPath+' /SILENT /SP /SUPPRESSMSGBOXES /DIR="'+WizardDirValue()+'" /LOG="'+logdir+setupToBeDownloaded+'.log"'+installmodeString);
              if Exec(setupDownloadedPath, '/SILENT /SP /SUPPRESSMSGBOXES /DIR="'+WizardDirValue()+'" /LOG="'+logdir+setupToBeDownloaded+'.log"'+installmodeString, '', SW_SHOW, ewWaitUntilTerminated, ResultCode) then
              begin
                if ( ResultCode = 0 ) then
                begin
                  Alert('Aggiornamento del software eseguito con successo [result: '+IntToStr(ResultCode)+']');
                end
                else begin
                  Alert('Aggiornamento fallito ['+IntToStr(ResultCode)+']['+SysErrorMessage(ResultCode)+']');       
                end;                                 
              end
              else begin
                Alert('Aggiornamento fallito ['+IntToStr(ResultCode)+']['+SysErrorMessage(ResultCode)+']');       
              end;
            end
          else begin
            Alert('download fallito: Size: ' + IntToStr(Size) + ' B');      
          end                         
        end
        else begin
          Alert('wget fallito ['+IntToStr(ResultCode)+']');       
        end;
      end;
    end;


    if ( needReboot ) then
      begin
        //si mette un flag nella cartella di setup per far in modo che lo script riavvi la macchina
        Log('si richiede il reboot del sistema ');
        SaveStringToFile(expandconstant('{src}\force.reboot'), 'yes', False);
      end

end;



