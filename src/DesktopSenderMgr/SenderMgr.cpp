
// SenderMgr.cpp : definisce i comportamenti delle classi per l'applicazione.
//

#include "stdafx.h"
#include "SenderMgr.h"
#include "SenderMgrDlg.h"
#include "CmdLine.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CSenderMgrApp

BEGIN_MESSAGE_MAP(CSenderMgrApp, CWinAppEx)
	ON_COMMAND(ID_HELP, &CWinApp::OnHelp)
END_MESSAGE_MAP()



BOOL CtrlHandler( DWORD fdwCtrlType ) 
{ 
	switch( fdwCtrlType ) 
	{ 
		// Handle the CTRL-C signal. 
		case CTRL_C_EVENT: 
			LOG_NOTICE( "Ctrl-C event" );
			return( TRUE );

		// CTRL-CLOSE: confirm that the user wants to exit. 
		case CTRL_CLOSE_EVENT: 
			LOG_NOTICE( "Ctrl-Close event" );
			return( TRUE ); 

		// Pass other signals to the next handler. 
		case CTRL_BREAK_EVENT: 
			LOG_NOTICE( "Ctrl-Break event" );
			return FALSE; 

		case CTRL_LOGOFF_EVENT: 
			LOG_NOTICE( "Ctrl-Logoff event" );
			return FALSE; 

		case CTRL_SHUTDOWN_EVENT: 
			LOG_NOTICE( "Ctrl-Shutdown event" );
			return FALSE; 

		default: 
			return FALSE; 
	} 
} 



// costruzione di CSenderMgrApp

CSenderMgrApp::CSenderMgrApp()
{
	// TODO: inserire qui il codice di costruzione.
	// Inserire l'inizializzazione significativa in InitInstance.
}


// L'unico e solo oggetto CSenderMgrApp

CSenderMgrApp theApp;


// Inizializzazione di CSenderMgrApp

BOOL CSenderMgrApp::InitInstance()
{
	// InitCommonControlsEx() è necessario in Windows XP se nel manifesto
	// di un'applicazione è specificato l'utilizzo di ComCtl32.dll versione 6 o successiva per attivare
	// gli stili visuali. In caso contrario, non sarà possibile creare finestre.
	INITCOMMONCONTROLSEX InitCtrls;
	InitCtrls.dwSize = sizeof(InitCtrls);
	// Effettuare questa impostazione in modo da includere tutte le classi di controlli comuni da utilizzare
	// nell'applicazione.
	InitCtrls.dwICC = ICC_WIN95_CLASSES;
	InitCommonControlsEx(&InitCtrls);

	CWinAppEx::InitInstance();

	AfxEnableControlContainer();

	CCommandLineInfo cmdInfo;
	ParseCommandLine(cmdInfo);

	//register the control handler
//	SetConsoleCtrlHandler( (PHANDLER_ROUTINE) CtrlHandler, TRUE );

	// Register the application for restart.
    //
//    HRESULT hr = RegisterApplicationRestart (L"/restarted", 0);
    HRESULT hr = RegisterApplicationRestart (L"/restarted", RESTART_NO_CRASH | RESTART_NO_HANG);
	

    if (FAILED (hr)) {
        wprintf (L"RegisterApplicationRestart failed with 0x%08X\n", hr);
	}


	// Inizializzazione standard
	// Se non si utilizzano queste funzionalità e si desidera ridurre la dimensione
	// dell'eseguibile finale, è necessario rimuovere dal seguente codice
	// le specifiche routine di inizializzazione che non sono necessarie.
	// Modificare la chiave del Registro di sistema in cui sono memorizzate le impostazioni
	// TODO: è necessario modificare questa stringa in modo appropriato,
	// inserendo ad esempio il nome della società o dell'organizzazione.
	SetRegistryKey(_T("Crisma Security"));

	m_LanguageSupport.GetAvailableLanguages();
	m_LanguageSupport.LoadBestLanguage(); // <-- Add this line (after the call to SetRegistryKey)


#ifdef DEMO_VERSION
	char s_month[5];
	int month, day, year;
	static const char month_names[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
	CString data = __DATE__;

	sscanf(data, "%s %d %d", s_month, &day, &year);

	month = (strstr(month_names, s_month)-month_names)/3;
	time_t now = time(NULL);

	std::tm tm_comp;
	tm_comp.tm_year = year-1900;
	tm_comp.tm_mon = month;
	tm_comp.tm_mday = day;
	tm_comp.tm_hour = 23;
	tm_comp.tm_min = 59;
	tm_comp.tm_sec = 59;
	tm_comp.tm_isdst = -1;
	time_t comp_time = mktime(&tm_comp);
	if ((now - comp_time) >= DEMO_VERSION_DIFF_TIME){
//		Beep(1000, 500);
		return 0;
	}
#endif


	char* dir;
	dir =new char[1000];
	GetModuleFileName(NULL, dir, 1000);
	CString ExePath;
	std::string ConfigFile;

	// our cmd line parser object
	CCmdLine cmdLine;

	// parse the command line.
	if (cmdLine.SplitLine(__argc, __argv) > 0)
	{
		ConfigFile = std::string(cmdLine.GetSafeArgument("-conf", 0, ""));
	}
	char error[1024] = "";
	if(!ConfigFile.empty()){
		if ( !g_config.LoadConfig(ConfigFile, error) ) {
			ConfigFile = std::string("");
		}
	}
	if(ConfigFile.empty()){
		ExePath=dir;
		int ind=ExePath.ReverseFind('\\');
		ExePath=ExePath.Left(ind);
		ConfigFile =ExePath + "\\" + CONFIG_FILENAME;
		CString msg;
		if ( !g_config.LoadConfig(ConfigFile, error) ) {
			delete dir;
			dir=NULL;
			msg.Format("Impossibile inizializzare il sistema (%s)", error); 
			AfxMessageBox(msg);
			return EXIT_NO_LOAD_CONFIG;
		}
	}
	delete dir;
	dir=NULL;



	CSenderMgrDlg dlg;
	m_pMainWnd = &dlg;
	INT_PTR nResponse = dlg.DoModal();
	if (nResponse == IDOK)
	{
		// TODO: inserire qui il codice per gestire la chiusura della finestra di dialogo 
		//  tramite il pulsante OK.
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: inserire qui il codice per gestire la chiusura della finestra di dialogo 
		//  tramite il pulsante Annulla.
	}

	// Poiché la finestra di dialogo è stata chiusa, restituisce FALSE in modo che l'applicazione
	//  venga terminata, anziché avviare il message pump dell'applicazione.
	return FALSE;
}


