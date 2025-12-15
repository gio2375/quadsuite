// IEBrowserDlg.cpp : implementation file
//

#include "stdafx.h"
#include "IEBrowser.h"
#include "IEBrowserDlg.h"
#include <sstream>
#include <iostream>
#include <string>
using namespace std;

#include "util.h"
#include "versionno.h"

#include <signal.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

extern IEBROWSERPARAMS g_params;
time_t g_startTime;
time_t g_timeLastInfoCall = 0;


// CIEBrowserDlg dialog

#define MAX_WEB_OPTIONS 40


std::string utf8_encode(std::string str)
{
	std::ostringstream os;
	unsigned int i;

	try
	{
	for (i = 0; i < str.length(); i++) {
		char ch = str.at(i);
		if ( ((ch >= '0') && (ch <= '9')) ||
			 ((ch >= 'a') && (ch <= 'z')) ||
			 ((ch >= 'A') && (ch <= 'Z')) ||
			 (ch == ':') || 
			 (ch == '/') || 
			 (ch == '.') || 
			 (ch == ' ') || 
			 (ch == ',') || 
			 (ch == '?') || 
			 (ch == '-') || 
			 (ch == '_') || 
			 (ch == '(') || 
			 (ch == ')') || 
			 (ch == '[') || 
			 (ch == ']') || 
			 (ch == '{') || 
			 (ch == '}') || 
			 (ch == '#') || 
			 (ch == '+') || 
			 (ch == '*') || 
			 (ch == '^') || 
			 (ch == '%') || 
			 (ch == '!') || 
			 (ch == '|') || 
			 (ch == '=') ){
			 
			 os << ch;
		} 
		else if(ch == '"'){
			os << "&quot;";
		}
		else if(ch == '&'){
			os << "&amp;";
		}
		else if(ch == '>'){
			os << "&gt;";
		}
		else if(ch == '<'){
			os << "&lt;";
		}
		else if(ch == '\''){
			os << "&apos;";
		}
/*
		else if(ch == 'à'){
			os << "&#224;";
		}
		else if(ch == 'è'){
			os << "&#232;";
		}
		else if(ch == 'é'){
			os << "&#233;";
		}
		else if(ch == 'ì'){
			os << "&#236;";
		}
		else if(ch == 'ò'){
			os << "&#242;";
		}
		else if(ch == 'ù'){
			os << "&#249;";
		}
*/
		else {
			char tmp[10];
			sprintf(tmp, "&#%d;", ch&0x0FF);
			os << tmp;
		}
	}
	}catch(...)
	{
		return std::string("exception on utf8_encode");
	}
	return os.str();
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

static void set_option(char **options, const char *name, const char *value) {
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

void web_show_xml_cmd_response(struct mg_connection *conn, std::string command, std::string result, std::string error)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/xml\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n\r\n");
    mg_printf(conn, "%s", "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
	mg_printf(conn, "%s", "<cmd_result>");
	mg_printf(conn, "<command>%s</command>", command.c_str());
	mg_printf(conn, "<result>%s</result>", result.c_str());
	mg_printf(conn, "<error>%s</error>", error.c_str());
	mg_printf(conn, "%s", "</cmd_result>");
	return;
}


void web_show_404(struct mg_connection *conn, const struct mg_request_info *request_info, void *user_data)
{
	LOG_WARNING("received unmanaged call");
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/plain\r\n\r\n");
    mg_printf(conn, "%s", "Oops. File not found! ");
	return;
}


void web_manage_seturl_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{

	std::string method(request_info->request_method);
	std::string postdata;
	if (method == "POST") {
		//reading the post data that comes in
		int max_request=150000;
		int bytes = 0;
		char buffer[1000];
		while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
			postdata = postdata.append(buffer, bytes);
			if(postdata.length()>max_request){
				web_show_xml_cmd_response(conn, "seturl", "0", "too many bytes in POST");
				return;
			}
		}
	}


	char url[1024];
	if(request_info->query_string)
	{
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "url", url, sizeof(url)) == -1)
			web_show_xml_cmd_response(conn, "seturl", "0", "url not found");
		else{
			LOG_INFO( url );

			int refresh=-1;
			char s_refresh[10];
			if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "refresh", s_refresh, sizeof(s_refresh)) == -1)
			{
				try
				{
					refresh = atoi(s_refresh);
					if(refresh < 5)//il minimo intervallo di refresh e' 5 secondi
						refresh = -1;
				}
				catch(...)
				{
					LOG_ERROR( "eccezione in atoi(%s) of refresh", s_refresh );
					refresh=-1;
				}
			}

			SETURLSTRUCT* pStruct = new SETURLSTRUCT;
			pStruct->url = url;
			pStruct->postData = postdata.c_str();
			pStruct->refreshSecs = refresh;

			if(request_info->user_data != NULL)
			{
				try
				{
					CIEBrowserDlg *pDlg = static_cast < CIEBrowserDlg * >(request_info->user_data);
					pDlg->PostMessage(WM_SET_URL, (WPARAM)pStruct, 0);
				}catch(...){}
			}			
			web_show_xml_cmd_response(conn, "seturl", "1", "");
		}
	}
	else
		web_show_xml_cmd_response(conn, "seturl", "0", "url not found");
	return;
}


void web_manage_info_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/xml\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n\r\n");
    mg_printf(conn, "%s", "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
	mg_printf(conn, "%s", "<unit>");
	mg_printf(conn, "%s", "<module>");
    mg_printf(conn, "%s", "<type>browser</type>");
    mg_printf(conn, "<agent>IEBrowser</agent>");
	CString p;
	p.Format("%s", STRFILEVER);
	p.Replace(", ", ".");    
	mg_printf(conn, "<version>%s</version>", p);
	mg_printf(conn, "<address>%s</address>", g_params.webAddress);
	mg_printf(conn, "<port>%d</port>", g_params.nWebPort);
	mg_printf(conn, "<info>http://%s:%d/info</info>", g_params.webAddress, g_params.nWebPort);
    mg_printf(conn, "<exit>http://%s:%d/exit</exit>", g_params.webAddress, g_params.nWebPort);
    mg_printf(conn, "<seturl>http://%s:%d/seturl?url=NEWURL&amp;refresh=INTERVAL postdata in POST</seturl>", g_params.webAddress, g_params.nWebPort);
	
	std::string actual_url = utf8_encode(std::string(g_params.url));
	mg_printf(conn, "<actual_url>%s</actual_url>", actual_url.c_str());
	mg_printf(conn, "<actual_refresh>%d</actual_refresh>", g_params.refreshSecs);
	mg_printf(conn, "<actual_postdata>%s</actual_postdata>", g_params.postData.IsEmpty() ? "" : "present");
    mg_printf(conn, "<status>active</status>");
	mg_printf(conn, "<uptime>%ld</uptime>", time(NULL)-g_startTime);
	mg_printf(conn, "%s", "</module>");
	mg_printf(conn, "%s", "</unit>");



	return;
}

void web_manage_exit_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	LOG_INFO("exit - received call");

	web_show_xml_cmd_response(conn, "exit", "1", "");
	Sleep(300);
	if(request_info->user_data != NULL)
	{
		try
		{
			CIEBrowserDlg *pDlg = static_cast < CIEBrowserDlg * >(request_info->user_data);
			pDlg->PostMessage(WM_EXIT_APP, 0, 0);
//			pDlg->OnMsgExitApp(0, 0);
		}catch(...){}
	}
	return;
}

//Mongoose ver. 3.7
//static void * web_manager_callback( enum mg_event event, struct mg_connection *conn, const struct mg_request_info *request_info )
static void * web_manager_callback( enum mg_event event, struct mg_connection *conn )
{
	struct mg_request_info *request_info = mg_get_request_info(conn);//Mongoose ver. 3.7

    if( event == MG_NEW_REQUEST ) 
    {
		LOG_DEBUG("[%s] [%s]", request_info->uri, request_info->query_string);
		if(!strcmp( request_info->uri, "/exit" ))
		{
			web_manage_exit_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/seturl" ))
		{
			web_manage_seturl_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/info" ))
		{
			g_timeLastInfoCall = time(NULL);
			web_manage_info_request(conn, request_info);
		}
		else
		{
			return 0; // Let mongoose do its default handling
		}
		return "ok"; // We're done, tell mongoose

    }
 
    return 0; // Let mongoose do its default handling


}


/*NON FUNZIONA
static void stop_program(int num)
{
//	AfxMessageBox("Ctrl-C event received");
	ASSERT(AfxGetMainWnd() != NULL);
    AfxGetMainWnd()->SendMessage(WM_CLOSE);

//	exit(0);
}
*/

BEGIN_DHTML_EVENT_MAP(CIEBrowserDlg)
END_DHTML_EVENT_MAP()

CIEBrowserDlg::CIEBrowserDlg(CWnd* pParent /*=NULL*/)
	: CDHtmlDialog(CIEBrowserDlg::IDD, CIEBrowserDlg::IDH, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	
	m_bWasToolBarVisible=false;
}

void CIEBrowserDlg::DoDataExchange(CDataExchange* pDX)
{
	CDHtmlDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CIEBrowserDlg, CDialog)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	//}}AFX_MSG_MAP
	ON_WM_SIZE()
	ON_WM_DESTROY()
	ON_WM_TIMER()
	ON_MESSAGE(WM_EXIT_APP, OnMsgExitApp)
	ON_MESSAGE(WM_SET_URL, OnMsgSetUrl)
	ON_WM_CLOSE()
END_MESSAGE_MAP()


// CIEBrowserDlg message handlers

BOOL CIEBrowserDlg::OnInitDialog()
{
	CDHtmlDialog::OnInitDialog();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here
	g_startTime = time(NULL);
	g_timeLastInfoCall = time(NULL);

	if(g_params.fullscreen)
		BringToFullscreen();
	else{
		int top = -g_params.magnify_row * ((g_params.height * 1.0) / g_params.magnify_rows);
		int left = -g_params.magnify_col * ((g_params.width * 1.0) / g_params.magnify_cols);
		int bottom = (g_params.magnify_row + 1) * ((g_params.height * 1.0) / g_params.magnify_rows);
		int right = (g_params.magnify_col + 1) * ((g_params.width * 1.0) / g_params.magnify_cols);
		::SetWindowPos(m_hWnd, 
			HWND_NOTOPMOST, 
			   g_params.pos_x, 
			   g_params.pos_y, 
			   g_params.width, 
			   g_params.height,
			   SWP_SHOWWINDOW);

		if(g_params.topmost)
			::SetWindowPos(m_hWnd, 
				HWND_TOPMOST, 
			   g_params.pos_x, 
			   g_params.pos_y, 
			   g_params.width, 
			   g_params.height,
//			   SWP_SHOWWINDOW|SWP_NOSIZE);
			   SWP_NOMOVE|SWP_NOSIZE);
//			   SWP_SHOWWINDOW);

/*
		::SetWindowPos(m_hWnd, 
			HWND_NOTOPMOST, 
			   g_params.pos_x, 
			   g_params.pos_y, 
			   g_params.width, 
			   g_params.height,
			   SWP_SHOWWINDOW);

		if(g_params.topmost)
			::SetWindowPos(m_hWnd, 
				HWND_TOPMOST, 
			   g_params.pos_x, 
			   g_params.pos_y, 
			   g_params.width, 
			   g_params.height,
//			   SWP_SHOWWINDOW|SWP_NOSIZE);
			   SWP_NOMOVE|SWP_NOSIZE);
//			   SWP_SHOWWINDOW);
*/
	}

	if(g_params.nWebPort >= 0){
		// Initialize HTTP layer 
		LOG_INFO( "web_InitContext..");
		m_web_ctx = web_InitContext();
	}

	LPDISPATCH pDisp = GetIDispatch(FALSE);
	SetExternalDispatch(pDisp);

	//Disable JavaScript errors
	if(m_pBrowserApp != NULL)
		m_pBrowserApp->put_Silent(VARIANT_TRUE);

	if(g_params.url!="")
		StartNavigation();

	if(g_params.refreshSecs > 0)
	{
		if(SetTimer(ID_TIMER_REFRESH, g_params.refreshSecs * 1000, NULL) == 0)
			LOG_ERROR("SetTimer (%d) ID_TIMER_REFRESH failed", g_params.refreshSecs);
	}

	if((g_params.screenshot != "")&&(g_params.screenshotFreq > 0))
	{
		if(SetTimer(ID_TIMER_SCREENSHOT, g_params.screenshotFreq * 1000, NULL) == 0)
			LOG_ERROR("SetTimer (%d) ID_TIMER_SCREENSHOT failed", g_params.screenshotFreq);

		//salvo l'immagine di default
		SaveDefaultImage();

/*
		//elimino una vecchia shot
		CFileStatus status;
		if(CFile::GetStatus( g_params.screenshot, status ))
//		if(status.m_size>0)
		{
			// be sure to delete the file
			TRY
			{
				CFile::Remove(g_params.screenshot);
			}
			CATCH_ALL(e)
			{
				LOG_ERROR("Exception on CFile::Remove  %s", g_params.screenshot);
			}
			END_CATCH_ALL
				
		}
*/
	}

	if(g_params.bStandAlone == false){
		if(SetTimer(ID_TIMER_INFO_CONTROL, 45 * 1000, NULL) == 0){
			LOG_ERROR("SetTimer (%d) ID_TIMER_INFO_CONTROL failed", 45);
		}
	}

/*
	signal(SIGINT, stop_program);
	signal(SIGTERM, stop_program);
	signal(SIGBREAK, stop_program);
*/
	return TRUE;  // return TRUE  unless you set the focus to a control
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CIEBrowserDlg::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
/*
		CPaintDC dc(this); // device context for painting
		dc.SetBkColor(RGB(0,0,0));
		CRect rc;
		GetClientRect(&rc);
		dc.FillSolidRect(&rc, RGB(60,60,60));
*/
		CDHtmlDialog::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CIEBrowserDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

BOOL CIEBrowserDlg::PreTranslateMessage(MSG* pMsg)
{
	// TODO: Add your specialized code here and/or call the base class
	switch( pMsg->message )
	{
		case WM_KEYDOWN:
			if(pMsg->wParam == VK_ESCAPE) // Was it ESC?
			{
//				SaveScreenshot();
				LOG_CRIT("ESCAPE received, shutting down..");			   
				OnClose();
//				OnOK();
			}
			if(  (GetKeyState( VK_CONTROL ) < 0) && (pMsg->wParam == 0x43) ) //CTRL+C
			{
				LOG_CRIT("CTRL+C received, shutting down..");
				OnClose();
			}
			if(pMsg->wParam == VK_RETURN) // Was it ENTER?
			{
				//si evita di uscire con un invio
//				LOG_CRIT("ENTER received, skip..");			   
				return FALSE;
			}

			break;
		case WM_SYSKEYDOWN:
		case WM_SYSKEYUP:
			if(pMsg->wParam == VK_F4) // Was it ALT+F4?
			{
				LOG_CRIT("ALT+F4 received, shutting down..");
			   OnClose();
			}
			break;
		case WM_RBUTTONDOWN:
		case WM_MOUSEMOVE:
			break;
		default: 
//			TRACE("CWebResourceDlg::PreTranslateMessage [%X]\n", pMsg->message);
			break;
	}

	return CDHtmlDialog::PreTranslateMessage(pMsg);
}

void CIEBrowserDlg::OnSize(UINT nType, int cx, int cy)
{
	CDHtmlDialog::OnSize(nType, cx, cy);

	
	// TODO: Add your message handler code here
	WINDOWPLACEMENT wp;
	GetWindowPlacement(&wp);
//	wp.rcNormalPosition.right = cx;
//	wp.rcNormalPosition.bottom = cy;
//	MonitorFromRect()

	LOG_INFO("OnSize.. prima top=%d, left=%d, bottom=%d, right=%d", wp.rcNormalPosition.top, wp.rcNormalPosition.left, cy, cx);

	wp.rcNormalPosition.top = -g_params.magnify_row * ((cy * 1.0) / g_params.magnify_rows);
	wp.rcNormalPosition.left = -g_params.magnify_col * ((cx * 1.0) / g_params.magnify_cols);
	wp.rcNormalPosition.bottom = (g_params.magnify_row + 2) * ((cy * 1.0) / g_params.magnify_rows);
	wp.rcNormalPosition.right = (g_params.magnify_col + 2) * ((cx * 1.0) / g_params.magnify_cols);
	LOG_INFO("OnSize.. doppo top=%d, left=%d, bottom=%d, right=%d", wp.rcNormalPosition.top, wp.rcNormalPosition.left, wp.rcNormalPosition.bottom, wp.rcNormalPosition.right);


}


void CIEBrowserDlg::BringToFullscreen(){
	// Calculates span of display area
	HDC hDC = ::GetDC(NULL);
	int XSpan = GetDeviceCaps(hDC, HORZRES);
	int YSpan = GetDeviceCaps(hDC, VERTRES);
	::ReleaseDC(NULL, hDC);
/*
	// Calculates size of window elements
	int XBorder = GetSystemMetrics(SM_CXFRAME);
	int YCaption = GetSystemMetrics(SM_CYCAPTION);
	int YMenu = GetSystemMetrics(SM_CYMENU);
	int YBorder = GetSystemMetrics(SM_CYFRAME);

	// Calculates window origin and span for full screen mode
	CPoint Origin = CPoint(-XBorder, -YBorder - YCaption - YMenu);
	XSpan += 2 * XBorder, YSpan += 2 * YBorder + YMenu + YCaption;

	// Calculates full screen window rectangle
	CRect rectFull = CRect(Origin, CSize(XSpan, YSpan));
*/
	CRect rectFull = CRect(0, 0, XSpan-1, YSpan-1);
	TRACE("rectFull=[%d,%d,%d,%d]\n",rectFull.top, rectFull.left, rectFull.bottom, rectFull.right);

  	CWnd* pTaskBar = CWnd::FindWindow(_T("Shell_TrayWnd"),"");
	if(pTaskBar && ::IsWindow(*pTaskBar))
	{
		m_bWasToolBarVisible = pTaskBar->IsWindowVisible();
		if(m_bWasToolBarVisible)
			pTaskBar->ShowWindow(SW_HIDE);
	}

	// Shows window in full screen mode
//	MoveWindow(rectFull);
//	::SetWindowPos(m_hWnd, HWND_NOTOPMOST, 0, 0, XSpan-1, YSpan-1, SWP_NOMOVE|SWP_NOSIZE);
//	Const MY_HWND_NOTOPMOST = -2;
	::SetWindowPos(m_hWnd, 
				   HWND_NOTOPMOST, 
				   rectFull.left, 
				   rectFull.top, 
				   rectFull.right - rectFull.left, 
				   rectFull.bottom - rectFull.top, 
				   SWP_SHOWWINDOW);
	

//	m_browser.put_FullScreen(VARIANT_TRUE);
}




void CIEBrowserDlg::OnDestroy()
{
	CDHtmlDialog::OnDestroy();

	// TODO: Add your message handler code here
	if(m_web_ctx)
	{
		LOG_INFO( "mg_stop.." );
		mg_stop(m_web_ctx);
	}

	if(m_bWasToolBarVisible)
	{
  		CWnd* pTaskBar = CWnd::FindWindow(_T("Shell_TrayWnd"),"");
		if(pTaskBar && ::IsWindow(*pTaskBar) && !pTaskBar->IsWindowVisible())
		{
			pTaskBar->ShowWindow(SW_SHOW);
		}
	}
}

void CIEBrowserDlg::StartNavigation()
{
	if(g_params.url!="")
	{
		if(g_params.postData!="")
		{
			g_params.postData.Remove('\r');
			g_params.postData.Remove('\n');
		}
		std::string post = std::string(g_params.postData);
		int len = g_params.postData.GetLength();

		LOG_INFO( "%s", g_params.url);
		LOG_VERBOSE( "postdata: %s", g_params.postData);
		CDHtmlDialog::Navigate(g_params.url, 
								0, 
								NULL, 
								(g_params.postData!="") ? _T("Content-Type: application/x-www-form-urlencoded") : NULL, 
								(g_params.postData!="") ? (LPVOID)post.c_str() : NULL, 
								(g_params.postData!="") ? len : 0);

	}
}

void CIEBrowserDlg::OnTimer(UINT nIDEvent)
{
	// TODO: Add your message handler code here and/or call default
	if (nIDEvent==ID_TIMER_REFRESH) 
	{
		LOG_TRACE("now proceed to refresh the page");
		StartNavigation();
	}
	else if (nIDEvent==ID_TIMER_SCREENSHOT) 
	{
		LOG_TRACE("now proceed to get a screenshot of the page");
		SaveScreenshot();
	}
	else if (nIDEvent==ID_TIMER_INFO_CONTROL) 
	{
		time_t now = time(NULL);
		if (now - g_timeLastInfoCall > 60){
			//se non viene chiamato da + di 1 min...
			LOG_INFO("Game Over");
			OnOK();
			return;
		}
	}
	CDHtmlDialog::OnTimer(nIDEvent);
}

LRESULT CIEBrowserDlg::OnMsgExitApp( WPARAM wParam, LPARAM lParam ) 
{
	LOG_INFO( "OnMsgExitApp" );

	OnOK();
	return 0;
}

LRESULT CIEBrowserDlg::OnMsgSetUrl( WPARAM wParam, LPARAM lParam ) 
{
	SETURLSTRUCT* su = (SETURLSTRUCT*) wParam;
	if(!su)
		return 1;
	LOG_INFO( su->url );
	g_params.url = su->url;
	g_params.postData = su->postData;
	g_params.refreshSecs = su->refreshSecs;

	KillTimer(ID_TIMER_REFRESH);

	if(g_params.url!="")
		StartNavigation();

	if(g_params.refreshSecs > 0)
		if(SetTimer(ID_TIMER_REFRESH, g_params.refreshSecs * 1000, NULL) == 0)
			LOG_ERROR("SetTimer (%d) ID_TIMER_REFRESH failed", g_params.refreshSecs);

	delete su;
	return 0;
}


void CIEBrowserDlg::SaveScreenshot(void)
{
	if(g_params.screenshot == "")
		return;
	CDC* pDC = this->GetDC();
	HDC CopyDC;
	HBITMAP hBitmap;
	ULONG bWidth, bHeight;

	CopyDC = ::CreateCompatibleDC (pDC->m_hDC);

	CRect rect;
	GetClientRect(&rect);
	bWidth = rect.Width();
	bHeight = rect.Height();

	hBitmap = CreateCompatibleBitmap (pDC->m_hDC, bWidth, bHeight);

	SelectObject (CopyDC, hBitmap);
	            
	BitBlt (CopyDC,
		0,0,
		bWidth, bHeight,
		pDC->m_hDC,
		0, 0,
		SRCCOPY);
	            
	ReleaseDC(pDC);
	DeleteDC(CopyDC);

	//This is what I used to test the bitmap
	CImage image;
	image.Attach(hBitmap);
	image.Save(g_params.screenshot);
	LOG_DEBUG("[%s] [%s]", g_params.screenshot, "image saved");

}

void CIEBrowserDlg::SaveDefaultImage(void)
{
	if(g_params.screenshot == "")
		return;

	//This is what I used to test the bitmap
	CImage image;
	image.LoadFromResource(AfxGetInstanceHandle(), IDB_DEFAULT_IMAGE);
	image.Save(g_params.screenshot);
	LOG_DEBUG("[%s] [%s]", g_params.screenshot, "dafault image saved");

}

struct mg_context * CIEBrowserDlg::web_InitContext()
{
	if (g_params.webAddress.IsEmpty()|| (g_params.nWebPort<=0)) {
		LOG_WARNING("Inizializzazione WebContext saltata");
		return NULL;
	}
	char *options[MAX_WEB_OPTIONS];
	options[0] = NULL;
	char bindparam[50];
	memset(bindparam, 0x00, sizeof(bindparam));
	if(g_params.webAddress.CompareNoCase("localhost") == 0){
		sprintf(bindparam, "127.0.0.1:%d", g_params.nWebPort);
		g_params.webAddress = "127.0.0.1";
	}else
		sprintf(bindparam, "%s:%d", g_params.webAddress, g_params.nWebPort);

	if(g_params.debug)
	{
	//	set_option(options, "document_root", "C:\\SviluppoCVS\\QuadSuite\\src\\IEBrowser\\html\\www");
	//	set_option(options, "document_root", "./html");
		set_option(options, "enable_directory_listing", "yes");

	//	set_option(options, "cgi_interpreter", "F:\\software\\multimedia\\PHP\\php-5.2.17-nts\\php-cgi.exe");
	//	set_option(options, "cgi_interpreter", "C:\\SviluppoCVS\\QuadSuite\\src\\IEBrowser\\php5.2.17-nts\\php-cgi.exe");
	//	set_option(options, "cgi_interpreter", "./php5.2.17-nts/php-cgi.exe");
	//	set_option(options, "cgi_extensions", ".php,.htm");
	//	set_option(options, "cgi_environment", "FOO=BAR,BAZ=POO");
		set_option(options, "access_log_file", "mongoose-access.log");
		set_option(options, "error_log_file", "mongoose-error.log");
	}
             

//	set_option(ctx, "listening_ports", "localhost:8081"); //NOT OK
//	set_option(ctx, "listening_ports", "127.0.0.1:8081"); //OK
	set_option(options, "listening_ports", bindparam);
	set_option(options, "num_threads", "3");


    struct mg_context *ctx;
//	ctx = mg_start(web_manager_callback, this, (const char **) options);
	ctx = mg_start(&web_manager_callback, this, (const char **) options); //Mongoose ver. 3.7
	for (int i = 0; options[i] != NULL; i++) {
		free(options[i]);
	}
	if(ctx == NULL) {
		LOG_ERROR("ERRORE: WebContext non inizializzato");
		return NULL;
	}
	
	CString msg;
	msg.Format("mg_version:%s", mg_version());
	LOG_INFO(msg);
	msg.Format("WebContext inizializzato su %s", bindparam);
	LOG_INFO(msg);

	return ctx;
}


void CIEBrowserDlg::OnClose()
{
	// TODO: Add your message handler code here and/or call default
	LOG_WARNING("closing dialog..");
	
	CDHtmlDialog::OnClose();
	exit(2);
}
