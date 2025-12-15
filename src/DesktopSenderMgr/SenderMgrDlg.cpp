
// SenderMgrDlg.cpp : file di implementazione
//

#include "stdafx.h"
#include "SenderMgr.h"
#include "SenderMgrDlg.h"
#include ".\senderconfig.h"
extern CSenderConfig g_config;
#include "sender_manager_utils.h"
#include "ScreenCapture.h"
#include "stringutil.h"
#include "VersionNo.h"
#include "MessageBoxDialog.h"

#include "regutil.h"

#pragma comment(lib, "strmiids")

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


BOOL CALLBACK findWindowBySubstr(HWND hwnd, LPARAM substring)
{
	const DWORD TITLE_SIZE = 1024;
	TCHAR windowTitle[TITLE_SIZE];

	if (GetWindowText(hwnd, windowTitle, TITLE_SIZE))
	{
		//_tprintf(TEXT("%s\n"), windowTitle);
		// Uncomment to print all windows being enumerated
		LOG_TRACE( "FindWindowBySubstr [%s]", windowTitle);
		if (_tcsstr(windowTitle, LPCTSTR(substring)) != NULL)
		{
			LOG_TRACE( "FindWindowBySubstr [%s] handle TROVATO!!  [0x00%X]", windowTitle, hwnd);
			// We found the window! Stop enumerating.
			return false;
		}
	}
	return true; // Need to continue enumerating windows
}

#ifdef _WIN32
static int pthread_mutex_init(pthread_mutex_t *mutex, void *unused) {
  unused = NULL;
  *mutex = CreateMutex(NULL, FALSE, NULL);
  return *mutex == NULL ? -1 : 0;
}

static int pthread_mutex_destroy(pthread_mutex_t *mutex) {
  return CloseHandle(*mutex) == 0 ? -1 : 0;
}

static int pthread_mutex_lock(pthread_mutex_t *mutex) {
  return WaitForSingleObject(*mutex, INFINITE) == WAIT_OBJECT_0? 0 : -1;
}

static int pthread_mutex_unlock(pthread_mutex_t *mutex) {
  return ReleaseMutex(*mutex) == 0 ? -1 : 0;
}
#endif

std::string ip_to_string(long ip)
{
	try{
		char str[20];
		sprintf(str, "%hu.%hu.%hu.%hu", (ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
		return std::string(str);
	}catch(...){return std::string("");}
}
static void die(const char *fmt, ...) {
  va_list ap;
  char msg[200];

  va_start(ap, fmt);
  _vsnprintf(msg, sizeof(msg), fmt, ap);
  va_end(ap);

#if defined(_WIN32)
  MessageBox(NULL, msg, "Error", MB_OK);
#else
  fprintf(stderr, "%s\n", msg);
#endif

  exit(EXIT_FAILURE);
}

static char *sdup(const char *str) {
  char *p;
  if ((p = (char *) malloc(strlen(str) + 1)) != NULL) {
    strcpy(p, str);
  }
  return p;
}

std::string findHostFromRequest(const struct mg_request_info *request_info)
{
	CString name, value, host;
	for (int i = 0; i < request_info->num_headers; i++) {
		name = request_info->http_headers[i].name;
		value = request_info->http_headers[i].value;
		if(name.CompareNoCase("Host") == 0)
		{
			//bisogna tirar via la porta, se c'e'
			int j=value.Find(':');
			host = (j<0) ? value : value.Left(j);
			if((host.CompareNoCase("localhost")==0)||(host.CompareNoCase("127.0.0.1")==0))
			{
				LOG_TRACE( "findHostFromRequest %s; skip..", host);
				return std::string("");
			}
			return std::string(host);
		}
	}

	return std::string("");
}

static void * web_manager_callback( enum mg_event event, struct mg_connection *conn )
{
	struct mg_request_info *request_info = mg_get_request_info(conn);//Mongoose ver. 3.7
	std::string method(request_info->request_method);
    if( event == MG_NEW_REQUEST )
    {
//		LOG_TRACE( "web_manager_callback - %s - %s - %s", request_info->request_method, request_info->uri, ((request_info->query_string!=NULL) ? request_info->query_string : ""));

		if(g_config.m_sSenderAddress.empty())
		{
			std::string host = findHostFromRequest(request_info);
			if(strcmp( host.c_str(), "" ))
			{
				g_config.m_sSenderAddress = host;
				LOG_WARNING( "[web_manager_callback] impostato l'ip di ascolto del server: %s", g_config.m_sSenderAddress.c_str());
			}
		}
		if(request_info->user_data != NULL)
		{
			try
			{
				CSenderMgrDlg *pDlg = static_cast < CSenderMgrDlg * >(request_info->user_data);
				return pDlg->web_handle_call(conn, request_info);
				return "ok"; // We're done, tell mongoose
			}catch(...){}
		}
    }
    return 0; // Let mongoose do its default handling
}

// finestra di dialogo CAboutDlg utilizzata per visualizzare le informazioni sull'applicazione.

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// Dati della finestra di dialogo
	enum { IDD = IDD_ABOUTBOX };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // supporto DDX/DDV

// Implementazione
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()


// finestra di dialogo CSenderMgrDlg

IMPLEMENT_DYNCREATE(CSenderMgrDlg, CDHtmlDialog)


BEGIN_DHTML_EVENT_MAP(CSenderMgrDlg)
	DHTML_EVENT_ONCLICK(_T("ButtonOK"), OnButtonOK)
	DHTML_EVENT_ONCLICK(_T("ButtonSettings"), OnButtonSettings)
	DHTML_EVENT_ONCLICK(_T("ButtonGrabberSettings"), OnButtonGrabberSettings)
	DHTML_EVENT_ONCLICK(_T("ButtonStart"), OnButtonStart)
	DHTML_EVENT_ONCLICK(_T("ButtonStop"), OnButtonStop)
	DHTML_EVENT_ONCLICK(_T("ButtonStop1"), OnButtonStop)
	DHTML_EVENT_ONCLICK(_T("ButtonMain"), OnButtonMain)
	DHTML_EVENT_ONCLICK(_T("ButtonLicense"), OnButtonLicense)
	DHTML_EVENT_ONCLICK(_T("ButtonAnywall"), OnButtonAnywall)
	DHTML_EVENT_ONCLICK(_T("ButtonAdvanced"), OnButtonAdvancedSettings)
	DHTML_EVENT_ONCLICK(_T("ButtonCodec"), OnButtonCodecSettings)
	DHTML_EVENT_ONCLICK(_T("ButtonManual"), OnButtonManualSettings)
END_DHTML_EVENT_MAP()

BEGIN_DISPATCH_MAP(CSenderMgrDlg, CDHtmlDialog)
  DISP_FUNCTION(CSenderMgrDlg, "inviaNotificaAnywall", InviaNotificaAnywall, VT_EMPTY, VTS_NONE)
  DISP_FUNCTION(CSenderMgrDlg, "cercaAggiornamenti", CercaAggiornamenti, VT_EMPTY, VTS_NONE)
  DISP_FUNCTION(CSenderMgrDlg, "salvaConfigurazioneAnywallStreaming", SalvaConfigurazioneAnywallStreaming, VT_EMPTY, VTS_BSTR VTS_BSTR VTS_BSTR)
  DISP_FUNCTION(CSenderMgrDlg, "salvaConfigurazioneAnywallNotify", SalvaConfigurazioneAnywallNotify, VT_EMPTY, VTS_BSTR)
  DISP_FUNCTION(CSenderMgrDlg, "salvaConfigurazioneSoftwareUpdate", SalvaConfigurazioneSoftwareUpdate, VT_EMPTY, VTS_BSTR)
  DISP_FUNCTION(CSenderMgrDlg, "salvaLicenza", SalvaLicenza, VT_EMPTY, VTS_BSTR)
  DISP_FUNCTION(CSenderMgrDlg, "salvaImpostazioniManuali", SalvaImpostazioniManuali, VT_EMPTY, VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR)
  DISP_FUNCTION(CSenderMgrDlg, "salvaProfiloCodec", SalvaProfiloCodec, VT_EMPTY, VTS_BSTR)
  DISP_FUNCTION(CSenderMgrDlg, "salvaImpostazioniCodec", SalvaImpostazioniCodec, VT_EMPTY, VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR)
  DISP_FUNCTION(CSenderMgrDlg, "salvaImpostazioniGrabber", SalvaImpostazioniGrabber, VT_EMPTY, VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR)
  DISP_FUNCTION(CSenderMgrDlg, "cambiaLingua", CambiaLingua, VT_EMPTY, VTS_BSTR)
  DISP_FUNCTION(CSenderMgrDlg, "startWindowSearch", StartWindowSearch, VT_EMPTY, VTS_NONE)
  DISP_FUNCTION(CSenderMgrDlg, "log", PrintLog, VT_EMPTY, VTS_BSTR)
  DISP_FUNCTION(CSenderMgrDlg, "sendToVideowall", SendToVideowall_old, VT_EMPTY, VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR VTS_BSTR )
END_DISPATCH_MAP()

BEGIN_EVENTSINK_MAP(CSenderMgrDlg, CDHtmlDialog)
	ON_EVENT(CSenderMgrDlg, AFX_IDC_BROWSER, 250 /* BeforeNavigate2 */, Hack_OnBeforeNavigate2, VTS_DISPATCH VTS_PVARIANT VTS_PVARIANT VTS_PVARIANT VTS_PVARIANT VTS_PVARIANT VTS_PBOOL)
END_EVENTSINK_MAP() 


CSenderMgrDlg::CSenderMgrDlg(CWnd* pParent /*=NULL*/)
	: CDHtmlDialog(CSenderMgrDlg::IDD, CSenderMgrDlg::IDH, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);

	EnableAutomation();
	m_pphtmlDoc=NULL;
}

void CSenderMgrDlg::OnFinalRelease()
{
	// Quando viene rilasciato l'ultimo riferimento a un  oggetto di automazione,
	// viene chiamato OnFinalRelease. La classe base eliminerà
	// automaticamente l'oggetto. Eseguire le operazioni di pulitura necessarie per
	// l'oggetto prima di chiamare la classe base.
	LOG_DEBUG("CSenderMgrDlg::OnFinalRelease entry");

	CDHtmlDialog::OnFinalRelease();
	LOG_DEBUG("CSenderMgrDlg::OnFinalRelease exit");
}

void CSenderMgrDlg::DoDataExchange(CDataExchange* pDX)
{
	CDHtmlDialog::DoDataExchange(pDX);
//	DDX_DHtml_ElementValue( pDX, _T("status"), m_status );
//	DDX_DHtml_Img_Src( pDX, _T("img_status"), m_statusImgSrc );
//	DDX_DHtml_Img_Src( pDX, _T("img_onoff"), m_onoffImgSrc );
	
}

BEGIN_MESSAGE_MAP(CSenderMgrDlg, CDHtmlDialog)
	ON_WM_SYSCOMMAND()
	//}}AFX_MSG_MAP
	ON_WM_DESTROY()
	ON_MESSAGE(WM_EXIT_APP, OnMsgExitApp)
	ON_MESSAGE(WM_RESTART_APP, OnMsgRestartApp)
	ON_MESSAGE(WM_STOP_SENDER, OnMsgStopSender)
	ON_WM_TIMER()
	ON_WM_CLOSE()
END_MESSAGE_MAP()

#define OP OP2(STRINTERNALNAME)
#define OP2(x) OP3(x)
#define OP3(a) #a

void CSenderMgrDlg::Hack_OnBeforeNavigate2(LPDISPATCH pDisp, VARIANT FAR* URL, VARIANT FAR* Flags, VARIANT FAR* TargetFrameName, VARIANT FAR* PostData, VARIANT FAR* Headers, BOOL FAR* Cancel)
{
	CString str(V_BSTR(URL));
	OnBeforeNavigate(pDisp, str);
	CString toFind;
/*	
	toFind.Format("%s.exe/106", OP);
//	toFind.Format(".exe/106");
	if((!m_bFirstPage)&&(str.Find(toFind) >= 0 )){
		LOG_DEBUG("Hack_OnBeforeNavigate2 cancelled: %s", str);
		*Cancel = TRUE; // cancel when needed
		return;
	}
*/
	LOG_DEBUG("Hack_OnBeforeNavigate2: %s", str);
} 


// gestori di messaggi di CSenderMgrDlg

BOOL CSenderMgrDlg::OnInitDialog()
{
	CDHtmlDialog::OnInitDialog();

	//si ammazzano gli fffmpeg
	KillApplication(std::string(EXE_FFMPEG));

	FindDshowDeviceInfo();

	g_config.FindMonitorInfo();

	LPDISPATCH pDisp = GetIDispatch(FALSE);
	SetExternalDispatch(pDisp);

	//Disable JavaScript errors
	if(m_pBrowserApp != NULL)
		m_pBrowserApp->put_Silent(VARIANT_TRUE);

	// Aggiungere la voce di menu "Informazioni su..." al menu di sistema.

	// IDM_ABOUTBOX deve trovarsi tra i comandi di sistema.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}

		//disable the X
//		pSysMenu->EnableMenuItem (SC_CLOSE, MF_BYCOMMAND|MF_DISABLED);
	}


	// Impostare l'icona per questa finestra di dialogo. Il framework non esegue questa operazione automaticamente
	//  se la finestra principale dell'applicazione non è una finestra di dialogo.
	SetIcon(m_hIcon, TRUE);			// Impostare icona grande.
	SetIcon(m_hIcon, FALSE);		// Impostare icona piccola.

	// TODO: aggiungere qui inizializzazione aggiuntiva.
	m_web_ctx = NULL;
	m_bNeedStop = false;
	m_pScreenCapture = NULL;
	m_timeStart = 0;
	CURL_start();
	(void) pthread_mutex_init(&m_mutex, NULL);

	prepare_dirs(g_config.m_sHomeDir.c_str());

	if (g_config.m_nMaxMalfunctions <=0){
		LOG_WARNING( "maxMalfunctions non accettabile %d. Forzo al valore a 6", g_config.m_nMaxMalfunctions);
		g_config.m_nMaxMalfunctions = 6; 
	}

	if(g_config.m_sScreenCaptureSdp.empty()){
		// Get the local hostname
		char szHostName[255];
		gethostname(szHostName, 255);
		g_config.m_sScreenCaptureSdp = std::string("sender_") + std::string(szHostName) + std::string(".sdp");
	}

	m_web_ctx = web_InitContext();
	if(m_web_ctx)
	{
		if ( g_config.m_sSenderAddress.compare( std::string ( "" ) ) == 0 )
		{
			std::string listen_address = FindWebAddress();
			LOG_NOTICE( "Indirizzo principale di ascolto del web server = %s", listen_address.c_str());
//			g_config.SetWebAddress( listen_address );
			g_config.m_sSenderAddress = listen_address;
			g_config.SetString(CFG_MY_ADDRESS, listen_address.c_str(), false);
		}

		LOG_INFO( "Server web avviato su %s:%d", g_config.m_sSenderAddress.c_str(), g_config.m_nWebPort);
	}else{
		LOG_ERROR( "Avvio server web FALLITO");
		AfxMessageBox( "Avvio server web FALLITO");
		return FALSE;
	}

	if(SetTimer(ID_TIMER_CHECK_STATUS, 3 * 1000, NULL) == 0)
		LOG_ERROR("SetTimer ID_TIMER_CHECK_STATUS failed");

#ifdef PBLICENSE_LIB
	//si controlla la licenza ogni CONTROL_LICENSE_MINUTES minuti
	if(SetTimer(ID_TIMER_CONTROL_LICENSE, CONTROL_LICENSE_MINUTES * 60 * 1000, NULL) == 0)
		LOG_ERROR("SetTimer (%d) ID_TIMER_CONTROL_LICENSE failed", CONTROL_LICENSE_MINUTES);
#endif

	if(g_config.m_bScreenCaptureActive){
		if(StartScreenCaptureProcess()){
		}
	}

	m_iCurrentPage = 0;


//	const TCHAR substring[] = TEXT("Posta in arrivo - Mozilla Thunderbird");
//	EnumWindows(findWindowBySubstr, (LPARAM)substring);

	return TRUE;  // restituisce TRUE a meno che non venga impostato lo stato attivo su un controllo.
}
void CSenderMgrDlg::OnDocumentComplete(LPDISPATCH pDisp, LPCTSTR szUrl)
{
	CDHtmlDialog::OnDocumentComplete(pDisp, szUrl);

	// TODO: aggiungere qui il codice specifico e/o chiamare la classe base
	CString currentUrl;
	GetCurrentUrl( currentUrl );
//	LOG_INFO("OnDocumentComplete: %s - %s", currentUrl, szUrl);
	if(m_pphtmlDoc == NULL)
	{
		HRESULT hr = S_OK;
		hr = GetDHtmlDocument(&m_pphtmlDoc);
		if(FAILED(hr))
		{
			m_pphtmlDoc=NULL;
			LOG_ERROR("Failed to get HTML document COM object");
			return;
		}
	}
	if(m_pphtmlDoc == NULL)
		return;

	CComQIPtr<IHTMLElement> e;

	//pannello avvio
	HRESULT hr = GetElement(_T("CSenderMgrDlg"), &e);
	if (SUCCEEDED(hr)){
		LOG_DEBUG("pagina principale");
		m_iCurrentPage = MAIN_PAGE;
		WINDOWPLACEMENT wp;
		GetWindowPlacement(&wp);
		wp.rcNormalPosition.right = wp.rcNormalPosition.left + MAIN_W;
		wp.rcNormalPosition.bottom = wp.rcNormalPosition.top + MAIN_H;
		SetWindowPlacement(&wp);

		CStringArray paramArray;

		if(g_config.m_bScreenCaptureActive){
			if((m_pScreenCapture)&&(m_pScreenCapture->GetStatus() == "active")){
				paramArray.Add("active");
			}else{
				paramArray.Add("malfunction");
			}
		}else{
			paramArray.Add("inactive");
		}

		if((g_config.m_sScreenCaptureDestAddress.empty())||(g_config.m_sCurrentTemplateName.empty()))
			paramArray.Add("0");
		else
			paramArray.Add("1");
		if(g_config.m_iLicenseStatus != LICENSE_STATUS_VALID)
			paramArray.Add(g_config.m_sLicenseStatusMsg.c_str());
		else
			paramArray.Add("");
		CallJScript("init", paramArray);
		return;
	}
	
	//pannello settings
	hr = GetElement(_T("SettingsDialog"), &e);
	if (SUCCEEDED(hr)){
		LOG_DEBUG("pagina SettingsDialog");
		m_iCurrentPage = SETTINGS_PAGE;
		WINDOWPLACEMENT wp;
		GetWindowPlacement(&wp);
		wp.rcNormalPosition.right = wp.rcNormalPosition.left + SETTINGS_W;
		wp.rcNormalPosition.bottom = wp.rcNormalPosition.top + SETTINGS_H;
		SetWindowPlacement(&wp);
		CLangMap* pLangmap;
		pLangmap = theApp.m_LanguageSupport.GetLanguageMap();
		DWORD currentLang = theApp.m_LanguageSupport.GetCurrentLanguage();

		CString str;
		str = "<fieldset style='margin:2px 2px 2px 2px;width:100%'>";
		CString str1;
		str1.Format( "<legend>%s</legend>", CString(MAKEINTRESOURCE(IDS_LANGUAGE)));
		str += str1;

		if(pLangmap){
			for(int i=0; i<pLangmap->GetSize();  i++)
			{
				str += "<fieldset style='width:19%'>";
				str1.Format( "<a class=\"%s\" href=\"#\" onclick=\"selectLanguage('%d')\">", (pLangmap->GetKeyAt(i)==currentLang?"button_selected":"button_not_selected"), pLangmap->GetKeyAt(i));
				str += str1;
				str += "<table width='100%' cellpadding='0' cellspacing='0' border='0'>";
				str += "<tr>";
				LOG_DEBUG("Language [%d]: [langId %x] %s [current langId %x]", i, pLangmap->GetKeyAt(i), pLangmap->GetValueAt(i), currentLang);
				str1.Format( "<td align='center' valign='bottom'>%s</td>", pLangmap->GetValueAt(i));
				str += str1;
//				LOG_DEBUG("Language [%d]: [item %d][langId %x]  %s", i, pLangmap->GetKeyAt(i), pLangmap->GetKeyAt(i), pLangmap->GetValueAt(i));
				str += "</tr>";
				str += "<tr>";
//				str1.Format( "<td align='center' valign='top'><img src=\"http://%s:%d/img/%x.png\" onclick=\"selectLanguage('%d')\" alt=\"%s\"  style=\"cursor:pointer\" width=\"48px\" height=\"48px\"/></td>", g_config.m_sSenderAddress.c_str(), g_config.m_nWebPort, pLangmap->GetKeyAt(i), pLangmap->GetKeyAt(i),  pLangmap->GetValueAt(i));
				str1.Format( "<td align='center' valign='top'><img src=\"http://%s:%d/img/%x.png\" alt=\"%s\"  width=\"48px\" height=\"48px\"/></td>", g_config.m_sSenderAddress.c_str(), g_config.m_nWebPort, pLangmap->GetKeyAt(i),  pLangmap->GetValueAt(i));
				str += str1;
				str += "</tr>";
				str += "</table>";
				str += "</a>";
				str += "</fieldset>";
			}

		}
		str += "</fieldset>";

		CComBSTR bstrMember(str); 
		SetElementHtml("div_language", bstrMember );


		str = "<select name='profile' id='profile' style='width:600px;'>";
		str1.Format( "<option value=''>%s</option>", CString(MAKEINTRESOURCE(IDS_SELECT)));
		str += str1;

		int numCodecs = g_config.m_codecTemplate.GetNumCodecs();
		CString sId, sDescription, sCodec, sCodecDescription, sAgent, sTransmission, sTransmissionDescription;
		for(int i=0; i<numCodecs; i++){
			if(g_config.m_codecTemplate.GetTemplateInfo(i, sId, sDescription, sCodec, sCodecDescription, sAgent, sTransmission, sTransmissionDescription)){
				str1.Format( "<option value='%s' %s>%s</option>", sId, ((g_config.m_sCurrentTemplateName == std::string(sId))?"selected":""), sDescription);
				str += str1;
			}
		}
		str += "</select>";
		CComBSTR bstrMember1(str); 
		SetElementHtml("div_profile", bstrMember1 );

		return;
	}

	//pannello codec settings
	hr = GetElement(_T("CodecSettingsDialog"), &e);
	if (SUCCEEDED(hr)){
		LOG_DEBUG("pagina CodecSettingsDialog");
		m_iCurrentPage = CODEC_SETTINGS_PAGE;
		WINDOWPLACEMENT wp;
		GetWindowPlacement(&wp);
		wp.rcNormalPosition.right = wp.rcNormalPosition.left + CODEC_SETTINGS_W;
		wp.rcNormalPosition.bottom = wp.rcNormalPosition.top + CODEC_SETTINGS_H;
		SetWindowPlacement(&wp);

		CString str;
		str = "...";

		CString sDescription, sCodec, sCodecDescription, sAgent, sTransmission, sTransmissionDescription;
		if(g_config.m_codecTemplate.GetTemplateInfo(g_config.m_sCurrentTemplateName.c_str(), sDescription, sCodec, sCodecDescription, sAgent, sTransmission, sTransmissionDescription)){
			str.Format( "%s", sCodecDescription);
		}
		CComBSTR bstrMember(str); 
//		SetElementHtml("div_codec", bstrMember );

		CStringArray paramArray;
		paramArray.Add(g_config.m_sScreenCaptureCodec.c_str());
		paramArray.Add(str);
		str.Format("%d", g_config.m_nScreenCaptureWidth);
		paramArray.Add(str);
		str.Format("%d", g_config.m_nScreenCaptureHeight);
		paramArray.Add(str);
		str.Format("%d", g_config.m_nScreenCaptureBitrate);
		paramArray.Add(str);
		str.Format("%d", g_config.m_nScreenCaptureFps);
		paramArray.Add(str);
		str.Format("%d", g_config.m_nScreenCaptureGop);
		paramArray.Add(str);
		str.Format("%d", g_config.m_bScreenCaptureAudioActive);
		paramArray.Add(str);
		CallJScript("initSettings", paramArray);
		return;
	}

	//pannello manual settings
	hr = GetElement(_T("ManualSettingsDialog"), &e);
	if (SUCCEEDED(hr)){
		LOG_DEBUG("pagina ManualSettingsDialog");
		m_iCurrentPage = MANUAL_SETTINGS_PAGE;
		WINDOWPLACEMENT wp;
		GetWindowPlacement(&wp);
		wp.rcNormalPosition.right = wp.rcNormalPosition.left + MANUAL_SETTINGS_W;
		wp.rcNormalPosition.bottom = wp.rcNormalPosition.top + MANUAL_SETTINGS_H;
		SetWindowPlacement(&wp);

		CString str= "", str1="...";

		CString sDescription, sCodec, sCodecDescription, sAgent, sTransmission, sTransmissionDescription;
		if(g_config.m_codecTemplate.GetTemplateInfo(g_config.m_sCurrentTemplateName.c_str(), sDescription, sCodec, sCodecDescription, sAgent, sTransmission, sTransmissionDescription)){
			str.Format( "%s", sTransmission);
			str1.Format( "%s", sTransmissionDescription);
		}



		CStringArray paramArray;
		paramArray.Add(str);
		paramArray.Add(str1);
		paramArray.Add(g_config.m_sScreenCaptureAgent.c_str());
		if(g_config.m_bScreenCaptureStatic)
			paramArray.Add(g_config.m_sScreenCaptureDestAddress.c_str());
		else
			paramArray.Add("");
		str.Format("%d", g_config.m_nScreenCaptureDestVideoPort);
		paramArray.Add(str);
		paramArray.Add(g_config.m_sScreenCaptureSdp.c_str());
		paramArray.Add(g_config.m_sScreenCaptureCodec.c_str());
		paramArray.Add(g_config.m_sScreenCaptureLabel.c_str());
		paramArray.Add(g_config.m_sScreenCaptureFtpProtocol.c_str());
		paramArray.Add(g_config.m_sScreenCaptureFtpAddress.c_str());
		paramArray.Add(g_config.m_sScreenCaptureFtpDir.c_str());
		paramArray.Add(g_config.m_sScreenCaptureFtpUser.c_str());
		paramArray.Add(g_config.m_sScreenCaptureFtpPwd.c_str());
		str.Format("%d", g_config.m_bScreenCaptureAudioActive);
		paramArray.Add(str);
		str.Format("%d", g_config.m_nScreenCaptureDestAudioPort);
		paramArray.Add(str);
		CallJScript("initManualSettings", paramArray);
		return;
	}

	//pannello grabber
	hr = GetElement(_T("GrabberSettingsDialog"), &e);
	if (SUCCEEDED(hr)){
		LOG_DEBUG("pagina GrabberSettingsDialog");
		m_iCurrentPage = GRABBER_SETTINGS_PAGE;
		WINDOWPLACEMENT wp;
		GetWindowPlacement(&wp);
		wp.rcNormalPosition.right = wp.rcNormalPosition.left + GRABBER_SETTINGS_W;
		wp.rcNormalPosition.bottom = wp.rcNormalPosition.top + GRABBER_SETTINGS_H;
		SetWindowPlacement(&wp);
		CString str;
		CString desc;
		CStringArray paramArray;
		for(int i=0; i<g_config.m_monitorInfoList->GetCount(); i++)
		{
			POSITION pos;
			if( ( pos = g_config.m_monitorInfoList->FindIndex(i)) != NULL )
			{
				CMonitorInfo mi = g_config.m_monitorInfoList->GetAt( pos );
//				desc.Format("%s [(%d, %d) %dx%d]\t\t[%dx%d]\t\t[zoom %d%%]", mi.LogicalName, mi.LogicalRect.left, mi.LogicalRect.top, mi.LogicalRect.Width(), mi.LogicalRect.Height(), mi.PhysicalSize.cx, mi.PhysicalSize.cy, mi.zoomScaling);
				desc.Format("%s    [%dx%d]     [(%d, %d) --> (%d, %d)]", mi.LogicalName, mi.LogicalRect.Width(), mi.LogicalRect.Height(), mi.LogicalRect.left, mi.LogicalRect.top, mi.LogicalRect.right, mi.LogicalRect.bottom);
//				paramArray.Add(mi.LogicalName);
				paramArray.Add(desc);
				str.Format("%d", mi.LogicalRect.Width());
				paramArray.Add(str);
				str.Format("%d", mi.LogicalRect.Height());
				paramArray.Add(str);
				str.Format("%d", mi.LogicalRect.left);
				paramArray.Add(str);
				str.Format("%d", mi.LogicalRect.top);
				paramArray.Add(str);

				if((g_config.m_nScreenGrabberStartX >= mi.LogicalRect.left)&&
					(g_config.m_nScreenGrabberStartX <= mi.LogicalRect.right)&&
					(g_config.m_nScreenGrabberStartY >= mi.LogicalRect.top)&&
					(g_config.m_nScreenGrabberStartY <= mi.LogicalRect.bottom)){
					str.Format("1");
					paramArray.Add(str);
//									paramArray.Add("true");
				}else{
					str.Format("0");
					paramArray.Add(str);
//									paramArray.Add("false");
				}
				CallJScript("addMonitorInfo", paramArray);
				paramArray.RemoveAll();
			}	
		}


		for(int i=0; i<g_config.m_dshowDeviceInfoList->GetCount(); i++)
		{
			POSITION pos;
			CString str;
			CStringArray paramArray;
			if( ( pos = g_config.m_dshowDeviceInfoList->FindIndex(i)) != NULL )
			{
				CDshowDeviceInfo ddi = g_config.m_dshowDeviceInfoList->GetAt( pos );
				/*
				if(ddi.type == DSHOW_VIDEO_INPUT)
				{
					paramArray.Add(ddi.friendlyName);
					paramArray.Add(ddi.description);

					if(ddi.friendlyName == CString(g_config.m_sScreenCaptureVideoDshowFilter.c_str())){
						str.Format("1");
						paramArray.Add(str);
//									paramArray.Add("true");
					}else{
						str.Format("0");
						paramArray.Add(str);
//									paramArray.Add("false");
					}
					CallJScript("addDshowDeviceVideoInfo", paramArray);
				}
				else */ if(ddi.type == DSHOW_AUDIO_INPUT)
				{
					paramArray.Add(ddi.friendlyName);
					paramArray.Add(ddi.description);

					if(ddi.friendlyName == CString(g_config.m_sScreenCaptureAudioDshowFilter.c_str())){
						str.Format("1");
						paramArray.Add(str);
					}else{
						str.Format("0");
						paramArray.Add(str);
					}
					CallJScript("addDshowDeviceAudioInfo", paramArray);
				}
			}	
		}

/*
		str.Format("%d", g_config.m_nScreenGrabberMaxFps);
		paramArray.Add(str);
		CallJScript("setMaxFps", paramArray);
		paramArray.RemoveAll();
*/
		str.Format("%d", g_config.m_nScreenGrabberStartX);
		paramArray.Add(str);
		str.Format("%d", g_config.m_nScreenGrabberStartY);
		paramArray.Add(str);
		str.Format("%d", g_config.m_nScreenGrabberWidth);
		paramArray.Add(str);
		str.Format("%d", g_config.m_nScreenGrabberHeight);
		paramArray.Add(str);
		str.Format("%d", g_config.m_nScreenGrabberMaxFps);
		paramArray.Add(str);

		paramArray.Add(g_config.m_sScreenGrabberWindowTitle.c_str());

		CallJScript("addGrabbingInfo", paramArray);
		paramArray.RemoveAll();
		return;
	}

	//pannello della licenza
	hr = GetElement(_T("LicenseDialog"), &e);
	if (SUCCEEDED(hr)){
		LOG_DEBUG("pagina LicenseDialog");
		m_iCurrentPage = LICENSE_PAGE;
		WINDOWPLACEMENT wp;
		GetWindowPlacement(&wp);
		wp.rcNormalPosition.right = wp.rcNormalPosition.left + LICENSE_W;
		wp.rcNormalPosition.bottom = wp.rcNormalPosition.top + LICENSE_H;
		SetWindowPlacement(&wp);

#ifdef PBLICENSE_LIB	
		CString str;
		str.Format("%s", g_config.m_sLicenseStatusMsg.c_str());
		CComBSTR bstrMember(str); 
		SetElementHtml("div_stato_licenza", bstrMember );

		str.Format("%s", g_config.m_sProductKey.c_str());
		CComBSTR bstrMember1(str); 
		SetElementHtml("div_product_key", bstrMember1 );

		str.Format("%s", g_config.m_sLicense.c_str());
		CComBSTR bstrMember2(str); 
		SetElementHtml("div_old_license", bstrMember2 );
#endif
		return;
	}

	//pannello Anywall
	hr = GetElement(_T("AnywallDialog"), &e);
	if (SUCCEEDED(hr)){
		LOG_DEBUG("pagina AnywallDialog");
		m_iCurrentPage = ANYWALL_SETTINGS_PAGE;
		WINDOWPLACEMENT wp;
		GetWindowPlacement(&wp);
		wp.rcNormalPosition.right = wp.rcNormalPosition.left + ANYWALL_SETTINGS_W;
		wp.rcNormalPosition.bottom = wp.rcNormalPosition.top + ANYWALL_SETTINGS_H;
		SetWindowPlacement(&wp);
		CString str;
		CStringArray paramArray;


		paramArray.Add(g_config.m_sAnywallManagerNotifyUrl.c_str());
		paramArray.Add(g_config.m_sAnywallManagerSendStreamUrl.c_str());

		CallJScript("addAnywallInfo", paramArray);
		paramArray.RemoveAll();


		return;
	}

	//pannello Avanzate
	hr = GetElement(_T("AdvancedDialog"), &e);
	if (SUCCEEDED(hr)){
		LOG_DEBUG("pagina AdvancedDialog");
		m_iCurrentPage = ADVANCED_SETTINGS_PAGE;
		WINDOWPLACEMENT wp;
		GetWindowPlacement(&wp);
		wp.rcNormalPosition.right = wp.rcNormalPosition.left + ADVANCED_SETTINGS_W;
		wp.rcNormalPosition.bottom = wp.rcNormalPosition.top + ADVANCED_SETTINGS_H;
		SetWindowPlacement(&wp);



		CString str;
		CStringArray paramArray;
		paramArray.Add(g_config.m_sAnywallManagerNotifyUrl.c_str());
		paramArray.Add(g_config.m_sAnywallManagerSendStreamUrl.c_str());
		paramArray.Add(g_config.m_sAnywallManagerSendStreamMethod.c_str());
		paramArray.Add(g_config.m_sCheckUpdatePath.c_str());
		if(g_config.m_sAnywallManagerUserKey.empty())
			paramArray.Add("");
		else
			paramArray.Add(g_config.m_sAnywallManagerUser.c_str());
		CallJScript("addAdvancedInfo", paramArray);
		paramArray.RemoveAll();

		return;
	}

	LOG_ERROR("???");
	return;

}

HRESULT STDMETHODCALLTYPE CSenderMgrDlg:: TranslateAccelerator (LPMSG lpMsg, const GUID *pguidCmdGroup, DWORD nCmdID) 
{ 
	if (lpMsg && lpMsg-> message == WM_KEYDOWN && lpMsg-> wParam == VK_F5){
		LOG_INFO("TranslateAccelerator: WM_KEYDOWN - VK_F5 - skip F5");
		return S_OK; 
	}else if (lpMsg && lpMsg-> message == WM_KEYDOWN && lpMsg-> wParam == VK_RETURN){
		LOG_INFO("TranslateAccelerator: WM_KEYDOWN - VK_RETURN - skip RETURN");
		return S_OK; 
	}else if (lpMsg && lpMsg-> message == WM_KEYDOWN && lpMsg-> wParam == VK_ESCAPE){
		LOG_INFO("TranslateAccelerator: WM_KEYDOWN - VK_ESCAPE - skip ESCAPE");
		return S_OK; 
	}
    
	LOG_PARANOIC("TranslateAccelerator: [message 0x%04X] - [wparam 0x%04X]", lpMsg->message, lpMsg->wParam);
    return CDHtmlDialog:: TranslateAccelerator (lpMsg, pguidCmdGroup, nCmdID); 
}



HRESULT STDMETHODCALLTYPE CSenderMgrDlg:: ShowContextMenu (DWORD dwID, POINT * ppt, IUnknown * pcmdtReserved, IDispatch * pdispReserved) 
{ 
	LOG_VERBOSE("ShowContextMenu - skip menu - r-click disabled");
    return S_OK; 
}

void CSenderMgrDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDHtmlDialog::OnSysCommand(nID, lParam);
	}
}

// Se si aggiunge alla finestra di dialogo un pulsante di riduzione a icona, per trascinare l'icona sarà necessario
//  il codice sottostante. Per le applicazioni MFC che utilizzano il modello documento/visualizzazione,
//  questa operazione viene eseguita automaticamente dal framework.

void CSenderMgrDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // contesto di dispositivo per il disegno

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Centrare l'icona nel rettangolo client.
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Disegnare l'icona
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDHtmlDialog::OnPaint();
	}
}

// Il sistema chiama questa funzione per ottenere la visualizzazione del cursore durante il trascinamento
//  della finestra ridotta a icona.
HCURSOR CSenderMgrDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

HRESULT CSenderMgrDlg::OnButtonOK(IHTMLElement* /*pElement*/)
{
	LOG_WARNING( "richiesta di uscita dal sender");
	// Create a message box dialog.
	UINT nStyle = MB_ICONQUESTION | MB_OKCANCEL | MB_DEFBUTTON2 | MB_COLOR_RED;
	CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_MSGTXT_EXIT)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_EXIT)), nStyle);
	dlgMessageBox.SetTimeout(20, FALSE);
	// Display the dialog.
	int nResult = (int)dlgMessageBox.DoModal();
	// Switch the result.
	switch ( nResult )
	{
		case IDYES:
		case IDOK:
			//si procede			
			LOG_NOTICE( "richiesta di uscita dal sender CONFERMATA");
			OnOK();
			break;
		case IDCANCEL:
		case IDABORT:
		case IDNO:
		default:
			{
				LOG_NOTICE( "richiesta di uscita dal sendere ANNULLATA");
				break;
			}
	}
	return S_OK;
}

HRESULT CSenderMgrDlg::OnButtonSettings(IHTMLElement* /*pElement*/)
{
	LOG_DEBUG("Impostazioni del sender");
	LoadFromResource( IDR_HTML_SETTINGS_DIALOG );
	return S_OK;
}
HRESULT CSenderMgrDlg::OnButtonAdvancedSettings(IHTMLElement* /*pElement*/)
{
	LOG_DEBUG("Impostazioni avanzate");
	LoadFromResource( IDR_HTML_ADVANCED_SETTINGS_DIALOG );
	return S_OK;
}
HRESULT CSenderMgrDlg::OnButtonCodecSettings(IHTMLElement* /*pElement*/)
{
	LOG_DEBUG("Impostazioni codec");
	LoadFromResource( IDR_HTML_CODEC_SETTINGS_DIALOG );
	return S_OK;
}
HRESULT CSenderMgrDlg::OnButtonManualSettings(IHTMLElement* /*pElement*/)
{
	LOG_DEBUG("Impostazioni manuali");
	LoadFromResource( IDR_HTML_MANUAL_SETTINGS_DIALOG );
	return S_OK;
}

HRESULT CSenderMgrDlg::OnButtonGrabberSettings(IHTMLElement* /*pElement*/)
{
	LOG_DEBUG("Impostazioni del grabber");
	LoadFromResource( IDR_HTML_GRABBER_SETTINGS_DIALOG );
	return S_OK;
}
HRESULT CSenderMgrDlg::OnButtonMain(IHTMLElement* /*pElement*/)
{
	LOG_DEBUG("Pagina main");
	LoadFromResource( IDR_HTML_SENDERMGR_DIALOG );
	return S_OK;
}

HRESULT CSenderMgrDlg::OnButtonLicense(IHTMLElement* /*pElement*/)
{
	LOG_DEBUG("Gestione attivazione");
	LoadFromResource( IDR_HTML_LICENSE_DIALOG );
	return S_OK;
}

HRESULT CSenderMgrDlg::OnButtonAnywall(IHTMLElement* /*pElement*/)
{
	LOG_INFO("Invio ad Anywall");
#ifdef PBLICENSE_LIB
	if(g_config.m_bLicenseVerified == false){
		g_config.m_bScreenCaptureActive = false;

		CString msg;
		if(g_config.m_bLicenseValid == false)
			msg.Format("%s", CString(MAKEINTRESOURCE(IDS_MSGTXT_ANYWALL_SEND_NOT_VALID)));
		else{
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_ANYWALL_SEND_NOT_VERIFIED));  
			msg.FormatMessage(csFormat, g_config.m_sLicenseStatusMsg.c_str());
		}
		// Create a message box dialog.
		UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
		CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_ANYWALL_SEND)), nStyle);
		dlgMessageBox.SetTimeout(20, FALSE);
		// Display the dialog.
		int nResult = (int)dlgMessageBox.DoModal();
		return S_OK;
	}
#endif

	if(g_config.m_sAnywallManagerSendStreamUrl.empty()){
		CString msg;
		msg.Format("%s", CString(MAKEINTRESOURCE(IDS_MSGTXT_ANYWALL_SEND_NOT_CONFIGURED)));		
		// Create a message box dialog.
		UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
		CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_ANYWALL_SEND)), nStyle);
		dlgMessageBox.SetTimeout(20, FALSE);
		// Display the dialog.
		int nResult = (int)dlgMessageBox.DoModal();
		LoadFromResource( IDR_HTML_ADVANCED_SETTINGS_DIALOG );
		return S_OK;
	}

	if(g_config.m_sCurrentTemplateName.empty()){
		CString msg;
		msg.Format("%s", CString(MAKEINTRESOURCE(IDS_MSGTXT_START_CONFIG_NOT_VALID)));		
		// Create a message box dialog.
		UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
		CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_ANYWALL_SEND)), nStyle);
		dlgMessageBox.SetTimeout(20, FALSE);
		// Display the dialog.
		int nResult = (int)dlgMessageBox.DoModal();
		return S_OK;
	}

	CString url_to_open;
	url_to_open.Format("http://%s:%d/anywall/index", g_config.m_sSenderAddress.c_str(), g_config.m_nWebPort);
	ShellExecute(NULL, "open", url_to_open, NULL, NULL, SW_SHOWNORMAL);
	return S_OK;
}

HRESULT CSenderMgrDlg::OnButtonStart(IHTMLElement* /*pElement*/)
{
	LOG_INFO("Avvio sender");
#ifdef PBLICENSE_LIB
	if(g_config.m_bLicenseVerified == false){
		g_config.m_bScreenCaptureActive = false;

		CString msg;
		if(g_config.m_bLicenseValid == false)
			msg.Format("%s", CString(MAKEINTRESOURCE(IDS_MSGTXT_START_ANYWALL_NOT_VALID)));
		else{
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_START_ANYWALL_NOT_VERIFIED));  
			msg.FormatMessage(csFormat, g_config.m_sLicenseStatusMsg.c_str());
		}
		// Create a message box dialog.
		UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
		CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_START)), nStyle);
		dlgMessageBox.SetTimeout(20, FALSE);
		// Display the dialog.
		int nResult = (int)dlgMessageBox.DoModal();
		return S_OK;
	}
#endif

	if(g_config.m_sScreenCaptureDestAddress.empty())
		return S_OK;

	if(!g_config.m_bScreenCaptureActive){
		g_config.SetInt(CFG_ACTIVE, 1, true);
		g_config.m_bScreenCaptureActive = true;
		if(StartScreenCaptureProcess())
			CallJScript("statusActive");
		else
			CallJScript("statusMalfunction");
	}
	return S_OK;
}
HRESULT CSenderMgrDlg::OnButtonStop(IHTMLElement* /*pElement*/)
{
	LOG_INFO("Stop sender");
	if(g_config.m_bScreenCaptureActive){
		g_config.SetInt(CFG_ACTIVE, 0, true);
		g_config.m_bScreenCaptureActive = false;
		DeleteScreenCaptureProcess();
		if(g_config.m_bScreenCaptureStatic==false){
			//se la sessione terminata e' transitoria, svuoto il destinatario
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			g_config.m_sScreenCaptureDestAddress = "";
			g_config.m_nScreenCaptureDestVideoPort = 0;

			//si sbloccano gli altri thread
			pthread_mutex_unlock(&m_mutex);
		}

		CStringArray paramArray;
		if((g_config.m_sScreenCaptureDestAddress.empty())||(g_config.m_sCurrentTemplateName.empty()))
			paramArray.Add("0");
		else
			paramArray.Add("1");
		if(g_config.m_sCurrentTemplateName.empty())
			paramArray.Add("0");
		else
			paramArray.Add("1");
		CallJScript("statusInactive", paramArray);
	}	
	return S_OK;
}

struct mg_context * CSenderMgrDlg::web_InitContext()
{
	if (g_config.m_nWebPort <= 0) {
		LOG_ERROR( "web_InitContext: Inizializzazione WebContext saltata");
		return NULL;
	}
	char *options[MAX_WEB_OPTIONS];
	options[0] = NULL;
	char bindparam[50];
	memset(bindparam, 0x00, sizeof(bindparam));
	if (g_config.m_sSenderAddress.empty()) {
//		g_config.m_sSenderAddress = "0.0.0.0";
		sprintf_s(bindparam, "%d", g_config.m_nWebPort);
		LOG_INFO( "web_InitContext: Inizializzazione WebContext su tutti gli ip disponibili");
	}else if ( g_config.m_sSenderAddress.compare( std::string ( "localhost" ) ) == 0 ){
		sprintf_s(bindparam, "127.0.0.1:%d", g_config.m_nWebPort);
		g_config.m_sSenderAddress = "127.0.0.1";
	}else
		sprintf_s(bindparam, "%s:%d", g_config.m_sSenderAddress.c_str(), g_config.m_nWebPort);

	
	if(!g_config.m_sPhpPath.empty())
	{
		LOG_INFO( "CSenderManager.web_InitContext - cgi_interpreter %s", g_config.m_sPhpPath.c_str());
		web_set_option(options, "cgi_interpreter", g_config.m_sPhpPath.c_str());
//		web_set_option(options, "cgi_extensions", ".php,.htm");//nella versione 3.7 non c'e' +
		web_set_option(options, "cgi_pattern", "**.cgi$|**.htm$|**.php$");//Mongoose ver. 3.7 (permette di limitare l'interprete a specifiche directory; es. "/cgi-bin/**.cgi")
	}
	if(!g_config.m_sWebRoot.empty())
	{
		LOG_INFO( "CSenderManager.web_InitContext - document_root %s", g_config.m_sWebRoot.c_str());
		web_set_option(options, "document_root", g_config.m_sWebRoot.c_str());
	}
	
	if(g_config.m_bIsDebug)
	{
		web_set_option(options, "enable_directory_listing", "yes");
		web_set_option(options, "access_log_file", "mongoose-access.log");
		web_set_option(options, "error_log_file", "mongoose-error.log");
	}


//	web_set_option(ctx, "listening_ports", "localhost:8081"); //NOT OK
//	web_set_option(ctx, "listening_ports", "127.0.0.1:8081"); //OK
	web_set_option(options, "listening_ports", bindparam);
	web_set_option(options, "num_threads", "8");


/*
  "C", "cgi_pattern", "**.cgi$|**.pl$|**.php$",
  "E", "cgi_environment", NULL,
  "G", "put_delete_auth_file", NULL,
  "I", "cgi_interpreter", NULL,
  "P", "protect_uri", NULL,
  "R", "authentication_domain", "mydomain.com",
  "S", "ssi_pattern", "**.shtml$|**.shtm$",
  "T", "throttle", NULL,
  "a", "access_log_file", NULL,
  "d", "enable_directory_listing", "yes",
  "e", "error_log_file", NULL,
  "g", "global_auth_file", NULL,
  "i", "index_files", "index.html,index.htm,index.cgi,index.shtml,index.php",
  "k", "enable_keep_alive", "no",
  "l", "access_control_list", NULL,
  "m", "extra_mime_types", NULL,
  "p", "listening_ports", "8080",
  "r", "document_root",  ".",
  "s", "ssl_certificate", NULL,
  "t", "num_threads", "20",
  "u", "run_as_user", NULL,
  "w", "url_rewrite_patterns", NULL,
  "x", "hide_files_patterns", NULL,*/


    struct mg_context *ctx;
//	ctx = mg_start(web_manager_callback, this, (const char **) options);
	ctx = mg_start(&web_manager_callback, this, (const char **) options); //Mongoose ver. 3.7
	for (int i = 0; options[i] != NULL; i++) {
		free(options[i]);
	}
	if(ctx == NULL) {
		LOG_ERROR( "CSenderManager.web_InitContext - ERRORE: WebContext non inizializzato");
		return NULL;
	}
	LOG_INFO( "CSenderManager.web_InitContext - WebContext inizializzato su %s (mg_version:%s)", bindparam, mg_version());
	return ctx;

}


void CSenderMgrDlg::web_set_option(char **options, const char *name, const char *value) {
  int i;

  for (i = 0; i < MAX_WEB_OPTIONS - 3; i++) {
    if (options[i] == NULL) {
      options[i] = sdup(name);
      options[i + 1] = sdup(value);
      options[i + 2] = NULL;
	  LOG_INFO( "mongoose option: %s = %s", name, value);
      break;
    }
  }

  if (i == MAX_WEB_OPTIONS - 3) {
    die("%s", "Too many options specified");
  }
}

void* CSenderMgrDlg::web_handle_call(struct mg_connection *conn, struct mg_request_info *request_info){
	LOG_DEBUG("call_incoming [%s] [from %s] - %s - %s", request_info->request_method, ip_to_string(request_info->remote_ip).c_str(), request_info->uri, request_info->query_string);

	if(!strcmp( request_info->uri, "/reboot" ))
	{
		web_manage_reboot_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/restart" ))
	{
		web_manage_restart_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/exit" ))
	{
		web_manage_exit_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/check_update" ))
	{
		web_manage_check_update_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/unitinfo" ))
	{
		web_manage_unitinfo_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/setparam" ))
	{
		web_manage_setparam_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/admin" ))
	{
		web_manage_admin_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/live.sdp" ))
	{
		web_manage_sdp_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/heartbeat" ))
	{
		web_manage_heartbeat_request(conn, request_info);
	}
#ifdef PBLICENSE_LIB
	else if(!strcmp( request_info->uri, "/license" ))
	{
		web_manage_license_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/update_license" ))
	{
		web_manage_update_license_request(conn, request_info);
	}
#endif
	else if(!strcmp( request_info->uri, "/screen_capture_set" ))
	{
		web_manage_screen_capture_set_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/stop_screen_capture" ))
	{
		web_manage_stop_screen_capture_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/start_screen_capture" ))
	{
		web_manage_start_screen_capture_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/encalive" ))
	{
		web_manage_encalive_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/videomanager_notify" ))
	{
		web_manage_videomanager_notify_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/start_stream_session" ))
	{
		web_manage_start_stream_session_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/anywall/index" ))
	{
		web_manage_anywall_redirect_request(conn, request_info);
	}
			


	else if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
	{
		web_manage_mainpage_request(conn, request_info);
	}
	else
	{
		return 0; // Let mongoose do its default handling
	}
	return "ok"; // We're done, tell mongoose
}

#ifdef PBLICENSE_LIB
void CSenderMgrDlg::web_manage_license_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "Content-Type: text/html\r\n");
	mg_printf(conn, "Connection: close\r\n");
	mg_printf(conn, "Cache: no-cache\r\n\r\n");

	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<title>Aggiornamento registrazione sender %s</title>\n", g_config.m_sSenderAddress.c_str());
	mg_printf(conn, "<STYLE>\n");
	mg_printf(conn, ".thebody {\n");
	mg_printf(conn, "font-family: Verdana, Arial, Helvetica, sans-serif, Trebuchet MS; font-size: 100%%; color: #005890;\n");
	mg_printf(conn, "        scrollbar-arrow-color: #003366;\n");
	mg_printf(conn, "        scrollbar-3dlight-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-highlight-color: #D6E7FB;\n");
	mg_printf(conn, "        scrollbar-face-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-shadow-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-darkshadow-color: #696600;\n");
	mg_printf(conn, "        scrollbar-track-color:  #C3DAF9;\n");
	mg_printf(conn, "		margin:0px 0px 0px 0px;\n");
	mg_printf(conn, "		padding:0px 0px 0px 0px;\n");
	mg_printf(conn, "		background-color:#B8CEE6;\n");
	mg_printf(conn, "		opacity:70%%;\n");
	mg_printf(conn, "		vertical-align: middle; \n");
	mg_printf(conn, "		zoom:100%%;\n");
	mg_printf(conn, "		TEXT-DECORATION: none;\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "a:hover { cursor:inherit; }\n");
	mg_printf(conn, "</STYLE>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='0'>\n");
	mg_printf(conn, "		<tr><td colspan=2>Amministrazione registrazione SENDER (ver. %s)</td></tr>\n", g_config.GetAppVersion());
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>&nbsp;</td>\n");
	mg_printf(conn, "			<td align='right'>\n");
	mg_printf(conn, "				<form action='/' method='get'>\n");
	mg_printf(conn, "					<input type='submit' value='HomePage'>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	if(g_config.m_bLicenseValid){
		if(g_config.m_bLicenseVerified){
			mg_printf(conn, "		<tr>\n");
			mg_printf(conn, "			<td colspan=2> %s </td>\n", g_config.m_sLicenseStatusMsg.c_str());
			mg_printf(conn, "		</tr>\n");
		}else{
			mg_printf(conn, "		<tr>\n");
			mg_printf(conn, "			<td colspan=2> %s </td>\n", g_config.m_sLicenseStatusMsg.c_str());
			mg_printf(conn, "		</tr>\n");
		}
	}else{
		mg_printf(conn, "		<tr>\n");
		mg_printf(conn, "			<td> PRODOTTO NON ATTIVO </td>\n");
		mg_printf(conn, "			<td>&nbsp;</td>\n");
		mg_printf(conn, "		</tr>\n");
	}


	mg_printf(conn, "		<tr><td colspan=2>AGGIORNAMENTO ATTIVAZIONE</td></tr>\n");
	mg_printf(conn, "		<form action='/update_license' method='post' target='frame_risultato'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> product key:</td>\n");
	mg_printf(conn, "			<td>%s</td>\n", g_config.m_sProductKey.c_str());
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> codice attivazione:</td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<INPUT type=text size=60 name=license value=''>\n" );
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<input type='submit' value='Aggiorna'>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		</form>\n");


	mg_printf(conn, "		<tr><td colspan=2>CREAZIONE CODICE ATTIVAZIONE</td></tr>\n");
	mg_printf(conn, "		<form action='/update_license' method='post' target='frame_risultato'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> data scadenza (DD/MM/YYYY):</td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<INPUT type=text name=data_scadenza value=''>\n" );
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> password:</td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<INPUT type=password name=pwd value=''>\n" );
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<input type='submit' value='Crea'>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		</form>\n");


	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");


	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

void CSenderMgrDlg::web_manage_update_license_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	bool bSaveParams=false;
	std::string sValue = "";
	string sDataScadenza;
	string sPwd;

	std::string method(request_info->request_method);
	std::string postdata="";
	if (method == "POST") {
		try{
			//reading the post data that comes in
			int bytes = 0;
			char buffer[1000];
			while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
				postdata = postdata.append(buffer, bytes);
				if(postdata.length()>999){
					postdata = std::string("");
				}
			}
			if ( !postdata.empty()) {
				//trim trailing spaces
				postdata.erase(postdata.find_last_not_of("\n\r\t")+1);
			}
		}catch(...)
		{
			postdata = std::string("");
		}
	}

	sValue = web_get_param(request_info->query_string, postdata.c_str(), "license");
	if ( !sValue.empty() ){
		bool loaded=LICENSE_LOAD_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), sValue.c_str());
		if(loaded){
			LOG_NOTICE("codice attivazione letto correttamente");
			g_config.m_bLicenseValid=true;
			g_config.VerifyLicense();
			if(!g_config.SetString(CFG_LICENSE, sValue.c_str(), true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [activationCode=%s] ", sValue.c_str());
				web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [activationCode]");
				return;
			}
			g_config.m_sLicense=sValue;
			web_show_xml_cmd_response(conn, "update_license", "1", "Codice attivazione aggiornato");
			return;
		}
		else
		{
			LOG_NOTICE("Lettura codice attivazione FALLITO: non valido");
			//ripristino la licenza attuale
			LICENSE_LOAD_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), g_config.m_sLicense.c_str());
			web_show_xml_cmd_response(conn, "update_license", "0", "Aggiornamento codice attivazione FALLITO");
			return;
		}
	}


	sValue = web_get_param(request_info->query_string, postdata.c_str(), "data_scadenza");
	if ( sValue.empty() ){
		LOG_NOTICE( "Necessario inserire una data di scadenza");
		web_show_xml_cmd_response(conn, "update_license", "0", "Necessario inserire una data di scadenza");
		return;
	}
	std::tm tm1 = {0};
	sscanf_s(sValue.c_str(), "%2d/%2d/%4d", &tm1.tm_mday, &tm1.tm_mon, &tm1.tm_year);
	tm1.tm_year -= 1900; // Year since 1900
	tm1.tm_mon -= 1;     // 0-11

	time_t expire_time = mktime(&tm1);
	if(expire_time <= 0){
		LOG_NOTICE( "Data di scadenza non valida [data_scadenza=%s] ", sValue.c_str());
		web_show_xml_cmd_response(conn, "update_license", "0", "Data di scadenza non valida");
		return;
	}
	sDataScadenza = sValue;

	sValue = web_get_param(request_info->query_string, postdata.c_str(), "pwd");
	if ( sValue.empty() ){
		LOG_NOTICE( "Necessario inserire una password");
		web_show_xml_cmd_response(conn, "update_license", "0", "Necessario inserire una password");
		return;
	}
	sPwd = sValue;

	char lic[256];
	memset(lic, 0x00, sizeof(lic));
	bool created=LICENSE_CREATE_CUSTOM_LICENSE_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), sDataScadenza.c_str(), sPwd.c_str(), lic);
	if(created){
		LOG_NOTICE("Codice attivazione creato correttamente");
		g_config.m_bLicenseValid = true;
	}
	else
	{
		LOG_NOTICE( "Creazione codice attivazione FALLITO");
		//ripristino la licenza attuale
		LICENSE_LOAD_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), g_config.m_sLicense.c_str());
		web_show_xml_cmd_response(conn, "update_license", "0", "Creazione codice attivazione FALLITO");
		return;
	}

	g_config.VerifyLicense();

	if(!g_config.SetString(CFG_LICENSE, lic, true)){
		LOG_NOTICE( "fallito il salvataggio del parametro [activationCode=%s] ", lic);
		web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [activationCode]");
		return;
	}
	g_config.m_sLicense=std::string(lic);

	web_show_xml_cmd_response(conn, "update_license", "1", "Codice attivazione aggiornato");
	return;
}
#endif
void CSenderMgrDlg::web_manage_setparam_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if(request_info->query_string)
	{
		bool bSaveParams=false;
		char paramValue[512];


		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "anywallmanager_notify_url", paramValue, sizeof(paramValue)) != -1){
			if(!g_config.SetString(CFG_ANYWALLMANAGER_NOTIFY_URL, paramValue, true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [anywallmanager_notify_url=%s] ", paramValue);
				web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [anywallmanager_notify_url]");
				return;
			}
			g_config.m_sAnywallManagerNotifyUrl = std::string(paramValue);
			LOG_NOTICE( "cambiato parametro [anywallmanager_notify_url=%s]", paramValue);
			bSaveParams=true;
		}

		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "anywallmanager_sendstream_url", paramValue, sizeof(paramValue)) != -1){
			if(!g_config.SetString(CFG_ANYWALLMANAGER_SENDSTREAM_URL, paramValue, true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [anywallmanager_sendstream_url=%s] ", paramValue);
				web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [anywallmanager_sendstream_url]");
				return;
			}
			g_config.m_sAnywallManagerSendStreamUrl = std::string(paramValue);
			LOG_NOTICE( "cambiato parametro [anywallmanager_sendstream_url=%s]", paramValue);
			bSaveParams=true;
		}


		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "logLevel", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if(v>0){
					g_config.m_nLogLevel = v;
					if(!g_config.SetInt(CFG_LOG_LEVEL, v, true)){
//					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "logLevel", paramValue)){
						LOG_NOTICE( "fallito il salvataggio del parametro [logLevel=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [logLevel]");
						return;
					}
				}
				LOG_SET_LEVEL(g_config.m_nLogLevel);
				LOG_NOTICE( "cambiato parametro [logLevel=%d]", v);
				bSaveParams=true;
			}
		}
/*
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "senderActive", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "senderActive", paramValue)){
						LOG_NOTICE( "fallito il salvataggio del parametro [senderActive=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [senderActive]");
						return;
					}
					g_config.m_bScreenCaptureActive = (v==1);
					LOG_NOTICE( "cambiato parametro [senderActive=%d]", v);
					bSaveParams=true;
				}
			}
		}

		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "senderActive", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "senderActive", paramValue)){
						LOG_NOTICE( "fallito il salvataggio del parametro [senderActive=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [senderActive]");
						return;
					}
					g_config.m_bScreenCaptureActive = (v==1);
					LOG_NOTICE( "cambiato parametro [senderActive=%d]", v);
					bSaveParams=true;
				}
			}
		}
*/


		if(bSaveParams)
			web_show_xml_cmd_response(conn, "setparam", "1", "");
		else
			web_show_xml_cmd_response(conn, "setparam", "0", "nessun parametro cambiato");
		return;

	}
	else
		web_show_xml_cmd_response(conn, "setparam", "0", "none parameter found");
	return;
}



void CSenderMgrDlg::web_manage_admin_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "Content-Type: text/html\r\n");
	mg_printf(conn, "Connection: close\r\n");
	mg_printf(conn, "Cache: no-cache\r\n\r\n");

	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<title>Amministrazione sender %s</title>\n", g_config.m_sSenderAddress.c_str());
	mg_printf(conn, "<link type='text/css' rel='stylesheet' href='css/style.css' />\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='1'>\n");
	char name[256];
	memset(name, 0x00, sizeof(name));
	char ext[10];
	memset(ext, 0x00, sizeof(ext));
	_splitpath_s(g_config.m_sConfigFile.c_str(), NULL, 0, NULL, 0, name, sizeof(name), ext, sizeof(ext));
	mg_printf(conn, "		<tr><td colspan=2>Amministrazione <a href='/config.php?conf=%s%s' style='color: #FFFFFD;text-decoration:none;'>SENDER</a> (ver. %s)</td></tr>\n", name, ext, CSenderConfig::GetAppVersion());
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>&nbsp;</td>\n");
	mg_printf(conn, "			<td align='right'>\n");
	mg_printf(conn, "				<form action='/' method='get'>\n");
	mg_printf(conn, "					<input type='submit' value='HomePage'>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> CHIUSURA DEL SENDER: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/exit' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<input type='hidden' name='value' value='%d'>\n", (int)(time(NULL)));
	mg_printf(conn, "					<input type='submit' value=' CHIUDI IL SENDER '>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> RESTART DEL SENDER: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/restart' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<input type='submit' value=' RESTART DEL SENDER '>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> CONTROLLA AGGIORNAMENTI: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/check_update' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<input type='hidden' name='value' value='%d'>\n", (int)(time(NULL)));
	mg_printf(conn, "					<input type='submit' value='Check update: controlla se esiste una versione aggiornata del software'>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> REBOOT DELLA MACCHINA: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/reboot' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<input type='hidden' name='value' value='%d'>\n", (int)(time(NULL)));
	mg_printf(conn, "					<input type='submit' value='Reboot della macchina'>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");


	memset(name, 0x00, sizeof(name));
	memset(ext, 0x00, sizeof(ext));
	_splitpath_s(g_config.m_sCodecTemplateFile.c_str(), NULL, 0, NULL, 0, name, sizeof(name), ext, sizeof(ext));
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> <a href='/config.php?conf=%s%s' style='color: #FFFFFD;text-decoration:none;'>CONFIGURAZIONE</a>: </td>\n", name, ext);
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td align='left' valign='middle' >\n");
	mg_printf(conn, "					<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Livello di log:<select name='logLevel' id='logLevel'>\n");
	mg_printf(conn, "					<option value='%d' %s>Emergenza</option>\n", LOG_LEVEL_EMERG, ((g_config.m_nLogLevel<=LOG_LEVEL_EMERG)?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Alert</option>\n", LOG_LEVEL_ALERT, ((g_config.m_nLogLevel==LOG_LEVEL_ALERT)?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Critical</option>\n", LOG_LEVEL_CRIT, ((g_config.m_nLogLevel==LOG_LEVEL_CRIT)?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Error</option>\n", LOG_LEVEL_ERROR, ((g_config.m_nLogLevel==LOG_LEVEL_ERROR)?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Warning</option>\n", LOG_LEVEL_WARNING, ((g_config.m_nLogLevel==LOG_LEVEL_WARNING)?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Notice</option>\n", LOG_LEVEL_NOTICE, ((g_config.m_nLogLevel==LOG_LEVEL_NOTICE)?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Info</option>\n", LOG_LEVEL_INFO, ((g_config.m_nLogLevel==LOG_LEVEL_INFO)?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Debug</option>\n", LOG_LEVEL_DEBUG, ((g_config.m_nLogLevel==LOG_LEVEL_DEBUG)?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Trace</option>\n", LOG_LEVEL_TRACE, ((g_config.m_nLogLevel==LOG_LEVEL_TRACE)?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Verbose</option>\n", LOG_LEVEL_VERBOSE, ((g_config.m_nLogLevel==LOG_LEVEL_VERBOSE)?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Paranoic</option>\n", LOG_LEVEL_PARANOIC, ((g_config.m_nLogLevel>=LOG_LEVEL_PARANOIC)?"selected":""));
	mg_printf(conn, "					</select>\n");

	mg_printf(conn, "							<input type='submit' value='Cambia'>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td align='center' valign='middle' width='0%%'>\n");
	mg_printf(conn, "				<form action='/log.php' method='get'>\n");
	mg_printf(conn, "					<input type='submit' value='Log..'>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					URL notifica Anywall Manager:<INPUT name=anywallmanager_notify_url value='%s' style='width:300px;'>\n", g_config.m_sAnywallManagerNotifyUrl.c_str());
	mg_printf(conn, "					<input type='submit' value='Cambia'>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					URL invio stream ad Anywall:<INPUT name=anywallmanager_sendstream_url value='%s' style='width:300px;'>\n", g_config.m_sAnywallManagerSendStreamUrl.c_str());
	mg_printf(conn, "					<input type='submit' value='Cambia'>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/videomanager_notify' method='get'>\n");
	mg_printf(conn, "					<input type='submit' value='Presentazione al Anywall Manager'>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");




	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");


	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}


void CSenderMgrDlg::web_manage_mainpage_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "Content-Type: text/html\r\n");
	mg_printf(conn, "Connection: close\r\n");
	mg_printf(conn, "Cache: no-cache\r\n\r\n");

	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head><title>Configurazione Desktop Sender</title>\n");
	mg_printf(conn, "<link type='text/css' rel='stylesheet' href='css/style.css' />\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<body class='thebody'>\n");

	mg_printf(conn, "<SCRIPT language=javascript>\n");
	mg_printf(conn, "function queryFtpDestAddress() {\n");
	mg_printf(conn, "	var answer = confirm (\"Usare l'indirizzo ip di destinazione anche come server ftp?\");\n");
	mg_printf(conn, "	if ( answer ) document.screen_capture_param.ftpAddress.value = document.screen_capture_param.destAddress.value;\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</SCRIPT>\n");

	mg_printf(conn, "<table>\n");
	mg_printf(conn, "	<tr>\n");
	mg_printf(conn, "		<td colspan='2' align='center' >Configurazione Desktop Sender</td>\n");
	mg_printf(conn, "	</tr>\n");

	mg_printf(conn, "	<tr>\n");
	if(g_config.m_bScreenCaptureActive){
		if(m_pScreenCapture){
			if(m_pScreenCapture->GetStatus() == "active"){
				mg_printf(conn, "		<td> Desktop Sender attivo: </td>\n");
				mg_printf(conn, "		<td>\n");
				mg_printf(conn, "				<table width='100%'>\n");
				mg_printf(conn, "					<tr>\n");
				mg_printf(conn, "						<td align='center' valign='middle'>\n");
				mg_printf(conn, "			<div style='background: transparent;position:relative;top:0;left:0;display:block;' >\n");
				mg_printf(conn, "			<img src='img/transmit.gif' alt='Sender attivo' width='100px' height='80px'/>\n");
				mg_printf(conn, "			</div>\n");
				mg_printf(conn, "						</td>\n");
				mg_printf(conn, "						<td align='center' valign='middle'>\n");
				mg_printf(conn, "			<form action='/stop_screen_capture' method='get'>\n");
				mg_printf(conn, "				<input type='hidden' name='response' value='html'>\n");
				mg_printf(conn, "				<input type='submit' value='Disabilita il desktop sender'>\n");
				mg_printf(conn, "			</form>\n");		
				mg_printf(conn, "						</td>\n");
			}else{
				mg_printf(conn, "		<td> Desktop Sender malfunzionante: </td>\n");
				mg_printf(conn, "		<td>\n");
				mg_printf(conn, "				<table width='100%'>\n");
				mg_printf(conn, "					<tr>\n");
				mg_printf(conn, "						<td align='center' valign='middle'>\n");
				mg_printf(conn, "			<div style='background: transparent;position:relative;top:0;left:0;display:block;' >\n");
				mg_printf(conn, "			<img src='img/warning.gif' alt='Sender malfunzionante' width='100px' height='80px'/>\n");
				mg_printf(conn, "			</div>\n");
				mg_printf(conn, "						</td>\n");
				mg_printf(conn, "						<td align='center' valign='middle'>\n");
				mg_printf(conn, "			<form action='/stop_screen_capture' method='get'>\n");
				mg_printf(conn, "				<input type='hidden' name='response' value='html'>\n");
				mg_printf(conn, "				<input type='submit' value='Disabilita il desktop sender'>\n");
				mg_printf(conn, "			</form>\n");		
				mg_printf(conn, "						</td>\n");
			}
		}
	}else{
		mg_printf(conn, "		<td> Desktop Sender non sattivo: </td>\n");
		mg_printf(conn, "		<td>\n");
		mg_printf(conn, "				<table width='100%'>\n");
		mg_printf(conn, "					<tr>\n");
		mg_printf(conn, "						<td align='center' valign='middle'>\n");
		mg_printf(conn, "			<div style='background: transparent;position:relative;top:0;left:0;display:block;' >\n");
		mg_printf(conn, "			<img src='img/transmit_off.png' alt='Sender non attivo' width='100px' height='80px'/>\n");
		mg_printf(conn, "			</div>\n");
		mg_printf(conn, "						</td>\n");
		mg_printf(conn, "						<td align='center' valign='middle'>\n");
		mg_printf(conn, "			<form action='/start_screen_capture' method='get'>\n");
		mg_printf(conn, "				<input type='hidden' name='response' value='html'>\n");
		mg_printf(conn, "				<input type='submit' value='Abilita il desktop sender'>\n");
		mg_printf(conn, "			</form>\n");		
		mg_printf(conn, "						</td>\n");
	}
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");


	mg_printf(conn, "		</td>\n");
	mg_printf(conn, "	</tr>\n");
	mg_printf(conn, "	<tr>\n");
	mg_printf(conn, "		<td colspan='2'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> UNITINFO: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/unitinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "					<input type='submit' value='Unitinfo'>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> AMMINISTRAZIONE: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/admin' method='get'>\n");
	mg_printf(conn, "					<input type='submit' value='Admin'>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");


	mg_printf(conn, "<FORM name=screen_capture_param action=/screen_capture_set method='post'> \n");
	mg_printf(conn, "<TABLE cellSpacing=0 cellPadding=2>\n");
	mg_printf(conn, "  <TBODY>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD>Profilo Codifica e Streaming</TD>\n");

	mg_printf(conn, "	 <TD><select name='profile' id='profile' style='width:300px;'>\n");
	mg_printf(conn, "		<option value='%'>selezionare...</option>\n");
	int numCodecs = g_config.m_codecTemplate.GetNumCodecs();
	CString sId, sDescription, sCodec, sCodecDescription, sAgent, sTransmission, sTransmissionDescription;
	for(int i=0; i<numCodecs; i++){
		if(g_config.m_codecTemplate.GetTemplateInfo(i, sId, sDescription, sCodec, sCodecDescription, sAgent, sTransmission, sTransmissionDescription)){
			mg_printf(conn, "		<option value='%s' %s>%s</option>", sId, ((g_config.m_sCurrentTemplateName == std::string(sId))?"selected":""), sDescription);
		}
	}
	mg_printf(conn, "		</select></TD>\n");
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD colSpan=2 align=left>nb: le modalita' \"Multicast\" necessitano di un indirizzo di destinazione multicast</TD>\n");
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD colSpan=2 align=left>nb: verificare la compatibilit&agrave; con il Videomanager della porta per la unitinfo</TD>\n");
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD colSpan=2><B>Codifica video</B></TD>\n");
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD colSpan=2 align=left>nb: i codec \"MPEG1\" e \"MJPEG\" necessitano di un framerate minimo di 20 fps</TD>\n");
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD>Dimensioni frame (W x H)</TD>\n");
	mg_printf(conn, "    <TD><INPUT name=width value=%d size=5> x <INPUT name=height value=%d size=5> </TD>\n", g_config.m_nScreenCaptureWidth, g_config.m_nScreenCaptureHeight);
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD>Bitrate (256 - 30000 kbps)</TD>\n");
	mg_printf(conn, "    <TD><INPUT name=bitrate value=%d size=5> </TD>\n", g_config.m_nScreenCaptureBitrate);
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD>Framerate (1 - 30 fps)</TD>\n");
	mg_printf(conn, "    <TD><INPUT name=framerate value=%d size=5> </TD>\n", g_config.m_nScreenCaptureFps);
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD>Intervallo tra keyframes (in frames) </TD>\n");
	mg_printf(conn, "    <TD><INPUT name=gop value=%d size=5> </TD>\n", g_config.m_nScreenCaptureGop);
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD>Titolo</TD>\n");
	mg_printf(conn, "    <TD><INPUT name=label value='%s' style='width:300px;'> </TD>\n", g_config.m_sScreenCaptureLabel.c_str());
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD colSpan=2><B>Trasmissione</B> </TD>\n");
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD>Indirizzo di destinazione</TD>\n");
	mg_printf(conn, "    <TD><INPUT onchange=javascript:queryFtpDestAddress() name=destAddress value='%s' style='width:300px;'> </TD>\n", g_config.m_sScreenCaptureDestAddress.c_str());
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD>Porta di destinazione</TD>\n");
	mg_printf(conn, "    <TD><INPUT name=destPort value=%d size=5> </TD>\n", g_config.m_nScreenCaptureDestVideoPort);
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD>Nome dell'sdp</TD>\n");
	mg_printf(conn, "    <TD><INPUT name=sdp value='%s' style='width:300px;'> </TD>\n", g_config.m_sScreenCaptureSdp.c_str());
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD colSpan=2><B>Server ftp</B> </TD>\n");
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD>Indirizzo del server</TD>\n");
	mg_printf(conn, "    <TD><INPUT name=ftpAddress value='%s' style='width:300px;'> </TD>\n", g_config.m_sScreenCaptureFtpAddress.c_str());
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD>Username</TD>\n");
	mg_printf(conn, "    <TD><INPUT name=ftpUser value='%s' style='width:300px;'> </TD>\n", g_config.m_sScreenCaptureFtpUser.c_str());
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD>Password</TD>\n");
	mg_printf(conn, "    <TD><INPUT name=ftpPwd value='%s' style='width:300px;'> </TD>\n", g_config.m_sScreenCaptureFtpPwd.c_str());
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  <TR>\n");
	mg_printf(conn, "    <TD colSpan=2 align=center><INPUT value=Modifica type=submit> </TD>\n");
	mg_printf(conn, "  </TR>\n");
	mg_printf(conn, "  </TBODY>\n");
	mg_printf(conn, "  </TABLE>\n");
	mg_printf(conn, "  </FORM>\n");

	mg_printf(conn, "		</td>\n");
	mg_printf(conn, "	</tr>\n");
	mg_printf(conn, "</table>\n");




	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);

	return;
}


void CSenderMgrDlg::web_show_xml_cmd_response(struct mg_connection *conn, std::string command, std::string result, std::string error)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/xml\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n\r\n");
    mg_printf(conn, "%s", "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
	mg_printf(conn, "<cmd_result result=\"%s\" error=\"%s\">", result.c_str(), error.c_str());
	mg_printf(conn, "<command>%s</command>", command.c_str());
	mg_printf(conn, "<result>%s</result>", result.c_str());
	mg_printf(conn, "<error>%s</error>", error.c_str());
	mg_printf(conn, "%s", "</cmd_result>");
	return;
}


void CSenderMgrDlg::web_show_404(struct mg_connection *conn, const struct mg_request_info *request_info, void *user_data)
{
	LOG_WARNING( "[web_show_404] received unmanaged call");
    mg_printf(conn, "%s", "HTTP/1.1 404 Not Found\r\n");
    mg_printf(conn, "%s", "Content-Type: text/plain\r\n\r\n");
    mg_printf(conn, "%s", "Error 404: Not Found ");
    mg_printf(conn, "%s", "Page not found");
	return;
}

void CSenderMgrDlg::web_manage_reboot_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	std::string sRebootEXE = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_REBOOT);
	LOG_WARNING( "Eseguito %s", sRebootEXE.c_str());
	int retcode = system(sRebootEXE.c_str());

	if (retcode != 0){
		std::string error_msg = "codice di errore " +  CStringUtil::to_string(errno);
		LOG_WARNING( "Ricevuta una richiesta di reboot: %s", error_msg.c_str() );
		web_show_xml_cmd_response(conn, "reboot", "0", error_msg.c_str());
		return;
	}
	LOG_WARNING( "Reboot completato");
	web_show_xml_cmd_response(conn, "reboot", "1", "");
	return;
}

void CSenderMgrDlg::web_manage_screen_capture_set_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	try
	{
		bool bSaveParams=false;
		std::string sValue = "";
		int v;

		std::string method(request_info->request_method);
		std::string postdata="";
		if (method == "POST") {
			postdata = web_get_postdata(conn);
		}
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "width");
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_WIDTH, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [width=%d] ", v);
						web_show_error_page(conn, string("Fallito il salvataggio del parametro [width]"), std::string("/"));
						return;
					}
				}
				g_config.m_nScreenCaptureWidth = v;
				LOG_NOTICE( "cambiato parametro [width=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [width=%s]", sValue.c_str());
				web_show_error_page(conn, string("eccezione nel parse del parametro [width]"), std::string("/"));
				return;
			}
		}else{
			LOG_ERROR( "parametro [width] mancante");
			web_show_error_page(conn, string("parametro [width] mancante"), std::string("/"));
			return;
		}

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "height");
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_HEIGHT, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [height=%d] ", v);
						web_show_error_page(conn, string("Fallito il salvataggio del parametro [height]"), std::string("/"));
						return;
					}
				}
				g_config.m_nScreenCaptureHeight = v;
				LOG_NOTICE( "cambiato parametro [height=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [height=%s]", sValue.c_str());
				web_show_error_page(conn, string("eccezione nel parse del parametro [height]"), std::string("/"));
				return;
			}
		}else{
			LOG_ERROR( "parametro [height] mancante");
			web_show_error_page(conn, string("parametro [height] mancante"), std::string("/"));
			return;
		}

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "bitrate");
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_BITRATE, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [bitrate=%d] ", v);
						web_show_error_page(conn, string("Fallito il salvataggio del parametro [bitrate]"), std::string("/"));
						return;
					}
				}
				g_config.m_nScreenCaptureBitrate = v;
				LOG_NOTICE( "cambiato parametro [bitrate=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [bitrate=%s]", sValue.c_str());
				web_show_error_page(conn, string("eccezione nel parse del parametro [bitrate]"), std::string("/"));
				return;
			}
		}else{
			LOG_ERROR( "parametro [bitrate] mancante");
			web_show_error_page(conn, string("parametro [bitrate] mancante"), std::string("/"));
			return;
		}

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "framerate");
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_FPS, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [framerate=%d] ", v);
						web_show_error_page(conn, string("Fallito il salvataggio del parametro [framerate]"), std::string("/"));
						return;
					}
				}
				g_config.m_nScreenCaptureFps = v;
				LOG_NOTICE( "cambiato parametro [framerate=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [framerate=%s]", sValue.c_str());
				web_show_error_page(conn, string("eccezione nel parse del parametro [framerate]"), std::string("/"));
				return;
			}
		}else{
			LOG_ERROR( "parametro [framerate] mancante");
			web_show_error_page(conn, string("parametro [framerate] mancante"), std::string("/"));
			return;
		}

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "gop");
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_GOP, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [gop=%d] ", v);
						web_show_error_page(conn, string("Fallito il salvataggio del parametro [gop]"), std::string("/"));
						return;
					}
				}
				g_config.m_nScreenCaptureGop = v;
				LOG_NOTICE( "cambiato parametro [gop=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [gop=%s]", sValue.c_str());
				web_show_error_page(conn, string("eccezione nel parse del parametro [gop]"), std::string("/"));
				return;
			}
		}else{
			LOG_ERROR( "parametro [gop] mancante");
			web_show_error_page(conn, string("parametro [gop] mancante"), std::string("/"));
			return;
		}

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "destPort");
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_DEST_VIDEO_PORT, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [destPort=%d] ", v);
						web_show_error_page(conn, string("Fallito il salvataggio del parametro [destPort]"), std::string("/"));
						return;
					}
				}
				g_config.m_nScreenCaptureDestVideoPort = v;
				LOG_NOTICE( "cambiato parametro [destPort=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [destPort=%s]", sValue.c_str());
				web_show_error_page(conn, string("eccezione nel parse del parametro [destPort]"), std::string("/"));
				return;
			}
		}else{
			LOG_ERROR( "parametro [destPort] mancante");
			web_show_error_page(conn, string("parametro [destPort] mancante"), std::string("/"));
			return;
		}

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "label");
		if(!g_config.SetString(CFG_LABEL, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [label=%s] ", sValue.c_str());
			web_show_error_page(conn, string("Fallito il salvataggio del parametro [label]"), std::string("/"));
			return;
		}
		g_config.m_sScreenCaptureLabel = sValue;
		LOG_NOTICE( "cambiato parametro [label=%s]", sValue.c_str());
/*
		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "agent");
		if ( !sValue.empty() ){
			if(!g_config.SetString(CFG_AGENT, sValue.c_str(), true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [agent=%s] ", sValue.c_str());
				web_show_error_page(conn, string("Fallito il salvataggio del parametro [agent]"), std::string("/"));
				return;
			}
			g_config.m_sScreenCaptureAgent = sValue;
			LOG_NOTICE( "cambiato parametro [agent=%s]", sValue.c_str());
		}else{
			LOG_ERROR( "parametro [agent] mancante");
			web_show_error_page(conn, string("parametro [agent] mancante"), std::string("/"));
			return;
		}

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "codec");
		if ( !sValue.empty() ){
			if(!g_config.SetString(CFG_CODEC, sValue.c_str(), true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [codec=%s] ", sValue.c_str());
				web_show_error_page(conn, string("Fallito il salvataggio del parametro [codec]"), std::string("/"));
				return;
			}
			g_config.m_sScreenCaptureCodec = sValue;
			LOG_NOTICE( "cambiato parametro [codec=%s]", sValue.c_str());
		}else{
			LOG_ERROR( "parametro [codec] mancante");
			web_show_error_page(conn, string("parametro [codec] mancante"), std::string("/"));
			return;
		}
*/
		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "profile");
		if ( !sValue.empty() ){
			g_config.SaveCurrentTemplate(sValue);
		}else{
			LOG_ERROR( "parametro [profile] mancante");
			web_show_error_page(conn, string("parametro [profile] mancante"), std::string("/"));
			return;
		}
		LOG_NOTICE( "cambiato parametro [TemplateName=%s]", sValue.c_str());

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "destAddress");
		if ( !sValue.empty() ){
			if(!g_config.SetString(CFG_DEST_ADDRESS, sValue.c_str(), true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [destAddress=%s] ", sValue.c_str());
				web_show_error_page(conn, string("Fallito il salvataggio del parametro [destAddress]"), std::string("/"));
				return;
			}
			g_config.m_sScreenCaptureDestAddress = sValue;
			g_config.m_bScreenCaptureStatic = true;
			LOG_NOTICE( "cambiato parametro [destAddress=%s]", sValue.c_str());
		}else{
			LOG_ERROR( "parametro [destAddress] mancante");
			web_show_error_page(conn, string("parametro [destAddress] mancante"), std::string("/"));
			return;
		}

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "sdp");
		if(!g_config.SetString(CFG_SDP, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [sdp=%s] ", sValue.c_str());
			web_show_error_page(conn, string("Fallito il salvataggio del parametro [sdp]"), std::string("/"));
			return;
		}
		g_config.m_sScreenCaptureSdp = sValue;
		LOG_NOTICE( "cambiato parametro [sdp=%s]", sValue.c_str());

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "ftpAddress");
		if(!g_config.SetString(CFG_FTP_ADDRESS, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [ftpAddress=%s] ", sValue.c_str());
			web_show_error_page(conn, string("Fallito il salvataggio del parametro [ftpAddress]"), std::string("/"));
			return;
		}
		g_config.m_sScreenCaptureFtpAddress = sValue;
		LOG_NOTICE( "cambiato parametro [ftpAddress=%s]", sValue.c_str());

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "ftpUser");
		if(!g_config.SetString(CFG_FTP_USER, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [ftpUser=%s] ", sValue.c_str());
			web_show_error_page(conn, string("Fallito il salvataggio del parametro [ftpUser]"), std::string("/"));
			return;
		}
		g_config.m_sScreenCaptureFtpUser = sValue;
		LOG_NOTICE( "cambiato parametro [ftpUser=%s]", sValue.c_str());

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "ftpPwd");
		if(!g_config.SetString(CFG_FTP_PWD, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [ftpPwd=%s] ", sValue.c_str());
			web_show_error_page(conn, string("Fallito il salvataggio del parametro [ftpPwd]"), std::string("/"));
			return;
		}
		g_config.m_sScreenCaptureFtpPwd = sValue;
		LOG_NOTICE( "cambiato parametro [ftpPwd=%s]", sValue.c_str());

		if(g_config.m_bScreenCaptureActive){
			if(m_pScreenCapture){
				StartScreenCaptureProcess();
				web_show_response_page(conn, std::string("Desktop sender:"), std::string("Sender aggiornato"), std::string("/"));
			}else{
				StartScreenCaptureProcess();
				web_show_response_page(conn, std::string("Desktop sender:"), std::string("Sender avviato"), std::string("/"));
			}
		}
		else{
			if(m_pScreenCapture){
				DeleteScreenCaptureProcess();
				web_show_response_page(conn, std::string("Desktop sender:"), std::string("Sender fermato e parametri aggiornati"), std::string("/"));
			}else{
				web_show_response_page(conn, std::string("Desktop sender:"), std::string("Parametri aggiornati"), std::string("/"));
			}
		}
		return;

	}catch(...)
	{
		LOG_ERROR( "Eccezione in <web_manage_screen_capture_set_request>");
		web_show_error_page(conn, string("Errore in <web_manage_screen_capture_set_request>"), std::string("/"));
		return;
	}
	return;
}



void CSenderMgrDlg::web_manage_stop_screen_capture_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	LOG_INFO( "web_manage_stop_screen_capture_request");
	bool bHtml=false;
	std::string next_page = std::string("/");
	std::string sValue = "";
	sValue = web_get_param(request_info, "response");
	if ( !sValue.empty() && (sValue == "html")){
		bHtml = true;
	}
	if(g_config.m_bScreenCaptureActive){
		g_config.SetInt(CFG_ACTIVE, 0, true);
		g_config.m_bScreenCaptureActive = false;
		DeleteScreenCaptureProcess();
		if(bHtml)
			web_show_response_page(conn, std::string("Desktop sender:"), std::string("Sender fermato"), next_page);
		else
			web_show_xml_cmd_response(conn, "stop_screen_capture", "1", "sender fermato");
	}else{
		if(bHtml)
			web_show_response_page(conn, std::string("Desktop sender:"), std::string("Sender gia' fermo"), next_page);
		else
			web_show_xml_cmd_response(conn, "stop_screen_capture", "1", "sender gia' fermo");
	}
	if(g_config.m_bScreenCaptureStatic==false){
		//se la sessione terminata e' transitoria, svuoto il destinatario
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);

		g_config.m_sScreenCaptureDestAddress = "";
		g_config.m_nScreenCaptureDestVideoPort = 0;

		//si sbloccano gli altri thread
		pthread_mutex_unlock(&m_mutex);
	}
	LoadFromResource( IDR_HTML_SENDERMGR_DIALOG );
}

void CSenderMgrDlg::web_manage_start_screen_capture_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	LOG_INFO( "web_manage_start_screen_capture_request");
	bool bHtml=false;
	std::string sValue = "";
	sValue = web_get_param(request_info, "response");
	if ( !sValue.empty() && (sValue == "html")){
		bHtml = true;
	}
	bool active = true;
	std::string next_page = std::string("/");
	if(!g_config.m_bScreenCaptureActive){
		g_config.m_bScreenCaptureActive = active;
		if(StartScreenCaptureProcess()){
			if(bHtml)
				web_show_response_page(conn, std::string("Desktop sender:"), std::string("Sender avviato"), next_page);
			else
				web_show_xml_cmd_response(conn, "start_screen_capture", "1", "sender avviato");
		}else{
			active = false;
			if(bHtml)
				web_show_error_page(conn, string("Desktop Sender NON avviato correttamente: rivedere i parametri di configurazione."), next_page);
			else
				web_show_xml_cmd_response(conn, "start_screen_capture", "0", "Desktop Sender NON avviato correttamente: rivedere i parametri di configurazione.");
		}
		g_config.SetInt(CFG_ACTIVE, (active?1:0), true);
		g_config.m_bScreenCaptureActive = active;
	}
	else{
		if(bHtml)
			web_show_error_page(conn, string("Impossibile avviare il sender"), next_page);
		else
			web_show_xml_cmd_response(conn, "start_screen_capture", "0", "Impossibile avviare il sender");
	}
	LoadFromResource( IDR_HTML_SENDERMGR_DIALOG );
}

void CSenderMgrDlg::web_manage_videomanager_notify_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if(!g_config.m_sAnywallManagerNotifyUrl.empty()){
		if(SendNotifyToVideomanager())
			web_show_response_page(conn, std::string("Sender:"), std::string("Notifica inviata ad Anywall"), std::string("/admin"));
		else{
			web_show_error_page(conn, std::string("Notifica NON inviata ad Anywall: rivedere i parametri di configurazione."), std::string("/admin"));
		}
	}
	else{
		web_manage_admin_request(conn, request_info);
	}
}


void CSenderMgrDlg::web_manage_encalive_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	char uuid[128];
	if(request_info->query_string)
	{
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "uuid", uuid, sizeof(uuid)) == -1)
			web_show_xml_cmd_response(conn, "encalive", "0", "uuid parameter not found");
		else{
			mg_printf(conn, "HTTP/1.1 200 OK\r\n");
			mg_printf(conn, "Content-Type: text/xml\r\n");
			mg_printf(conn, "Cache: no-cache\r\n\r\n");
			mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");

			if((uuid == g_config.m_sScreenCaptureUuid)&&(g_config.m_bScreenCaptureActive)){
				mg_printf(conn, "<module>");
				mg_printf(conn, "<uuid>%s</uuid>", uuid);
				mg_printf(conn, "</module>");
			}else{
				mg_printf(conn, "<error>");
				mg_printf(conn, "<message>Impossibile trovare il codificatore con uuid %s</message>", uuid);
				mg_printf(conn, "<value>1</value>");
				mg_printf(conn, "</error>");
			}
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "encalive", "0", "none parameter found");
	return;
}



void CSenderMgrDlg::web_manage_restart_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	LOG_WARNING( "Riavvio applicazione");
	web_show_xml_cmd_response(conn, "restart", "1", "");
	PostMessage(WM_RESTART_APP, 0, 0);

}
void CSenderMgrDlg::web_manage_exit_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	int nTimeExit;
	char value[128];
	if(request_info->query_string)
	{
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "value", value, sizeof(value)) == -1)
			web_show_xml_cmd_response(conn, "exit", "0", "value parameter not found");
		else{
			LOG_WARNING( "Ricevuta una richiesta di exit" );
			try
			{
				nTimeExit = atoi(value);
				if (nTimeExit == -1) {
					//il valore -1 forza l'azione
				}else{
					int nTimeNow  = (int) (time(NULL));
					if (nTimeExit + 120 < nTimeNow){
						//se il comando e' piu' vecchio di 2 minuti
						LOG_WARNING( "comando di exit scaduto");
						web_show_xml_cmd_response(conn, "exit", "0", "comando di exit scaduto");
						return;
					}
				}
				LOG_WARNING( "Comandata una exit");		
				web_show_xml_cmd_response(conn, "exit", "1", "");
				PostMessage(WM_EXIT_APP, 0, 0);
				return;
			}
			catch(...)
			{
				web_show_xml_cmd_response(conn, "exit", "0", "exception on value atoi");
				LOG_WARNING( "Eccezione in atoi(%s)", value );
			}
		}
	}
	else
		web_show_xml_cmd_response(conn, "exit", "0", "none parameter found");
	return;
}

void CSenderMgrDlg::web_manage_check_update_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	int nTimeExit;
	char value[128];
	if(request_info->query_string)
	{
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "value", value, sizeof(value)) == -1)
			web_show_xml_cmd_response(conn, "check_update", "0", "value parameter not found");
		else{
			LOG_WARNING( "Ricevuta una richiesta di check_update" );
			try
			{
				nTimeExit = atoi(value);
				if (nTimeExit == -1) {
					//il valore -1 forza l'azione
				}else{
					int nTimeNow  = (int) (time(NULL));
					if (nTimeExit + 120 < nTimeNow){
						//se il comando e' piu' vecchio di 2 minuti
						LOG_WARNING( "comando di check_update scaduto");
						web_show_xml_cmd_response(conn, "check_update", "0", "comando di check_update scaduto");
						return;
					}
				}
/*
				std::string sCheckUpdateEXE = std::string("start ") + g_config.m_sCheckUpdatePath;  
				m_logger.LOG_WARNING( "Eseguo %s", sCheckUpdateEXE.c_str());
				int retcode = system(sCheckUpdateEXE.c_str());
				if (retcode != 0){
					std::string error_msg = "codice di errore " +  to_string(retcode);
					LOG_WARNING( "Ricevuta una richiesta di check_update: %s", error_msg.c_str() );
					goto send_answer;
				}
*/
				HINSTANCE hInstance = ShellExecute( NULL, "open", g_config.m_sCheckUpdatePath.c_str(), NULL, NULL, SW_SHOWNORMAL );
				if((int)hInstance < 32 ){
					std::string error_msg = "codice di errore " +  CStringUtil::to_string((int)hInstance);
					LOG_WARNING( "Ricevuta una richiesta di check_update: %s", error_msg.c_str() );
					web_show_xml_cmd_response(conn, "check_update", "0", error_msg.c_str());
					return;
				}
				LOG_DEBUG( "Richiesta di check_update eseguita" );
				web_show_xml_cmd_response(conn, "check_update", "1", "");
				return;
			}
			catch(...)
			{
				web_show_xml_cmd_response(conn, "check_update", "0", "exception on value atoi");
				LOG_WARNING( "Eccezione in atoi(%s)", value );
			}
		}
	}
	else
		web_show_xml_cmd_response(conn, "check_update", "0", "none parameter found");
	return;
}

void CSenderMgrDlg::web_manage_unitinfo_request(struct mg_connection *conn, const struct mg_request_info *request_info){ 
	mg_printf(conn, "HTTP/1.1 200 OK\r\n");
	mg_printf(conn, "Connection: close\r\n");
    mg_printf(conn, "Content-Type: text/xml\r\n");
	mg_printf(conn, "Cache: no-cache\r\n\r\n");
	std::string xml = GetUnitinfo();
	mg_write(conn, xml.c_str(), xml.size());
	return;
}

void CSenderMgrDlg::web_manage_heartbeat_request(struct mg_connection *conn, const struct mg_request_info *request_info){
	string sHbtMsg;
	string status="", error="";
	int result=0;
	if(request_info->query_string)
	{
		sHbtMsg = web_get_param(request_info, "msg");
		if ( sHbtMsg.empty() ) {
			LOG_WARNING( "Ricevuta una richiesta di heartbeat senza il parametro 'msg'");
			error = "Specificare msg";
			status = "error";
		}else{
			try{		
				//si bloccano gli altri thread
				pthread_mutex_lock(&m_mutex);

				if (m_pScreenCapture == NULL){
					error = "sender non attivo";
					status = "inactive";
				}else{
					if(m_pScreenCapture->Heartbeat(sHbtMsg)){
						error = "";
						status = "active";
						result = 1;
					}else{
						error = "heartbeat non trovato";
						status = "inactive";
						result = 0;
					}
				}
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
			}catch(...)
			{
				LOG_WARNING( "Eccezione in web_manage_heartbeat_request");
				error = "Errore in <heartbeat>";
				status = "error";
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
			}
		}
	}
	else{
		error = "none parameter found";
		status = "error";
		result = 0;
	}

	mg_printf(conn, "HTTP/1.1 200 OK\r\n");
	mg_printf(conn, "Connection: close\r\n");
    mg_printf(conn, "Content-Type: text/xml\r\n");
	mg_printf(conn, "Cache: no-cache\r\n\r\n");
    mg_printf(conn,  "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n");
	mg_printf(conn,  "<unit>\r\n");
	mg_printf(conn,  "<module>\r\n");
	mg_printf(conn,  "<type>sender</type>\r\n");
	mg_printf(conn,  "<agent>%s</agent>\r\n", APPLICATION_NAME);
	mg_printf(conn,  "<protocol>%s</protocol>\r\n", PROTOCOL);
	mg_printf(conn,  "<version>%s</version>\r\n", g_config.GetAppVersion());
	mg_printf(conn, "<result>%d</result>", result);
	mg_printf(conn, "<status>%s</status>", status.c_str());
	mg_printf(conn, "<error>%s</error>", error.c_str());
	mg_printf(conn,  "<uptime>%d</uptime>\r\n", GetUptime());
	mg_printf(conn,  "</module>\r\n");
	mg_printf(conn,  "</unit>\r\n");

	return;
}

void CSenderMgrDlg::web_manage_sdp_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if(m_pScreenCapture == NULL){
//		web_show_xml_cmd_response(conn, "web_manage_sdp_request", "0", "none parameter found");
		return;
	}
	std::string sdp = m_pScreenCapture->GetSdpText();
	mg_printf(conn, "HTTP/1.1 200 OK\r\n");
	mg_printf(conn, "Cache: no-cache\r\n");
	mg_printf(conn, "Expires: 0\r\n");
	mg_printf(conn, "Cache-Control: no-store, no-cache, private, must-revalidate\r\n");
	mg_printf(conn, "Pragma: no-cache\r\n");
	mg_printf(conn, "Accept-Ranges: bytes\r\n");
	mg_printf(conn, "Content-Type: application/sdp\r\n");
//	mg_printf(conn, "Connection: close\r\n\r\n");
	mg_printf(conn, "\r\n");
	LOG_PARANOIC(sdp.c_str());
	mg_write(conn, sdp.c_str(), sdp.size());
	return;
}

void CSenderMgrDlg::web_manage_start_stream_session_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	try
	{
#ifdef PBLICENSE_LIB
		if(g_config.m_bLicenseVerified == false){
			g_config.m_bScreenCaptureActive = false;

			CString msg;
			if(g_config.m_bLicenseValid == false)
				msg.Format("%s", CString(MAKEINTRESOURCE(IDS_MSGTXT_START_ANYWALL_NOT_VALID)));
			else{
				CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_START_ANYWALL_NOT_VERIFIED));  
				msg.FormatMessage(csFormat, g_config.m_sLicenseStatusMsg.c_str());
			}
			web_show_xml_cmd_response(conn, "start_stream_session", "0", std::string(msg));
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
			CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_START)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
			return;
		}
#endif

		bool bSaveParams=false;
		std::string sValue = "";
		int v;

		std::string method(request_info->request_method);
		std::string postdata="";
		if (method == "POST") {
			postdata = web_get_postdata(conn);
		}

		bool bstatic = false;
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "static");
		bstatic = ( !sValue.empty() && (sValue == "1"));
		g_config.m_bScreenCaptureStatic = bstatic;

		std::string hbt_msg = web_get_param(request_info->query_string, postdata.c_str(), "hbt_msg");

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "destPort");
		if ( !sValue.empty() && (sValue != "$VIDEOPORT$") && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){

					if(bstatic){
						if(!g_config.SetInt(CFG_DEST_VIDEO_PORT, v, true)){
							LOG_ERROR( "fallito il salvataggio del parametro [destPort=%d] ", v);
							web_show_xml_cmd_response(conn, "start_stream_session", "0", "Fallito il salvataggio del parametro [destPort]");
							return;
						}
					}

					LOG_NOTICE( "cambiato parametro [destPort=%d]", v);
					g_config.m_nScreenCaptureDestVideoPort = v;
				}
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [destPort=%s]", sValue.c_str());
				web_show_xml_cmd_response(conn, "start_stream_session", "0", "eccezione nel parse del parametro [destPort]");
				return;
			}
		}else{
			LOG_ERROR( "parametro [destPort] mancante");
			web_show_xml_cmd_response(conn, "start_stream_session", "0", "parametro [destPort] mancante");
			return;
		}


		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "destAddress");
		if ( !sValue.empty() && (sValue != "$VIDEOADDR$")){
			if(bstatic){
				if(!g_config.SetString(CFG_DEST_ADDRESS, sValue.c_str(), true)){
					LOG_NOTICE( "fallito il salvataggio del parametro [destAddress=%s] ", sValue.c_str());
					web_show_xml_cmd_response(conn, "start_stream_session", "0", "Fallito il salvataggio del parametro [destAddress]");
					return;
				}
			}

			g_config.m_sScreenCaptureDestAddress = sValue;
			LOG_NOTICE( "cambiato parametro [destAddress=%s]", sValue.c_str());
		}else{
			LOG_ERROR( "parametro [destAddress] mancante");
			web_show_xml_cmd_response(conn, "start_stream_session", "0", "parametro [destAddress] mancante");
			return;
		}

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "key");
		if ( !sValue.empty() && (sValue != "$KEY$")){
			if(!g_config.SetString(CFG_ANYWALLMANAGER_USER_KEY, sValue.c_str(), true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [user_key=%s] ", sValue.c_str());
				web_show_xml_cmd_response(conn, "start_stream_session", "0", "Fallito il salvataggio del parametro [user_key]");
				return;
			}
			g_config.m_sAnywallManagerUserKey = sValue;
			LOG_NOTICE( "cambiato parametro [user_key=%s]", sValue.c_str());
		}

		sValue="";
		sValue = web_get_param(request_info->query_string, postdata.c_str(), "user");
		if ( !sValue.empty() && (sValue != "$USER$")){
			if(!g_config.SetString(CFG_ANYWALLMANAGER_USER, sValue.c_str(), true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [user=%s] ", sValue.c_str());
				web_show_xml_cmd_response(conn, "start_stream_session", "0", "Fallito il salvataggio del parametro [user]");
				return;
			}
			g_config.m_sAnywallManagerUser = sValue;
			LOG_NOTICE( "cambiato parametro [user=%s]", sValue.c_str());
		}

		if(!g_config.m_bScreenCaptureActive){
			if(bstatic)
				g_config.SetInt(CFG_ACTIVE, 1, true);
			g_config.m_bScreenCaptureActive = true;
		}

		StartScreenCaptureProcess(hbt_msg);
		web_show_xml_cmd_response(conn, "start_stream_session", "1", "sender avviato");
		LoadFromResource( IDR_HTML_SENDERMGR_DIALOG );
	}catch(...)
	{
		LOG_ERROR( "Eccezione in <web_manage_start_stream_session_request>");
		web_show_xml_cmd_response(conn, "start_stream_session", "0", "Errore in <web_manage_start_stream_session_request>");
		return;
	}
	return;
}


void CSenderMgrDlg::web_manage_anywall_redirect_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
#ifdef PBLICENSE_LIB
	if(g_config.m_bLicenseVerified == false){
		mg_printf(conn, "%s", "HTTP/1.1 404 Not Found\r\n");
		mg_printf(conn, "%s", "Content-Type: text/plain\r\n\r\n");
		mg_printf(conn, "%s", "Error 404: Not Found ");
		mg_printf(conn, "%s", "Page not found");
		return;
	}
#endif

	if(g_config.m_sAnywallManagerSendStreamUrl.empty()){
		mg_printf(conn, "%s", "HTTP/1.1 404 Not Found\r\n");
		mg_printf(conn, "%s", "Content-Type: text/plain\r\n\r\n");
		mg_printf(conn, "%s", "Error 404: Not Found ");
		mg_printf(conn, "%s", "Page not found");
		return;
	}

	CString sUrlBase;
	sUrlBase.Format("http://%s:%d/", g_config.m_sSenderAddress.c_str(), g_config.m_nWebPort);

	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

   mg_printf(conn, "HTTP/1.1 200 OK\r\n");
	mg_printf(conn, "Connection: close\r\n");
    mg_printf(conn, "Content-Type: text/html\r\n");
	mg_printf(conn, "Cache: no-cache\r\n\r\n");

	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n<title>%s</title>\n", g_config.m_sAnywallManagerSendStreamUrl.c_str());
	mg_printf(conn, "<STYLE>\n");
	mg_printf(conn, ".thebody {\n");
	mg_printf(conn, "font-family: Verdana, Arial, Helvetica, sans-serif, Trebuchet MS; font-size: 100%%; color: #CCCED3;\n");
	mg_printf(conn, "		margin:0px 0px 0px 0px;\n");
	mg_printf(conn, "		padding:0px 0px 0px 0px;\n");
	mg_printf(conn, "		background-color:#202841;\n");
	mg_printf(conn, "		overflow: hidden;\n");
	mg_printf(conn, "		vertical-align: middle; \n");
	mg_printf(conn, "		zoom:100%%;\n");
	mg_printf(conn, "		TEXT-DECORATION: none;\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</STYLE>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='../favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='../favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<script type='text/javascript'>\n");
	mg_printf(conn, "function redirecttopage() {\n");
	mg_printf(conn, "  document.getElementById('theform').submit();\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<body class='thebody' onload='redirecttopage();'>\n");

	mg_printf(conn, "	<table border='0' width='100%%'>\n");
	mg_printf(conn, "		<tr style='height:50%%'><td align='center'>&nbsp;</td></tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center'>\n");
	mg_printf(conn, "				<img src='../img/progress.gif' valign='middle' widthzz='100%%' heightzz='100%%' >\r\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center'>\n");
	mg_printf(conn, "				<H1>%s</H1>\r\n", CString(MAKEINTRESOURCE(IDS_WAIT)));
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr style='height:50%%'><td align='center'>&nbsp;</td></tr>\n");
	mg_printf(conn, "	</table>\n");


	CString hbt_msg;
	hbt_msg.Format("hbt-%s-%d", g_config.m_sUuid.c_str(), time(NULL));
	CString anywall_urlbase = g_config.m_sAnywallManagerSendStreamUrl.c_str();
	anywall_urlbase.Format("%s?idx=%ld", g_config.m_sAnywallManagerSendStreamUrl.c_str(), time(NULL));
	LOG_VERBOSE("urlbase: %s", anywall_urlbase);
	CString hbt_url;
	hbt_url.Format("http://%s:%d/heartbeat?msg=%s", g_config.m_sSenderAddress.c_str(), g_config.m_nWebPort, hbt_msg);
	LOG_VERBOSE("sender: %s", g_config.m_sSenderAddress.c_str());
	LOG_VERBOSE("hbt_url: %s", hbt_url);
	LOG_VERBOSE("user: %s", g_config.m_sAnywallManagerUser.c_str());
	LOG_VERBOSE("key: %s", g_config.m_sAnywallManagerUserKey.c_str());
	CString callback_url;
	callback_url.Format("http://%s:%d/start_stream_session?static=0&hbt_msg=%s&destAddress=$VIDEOADDR$&destPort=$VIDEOPORT$&user=%s&key=%s", g_config.m_sSenderAddress.c_str(), g_config.m_nWebPort, hbt_msg, (g_config.m_sAnywallManagerUser.empty() ? "$USER$" : g_config.m_sAnywallManagerUser.c_str()), (g_config.m_sAnywallManagerUserKey.empty() ? "$KEY$" : g_config.m_sAnywallManagerUserKey.c_str()));
	LOG_VERBOSE("callback_url: %s", callback_url);


	std::string method = "GET";
//	std::string method = "POST";
	if((g_config.m_sAnywallManagerSendStreamMethod == "GET")||(g_config.m_sAnywallManagerSendStreamMethod == "POST"))
		method = g_config.m_sAnywallManagerSendStreamMethod;

	LOG_DEBUG("redirigo la pagina in %s a: %s", method.c_str(), anywall_urlbase);
	mg_printf(conn, "	<div style='display:none;background-color:#808080;border:none;' >\r\n");
	mg_printf(conn, "		<form id=\"theform\" method=\"%s\" action=\"%s\">\n", method.c_str(), anywall_urlbase);
	mg_printf(conn, "			<input type=\"hidden\" name=\"sender\" value=\"%s\"/>\n", g_config.m_sSenderAddress.c_str());
	if(!g_config.m_sSenderAddress.empty())
		mg_printf(conn, "			<input type=\"hidden\" name=\"key\" value=\"%s\"/>\n", g_config.m_sAnywallManagerUserKey.c_str());
	mg_printf(conn, "			<input type=\"hidden\" name=\"hbt_url\" value=\"%s\"/>\n", hbt_url);
	mg_printf(conn, "			<input type=\"hidden\" name=\"callback_url\" value=\"%s\"/>\n", callback_url);
	mg_printf(conn, "			<input type=\"submit\" id=\"submitButton\" />\n");
	mg_printf(conn, "		</form>\n");
	mg_printf(conn, "	</div>\r\n");



	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);
}




std::string CSenderMgrDlg::FindWebAddress(void)
{
#ifdef WIN32
	// Get the local hostname
	char szHostName[255];
	gethostname(szHostName, 255);
	struct hostent *host_entry;
	host_entry=gethostbyname(szHostName);
	return std::string( inet_ntoa (*(struct in_addr *)*host_entry->h_addr_list) );
#endif 
	return std::string("");
}

void CSenderMgrDlg::OnDestroy()
{
	CDHtmlDialog::OnDestroy();
	m_pphtmlDoc=NULL;

	// TODO: aggiungere qui il codice per la gestione dei messaggi.
	if(m_web_ctx)
	{
		LOG_INFO( "remove web context (mg_stop)..");
		mg_stop(m_web_ctx);
		m_web_ctx = NULL;
	}
	try{
		if (m_pScreenCapture != NULL){	
			LOG_INFO( "remove screen capture..");
			SAFE_DELETE(m_pScreenCapture);    
		}
	}catch(...){
		LOG_ERROR( "Eccezione nella distruzione dello ScreenCapture");
	}
	CURL_stop();
	
	pthread_mutex_destroy(&m_mutex);

}



void CSenderMgrDlg::KillApplication(std::string app)
{
	std::string sKillEXE = g_config.m_sHomeDir + std::string(BIN_SUBDIR) + std::string(EXE_KILL);
	sKillEXE += std::string(" /IM ") + app + std::string(" /F >nul 2>&1");   \
	LOG_DEBUG( "Eseguo %s", sKillEXE.c_str());
	int retcode = ::system(sKillEXE.c_str());
	LOG_DEBUG( "Eseguito comando <%s>. Ricevuta risposta %d", sKillEXE.c_str(), retcode);
}

void CSenderMgrDlg::DeleteScreenCaptureProcess(){
	try{
		if (m_pScreenCapture != NULL){	
			LOG_VERBOSE( "DeleteScreenCaptureProcess");
			SAFE_DELETE(m_pScreenCapture);
			m_pScreenCapture=NULL;
		}
	}catch(...){
		LOG_ERROR( "Eccezione nella distruzione dello ScreenCapture");
	}
}

bool CSenderMgrDlg::StartScreenCaptureProcess(std::string hbt_msg)
{
	if(g_config.m_bScreenCaptureActive == false){
		LOG_ERROR( "Impossibile avviare lo ScreenCapture: non attivo");
		return false;
	}
	if(g_config.m_sScreenCaptureDshowFilter.empty()){
		LOG_ERROR( "Impossibile avviare lo ScreenCapture: filtro direct show non inizializzato");
		return false;
	}
	if(g_config.m_sScreenCaptureDestAddress.empty()){
		LOG_ERROR( "Impossibile avviare lo ScreenCapture: indirizzo di destinazione non inizializzato");
		return false;
	}
	if(g_config.m_nScreenCaptureDestVideoPort <= 0){
		LOG_ERROR( "Impossibile avviare lo ScreenCapture: porta di destinazione non inizializzata");
		return false;
	}

	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if (!(AllocaScreenCaptureProcess())){
		LOG_ERROR( "Impossibile avviare lo ScreenCapture: processo non allocato");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return false;
	}

	if(!hbt_msg.empty())
		m_pScreenCapture->SetHbtMsg(hbt_msg);

	if (!(m_pScreenCapture->StartScreenCapture())){
		LOG_WARNING( "errore nell'avvio dello ScreenCapture");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return false;
	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);
	return true;
}



bool CSenderMgrDlg::AllocaScreenCaptureProcess()
{
	DeleteScreenCaptureProcess();
	
	m_pScreenCapture = new CScreenCapture(this);
	return true;
}




std::string CSenderMgrDlg::web_get_postdata(struct mg_connection *conn, int maxBytes)
{
	try{
		std::string postdata="";
		//reading the post data that comes in
		int bytes = 0;
		char buffer[1000];
		while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
			postdata = postdata.append(buffer, bytes);
			if(postdata.length()>maxBytes){
				LOG_WARNING( "Ricevuta una richiesta con troppi bytes in POST");
				return std::string("");
			}
		}
		if ( !postdata.empty()) {
			//trim trailing spaces
			postdata.erase(postdata.find_last_not_of("\n\r\t")+1);
			if ( !postdata.empty())
				LOG_VERBOSE( "POST <%s> ", postdata.c_str());
		}

		return postdata;
	}catch(...)
	{
		LOG_ERROR( "Eccezione in web_get_postdata");
		return std::string("");
	}
}

std::string CSenderMgrDlg::web_get_param(const struct mg_request_info *request_info, const char *paramName, const int paramLenght)
{
	if((paramName==NULL)||(strlen(paramName)<=0))
		return std::string("");
	char* sParamValue;
	std::string ret = "";
	if(request_info->query_string)
	{
		sParamValue = (char *)malloc(paramLenght+1);
		memset(sParamValue, 0x00, paramLenght+1);
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), paramName, sParamValue, paramLenght) != -1){
			ret = std::string(sParamValue);
		}
		free(sParamValue);
	}
	return ret;
}

std::string CSenderMgrDlg::web_get_param(const char *query_string, const char *post_data, const char *paramName)
{
	if((paramName==NULL)||(strlen(paramName)<=0))
		return std::string("");
	char* sParamValue = NULL;
	std::string ret = "";
	//prima si cerca nella query_string
	if((query_string!=NULL)&&(strlen(query_string)>0))
	{
		sParamValue = (char *)malloc(strlen(query_string)+1);
		memset(sParamValue, 0x00, strlen(query_string)+1);
		if(mg_get_var(query_string, strlen(query_string), paramName, sParamValue, strlen(query_string)) != -1){
			ret = std::string(sParamValue);
		}
		free(sParamValue);
	}
	//poi nei dati di POST, se ci sono
	if(strlen(ret.c_str()) <= 0)
	{
		if((post_data!=NULL)&&(strlen(post_data)>0))
		{
			sParamValue = (char *)malloc(strlen(post_data)+1);
			memset(sParamValue, 0x00, strlen(post_data)+1);
			if(mg_get_var(post_data, strlen(post_data), paramName, sParamValue, strlen(post_data)) != -1){
				ret = std::string(sParamValue);
			}
			free(sParamValue);
		}
	}
	return ret;
}

void CSenderMgrDlg::web_show_error_page(struct mg_connection *conn, std::string msg, std::string nextPage)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n\r\n");

	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<title>Sender %s</title>\n", g_config.m_sSenderAddress.c_str());
	mg_printf(conn, "<link type='text/css' rel='stylesheet' href='css/style.css' />\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<SCRIPT language=javascript>\n");
	mg_printf(conn, "function goToNextPage() {\n");
	if(!nextPage.empty()){
		mg_printf(conn, "	try{window.location.href = '%s';}catch(e){}\n", nextPage.c_str());
	}
	mg_printf(conn, "}\n");
	mg_printf(conn, "</SCRIPT>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "<script>\n");
	mg_printf(conn, "<!--\n");
	mg_printf(conn, "   setTimeout(\"goToNextPage();\", 5000);\n");
	mg_printf(conn, "-->\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "	<table border='0'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='left'>\n");
	mg_printf(conn, "				<form action='/' method='get'>\n");
	mg_printf(conn, "					<input type='submit' value='HomePage'>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "			<td>&nbsp;</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> ERRORE: </td>\n");
	mg_printf(conn, "			<td>%s</td>\n", msg.c_str());
	mg_printf(conn, "		</tr>\n");
	if(!nextPage.empty()){
		mg_printf(conn, "		<tr><td colspan=2 align=center><BR></td></tr>\n");
		mg_printf(conn, "		<tr><td colspan=2 align=center>Se la pagina non e' rediretta entro 5 sec. premere 'Indietro'.</td></tr>\n");
		mg_printf(conn, "		<tr><td colspan=2 align=center><BR></td></tr>\n");
		mg_printf(conn, "		<tr>\n");
		mg_printf(conn, "			<td colspan=2 align=center>\n");
		mg_printf(conn, "				<form action='%s' method='get'>\n", nextPage.c_str());
		mg_printf(conn, "					<input type='submit' value='Indietro'>\n");
		mg_printf(conn, "				</form>\n");
		mg_printf(conn, "			</td>\n");
		mg_printf(conn, "		</tr>\n");
	}
	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

void CSenderMgrDlg::web_show_response_page(struct mg_connection *conn, std::string title, std::string msg, std::string nextPage)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n\r\n");

	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<title>Sender %s</title>\n", g_config.m_sSenderAddress.c_str());
	mg_printf(conn, "<link type='text/css' rel='stylesheet' href='css/style.css' />\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<SCRIPT language=javascript>\n");
	mg_printf(conn, "function goToNextPage() {\n");
	if(!nextPage.empty()){
		mg_printf(conn, "	try{window.location.href = '%s';}catch(e){}\n", nextPage.c_str());
	}
	mg_printf(conn, "}\n");
	mg_printf(conn, "</SCRIPT>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "<script>\n");
	mg_printf(conn, "<!--\n");
	mg_printf(conn, "   setTimeout(\"goToNextPage();\", 5000);\n");
	mg_printf(conn, "-->\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "	<table border='0'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='left'>\n");
	mg_printf(conn, "				<form action='/' method='get'>\n");
	mg_printf(conn, "					<input type='submit' value='HomePage'>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "			<td>&nbsp;</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> %s </td>\n", title.c_str());
	mg_printf(conn, "			<td>%s</td>\n", msg.c_str());
	mg_printf(conn, "		</tr>\n");
	if(!nextPage.empty()){
		mg_printf(conn, "		<tr><td colspan=2 align=center><BR></td></tr>\n");
		mg_printf(conn, "		<tr><td colspan=2 align=center>Se la pagina non e' rediretta entro 6 sec. premere 'Indietro'.</td></tr>\n");
		mg_printf(conn, "		<tr><td colspan=2 align=center><BR></td></tr>\n");
		mg_printf(conn, "		<tr>\n");
		mg_printf(conn, "			<td colspan=2 align=center>\n");
		mg_printf(conn, "				<form action='%s' method='get'>\n", nextPage.c_str());
		mg_printf(conn, "					<input type='submit' value='Indietro'>\n");
		mg_printf(conn, "				</form>\n");
		mg_printf(conn, "			</td>\n");
		mg_printf(conn, "		</tr>\n");
	}
	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

bool CSenderMgrDlg::SendNotifyToVideomanager(){
	if(g_config.m_sAnywallManagerNotifyUrl.empty())
		return false;

	std::string sUrl;
//	sUrl = g_config.m_sAnywallManagerNotifyUrl + string("/notify");
	sUrl = g_config.m_sAnywallManagerNotifyUrl;
	std::string xml = string("unitinfo=");
	xml += GetUnitinfo();
	return OpenUrlPost(sUrl, xml, NULL);
}

std::string CSenderMgrDlg::GetUnitinfo(){ 
	ostringstream xml;
	ostringstream os1;
	std::string sUrlBase;
	os1 << "http://" << g_config.m_sSenderAddress << ":" << g_config.m_nWebPort << "/";
	sUrlBase = os1.str();
	std::string info="";
    xml <<  "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n";
	xml << "<unit>\r\n";
	xml <<  "<module>\r\n";
	xml <<  "<type>sender</type>\r\n";
	xml << "<agent>" << APPLICATION_NAME << "</agent>\r\n";
	xml <<  "<protocol>" << PROTOCOL << "</protocol>\r\n";
	xml <<  "<version>" << g_config.GetAppVersion() << "</version>\r\n";
	xml <<  "<status>active</status>\r\n";
	xml <<  "<uptime>" << GetUptime() << "</uptime>\r\n";
	xml <<  "</module>\r\n";

	if((g_config.m_bScreenCaptureActive)&&(m_pScreenCapture != NULL)){
		xml << "<module>\r\n";
		xml << "<uuid>" << g_config.m_sScreenCaptureUuid << "</uuid> \r\n";
		xml << "<type>encoder</type> \r\n";
		xml <<  "<agent>" << g_config.m_sScreenCaptureAgent << "</agent> \r\n";
		xml <<  "<protocol>" << PROTOCOL << "</protocol>\r\n";
		xml <<  "<location>local</location> \r\n";
		xml <<  "<address>" << g_config.m_sSenderAddress << "</address> \r\n";
		xml <<  "<port>" << g_config.m_nWebPort << "</port>\r\n";
		xml <<  "<id>" << SCREEN_CAPTURE_ID << "</id> \r\n";
		xml <<  "<version>" << g_config.GetAppVersion() << "</version>\r\n";
		if(m_pScreenCapture)
			xml <<  "<uptime>" << m_pScreenCapture->GetUptime() << "</uptime>\r\n";
		else
			xml <<  "<uptime>" << GetUptime() << "</uptime>\r\n";
		xml << "<alivecmd>" << sUrlBase << "encalive?uuid=" << g_config.m_sScreenCaptureUuid << "</alivecmd> \r\n";
		xml <<  "<setcmd>" << sUrlBase << "sencset?</setcmd> \r\n";
		xml <<  "<camtype/> \r\n";
		xml <<  "<ptstatus>not available</ptstatus> \r\n";
		xml <<  "<media>" << ((g_config.m_sScreenCaptureAgent == AGENT_RTP_UNICAST)?"unicast":"multicast") << "</media> \r\n";
		xml <<  "<videoaddr>" << g_config.m_sScreenCaptureDestAddress << "</videoaddr> \r\n";
		xml <<  "<videoport>" << g_config.m_nScreenCaptureDestVideoPort << "</videoport> \r\n";
		xml <<  "<sdp>" << g_config.m_sScreenCaptureSdp << "</sdp> \r\n";
		if((g_config.m_sScreenCaptureAgent == AGENT_UDP_MULTICAST)||
		   (g_config.m_sScreenCaptureFtpAddress.empty())){
			xml <<  "<dss>" << g_config.m_sSenderAddress << "</dss> \r\n";
		}else{
			xml <<  "<dss>" << g_config.m_sScreenCaptureFtpAddress << "</dss> \r\n";
		}
		xml <<  "<status>active</status> \r\n";
		xml <<  "<maxcameras>1</maxcameras> \r\n";
		xml <<  "<inputcamera>1</inputcamera> \r\n";
		xml <<  "<contrast max=\"100\" min=\"0\">50</contrast> \r\n";
		xml <<  "<brightness max=\"100\" min=\"0\">50</brightness> \r\n";
		xml <<  "<saturation max=\"100\" min=\"0\">50</saturation> \r\n";
		xml <<  "<hue max=\"100\" min=\"0\">50</hue> \r\n";
		xml <<  "<bitrate>" << g_config.m_nScreenCaptureBitrate << "</bitrate> \r\n";
		xml <<  "<framerate>" << g_config.m_nScreenCaptureFps << "</framerate> \r\n";
		std::string text = utf8_encode(g_config.m_sScreenCaptureLabel);
		xml <<  "<videotext>" << text << "</videotext> \r\n";
		xml <<  "<codec>" <<g_config.m_sScreenCaptureCodec  << "</codec> \r\n";
		xml <<  "<frame_w>" << g_config.m_nScreenCaptureWidth << "</frame_w> \r\n";
		xml <<  "<frame_h>" << g_config.m_nScreenCaptureHeight << "</frame_h> \r\n";
		xml <<  "<gop>" << g_config.m_nScreenCaptureGop << "</gop> \r\n";
		xml <<  "<videosignal>present</videosignal>\r\n";
		xml <<  "</module>\r\n";

	}

	xml <<  "</unit>\r\n";
	return xml.str();
}

int CSenderMgrDlg::GetUptime(){
	if (m_timeStart == 0) {
		return 0;
	}
	time_t now = time(NULL);
	return (now - m_timeStart);
}

LRESULT CSenderMgrDlg::OnMsgExitApp( WPARAM wParam, LPARAM lParam ) 
{
	LOG_INFO( "Exit from application" );

	OnCancel();
	return 0;
}


LRESULT CSenderMgrDlg::OnMsgRestartApp( WPARAM wParam, LPARAM lParam ) 
{
	LOG_INFO( "Exit from application" );

	OnOK();
	return 0;
}

LRESULT CSenderMgrDlg::OnMsgStopSender( WPARAM wParam, LPARAM lParam ) 
{
	LOG_INFO("OnMsgStopSender");
	if(g_config.m_bScreenCaptureActive){
		g_config.SetInt(CFG_ACTIVE, 0, true);
		g_config.m_bScreenCaptureActive = false;
		if(g_config.m_bScreenCaptureStatic==false){
			g_config.m_sScreenCaptureDestAddress = "";
			g_config.m_nScreenCaptureDestVideoPort = 0;
		}
	}
	return 0;
}




const CString CSenderMgrDlg::GetSystemErrorMessage(DWORD dwError)
{
	CString strError;
	LPTSTR lpBuffer;

	if(!FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
			NULL,  dwError,
			MAKELANGID(LANG_NEUTRAL, SUBLANG_SYS_DEFAULT),
			(LPTSTR) &lpBuffer, 0, NULL))

	{
		strError = "FormatMessage Native Error" ;
	}
	else
	{
		strError = lpBuffer;
		LocalFree(lpBuffer);
	}
	return strError;
}
bool CSenderMgrDlg::GetJScript(CComPtr<IDispatch>& spDisp)
{
	if(m_pphtmlDoc == NULL)
	{
		LOG_ERROR("Failed to get JScript: document COM object is NULL");
		return false;
	}
	HRESULT hr = m_pphtmlDoc->get_Script(&spDisp);
	ATLASSERT(SUCCEEDED(hr));
	return SUCCEEDED(hr);
}



bool CSenderMgrDlg::CallJScript(const CString strFunc,CComVariant* pVarResult)
{
	CStringArray paramArray;
	return CallJScript(strFunc,paramArray,pVarResult);
}

bool CSenderMgrDlg::CallJScript(const CString strFunc,const CString strArg1,CComVariant* pVarResult)
{
	CStringArray paramArray;
	paramArray.Add(strArg1);
	return CallJScript(strFunc,paramArray,pVarResult);
}

bool CSenderMgrDlg::CallJScript(const CString strFunc,const CString strArg1,const CString strArg2,CComVariant* pVarResult)
{
	CStringArray paramArray;
	paramArray.Add(strArg1);
	paramArray.Add(strArg2);
	return CallJScript(strFunc,paramArray,pVarResult);
}

bool CSenderMgrDlg::CallJScript(const CString strFunc,const CString strArg1,const CString strArg2,const CString strArg3,CComVariant* pVarResult)
{
	CStringArray paramArray;
	paramArray.Add(strArg1);
	paramArray.Add(strArg2);
	paramArray.Add(strArg3);
	return CallJScript(strFunc,paramArray,pVarResult);
}

bool CSenderMgrDlg::CallJScript(const CString strFunc, const CStringArray& paramArray,CComVariant* pVarResult)
{
	CComPtr<IDispatch> spScript;
	if(!GetJScript(spScript))
	{
		LOG_ERROR("Cannot GetScript");
		return false;
	}
	CComBSTR bstrMember(strFunc);
	DISPID dispid = NULL;
	HRESULT hr = spScript->GetIDsOfNames(IID_NULL,&bstrMember,1,
											LOCALE_SYSTEM_DEFAULT,&dispid);
	if(FAILED(hr))
	{
		LOG_ERROR(CSenderMgrDlg::GetSystemErrorMessage(hr));
		return false;
	}

	const int arraySize = paramArray.GetSize();

	DISPPARAMS dispparams;
	memset(&dispparams, 0, sizeof dispparams);
	dispparams.cArgs = arraySize;
	dispparams.rgvarg = new VARIANT[dispparams.cArgs];
	
	for( int i = 0; i < arraySize; i++)
	{
		CComBSTR bstr = paramArray.GetAt(arraySize - 1 - i); // back reading
		bstr.CopyTo(&dispparams.rgvarg[i].bstrVal);
		dispparams.rgvarg[i].vt = VT_BSTR;
	}
	dispparams.cNamedArgs = 0;

	EXCEPINFO excepInfo;
	memset(&excepInfo, 0, sizeof excepInfo);
   	CComVariant vaResult;
	UINT nArgErr = (UINT)-1;  // initialize to invalid arg
         
	hr = spScript->Invoke(dispid,IID_NULL,0,
							DISPATCH_METHOD,&dispparams,&vaResult,&excepInfo,&nArgErr);

	delete [] dispparams.rgvarg;
	if(FAILED(hr))
	{
		LOG_ERROR(CSenderMgrDlg::GetSystemErrorMessage(hr));
		return false;
	}
	
	if(pVarResult)
	{
		*pVarResult = vaResult;
	}
	return true;
}

void CSenderMgrDlg::CercaAggiornamenti()
{
	LOG_NOTICE( "avvio ricerca di aggiornamenti software .." );
	std::string sUrlBase = g_config.m_sCheckUpdatePath;
	search_and_replace(sUrlBase, string("$VERSION$"), string(g_config.GetAppVersion()));

	std::string sCommandLine="";
	sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_UPDATER);
	sCommandLine+= string(" /SP");	
//	sCommandLine+= string(" /SUPPRESSMSGBOXES");	
//	sCommandLine+= string(" /FORCECLOSEAPPLICATIONS /RESTARTAPPLICATIONS");	
//	sCommandLine+= string(" /LOG=\"")+g_config.m_sHomeDir + string(LOG_SUBDIR)+string("DesktoSenderUpdater.log\"");	
	sCommandLine+= string(" /URL=\"")+sUrlBase+string("\"");	
	ostringstream os1;
	std::string closecmdurl;
	os1 << "http://" << g_config.m_sSenderAddress << ":" << g_config.m_nWebPort << "/exit?value=-1";
	closecmdurl = os1.str();
	sCommandLine+= string(" /CLOSECMD=\"")+closecmdurl+string("\"");	

	LOG_DEBUG( "Eseguo %s", sCommandLine.c_str());
//	int retcode = ::system(sEXE.c_str());
//	LOG_DEBUG( "Eseguito comando <%s>. Ricevuta risposta %d", sEXE.c_str(), retcode);

	STARTUPINFO startinfo;
	PROCESS_INFORMATION procInfo;
	memset(&startinfo, 0, sizeof(startinfo));
	memset(&procInfo,0,sizeof(procInfo));
	startinfo.cb = sizeof(STARTUPINFO);
	startinfo.lpDesktop = NULL;
	startinfo.dwFlags = STARTF_USESHOWWINDOW | NORMAL_PRIORITY_CLASS;
	startinfo.wShowWindow = SW_HIDE;

	if (!::CreateProcess(NULL, (LPTSTR)LPCTSTR(sCommandLine.c_str()), NULL, NULL, FALSE,
		DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP  , NULL, NULL,
		&startinfo, &procInfo) ) {
		LOG_DEBUG( "starting process FAILED [ret=0x%X]", GetLastError());
		return;
	}
	LOG_VERBOSE( "Eseguito comando <%s>.", sCommandLine.c_str());
}




void CSenderMgrDlg::InviaNotificaAnywall()
{
	LOG_NOTICE( "invio notifica ad Anywall .." );
#ifdef PBLICENSE_LIB
	if(g_config.m_bLicenseVerified == false){
		g_config.m_bScreenCaptureActive = false;

		CString msg;
		if(g_config.m_bLicenseValid == false)
			msg.Format("%s", CString(MAKEINTRESOURCE(IDS_MSGTXT_ANYWALL_NOTIFY_NOT_VALID)));
		else{
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_ANYWALL_NOTIFY_NOT_VERIFIED));  
			msg.FormatMessage(csFormat, g_config.m_sLicenseStatusMsg.c_str());
		}
		// Create a message box dialog.
		UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
		CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_ANYWALL_NOTIFY)), nStyle);
		dlgMessageBox.SetTimeout(20, FALSE);
		// Display the dialog.
		int nResult = (int)dlgMessageBox.DoModal();
		return;
	}
#endif

	if(g_config.m_sAnywallManagerNotifyUrl.empty()){
		// Create a message box dialog.
		UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
		CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_MSGTXT_ANYWALL_NOTIFY_NOT_CONFIGURED)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_ANYWALL_NOTIFY)), nStyle);
		dlgMessageBox.SetTimeout(20, FALSE);
		// Display the dialog.
		int nResult = (int)dlgMessageBox.DoModal();
		LoadFromResource( IDR_HTML_ADVANCED_SETTINGS_DIALOG );
		return;
	}
	std::string sUrl;
//	sUrl = g_config.m_sAnywallManagerNotifyUrl + string("/notify");
	sUrl = g_config.m_sAnywallManagerNotifyUrl;
	std::string xml = string("unitinfo=");
	xml += GetUnitinfo();
	if(!SendNotifyToVideomanager()){
		LOG_WARNING( "invio notifica ad Anywall fallita" );
		// Create a message box dialog.
		UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
		CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_MSGTXT_ANYWALL_NOTIFY_FAILED)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_ANYWALL_NOTIFY)), nStyle);
		dlgMessageBox.SetTimeout(20, FALSE);
		// Display the dialog.
		int nResult = (int)dlgMessageBox.DoModal();
		LoadFromResource( IDR_HTML_ADVANCED_SETTINGS_DIALOG );
		return;
	}else{
		LOG_NOTICE( "Notifica inviata" );
		// Create a message box dialog.
		UINT nStyle = MB_OK ;
		CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_MSGTXT_ANYWALL_NOTIFY_OK)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_ANYWALL_NOTIFY)), nStyle);
		dlgMessageBox.SetTimeout(20, FALSE);
		// Display the dialog.
		int nResult = (int)dlgMessageBox.DoModal();
	}
}


void CSenderMgrDlg::StartWindowSearch()
{
	LOG_NOTICE( "starting WindowSearch.." );
	std::string sAppDir = g_config.m_sHomeDir + std::string(BIN_SUBDIR);
	std::string sEXE = sAppDir + std::string(EXE_WINDOW_SEARCH);
	LOG_DEBUG( "Eseguo %s", sEXE.c_str());
//	int retcode = ::system(sEXE.c_str());
//	LOG_DEBUG( "Eseguito comando <%s>. Ricevuta risposta %d", sEXE.c_str(), retcode);

	PROCESS_INFORMATION ProcInfo;
	STARTUPINFO StartUpInfo;	
	memset(&StartUpInfo,0,sizeof(StartUpInfo));
	memset(&ProcInfo,0,sizeof(ProcInfo));
	BOOL okprocess=CreateProcess(sEXE.c_str(), 
		(LPTSTR)LPCTSTR(sEXE.c_str()), 
		NULL, 
		NULL, 
		FALSE, 
		CREATE_DEFAULT_ERROR_MODE | NORMAL_PRIORITY_CLASS, 
		NULL, 
		sAppDir.c_str(), 
		&(StartUpInfo), 
		&(ProcInfo));
	
	if (!okprocess)
	{
		DWORD rc;
		rc=GetLastError();
		LOG_ERROR_CODE( rc, "CreateProcess failed" );
		return;
	}
	LOG_DEBUG( "Eseguito comando <%s>.", sEXE.c_str());
}
void CSenderMgrDlg::SalvaConfigurazioneAnywallStreaming(LPCSTR t_sendstreamUrl, LPCSTR t_sendstreamMethod, LPCSTR t_sendstreamUseDefault)
{
	CString sendstreamUseDefault = t_sendstreamUseDefault;
	CString sendstreamUrl = t_sendstreamUrl;
	CString sendstreamMethod = t_sendstreamMethod;

	try
	{
		bool bError=false;
		CString sError = "";
		std::string sValue = "";

		if(sendstreamUseDefault == "0"){
			if(!g_config.SetString(CFG_ANYWALLMANAGER_USER_KEY, "", true)){
				LOG_ERROR( "fallito il salvataggio del parametro [anywallmanager_user_key=%s] ", "");
				CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
				CString csMsg;
				csMsg.FormatMessage(csFormat, "anywallmanager_user_key");
				sError += csMsg;
				bError = true;
			}
			g_config.m_sAnywallManagerUserKey = "";
			LOG_NOTICE( "cambiato parametro [anywallmanager_user_key=%s]", "");

			if(!g_config.SetString(CFG_ANYWALLMANAGER_USER, "", true)){
				LOG_ERROR( "fallito il salvataggio del parametro [anywallmanager_user=%s] ", "");
				CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
				CString csMsg;
				csMsg.FormatMessage(csFormat, "anywallmanager_user");
				sError += csMsg;
				bError = true;
			}
			g_config.m_sAnywallManagerUser = "";
			LOG_NOTICE( "cambiato parametro [anywallmanager_user=%s]", "");
		}

		if(!g_config.SetString(CFG_ANYWALLMANAGER_SENDSTREAM_URL, sendstreamUrl, true)){
			LOG_ERROR( "fallito il salvataggio del parametro [anywallmanager_sendstream_url=%s] ", sendstreamUrl);
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
			CString csMsg;
			csMsg.FormatMessage(csFormat, "anywallmanager_sendstream_url");
			sError += csMsg;
			bError = true;
		}
		g_config.m_sAnywallManagerSendStreamUrl = sendstreamUrl;
		LOG_NOTICE( "cambiato parametro [anywallmanager_sendstream_url=%s]", sendstreamUrl);

		if(!g_config.SetString(CFG_ANYWALLMANAGER_SENDSTREAM_METHOD, sendstreamMethod, true)){
			LOG_ERROR( "fallito il salvataggio del parametro [anywallmanager_sendstream_method=%s] ", sendstreamMethod);
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
			CString csMsg;
			csMsg.FormatMessage(csFormat, "anywallmanager_sendstream_method");
			sError += csMsg;
			bError = true;
		}
		g_config.m_sAnywallManagerSendStreamMethod = sendstreamMethod;
		LOG_NOTICE( "cambiato parametro [anywallmanager_sendstream_method=%s]", sendstreamMethod);

		if(bError)
		{
			CString msg;
			msg.Format("%s%s", CString(MAKEINTRESOURCE(IDS_MSGTXT_SETTING_ERRORS)), sError);
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
			CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_SETTINGS)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
		}else{
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
			CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_MSGTXT_MODIFY_OK)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_SETTINGS)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
		}

		LoadFromResource( IDR_HTML_SETTINGS_DIALOG );
		return;

	}catch(...)
	{
		LOG_ERROR( "Eccezione in <SalvaConfigurazioneAnywallStreaming>");
		return;
	}
	return;
}






void CSenderMgrDlg::SalvaConfigurazioneAnywallNotify(LPCSTR t_notifyUrl)
{
	CString notifyUrl = t_notifyUrl;
	try
	{
		bool bError=false;
		CString sError = "";
		std::string sValue = "";

		if(!g_config.SetString(CFG_ANYWALLMANAGER_NOTIFY_URL, notifyUrl, true)){
			LOG_ERROR( "fallito il salvataggio del parametro [anywallmanager_notify_url=%s] ", notifyUrl);
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
			CString csMsg;
			csMsg.FormatMessage(csFormat, "anywallmanager_notify_url");
			sError += csMsg;
			bError = true;
		}
		g_config.m_sAnywallManagerNotifyUrl = notifyUrl;
		LOG_NOTICE( "cambiato parametro [anywallmanager_notify_url=%s]", notifyUrl);

		if(bError)
		{
			CString msg;
			msg.Format("%s%s", CString(MAKEINTRESOURCE(IDS_MSGTXT_SETTING_ERRORS)), sError);
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
			CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_SETTINGS)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
		}else{
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
			CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_MSGTXT_MODIFY_OK)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_SETTINGS)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
		}

		LoadFromResource( IDR_HTML_SETTINGS_DIALOG );
		return;

	}catch(...)
	{
		LOG_ERROR( "Eccezione in <SalvaConfigurazioneAnywallNotify>");
		return;
	}
	return;
}





void CSenderMgrDlg::SalvaConfigurazioneSoftwareUpdate(LPCSTR t_software_update_url)
{
	CString software_update_url = t_software_update_url;

	try
	{
		bool bError=false;
		CString sError = "";
		std::string sValue = "";

		if(!g_config.SetString(CFG_CHECK_UPDATE_PATH, software_update_url, true)){
			LOG_ERROR( "fallito il salvataggio del parametro [checkUpdatePath=%s] ", software_update_url);
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
			CString csMsg;
			csMsg.FormatMessage(csFormat, "checkUpdatePath");
			sError += csMsg;
			bError = true;
		}
		g_config.m_sCheckUpdatePath = software_update_url;
		LOG_NOTICE( "cambiato parametro [checkUpdatePath=%s]", software_update_url);


		if(bError)
		{
			CString msg;
			msg.Format("%s%s", CString(MAKEINTRESOURCE(IDS_MSGTXT_SETTING_ERRORS)), sError);
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
			CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_SETTINGS)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
		}else{
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
			CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_MSGTXT_MODIFY_OK)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_SETTINGS)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
		}

		LoadFromResource( IDR_HTML_SETTINGS_DIALOG );
		return;

	}catch(...)
	{
		LOG_ERROR( "Eccezione in <SalvaConfigurazioneSoftwareUpdate>");
		return;
	}
	return;
}



void CSenderMgrDlg::SalvaLicenza(LPCSTR t_licenza)
{
	CString licenza = t_licenza;

	LOG_NOTICE( "nuovo codice di attivazione = %s", licenza );

	try
	{
		bool bError=false;
		std::string sError = "";
		std::string sValue = "";

		// Create a message box dialog.
		UINT nStyle = MB_ICONQUESTION | MB_OKCANCEL | MB_DEFBUTTON2 | MB_COLOR_RED;
		CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_MSGTXT_LICENSE_ALERT)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_LICENSE)), nStyle);
		dlgMessageBox.SetTimeout(20, FALSE);
		// Display the dialog.
		int nResult = (int)dlgMessageBox.DoModal();
		// Switch the result.
		switch ( nResult )
		{
			case IDYES:
			case IDOK:
				//si procede			
				LOG_NOTICE( "richiesta di aggiornamento codice attivazione CONFERMATA");
				break;
			case IDCANCEL:
			case IDABORT:
			case IDNO:
			default:
				{
					LOG_NOTICE( "salvataggio codice attivazione ANNULLATA");
					return;
				}
		}



		sValue = std::string(licenza);

		bool loaded=LICENSE_LOAD_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), sValue.c_str());
		if(loaded){
			LOG_NOTICE("codice attivazione letto correttamente");
			g_config.m_bLicenseValid=true;
			g_config.VerifyLicense();

			if(!g_config.SetString(CFG_LICENSE, sValue.c_str(), true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [activationCode=%s] ", sValue.c_str());
				//ripristino la licenza attuale
				LICENSE_LOAD_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), g_config.m_sLicense.c_str());
				// Create a message box dialog.
				UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
				CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_NOTLICENSED_CODE)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_LICENSE)), nStyle);
				dlgMessageBox.SetTimeout(20, FALSE);
				// Display the dialog.
				int nResult = (int)dlgMessageBox.DoModal();
				return;
			}
			g_config.m_sLicense=sValue;

		}
		else
		{
			LOG_NOTICE("Lettura codice attivazione FALLITO: non valido");
			//ripristino la licenza attuale
			LICENSE_LOAD_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), g_config.m_sLicense.c_str());
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
			CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_NOTLICENSED_CODE)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_LICENSE)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
			return;
		}




		if(g_config.m_bLicenseVerified == false)
		{
			CString msg;
			msg.Format("%s%s", CString(MAKEINTRESOURCE(IDS_MSGTXT_SETTING_ERRORS)), g_config.m_sLicenseStatusMsg.c_str());
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
			CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_LICENSE)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
		}else
		{
			CString msg;
			msg.Format("%s%s", CString(MAKEINTRESOURCE(IDS_MSGTXT_LICENSE_OK)), g_config.m_sLicenseStatusMsg.c_str());
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK ;
			CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_LICENSE)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
		}

		LoadFromResource( IDR_HTML_SENDERMGR_DIALOG );
		return;

	}catch(...)
	{
		LOG_ERROR( "Eccezione in <SalvaLicenza>");
		return;
	}
	return;
}



void CSenderMgrDlg::SalvaImpostazioniGrabber(LPCSTR t_width, 
							  LPCSTR t_height, 
							  LPCSTR t_start_x, 
							  LPCSTR t_start_y, 
							  LPCSTR t_maxFps,
							  LPCSTR t_windowTitle,
							  LPCSTR t_AudioDshowFilter)
{
	CString width = t_width;
	CString height = t_height;
	CString start_x = t_start_x;
	CString start_y = t_start_y;
	CString maxFps = t_maxFps;
	CString windowTitle = t_windowTitle;
	CString AudioDshowFilter = t_AudioDshowFilter;

	LOG_NOTICE( "width=%s, height=%s, start_x=%s, start_y=%s, maxFps=%s, windowTitle=%s, audio_device=%s", width, height, start_x, start_y, maxFps, windowTitle, AudioDshowFilter );

	try
	{
		bool bError=false;
		CString sError = "";
		std::string sValue = "";
		int v;

		sValue = std::string( width );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [width=%s]", sValue.c_str());
				v = -1;
			}
		}else{
			v = -1;		
		}
		if(!g_config.SetInt(CFG_SCREEN_GRABBER_WIDTH, v, true)){
			LOG_ERROR( "fallito il salvataggio del parametro [width=%d] ", v);
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
			CString csMsg;
			csMsg.FormatMessage(csFormat, "width");
			sError += csMsg;
			bError = true;
		}
/*
		if(v > 0){
			if(! CRegUtil::setkeyDword(HKEY_CURRENT_USER, "SOFTWARE\\screen-capture-recorder", "capture_width", v))
			{
				LOG_ERROR( "fallito il salvataggio del parametro [width=%d] ", v);
				sError = std::string("fallito il salvataggio del parametro [width]\n");
				bError = true;
			}
		}else{
			if(! CRegUtil::deleteValue(HKEY_CURRENT_USER, "SOFTWARE\\screen-capture-recorder", "capture_width"))
			{
				LOG_ERROR( "fallito il salvataggio del parametro [width=%d] ", v);
				sError = std::string("fallito il salvataggio del parametro [width]\n");
				bError = true;
			}
		}
*/
		g_config.m_nScreenGrabberWidth = v;
		LOG_NOTICE( "cambiato parametro [width=%d]", v);

		sValue = std::string( height );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [height=%s]", sValue.c_str());
				v = -1;
			}
		}else{
			v = -1;
		}
		if(!g_config.SetInt(CFG_SCREEN_GRABBER_HEIGHT, v, true)){
			LOG_ERROR( "fallito il salvataggio del parametro [height=%d] ", v);
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
			CString csMsg;
			csMsg.FormatMessage(csFormat, "height");
			sError += csMsg;
			bError = true;
		}
/*
		if(v > 0){
			if(! CRegUtil::setkeyDword(HKEY_CURRENT_USER, "SOFTWARE\\screen-capture-recorder", "capture_height", v))
			{
				LOG_ERROR( "fallito il salvataggio del parametro [height=%d] ", v);
				sError += std::string("fallito il salvataggio del parametro [height]\n");
				bError = true;
			}
		}else{
			if(! CRegUtil::deleteValue(HKEY_CURRENT_USER, "SOFTWARE\\screen-capture-recorder", "capture_height"))
			{
				LOG_ERROR( "fallito il salvataggio del parametro [height=%d] ", v);
				sError += std::string("fallito il salvataggio del parametro [height]\n");
				bError = true;
			}
		}
*/
		g_config.m_nScreenGrabberHeight = v;
		LOG_NOTICE( "cambiato parametro [height=%d]", v);

		sValue = std::string( start_x );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [start_x=%s]", sValue.c_str());
				v = -1;
			}
		}else{
			v = -1;
		}
		if(!g_config.SetInt(CFG_SCREEN_GRABBER_STARTX, v, true)){
			LOG_ERROR( "fallito il salvataggio del parametro [start_x=%d] ", v);
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
			CString csMsg;
			csMsg.FormatMessage(csFormat, "start_x");
			sError += csMsg;
			bError = true;
		}
/*
		if(v >= 0){
			if(! CRegUtil::setkeyDword(HKEY_CURRENT_USER, "SOFTWARE\\screen-capture-recorder", "start_x", v))
			{
				LOG_ERROR( "fallito il salvataggio del parametro [start_x=%d] ", v);
				sError += std::string("fallito il salvataggio del parametro [start_x]\n");
				bError = true;
			}
		}else{
			if(! CRegUtil::deleteValue(HKEY_CURRENT_USER, "SOFTWARE\\screen-capture-recorder", "start_x"))
			{
				LOG_ERROR( "fallito il salvataggio del parametro [start_x=%d] ", v);
				sError += std::string("fallito il salvataggio del parametro [start_x]\n");
				bError = true;
			}
		}
*/
		g_config.m_nScreenGrabberStartX = v;
		LOG_NOTICE( "cambiato parametro [start_x=%d]", v);

		sValue = std::string( start_y );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [start_y=%s]", sValue.c_str());
				v = -1;
			}
		}else{
			v = -1;
		}
		if(!g_config.SetInt(CFG_SCREEN_GRABBER_STARTY, v, true)){
			LOG_ERROR( "fallito il salvataggio del parametro [start_y=%d] ", v);
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
			CString csMsg;
			csMsg.FormatMessage(csFormat, "start_y");
			sError += csMsg;
			bError = true;
		}
/*
		if(v >= 0){
			if(! CRegUtil::setkeyDword(HKEY_CURRENT_USER, "SOFTWARE\\screen-capture-recorder", "start_y", v))
			{
				LOG_ERROR( "fallito il salvataggio del parametro [start_y=%d] ", v);
				sError += std::string("fallito il salvataggio del parametro [start_y]\n");
				bError = true;
			}
		}else{
			if(! CRegUtil::deleteValue(HKEY_CURRENT_USER, "SOFTWARE\\screen-capture-recorder", "start_y"))
			{
				LOG_ERROR( "fallito il salvataggio del parametro [start_y=%d] ", v);
				sError += std::string("fallito il salvataggio del parametro [start_y]\n");
				bError = true;
			}
		}
*/
		g_config.m_nScreenGrabberStartY = v;
		LOG_NOTICE( "cambiato parametro [start_y=%d]", v);

		sValue = std::string( maxFps );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [maxFps=%s]", sValue.c_str());
				v = -1;
			}
		}else{
			v = -1;
		}
		if(!g_config.SetInt(CFG_SCREEN_GRABBER_MAXFPS, v, true)){
			LOG_ERROR( "fallito il salvataggio del parametro [maxFps=%d] ", v);
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
			CString csMsg;
			csMsg.FormatMessage(csFormat, "maxFps");
			sError += csMsg;
			bError = true;
		}
/*
		if(v > 0){
			if(! CRegUtil::setkeyDword(HKEY_CURRENT_USER, "SOFTWARE\\screen-capture-recorder", "default_max_fps", v))
			{
				LOG_ERROR( "fallito il salvataggio del parametro [maxFps=%d] ", v);
				sError += std::string("fallito il salvataggio del parametro [maxFps]\n");
				bError = true;
			}
		}else{
			if(! CRegUtil::deleteValue(HKEY_CURRENT_USER, "SOFTWARE\\screen-capture-recorder", "default_max_fps"))
			{
				LOG_ERROR( "fallito il salvataggio del parametro [maxFps=%d] ", v);
				sError += std::string("fallito il salvataggio del parametro [maxFps]\n");
				bError = true;
			}
		}
*/
		g_config.m_nScreenGrabberMaxFps = v;
		LOG_NOTICE( "cambiato parametro [maxFps=%d]", v);


		if(!g_config.SetString(CFG_SCREEN_GRABBER_WINDOW_TITLE, windowTitle, true)){
			LOG_ERROR( "fallito il salvataggio del parametro [windowTitle=%s] ", windowTitle);
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
			CString csMsg;
			csMsg.FormatMessage(csFormat, "windowTitle");
			sError += csMsg;
			bError = true;
		}
		g_config.m_sScreenGrabberWindowTitle = windowTitle;
		LOG_NOTICE( "cambiato parametro [windowTitle=%s]", windowTitle);

		if(!g_config.SetString(CFG_AUDIODSHOW_FILTER, AudioDshowFilter, true)){
			LOG_ERROR( "fallito il salvataggio del parametro [AudioDshowFilter=%s] ", AudioDshowFilter);
			CString csFormat(MAKEINTRESOURCE(IDS_MSGTXT_SAVEPARAM_FAILED));
			CString csMsg;
			csMsg.FormatMessage(csFormat, "AudioDshowFilter");
			sError += csMsg;
			bError = true;
		}
		g_config.m_sScreenCaptureAudioDshowFilter = AudioDshowFilter;
		LOG_NOTICE( "cambiato parametro [AudioDshowFilter=%s]", AudioDshowFilter);

		if(bError)
		{
			CString msg;
			msg.Format("%s%s", CString(MAKEINTRESOURCE(IDS_MSGTXT_SETTING_ERRORS)), sError);
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
			CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_SETTINGS)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
		}else
		{
			if(g_config.m_bScreenCaptureActive){
				if(m_pScreenCapture){
					StartScreenCaptureProcess();
				}else{
					StartScreenCaptureProcess();
				}
			}
			else{
				if(m_pScreenCapture){
					DeleteScreenCaptureProcess();
				}
			}
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK ;
			CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_MSGTXT_MODIFY_OK)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_SETTINGS)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
		}

		LoadFromResource( IDR_HTML_SENDERMGR_DIALOG );
		return;

	}catch(...)
	{
		LOG_ERROR( "Eccezione in <SalvaImpostazioniGrabber>");
		return;
	}
	return;
}

void CSenderMgrDlg::SalvaImpostazioniManuali(LPCSTR r_destAddress, 
									  LPCSTR r_destPort, 
									  LPCSTR r_sdp, 
									  LPCSTR r_label, 
									  LPCSTR r_ftpProtocol, 
									  LPCSTR r_ftpAddress, 
									  LPCSTR r_ftpDir, 
									  LPCSTR r_ftpUser, 
									  LPCSTR r_ftpPwd, 
									  LPCSTR r_audioActive, 
									  LPCSTR r_destAudioPort)
{
	CString t_destAddress = r_destAddress;
	CString t_destPort = r_destPort;
	CString t_sdp = r_sdp;
	CString t_label = r_label;
	CString t_ftpProtocol = r_ftpProtocol;
	CString t_ftpAddress = r_ftpAddress;
	CString t_ftpDir = r_ftpDir;
	CString t_ftpUser = r_ftpUser;
	CString t_ftpPwd = r_ftpPwd;
	CString t_audioActive = r_audioActive;
	CString t_destAudioPort = r_destAudioPort;

	LOG_NOTICE( "destAddress=%s, destPort=%s, sdp=%s, label=%s, ftpProtocol=%s, ftpAddress=%s, ftpDir=%s, ftpUser=%s, ftpPwd=%s, audioActive=%s, destAudioPort=%s", t_destAddress, t_destPort, t_sdp, t_label, t_ftpProtocol, t_ftpAddress, t_ftpDir, t_ftpUser, t_ftpPwd, t_audioActive, t_destAudioPort );

	try
	{
		bool bSaveParams=false;
		std::string sValue = "";
		int v;

		sValue = std::string( t_destPort );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_DEST_VIDEO_PORT, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [destPort=%d] ", v);
						return;
					}
				}
				g_config.m_nScreenCaptureDestVideoPort = v;
				LOG_NOTICE( "cambiato parametro [destPort=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [destPort=%s]", sValue.c_str());
				return;
			}
		}else{
			LOG_ERROR( "parametro [destPort] mancante");
			return;
		}

		sValue = std::string( t_label );
		if(!g_config.SetString(CFG_LABEL, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [label=%s] ", sValue.c_str());
			return;
		}
		g_config.m_sScreenCaptureLabel = sValue;
		LOG_NOTICE( "cambiato parametro [label=%s]", sValue.c_str());


		sValue = std::string( t_audioActive );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());					
				if(!g_config.SetInt(CFG_AUDIO_ACTIVE, v, true)){
					LOG_ERROR( "fallito il salvataggio del parametro [audioActive=%d] ", v);
					return;
				}
				g_config.m_bScreenCaptureAudioActive = (v>0);
				LOG_NOTICE( "cambiato parametro [audioActive=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [audioActive=%s]", sValue.c_str());
				return;
			}
		}else{
			LOG_WARNING( "parametro [audioActive] mancante");
//			return;
		}

		sValue = std::string( t_destAudioPort );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_DEST_AUDIO_PORT, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [destAudioPort=%d] ", v);
						return;
					}
				}
				g_config.m_nScreenCaptureDestAudioPort = v;
				LOG_NOTICE( "cambiato parametro [destAudioPort=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [destAudioPort=%s]", sValue.c_str());
				return;
			}
		}else{
			LOG_WARNING( "parametro [destAudioPort] mancante");
//			return;
		}
		
		sValue = std::string( t_destAddress );
		if(!g_config.SetString(CFG_DEST_ADDRESS, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [destAddress=%s] ", sValue.c_str());
			return;
		}
		g_config.m_sScreenCaptureDestAddress = sValue;
		if ( !sValue.empty() ){
			g_config.m_bScreenCaptureStatic = true;
			LOG_NOTICE( "cambiato parametro [destAddress=%s]", sValue.c_str());
		}else{
			LOG_WARNING( "parametro [destAddress] mancante");
			g_config.m_bScreenCaptureStatic = false;
//			return;
		}

		sValue = std::string( t_sdp );
		if(!g_config.SetString(CFG_SDP, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [sdp=%s] ", sValue.c_str());
			return;
		}
		g_config.m_sScreenCaptureSdp = sValue;
		LOG_NOTICE( "cambiato parametro [sdp=%s]", sValue.c_str());

		sValue = std::string( t_ftpProtocol );
		if(!g_config.SetString(CFG_FTP_PROTOCOL, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [ftpProtocol=%s] ", sValue.c_str());
			return;
		}
		g_config.m_sScreenCaptureFtpProtocol = sValue;
		LOG_NOTICE( "cambiato parametro [ftpProtocol=%s]", sValue.c_str());

		sValue = std::string( t_ftpAddress );
		if(!g_config.SetString(CFG_FTP_ADDRESS, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [ftpAddress=%s] ", sValue.c_str());
			return;
		}
		g_config.m_sScreenCaptureFtpAddress = sValue;
		LOG_NOTICE( "cambiato parametro [ftpAddress=%s]", sValue.c_str());

		sValue = std::string( t_ftpDir );
		if(!g_config.SetString(CFG_FTP_DIR, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [ftpDir=%s] ", sValue.c_str());
			return;
		}
		g_config.m_sScreenCaptureFtpDir = sValue;
		LOG_NOTICE( "cambiato parametro [ftpDir=%s]", sValue.c_str());

		sValue = std::string( t_ftpUser );
		if(!g_config.SetString(CFG_FTP_USER, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [ftpUser=%s] ", sValue.c_str());
			return;
		}
		g_config.m_sScreenCaptureFtpUser = sValue;
		LOG_NOTICE( "cambiato parametro [ftpUser=%s]", sValue.c_str());

		sValue = std::string( t_ftpPwd );
		if(!g_config.SetString(CFG_FTP_PWD, sValue.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [ftpPwd=%s] ", sValue.c_str());
			return;
		}
		g_config.m_sScreenCaptureFtpPwd = sValue;
		LOG_NOTICE( "cambiato parametro [ftpPwd=%s]", sValue.c_str());

		if(g_config.m_bScreenCaptureActive){
			if(m_pScreenCapture){
				StartScreenCaptureProcess();
			}else{
				StartScreenCaptureProcess();
			}
		}
		else{
			if(m_pScreenCapture){
				DeleteScreenCaptureProcess();
			}
		}
		// Create a message box dialog.
		UINT nStyle = MB_ICONASTERISK | MB_OK ;
		CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_MSGTXT_MODIFY_OK)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_SETTINGS)), nStyle);
		dlgMessageBox.SetTimeout(20, FALSE);
		// Display the dialog.
		int nResult = (int)dlgMessageBox.DoModal();
		LoadFromResource( IDR_HTML_SENDERMGR_DIALOG );
		return;

	}catch(...)
	{
		LOG_ERROR( "Eccezione in <SalvaImpostazioni>");
		return;
	}
	return;
}

void CSenderMgrDlg::SalvaProfiloCodec(LPCSTR r_id)
{
	CString t_id = r_id;

	LOG_NOTICE( "id=%s", t_id );

	try
	{
		bool bSaveParams=false;
		std::string sValue = "";
		int v;
		
		g_config.SaveCurrentTemplate(std::string(t_id));

		if(g_config.m_bScreenCaptureActive){
			if(m_pScreenCapture){
				StartScreenCaptureProcess();
			}else{
				StartScreenCaptureProcess();
			}
		}
		else{
			if(m_pScreenCapture){
				DeleteScreenCaptureProcess();
			}
		}
		// Create a message box dialog.
		UINT nStyle = MB_ICONASTERISK | MB_OK ;
		CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_MSGTXT_MODIFY_OK)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_SETTINGS)), nStyle);
		dlgMessageBox.SetTimeout(20, FALSE);
		// Display the dialog.
		int nResult = (int)dlgMessageBox.DoModal();
		LoadFromResource( IDR_HTML_SENDERMGR_DIALOG );
		return;

	}catch(...)
	{
		LOG_ERROR( "Eccezione in <SalvaProfiloCodec>");
		return;
	}
	return;
}





void CSenderMgrDlg::SalvaImpostazioniCodec(LPCSTR r_width, 
									  LPCSTR r_height, 
									  LPCSTR r_bitrate, 
									  LPCSTR r_framerate, 
									  LPCSTR r_gop,
									  LPCSTR r_audioActive)
{
	CString t_width = r_width;
	CString t_height = r_height;
	CString t_bitrate = r_bitrate;
	CString t_framerate = r_framerate;
	CString t_gop = r_gop;
	CString t_audioActive = r_audioActive;

	LOG_NOTICE( "width=%s, height=%s, bitrate=%s, framerate=%s, gop=%s, audioActive=%s",t_width, t_height, t_bitrate, t_framerate, t_gop, t_audioActive );

	try
	{
		bool bSaveParams=false;
		std::string sValue = "";
		int v;

		sValue = std::string( t_width );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_WIDTH, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [width=%d] ", v);
						return;
					}
				}
				g_config.m_nScreenCaptureWidth = v;
				LOG_NOTICE( "cambiato parametro [width=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [width=%s]", sValue.c_str());
				return;
			}
		}else{
			LOG_ERROR( "parametro [width] mancante");
			return;
		}

		sValue = std::string( t_height );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_HEIGHT, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [height=%d] ", v);
						return;
					}
				}
				g_config.m_nScreenCaptureHeight = v;
				LOG_NOTICE( "cambiato parametro [height=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [height=%s]", sValue.c_str());
				return;
			}
		}else{
			LOG_ERROR( "parametro [height] mancante");
			return;
		}

		sValue = std::string( t_bitrate );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_BITRATE, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [bitrate=%d] ", v);
						return;
					}
				}
				g_config.m_nScreenCaptureBitrate = v;
				LOG_NOTICE( "cambiato parametro [bitrate=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [bitrate=%s]", sValue.c_str());
				return;
			}
		}else{
			LOG_ERROR( "parametro [bitrate] mancante");
			return;
		}

		sValue = std::string( t_framerate );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_FPS, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [framerate=%d] ", v);
						return;
					}
				}
				g_config.m_nScreenCaptureFps = v;
				LOG_NOTICE( "cambiato parametro [framerate=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [framerate=%s]", sValue.c_str());
				return;
			}
		}else{
			LOG_ERROR( "parametro [framerate] mancante");
			return;
		}

		sValue = std::string( t_gop );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_GOP, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [gop=%d] ", v);
						return;
					}
				}
				g_config.m_nScreenCaptureGop = v;
				LOG_NOTICE( "cambiato parametro [gop=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [gop=%s]", sValue.c_str());
				return;
			}
		}else{
			LOG_ERROR( "parametro [gop] mancante");
			return;
		}

		sValue = std::string( t_audioActive );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());					
				if(!g_config.SetInt(CFG_AUDIO_ACTIVE, v, true)){
					LOG_ERROR( "fallito il salvataggio del parametro [audioActive=%d] ", v);
					return;
				}
				g_config.m_bScreenCaptureAudioActive = (v>0);
				LOG_NOTICE( "cambiato parametro [audioActive=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [audioActive=%s]", sValue.c_str());
				return;
			}
		}else{
			LOG_ERROR( "parametro [audioActive] mancante");
			return;
		}

		if(g_config.m_bScreenCaptureActive){
			if(m_pScreenCapture){
				StartScreenCaptureProcess();
			}else{
				StartScreenCaptureProcess();
			}
		}
		else{
			if(m_pScreenCapture){
				DeleteScreenCaptureProcess();
			}
		}
		// Create a message box dialog.
		UINT nStyle = MB_ICONASTERISK | MB_OK ;
		CMessageBoxDialog dlgMessageBox(NULL, CString(MAKEINTRESOURCE(IDS_MSGTXT_MODIFY_OK)), CString(MAKEINTRESOURCE(IDS_MSGTITLE_SETTINGS)), nStyle);
		dlgMessageBox.SetTimeout(20, FALSE);
		// Display the dialog.
		int nResult = (int)dlgMessageBox.DoModal();
		LoadFromResource( IDR_HTML_SENDERMGR_DIALOG );
		return;

	}catch(...)
	{
		LOG_ERROR( "Eccezione in <SalvaImpostazioniCodec>");
		return;
	}
	return;
}



void CSenderMgrDlg::CambiaLingua(LPCSTR r_langid)
{
	CString t_langid = r_langid;

	DWORD currentLang = theApp.m_LanguageSupport.GetCurrentLanguage();
	LOG_NOTICE( "langid=%s currentLang=%d", t_langid, currentLang);

	try
	{
		bool bSaveParams=false;
		std::string sValue = "";
		DWORD d;

		sValue = std::string( t_langid );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				d = (DWORD) atoi(sValue.c_str());
				if(d != currentLang){
					theApp.m_LanguageSupport.ChangeLanguage(d);
					LOG_NOTICE( "cambiata lingua [langid  da %x  a  %x]", currentLang, d);
					LoadFromResource( IDR_HTML_SENDERMGR_DIALOG );




#ifdef PBLICENSE_LIB
					bool loaded = LICENSE_LOAD_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), g_config.m_sLicense.c_str());
					if(loaded){
						g_config.VerifyLicense();
					}
					else
					{
						g_config.m_sLicenseStatusMsg = std::string(CString(MAKEINTRESOURCE(IDS_NOTLICENSED_CODE)));
					}
#endif

					return;
				}else{
					LOG_NOTICE( "nessun cambio di lingua [langid %x]", currentLang);
				}
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [langid=%s]", sValue.c_str());
				return;
			}
		}else{
			LOG_ERROR( "parametro [langid] mancante");
			return;
		}
		return;

	}catch(...)
	{
		LOG_ERROR( "Eccezione in <CambiaLingua>");
		return;
	}
	return;
}

void CSenderMgrDlg::SendToVideowall_old(LPCSTR t_videoaddr, LPCSTR t_videoport, LPCSTR t_bstatic)
{
	CString videoaddr = t_videoaddr;
	CString videoport = t_videoport;
	CString bstatic = t_bstatic;

	LOG_NOTICE( "videoaddr=%s, videoport=%s, static=%s", videoaddr, videoport, bstatic );

	try
	{
		bool bError=false;
		std::string sError = "";
		std::string sValue = "";
		int v;

		sValue = std::string( t_videoaddr );
		if ( !sValue.empty() ){
			if(!g_config.SetString(CFG_DEST_ADDRESS, sValue.c_str(), true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [destAddress=%s] ", sValue.c_str());
				sError = std::string("fallito il salvataggio del parametro [destAddress]\n");
				bError = true;
			}
			g_config.m_sScreenCaptureDestAddress = sValue;
			g_config.m_bScreenCaptureStatic = true;
			LOG_NOTICE( "cambiato parametro [destAddress=%s]", sValue.c_str());
		}else{
			LOG_ERROR( "parametro [destAddress] mancante");
			sError = std::string("parametro [destAddress] mancante\n");
			bError = true;
		}

		sValue = std::string( t_videoport );
		if ( !sValue.empty() && (CStringUtil::is_number(sValue))){
			try
			{
				v=atoi(sValue.c_str());
				if(v>0){					
					if(!g_config.SetInt(CFG_DEST_VIDEO_PORT, v, true)){
						LOG_ERROR( "fallito il salvataggio del parametro [destPort=%d] ", v);
						sError = std::string("fallito il salvataggio del parametro [destPort]\n");
						bError = true;
					}
				}
				g_config.m_nScreenCaptureDestVideoPort = v;
				LOG_NOTICE( "cambiato parametro [destPort=%d]", v);
			}
			catch(...)
			{
				LOG_ERROR( "eccezione nel parse del parametro [destPort=%s]", sValue.c_str());
				sError = std::string("eccezione nel parse del parametro [destPort]\n");
				bError = true;
			}
		}else{
			LOG_ERROR( "parametro [destPort] mancante");
			sError = std::string("parametro [destPort] mancante\n");
			bError = true;
		}


		if(!g_config.SetString(CFG_AGENT, AGENT_UDP_MULTICAST, true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [agent=%s] ", AGENT_UDP_MULTICAST);
			sError = std::string("fallito il salvataggio del parametro [agent]\n");
			bError = true;
		}
		g_config.m_sScreenCaptureAgent = std::string(AGENT_UDP_MULTICAST);
		LOG_NOTICE( "cambiato parametro [agent=%s]", AGENT_UDP_MULTICAST);
		

		if(bError)
		{
			CString msg;
			msg.Format("Si sono verificati errori:\n%s", sError.c_str());
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK | MB_COLOR_RED ;
			CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_ANYWALL_SEND)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
		}else
		{
			if(g_config.m_bScreenCaptureActive){
				DeleteScreenCaptureProcess();
			}
			else{
				if(!g_config.m_bScreenCaptureActive){
					g_config.SetInt(CFG_ACTIVE, 1, true);
					g_config.m_bScreenCaptureActive = true;
				}
			}

			StartScreenCaptureProcess();

			CString msg;
			msg.Format("Invio immagini ad Anywall avviato correttamente.");
			// Create a message box dialog.
			UINT nStyle = MB_ICONASTERISK | MB_OK ;
			CMessageBoxDialog dlgMessageBox(NULL, msg, CString(MAKEINTRESOURCE(IDS_MSGTITLE_ANYWALL_SEND)), nStyle);
			dlgMessageBox.SetTimeout(20, FALSE);
			// Display the dialog.
			int nResult = (int)dlgMessageBox.DoModal();
		}

		LoadFromResource( IDR_HTML_SENDERMGR_DIALOG );
		return;

	}catch(...)
	{
		LOG_ERROR( "Eccezione in <SalvaImpostazioniGrabber>");
		return;
	}
	return;
}



void CSenderMgrDlg::PrintLog(LPCSTR text){
	LOG_NOTICE("%s", text);
}


void CSenderMgrDlg::OnTimer(UINT_PTR nIDEvent)
{
	// TODO: aggiungere qui il codice per la gestione dei messaggi e/o chiamare il codice predefinito.
	if (nIDEvent==ID_TIMER_CHECK_STATUS) 
	{

		if(m_iCurrentPage == MAIN_PAGE){
			LOG_PARANOIC("UpdateUI");

			if(g_config.m_bScreenCaptureActive){
				if(m_pScreenCapture){
					if(m_pScreenCapture->GetStatus() == "active")
						CallJScript("statusActive");
					else
						CallJScript("statusMalfunction");
				}
			}else{
				CStringArray paramArray;
				if((g_config.m_sScreenCaptureDestAddress.empty())||(g_config.m_sCurrentTemplateName.empty()))
					paramArray.Add("0");
				else
					paramArray.Add("1");
				if(g_config.m_sCurrentTemplateName.empty())
					paramArray.Add("0");
				else
					paramArray.Add("1");
				CallJScript("statusInactive", paramArray);
			}

		}
		LOG_PARANOIC("now proceed to control the status");
		if (m_pScreenCapture != NULL){
			if(!g_config.m_bScreenCaptureActive){
				DeleteScreenCaptureProcess();
			}
			else if (!(m_pScreenCapture->RespawnScreenCapture())){
				LOG_PARANOIC( "Impossibile fare respawn dello ScreenCapture");
			}
		}
	}
#ifdef PBLICENSE_LIB
	else if (nIDEvent==ID_TIMER_CONTROL_LICENSE) 
	{
		bool loaded = LICENSE_LOAD_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), g_config.m_sLicense.c_str());
		if(loaded){
			g_config.m_bLicenseValid=true;
			g_config.VerifyLicense();
			if(!g_config.m_bLicenseVerified)
			{
				OnOK();
			}
		}
		else
		{
			g_config.m_bLicenseValid=false;
			OnOK();
		}
	}
#endif

	CDHtmlDialog::OnTimer(nIDEvent);
}

void CSenderMgrDlg::OnClose()
{
	LOG_INFO("CSenderMgrDlg::OnClose")
//	CDHtmlDialog::OnClose(); 	return;
	OnOK();	
	return;
}

HRESULT CSenderMgrDlg::EnumerateDevices(REFGUID category, IEnumMoniker **ppEnum)
{
    // Create the System Device Enumerator.
    ICreateDevEnum *pDevEnum;
    HRESULT hr = CoCreateInstance(CLSID_SystemDeviceEnum, NULL,  
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pDevEnum));

    if (SUCCEEDED(hr))
    {
        // Create an enumerator for the category.
        hr = pDevEnum->CreateClassEnumerator(category, ppEnum, 0);
        if (hr == S_FALSE)
        {
            hr = VFW_E_NOT_FOUND;  // The category is empty. Treat as an error.
        }
        pDevEnum->Release();
    }
    return hr;
}

void CSenderMgrDlg::FindDshowDeviceInfo()
{
	HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (!FAILED(hr))
    {
        IEnumMoniker *pEnum;

        hr = EnumerateDevices(CLSID_VideoInputDeviceCategory, &pEnum);
        if (!FAILED(hr))
        {
 //           DisplayDeviceInformation(pEnum);
			IMoniker *pMoniker = NULL;

			while (pEnum->Next(1, &pMoniker, NULL) == S_OK)
			{
				IPropertyBag *pPropBag;
				HRESULT hr = pMoniker->BindToStorage(0, 0, IID_PPV_ARGS(&pPropBag));
				if (FAILED(hr))
				{
					pMoniker->Release();
					continue;  
				} 

				VARIANT var;
				VariantInit(&var);
				CString description, friendlyName;
				std::string desc;

				// Get description or friendly name.
				hr = pPropBag->Read(L"Description", &var, 0);
				if (SUCCEEDED(hr))
				{
					description = _T(var.bstrVal);
					VariantClear(&var); 
				}
				hr = pPropBag->Read(L"FriendlyName", &var, 0);
				if (SUCCEEDED(hr))
				{
					friendlyName = _T(var.bstrVal);
					SysFreeString(var.bstrVal);
					VariantClear(&var); 
				}
				else
				{
					LOG_WARNING("loading FriendlyName Failed");
					continue;
				}
				CDshowDeviceInfo ddi(DSHOW_VIDEO_INPUT, friendlyName, description);
				LOG_TRACE("added video DirectShow Device: %s - [%s]", friendlyName, description);
				g_config.m_dshowDeviceInfoList->AddTail(ddi);

				pPropBag->Release();
				pMoniker->Release();
			}
            pEnum->Release();
        }

        hr = EnumerateDevices(CLSID_AudioInputDeviceCategory, &pEnum);
        if (SUCCEEDED(hr))
        {
//            DisplayDeviceInformation(pEnum);
			IMoniker *pMoniker = NULL;

			while (pEnum->Next(1, &pMoniker, NULL) == S_OK)
			{
				IPropertyBag *pPropBag;
				HRESULT hr = pMoniker->BindToStorage(0, 0, IID_PPV_ARGS(&pPropBag));
				if (FAILED(hr))
				{
					pMoniker->Release();
					continue;  
				} 

				VARIANT var;
				VariantInit(&var);
				CString description, friendlyName;

				// Get description or friendly name.
				hr = pPropBag->Read(L"Description", &var, 0);
				if (SUCCEEDED(hr))
				{
					description = _T(var.bstrVal);
					VariantClear(&var); 
				}

				hr = pPropBag->Read(L"FriendlyName", &var, 0);
				if (SUCCEEDED(hr))
				{
					friendlyName = _T(var.bstrVal);
					SysFreeString(var.bstrVal);
					VariantClear(&var); 
				}
				else
				{
					LOG_WARNING("loading FriendlyName Failed");
					continue;
				}
				CDshowDeviceInfo ddi(DSHOW_AUDIO_INPUT, friendlyName, description);
				LOG_TRACE("added audio DirectShow Device: %s - [%s]", friendlyName, description);
				g_config.m_dshowDeviceInfoList->AddTail(ddi);

				pPropBag->Release();
				pMoniker->Release();
			}
            pEnum->Release();
        }
        CoUninitialize();
    }
	else
		LOG_ERROR("Impossibile leggere i devices: CoInitializeEx failed")
}
