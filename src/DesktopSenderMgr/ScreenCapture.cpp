#include "stdafx.h"
#include "ScreenCapture.h"

#include "SenderConfig.h"
extern CSenderConfig g_config;
#include "stringutil.h"
#include "sender_manager_utils.h"

using namespace std;
/*
#define CFG_FPS				0
#define CFG_BITRATE			1
#define CFG_WIDTH			2
#define CFG_HEIGHT			3
#define CFG_FFMPEG_PARAMS	4
#define CFG_VLC_PARAMS		5
#define CFG_DEST_ADDRESS	6
#define CFG_DEST_PORT		7
#define CFG_SDP				8
#define CFG_FTP_ADDRESS		9
#define CFG_FTP_USER		10
#define CFG_FTP_PWD			11
*/

void Unescape(CString &uri)
{
	uri.Replace("&amp;", "&");
	///Ciclo per il controllo dei caratteri
	CString p;
	CString prima = uri;
	CString dopo = "";
	try
	{
		for(int i=0; i< prima.GetLength(); i++)
		{
			if((prima[i] == '%') &&(i < prima.GetLength()-2))
			{
				if(((((int)((byte)prima[i+1])>=48)&&((int)((byte)prima[i+1])<=57)) ||//caratteri numerici (tra 0 e 9)
					(((int)((byte)prima[i+1])>=65)&&((int)((byte)prima[i+1])<=70))) &&//caratteri tra A e F
				   ((((int)((byte)prima[i+2])>=48)&&((int)((byte)prima[i+2])<=57)) ||//caratteri numerici (tra 0 e 9)
					(((int)((byte)prima[i+2])>=65)&&((int)((byte)prima[i+2])<=70))))//caratteri tra A e F
				{
					char hex[5];
					memset(hex, 0x00, sizeof(hex));
					hex[0] = '0';
					hex[1] = 'X';
					hex[2] = prima[i+1];
					hex[3] = prima[i+2];
					int val=0;
					int ret = sscanf(hex, "%X", &val);
					p.Format("%c", val);
					dopo += (char)val;
					i += 2;
				}
				else
					dopo += prima[i];
			}
			else
				dopo += prima[i];
		}
	}
	catch(...)
	{
		return;
	}
	if(dopo.Compare(prima)!=0)
	{
		uri = dopo;
		TRACE("[%s] -> [%s]\n", prima, dopo);
	}
}

std::wstring s2ws(const std::string& s)
{
    int len;
    int slength = (int)s.length() + 1;
    len = MultiByteToWideChar(CP_ACP, 0, s.c_str(), slength, 0, 0); 
    std::wstring r(len, L'\0');
    MultiByteToWideChar(CP_ACP, 0, s.c_str(), slength, &r[0], len);
    return r;
}

std::string ws2s(const std::wstring& s)
{
    int len;
    int slength = (int)s.length() + 1;
    len = WideCharToMultiByte(CP_ACP, 0, s.c_str(), slength, 0, 0, 0, 0); 
    std::string r(len, '\0');
    WideCharToMultiByte(CP_ACP, 0, s.c_str(), slength, &r[0], len, 0, 0); 
    return r;
}

// 65001 is utf-8.
wchar_t *CodePageToUnicode(int codePage, const char *src)
{
    if (!src) return 0;
    int srcLen = strlen(src);
    if (!srcLen)
	{
	wchar_t *w = new wchar_t[1];
	w[0] = 0;
	return w;
	}
	
    int requiredSize = MultiByteToWideChar(codePage,
        0,
        src,srcLen,0,0);
	
    if (!requiredSize)
        {
        return 0;
        }
	
    wchar_t *w = new wchar_t[requiredSize+1];
    w[requiredSize] = 0;
	
    int retval = MultiByteToWideChar(codePage,
        0,
        src,srcLen,w,requiredSize);
    if (!retval)
        {
        delete [] w;
        return 0;
        }
	
    return w;
}
	
char *UnicodeToCodePage(int codePage, const wchar_t *src)
{
	if (!src) return 0;
	int srcLen = wcslen(src);
	if (!srcLen)
	{
	char *x = new char[1];
	x[0] = '\0';
	return x;
	}

	int requiredSize = WideCharToMultiByte(codePage,
		0,
		src,srcLen,0,0,0,0);

	if (!requiredSize)
		{
		return 0;
		}

	char *x = new char[requiredSize+1];
	x[requiredSize] = 0;

	int retval = WideCharToMultiByte(codePage,
		0,
		src,srcLen,x,requiredSize,0,0);
	if (!retval)
		{
		delete [] x;
		return 0;
		}

	return x;
}

CScreenCapture::CScreenCapture(CWnd* pParent)
{
	m_pParent = pParent;
	m_timeLastSdpUpload = time(NULL);
	m_timeStart =0;
	m_nCountRestart = 0;
	m_timeLastRestart = 0;
	m_sSdpText = std::string("");
	m_sHbtMsg = std::string("");

	if (!Init()){
		LOG_WARNING( "Impossibile avviare il thread per gestire lo ScreenCapture");
	}
}

CScreenCapture::~CScreenCapture(void)
{
	LOG_DEBUG( "Fermo il thread per gestire lo ScreenCapture");
	Destroy(true);
}


std::string CScreenCapture::PrepareScreenCaptureCmdLine(){
	char sParamFps[1024];
	sprintf(sParamFps, "%d", g_config.m_nScreenCaptureFps); 
	char sParamGop[1024];
	sprintf(sParamGop, "%d", g_config.m_nScreenCaptureGop); 
	char sParamPort[1024];
	sprintf(sParamPort, "%d", g_config.m_nScreenCaptureDestVideoPort); 
	char sParamWidth[1024];
	sprintf(sParamWidth, "%d", (g_config.m_nScreenCaptureWidth > 0) ? g_config.m_nScreenCaptureWidth : g_config.m_nScreenGrabberWidth); 
	char sParamHeight[1024];
	sprintf(sParamHeight, "%d", (g_config.m_nScreenCaptureHeight > 0) ? g_config.m_nScreenCaptureHeight : g_config.m_nScreenGrabberHeight); 
	char sParamBitrate[1024];
	sprintf(sParamBitrate, "%d", g_config.m_nScreenCaptureBitrate); 
	char sParamGrabberWidth[1024];
	sprintf(sParamGrabberWidth, "%d", g_config.m_nScreenGrabberWidth); 
	char sParamGrabberHeight[1024];
	sprintf(sParamGrabberHeight, "%d", g_config.m_nScreenGrabberHeight); 
	char sParamGrabberStartX[1024];
	sprintf(sParamGrabberStartX, "%d", g_config.m_nScreenGrabberStartX); 
	char sParamGrabberStartY[1024];
	sprintf(sParamGrabberStartY, "%d", g_config.m_nScreenGrabberStartY); 
	char sParamGrabberFPS[1024];
	sprintf(sParamGrabberFPS, "%d", g_config.m_nScreenGrabberMaxFps); 
	char sParamAudioPort[1024];
	sprintf(sParamAudioPort, "%d", g_config.m_nScreenCaptureDestAudioPort); 



	std::string sSdpPath="";
	if(!g_config.m_sScreenCaptureSdp.empty())
		sSdpPath = g_config.m_sHomeDir + string(STATUS_SUBDIR) + g_config.m_sScreenCaptureSdp;

	CString params = g_config.m_codecTemplate.GetCodecFFParams(g_config.m_sCurrentTemplateName.c_str(),
													g_config.m_sScreenCaptureDshowFilter.c_str(),
													g_config.m_sScreenCaptureDestAddress.c_str(),
													sParamPort,
													sParamWidth,
													sParamHeight,
													sParamBitrate,
													sParamFps,
													sParamGop,
													g_config.m_bScreenCaptureAudioActive,
													g_config.m_sScreenCaptureAudioDshowFilter.c_str(),
													sParamAudioPort,
													sSdpPath.c_str());
	if(params == "")
		return std::string("");
	LOG_DEBUG( "Command line params: %s", params);
	if(g_config.m_sScreenGrabberWindowTitle.empty())
	{
		CString grabparams = g_config.m_sScreenGrabberDesktopParams.c_str();
		grabparams.Replace("$GRAB_X$", sParamGrabberStartX);
		grabparams.Replace("$GRAB_Y$", sParamGrabberStartY);
		grabparams.Replace("$GRAB_W$", sParamGrabberWidth);
		grabparams.Replace("$GRAB_H$", sParamGrabberHeight);
		grabparams.Replace("$GRAB_FPS$", sParamGrabberFPS);
		params.Replace("$GRABBER_PARAMS$", grabparams);
	}else
	{
		CString grabparams = g_config.m_sScreenGrabberWindowParams.c_str();
/*
		CString title1 = g_config.m_sScreenGrabberWindowTitle.c_str();
		Unescape(title1);
//		title1.Replace('à', 0x085);

		// Convert ANSI (Windows-1252, i.e. CP1252) to utf-8:
		wchar_t *wText = CodePageToUnicode(1252, g_config.m_sScreenGrabberWindowTitle.c_str());	
		char *utf8Text = UnicodeToCodePage(65001, wText);
//		grabparams.Replace("$GRAB_WINDOW_TITLE$", utf8Text);
		char * a = "é"; 
		unsigned int x = (unsigned int) (unsigned char) a[0];
		char *cp850Text = UnicodeToCodePage(850, wText);
//		grabparams.Replace("$GRAB_WINDOW_TITLE$", cp850Text);

		char dst[1000];
		::AnsiToOem(g_config.m_sScreenGrabberWindowTitle.c_str(), dst);
//		grabparams.Replace("$GRAB_WINDOW_TITLE$", dst);

		int res;
		wchar_t buf[0x400];
		wchar_t *pbuf = buf;
		res = MultiByteToWideChar(CP_ACP, 0, title1, -1, buf, sizeof(buf)/sizeof(wchar_t));

//		std::wstring wtitle = s2ws(g_config.m_sScreenGrabberWindowTitle);
		std::wstring wtitle = wText;
		wstring str(L"Gestione attivit");
		str += L'\x00E0';
//		str += L'\x0085';
		str += L" Windows";
//		res = WideCharToMultiByte(CP_ACP, 0, str, lenW, ansi, lenA, NULL, NULL);
		std::string stitle = ws2s(wtitle);

//		std::string 
		std::wstring wtitle1 = s2ws(std::string(title1));

		std::string stitle1 = ws2s(str);
*/

		grabparams.Replace("$GRAB_WINDOW_TITLE$", g_config.m_sScreenGrabberWindowTitle.c_str());
//		grabparams.Replace("à", "&#224;");

		grabparams.Replace("$GRAB_FPS$", sParamGrabberFPS);
		params.Replace("$GRABBER_PARAMS$", grabparams);
	}
	std::string sCommandLine="";
	sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(FFMPEG_SUBDIR) + string(EXE_FFMPEG);
	sCommandLine+= string(" ");	
	sCommandLine+= std::string(params);

	return sCommandLine;
}


bool CScreenCapture::StartScreenCapture(void){
	if(!PrepareSdp()){
		LOG_WARNING( "Problema nel generare il file sdp. Non e' possibile attivare lo ScreenCapture");
//		return false;
	}
	std::string * pCommandLine = NULL;
	pCommandLine = new std::string();
	if (pCommandLine==NULL){
		LOG_WARNING( "Problema nel generare la riga di comando. Non e' possibile attivare lo ScreenCapture");
		return false;
	}
	*pCommandLine = PrepareScreenCaptureCmdLine();

	if(strlen(pCommandLine->c_str()) <= 0){
		LOG_WARNING( "Nessuna riga di comando generata. Non e' possibile attivare lo ScreenCapture");
		return false;
	}

	LOG_INFO( "command line ScreenCapture: %s",  pCommandLine->c_str());    

	
	if (!SendMsg(MSG_TYPE_START_SCREEN_CAPTURE, pCommandLine)){
		LOG_WARNING( "Problema nell'accodare la richiesta di avvio dello ScreenCapture al thread. Non e' possibile attivare lo ScreenCapture");
		SAFE_DELETE(pCommandLine);
		return false;
	}
//	m_sSdpText = "";
	m_timeLastSdpUpload = -2;//faccio saltare 2 giri all'upload del sdp
	m_timeStart = time(NULL);
	
	return true;
}


void CScreenCapture::ParseMsg(unsigned int type, void* param1, int param2)
{
	switch (type) 
	{
		case MSG_TYPE_START_SCREEN_CAPTURE: {
			LOG_PARANOIC( "Ricevuto un messaggio di tipo MSG_TYPE_START_SCREEN_CAPTURE");
			
			m_nCountRestart = 0;
			m_timeLastRestart = 0;
			m_timeLastHeartbeat = time(NULL);
			
			if (param1 == NULL) {
				LOG_WARNING( "Ricevuto un messaggio di tipo START senza parametro");
				break;
			}
			
			std::string* pCommandLine = (std::string*)param1;
			
			if (!m_PidScreenCapture.Init(pCommandLine->c_str(), false, false)){
				LOG_WARNING( "Thread: problema nell'istanza della riga di comando dello ScreenCapture");
				break;
			}
			if (!m_PidScreenCapture.Stop()){
				
			}
			if (!m_PidScreenCapture.Start()){
				LOG_WARNING( "Thread: problema nell'avvio di processo ScreenCapture");
			}
			LOG_PARANOIC( "Avviato processo ScreenCapture: %s", pCommandLine->c_str());
			
			SAFE_DELETE(pCommandLine);
			break;
		}
		
		case MSG_TYPE_RESPAWN: {
			LOG_PARANOIC( "Ricevuto un messaggio di tipo MSG_TYPE_RESPAWN");
			
			time_t now = time(NULL);

			if(( !m_sHbtMsg.empty() )&&(m_timeLastHeartbeat > 0)&&((now - m_timeLastHeartbeat) > MAX_HBT_DELAY )){
				LOG_WARNING( "invio comando di stop per mancanza di heartbeat da parte del client");
				SendStopScreenCapture();
				break;
			}

			//se m_timeLastSdpUpload < 0 significa che il processo è appena iniziato
			//gli faccio saltare qualche giro
			if(m_timeLastSdpUpload < 0)
				m_timeLastSdpUpload++;
			else if(((now - m_timeLastSdpUpload) > 30 * 60) && (UploadSdp())){
				m_timeLastSdpUpload = time(NULL);
			}

			int ret = m_PidScreenCapture.Respawn(); 
			if (ret == IS_ALIVE){
				LOG_PARANOIC( "processo ScreenCapture attivo: %d", this->GetPid());
				if(m_nCountRestart > 2)
					m_nCountRestart = 0;
			}else if (ret == IS_RESTART){
				char cmdLine[8192];
				memset(cmdLine, 0x00, sizeof(cmdLine));
				m_PidScreenCapture.GetCommandLine(cmdLine);
				LOG_DEBUG( "processo ScreenCapture riavviato: %s", cmdLine);				
				m_nCountRestart++;
				m_timeLastRestart = time(NULL);
			}else{
				LOG_PARANOIC( "processo ScreenCapture non attivo");
				if(g_config.m_bScreenCaptureActive)
					m_nCountRestart++;
			}
			break;
		}
		case MSG_TYPE_KILL_SCREEN_CAPTURE: {
			LOG_PARANOIC( "Ricevuto un messaggio di tipo MSG_TYPE_KILL_SCREEN_CAPTURE");
			
			bool ret = m_PidScreenCapture.Stop(); 
			
			m_nCountRestart = 0;
			m_timeLastRestart = 0;
			m_timeLastHeartbeat = 0;
			break;
		}
		default:
			break;
	}
}



void CScreenCapture::PurgeMsg(unsigned int type, void* param1, int param2)
{
	switch (type) {
		case MSG_TYPE_START_SCREEN_CAPTURE:{
			
			std::string* pCommandLine = (std::string*)param1;
			SAFE_DELETE(pCommandLine);
			break;
		}
		case MSG_TYPE_RESPAWN: {
			
			break;
		}
		case MSG_TYPE_KILL_SCREEN_CAPTURE: {
			
			break;
		}

	}
}


bool CScreenCapture::RespawnScreenCapture(){
	LOG_PARANOIC( "RespawnScreenCapture()");
	
	if (!SendMsg(MSG_TYPE_RESPAWN)){
		LOG_WARNING( "Problema nell'accodare la richiesta di respawn del viewer al thread.");
		return false;
	}

	
	return true;
}	

bool CScreenCapture::PrepareSdp(){
	if(g_config.m_sScreenCaptureSdp.empty())
		return false;


	char sParamFps[1024];
	sprintf(sParamFps, "%d", g_config.m_nScreenCaptureFps); 
	char sParamGop[1024];
	sprintf(sParamGop, "%d", g_config.m_nScreenCaptureGop); 
	char sParamWidth[1024];
	sprintf(sParamWidth, "%d", (g_config.m_nScreenCaptureWidth > 0) ? g_config.m_nScreenCaptureWidth : g_config.m_nScreenGrabberWidth); 
	char sParamHeight[1024];
	sprintf(sParamHeight, "%d", (g_config.m_nScreenCaptureHeight > 0) ? g_config.m_nScreenCaptureHeight : g_config.m_nScreenGrabberHeight); 
	char sParamBitrate[1024];
	sprintf(sParamBitrate, "%d", g_config.m_nScreenCaptureBitrate); 
	char sParamDestVideoPort[1024];
	sprintf(sParamDestVideoPort, "%d", g_config.m_nScreenCaptureDestVideoPort); 

	if(g_config.m_sCurrentTemplateName.empty())
		return true;
	bool	bHasSdp=false;
	bool	bHasExternalSdp=false;
	bool	bVideoOnly=false;
	g_config.m_codecTemplate.GetCodecProperties(g_config.m_sCurrentTemplateName.c_str(), bHasSdp, bHasExternalSdp, bVideoOnly);
	if((bHasExternalSdp) || (!bHasSdp))
		return true;
	CString sdp = g_config.m_codecTemplate.GetCodecSdp(g_config.m_sCurrentTemplateName.c_str(),
													g_config.m_sScreenCaptureDestAddress.c_str(),
													sParamDestVideoPort,
													sParamWidth,
													sParamHeight,
													sParamBitrate,
													sParamFps,
													sParamGop,
													false,
													"");

	if(sdp == "")
		return true;

	std::string sFilePath;
	sFilePath = g_config.m_sHomeDir + string(STATUS_SUBDIR) + g_config.m_sScreenCaptureSdp;

	FILE* fp;
	fp = fopen(sFilePath.c_str(), "w");
	if (fp == NULL) {
		return false;
	}
	fprintf(fp, "%s", sdp);
	fclose(fp);
	LOG_INFO( "Generato il file sdp: %s", g_config.m_sScreenCaptureSdp.c_str());
	return true;

}

bool CScreenCapture::UploadSdp(){
	if(g_config.m_sScreenCaptureSdp.empty())
		return false;
	if(g_config.m_sScreenCaptureFtpAddress.empty())
		return false;
	//se l'invio e' su UDP è inutile fare l'upload (finche' non ho capito come formattare l'sdp)
	//si ritorna "true" per non ripetere la chiamata continuamente
	if((g_config.m_sScreenCaptureAgent == AGENT_UDP_MULTICAST)||(g_config.m_sScreenCaptureAgent == AGENT_SRT))
		return true;

	std::string sdpPath;
	sdpPath = g_config.m_sHomeDir + string(STATUS_SUBDIR) + g_config.m_sScreenCaptureSdp;

	std::string sdpPathTemp;
	sdpPathTemp = sdpPath + string(".temp");
	
	FILE* f1;
	FILE* f2;
	f1=fopen(sdpPath.c_str(), "r+");
	if(f1==NULL)
	{
		LOG_ERROR( "fallita lettura del sdp <%s>", sdpPath.c_str() );
		return false;
	}
	f2=fopen(sdpPathTemp.c_str(), "w");
	if(f2==NULL)
	{
		LOG_ERROR( "fallita scrittura del sdp <%s>", sdpPathTemp.c_str() );
		fclose(f1);
		return false;
	}

	char buff[1000];
	while( !feof( f1 ) )
	{
		memset(buff, 0, sizeof(buff));
		fgets(buff, sizeof(buff), f1);
		if(strlen(buff)==0)
			continue;
		CString app=buff;
		if(app.Replace("SDP:", "") > 0)
			continue;
		if(app.Replace("sdp:", "") > 0)
			continue;
		fputs(app, f2);
	}

	fclose(f1);
	fclose(f2);

	//si sostituisce l'sdp
	remove(sdpPath.c_str());
	rename(sdpPathTemp.c_str(), sdpPath.c_str());
	
	if(g_config.m_sScreenCaptureFtpProtocol=="sftp"){
		search_and_replace(sdpPath, string("/"), string("\\"));
		std::string ftpHost = g_config.m_sScreenCaptureFtpAddress;
		std::string ftpDir = g_config.m_sScreenCaptureFtpDir;
		return SFTPUpload(sdpPath, ftpHost, ftpDir, g_config.m_sScreenCaptureSdp, g_config.m_sScreenCaptureFtpUser, g_config.m_sScreenCaptureFtpPwd);

	}
	std::string ftpHost = std::string("ftp://")+g_config.m_sScreenCaptureFtpAddress;
//	std::string ftpHost = g_config.m_sScreenCaptureFtpProtocol + std::string("://")+g_config.m_sScreenCaptureFtpAddress;
	std::string ftpDir = std::string("/");
	if(!g_config.m_sScreenCaptureFtpDir.empty())
		ftpDir = g_config.m_sScreenCaptureFtpDir;
	return FtpUpload(sdpPath, ftpHost, ftpDir, g_config.m_sScreenCaptureSdp, g_config.m_sScreenCaptureFtpUser, g_config.m_sScreenCaptureFtpPwd);

/*
	std::string ftpHost = std::string("ftp://")+g_config.m_sScreenCaptureFtpAddress;
	std::string ftpDir = std::string("/");
	return FtpUpload(sdpPathTemp, ftpHost, ftpDir, g_config.m_sScreenCaptureSdp, g_config.m_sScreenCaptureFtpUser, g_config.m_sScreenCaptureFtpPwd);
*/
	}

std::string CScreenCapture::GetStatus(){
	if(g_config.m_bScreenCaptureActive == false)
		return std::string("inactive");
	if (m_nCountRestart <= 0) {
		return std::string("active");
	}
	return std::string("malfunction");
}

std::string CScreenCapture::GetSdpText()
{
	std::string str = m_sSdpText;
	if(str.empty())
		return LoadSdp();
	return m_sSdpText;
	
}

std::string CScreenCapture::LoadSdp()
{
	ostringstream sdp;
	m_sSdpText = "";
	if(!g_config.m_sScreenCaptureSdp.empty())
	{
		std::string sdpPath;
		sdpPath = g_config.m_sHomeDir + string(STATUS_SUBDIR) + g_config.m_sScreenCaptureSdp;
		FILE* f1;
		f1=fopen(sdpPath.c_str(), "r+");
		if(f1!=NULL)
		{
			char buff[1000];
			while( !feof( f1 ) )
			{
				memset(buff, 0, sizeof(buff));
				fgets(buff, sizeof(buff), f1);
				if(strlen(buff)==0)
					continue;
				CString app=buff;
				if(app.Replace("SDP:", "") > 0)
					continue;
				if(app.Replace("sdp:", "") > 0)
					continue;
				if(app != "")
					sdp << app;
			}
			fclose(f1);
		}
	}
	m_sSdpText =  sdp.str();
	return m_sSdpText;
}

std::string CScreenCapture::SendStopScreenCapture(void){
	g_config.SetInt(CFG_ACTIVE, 0, true);
	g_config.m_bScreenCaptureActive = false;
	if(g_config.m_bScreenCaptureStatic==false){
		g_config.m_sScreenCaptureDestAddress = "";
		g_config.m_nScreenCaptureDestVideoPort = 0;
	}
	return string("ok");



	if(m_pParent){
		m_pParent->SendMessage(WM_STOP_SENDER, 0, 0);
	}else{
		g_config.SetInt(CFG_ACTIVE, 0, true);
		g_config.m_bScreenCaptureActive = false;
		bool ret = m_PidScreenCapture.Stop(); 		
		m_nCountRestart = 0;
		m_timeLastRestart = 0;
		m_timeLastHeartbeat = 0;
	}
	return string("ok");

	ostringstream os1;
	os1 << "http://" << g_config.m_sSenderAddress << ":" << g_config.m_nWebPort << "/stop_screen_capture" ;
	std::string stopurl = os1.str();
	LOG_DEBUG( "-->   %s", stopurl.c_str());
	return OpenUrlGet(stopurl, 2);
}

bool CScreenCapture::Heartbeat(std::string msg){
	if(m_sHbtMsg.empty())
		return false;
	if(m_sHbtMsg == msg){
		m_timeLastHeartbeat = time(NULL);
		return true;
	}
	return false;
}

bool CScreenCapture::SFTPUpload(std::string localFilePath,
			   std::string ftpHost,
			   std::string ftpDir,
			   std::string ftpRemoteFileName,
			   std::string ftpUser,
			   std::string ftpPassword)
{
	CString cmd;
	cmd.Format("%s%s%s", g_config.m_sHomeDir.c_str(), BIN_SUBDIR, EXE_WINSCP);
	CString params;
//	params.Format(" /ini=nul -timeout=3 -passive=on /command \"option confirm off\"  \"open sftp://%s:%s@%s%s -hostkey=\"\"*\"\"\" \"put \"\"%s\"\"\" \"exit\"", ftpUser.c_str(), ftpPassword.c_str(), ftpHost.c_str(), ftpDir.c_str(), localFilePath.c_str());
	params.Format(" /command \"option confirm off\" \"open sftp://%s:%s@%s%s -hostkey=\"\"*\"\"\" \"put \"\"%s\"\"\" \"exit\"", ftpUser.c_str(), ftpPassword.c_str(), ftpHost.c_str(), ftpDir.c_str(), localFilePath.c_str());
	LOG_DEBUG("upload SFTP di <%s> con winscp: %s", localFilePath.c_str(), params);

	DWORD startime = GetTickCount();
	SHELLEXECUTEINFO ShExecInfo = {0};
	ShExecInfo.cbSize = sizeof(SHELLEXECUTEINFO);
	ShExecInfo.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
	ShExecInfo.hwnd = NULL;
	ShExecInfo.lpVerb = NULL;
	ShExecInfo.lpFile = cmd;		
	ShExecInfo.lpParameters = params;	
	ShExecInfo.lpDirectory = NULL;
	ShExecInfo.nShow = SW_HIDE;
	ShExecInfo.hInstApp = NULL;	
	int ret = ShellExecuteEx(&ShExecInfo);
//		WaitForSingleObject(ShExecInfo.hProcess, INFINITE);
	DWORD rc;
	rc = WaitForSingleObject(ShExecInfo.hProcess, 3000);
	DWORD endtime = GetTickCount();
	LOG_TRACE("ShellExecuteEx in %d millis: ret = %d", endtime - startime, ret);
	if (rc != WAIT_OBJECT_0) {
		LOG_DEBUG("script fallito: rc = 0x00%X", rc);
	}
	else
	{
		LOG_DEBUG("script eseguito: rc = 0x00%X", rc);
		return true;
	}
	if(ret==0){
		switch((int)ShExecInfo.hInstApp)
		{
		case SE_ERR_FNF:
			LOG_ERROR( "ShellExecuteEx [%s] fallita: [%d][SE_ERR_FNF: File not found]", cmd, GetLastError() );
			break;
		case SE_ERR_PNF:
			LOG_ERROR( "ShellExecuteEx [%s] fallita: [%d][SE_ERR_PNF: Path not found]", cmd, GetLastError() );
			break;
		case SE_ERR_ACCESSDENIED:
			LOG_ERROR( "ShellExecuteEx [%s] fallita: [%d][SE_ERR_ACCESSDENIED: Access denied]", cmd, GetLastError() );
			break;
		case SE_ERR_OOM:
			LOG_ERROR( "ShellExecuteEx [%s] fallita: [%d][SE_ERR_OOM: Out of memory]", cmd, GetLastError() );
			break;
		case SE_ERR_DLLNOTFOUND:
			LOG_ERROR( "ShellExecuteEx [%s] fallita: [%d][SE_ERR_DLLNOTFOUND: Dynamic-link library not found]", cmd, GetLastError() );
			break;
		case SE_ERR_SHARE:
			LOG_ERROR( "ShellExecuteEx [%s] fallita: [%d][SE_ERR_SHARE: Cannot share an open file]", cmd, GetLastError() );
			break;
		case SE_ERR_DDETIMEOUT:
			LOG_ERROR( "ShellExecuteEx [%s] fallita: [%d][SE_ERR_DDETIMEOUT: DDE operation timed out]", cmd, GetLastError() );
			break;
		case SE_ERR_DDEFAIL:
			LOG_ERROR( "ShellExecuteEx [%s] fallita: [%d][SE_ERR_DDEFAIL: DDE operation failed]", cmd, GetLastError() );
			break;
		case SE_ERR_DDEBUSY:
			LOG_ERROR( "ShellExecuteEx [%s] fallita: [%d][SE_ERR_DDEBUSY: DDE operation is busy]", cmd, GetLastError() );
			break;
		case SE_ERR_NOASSOC:
			LOG_ERROR( "ShellExecuteEx [%s] fallita: [%d][SE_ERR_NOASSOC: File association not available]", cmd, GetLastError() );
			break;
		default:
			LOG_ERROR( "ShellExecuteEx [%s] fallita: [%d][err: %d]", cmd, GetLastError(), (int)ShExecInfo.hInstApp );
			break;
		}
		CloseHandle(ShExecInfo.hProcess);
	}
	return false;
}