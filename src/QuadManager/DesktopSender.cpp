#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#include <string>
#define stat _stat
#define mkdir _mkdir
#else
#include <unistd.h>
#endif


#include <signal.h>
#include <time.h>
#include <sys/types.h>

#include <sstream>
#include <iostream>

#include <tlab_config.h>
#include <cenpidprocess.h>
#include "DesktopSender.h"

#include "QuadConfig.h"
extern CQuadConfig g_config;
#include "stringutil.h"
#include "quad_manager_utils.h"
#include "Mp4ProxyUtils.h"

using namespace std;


#define CFG_VIDEOADDR	0	
#define CFG_VIDEOPORT	1
#define CFG_HEARTBEAT_MSG	2
#define CFG_STATIC		3
#define CFG_IDLE		4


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

CDesktopSender::CDesktopSender(CEngLog *pLogger)
{
	this->SetLogger(pLogger);
	m_timeStart =0;
	m_nCountRestart = 0;
	m_timeLastRestart = 0;
	m_sHbtMsg = std::string("");
	m_bStatic = false;
	m_bIdle = true;

	std::string inst = "";
	if(g_config.m_nInstance > 0)
		inst =  string("_") + CStringUtil::to_string(g_config.m_nInstance);
	m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("desktop_sender") + inst + string(".status");

	if (!LoadStatus()){
		Log(ENG_LOG_WARNING, "Impossibile caricare lo stato per il DesktopSender sovrascrivo");
		if (!SaveStatus()){
			Log(ENG_LOG_WARNING, "Impossibile salvare lo stato per il DesktopSender");
		}
	}

	if (!Init()){
		Log(ENG_LOG_WARNING, "Impossibile avviare il thread per gestire lo DesktopSender");
	}
}

CDesktopSender::~CDesktopSender(void)
{
	Log(ENG_LOG_DEBUG,  "Fermo il thread per gestire lo ScreenCapture");
	Destroy(true);
}

bool CDesktopSender::LoadStatus(){

	struct stat filestatus;
	if (stat(m_sFileStatus.c_str(), &filestatus) != 0 ) {
		Log(ENG_LOG_WARNING, "Impossibile trovare il file di stato %s",
			m_sFileStatus.c_str());
		return false;
	}

	CTlabConfig config;
	tlab_config_key_t keys[] = {		
		{ CFG_VIDEOADDR,   "videoaddr", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_VIDEOPORT,   "videoport", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_HEARTBEAT_MSG,	"heartbeat_msg", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_STATIC,   "static", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_IDLE,   "idle", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
	};
	int num_config_keys = sizeof(keys) / sizeof(tlab_config_key_t);
	
	if ( !config.Init(keys, num_config_keys, m_sFileStatus.c_str()) ) {
		char message[1024];
		CTlabConfig::GetLastError(message, 1024);
		Log(ENG_LOG_WARNING,  "Impossibile inizializzare il config con il file '%s' (%s)",
			m_sFileStatus.c_str(), message);
		return false;
	}

	
	m_bIdle = (config.GetInt(CFG_IDLE) == 1);
	m_bStatic = (config.GetInt(CFG_STATIC) == 1);
	m_sVideoAddr = config.GetString(CFG_VIDEOADDR);
	m_nVideoPort = config.GetInt(CFG_VIDEOPORT);
	m_sHbtMsg = config.GetString(CFG_HEARTBEAT_MSG);

	//alcuni controlli
	if((m_sVideoAddr.empty())||(m_nVideoPort <= 0)||((!m_bStatic)&&(m_sHbtMsg.empty())))
		m_bIdle = true;
	

	Log(ENG_LOG_DEBUG, "Ripristinato lo stato dal file %s", m_sFileStatus.c_str() );
	
	return true;	
}


bool CDesktopSender::SaveStatus(std::string sFileStatus){
	std::string sFileStatusPath;
	if(sFileStatus.empty())
		sFileStatusPath = m_sFileStatus;
	else
		sFileStatusPath = sFileStatus;
	FILE* fp = fopen(sFileStatusPath.c_str(), "w");
	if (fp == NULL) {
		Log(ENG_LOG_WARNING, "Impossibile aprire il file %s", sFileStatusPath.c_str());
		return false;
	}
	
	fprintf(fp, "idle=%d\n", m_bIdle );
	fprintf(fp, "static=%d\n", m_bStatic );
	fprintf(fp, "videoaddr=%s\n", m_sVideoAddr.c_str());
	fprintf(fp, "videoport=%d\n", m_nVideoPort );
	fprintf(fp, "heartbeat_msg=%s\n", m_sHbtMsg.c_str() );

	fclose(fp);

	Log(ENG_LOG_DEBUG_PARANOIC, "Salvato lo stato sul file %s", sFileStatusPath.c_str());
	return true;
}





std::string CDesktopSender::PrepareDesktopSenderCmdLine(){
	char sParamFps[1024];
	sprintf(sParamFps, "%d", g_config.m_nDesktopSenderFps); 
	char sParamGop[1024];
	sprintf(sParamGop, "%d", g_config.m_nDesktopSenderGop); 
	char sParamPort[1024];
//	sprintf(sParamPort, "%d", g_config.m_nDesktopSenderDestVideoPort); 
	sprintf(sParamPort, "%d", m_nVideoPort); 
	
	char sParamWidth[1024];
	if(g_config.m_nDesktopSenderWidth > 0)
		sprintf(sParamWidth, "%d", g_config.m_nDesktopSenderWidth); 
	else
		sprintf(sParamWidth, "%d", g_config.m_nQuadWidth);
	char sParamHeight[1024];
	if(g_config.m_nDesktopSenderHeight > 0)
		sprintf(sParamHeight, "%d", g_config.m_nDesktopSenderHeight); 
	else
		sprintf(sParamHeight, "%d", g_config.m_nQuadHeight);
	char sParamBitrate[1024];
	sprintf(sParamBitrate, "%d", g_config.m_nDesktopSenderBitrate); 
	char sParamGrabberWidth[1024];
	sprintf(sParamGrabberWidth, "%d", g_config.m_nQuadWidth); 
	char sParamGrabberHeight[1024];
	sprintf(sParamGrabberHeight, "%d", g_config.m_nQuadHeight); 
	char sParamGrabberStartX[1024];
	sprintf(sParamGrabberStartX, "%d", g_config.m_nOffsetX); 
	char sParamGrabberStartY[1024];
	sprintf(sParamGrabberStartY, "%d", g_config.m_nOffsetY); 

	std::string ipv4 = g_config.m_sQuadAddress;
	std::string sOutputVideoAddr = "";
	
	try{
		////////////////////////////////
		std::vector<std::string> octects = CStringUtil::split(ipv4, ".");
		for(int i=0; i< octects.size(); i++){
			if(i==0)
				sOutputVideoAddr = std::string("239");
			else
				sOutputVideoAddr += std::string(".") + octects[i];
		}

		////////////////////////////////
	}catch(...){}


	string params = g_config.m_sDesktopSenderParams.c_str();
	if(params.empty())
		return std::string("");
//	search_and_replace(params, string("$VIDEO_ADDRESS$"), sOutputVideoAddr);
	search_and_replace(params, string("$VIDEO_ADDRESS$"), m_sVideoAddr);

	search_and_replace(params, string("$VIDEO_PORT$"), string(sParamPort));
	search_and_replace(params, string("$BITRATE$"), string(sParamBitrate));
	search_and_replace(params, string("$WIDTH$"), string(sParamWidth));
	search_and_replace(params, string("$HEIGHT$"), string(sParamHeight));
	search_and_replace(params, string("$FPS$"), string(sParamFps));
	search_and_replace(params, string("$GOP$"), string(sParamGop));

	search_and_replace(params, string("$GRAB_X$"), string(sParamGrabberStartX));
	search_and_replace(params, string("$GRAB_Y$"), string(sParamGrabberStartY));
	search_and_replace(params, string("$GRAB_W$"), string(sParamGrabberWidth));
	search_and_replace(params, string("$GRAB_H$"), string(sParamGrabberHeight));



	Log(ENG_LOG_DEBUG,  "Command line params: %s", params);

	std::string sCommandLine="";
	sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(FFMPEG_SUBDIR) + string(EXE_FFMPEG);
	sCommandLine+= string(" ");	
	sCommandLine+= std::string(params);

	return sCommandLine;
}


bool CDesktopSender::StartDesktopSender(bool bStatic, std::string sVideoAddr, int nVideoPort, std::string sHbtMsg){
	m_bStatic = bStatic;
	m_sVideoAddr = sVideoAddr;
	m_nVideoPort = nVideoPort;
	m_sHbtMsg = sHbtMsg;

	return StartDesktopSender();
}
bool CDesktopSender::StartDesktopSender(void){
	if((m_sVideoAddr.empty())||(m_nVideoPort <= 0)||((!m_bStatic)&&(m_sHbtMsg.empty()))){
		Log(ENG_LOG_WARNING,  "Impossibile avviare il desktop sender. Mancano parametri");
		m_bIdle = true;
		if (!SaveStatus()){
			Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
		}
		return false;
	}

	m_bIdle = false;
	if (!SaveStatus()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}
	std::string * pCommandLine = NULL;
	pCommandLine = new std::string();
	if (pCommandLine==NULL){
		Log(ENG_LOG_WARNING,  "Problema nel generare la riga di comando. Non e' possibile attivare il DesktopSender");
		return false;
	}
	*pCommandLine = PrepareDesktopSenderCmdLine();

	if(strlen(pCommandLine->c_str()) <= 0){
		Log(ENG_LOG_WARNING,  "Nessuna riga di comando generata. Non e' possibile attivare il DesktopSender");
		return false;
	}

	Log(ENG_LOG_INFO, "command line DesktopSender: %s",  pCommandLine->c_str());    

	
	if (!SendMsg(MSG_TYPE_START_DESKTOP_SENDER, pCommandLine)){
		Log(ENG_LOG_WARNING,  "Problema nell'accodare la richiesta di avvio del DesktopSender al thread. Non e' possibile attivare il DesktopSender");
		SAFE_DELETE(pCommandLine);
		return false;
	}
	m_timeStart = time(NULL);
	
	return true;
}


void CDesktopSender::ParseMsg(unsigned int type, void* param1, int param2)
{
	switch (type) 
	{
		case MSG_TYPE_START_DESKTOP_SENDER: {
			Log(ENG_LOG_DEBUG_PARANOIC, "Ricevuto un messaggio di tipo MSG_TYPE_START_DESKTOP_SENDER");
			
			m_nCountRestart = 0;
			m_timeLastRestart = 0;
			m_timeLastHeartbeat = time(NULL);
			
			if (param1 == NULL) {
				Log(ENG_LOG_WARNING,  "Ricevuto un messaggio di tipo START senza parametro");
				break;
			}
			
			std::string* pCommandLine = (std::string*)param1;
			
			if (!m_PidDesktopSender.Init(pCommandLine->c_str(), false, false)){
				Log(ENG_LOG_WARNING,  "Thread: problema nell'istanza della riga di comando dello ScreenCapture");
				break;
			}
			if (!m_PidDesktopSender.Stop()){
				
			}
			if (!m_PidDesktopSender.Start()){
				Log(ENG_LOG_WARNING,  "Thread: problema nell'avvio di processo ScreenCapture");
			}
			Log(ENG_LOG_DEBUG_PARANOIC, "Avviato processo ScreenCapture: %s", pCommandLine->c_str());
			
			SAFE_DELETE(pCommandLine);
			break;
		}
		
		case MSG_TYPE_RESPAWN_DESKTOP_SENDER: {
			Log(ENG_LOG_DEBUG_PARANOIC, "Ricevuto un messaggio di tipo MSG_TYPE_RESPAWN_DESKTOP_SENDER");
			
			time_t now = time(NULL);

			if(!m_bStatic){
				if(( !m_sHbtMsg.empty() )&&(m_timeLastHeartbeat > 0)&&((now - m_timeLastHeartbeat) > MAX_HBT_SENDER_DELAY )){
					Log(ENG_LOG_WARNING,  "invio comando di stop per mancanza di heartbeat da parte del client");
					SendStopDesktopSender();
					break;
				}
			}


			int ret = m_PidDesktopSender.Respawn(); 
			if (ret == IS_ALIVE){
				Log(ENG_LOG_DEBUG_PARANOIC, "processo ScreenCapture attivo: %d", this->GetPid());
				if(m_nCountRestart > 2)
					m_nCountRestart = 0;
			}else if (ret == IS_RESTART){
				char cmdLine[8192];
				memset(cmdLine, 0x00, sizeof(cmdLine));
				m_PidDesktopSender.GetCommandLine(cmdLine);
				Log(ENG_LOG_DEBUG,  "processo ScreenCapture riavviato: %s", cmdLine);				
				m_nCountRestart++;
				m_timeLastRestart = time(NULL);
			}else{
				Log(ENG_LOG_DEBUG_PARANOIC, "processo ScreenCapture non attivo");

				if(!m_bIdle)
					m_nCountRestart++;
			}
			break;
		}
		case MSG_TYPE_KILL_DESKTOP_SENDER: {
			Log(ENG_LOG_DEBUG_PARANOIC, "Ricevuto un messaggio di tipo MSG_TYPE_KILL_DESKTOP_SENDER");
			
			bool ret = m_PidDesktopSender.Stop(); 
			
			m_nCountRestart = 0;
			m_timeLastRestart = 0;
			m_timeLastHeartbeat = 0;
			break;
		}
		default:
			break;
	}
}



void CDesktopSender::PurgeMsg(unsigned int type, void* param1, int param2)
{
	switch (type) {
		case MSG_TYPE_START_DESKTOP_SENDER:{
			
			std::string* pCommandLine = (std::string*)param1;
			SAFE_DELETE(pCommandLine);
			break;
		}
		case MSG_TYPE_RESPAWN_DESKTOP_SENDER: {
			
			break;
		}
		case MSG_TYPE_KILL_DESKTOP_SENDER: {
			
			break;
		}

	}
}


bool CDesktopSender::RespawnDesktopSender(){
	Log(ENG_LOG_DEBUG_PARANOIC, "RespawnDesktopSender()");
	
	if (!SendMsg(MSG_TYPE_RESPAWN_DESKTOP_SENDER)){
		Log(ENG_LOG_WARNING,  "Problema nell'accodare la richiesta di respawn del sender al thread.");
		return false;
	}

	
	return true;
}	

std::string CDesktopSender::GetStatus(){
	if(m_bIdle)
		return std::string("inactive");
	if (m_nCountRestart <= 0) {
		return std::string("active");
	}
	return std::string("malfunction");
}


std::string CDesktopSender::SendStopDesktopSender(void){
	m_sVideoAddr = "";
	m_nVideoPort = -1;	
	m_sHbtMsg = "";	
	m_bStatic = false;
	m_bIdle = true;
	bool ret = m_PidDesktopSender.Stop(); 		
	m_nCountRestart = 0;
	m_timeLastRestart = 0;
	m_timeLastHeartbeat = 0;
	if (!SaveStatus()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}
	return string("ok");

	ostringstream os1;
//	os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/desktop_sender/stop";
	os1 << g_config.m_sWebBase << "/desktop_sender/stop";
	std::string stopurl = os1.str();
	return OpenUrlGet(stopurl, this->GetLogger(), 200, 2000);


}
void CDesktopSender::StopDesktopSender()
{
	m_sVideoAddr = "";
	m_nVideoPort = -1;	
	m_sHbtMsg = "";	
	m_bStatic = false;
	m_bIdle = true;

	if (!SaveStatus()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}
	
	KillDesktopSender();
	return;
}
bool CDesktopSender::KillDesktopSender(void){
	if (!SendMsg(MSG_TYPE_KILL_DESKTOP_SENDER, 0, 0, false, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di kill del sender.");
		return false;
	}
	return true;

}

bool CDesktopSender::Heartbeat(std::string msg){
	if(m_sHbtMsg.empty())
		return false;
	if(m_sHbtMsg == msg){
		m_timeLastHeartbeat = time(NULL);
		return true;
	}
	return false;
}

