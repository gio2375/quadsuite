// IEBrowser.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "IEBrowser.h"
#include "IEBrowserDlg.h"
#include "CmdLine.h"
#include "Util.h"
#include "stringutil.h"
#include <io.h>
#include <stdlib.h>
#include "versionno.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


void init_IEBROWSERPARAMS(IEBROWSERPARAMS &p){
	p.loadLocalConfig = false;
	p.bStandAlone = false;
	p.webAddress= "127.0.0.1";
	p.nWebPort=19017;
	p.url= "";
	p.postData= "";
	p.borderLess = false;
	p.fullscreen = false;
	p.width = 800;
	p.height = 600;
	p.pos_x = 0;
	p.pos_y = 0;
	p.refreshSecs = -1;//non fa il refresh della pagina
	p.logFile =  "";
	p.loglevel = LOG_LEVEL_INFO;
	p.screenshot="";
	p.screenshotFreq=1;
	p.debug = false;

	p.magnify_rows = 1;//immagine non zoomata
	p.magnify_cols = 1;
	p.magnify_row = 0;
	p.magnify_col = 0;
}


// CIEBrowserApp

BEGIN_MESSAGE_MAP(CIEBrowserApp, CWinAppEx)
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()


// CIEBrowserApp construction

CIEBrowserApp::CIEBrowserApp()
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}


// The one and only CIEBrowserApp object

CIEBrowserApp theApp;

//the params struct
IEBROWSERPARAMS g_params;

// CIEBrowserApp initialization

BOOL CIEBrowserApp::InitInstance()
{
	init_IEBROWSERPARAMS( g_params );

//////////////////////////////////////////////////////
//// gestione dei parametri
//////////////////////////////////////////////////////

	string cmdline = std::string(::GetCommandLine());
	CString cl = cmdline.c_str();
	
	if(cl.Find("-nohash") >= 0){
		CMDLINE_INIT(999);
	}else{
		CMDLINE_INIT(0);
	}
	int ret = CMDLINE_PARSE(cmdline.c_str());

	int num = CMDLINE_GET_NUM_PARAMS();
	string value;

	//legge la configurazione da file locale
	g_params.loadLocalConfig = CMDLINE_HAS_SWITCH("-localconfig");	
	//applicazione standalone (default: false)
	g_params.bStandAlone = CMDLINE_HAS_SWITCH("-sta");


	// posizione x della finestra (default: 0)
	g_params.pos_x = CMDLINE_GET_INT( "-x", "0");
	//posizione y della finestra (default: 0)
	g_params.pos_y = CMDLINE_GET_INT("-y", "0");
	//width  (default: 800)
	g_params.width = CMDLINE_GET_INT("-w", "800");
	//height (default: 600)
	g_params.height = CMDLINE_GET_INT("-h", "600");

	g_params.magnify_rows = CMDLINE_GET_INT("-rows", "1");
	if(g_params.magnify_rows < 1)
		g_params.magnify_rows = 1;
	g_params.magnify_cols = CMDLINE_GET_INT("-cols", "1");
	if(g_params.magnify_cols < 1)
		g_params.magnify_cols = 1;
	g_params.magnify_row = CMDLINE_GET_INT("-row", "0");
	if(g_params.magnify_row < 0)
		g_params.magnify_row = 0;
	if(g_params.magnify_row >= g_params.magnify_rows)
		g_params.magnify_row = g_params.magnify_rows -1;
	g_params.magnify_col = CMDLINE_GET_INT("-col", "0");
	if(g_params.magnify_col < 0)
		g_params.magnify_col = 0;
	if(g_params.magnify_col >= g_params.magnify_cols)
		g_params.magnify_col = g_params.magnify_cols -1;

	//finestra senza bordi (default: false)
	g_params.borderLess = CMDLINE_HAS_SWITCH("-b");
	//fullscreen (default: false)
	g_params.fullscreen = CMDLINE_HAS_SWITCH("-f");
	//topmost (default: false)
	g_params.topmost = (!CMDLINE_HAS_SWITCH("-notop"));

	//ip di ascolto (default: vuoto)
	//se vuoto va sul primo disponibile (pubblico, es. '100.43.3.78')
	//se si vuole che non sia pubblico deve essere 'localhost' o '127.0.0.1'
	CMDLINE_GET_STRING("-c", "", value);
	g_params.webAddress = value.c_str();
	//porta di ascolto (default: -1 non apre il server http)
	g_params.nWebPort = CMDLINE_GET_INT("-d", "-1");

	//url da mostrare (default: vuoto)
	CMDLINE_GET_STRING("-url", "", value);
	g_params.url = value.c_str();
	//dati di POST (default: vuoto)
	CMDLINE_GET_STRING("-post", "", value);
	g_params.postData = value.c_str();
	if(!g_params.postData.IsEmpty())
	{
		std::string postdata = std::string(g_params.postData);
		CUtil::url_decode(postdata);
		g_params.postData = postdata.c_str();
	}
	CUtil::Unescape( g_params.postData );

	//periodo di refresh della finestra (default: -1, nessuno)
	g_params.refreshSecs = CMDLINE_GET_INT("-refresh", "-1");
	//nome del file di screenshot (default: vuoto, non produce screenshot)
	CMDLINE_GET_STRING("-screenshot", "", value);
	g_params.screenshot = value.c_str();
	//frequenza di cattura degli screenshot in secondi  (default: 30)
	g_params.screenshotFreq = CMDLINE_GET_INT("-screenshotfreq", "30");

	//nome del file di log (default: vuoto, non apre il log)
	CMDLINE_GET_STRING("-l", "", value);
	g_params.logFile = value.c_str();
	//livello di log (default: LOG_LEVEL_INFO)
	g_params.loglevel = CMDLINE_GET_INT("-z", "6");

	//debug (default: false)
	g_params.debug = CMDLINE_HAS_SWITCH("-debug");
//		g_params.debug=true; //debug


/*
	// our cmd line parser object
	CCmdLine cmdLine;

	// parse the command line.
	if (cmdLine.SplitLine(__argc, __argv) > 0)
	{
		//legge la configurazione da file locale
		g_params.loadLocalConfig = cmdLine.HasSwitch("-localconfig");

		// posizione x della finestra (default: 0)
		g_params.pos_x = atoi(cmdLine.GetSafeArgument("-x", 0, "0"));
		//posizione y della finestra (default: 0)
		g_params.pos_y = atoi(cmdLine.GetSafeArgument("-y", 0, "0"));
		//width  (default: 800)
		g_params.width = atoi(cmdLine.GetSafeArgument("-w", 0, "800"));
		//height (default: 600)
		g_params.height = atoi(cmdLine.GetSafeArgument("-h", 0, "600"));


		g_params.magnify_rows = atoi(cmdLine.GetSafeArgument("-rows", 0, "1"));
		if(g_params.magnify_rows < 1)
			g_params.magnify_rows = 1;
		g_params.magnify_cols = atoi(cmdLine.GetSafeArgument("-cols", 0, "1"));
		if(g_params.magnify_cols < 1)
			g_params.magnify_cols = 1;
		g_params.magnify_row = atoi(cmdLine.GetSafeArgument("-row", 0, "0"));
		if(g_params.magnify_row < 0)
			g_params.magnify_row = 0;
		if(g_params.magnify_row >= g_params.magnify_rows)
			g_params.magnify_row = g_params.magnify_rows -1;
		g_params.magnify_col = atoi(cmdLine.GetSafeArgument("-col", 0, "0"));
		if(g_params.magnify_col < 0)
			g_params.magnify_col = 0;
		if(g_params.magnify_col >= g_params.magnify_cols)
			g_params.magnify_col = g_params.magnify_cols -1;

		//finestra senza bordi (default: false)
		g_params.borderLess = cmdLine.HasSwitch("-b");
		//fullscreen (default: false)
		g_params.fullscreen = cmdLine.HasSwitch("-f");
		//topmost (default: false)
		g_params.topmost = (!cmdLine.HasSwitch("-notop"));

		//ip di ascolto (default: vuoto)
		//se vuoto va sul primo disponibile (pubblico, es. '100.43.3.78')
		//se si vuole che non sia pubblico deve essere 'localhost' o '127.0.0.1'
		g_params.webAddress = cmdLine.GetSafeArgument("-c", 0, "");
		//porta di ascolto (default: -1 non apre il server http)
		g_params.nWebPort = atoi(cmdLine.GetSafeArgument("-d", 0, "-1"));

		//url da mostrare (default: vuoto)
		g_params.url = cmdLine.GetSafeArgument("-url", 0, "");
		//dati di POST (default: vuoto)
		g_params.postData = cmdLine.GetSafeArgument("-post", 0, "");
		if(!g_params.postData.IsEmpty())
		{
			std::string postdata = std::string(g_params.postData);
			CUtil::url_decode(postdata);
			g_params.postData = postdata.c_str();
		}
		CUtil::Unescape( g_params.postData );

		//periodo di refresh della finestra (default: -1, nessuno)
		g_params.refreshSecs = atoi(cmdLine.GetSafeArgument("-refresh", 0, "-1"));
		//nome del file di screenshot (default: vuoto, non produce screenshot)
		g_params.screenshot = cmdLine.GetSafeArgument("-screenshot", 0, "");
		//frequenza di cattura degli screenshot in secondi  (default: 30)
		g_params.screenshotFreq = atoi(cmdLine.GetSafeArgument("-screenshotfreq", 0, "30"));

		//nome del file di log (default: vuoto, non apre il log)
		g_params.logFile = cmdLine.GetSafeArgument("-l", 0, "");
		//livello di log (default: LOG_LEVEL_INFO)
		g_params.loglevel = atoi(cmdLine.GetSafeArgument("-z", 0, "6"));

		//debug (default: false)
		g_params.debug = cmdLine.HasSwitch("-debug");
//		g_params.debug=true; //debug

	}
*/


	// InitCommonControls() is required on Windows XP if an application
	// manifest specifies use of ComCtl32.dll version 6 or later to enable
	// visual styles.  Otherwise, any window creation will fail.
//	InitCommonControls();

	CWinAppEx::InitInstance();

	if (!AfxSocketInit())
	{
		AfxMessageBox(IDP_SOCKETS_INIT_FAILED);
		return FALSE;
	}

	AfxEnableControlContainer();

	// Standard initialization
	// If you are not using these features and wish to reduce the size
	// of your final executable, you should remove from the following
	// the specific initialization routines you do not need
	// Change the registry key under which our settings are stored
	// TODO: You should modify this string to be something appropriate
	// such as the name of your company or organization
	SetRegistryKey(_T("Local AppWizard-Generated Applications"));



//	HRESULT hr = CoInitializeEx(NULL,COINIT_MULTITHREADED);
	HRESULT hr = CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
 	if (FAILED(hr))
	{
		_com_error e(hr);
		CString e_msg;
		e_msg.Format( "CoInitializeEx failed: %s (%ld)", e.ErrorMessage(), hr);
		AfxMessageBox(e_msg);
		return FALSE;
	}	

	if(g_params.loadLocalConfig)
		LoadConfig();

	if(g_params.logFile!="")
	{
		std::vector<const char*> logargs;  
		logargs.push_back("--rotating_log=1");
		logargs.push_back("--appname=iebrowser");
		std::string opt1 = CStringUtil::string_format("--filename=%s", g_params.logFile);
		logargs.push_back(opt1.c_str());
		std::string opt2 = CStringUtil::string_format("--loglevel=%d", g_params.loglevel);
		logargs.push_back(opt2.c_str());
		std::string opt3 = CStringUtil::string_format("--add_debug_trace=%d", g_params.debug);
		logargs.push_back(opt3.c_str());
		std::string opt4 = CStringUtil::string_format("--max_file_size=%d", MAX_FILE_SIZE);
		logargs.push_back(opt4.c_str());
		std::string opt5 = CStringUtil::string_format("--max_num_files=%d", MAX_NUM_FILES);
		logargs.push_back(opt5.c_str());
		LOG_INIT(logargs.size(), &logargs[0])

//		INIT_ROTATING_LOG(g_params.logFile, "iebrowser", NULL, g_params.loglevel, g_params.debug, MAX_FILE_SIZE, MAX_NUM_FILES);
//		InitLogger(g_params.logFile, "iebrowser", g_params.loglevel, g_params.debug);
	}

	LOG_NOTICE( "**********************************************" );
	CString p;
	p.Format("%s", STRFILEVER);
	p.Replace(", ", ".");    
	LOG_NOTICE( "start IEBrowser ver. %s", p );
	LOG_NOTICE( "The compilation date and time of the current application is: %s  %s", __DATE__, __TIME__);


	LOG_INFO("-localconfig=%d", g_params.loadLocalConfig);
	LOG_INFO("-url=%s", g_params.url);
	LOG_DEBUG("-post=%s", g_params.postData);
	LOG_INFO("-post=%sPRESENT", (g_params.postData.IsEmpty())?"NOT ":"");
	LOG_INFO("-refresh=%d", g_params.refreshSecs);
	LOG_INFO("-adr=%s", g_params.webAddress);
	LOG_INFO("-port=%d", g_params.nWebPort);
	LOG_INFO("-b=%d", g_params.borderLess);
	LOG_INFO("-f=%d", g_params.fullscreen);
	LOG_INFO("-x=%d", g_params.pos_x);
	LOG_INFO("-y=%d", g_params.pos_y);
	LOG_INFO("-w=%d", g_params.width);
	LOG_INFO("-h=%d", g_params.height);
	LOG_INFO( "-rows=%d", g_params.magnify_rows);
	LOG_INFO( "-cols=%d", g_params.magnify_cols);
	LOG_INFO( "-row=%d", g_params.magnify_row);
	LOG_INFO( "-col=%d", g_params.magnify_col);
	LOG_INFO("-l=%s", g_params.logFile);
	LOG_INFO("-z=%d", g_params.loglevel);
	LOG_INFO("-screenshot=%s", g_params.screenshot);
	LOG_INFO("-screenshotfreq=%d", g_params.screenshotFreq);
	LOG_INFO("-debug=%d", g_params.debug);


	CIEBrowserDlg dlg;
	m_pMainWnd = &dlg;
	INT_PTR nResponse = dlg.DoModal();
	if (nResponse == IDOK)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with OK
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with Cancel
	}

	// Since the dialog has been closed, return FALSE so that we exit the
	//  application, rather than start the application's message pump.
	return FALSE;
}

int CIEBrowserApp::ExitInstance()
{
	// TODO: Add your specialized code here and/or call the base class
//	StopLogger();
	LOG_STOP();

	return CWinApp::ExitInstance();
}

HRESULT CIEBrowserApp::LoadConfig()
{
	char currentDirectory[MAX_PATH];
	memset(currentDirectory, 0x00, sizeof(currentDirectory));
	GetCurrentDirectory(MAX_PATH,currentDirectory);
	
	char* dir;
	dir =new char[1000];
	GetModuleFileName(NULL,dir,1000);
	CString ExePath;

	ExePath=dir;
	int ind=ExePath.ReverseFind('\\');
	ExePath=ExePath.Left(ind);
	delete dir;
	dir=NULL;

	CString ConfigFile=ExePath +"\\IEBrowser.cfg";


    if( _access( LPCSTR(ConfigFile), 0 ) == 0 )
	{
		CFile f;
		char buf[512];
		if( !f.Open( LPCTSTR(ConfigFile),  CFile::modeRead ) ) 
		{
			return E_FAIL;
		}

		CArchive ar( &f, CArchive::load, 512, buf );
		CString stringa, nome;
		int i;

		while(ar.ReadString(stringa))
		{
			//Cerco un commento all'inizio della stringa
			i = stringa.FindOneOf("@/\\");
			if(i==0)
				continue;

			i = stringa.Find("=");
			if(i<=0)
				continue;
			nome = stringa.Left(i);
			stringa = stringa.Right(stringa.GetLength()-i-1);

			if(nome=="address")
			{
				//ip di ascolto (default: vuoto)
				//se vuoto va sul primo disponibile (pubblico, es. '100.43.3.78')
				//se si vuole che non sia pubblico deve essere 'localhost' o '127.0.0.1'
				g_params.webAddress = stringa;
			}
			else if(nome=="port")
			{
				//porta di ascolto (default: -1)
				try{g_params.nWebPort = atoi(stringa);}catch(...){g_params.nWebPort = -1;};
			}
			if(nome=="borderless")
			{
				//finestra senza bordi (default: false)
				g_params.borderLess = ((stringa=="1")||(stringa.CompareNoCase("true"))||(stringa.CompareNoCase("y")));
			}
			if(nome=="fullscreen")
			{
				//fullscreen (default: false)
				g_params.fullscreen = ((stringa=="1")||(stringa.CompareNoCase("true"))||(stringa.CompareNoCase("y")));
			}
			else if(nome=="width")
			{
				//width  (default: 800)
				try{g_params.width = atoi(stringa);}catch(...){g_params.width = 800;};
			}
			else if(nome=="height")
			{
				//height (default: 600)
				try{g_params.height = atoi(stringa);}catch(...){g_params.height = 600;};
			}
			else if(nome=="x")
			{
				// posizione x della finestra (default: 0)
				try{g_params.pos_x = atoi(stringa);}catch(...){g_params.pos_x = 0;};
			}
			else if(nome=="y")
			{
				//posizione y della finestra (default: 0)
				try{g_params.pos_y = atoi(stringa);}catch(...){g_params.pos_y = 0;};
			}
			else if(nome=="logfile")
			{
				//nome del file di log (default: vuoto, nessun log)
				g_params.logFile = stringa;
			}
			else if(nome=="loglevel")
			{
				//livello di log (default: LOG_LEVEL_INFO)
				try{g_params.loglevel = atoi(stringa);}catch(...){g_params.loglevel = LOG_LEVEL_INFO;};
			}

			else if(nome=="screenshot")
			{
				//nome del file di screenshot (default: vuoto, non produce screenshot)
				g_params.screenshot = stringa;
			}
			else if(nome=="screenshotfreq")
			{
				//frequenza di cattura degli screenshot in secondi  (default: 30)
				try{g_params.screenshotFreq = atoi(stringa);}catch(...){g_params.screenshotFreq = 30;};
			}
			if(nome=="debug")
			{
				//avvia in modalita' debug (default: false)
				g_params.debug = ((stringa=="1")||(stringa.CompareNoCase("true"))||(stringa.CompareNoCase("y")));
			}
		}
		try
		{
			ar.Close();
		}catch(...){}

		try
		{
			f.Close();
		}
		catch(...){}
	}
	SetCurrentDirectory(currentDirectory);  
	return S_OK;
}
