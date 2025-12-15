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
#include <cenpidprocess.h>


#include "CViewerManager.h"

#include "QuadConfig.h"
extern CQuadConfig g_config;

#include "stringutil.h"
#include "quad_manager_utils.h"

using namespace std;

#include "PBCmdLineLib.h"


#include <atlimage.h>
#include "ximage.h"

extern bool g_want_stop;


#include "CQuadManager.h"
extern CQuadManager g_manager;


#define CFG_ID			0
#define CFG_POSX		1
#define CFG_POSY		2
#define CFG_ZOOM_FACTOR	3
#define CFG_ZOOM_POSX	4
#define CFG_ZOOM_POSY	5
#define CFG_W			6
#define CFG_H			7

#define CFG_CODEC		20
#define CFG_RTSP_URL	21
#define CFG_JPG_URL		22
#define CFG_VIDEO_ADDR	23	
#define CFG_VIDEO_PORT	24
#define CFG_TUNNEL_URL  25
#define CFG_LABEL		26
#define CFG_C_TEL		27
#define CFG_MEDIA		28

#define CFG_BROWSER_URL				29
#define CFG_BROWSER_POSTDATA		30
#define CFG_BROWSER_REFRESHRATE		31
#define CFG_BROWSERTYPE			32

#define CFG_BORDER_COLOR		33
#define CFG_BORDER_SIZE			34

#define CFG_MAGNIFY_ROWS		35
#define CFG_MAGNIFY_COLS		36
#define CFG_MAGNIFY_ROW			37
#define CFG_MAGNIFY_COL			38

#define CFG_VIDEOWALL_ID		39

#define CFG_FREESTANDING_X		40
#define CFG_FREESTANDING_Y		41
#define CFG_FREESTANDING_W		42
#define CFG_FREESTANDING_H		43
#define CFG_FREESTANDING_MAGNIFY_X		44
#define CFG_FREESTANDING_MAGNIFY_Y		45
#define CFG_FREESTANDING_MAGNIFY_W		46
#define CFG_FREESTANDING_MAGNIFY_H		47

#define CFG_HEARTBEAT_URL		48
#define CFG_EXTRAINFO			49
#define CFG_PLAYLIST_URL		50
#define CFG_ROLLING_URL			51
#define CFG_VIEWER_LOGO			52
#define CFG_VIEWER_TIMEOUT		53
#define CFG_VOD_TYPE			54
#define CFG_VOD_SERVICE			55
#define CFG_VOD_POSTDATA		56
#define CFG_VOD_DEST			57
#define CFG_VALIDATION_TIME		58
#define CFG_LABEL2				59


#define BRINGTOTOP_LOOP 90
#define HBT_LOOP 3
#define MAX_HBT_VIEWER_DELAY 30



static bool search_and_replace(string &str, const string &oldsubstr, const string &newsubstr) {
	std::string::size_type startidx;
	bool ret=false;
	startidx = str.find(oldsubstr);
	while(startidx != std::string::npos) {
		str.replace(startidx, oldsubstr.size(), newsubstr);
		ret = true;
		startidx = str.find(oldsubstr);
	}

/*
  string::size_type startidx;

  startidx = str.find(oldsubstr);
  if(startidx != string::npos) {
	str.replace(startidx, oldsubstr.size(), newsubstr);
	return true;
  }
*/
  return ret;
}


int ASCIIHash(int i, int k){
	//Effettua un hashing del carattere [i] con il carattere [k]
	//usando solo il set dei caratteri ASCII [caratteri da 32 a 126]
	int in, kn, an;
	if ((i >= 32) && (i <= 126)){ //tra 32(&nbsp;) e 126(~)
		in = i - 32; 
	}else 
		return i;

	if ((k >= 32) && (k <= 126)){ //tra 32(&nbsp;) e 126(~)
		kn = k - 32;
	}else 
		kn = 1;

	if((in + kn) > 94) //94 e' il numero di caratteri ammessi
		an = in + kn - 94;
	else
		an = in + kn;

	return an + 32;
}
int ASCIIDehash(int a, int k){
	//Passaggio inverso di hashing del carattere [i] con il carattere [k]
	//usando solo il set dei caratteri ASCII [caratteri da 32 a 126]
	int in, kn, an;
	if ((a >= 32) && (a <= 126)){ //tra 32(&nbsp;) e 126(~)
		an = a - 32;
	}else 
		return a;

	if ((k >= 32) && (k <= 126)){ //tra 32(&nbsp;) e 126(~)
		kn = k - 32;
	}else 
		kn = 1;


	if((an - kn) < 0)
		in = an - kn + 94; //94 e' il numero di caratteri ammessi
	else
		in = an - kn;

	return in + 32;
}






int AlphanumericHash(int i, int k){
	//Effettua un hashing del carattere [i] con il carattere [k]
	//usando solo il set dei caratteri alfanumerici [a-z A-Z 0-9]
	int in, kn, an;
	if ((i >= 48) && (i <= 57)){ //tra 0 e 9
		in = i - 48; 
	}else if ((i >= 65) && (i <= 90)){ //tra A e Z
		in = i - 65 + 10; 
	}else if ((i >= 97) && (i <= 122)){ //tra a e z
		in = i - 97 + 10 + 26;
	}else 
		return i;

	if ((k >= 48) && (k <= 57)){ //tra 0 e 9
		kn = k - 48;
	}else if ((k >= 65) && (k <= 90)){ //tra A e Z
		kn = k - 65 + 10;
	}else if ((k >= 97) && (k <= 122)){ //tra a e z
		kn = k - 97 + 10 + 26;
	}else 
		kn = 1;

	if((in + kn) > 61)
		an = in + kn - 62;
	else
		an = in + kn;

	if ((an >= 0) && (an <= 9)){
		return an + 48;
	}else if ((an >= 10) && (an <= 35)){
		return an + 65 - 10;
	}else if ((an >= 36) && (an <= 61)){
		return an + 97 - 10 - 26;
	}else 
		return 63;
}
int AlphanumericDehash(int a, int k){
	//Passaggio inverso di hashing del carattere [i] con il carattere [k]
	//usando solo il set dei caratteri alfanumerici [a-z A-Z 0-9]
	int in, kn, an;
	if ((a >= 48) && (a <= 57)){ //tra 0 e 9
		an = a - 48;
	}else if ((a >= 65) && (a <= 90)){ //tra A e Z
		an = a - 65 + 10;
	}else if ((a >= 97) && (a <= 122)){ //tra a e z
		an = a - 97 + 10 + 26;
	}else 
		return a;

	if ((k >= 48) && (k <= 57)){ //tra 0 e 9
		kn = k - 48;
	}else if ((k >= 65) && (k <= 90)){ //tra A e Z
		kn = k - 65 + 10;
	}else if ((k >= 97) && (k <= 122)){ //tra a e z
		kn = k - 97 + 10 + 26;
	}else 
		kn = 1;


	if((an - kn) < 0)
		in = an - kn + 62;
	else
		in = an - kn;

	if ((in >= 0) && (in <= 9)){
		return in + 48;
	}else if ((in >= 10) && (in <= 35)){
		return in + 65 - 10;
	}else if ((in >= 36) && (in <= 61)){
		return in + 97 - 10 - 26;
	}else 
		return 63;

}



string AlphanumericEncrypt(string input, string key) {
    string output = input;
       
	int rest = key.size() / sizeof(char);
	short unsigned int isize = input.size();
	short unsigned int k=0;
	short unsigned int i=0;
    short unsigned int klen=key.length();
	unsigned char anda, ii, kk;
	for(i=0;i<isize;i++){
		k = i % rest;
		if ((int (input[i]) <= 33) || (int (input[i]) >= 126)){
			continue;
		}
		ii = input[i];
		kk = key[k];
        anda = AlphanumericHash(ii, kk);
		output[i] = (unsigned char)anda;
	}
    return output;
}

string AlphanumericDecrypt(string input, string key) {
	string output = input;

	int rest = key.size() / sizeof(char);
	short unsigned int isize = input.size();
	short unsigned int k=0;
	short unsigned int i=0;
	unsigned char anda, x;
	for(i=0;i<isize;i++){
		k = i % rest;
		x = (unsigned char)input[i];
        anda = AlphanumericDehash(x, key[k]);
		output[i] = anda;
	}
    return output;
}



string ASCIIEncrypt(string input, string key) {
    string output = input;
       
	int rest = key.size() / sizeof(char);
	short unsigned int isize = input.size();
	short unsigned int k=0;
	short unsigned int i=0;
    short unsigned int klen=key.length();
	unsigned char x, ii;
	for(i=0;i<isize;i++){
		k = i % rest;
		ii = input[i];
        x = ASCIIHash(ii, key[k]);
		output[i] = (unsigned char)x;
	}
    return output;
}

string ASCIIDecrypt(string input, string key) {
	string output = input;

	int rest = key.size() / sizeof(char);
	short unsigned int isize = input.size();
	short unsigned int k=0;
	short unsigned int i=0;
	unsigned char x, ii;
	for(i=0;i<isize;i++){
		k = i % rest;
		ii = (unsigned char)input[i];
        x = ASCIIDehash(ii, key[k]);
		output[i] = (unsigned char)x;
	}
    return output;
}




static bool file_exists(std::string filename)
{
	struct stat filestatus;

	return ( stat(filename.c_str(), &filestatus) == 0);
}

static void my_log_function(int level, void* h, const char* message)
{
	CEngLog* pLogger = (CEngLog*)h;
	if (pLogger != NULL) {
		pLogger->LogMessage(level, message);
	}
}

static void startRtspTunnelStream(CEngLog *pLogger, std::string url_to_open)
{
	pLogger->Log(ENG_LOG_INFO, "startRtspTunnelStream [%s]",url_to_open.c_str());
	std::string sXMLrisposta = OpenUrlGet(url_to_open, pLogger, 200, 2000);
	if (sXMLrisposta.empty()){
		return ;
	}

	pLogger->Log(ENG_LOG_DEBUG_PARANOIC, "Ricevuto XML\n%s\n", sXMLrisposta.c_str());
	return;
}

static void startTunnelerStream(CEngLog *pLogger, std::string url_to_open, 
							  int *nStreamPort , int *nHbPort, 
							  std::string *sHbAddress, std::string *sHbMsg)
{
	
	
	
	url_to_open += "&type=external"; 
	
	std::string sXMLrisposta = OpenUrlGet(url_to_open, pLogger, 200, 2000);
	if (sXMLrisposta.empty()){
		
		
		return ;
	}

	std::string  port = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("port"));
	if(!port.empty())
		*nStreamPort = atoi(port.c_str());

	std::string  heartbeat_address = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("heartbeat_address"));
	if(!heartbeat_address.empty())
		*sHbAddress = heartbeat_address;

	std::string  heartbeat_port = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("heartbeat_port"));
	if(!heartbeat_port.empty())
		*nHbPort = atoi(heartbeat_port.c_str());

	std::string  heartbeat_msg = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("heartbeat_msg"));
	if(!heartbeat_msg.empty())
		*sHbMsg = heartbeat_msg;

	pLogger->Log(ENG_LOG_DEBUG, "startTunnelerStream [%s] -> [port=%s][heartbeat_address=%s][heartbeat_port=%s][heartbeat_msg=%s]",url_to_open.c_str(), port.c_str(), heartbeat_address.c_str(), heartbeat_port.c_str(), heartbeat_msg.c_str());

	pLogger->Log(ENG_LOG_DEBUG_PARANOIC, "Ricevuto XML\n%s\n", sXMLrisposta.c_str());
	return;
}



CViewerManager::CViewerManager(CEngLog *pLogger, int id, int nViewerWebPort, std::string sViewerWebAddress)
{
	this->SetLogger(pLogger);
	eng_thread_log_func_t func = my_log_function;
	CEngThread::SetThreadLogFunction(func, pLogger);
	m_PidViewer.SetProcessLogFunction(func, pLogger);

	Log(ENG_LOG_DEBUG_PARANOIC, "CViewerManager [%d] constructor ..", id);	

	m_nViewerType = STREAM_NONE;
	m_nViewerMode = MODE_DESKTOP;
	m_nViewerWebPort    = nViewerWebPort;
	m_sViewerWebAddress = sViewerWebAddress;
	m_nCountMalfunctions = 0;
	m_timeLastMalfunction = 0;

	m_sScreenshotPath = g_config.m_sHomeDir + string(IMG_SUBDIR) + CStringUtil::to_string(m_nViewerWebPort) + string(".jpg");
	m_sThumbnailPath = g_config.m_sHomeDir + string(IMG_SUBDIR) + string("thumb_") + CStringUtil::to_string(m_nViewerWebPort) + string(".jpg");

	m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("desktop_") + CStringUtil::to_string(g_config.m_nInstance) + string("_") + CStringUtil::to_string(id) + string(".status");


	if (!setDefaultValues()){
		Log(ENG_LOG_WARNING, "Impossibile resettare lo stato per viewer %d", id);
	}

	
	m_nId = id;
	m_nPosX = 0;
	m_nPosY = 0;
	m_w = 0;
	m_h = 0;
	m_sHbtUrl = "";
	m_timeLastHeartbeat = 0;

	
	if (!Init()){
		Log(ENG_LOG_WARNING, "Impossibile avviare il thread per gestire il viewer %d", id);
	}

	
	m_sViewerVersion = "1.0.0";
	m_sStatus = VIEWER_STATUS_ACTIVE;
}
CViewerManager::CViewerManager(CEngLog *pLogger, int id, 
							   int nViewerWebPort, std::string sViewerWebAddress, 
							   std::string sViewerLogFile, int nViewerLogLevel,
							   int nViewerType, int nViewerMode)
{
	this->SetLogger(pLogger);
	eng_thread_log_func_t func = my_log_function;
	CEngThread::SetThreadLogFunction(func, pLogger);
	m_PidViewer.SetProcessLogFunction(func, pLogger);

	Log(ENG_LOG_DEBUG_PARANOIC, "CViewerManager [%d] constructor ..", id);	

	m_nViewerType = nViewerType;
	m_nViewerMode = nViewerMode;

	m_nCountMalfunctions = 0;
	m_timeLastMalfunction = 0;
	m_nViewerWebPort = nViewerWebPort;
	m_sViewerWebAddress = sViewerWebAddress;
	
	m_nViewerLogLevel = nViewerLogLevel;
	m_sViewerLogFile = sViewerLogFile;

	m_sScreenshotPath = string("");
	m_sThumbnailPath = string("");

	std::string inst = "";
	if(g_config.m_nInstance > 0)
		inst =  CStringUtil::to_string(g_config.m_nInstance) + string("_");

	switch(m_nViewerMode)
	{
		case MODE_BROWSER:
			m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("browser_") + inst + CStringUtil::to_string(id) + string(".status");
			break;
		case MODE_VIDEOWALL:
			m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("videowall_") + inst + CStringUtil::to_string(id) + string(".status");
			break;
		case MODE_FREESTANDING:
			m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("fs_") + inst + CStringUtil::to_string(id) + string(".status");
			break;
		case MODE_ALARM:
			m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("alarm_") + inst + CStringUtil::to_string(id) + string(".status");
			break;
		case MODE_DESKEXTEND:
			m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("extender_") + inst + CStringUtil::to_string(id) + string(".status");
			break;
		case MODE_QUAD:
		default:
			m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("viewer_") + inst + CStringUtil::to_string(id) + string(".status");
			break;
	}

	if (!setDefaultValues()){
		Log(ENG_LOG_WARNING, "Impossibile resettare lo stato per viewer %d", id);
	}


	m_nId = id;
	m_nPosX = 0;
	m_nPosY = 0;
	m_w = 0;
	m_h = 0;
	m_sHbtUrl = "";
	m_timeLastHeartbeat = 0;

	if (!LoadConfig()){
		
		
		Log(ENG_LOG_WARNING, "Impossibile caricare lo stato per viewer %d, sovrascrivo", id);
		if (!SaveConfig()){
			
			
			Log(ENG_LOG_WARNING, "Impossibile salvare lo stato per viewer %d", id);
		}
	}

	
	if (!Init()){
		Log(ENG_LOG_WARNING, "Impossibile avviare il thread per gestire il viewer %d", id);
	}

	
	m_sViewerVersion = "1.0.0";
	m_sStatus = VIEWER_STATUS_ACTIVE;
}


CViewerManager::CViewerManager(CEngLog *pLogger, int id, int posx, int posy, int w, int h,
							   int nViewerWebPort, std::string sViewerWebAddress, 
							   std::string sViewerLogFile, int nViewerLogLevel,
							   int nViewerType, int nViewerMode)
{
	this->SetLogger(pLogger);
	eng_thread_log_func_t func = my_log_function;
	CEngThread::SetThreadLogFunction(func, pLogger);
	m_PidViewer.SetProcessLogFunction(func, pLogger);

	Log(ENG_LOG_DEBUG_PARANOIC, "CViewerManager [%d] constructor ..", id);	

	m_nViewerType = nViewerType;
	m_nViewerMode = nViewerMode;

	m_nCountMalfunctions = 0;
	m_timeLastMalfunction = 0;
	m_nViewerWebPort    = nViewerWebPort;
	m_sViewerWebAddress = sViewerWebAddress;
	
	m_nViewerLogLevel = nViewerLogLevel;
	m_sViewerLogFile = sViewerLogFile;

	m_sScreenshotPath = string("");
	m_sThumbnailPath = string("");

	std::string inst = "";
	if(g_config.m_nInstance > 0)
		inst =  CStringUtil::to_string(g_config.m_nInstance) + string("_");

	switch(m_nViewerMode)
	{
		case MODE_BROWSER:
			m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("browser_") + inst + CStringUtil::to_string(id) + string(".status");
			break;
		case MODE_VIDEOWALL:
			m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("videowall_") + inst + CStringUtil::to_string(id) + string(".status");
			break;
		case MODE_FREESTANDING:
			m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("fs_") + inst + CStringUtil::to_string(id) + string(".status");
			break;
		case MODE_ALARM:
			m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("alarm_") + inst + CStringUtil::to_string(id) + string(".status");
			break;
		case MODE_QUAD:
		default:
			m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("viewer_") + inst + CStringUtil::to_string(id) + string(".status");
			break;
	}

	

	if (!setDefaultValues()){
		Log(ENG_LOG_WARNING, "Impossibile resettare lo stato per viewer %d", id);
	}

	
	m_nId = id;
	m_nPosX = posx;
	m_nPosY = posy;
	m_w = w;
	m_h = h;
	m_sHbtUrl = "";
	m_timeLastHeartbeat = 0;

	if (!LoadConfig()){
		
		
		Log(ENG_LOG_WARNING, "Impossibile caricare lo stato per viewer %d, sovrascrivo", id);
		if (!SaveConfig()){
			
			
			Log(ENG_LOG_WARNING, "Impossibile salvare lo stato per viewer %d", id);
		}
	}

	
	if (!Init()){
		Log(ENG_LOG_WARNING, "Impossibile avviare il thread per gestire il viewer %d", id);
	}

	
	m_sViewerVersion = "1.0.0";
	m_sStatus = VIEWER_STATUS_ACTIVE;
}

int CViewerManager::GetActualPosX(void){

	int ret = -1;
	if (m_nZoomFactor == 1){
		ret = m_nPosX;
	}else if (m_nZoomFactor <= 0){
		ret = -1;
	}else{
		
		ret = m_nZoomPosX;
	}

	return ret;
}

int CViewerManager::GetActualPosY(void){

	int ret = -1;
	if (m_nZoomFactor == 1){
		ret = m_nPosY;
	}else if (m_nZoomFactor <= 0){
		ret = -1;
	}else{
		
		ret = m_nZoomPosY;
	}
	return ret;
}


void CViewerManager::SaveStatus(void){
	if((m_nViewerMode == MODE_FREESTANDING)||(m_nViewerMode == MODE_ALARM)){
		if((m_fs_w<=0)||(m_fs_h<=0)){
			m_sStatus = VIEWER_STATUS_PAUSED;
			return;
		}
		if(m_nViewerType==BROWSER_VIEWER){
			if((m_sBrowserType == BROWSER_TYPE_CHROME)||
				(m_sBrowserType == BROWSER_TYPE_IE)||
				(m_sBrowserType == BROWSER_TYPE_FIREFOX)||
				(m_sBrowserType == BROWSER_TYPE_QT)||
				(m_sBrowserType == BROWSER_TYPE_GENERIC)||
				(g_config.m_bBrowserExternal))
				m_sStatus = VIEWER_STATUS_ACTIVE;
			else
				m_sStatus = GetStatusFromViewer();
			return;
		}
		if (m_sCodec == CODEC_IDLE){
			m_sStatus = VIEWER_STATUS_INACTIVE;
			return;
		}else{
			m_sStatus = ((GetUptime() > 10) ? GetStatusFromViewer() : VIEWER_STATUS_ACTIVE);
			return;
		}
	}if((m_nViewerMode == MODE_DESKTOP)||
		(m_nViewerMode == MODE_DESKEXTEND)){
		m_sStatus = VIEWER_STATUS_ACTIVE;
		return;
	}else{
		if(m_nViewerType==BROWSER_VIEWER){
			if((m_sBrowserType == BROWSER_TYPE_CHROME)||
				(m_sBrowserType == BROWSER_TYPE_IE)||
				(m_sBrowserType == BROWSER_TYPE_FIREFOX)||
				(m_sBrowserType == BROWSER_TYPE_QT)||
				(m_sBrowserType == BROWSER_TYPE_GENERIC)||
				(g_config.m_bBrowserExternal))
				m_sStatus = VIEWER_STATUS_ACTIVE;
			else
				m_sStatus = ((GetUptime() > 10) ? GetStatusFromViewer() : VIEWER_STATUS_ACTIVE);
			return;
		}
		if (m_sCodec == CODEC_IDLE){
			m_sStatus = VIEWER_STATUS_INACTIVE;
			return;
		}else if (m_nZoomFactor <= 0){
			m_sStatus = VIEWER_STATUS_PAUSED;
			return;
		}else{
			m_sStatus = ((GetUptime() > 10) ? GetStatusFromViewer() : VIEWER_STATUS_ACTIVE);
			if(IsRolling() && (IsMalfunction())){
				ResetValidationTime();
			}
			return;
		}
	}
}


std::string CViewerManager::GetStatusFromViewer(void){

	
	std::string url_to_open = string("http://") + m_sViewerWebAddress;
	url_to_open+= string(":") + CStringUtil::to_string(m_nViewerWebPort) + string("/info");

	std::list <std::string> headers;
//	headers.push_back("Content-Type: application/x-www-form-urlencoded");
	headers.push_back("Content-Type: text/plain");
	headers.push_back("Connection: close");
	
	std::string sXMLrisposta = OpenUrlGet(url_to_open, this->GetLogger(), 50, 300, NULL, &headers);
	if (sXMLrisposta.empty()){
		Log(ENG_LOG_TRACE, "Failed to call viewer %d [%s]", m_nId, url_to_open.c_str());

		return "malfunction";
	}

	std::string  status = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("status"));
	std::string  version = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("version"));
	if(status.empty())
		return "inactive";
	if(!version.empty())
		this->m_sViewerVersion = version;
	return status;
}



CViewerManager::~CViewerManager(void){

	Log(ENG_LOG_DEBUG, "Fermo il thread per gestire il viewer %d [%d]", m_nId, m_PidViewer.GetPid());
//	KillViewer();
//	m_PidViewer.Stop();
	Destroy(true);
}



bool CViewerManager::setDefaultValues(void){
	m_nZoomFactor = 1;
	m_nZoomPosX = -1;
	m_nZoomPosY = -1;
	
	m_nMagnifyRows = 1;
	m_nMagnifyCols = 1;
	m_nMagnifyRow = 0;
	m_nMagnifyCol = 0;
	
	m_viewerValidationTime = "0";
	
	m_sCodec = "idle";
	m_sVideoAddr.clear();
	m_nVideoPort = -1;
	m_sRtsp_url.clear();
	m_sJpg_url.clear();
	m_sTunnelUrl.clear();
	m_sPlaylistUrl.clear();
	m_sRollingUrl.clear();

	m_sLabel.clear();
	m_sLabel2.clear();
	m_sExtraInfo.clear();
	m_sC_tel.clear();
	m_sMediaType.clear();
	m_sBorderColor.clear();
	m_sBorderSize.clear();
	m_sLogo.clear();
	m_nViewerTimeout = -1;

	m_sBrowserUrl.clear();
	m_sBrowserPostData.clear();
	m_nBrowserRefreshrate = -1;
	m_sBrowserType.clear();

	m_sVideowallId.clear();
	m_fs_x = 0;
	m_fs_y = 0;
	m_fs_w = 0;
	m_fs_h = 0;
	m_fs_magnify_x = 0;
	m_fs_magnify_y = 0;
	m_fs_magnify_w = 100;
	m_fs_magnify_h = 100;

	m_vod.service.type.clear();
	m_vod.service.source.clear();
	m_vod.service.url.clear();
	m_vod.service.postdata.clear();
	m_vod.dest.clear();
	m_vod.origin.clear();
	return true; 
}

bool CViewerManager::LoadConfig(){

	struct stat filestatus;
	if (stat(m_sFileStatus.c_str(), &filestatus) != 0 ) {
		Log(ENG_LOG_WARNING, "Impossibile trovare il file di stato %s",
			m_sFileStatus.c_str());
		return false;
	}

	CTlabConfig config;
	tlab_config_key_t keys[] = {
		
		{ CFG_ID,			"id", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_POSX,			"posx", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_POSY,			"posy", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_ZOOM_FACTOR,	"zoom_factor", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
		{ CFG_ZOOM_POSX,	"zoom_posx", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_ZOOM_POSY,	"zoom_posy", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_W,			"w", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_H,			"h", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		
		{ CFG_CODEC,		"codec", "GENERAL", T_string, CODEC_IDLE, DEFAULT_ACCEPTED},
		{ CFG_RTSP_URL,		"rtsp_url", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_JPG_URL,		"jpg_url", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_VIDEO_ADDR,   "video_addr", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_VIDEO_PORT,   "video_port", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_TUNNEL_URL,	"tunnel_url", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_PLAYLIST_URL,	"playlist_url", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_ROLLING_URL,	"rolling_url", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_LABEL,		"label", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_LABEL2,		"label2", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_EXTRAINFO,	"extra_info", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_C_TEL,		"c_tel", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_MEDIA,		"media", "GENERAL", T_string, "", DEFAULT_ACCEPTED},

		{ CFG_MAGNIFY_ROWS,	"magnify_rows", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
		{ CFG_MAGNIFY_COLS,	"magnify_cols", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
		{ CFG_MAGNIFY_ROW,	"magnify_row", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_MAGNIFY_COL,	"magnify_col", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},

		{ CFG_BROWSER_URL,		"browser_url", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_BROWSER_POSTDATA,		"browser_postdata", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_BROWSER_REFRESHRATE,		"browser_refreshrate", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_BROWSERTYPE,		"browser_type", "GENERAL", T_string, "", DEFAULT_ACCEPTED},

		{ CFG_BORDER_COLOR,		"border_color", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_BORDER_SIZE,		"border_size", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_VIEWER_LOGO,		"logo", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_VIEWER_TIMEOUT,	"viewer_timeout", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},

		{ CFG_VIDEOWALL_ID,		"videowall_id", "GENERAL", T_string, "", DEFAULT_ACCEPTED},

		{ CFG_FREESTANDING_X,	"freestanding_x", "GENERAL", T_float, "0.0", DEFAULT_ACCEPTED},
		{ CFG_FREESTANDING_Y,	"freestanding_y", "GENERAL", T_float, "0.0", DEFAULT_ACCEPTED},
		{ CFG_FREESTANDING_W,	"freestanding_w", "GENERAL", T_float, "0.0", DEFAULT_ACCEPTED},
		{ CFG_FREESTANDING_H,	"freestanding_h", "GENERAL", T_float, "0.0", DEFAULT_ACCEPTED},
		{ CFG_FREESTANDING_MAGNIFY_X,	"freestanding_magnify_x", "GENERAL", T_float, "0.0", DEFAULT_ACCEPTED},
		{ CFG_FREESTANDING_MAGNIFY_Y,	"freestanding_magnify_y", "GENERAL", T_float, "0.0", DEFAULT_ACCEPTED},
		{ CFG_FREESTANDING_MAGNIFY_W,	"freestanding_magnify_w", "GENERAL", T_float, "100.0", DEFAULT_ACCEPTED},
		{ CFG_FREESTANDING_MAGNIFY_H,	"freestanding_magnify_h", "GENERAL", T_float, "100.0", DEFAULT_ACCEPTED},
		{ CFG_HEARTBEAT_URL,		"hbt_url", "GENERAL", T_string, "", DEFAULT_ACCEPTED},

		{ CFG_VOD_TYPE,		"vod_type", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_VOD_SERVICE,	"vod_service", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_VOD_POSTDATA,	"vod_postdata", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_VOD_DEST,		"vod_dest", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_VALIDATION_TIME,	"validation_time", "GENERAL", T_string, "0", DEFAULT_ACCEPTED},
	};
	int num_config_keys = sizeof(keys) / sizeof(tlab_config_key_t);
	
	if ( !config.Init(keys, num_config_keys, m_sFileStatus.c_str()) ) {
		char message[1024];
		CTlabConfig::GetLastError(message, 1024);
		Log(ENG_LOG_WARNING,  "Impossibile inizializzare il config con il file '%s' (%s)",
			m_sFileStatus.c_str(), message);
		return false;
	}

	
	m_nZoomFactor = config.GetInt(CFG_ZOOM_FACTOR);
	m_nZoomPosX = config.GetInt(CFG_ZOOM_POSX);
	m_nZoomPosY = config.GetInt(CFG_ZOOM_POSY);

	m_nMagnifyRows = config.GetInt(CFG_MAGNIFY_ROWS);
	m_nMagnifyCols = config.GetInt(CFG_MAGNIFY_COLS);
	m_nMagnifyRow = config.GetInt(CFG_MAGNIFY_ROW);
	m_nMagnifyCol = config.GetInt(CFG_MAGNIFY_COL);

	m_sCodec = config.GetString(CFG_CODEC);
	m_sVideoAddr = config.GetString(CFG_VIDEO_ADDR);
	m_nVideoPort = config.GetInt(CFG_VIDEO_PORT);
	m_sRtsp_url = config.GetString(CFG_RTSP_URL);
	m_sJpg_url = config.GetString(CFG_JPG_URL);
	m_sTunnelUrl = config.GetString(CFG_TUNNEL_URL);

	m_sLabel = config.GetString(CFG_LABEL);
	m_sLabel2 = config.GetString(CFG_LABEL2);
	m_sC_tel = config.GetString(CFG_C_TEL);
	m_sMediaType = config.GetString(CFG_MEDIA);
	m_sBorderColor = config.GetString(CFG_BORDER_COLOR);
	m_sBorderSize = config.GetString(CFG_BORDER_SIZE);
	m_sLogo = config.GetString(CFG_VIEWER_LOGO);
	m_nViewerTimeout = config.GetInt(CFG_VIEWER_TIMEOUT);

	m_sBrowserUrl = config.GetString(CFG_BROWSER_URL);
	m_sBrowserPostData = config.GetString(CFG_BROWSER_POSTDATA);
	m_nBrowserRefreshrate = config.GetInt(CFG_BROWSER_REFRESHRATE);
	m_sBrowserType = config.GetString(CFG_BROWSERTYPE);
	
	m_sVideowallId = config.GetString(CFG_VIDEOWALL_ID);

	m_fs_x = (double)config.GetFloat(CFG_FREESTANDING_X);
	m_fs_y = (double)config.GetFloat(CFG_FREESTANDING_Y);
	m_fs_w = (double)config.GetFloat(CFG_FREESTANDING_W);
	m_fs_h = (double)config.GetFloat(CFG_FREESTANDING_H);
	m_fs_magnify_x = (double)config.GetFloat(CFG_FREESTANDING_MAGNIFY_X);
	m_fs_magnify_y = (double)config.GetFloat(CFG_FREESTANDING_MAGNIFY_Y);
	m_fs_magnify_w = (double)config.GetFloat(CFG_FREESTANDING_MAGNIFY_W);
	m_fs_magnify_h = (double)config.GetFloat(CFG_FREESTANDING_MAGNIFY_H);

	m_sHbtUrl = config.GetString(CFG_HEARTBEAT_URL);
	m_sExtraInfo = config.GetString(CFG_EXTRAINFO);
	m_sPlaylistUrl = config.GetString(CFG_PLAYLIST_URL);
	m_sRollingUrl = config.GetString(CFG_ROLLING_URL);

	m_vod.service.type = config.GetString(CFG_VOD_TYPE);
	m_vod.dest = config.GetString(CFG_VOD_DEST);
	m_vod.service.url = config.GetString(CFG_VOD_SERVICE);
	m_vod.service.postdata = config.GetString(CFG_VOD_POSTDATA);

	m_viewerValidationTime = config.GetString(CFG_VALIDATION_TIME);


	Log(ENG_LOG_DEBUG, "Ripristinato lo stato dal file %s", m_sFileStatus.c_str() );
	
	return true;	
}


bool CViewerManager::SaveConfig(std::string sFileStatus){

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
	
	fprintf(fp, "id=%d\n", m_nId );
	fprintf(fp, "posx=%d\n", m_nPosX );
	fprintf(fp, "posy=%d\n", m_nPosY );
	fprintf(fp, "zoom_factor=%d\n", m_nZoomFactor );
	fprintf(fp, "zoom_posx=%d\n", m_nZoomPosX );
	fprintf(fp, "zoom_posy=%d\n", m_nZoomPosY );
	fprintf(fp, "w=%d\n", m_w );
	fprintf(fp, "h=%d\n", m_h);
	
	fprintf(fp, "validation_time=%s\n", m_viewerValidationTime.c_str() );

	fprintf(fp, "codec=%s\n", m_sCodec.c_str() );
	fprintf(fp, "rtsp_url=%s\n", m_sRtsp_url.c_str() );
	fprintf(fp, "jpg_url=%s\n", m_sJpg_url.c_str() );
	fprintf(fp, "video_addr=%s\n", m_sVideoAddr.c_str());
	fprintf(fp, "video_port=%d\n", m_nVideoPort );
	fprintf(fp, "tunnel_url=%s\n", m_sTunnelUrl.c_str() );
	fprintf(fp, "playlist_url=%s\n", m_sPlaylistUrl.c_str() );
	fprintf(fp, "rolling_url=%s\n", m_sRollingUrl.c_str() );
	fprintf(fp, "hbt_url=%s\n", m_sHbtUrl.c_str() );
	fprintf(fp, "label=%s\n", m_sLabel.c_str() );
	fprintf(fp, "label2=%s\n", m_sLabel2.c_str() );
	fprintf(fp, "extra_info=%s\n", m_sExtraInfo.c_str() );
	fprintf(fp, "c_tel=%s\n", m_sC_tel.c_str() );
	fprintf(fp, "media=%s\n", m_sMediaType.c_str() );
	fprintf(fp, "border_color=%s\n", m_sBorderColor.c_str() );
	fprintf(fp, "border_size=%s\n", m_sBorderSize.c_str() );
	fprintf(fp, "logo=%s\n", m_sLogo.c_str() );
	fprintf(fp, "viewer_timeout=%d\n", m_nViewerTimeout );
	fprintf(fp, "magnify_rows=%d\n", m_nMagnifyRows );
	fprintf(fp, "magnify_cols=%d\n", m_nMagnifyCols );
	fprintf(fp, "magnify_row=%d\n", m_nMagnifyRow );
	fprintf(fp, "magnify_col=%d\n", m_nMagnifyCol );

	fprintf(fp, "browser_url=%s\n", m_sBrowserUrl.c_str() );
	fprintf(fp, "browser_postdata=%s\n", m_sBrowserPostData.c_str());
	fprintf(fp, "browser_refreshrate=%d\n", m_nBrowserRefreshrate );
	fprintf(fp, "browser_type=%s\n", m_sBrowserType.c_str() );

	fprintf(fp, "videowall_id=%s\n", m_sVideowallId.c_str() );

	fprintf(fp, "freestanding_x=%.2f\n", m_fs_x);
	fprintf(fp, "freestanding_y=%.2f\n", m_fs_y);
	fprintf(fp, "freestanding_w=%.2f\n", m_fs_w);
	fprintf(fp, "freestanding_h=%.2f\n", m_fs_h);
	fprintf(fp, "freestanding_magnify_x=%.2f\n", m_fs_magnify_x);
	fprintf(fp, "freestanding_magnify_y=%.2f\n", m_fs_magnify_y);
	fprintf(fp, "freestanding_magnify_w=%.2f\n", m_fs_magnify_w);
	fprintf(fp, "freestanding_magnify_h=%.2f\n", m_fs_magnify_h);

	fprintf(fp, "vod_type=%s\n", m_vod.service.type.c_str());
	fprintf(fp, "vod_dest=%s\n", m_vod.dest.c_str());
	fprintf(fp, "vod_service=%s\n", m_vod.service.url.c_str());
	fprintf(fp, "vod_postdata=%s\n", m_vod.service.postdata.c_str());
	fclose(fp);

	
	Log(ENG_LOG_DEBUG_PARANOIC, "Salvato la configurazione sul file %s", sFileStatusPath.c_str());

	return true;
}

bool CViewerManager::ResetInfo(int id, int posX, int posY){
	std::string inst = "";
	if(g_config.m_nInstance > 0)
		inst =  CStringUtil::to_string(g_config.m_nInstance) + string("_");
	string t_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("viewer_") + inst + CStringUtil::to_string(id) + string(".status");
	FILE* fp = fopen(t_sFileStatus.c_str(), "w");
	if (fp == NULL) {
		Log(ENG_LOG_WARNING, "Impossibile aprire il file %s",
				t_sFileStatus.c_str());
		return false;
	}
	
	fprintf(fp, "id=%d\n", id );
	fprintf(fp, "posx=%d\n", posX );
	fprintf(fp, "posy=%d\n", posY );
	fprintf(fp, "zoom_factor=1\n" );
	fprintf(fp, "zoom_posx=-1\n" );
	fprintf(fp, "zoom_posy=-1\n" );
	fprintf(fp, "w=200\n" );
	fprintf(fp, "h=150\n");
	
	fprintf(fp, "codec=idle\n" );
	fprintf(fp, "rtsp_url=\n" );
	fprintf(fp, "jpg_url=\n" );
	fprintf(fp, "video_addr=\n");
	fprintf(fp, "video_port=-1\n");
	fprintf(fp, "tunnel_url=\n" );
	fprintf(fp, "label=\n" );
	fprintf(fp, "label2=\n" );
	fprintf(fp, "c_tel=\n" );
	fprintf(fp, "media=\n" );
	fprintf(fp, "magnify_rows=1\n" );
	fprintf(fp, "magnify_cols=1\n" );
	fprintf(fp, "magnify_row=0\n" );
	fprintf(fp, "magnify_col=0\n" );

	fprintf(fp, "browser_url=\n" );
	fprintf(fp, "browser_postdata=\n");
	fprintf(fp, "browser_refreshrate=-1\n" );

	fprintf(fp, "videowall_id=\n" );

	fprintf(fp, "freestanding_x=0\n");
	fprintf(fp, "freestanding_y=0\n");
	fprintf(fp, "freestanding_w=0\n");
	fprintf(fp, "freestanding_h=0\n");
	fprintf(fp, "freestanding_magnify_x=0\n");
	fprintf(fp, "freestanding_magnify_y=0\n");
	fprintf(fp, "freestanding_magnify_w=100\n");
	fprintf(fp, "freestanding_magnify_h=100\n");

	fprintf(fp, "vod_type=\n");
	fprintf(fp, "vod_source=\n");
	fprintf(fp, "vod_dest=\n");
	fprintf(fp, "vod_postdata=\n");

	fclose(fp);

	
	Log(ENG_LOG_DEBUG_PARANOIC, "Salvato lo stato sul file %s", t_sFileStatus.c_str());

	return true;
}


void CViewerManager::StopAlarmViewer()
{
	m_fs_x = 0;
	m_fs_y = 0;
	m_fs_w = 0;
	m_fs_h = 0;
	m_fs_magnify_x = 0;
	m_fs_magnify_y = 0;
	m_fs_magnify_w = 100;
	m_fs_magnify_h = 100;

	if (!SaveConfig()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}
	
	KillViewer();
	return;
}

bool CViewerManager::StartAlarmViewer(void){
	if(!this->m_vod.service.source.empty()){
		RequestVODService();
	}

	
	if (!SaveConfig()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}
	
	
	if ((m_fs_w <= 0)||(m_fs_h <= 0)){
		
		KillViewer();
		Log(ENG_LOG_DEBUG, "Questo viewer [%d] e' spento, non avvio", m_nId);
		return true;  
	}


	
	std::string * pCommandLine = NULL;
	pCommandLine = new std::string();
	if (pCommandLine==NULL){
		Log(ENG_LOG_WARNING, "Problema nel generare la riga di comando. Non e' possibile attivare il viewer");
		return false;
	}
	*pCommandLine = PrepareAlarmCmdLine();

	Log(ENG_LOG_INFO, "command line viewer %d: %s", m_nId,  pCommandLine->c_str());    

	
	if (!SendMsg(MSG_TYPE_START_VIEWER, pCommandLine, 0, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di avvio del viewer al thread. Non e' possibile attivare il viewer");
		SAFE_DELETE(pCommandLine);
		return false;
	}
	
	return true;
}

bool CViewerManager::StartAlarmViewer(double x, double y, double w, double h){

	m_fs_x = x;
	m_fs_y = y;
	m_fs_w = w;
	m_fs_h = h;

	return StartAlarmViewer();
}

bool CViewerManager::StartAlarmViewer(double x, double y, double w, double h,
											 std::string sCodec, std::string sRtsp_url, std::string sJpg_url, 
											 std::string sVideoAddr, int nVideoPort,
											 std::string sTunnelUrl, std::string sMediaType,
											 std::string sLabel, std::string sC_tel, 
											 std::string sBorderColor, std::string sBorderSize,
											 std::string sHbtUrl,
											 std::string sEventId, std::string sExtraInfo,
											 std::string sLogo,
											 int nAlarmTimeout)
{
	m_sCodec     = sCodec;
	m_sRtsp_url  = sRtsp_url;
	m_sJpg_url   = sJpg_url;
	m_sVideoAddr = sVideoAddr;
	m_nVideoPort = nVideoPort;
	m_sTunnelUrl = sTunnelUrl;
	m_sMediaType = sMediaType;
	m_sLabel	 = sLabel;
	m_sC_tel	 = sC_tel;
	m_sBorderColor = sBorderColor;
	m_sBorderSize = sBorderSize;
	m_sVideowallId = sEventId;
	m_sHbtUrl = sHbtUrl;
	m_sExtraInfo = sExtraInfo;
	m_sPlaylistUrl = "";
	m_sRollingUrl = "";
	m_sLogo = sLogo;
	m_timeStartViewer = time(NULL);
	m_nViewerTimeout = nAlarmTimeout;

	SetValidationTime();

	return StartAlarmViewer(x, y, w, h);
}

bool CViewerManager::StartAlarmRolling(double x, double y, double w, double h,
								 std::string sRollingUrl, std::string sLabel, std::string sC_tel, 
								 std::string sBorderColor, std::string sBorderSize,
								 std::string sEventId, std::string sExtraInfo,
								 std::string sLogo,
								 int nAlarmTimeout)
{
	m_sRollingUrl = sRollingUrl;
	m_sCodec     = std::string(CODEC_H264);
	m_sLabel	 = sLabel;
	m_sC_tel	 = sC_tel;
	m_sBorderColor = sBorderColor;
	m_sBorderSize = sBorderSize;
	m_sExtraInfo = sExtraInfo;
	m_sPlaylistUrl = "";
	m_sVideowallId = sEventId;
	m_sLogo = sLogo;
	m_timeStartViewer = time(NULL);
	m_nViewerTimeout = nAlarmTimeout;

	SetValidationTime();

	return StartAlarmViewer(x, y, w, h);
}




void CViewerManager::CopyFromViewer(CViewerManager* pViewer)
{
	m_sCodec     = pViewer->GetCodec();
	m_sRtsp_url  = pViewer->GetRtspUrl();
	m_sJpg_url   = pViewer->GetJpgUrl();
	m_sVideoAddr = pViewer->GetVideoAddr();
	m_nVideoPort = pViewer->GetVideoPort();
	m_sTunnelUrl = pViewer->GetTunnelUrl();
	m_sMediaType = pViewer->GetMediaType();
	m_sLabel	 = pViewer->GetLabel();
	m_sLabel2	 = pViewer->GetLabel2();
	m_sC_tel	 = pViewer->GetCTel();
	m_sBorderColor = pViewer->GetBorderColor();
	m_sBorderSize = pViewer->GetBorderSize();
	m_sLogo = pViewer->GetLogo();
	m_nViewerTimeout = pViewer->GetViewerTimeout();
	m_timeStartViewer = pViewer->m_timeStartViewer;
	m_sBrowserUrl = pViewer->GetBrowserUrl();
	m_sBrowserPostData = pViewer->GetBrowserPostdataRaw();
	m_nBrowserRefreshrate = pViewer->GetBrowserRefreshrate();
	m_sBrowserType = pViewer->GetBrowserType();
	m_sVideowallId = pViewer->GetVideowallId();
	m_sHbtUrl = pViewer->GetHbtUrl();
	m_sExtraInfo = pViewer->GetExtraInfo();
	m_sPlaylistUrl = pViewer->GetPlaylistUrl();
	m_sRollingUrl = pViewer->GetRollingUrl();

	return;
}




void CViewerManager::StopFreestandingViewer()
{
	m_fs_x = 0;
	m_fs_y = 0;
	m_fs_w = 0;
	m_fs_h = 0;
	m_fs_magnify_x = 0;
	m_fs_magnify_y = 0;
	m_fs_magnify_w = 100;
	m_fs_magnify_h = 100;

	if (!SaveConfig()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}
	
	KillViewer();
	return;
}


bool CViewerManager::StartFreestandingViewer(void){

	
	if (!SaveConfig()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}
	
	
	if ((m_fs_w <= 0)||(m_fs_h <= 0)){
		
		KillViewer();
		Log(ENG_LOG_DEBUG, "Questo viewer [%d] e' spento, non avvio", m_nId);
		return true;  
	}


	
	std::string * pCommandLine = NULL;
	pCommandLine = new std::string();
	if (pCommandLine==NULL){
		Log(ENG_LOG_WARNING, "Problema nel generare la riga di comando. Non e' possibile attivare il viewer");
		return false;
	}
	*pCommandLine = PrepareFreestandingViewerCmdLine();

	Log(ENG_LOG_INFO, "command line viewer %d: %s", m_nId,  pCommandLine->c_str());    

	
	if (!SendMsg(MSG_TYPE_START_VIEWER, pCommandLine, 0, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di avvio del viewer al thread. Non e' possibile attivare il viewer");
		SAFE_DELETE(pCommandLine);
		return false;
	}
	
	return true;
}

bool CViewerManager::StartFreestandingViewer(double x, double y, double w, double h, double zoom_x, double zoom_y, double zoom_w, double zoom_h){

	m_fs_x = x;
	m_fs_y = y;
	m_fs_w = w;
	m_fs_h = h;
	m_fs_magnify_x = zoom_x;
	m_fs_magnify_y = zoom_y;
	m_fs_magnify_w = zoom_w;
	m_fs_magnify_h = zoom_h;

	return StartFreestandingViewer();
}

bool CViewerManager::StartFreestandingViewer(double x, double y, double w, double h,
											 std::string sCodec, std::string sRtsp_url, std::string sJpg_url, 
											 std::string sVideoAddr, int nVideoPort,
											 std::string sTunnelUrl, std::string sMediaType,
											 std::string sLabel, std::string sC_tel, 
											 std::string sBorderColor, std::string sBorderSize,
											 double zoom_x, double zoom_y, double zoom_w, double zoom_h,
											 std::string sUrl, std::string sPostdata, int nRefreshrate,
											 std::string sVideowallId, std::string sHbtUrl,
											 std::string sExtraInfo)
{
	m_sCodec     = sCodec;
	m_sRtsp_url  = sRtsp_url;
	m_sJpg_url   = sJpg_url;
	m_sVideoAddr = sVideoAddr;
	m_nVideoPort = nVideoPort;
	m_sTunnelUrl = sTunnelUrl;
	m_sMediaType = sMediaType;
	m_sLabel	 = sLabel;
	m_sC_tel	 = sC_tel;
	m_sBorderColor = sBorderColor;
	m_sBorderSize = sBorderSize;
	m_sBrowserUrl = sUrl;
	m_sBrowserPostData = sPostdata;
	m_nBrowserRefreshrate = nRefreshrate;
	m_sVideowallId = sVideowallId;
	m_sHbtUrl = sHbtUrl;
	m_sExtraInfo = sExtraInfo;
	m_sPlaylistUrl = "";
	m_sRollingUrl = "";

	SetValidationTime();

	return StartFreestandingViewer(x, y, w, h, zoom_x, zoom_y, zoom_w, zoom_h);
}



bool CViewerManager::StartViewer(void){
	if(!this->m_vod.service.source.empty()){
		RequestVODService();
	}
	
	if (!SaveConfig()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}
	
	if(m_sCodec == CODEC_IDLE)
		m_sStatus = VIEWER_STATUS_INACTIVE;
	else
		m_sStatus = VIEWER_STATUS_ACTIVE;
	
	if (m_nZoomFactor <= 0){
		KillViewer();
		Log(ENG_LOG_INFO, "Questo viewer ha zoomfactor <=0, quindi e' in pausa, non avvio");
		m_sStatus = VIEWER_STATUS_PAUSED;
		return true;  
	}

	
	std::string * pCommandLine = NULL;
	pCommandLine = new std::string();
	if (pCommandLine==NULL){
		Log(ENG_LOG_WARNING, "Problema nel generare la riga di comando. Non e' possibile attivare il viewer");
		return false;
	}
	*pCommandLine = PrepareViewerCmdLine();

	Log(ENG_LOG_DEBUG, "command line viewer %d: %s", m_nId,  pCommandLine->c_str());    

	
	if (!SendMsg(MSG_TYPE_START_VIEWER, pCommandLine, 0, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di avvio del viewer al thread. Non e' possibile attivare il viewer");
		SAFE_DELETE(pCommandLine);
		return false;
	}
	
	return true;
}


bool CViewerManager::StartViewer(int w, int h){

	m_w = w;
	m_h = h;

	return StartViewer();
}

bool CViewerManager::StartViewer(std::string sCodec, std::string sRtsp_url, std::string sJpg_url, 
								 std::string sVideoAddr, int nVideoPort,
								 std::string sTunnelUrl, std::string sMediaType,
								 std::string sLabel, std::string sC_tel, 
								 std::string sBorderColor, std::string sBorderSize,
								 int magnify_rows, int magnify_cols, int magnify_row, int magnify_col,
								 std::string sUrl, std::string sPostdata, int nRefreshrate, 
								 std::string sVideowallId, std::string sHbtUrl,
								 std::string sExtraInfo)
{
	m_sCodec     = sCodec;
	m_sRtsp_url  = sRtsp_url;
	m_sJpg_url   = sJpg_url;
	m_sVideoAddr = sVideoAddr;
	m_nVideoPort = nVideoPort;
	m_sTunnelUrl = sTunnelUrl;
	m_sMediaType = sMediaType;
	m_sLabel	 = sLabel;
	m_sC_tel	 = sC_tel;
	m_sBorderColor = sBorderColor;
	m_sBorderSize = sBorderSize;
	m_nMagnifyRows = magnify_rows;
	m_nMagnifyCols = magnify_cols;
	m_nMagnifyRow = magnify_row;
	m_nMagnifyCol = magnify_col;
	m_sBrowserUrl = sUrl;
	m_sBrowserPostData = sPostdata;
	m_nBrowserRefreshrate = nRefreshrate;
	m_sVideowallId = sVideowallId;
	m_sHbtUrl = sHbtUrl;
	m_sExtraInfo = sExtraInfo;
	m_sPlaylistUrl = "";
	m_sRollingUrl = "";

	SetValidationTime();

	return StartViewer();
}

bool CViewerManager::StartIdleViewer()
{
//	setDefaultValues();
//	return StartViewer(CODEC_IDLE, "", "", "", -1, "", "" , "", "", "", "", 1, 1, 0, 0, "", "", -1, "", "", "");

	
	m_viewerValidationTime = "0";
	
	m_sCodec = "idle";
	m_sVideoAddr.clear();
	m_nVideoPort = -1;
	m_sRtsp_url.clear();
	m_sJpg_url.clear();
	m_sTunnelUrl.clear();
	m_sPlaylistUrl.clear();
	m_sRollingUrl.clear();

	m_sLabel.clear();
	m_sLabel2.clear();
	m_sExtraInfo.clear();
	m_sC_tel.clear();
	m_sMediaType.clear();
	m_sBorderColor.clear();
	m_sBorderSize.clear();
	m_sLogo.clear();
	m_nViewerTimeout = -1;

	m_sBrowserUrl.clear();
	m_sBrowserPostData.clear();
	m_nBrowserRefreshrate = -1;
	m_sBrowserType.clear();

	m_sVideowallId.clear();

	m_vod.service.type.clear();
	m_vod.service.source.clear();
	m_vod.service.url.clear();
	m_vod.service.postdata.clear();
	m_vod.dest.clear();
	m_vod.origin.clear();
	return StartViewer();
}

void CViewerManager::SetValidationTime(){
	time_t now = time(NULL);
	m_viewerValidationTime = CStringUtil::string_format("%ld", now);
};

bool CViewerManager::StartPlaylistViewer(std::string sPlaylistUrl, std::string sLabel, std::string sC_tel, 
							 std::string sBorderColor, std::string sBorderSize,
							 int magnify_rows, int magnify_cols, int magnify_row, int magnify_col,
							 std::string sExtraInfo)
{
	m_sPlaylistUrl = sPlaylistUrl;
	m_sCodec     = std::string(CODEC_H264);
	m_sLabel	 = sLabel;
	m_sC_tel	 = sC_tel;
	m_sBorderColor = sBorderColor;
	m_sBorderSize = sBorderSize;
	m_nMagnifyRows = magnify_rows;
	m_nMagnifyCols = magnify_cols;
	m_nMagnifyRow = magnify_row;
	m_nMagnifyCol = magnify_col;
	m_sExtraInfo = sExtraInfo;
	m_sRollingUrl = "";

	SetValidationTime();

	return StartViewer();
}




bool CViewerManager::StartRollingViewer(std::string sRollingUrl, std::string sLabel, std::string sC_tel, 
							 std::string sBorderColor, std::string sBorderSize,
							 int magnify_rows, int magnify_cols, int magnify_row, int magnify_col,
							 std::string sExtraInfo)
{
	m_sRollingUrl = sRollingUrl;
	m_sCodec     = std::string(CODEC_H264);
	m_sLabel	 = sLabel;
	m_sC_tel	 = sC_tel;
	m_sBorderColor = sBorderColor;
	m_sBorderSize = sBorderSize;
	m_nMagnifyRows = magnify_rows;
	m_nMagnifyCols = magnify_cols;
	m_nMagnifyRow = magnify_row;
	m_nMagnifyCol = magnify_col;
	m_sExtraInfo = sExtraInfo;
	m_sPlaylistUrl = "";

	SetValidationTime();

	return StartViewer();
}


bool CViewerManager::StartBrowser(std::string sUrl, std::string sPostdata, int nRefreshrate, std::string sType, std::string sExtraInfo)
{
	m_sBrowserUrl     = sUrl;
	m_sBrowserPostData  = sPostdata;
	m_nBrowserRefreshrate   = nRefreshrate;
	m_sBrowserType     = sType;
	m_sExtraInfo = sExtraInfo;
	Log(ENG_LOG_DEBUG, "StartBrowser [%s][postdata %s][refresh %d][%s][%s]", m_sBrowserUrl.c_str(), (m_sBrowserPostData.empty()?"present":"not present"), m_nBrowserRefreshrate, m_sBrowserType.c_str(), m_sExtraInfo.c_str());
	
	return StartBrowser();
}

bool CViewerManager::StartBrowser()
{
	if (!SaveConfig()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}

	std::string * pCommandLine = NULL;
	pCommandLine = new std::string();
	if (pCommandLine==NULL){
		Log(ENG_LOG_WARNING, "Problema nel generare la riga di comando. Non e' possibile attivare il browser");
		return false;
	}
	*pCommandLine = PrepareBrowserCmdLine();

	Log(ENG_LOG_INFO, "command line browser %d: %s", m_nId,  pCommandLine->c_str());    
	m_PidViewer.SetDesktopProcess(true);

	
	if (!SendMsg(MSG_TYPE_START_VIEWER, pCommandLine, 0, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di avvio del browser al thread. Non e' possibile attivare il browser");
		SAFE_DELETE(pCommandLine);
		return false;
	}
	
	return true;
}


bool CViewerManager::StartDesktopExtender(std::string host, int port, std::string sPwd)
{
	m_sCodec     = CODEC_RFB;
	m_sVideoAddr  = host;
	m_nVideoPort  = port;
	m_sExtraInfo = sPwd;
	m_sScreenshotPath = g_config.m_sHomeDir + string(IMG_SUBDIR) + CStringUtil::to_string(m_nViewerWebPort) + string(".jpg");
	m_sThumbnailPath = g_config.m_sHomeDir + string(IMG_SUBDIR) + string("thumb_") + CStringUtil::to_string(m_nViewerWebPort) + string(".jpg");
	
	return StartDesktopExtender();
}

bool CViewerManager::StartDesktopExtender()
{
	if (!SaveConfig()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}

	std::string * pCommandLine = NULL;
	pCommandLine = new std::string();
	if (pCommandLine==NULL){
		Log(ENG_LOG_WARNING, "Problema nel generare la riga di comando. Non e' possibile attivare il desktop extender");
		return false;
	}
	*pCommandLine = PrepareDesktopExtenderCmdLine();

	Log(ENG_LOG_INFO, "command line extender %d: %s", m_nId,  pCommandLine->c_str());    
	m_PidViewer.SetDesktopProcess(true);

	
	if (!SendMsg(MSG_TYPE_START_VIEWER, pCommandLine, 0, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di avvio del desktop extende al thread. Non e' possibile attivare il desktop extende");
		SAFE_DELETE(pCommandLine);
		return false;
	}
	
	return true;
}




bool CViewerManager::StartVideowall(std::string sCodec, std::string sRtsp_url, std::string sJpg_url, 
								 std::string sVideoAddr, int nVideoPort,
								 std::string sTunnelUrl, std::string sMediaType, std::string sC_tel,
								 int magnify_rows, int magnify_cols, int magnify_row, int magnify_col,
								 std::string sUrl, std::string sPostdata, int nRefreshrate,
								 std::string sVideowallId, std::string sHbtUrl,
								 std::string sExtraInfo, std::string sLabel)
{
	m_sCodec     = sCodec;
	m_sRtsp_url  = sRtsp_url;
	m_sJpg_url   = sJpg_url;
	m_sVideoAddr = sVideoAddr;
	m_nVideoPort = nVideoPort;
	m_sTunnelUrl = sTunnelUrl;
	m_sMediaType = sMediaType;
	m_sLabel	 = sLabel;
	m_sC_tel	 = sC_tel;
	m_sBorderColor = string("");
	m_sBorderSize = string("");
	m_nMagnifyRows = magnify_rows;
	m_nMagnifyCols = magnify_cols;
	m_nMagnifyRow = magnify_row;
	m_nMagnifyCol = magnify_col;
	m_sBrowserUrl = sUrl;
	m_sBrowserPostData = sPostdata;
	m_nBrowserRefreshrate = nRefreshrate;
	m_sVideowallId = sVideowallId;
	m_sHbtUrl = sHbtUrl;
	m_sExtraInfo = sExtraInfo;
	m_sPlaylistUrl = "";
	m_sRollingUrl = "";
	
	SetValidationTime();

	return StartVideowall();
}



bool CViewerManager::StartVideowall()
{
	if (!SaveConfig()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}


	std::string * pCommandLine = NULL;
	pCommandLine = new std::string();
	if (pCommandLine==NULL){
		Log(ENG_LOG_WARNING, "Problema nel generare la riga di comando. Non e' possibile attivare la modalita' videowall");
		return false;
	}
	*pCommandLine = PrepareVideowallCmdLine();

	Log(ENG_LOG_INFO, "command line videowall %d: %s", m_nId,  pCommandLine->c_str());    
	
	if (!SendMsg(MSG_TYPE_START_VIEWER, pCommandLine, 0, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di avvio del browser al thread. Non e' possibile attivare la modalita' videowall");
		SAFE_DELETE(pCommandLine);
		return false;
	}
	
	return true;
}

void CViewerManager::StopBrowser()
{
	m_sBrowserUrl = std::string();
	m_sBrowserPostData = std::string();
	m_nBrowserRefreshrate=-1;
	return;
}

bool CViewerManager::StartViewer(int new_zoom_factor, int zoom_posx, int zoom_posy){

	m_nZoomFactor = new_zoom_factor;
	m_nZoomPosX = zoom_posx;
	m_nZoomPosY = zoom_posy;
	return StartViewer();
}

bool CViewerManager::MagnifyViewer(int magnify_rows, int magnify_cols, int magnify_row, int magnify_col){

	m_nMagnifyRows = magnify_rows;
	m_nMagnifyCols = magnify_cols;
	m_nMagnifyRow = magnify_row;
	m_nMagnifyCol = magnify_col;

	return StartViewer();
}

std::string CViewerManager::PrepareDesktopExtenderCmdLine()
{
	char sParamConfigFile[1024];
	sprintf(sParamConfigFile, "-config \"%s%s%sextend.vnc\"", g_config.m_sHomeDir.c_str(), BIN_SUBDIR, VNC_SUBDIR); 
	char sParamsVari[1024];
	sprintf(sParamsVari, " -shared -disablesponsor -notoolbar -fullscreen -restricted -viewonly -dotcursor -nostatus "); 
//	sprintf(sParamsVari, " -shared -disablesponsor -notoolbar -restricted -viewonly -dotcursor -nostatus -loglevel 10 -logfile %s%svnc.log", g_config.m_sHomeDir.c_str(), LOG_SUBDIR); 
	char sParamPwd[1024];
	memset(sParamPwd, 0x00, sizeof(sParamPwd));
	char sParamConnect[1024];
	memset(sParamConnect, 0x00, sizeof(sParamConnect));
	if(m_sExtraInfo.length()>0)
		sprintf(sParamPwd, " -password %s", m_sExtraInfo.c_str()); 
	else
		sprintf(sParamPwd, ""); 
	if(m_nVideoPort>0)
		sprintf(sParamConnect, " -connect %s -port %d", m_sVideoAddr.c_str(), m_nVideoPort); 
	else
		sprintf(sParamConnect, " -connect %s", m_sVideoAddr.c_str()); 

	std::string sCommandLine, sParams;
	sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(VNC_SUBDIR) + string(EXE_VNC_VIEWER) + string(" ");
	sParams= string(sParamConfigFile);	
	sParams+= string(sParamsVari);	
	sParams+= string(sParamPwd);	
	sParams+= string(sParamConnect);	

	Log(ENG_LOG_INFO, "%s", sParams.c_str());

	sCommandLine = sCommandLine + string(" ") + sParams;
	return sCommandLine;


}



std::string CViewerManager::PrepareBrowserCmdLine()
{
	ostringstream os1;
	std::string sUrlBase;
	if((this->m_nMagnifyCols > 1)||(this->m_nMagnifyRows > 1))
//		os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/browser/zoom";
		os1 << g_config.m_sWebBase << "/browser/zoom";
	else
//		os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/browser/index";
		os1 << g_config.m_sWebBase << "/browser/index";
	sUrlBase = os1.str();

	if((m_sBrowserType == BROWSER_TYPE_CHROME)&&(!g_config.m_sBrowserChrome.empty()))
	{
		std::string sCommandLine;
		sCommandLine = g_config.m_sBrowserChrome;
		search_and_replace(sCommandLine, string("$URL"), sUrlBase);

		char sParamScreenshotFile[1024];
		sprintf(sParamScreenshotFile, "%s%s%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort);
		m_sScreenshotPath = string(sParamScreenshotFile);
		char sParamThumbFile[1024];
		sprintf(sParamThumbFile, "%s%sthumb_%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
		m_sThumbnailPath =  string(sParamThumbFile);
		DeleteSnapshot();

		return sCommandLine;
	}
	else if((m_sBrowserType == BROWSER_TYPE_IE)&&(!g_config.m_sBrowserIE.empty()))
	{
		std::string sCommandLine;
		sCommandLine = g_config.m_sBrowserIE;
		search_and_replace(sCommandLine, string("$URL"), sUrlBase);

		char sParamScreenshotFile[1024];
		sprintf(sParamScreenshotFile, "%s%s%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort);
		m_sScreenshotPath = string(sParamScreenshotFile);
		char sParamThumbFile[1024];
		sprintf(sParamThumbFile, "%s%sthumb_%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
		m_sThumbnailPath =  string(sParamThumbFile);
		DeleteSnapshot();

		return sCommandLine;
	}
	else if((m_sBrowserType == BROWSER_TYPE_FIREFOX)&&(!g_config.m_sBrowserFirefox.empty()))
	{
		std::string sCommandLine;
		sCommandLine = g_config.m_sBrowserFirefox;
		search_and_replace(sCommandLine, string("$URL"), sUrlBase);

		char sParamScreenshotFile[1024];
		sprintf(sParamScreenshotFile, "%s%s%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort);
		m_sScreenshotPath = string(sParamScreenshotFile);
		char sParamThumbFile[1024];
		sprintf(sParamThumbFile, "%s%sthumb_%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
		m_sThumbnailPath =  string(sParamThumbFile);
		DeleteSnapshot();

		return sCommandLine;
	}
	else if((m_sBrowserType == BROWSER_TYPE_QT)&&(!g_config.m_sBrowserQT.empty()))
	{
		std::string sCommandLine;
		sCommandLine = g_config.m_sBrowserQT;
		search_and_replace(sCommandLine, string("$URL"), sUrlBase);

		char sParamScreenshotFile[1024];
		sprintf(sParamScreenshotFile, "%s%s%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort);
		m_sScreenshotPath = string(sParamScreenshotFile);
		char sParamThumbFile[1024];
		sprintf(sParamThumbFile, "%s%sthumb_%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
		m_sThumbnailPath =  string(sParamThumbFile);
		DeleteSnapshot();

		return sCommandLine;
	}
	else if((m_sBrowserType == BROWSER_TYPE_GENERIC)||(g_config.m_bBrowserExternal))
	{
		std::string sCommandLine;
		sCommandLine = g_config.m_sBrowserPath + string(" ") + g_config.m_sBrowserParams;
		search_and_replace(sCommandLine, string("$URL"), sUrlBase);
		char sParam[1024];
		sprintf(sParam, "%d", g_config.m_nOffsetY); 
		search_and_replace(sCommandLine, string("$TOP"), std::string(sParam));
		sprintf(sParam, "%d", g_config.m_nOffsetX); 
		search_and_replace(sCommandLine, string("$LEFT"), std::string(sParam));
		sprintf(sParam, "%d", m_w); 
		search_and_replace(sCommandLine, string("$WIDTH"), std::string(sParam));
		sprintf(sParam, "%d", m_h); 
		search_and_replace(sCommandLine, string("$HEIGHT"), std::string(sParam));
/*
		char sParamRefreshrate[1024];
		sprintf(sParamRefreshrate, "%d", m_nBrowserRefreshrate); 
		char sParamPort[1024];
		sprintf(sParamPort, "%d", m_nViewerWebPort); 		
		char sParamLogdir[1024];
		sprintf(sParamLogdir, "%s%s", g_config.m_sHomeDir.c_str(), LOG_SUBDIR); 
		std::string sCommandLine;
		sCommandLine = g_config.m_sBrowserPath + string(" ") + g_config.m_sBrowserParams;

		search_and_replace(sCommandLine, string("$URL"), m_sBrowserUrl);
		std::string postdata = m_sBrowserPostData;
		search_and_replace(sCommandLine, string("$POST"), url_encode(postdata));
		search_and_replace(sCommandLine, string("$REFRESH"), string(sParamRefreshrate));
		search_and_replace(sCommandLine, string("$ADR"), m_sViewerWebAddress);
		search_and_replace(sCommandLine, string("$PORT"), string(sParamPort));
		search_and_replace(sCommandLine, string("$LOGDIR"), string(sParamLogdir));
*/

		char sParamScreenshotFile[1024];
		sprintf(sParamScreenshotFile, "%s%s%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort);
		m_sScreenshotPath = string(sParamScreenshotFile);
		char sParamThumbFile[1024];
		sprintf(sParamThumbFile, "%s%sthumb_%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
		m_sThumbnailPath =  string(sParamThumbFile);
		DeleteSnapshot();

		return sCommandLine;
	}
	else
	{  //(m_sBrowserType == BROWSER_TYPE_INTERNAL)
		char sParamBrowser[1024];
		std::string postdata = url_encode(m_sBrowserPostData);
//		sprintf(sParamBrowser, " -url %s -post %s -refresh %d", m_sBrowserUrl.c_str(), postdata.c_str(), m_nBrowserRefreshrate); 
		sprintf(sParamBrowser, " -url %s -refresh %d", sUrlBase.c_str(), m_nBrowserRefreshrate); 

		char sParamWebsrv[1024];
		sprintf(sParamWebsrv, " -c %s -d %d", m_sViewerWebAddress.c_str(), m_nViewerWebPort);

		char sParamLog[1024];
		sprintf(sParamLog, " -l %s%s%d.log -z %d %s", g_config.m_sHomeDir.c_str(), LOG_SUBDIR, m_nViewerWebPort, g_config.m_nLogLevel, g_config.m_bIsDebug ? "-debug" : "");

		char sParamGeometria[1024];
		if (g_config.m_bChangeResolution){
			sprintf(sParamGeometria, " -b -f");   
		}else{
			sprintf(sParamGeometria, " -b -x %d -y %d -w %d -h %d", g_config.m_nOffsetX, g_config.m_nOffsetY, m_w, m_h); 
		}

		char sParamScreenshotFile[1024];
		char sParamThumbFile[1024];
		char sParamScreenshot[1024];
		sprintf(sParamScreenshotFile, "%s%s%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
		sprintf(sParamThumbFile, "%s%sthumb_%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
		sprintf(sParamScreenshot, " -screenshot %s -thumb %s -screenshotfreq %d", sParamScreenshotFile, sParamThumbFile, g_config.m_nScreenshotFreq); 
		DeleteFile(sParamScreenshotFile);
		DeleteFile(sParamThumbFile);

		std::string sCommandLine, sParams;
		sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_IEBROWSER) + string(" ");
		sParams= string(sParamBrowser);	
		sParams+= string(sParamWebsrv);	
		sParams+= string(sParamLog);	
		sParams+= string(sParamGeometria);	
		sParams+= string(sParamScreenshot);


		CMDLINE_INIT(g_config.m_iCmdLineType);
		char enc[2048];
		memset(enc, 0x00, sizeof(enc));
		CMDLINE_HASH(sParams.c_str(), enc);
		Log(ENG_LOG_INFO, "%s", sParams.c_str());

		char sParamParent[1024];
		sprintf(sParamParent, " -processgroup quad -parentprocess %s_%d ", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);

		sCommandLine = sCommandLine + string(" ") + string(enc) + string(sParamParent);
//		sCommandLine = sCommandLine + string(" ") + string(enc);
		return sCommandLine;
	}


}

void CViewerManager::DeleteSnapshot(){
	if(!m_sScreenshotPath.empty())
		DeleteFile(m_sScreenshotPath);
	if(!m_sThumbnailPath.empty())
		DeleteFile(m_sThumbnailPath);
}

void CViewerManager::DeleteFile(std::string path){
	if(path.empty())
		return;
	struct stat filestatus;
	if ( _stat(path.c_str(), &filestatus) == 0 ) {
		int ret = _unlink(path.c_str());
		Log(ENG_LOG_TRACE, "DeleteFile %s: ret = %d", path.c_str(), ret);
	}else
		Log(ENG_LOG_DEBUG, "DeleteFile %s: stat failed", path.c_str());
}

std::string CViewerManager::PrepareViewerCmdLine(){

	char sParamGeometria[1024];
	memset(sParamGeometria, 0x00, sizeof(sParamGeometria));
	char sParamFlusso[1024];
	memset(sParamFlusso, 0x00, sizeof(sParamFlusso));
	char sParamPort[1024];
	sprintf(sParamPort, "%d", m_nViewerWebPort); 
	char sParamWebsrv[1024];
	memset(sParamWebsrv, 0x00, sizeof(sParamWebsrv));
	char sParamLabel[1024];
	memset(sParamLabel, 0x00, sizeof(sParamLabel));
	char sParamLabel2[1024];
	memset(sParamLabel2, 0x00, sizeof(sParamLabel2));
	char sParamHWAcceleration[1024];
	memset(sParamHWAcceleration, 0x00, sizeof(sParamHWAcceleration));
	char sParamLog[1024];
	memset(sParamLog, 0x00, sizeof(sParamLog));
	char sParamBorder[1024];
	memset(sParamBorder, 0x00, sizeof(sParamBorder));
	char sParamScreenshotFile[1024];
	memset(sParamScreenshotFile, 0x00, sizeof(sParamScreenshotFile));
	char sParamThumbFile[1024];
	memset(sParamThumbFile, 0x00, sizeof(sParamThumbFile));
	char sParamScreenshot[1024];
	memset(sParamScreenshot, 0x00, sizeof(sParamScreenshot));
	char sParamMagnify[1024];
	memset(sParamMagnify, 0x00, sizeof(sParamMagnify));
	char sParamSplashDir[1024];
	memset(sParamSplashDir, 0x00, sizeof(sParamSplashDir));
	char sParamLogo[1024];
	memset(sParamLogo, 0x00, sizeof(sParamLogo));
	char sParamMask[1024];
	memset(sParamMask, 0x00, sizeof(sParamMask));

	m_nViewerType = STREAM_MVIEWER2;

	sprintf(sParamLog, " -l %s%s%d.log -z %d %s %s", g_config.m_sHomeDir.c_str(), LOG_SUBDIR, m_nViewerWebPort, g_config.m_nLogLevel, g_config.m_bIsDebug ? "-debug" : "", g_config.m_bNoAudio ? "" : "-audio");

	sprintf(sParamScreenshotFile, "%s%s%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
	sprintf(sParamThumbFile, "%s%sthumb_%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
	sprintf(sParamScreenshot, " -screenshot %s -thumb %s -screenshotfreq %d", sParamScreenshotFile, sParamThumbFile, g_config.m_nScreenshotFreq); 
	DeleteFile(sParamScreenshotFile);
	DeleteFile(sParamThumbFile);

	if(g_config.m_sSplashImgDir != "")
		sprintf(sParamSplashDir, " -splashdir %s", g_config.m_sSplashImgDir.c_str());
	else
		sprintf(sParamSplashDir, " ");

	if(!g_config.m_sLogoImgName.empty())
		sprintf(sParamLogo, " -logo_pos %d -logo %s%s%s", g_config.m_iLogoPosition, g_config.m_sHomeDir.c_str(), IMG_SUBDIR, g_config.m_sLogoImgName.c_str());
	else
		sprintf(sParamLogo, " ");

	if(!g_config.m_sMaskImgName.empty())
		sprintf(sParamMask, " -mask %s%s%s", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, g_config.m_sMaskImgName.c_str());
	else
		sprintf(sParamMask, " ");
	
	if(IsPlaylist()){
		sprintf(sParamFlusso, " -cdc %s -playlist -v %s -t %s", m_sCodec.c_str(), m_sPlaylistUrl.c_str(), g_config.m_sTransportProtocol.c_str()); 
		m_nViewerType = STREAM_XVIEWER2;
	}else if(IsRolling()){
		sprintf(sParamFlusso, " -cdc %s -rolling -v %s -t %s", m_sCodec.c_str(), m_sRollingUrl.c_str(), g_config.m_sTransportProtocol.c_str()); 
		m_nViewerType = STREAM_XVIEWER2;
		if(g_config.m_bPreferFFViewer)
			m_nViewerType = STREAM_FFVIEWER;
	}else if (m_sCodec == CODEC_IDLE){
		sprintf(sParamFlusso, " -e");
		sprintf(sParamScreenshot, "");
		m_nViewerType = STREAM_XVIEWER;
	}else if ((m_sCodec == CODEC_H264)||(m_sCodec == CODEC_H265)||(m_sCodec == CODEC_MP4)||(m_sCodec == CODEC_MJPEG_RTSP)){
//		if ((!m_sTunnelUrl.empty())&&(m_nCountMalfunctions > g_config.m_nMaxMalfunctions)){
		if (!m_sTunnelUrl.empty()){
			startRtspTunnelStream(this->GetLogger(), m_sTunnelUrl);
		}

		m_nViewerType = STREAM_XVIEWER2;
		if(m_sRtsp_url.rfind("file://", 0) == 0) {
//			sprintf(sParamFlusso, " -cdc %s -v %s", CODEC_GENERIC_FILE, m_sRtsp_url.c_str()); 
			std::string file = url_encode(m_sRtsp_url);
			sprintf(sParamFlusso, " -cdc %s -v \"%s\"", CODEC_GENERIC_FILE, file.c_str()); 
		}else if(!m_vod.dest.empty()){
			sprintf(sParamFlusso, " -cdc %s -u %s -t %s", m_sCodec.c_str(), m_vod.dest.c_str(), g_config.m_sTransportProtocol.c_str()); 
			if(g_config.m_bPreferFFViewer)
				m_nViewerType = STREAM_FFVIEWER;
		}else{
			sprintf(sParamFlusso, " -cdc %s -u %s -t %s", m_sCodec.c_str(), m_sRtsp_url.c_str(), g_config.m_sTransportProtocol.c_str()); 
			if(g_config.m_bPreferFFViewer)
				m_nViewerType = STREAM_FFVIEWER;
		}
	}else if (m_sCodec == CODEC_UDP_MULTICAST){
		sprintf(sParamFlusso, " -cdc udp_mcast -a %s -p %d", m_sVideoAddr.c_str(), m_nVideoPort); 
		m_nViewerType = STREAM_XVIEWER;
		if(g_config.m_bPreferFFViewer)
			m_nViewerType = STREAM_FFVIEWER;
	}else if (m_sCodec == CODEC_RTP_URL){
		m_nViewerType = STREAM_XVIEWER;
		if(m_sRtsp_url.rfind("file://", 0) == 0) {
//			sprintf(sParamFlusso, " -cdc %s -v %s", CODEC_GENERIC_FILE, m_sRtsp_url.c_str()); 
			std::string file = url_encode(m_sRtsp_url);
			sprintf(sParamFlusso, " -cdc %s -v \"%s\"", CODEC_GENERIC_FILE, file.c_str()); 
		}else if (m_sMediaType.empty() || (m_sMediaType == "multicast")){
			sprintf(sParamFlusso, " -cdc rtp_mcast -u %s", m_sRtsp_url.c_str()); 
			if(g_config.m_bPreferFFViewer)
				m_nViewerType = STREAM_FFVIEWER;
		}else{
			sprintf(sParamFlusso, " -cdc h264_rtsp -u %s", m_sRtsp_url.c_str()); 
			if(g_config.m_bPreferFFViewer)
				m_nViewerType = STREAM_FFVIEWER;
		}
	}else if (m_sCodec == CODEC_MP1){
		if (m_sMediaType.empty() || (m_sMediaType == "multicast")){
			sprintf(sParamFlusso, " -a %s -p %d", m_sVideoAddr.c_str(), m_nVideoPort); 
		}else{
			int nStreamPort = 0;
			int nHbPort = 0;
			std::string sHbAddress = "127.0.0.1";
			std::string sHbMsg = "none";
			
			startTunnelerStream(this->GetLogger()  , m_sTunnelUrl, &nStreamPort , &nHbPort, &sHbAddress, &sHbMsg);
//			Log(ENG_LOG_DEBUG, "%d", nStreamPort);		
			Log(ENG_LOG_DEBUG, "tunneler port: %d heartbeat %s:%d msg: %s", nStreamPort, sHbAddress.c_str(), nHbPort, sHbMsg.c_str() ); 
//			sprintf(sParamFlusso, " -p %d -g %s -m %d -i %s", nStreamPort, sHbAddress.c_str(), nHbPort, sHbMsg.c_str() ); 
	
			sprintf(sParamFlusso, " -p 19100 -g %s -m %d -i %s", sHbAddress.c_str(), nHbPort, sHbMsg.c_str() ); 

//m_nViewerType = STREAM_FFVIEWER; 
//sprintf(sParamFlusso, " -cdc h264_rtsp -u udp://@100.43.4.77:%d/", nStreamPort); 
//Log(ENG_LOG_DEBUG, "start ffviewer: %s", sParamFlusso);		

		}
	}else if (m_sCodec == CODEC_MP4CS){
		if (m_sMediaType.empty() || (m_sMediaType == "multicast")){
			sprintf(sParamFlusso, " -q -a %s -p %d", m_sVideoAddr.c_str(), m_nVideoPort); 
		}else{
			int nStreamPort = 0;
			int nHbPort = 0;
			std::string sHbAddress = "127.0.0.1";
			std::string sHbMsg = "none";
			
			startTunnelerStream(this->GetLogger() , m_sTunnelUrl, &nStreamPort , &nHbPort, &sHbAddress, &sHbMsg);

			sprintf(sParamFlusso, " -q -p %d -g %s -m %d -i %s", 
				nStreamPort, sHbAddress.c_str(), nHbPort, sHbMsg.c_str() ); 
			
		}
	}else if (m_sCodec == CODEC_JPG){
		sprintf(sParamFlusso, " -k %s", m_sJpg_url.c_str()); 
	}else if (m_sCodec == CODEC_WEB_URL){
		std::string postdata = url_encode(m_sBrowserPostData);
		sprintf(sParamFlusso, " -url %s -post %s -refresh %d", m_sBrowserUrl.c_str(), postdata.c_str(), m_nBrowserRefreshrate); 
		m_nViewerType = IEBROWSER_VIEWER;
	}else if (m_sCodec == CODEC_WEB_IMG){
		std::string imgurl = url_encode(m_sBrowserUrl);
		ostringstream os1;
		std::string sUrlBase;
//		os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/" << IMG_FULLSCREEN_PAGE;
		os1 << g_config.m_sWebBase << "/" << IMG_FULLSCREEN_PAGE;
		sUrlBase = os1.str();
		char sParamRefreshrate[50];
		sprintf(sParamRefreshrate, "%d", m_nBrowserRefreshrate); 
		char sParamWidth[50];
		sprintf(sParamWidth, "%d", m_w*m_nZoomFactor); 
		char sParamHeight[50];
		sprintf(sParamHeight, "%d", m_h*m_nZoomFactor);
		char sParamRows[50];
		sprintf(sParamRows, "%d", m_nMagnifyRows);
		char sParamCols[50];
		sprintf(sParamCols, "%d", m_nMagnifyCols);
		char sParamRow[50];
		sprintf(sParamRow, "%d", m_nMagnifyRow);
		char sParamCol[50];
		sprintf(sParamCol, "%d", m_nMagnifyCol);
		search_and_replace(sUrlBase, string("&REFRESH="), string(sParamRefreshrate));
		search_and_replace(sUrlBase, string("&WIDTH="), string(sParamWidth));
		search_and_replace(sUrlBase, string("&HEIGHT="), string(sParamHeight));
		search_and_replace(sUrlBase, string("&ROWS="), string(sParamRows));
		search_and_replace(sUrlBase, string("&COLS="), string(sParamCols));
		search_and_replace(sUrlBase, string("&ROW="), string(sParamRow));
		search_and_replace(sUrlBase, string("&COL="), string(sParamCol));
		search_and_replace(sUrlBase, string("&URL="), imgurl);
		sprintf(sParamFlusso, " -url %s -post url=%s", sUrlBase.c_str(), imgurl.c_str()); 
		m_nViewerType = IEBROWSER_VIEWER;

	}else{
		sprintf(sParamFlusso, ""); 
	}

	
	
	
	if (m_nZoomFactor == 1){
		
        sprintf(sParamGeometria, " -w %d -h %d -x %d -y %d",
			m_w, m_h, ((m_nPosX*m_w)+g_config.m_nOffsetX), ((m_nPosY*m_h)+g_config.m_nOffsetY));   
	}else{
		
		
		sprintf(sParamGeometria, " -w %d -h %d -x %d -y %d", 
			m_w*m_nZoomFactor, m_h*m_nZoomFactor, 
			((m_nZoomPosX*m_w)+g_config.m_nOffsetX), ((m_nZoomPosY*m_h)+g_config.m_nOffsetY)); 
	}
	
    sprintf(sParamMagnify, " -rows %d -cols %d -row %d -col %d", m_nMagnifyRows, m_nMagnifyCols, m_nMagnifyRow, m_nMagnifyCol);   
	
	sprintf(sParamWebsrv, " -c %s -d %d", m_sViewerWebAddress.c_str(), m_nViewerWebPort); 
	
	if (!m_sLabel2.empty()){
		std::string label2 = url_encode(m_sLabel2);
		sprintf(sParamLabel2, " -o2 \"%s\"", label2.c_str());

	} 
	if (!m_sLabel.empty()){
		std::string label = url_encode(m_sLabel);
		sprintf(sParamLabel, " -o \"%s\" -font %d -fontpath %s -lbl_clr %s -lbl_shdw %s -lbl_bg %s -lbl_pol %d", 
			label.c_str(), 
			g_config.m_iLabelFont, 
			g_config.m_sLabelFontpath.c_str(), 
			g_config.m_sLabelRgb.c_str(), 
			g_config.m_sLabelRgbShadow.c_str(), 
			g_config.m_sLabelRgbBg.c_str(), 
			g_config.m_iLabelPolicy);
	}else{
		sprintf(sParamLabel, " -font %d -fontpath %s -lbl_clr %s -lbl_shdw %s -lbl_bg %s -lbl_pol %d", 
			g_config.m_iLabelFont, 
			g_config.m_sLabelFontpath.c_str(), 
			g_config.m_sLabelRgb.c_str(), 
			g_config.m_sLabelRgbShadow.c_str(), 
			g_config.m_sLabelRgbBg.c_str(), 
			g_config.m_iLabelPolicy);
	}
	
	
	if ( (m_sCodec==CODEC_MP4) && g_config.m_bPreferFFViewer==false ){
//		sprintf(sParamLabel, "");
	}

	
	switch(g_config.m_iHwAcceleration)
	{
		case 0:
			sprintf(sParamHWAcceleration, "");
			break;
		case 2:
			if(m_nId >= g_manager.GetNumViewers()/2){
				sprintf(sParamHWAcceleration, "");
			}else{
				if(g_config.m_sHwAccel.empty())
					sprintf(sParamHWAcceleration, " -n"); 
				else
					sprintf(sParamHWAcceleration, " -n -hwaccel %s", g_config.m_sHwAccel.c_str()); 
			}
			break;
		case 1:
		default:
			if(g_config.m_sHwAccel.empty())
				sprintf(sParamHWAcceleration, " -n"); 
			else
				sprintf(sParamHWAcceleration, " -n -hwaccel %s", g_config.m_sHwAccel.c_str()); 
			break;
	}

	if((!g_config.m_sCGRenderer.empty())||(g_config.m_sCGRenderer != CG_RENDERER_AUTO))
		sprintf(sParamHWAcceleration, "%s -render %s", sParamHWAcceleration, g_config.m_sCGRenderer.c_str());
			


	if (!m_sBorderColor.empty()){
		sprintf(sParamBorder, " -b_clr %s -b_sz %s", m_sBorderColor.c_str(), m_sBorderSize.c_str()); 
	}else if (!g_config.m_sBorderRgb.empty()){
		sprintf(sParamBorder, " -b_clr %s -b_sz 1", g_config.m_sBorderRgb.c_str()); 
	}else{
		sprintf(sParamBorder, ""); 
	}
	
	std::string sCommandLine, sParams;
	sParams = string("-b");//borderless
	if ( g_config.bLowLatency ){
		sParams+= string(" -lowlat");
	}
	if(m_nViewerType == IEBROWSER_VIEWER){
		sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_IEBROWSER);
	}else{ 
		if(m_nViewerType == STREAM_XVIEWER){
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_XVIEWER);
		}else if(m_nViewerType == STREAM_XVIEWER2){
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_XVIEWER2);
		}else if(m_nViewerType == STREAM_FFVIEWER){
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_FFVIEWER);
		}else{
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_MVIEWER2);
		}
		sParams+= string(sParamBorder);
		sParams+= string(sParamHWAcceleration);  
		sParams+= string(sParamLabel);	
		sParams+= string(sParamLabel2);	
	}
	sParams+= string(sParamFlusso);	  
	sParams+= string(sParamGeometria);	  
	sParams+= string(sParamMagnify);
	sParams+= string(sParamWebsrv);	  
	sParams+= string(sParamLogo);	
	sParams+= string(sParamMask);	

	sParams+= string(sParamLog);
	sParams+= string(sParamScreenshot);	
	sParams+= string(sParamSplashDir);	
	

	CMDLINE_INIT(g_config.m_iCmdLineType);
	char enc[2048];
	memset(enc, 0x00, sizeof(enc));
	CMDLINE_HASH(sParams.c_str(), enc);
	Log(ENG_LOG_DEBUG, "%s", sParams.c_str());

	char sParamParent[1024];
	sprintf(sParamParent, " -processgroup quad -parentprocess %s_%d ", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);

	sCommandLine = sCommandLine + string(" ") + string(enc) + string(sParamParent);

	return sCommandLine;
}

std::string CViewerManager::PrepareVideowallCmdLine()
{

	char sParamGeometria[1024];
	memset(sParamGeometria, 0x00, sizeof(sParamGeometria));
	char sParamFlusso[1024];
	memset(sParamFlusso, 0x00, sizeof(sParamFlusso));
	char sParamPort[1024];
	sprintf(sParamPort, "%d", m_nViewerWebPort); 
	char sParamWebsrv[1024];
	memset(sParamWebsrv, 0x00, sizeof(sParamWebsrv));
	char sParamHWAcceleration[1024];
	memset(sParamHWAcceleration, 0x00, sizeof(sParamHWAcceleration));
	char sParamLog[1024];
	memset(sParamLog, 0x00, sizeof(sParamLog));
	char sParamScreenshotFile[1024];
	memset(sParamScreenshotFile, 0x00, sizeof(sParamScreenshotFile));
	char sParamThumbFile[1024];
	memset(sParamThumbFile, 0x00, sizeof(sParamThumbFile));
	char sParamScreenshot[1024];
	memset(sParamScreenshot, 0x00, sizeof(sParamScreenshot));
	char sParamMagnify[1024];
	memset(sParamMagnify, 0x00, sizeof(sParamMagnify));
	char sParamLabel[1024];
	memset(sParamLabel, 0x00, sizeof(sParamLabel));
	char sParamLabel2[1024];
	memset(sParamLabel2, 0x00, sizeof(sParamLabel2));
	m_nViewerType = STREAM_MVIEWER2;

	std::string sParamLatency = std::string("");
	if ( g_config.bLowLatency ){
		sParamLatency = string(" -lowlat");
	}
	sprintf(sParamLog, " -l %s%s%d.log -z %d %s %s", g_config.m_sHomeDir.c_str(), LOG_SUBDIR, m_nViewerWebPort, g_config.m_nLogLevel, g_config.m_bIsDebug ? "-debug" : "", g_config.m_bNoAudio ? "" : "-audio");
	sprintf(sParamScreenshotFile, "%s%s%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
	sprintf(sParamThumbFile, "%s%sthumb_%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
	sprintf(sParamScreenshot, " -screenshot %s -thumb %s -screenshotfreq %d", sParamScreenshotFile, sParamThumbFile, g_config.m_nScreenshotFreq); 
	DeleteFile(sParamScreenshotFile);
	DeleteFile(sParamThumbFile);
	
	if (m_sCodec == CODEC_MP4){
		m_nViewerType = STREAM_XVIEWER;
//		m_nViewerType = STREAM_FFVIEWER; 

		sprintf(sParamFlusso, " -cdc mpeg4_rtsp  -u %s -t %s", m_sRtsp_url.c_str(), g_config.m_sTransportProtocol.c_str()); 

		if ((!m_sTunnelUrl.empty())&&(m_nCountMalfunctions > g_config.m_nMaxMalfunctions)){
			startRtspTunnelStream(this->GetLogger(), m_sTunnelUrl);
		}
	}else if ((m_sCodec == CODEC_H264)||(m_sCodec == CODEC_H265)){
		sprintf(sParamFlusso, " -cdc %s -u %s -t %s", m_sCodec.c_str(), m_sRtsp_url.c_str(), g_config.m_sTransportProtocol.c_str()); 
		m_nViewerType = STREAM_XVIEWER2;
		if(g_config.m_bPreferFFViewer)
			m_nViewerType = STREAM_FFVIEWER;
//		if(m_sCodec == CODEC_H265)
//			m_nViewerType = STREAM_FFVIEWER;

		if ((!m_sTunnelUrl.empty())&&(m_nCountMalfunctions > g_config.m_nMaxMalfunctions)){
			startRtspTunnelStream(this->GetLogger(), m_sTunnelUrl);
		}
	}else if (m_sCodec == CODEC_MJPEG_RTSP){
		sprintf(sParamFlusso, " -cdc mjpeg_rtsp -u %s", m_sRtsp_url.c_str()); 
		m_nViewerType = STREAM_XVIEWER;
	}else if (m_sCodec == CODEC_UDP_MULTICAST){
		sprintf(sParamFlusso, " -cdc udp_mcast -a %s -p %d", m_sVideoAddr.c_str(), m_nVideoPort); 
		m_nViewerType = STREAM_XVIEWER;
		sParamLatency = string(" -lowlat");
	}else if (m_sCodec == CODEC_RTP_URL){
		if (m_sMediaType.empty() || (m_sMediaType == "multicast")){
			sprintf(sParamFlusso, " -cdc rtp_mcast -u %s", m_sRtsp_url.c_str()); 
			sParamLatency = string(" -lowlat");
		}else{
			sprintf(sParamFlusso, " -cdc h264_rtsp -u %s", m_sRtsp_url.c_str()); 
		}
		m_nViewerType = STREAM_XVIEWER;
	}else if (m_sCodec == CODEC_MP1){
		if (m_sMediaType.empty() || (m_sMediaType == "multicast")){
			sprintf(sParamFlusso, " -a %s -p %d", m_sVideoAddr.c_str(), m_nVideoPort); 
		}else{
			int nStreamPort = 0;
			int nHbPort = 0;
			std::string sHbAddress = "127.0.0.1";
			std::string sHbMsg = "none";
			
			startTunnelerStream(this->GetLogger(), m_sTunnelUrl, &nStreamPort , &nHbPort, &sHbAddress, &sHbMsg);
		
			sprintf(sParamFlusso, " -p %d -g %s -m %d -i %s", 
				nStreamPort, sHbAddress.c_str(), nHbPort, sHbMsg.c_str() ); 
			
		}
	}else if (m_sCodec == CODEC_MP4CS){
		if (m_sMediaType.empty() || (m_sMediaType == "multicast")){
			sprintf(sParamFlusso, " -q -a %s -p %d", m_sVideoAddr.c_str(), m_nVideoPort); 
		}else{
			int nStreamPort = 0;
			int nHbPort = 0;
			std::string sHbAddress = "127.0.0.1";
			std::string sHbMsg = "none";
			
			startTunnelerStream(this->GetLogger(), m_sTunnelUrl, &nStreamPort , &nHbPort, &sHbAddress, &sHbMsg);

			sprintf(sParamFlusso, " -q -p %d -g %s -m %d -i %s", 
				nStreamPort, sHbAddress.c_str(), nHbPort, sHbMsg.c_str() ); 
			
		}
	}else if (m_sCodec == CODEC_JPG){
		sprintf(sParamFlusso, " -k %s", m_sJpg_url.c_str()); 
	}else if (m_sCodec == CODEC_WEB_URL){

		if(g_config.m_bBrowserExternal)
		{
			char sParamRefreshrate[1024];
			sprintf(sParamRefreshrate, "%d", m_nBrowserRefreshrate); 
			char sParamPort[1024];
			sprintf(sParamPort, "%d", m_nViewerWebPort); 		
			char sParamLogdir[1024];
			sprintf(sParamLogdir, "%s%s", g_config.m_sHomeDir.c_str(), LOG_SUBDIR); 
			std::string sCommandLine;
			std::string sParams = g_config.m_sBrowserParams;
			sCommandLine = g_config.m_sBrowserPath + string(" ");
			sCommandLine+= string(sParams);	
			search_and_replace(sCommandLine, string("$URL"), m_sBrowserUrl);
			std::string postdata = m_sBrowserPostData;
			search_and_replace(sCommandLine, string("$POST"), url_encode(postdata));
			search_and_replace(sCommandLine, string("$REFRESH"), string(sParamRefreshrate));
			search_and_replace(sCommandLine, string("$ADR"), m_sViewerWebAddress);
			search_and_replace(sCommandLine, string("$PORT"), string(sParamPort));
			search_and_replace(sCommandLine, string("$LOGDIR"), string(sParamLogdir));

			char sParamScreenshotFile[1024];
			sprintf(sParamScreenshotFile, "%s%s%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort);
			m_sScreenshotPath = string(sParamScreenshotFile);
			return sCommandLine;
		}
		else{
			std::string postdata = url_encode(m_sBrowserPostData);
			sprintf(sParamFlusso, " -url %s -post %s -refresh %d", m_sBrowserUrl.c_str(), postdata.c_str(), m_nBrowserRefreshrate); 
			m_nViewerType = IEBROWSER_VIEWER;
		}

	}else if (m_sCodec == CODEC_WEB_IMG){
		std::string imgurl = url_encode(m_sBrowserUrl);
		ostringstream os1;
		std::string sUrlBase;
//		os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/" << IMG_FULLSCREEN_PAGE;
		os1 << g_config.m_sWebBase << "/" << IMG_FULLSCREEN_PAGE;
		sUrlBase = os1.str();
		char sParamRefreshrate[50];
		sprintf(sParamRefreshrate, "%d", m_nBrowserRefreshrate); 
		char sParamWidth[50];
		sprintf(sParamWidth, "%d", m_w*m_nZoomFactor); 
		char sParamHeight[50];
		sprintf(sParamHeight, "%d", m_h*m_nZoomFactor);
		char sParamRows[50];
		sprintf(sParamRows, "%d", m_nMagnifyRows);
		char sParamCols[50];
		sprintf(sParamCols, "%d", m_nMagnifyCols);
		char sParamRow[50];
		sprintf(sParamRow, "%d", m_nMagnifyRow);
		char sParamCol[50];
		sprintf(sParamCol, "%d", m_nMagnifyCol);
		search_and_replace(sUrlBase, string("&REFRESH="), string(sParamRefreshrate));
		search_and_replace(sUrlBase, string("&WIDTH="), string(sParamWidth));
		search_and_replace(sUrlBase, string("&HEIGHT="), string(sParamHeight));
		search_and_replace(sUrlBase, string("&ROWS="), string(sParamRows));
		search_and_replace(sUrlBase, string("&COLS="), string(sParamCols));
		search_and_replace(sUrlBase, string("&ROW="), string(sParamRow));
		search_and_replace(sUrlBase, string("&COL="), string(sParamCol));
		search_and_replace(sUrlBase, string("&URL="), imgurl);
		sprintf(sParamFlusso, " -url %s -post url=%s", sUrlBase.c_str(), imgurl.c_str()); 
		m_nViewerType = IEBROWSER_VIEWER;

	}else{
		sprintf(sParamFlusso, " -e");
		sprintf(sParamScreenshot, "");
		m_nViewerType = STREAM_XVIEWER;
	}

	if ((!m_sLabel2.empty())&&( g_config.m_bHideLabelOnVideowall==false )){
		std::string label2 = url_encode(m_sLabel2);
		sprintf(sParamLabel2, " -o2 \"%s\"", label2.c_str());
	} 
	if ((!m_sLabel.empty())&&( g_config.m_bHideLabelOnVideowall==false )){
		std::string label = url_encode(m_sLabel);
		sprintf(sParamLabel, " -o \"%s\" -font %d -fontpath %s -lbl_clr %s -lbl_shdw %s -lbl_bg %s -lbl_pol %d", 
			label.c_str(), 
			g_config.m_iLabelFont, 
			g_config.m_sLabelFontpath.c_str(), 
			g_config.m_sLabelRgb.c_str(), 
			g_config.m_sLabelRgbShadow.c_str(), 
			g_config.m_sLabelRgbBg.c_str(), 
			g_config.m_iLabelPolicy);
	}else{
		sprintf(sParamLabel, " -font %d -fontpath %s -lbl_clr %s -lbl_shdw %s -lbl_bg %s -lbl_pol %d", 
			g_config.m_iLabelFont, 
			g_config.m_sLabelFontpath.c_str(), 
			g_config.m_sLabelRgb.c_str(), 
			g_config.m_sLabelRgbShadow.c_str(), 
			g_config.m_sLabelRgbBg.c_str(), 
			g_config.m_iLabelPolicy);
	}

	
	sprintf(sParamGeometria, " -x %d -y %d -w %d -h %d", g_config.m_nOffsetX, g_config.m_nOffsetY, m_w, m_h); 
	
	
    sprintf(sParamMagnify, " -rows %d -cols %d -row %d -col %d", m_nMagnifyRows, m_nMagnifyCols, m_nMagnifyRow, m_nMagnifyCol);   

	
	sprintf(sParamWebsrv, " -c %s -d %d", m_sViewerWebAddress.c_str(), m_nViewerWebPort); 
	
	switch(g_config.m_iHwAcceleration)
	{
		case 0:
			sprintf(sParamHWAcceleration, "");
			break;
		case 2:
			if(m_nId >= g_manager.GetNumViewers()/2){
				sprintf(sParamHWAcceleration, "");
			}else{
				if(g_config.m_sHwAccel.empty())
					sprintf(sParamHWAcceleration, " -n"); 
				else
					sprintf(sParamHWAcceleration, " -n -hwaccel %s", g_config.m_sHwAccel.c_str()); 
			}
			break;
		case 1:
		default:
			if(g_config.m_sHwAccel.empty())
				sprintf(sParamHWAcceleration, " -n"); 
			else
				sprintf(sParamHWAcceleration, " -n -hwaccel %s", g_config.m_sHwAccel.c_str()); 
			break;
	}
	if((!g_config.m_sCGRenderer.empty())||(g_config.m_sCGRenderer != CG_RENDERER_AUTO))
		sprintf(sParamHWAcceleration, "%s -render %s", sParamHWAcceleration, g_config.m_sCGRenderer.c_str());
	
	std::string sCommandLine, sParams;
	sParams= string("-b");//borderless
	sParams+= sParamLatency;

	if(m_nViewerType == IEBROWSER_VIEWER){
		sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_IEBROWSER);
	}else{ 
		if(m_nViewerType == STREAM_XVIEWER){
			if(g_config.m_bPreferFFViewer){
				sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_FFVIEWER);
				m_nViewerType = STREAM_FFVIEWER;
			}else
				sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_XVIEWER);
		}else if(m_nViewerType == STREAM_XVIEWER2){
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_XVIEWER2);
		}else if(m_nViewerType == STREAM_FFVIEWER){
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_FFVIEWER);
		}else
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_MVIEWER2);

		sParams+= string(sParamHWAcceleration);  
		sParams+= string(sParamLabel);	
		sParams+= string(sParamLabel2);	
	}

	sParams+= string(sParamFlusso);	  
	sParams+= string(sParamGeometria);	  
	sParams+= string(sParamWebsrv);	  
	sParams+= string(sParamLog);
	sParams+= string(sParamMagnify);
	sParams+= string(sParamScreenshot);	

	
	CMDLINE_INIT(g_config.m_iCmdLineType);
	char enc[2048];
	memset(enc, 0x00, sizeof(enc));
	CMDLINE_HASH(sParams.c_str(), enc);
	Log(ENG_LOG_INFO, "%s", sParams.c_str());

	char sParamParent[1024];
	sprintf(sParamParent, " -processgroup quad -parentprocess %s_%d ", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);

	sCommandLine = sCommandLine + string(" ") + string(enc) + string(sParamParent);
//	sCommandLine = sCommandLine + string(" ") + string(enc);

	return sCommandLine;
}

std::string CViewerManager::PrepareAlarmCmdLine(){

	char sParamGeometria[1024];
	memset(sParamGeometria, 0x00, sizeof(sParamGeometria));
	char sParamFlusso[1024];
	memset(sParamFlusso, 0x00, sizeof(sParamFlusso));
	char sParamPort[1024];
	sprintf(sParamPort, "%d", m_nViewerWebPort); 
	char sParamWebsrv[1024];
	memset(sParamWebsrv, 0x00, sizeof(sParamWebsrv));
	char sParamLabel[1024];
	memset(sParamLabel, 0x00, sizeof(sParamLabel));
	char sParamLabel2[1024];
	memset(sParamLabel2, 0x00, sizeof(sParamLabel2));
	char sParamHWAcceleration[1024];
	memset(sParamHWAcceleration, 0x00, sizeof(sParamHWAcceleration));
	char sParamLog[1024];
	memset(sParamLog, 0x00, sizeof(sParamLog));
	char sParamBorder[1024];
	memset(sParamBorder, 0x00, sizeof(sParamBorder));
	char sParamScreenshotFile[1024];
	memset(sParamScreenshotFile, 0x00, sizeof(sParamScreenshotFile));
	char sParamThumbFile[1024];
	memset(sParamThumbFile, 0x00, sizeof(sParamThumbFile));
	char sParamScreenshot[1024];
	memset(sParamScreenshot, 0x00, sizeof(sParamScreenshot));
	char sParamMagnify[1024];
	memset(sParamMagnify, 0x00, sizeof(sParamMagnify));
	char sParamSplashDir[1024];
	memset(sParamSplashDir, 0x00, sizeof(sParamSplashDir));
	char sParamLogo[1024];
	memset(sParamLogo, 0x00, sizeof(sParamLogo));
	m_nViewerType = STREAM_MVIEWER2;

	if(!m_sLogo.empty())
		sprintf(sParamLogo, " -logo_blink -logo %s%s%s", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_sLogo.c_str());
	else
		sprintf(sParamLogo, " ");

	sprintf(sParamLog, " -l %s%s%d.log -z %d %s %s", g_config.m_sHomeDir.c_str(), LOG_SUBDIR, m_nViewerWebPort, g_config.m_nLogLevel, g_config.m_bIsDebug ? "-debug" : "", g_config.m_bNoAudio ? "" : "-audio");

	sprintf(sParamScreenshotFile, "%s%s%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
	sprintf(sParamThumbFile, "%s%sthumb_%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
	sprintf(sParamScreenshot, " -screenshot %s -thumb %s -screenshotfreq %d", sParamScreenshotFile, sParamThumbFile, g_config.m_nScreenshotFreq); 
	DeleteFile(sParamScreenshotFile);
	DeleteFile(sParamThumbFile);

	if(g_config.m_sSplashImgDir != "")
		sprintf(sParamSplashDir, " -splashdir %s", g_config.m_sSplashImgDir.c_str());
	else
		sprintf(sParamSplashDir, " ");
	
	if(IsPlaylist()){
		sprintf(sParamFlusso, " -cdc h264_rtsp -playlist -v %s -t %s", m_sPlaylistUrl.c_str(), g_config.m_sTransportProtocol.c_str()); 
		m_nViewerType = STREAM_XVIEWER2;
	}else if(IsRolling()){
		sprintf(sParamFlusso, " -cdc h264_rtsp -rolling -v %s -t %s", m_sRollingUrl.c_str(), g_config.m_sTransportProtocol.c_str()); 
		m_nViewerType = STREAM_XVIEWER2;
	}else if (m_sCodec == CODEC_IDLE){
		sprintf(sParamFlusso, " -e");
		sprintf(sParamScreenshot, "");
		m_nViewerType = STREAM_XVIEWER;
	}else if ((m_sCodec == CODEC_H264)||(m_sCodec == CODEC_H265)||(m_sCodec == CODEC_MP4)||(m_sCodec == CODEC_MJPEG_RTSP)){
//		if ((!m_sTunnelUrl.empty())&&(m_nCountMalfunctions > g_config.m_nMaxMalfunctions)){
		if (!m_sTunnelUrl.empty()){
			startRtspTunnelStream(this->GetLogger(), m_sTunnelUrl);
		}

		m_nViewerType = STREAM_XVIEWER2;
		if(m_sRtsp_url.rfind("file://", 0) == 0) {
//			sprintf(sParamFlusso, " -cdc %s -v %s", CODEC_GENERIC_FILE, m_sRtsp_url.c_str()); 
			std::string file = url_encode(m_sRtsp_url);
			sprintf(sParamFlusso, " -cdc %s -v \"%s\"", CODEC_GENERIC_FILE, file.c_str()); 
		}else if(!m_vod.dest.empty()){
			sprintf(sParamFlusso, " -cdc %s -u %s -t %s", m_sCodec.c_str(), m_vod.dest.c_str(), g_config.m_sTransportProtocol.c_str()); 
			if(g_config.m_bPreferFFViewer)
				m_nViewerType = STREAM_FFVIEWER;
		}else{
			sprintf(sParamFlusso, " -cdc %s -u %s -t %s", m_sCodec.c_str(), m_sRtsp_url.c_str(), g_config.m_sTransportProtocol.c_str()); 
			if(g_config.m_bPreferFFViewer)
				m_nViewerType = STREAM_FFVIEWER;
		}
	}else if (m_sCodec == CODEC_UDP_MULTICAST){
		sprintf(sParamFlusso, " -cdc udp_mcast -a %s -p %d", m_sVideoAddr.c_str(), m_nVideoPort); 
		m_nViewerType = STREAM_XVIEWER;
	}else if (m_sCodec == CODEC_RTP_URL){
		if (m_sMediaType.empty() || (m_sMediaType == "multicast")){
			sprintf(sParamFlusso, " -cdc rtp_mcast -u %s", m_sRtsp_url.c_str()); 
		}else{
			sprintf(sParamFlusso, " -cdc h264_rtsp -u %s", m_sRtsp_url.c_str()); 
		}
		m_nViewerType = STREAM_XVIEWER;
	}else if (m_sCodec == CODEC_MP1){
		if (m_sMediaType.empty() || (m_sMediaType == "multicast")){
			sprintf(sParamFlusso, " -a %s -p %d", m_sVideoAddr.c_str(), m_nVideoPort); 
		}else{
			int nStreamPort = 0;
			int nHbPort = 0;
			std::string sHbAddress = "127.0.0.1";
			std::string sHbMsg = "none";
			
			startTunnelerStream(this->GetLogger()  , m_sTunnelUrl, &nStreamPort , &nHbPort, &sHbAddress, &sHbMsg);
		
			sprintf(sParamFlusso, " -p %d -g %s -m %d -i %s", 
				nStreamPort, sHbAddress.c_str(), nHbPort, sHbMsg.c_str() ); 
			
		}
	}else if (m_sCodec == CODEC_MP4CS){
		if (m_sMediaType.empty() || (m_sMediaType == "multicast")){
			sprintf(sParamFlusso, " -q -a %s -p %d", m_sVideoAddr.c_str(), m_nVideoPort); 
		}else{
			int nStreamPort = 0;
			int nHbPort = 0;
			std::string sHbAddress = "127.0.0.1";
			std::string sHbMsg = "none";
			
			startTunnelerStream(this->GetLogger() , m_sTunnelUrl, &nStreamPort , &nHbPort, &sHbAddress, &sHbMsg);

			sprintf(sParamFlusso, " -q -p %d -g %s -m %d -i %s", 
				nStreamPort, sHbAddress.c_str(), nHbPort, sHbMsg.c_str() ); 
			
		}
	}else if (m_sCodec == CODEC_JPG){
		sprintf(sParamFlusso, " -k %s", m_sJpg_url.c_str()); 
	}else if (m_sCodec == CODEC_WEB_URL){
		std::string postdata = url_encode(m_sBrowserPostData);
		sprintf(sParamFlusso, " -url %s -post %s -refresh %d", m_sBrowserUrl.c_str(), postdata.c_str(), m_nBrowserRefreshrate); 
		m_nViewerType = IEBROWSER_VIEWER;
	}else if (m_sCodec == CODEC_WEB_IMG){
		std::string imgurl = url_encode(m_sBrowserUrl);
		ostringstream os1;
		std::string sUrlBase;
//		os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/" << IMG_FULLSCREEN_PAGE;
		os1 << g_config.m_sWebBase << "/" << IMG_FULLSCREEN_PAGE;
		sUrlBase = os1.str();
		char sParamRefreshrate[50];
		sprintf(sParamRefreshrate, "%d", m_nBrowserRefreshrate); 
		char sParamWidth[50];
		sprintf(sParamWidth, "%d", m_fs_w); 
		char sParamHeight[50];
		sprintf(sParamHeight, "%d", m_fs_h);
		char sParamRows[50];
		sprintf(sParamRows, "%d", m_nMagnifyRows);
		char sParamCols[50];
		sprintf(sParamCols, "%d", m_nMagnifyCols);
		char sParamRow[50];
		sprintf(sParamRow, "%d", m_nMagnifyRow);
		char sParamCol[50];
		sprintf(sParamCol, "%d", m_nMagnifyCol);
		search_and_replace(sUrlBase, string("&REFRESH="), string(sParamRefreshrate));
		search_and_replace(sUrlBase, string("&WIDTH="), string(sParamWidth));
		search_and_replace(sUrlBase, string("&HEIGHT="), string(sParamHeight));
		search_and_replace(sUrlBase, string("&ROWS="), string(sParamRows));
		search_and_replace(sUrlBase, string("&COLS="), string(sParamCols));
		search_and_replace(sUrlBase, string("&ROW="), string(sParamRow));
		search_and_replace(sUrlBase, string("&COL="), string(sParamCol));
		search_and_replace(sUrlBase, string("&URL="), imgurl);
		sprintf(sParamFlusso, " -url %s -post url=%s", sUrlBase.c_str(), imgurl.c_str()); 
		m_nViewerType = IEBROWSER_VIEWER;

	}else{
		sprintf(sParamFlusso, ""); 
	}

	
	
	int x = (int) ((g_config.m_nQuadWidth * m_fs_x) / 100.0);
	int y = (int) ((g_config.m_nQuadHeight * m_fs_y) / 100.0);
	int w = (int) ((g_config.m_nQuadWidth * m_fs_w) / 100.0);
	int h = (int) ((g_config.m_nQuadHeight * m_fs_h) / 100.0);
		
    sprintf(sParamGeometria, " -w %d -h %d -x %d -y %d", w, h, (x+g_config.m_nOffsetX), (y+g_config.m_nOffsetY));   

	
//    sprintf(sParamMagnify, " -rows %d -cols %d -row %d -col %d", m_nMagnifyRows, m_nMagnifyCols, m_nMagnifyRow, m_nMagnifyCol);   
    sprintf(sParamMagnify, " -zoom_x %.2f -zoom_y %.2f -zoom_w %.2f -zoom_h %.2f", m_fs_magnify_x, m_fs_magnify_y, m_fs_magnify_w, m_fs_magnify_h);   
	
	sprintf(sParamWebsrv, " -c %s -d %d", m_sViewerWebAddress.c_str(), m_nViewerWebPort); 
	
	if (!m_sLabel2.empty()){
		std::string label2 = url_encode(m_sLabel2);
		sprintf(sParamLabel2, " -o2 \"%s\"", label2.c_str());
	} 
	if (!m_sLabel.empty()){
		std::string label = url_encode(m_sLabel);
		sprintf(sParamLabel, " -o \"%s\" -font %d -fontpath %s -lbl_clr %s -lbl_shdw %s -lbl_bg %s -lbl_pol %d", 
			label.c_str(), 
			g_config.m_iLabelFont, 
			g_config.m_sLabelFontpath.c_str(), 
			g_config.m_sLabelRgb.c_str(), 
			g_config.m_sLabelRgbShadow.c_str(), 
			g_config.m_sLabelRgbBg.c_str(), 
			g_config.m_iLabelPolicy);
	}else{
		if (!g_config.m_sLabelRgb.empty())
			sprintf(sParamLabel, " -font %d -fontpath %s -lbl_clr %s -lbl_shdw %s -lbl_bg %s -lbl_pol %d",  
			g_config.m_iLabelFont, 
			g_config.m_sLabelFontpath.c_str(), 
			g_config.m_sLabelRgb.c_str(), 
			g_config.m_sLabelRgbShadow.c_str(), 
			g_config.m_sLabelRgbBg.c_str(), 
			g_config.m_iLabelPolicy);
		else{
			sprintf(sParamLabel, " -font %d -fontpath %s -lbl_pol %d",  
			g_config.m_iLabelFont, 
			g_config.m_sLabelFontpath.c_str(), 
			g_config.m_iLabelPolicy);
		}
	}
	
	
	if ( (m_sCodec==CODEC_MP4) && g_config.m_bPreferFFViewer==false ){
		sprintf(sParamLabel, "");
	}

	
	switch(g_config.m_iHwAcceleration)
	{
		case 0:
			sprintf(sParamHWAcceleration, "");
			break;
		case 2:
			if(m_nId >= g_manager.GetNumViewers()/2){
				sprintf(sParamHWAcceleration, "");
			}else{
				if(g_config.m_sHwAccel.empty())
					sprintf(sParamHWAcceleration, " -n"); 
				else
					sprintf(sParamHWAcceleration, " -n -hwaccel %s", g_config.m_sHwAccel.c_str()); 
			}
			break;
		case 1:
		default:
			if(g_config.m_sHwAccel.empty())
				sprintf(sParamHWAcceleration, " -n"); 
			else
				sprintf(sParamHWAcceleration, " -n -hwaccel %s", g_config.m_sHwAccel.c_str()); 
			break;
	}
	if((!g_config.m_sCGRenderer.empty())||(g_config.m_sCGRenderer != CG_RENDERER_AUTO))
		sprintf(sParamHWAcceleration, "%s -render %s", sParamHWAcceleration, g_config.m_sCGRenderer.c_str());

	if (!m_sBorderColor.empty()){
		sprintf(sParamBorder, " -b_clr %s -b_sz %s", m_sBorderColor.c_str(), m_sBorderSize.c_str()); 
	}else if (!g_config.m_sBorderRgb.empty()){
		sprintf(sParamBorder, " -b_clr %s -b_sz 1", g_config.m_sBorderRgb.c_str()); 
	}else{
		sprintf(sParamBorder, ""); 
	}
	
	std::string sCommandLine, sParams;
	sParams = string("-b");//borderless
	if ( g_config.bLowLatency ){
		sParams+= string(" -lowlat");
	}
	if(m_nViewerType == IEBROWSER_VIEWER){
		sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_IEBROWSER);
	}else{ 
		if(m_nViewerType == STREAM_XVIEWER){
			if(g_config.m_bPreferFFViewer)
				sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_FFVIEWER);
			else
				sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_XVIEWER);
		}else if(m_nViewerType == STREAM_XVIEWER2){
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_XVIEWER2);
		}else if(m_nViewerType == STREAM_FFVIEWER){
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_FFVIEWER);
		}else
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_MVIEWER2);

		sParams+= string(sParamBorder);
		sParams+= string(sParamHWAcceleration);  
		sParams+= string(sParamLabel);	
		sParams+= string(sParamLabel2);	
	}
	sParams+= string(sParamFlusso);	  
	sParams+= string(sParamGeometria);	  
	sParams+= string(sParamMagnify);
	sParams+= string(sParamWebsrv);	  

	sParams+= string(sParamLog);
	sParams+= string(sParamScreenshot);	
	sParams+= string(sParamSplashDir);	
	sParams+= string(sParamLogo);
	

	CMDLINE_INIT(g_config.m_iCmdLineType);
	char enc[2048];
	memset(enc, 0x00, sizeof(enc));
	CMDLINE_HASH(sParams.c_str(), enc);
	Log(ENG_LOG_INFO, "%s", sParams.c_str());

	char sParamParent[1024];
	sprintf(sParamParent, " -processgroup quad -parentprocess %s_%d ", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);

	sCommandLine = sCommandLine + string(" ") + string(enc) + string(sParamParent);
//	sCommandLine = sCommandLine + string(" ") + string(enc);

	return sCommandLine;
}



std::string CViewerManager::PrepareFreestandingViewerCmdLine(){

	char sParamGeometria[1024];
	memset(sParamGeometria, 0x00, sizeof(sParamGeometria));
	char sParamFlusso[1024];
	memset(sParamFlusso, 0x00, sizeof(sParamFlusso));
	char sParamPort[1024];
	sprintf(sParamPort, "%d", m_nViewerWebPort); 
	char sParamWebsrv[1024];
	memset(sParamWebsrv, 0x00, sizeof(sParamWebsrv));
	char sParamLabel[1024];
	memset(sParamLabel, 0x00, sizeof(sParamLabel));
	char sParamLabel2[1024];
	memset(sParamLabel2, 0x00, sizeof(sParamLabel2));
	char sParamHWAcceleration[1024];
	memset(sParamHWAcceleration, 0x00, sizeof(sParamHWAcceleration));
	char sParamLog[1024];
	memset(sParamLog, 0x00, sizeof(sParamLog));
	char sParamBorder[1024];
	memset(sParamBorder, 0x00, sizeof(sParamBorder));
	char sParamScreenshotFile[1024];
	memset(sParamScreenshotFile, 0x00, sizeof(sParamScreenshotFile));
	char sParamThumbFile[1024];
	memset(sParamThumbFile, 0x00, sizeof(sParamThumbFile));
	char sParamScreenshot[1024];
	memset(sParamScreenshot, 0x00, sizeof(sParamScreenshot));
	char sParamMagnify[1024];
	memset(sParamMagnify, 0x00, sizeof(sParamMagnify));
	char sParamSplashDir[1024];
	memset(sParamSplashDir, 0x00, sizeof(sParamSplashDir));
	m_nViewerType = STREAM_MVIEWER2;

	sprintf(sParamLog, " -l %s%s%d.log -z %d %s %s", g_config.m_sHomeDir.c_str(), LOG_SUBDIR, m_nViewerWebPort, g_config.m_nLogLevel, g_config.m_bIsDebug ? "-debug" : "", g_config.m_bNoAudio ? "" : "-audio");

	sprintf(sParamScreenshotFile, "%s%s%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
	sprintf(sParamThumbFile, "%s%sthumb_%d.jpg", g_config.m_sHomeDir.c_str(), IMG_SUBDIR, m_nViewerWebPort); 
	sprintf(sParamScreenshot, " -screenshot %s -thumb %s -screenshotfreq %d", sParamScreenshotFile, sParamThumbFile, g_config.m_nScreenshotFreq); 
	DeleteFile(sParamScreenshotFile);
	DeleteFile(sParamThumbFile);

	if(g_config.m_sSplashImgDir != "")
		sprintf(sParamSplashDir, " -splashdir %s", g_config.m_sSplashImgDir.c_str());
	else
		sprintf(sParamSplashDir, " ");
	
	if (m_sCodec == CODEC_IDLE){
		sprintf(sParamFlusso, " -e");
		sprintf(sParamScreenshot, "");
		m_nViewerType = STREAM_XVIEWER;
	}else if (m_sCodec == CODEC_MP4){
		m_nViewerType = STREAM_XVIEWER;

		sprintf(sParamFlusso, " -cdc mpeg4_rtsp  -u %s -t %s", m_sRtsp_url.c_str(), g_config.m_sTransportProtocol.c_str()); 

		if ((!m_sTunnelUrl.empty())&&(m_nCountMalfunctions > g_config.m_nMaxMalfunctions)){
			startRtspTunnelStream(this->GetLogger(), m_sTunnelUrl);
		}
	}else if ((m_sCodec == CODEC_H264)||(m_sCodec == CODEC_H265)){
		sprintf(sParamFlusso, " -cdc %s -u %s -t %s", m_sCodec.c_str(), m_sRtsp_url.c_str(), g_config.m_sTransportProtocol.c_str()); 
		m_nViewerType = STREAM_XVIEWER2;
		if(g_config.m_bPreferFFViewer)
			m_nViewerType = STREAM_FFVIEWER;
//		if(m_sCodec == CODEC_H265)
//			m_nViewerType = STREAM_FFVIEWER;

		if ((!m_sTunnelUrl.empty())&&(m_nCountMalfunctions > g_config.m_nMaxMalfunctions)){
			startRtspTunnelStream(this->GetLogger(), m_sTunnelUrl);
		}
	}else if (m_sCodec == CODEC_MJPEG_RTSP){
		sprintf(sParamFlusso, " -cdc mjpeg_rtsp -u %s", m_sRtsp_url.c_str()); 
		m_nViewerType = STREAM_XVIEWER;
	}else if (m_sCodec == CODEC_UDP_MULTICAST){
		sprintf(sParamFlusso, " -cdc udp_mcast -a %s -p %d", m_sVideoAddr.c_str(), m_nVideoPort); 
		m_nViewerType = STREAM_XVIEWER;
	}else if (m_sCodec == CODEC_RTP_URL){
		if (m_sMediaType.empty() || (m_sMediaType == "multicast")){
			sprintf(sParamFlusso, " -cdc rtp_mcast -u %s", m_sRtsp_url.c_str()); 
		}else{
			sprintf(sParamFlusso, " -cdc h264_rtsp -u %s", m_sRtsp_url.c_str()); 
		}
		m_nViewerType = STREAM_XVIEWER;
	}else if (m_sCodec == CODEC_MP1){
		if (m_sMediaType.empty() || (m_sMediaType == "multicast")){
			sprintf(sParamFlusso, " -a %s -p %d", m_sVideoAddr.c_str(), m_nVideoPort); 
		}else{
			int nStreamPort = 0;
			int nHbPort = 0;
			std::string sHbAddress = "127.0.0.1";
			std::string sHbMsg = "none";
			
			startTunnelerStream(this->GetLogger()  , m_sTunnelUrl, &nStreamPort , &nHbPort, &sHbAddress, &sHbMsg);
		
			sprintf(sParamFlusso, " -p %d -g %s -m %d -i %s", 
				nStreamPort, sHbAddress.c_str(), nHbPort, sHbMsg.c_str() ); 
			
		}
	}else if (m_sCodec == CODEC_MP4CS){
		if (m_sMediaType.empty() || (m_sMediaType == "multicast")){
			sprintf(sParamFlusso, " -q -a %s -p %d", m_sVideoAddr.c_str(), m_nVideoPort); 
		}else{
			int nStreamPort = 0;
			int nHbPort = 0;
			std::string sHbAddress = "127.0.0.1";
			std::string sHbMsg = "none";
			
			startTunnelerStream(this->GetLogger() , m_sTunnelUrl, &nStreamPort , &nHbPort, &sHbAddress, &sHbMsg);

			sprintf(sParamFlusso, " -q -p %d -g %s -m %d -i %s", 
				nStreamPort, sHbAddress.c_str(), nHbPort, sHbMsg.c_str() ); 
			
		}
	}else if (m_sCodec == CODEC_JPG){
		sprintf(sParamFlusso, " -k %s", m_sJpg_url.c_str()); 
	}else if (m_sCodec == CODEC_WEB_URL){
		std::string postdata = url_encode(m_sBrowserPostData);
		sprintf(sParamFlusso, " -url %s -post %s -refresh %d", m_sBrowserUrl.c_str(), postdata.c_str(), m_nBrowserRefreshrate); 
		m_nViewerType = IEBROWSER_VIEWER;
	}else if (m_sCodec == CODEC_WEB_IMG){
		std::string imgurl = url_encode(m_sBrowserUrl);
		ostringstream os1;
		std::string sUrlBase;
//		os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/" << IMG_FULLSCREEN_PAGE;
		os1 << g_config.m_sWebBase << "/" << IMG_FULLSCREEN_PAGE;
		sUrlBase = os1.str();
		char sParamRefreshrate[50];
		sprintf(sParamRefreshrate, "%d", m_nBrowserRefreshrate); 
		char sParamWidth[50];
		sprintf(sParamWidth, "%d", m_fs_w); 
		char sParamHeight[50];
		sprintf(sParamHeight, "%d", m_fs_h);
		char sParamRows[50];
		sprintf(sParamRows, "%d", m_nMagnifyRows);
		char sParamCols[50];
		sprintf(sParamCols, "%d", m_nMagnifyCols);
		char sParamRow[50];
		sprintf(sParamRow, "%d", m_nMagnifyRow);
		char sParamCol[50];
		sprintf(sParamCol, "%d", m_nMagnifyCol);
		search_and_replace(sUrlBase, string("&REFRESH="), string(sParamRefreshrate));
		search_and_replace(sUrlBase, string("&WIDTH="), string(sParamWidth));
		search_and_replace(sUrlBase, string("&HEIGHT="), string(sParamHeight));
		search_and_replace(sUrlBase, string("&ROWS="), string(sParamRows));
		search_and_replace(sUrlBase, string("&COLS="), string(sParamCols));
		search_and_replace(sUrlBase, string("&ROW="), string(sParamRow));
		search_and_replace(sUrlBase, string("&COL="), string(sParamCol));
		search_and_replace(sUrlBase, string("&URL="), imgurl);
		sprintf(sParamFlusso, " -url %s -post url=%s", sUrlBase.c_str(), imgurl.c_str()); 
		m_nViewerType = IEBROWSER_VIEWER;

	}else{
		sprintf(sParamFlusso, ""); 
	}

	
	
	int x = (int) ((g_config.m_nQuadWidth * m_fs_x) / 100.0);
	int y = (int) ((g_config.m_nQuadHeight * m_fs_y) / 100.0);
	int w = (int) ((g_config.m_nQuadWidth * m_fs_w) / 100.0);
	int h = (int) ((g_config.m_nQuadHeight * m_fs_h) / 100.0);
		
    sprintf(sParamGeometria, " -w %d -h %d -x %d -y %d", w, h, (x+g_config.m_nOffsetX), (y+g_config.m_nOffsetY));   

	
//    sprintf(sParamMagnify, " -rows %d -cols %d -row %d -col %d", m_nMagnifyRows, m_nMagnifyCols, m_nMagnifyRow, m_nMagnifyCol);   
    sprintf(sParamMagnify, " -zoom_x %.2f -zoom_y %.2f -zoom_w %.2f -zoom_h %.2f", m_fs_magnify_x, m_fs_magnify_y, m_fs_magnify_w, m_fs_magnify_h);   
	
	sprintf(sParamWebsrv, " -c %s -d %d", m_sViewerWebAddress.c_str(), m_nViewerWebPort); 
	
	if (!m_sLabel2.empty()){
		std::string label2 = url_encode(m_sLabel2);
		sprintf(sParamLabel2, " -o2 \"%s\"", label2.c_str());
	} 
	if (!m_sLabel.empty()){
		std::string label = url_encode(m_sLabel);
		sprintf(sParamLabel, " -o \"%s\" -font %d -fontpath %s -lbl_clr %s -lbl_shdw %s -lbl_bg %s -lbl_pol %d", 
			label.c_str(), 
			g_config.m_iLabelFont, 
			g_config.m_sLabelFontpath.c_str(), 
			g_config.m_sLabelRgb.c_str(), 
			g_config.m_sLabelRgbShadow.c_str(), 
			g_config.m_sLabelRgbBg.c_str(), 
			g_config.m_iLabelPolicy);
	}else{
		if (!g_config.m_sLabelRgb.empty())
			sprintf(sParamLabel, " -font %d -fontpath %s -lbl_clr %s -lbl_shdw %s -lbl_bg %s -lbl_pol %d",  
			g_config.m_iLabelFont, 
			g_config.m_sLabelFontpath.c_str(), 
			g_config.m_sLabelRgb.c_str(), 
			g_config.m_sLabelRgbShadow.c_str(), 
			g_config.m_sLabelRgbBg.c_str(), 
			g_config.m_iLabelPolicy);
		else{
			sprintf(sParamLabel, " -font %d -fontpath %s -lbl_pol %d",  
			g_config.m_iLabelFont, 
			g_config.m_sLabelFontpath.c_str(), 
			g_config.m_iLabelPolicy);
		}
	}
	
	
	if ( (m_sCodec==CODEC_MP4) && g_config.m_bPreferFFViewer==false ){
		sprintf(sParamLabel, "");
	}

	
	switch(g_config.m_iHwAcceleration)
	{
		case 0:
			sprintf(sParamHWAcceleration, "");
			break;
		case 2:
			if(m_nId >= g_manager.GetNumViewers()/2){
				sprintf(sParamHWAcceleration, "");
			}else{
				if(g_config.m_sHwAccel.empty())
					sprintf(sParamHWAcceleration, " -n"); 
				else
					sprintf(sParamHWAcceleration, " -n -hwaccel %s", g_config.m_sHwAccel.c_str()); 
			}
			break;
		case 1:
		default:
			if(g_config.m_sHwAccel.empty())
				sprintf(sParamHWAcceleration, " -n"); 
			else
				sprintf(sParamHWAcceleration, " -n -hwaccel %s", g_config.m_sHwAccel.c_str()); 
			break;
	}
	if((!g_config.m_sCGRenderer.empty())||(g_config.m_sCGRenderer != CG_RENDERER_AUTO))
		sprintf(sParamHWAcceleration, "%s -render %s", sParamHWAcceleration, g_config.m_sCGRenderer.c_str());

	if (!m_sBorderColor.empty()){
		sprintf(sParamBorder, " -b_clr %s -b_sz %s", m_sBorderColor.c_str(), m_sBorderSize.c_str()); 
	}else if (!g_config.m_sBorderRgb.empty()){
		sprintf(sParamBorder, " -b_clr %s -b_sz 1", g_config.m_sBorderRgb.c_str()); 
	}else{
		sprintf(sParamBorder, ""); 
	}
	
	std::string sCommandLine, sParams;
	sParams = string("-b -notop");//borderless, no topmost
	if ( g_config.bLowLatency ){
		sParams+= string(" -lowlat");
	}
	if(m_nViewerType == IEBROWSER_VIEWER){
		sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_IEBROWSER);
	}else{ 
		if(m_nViewerType == STREAM_XVIEWER){
			if(g_config.m_bPreferFFViewer)
				sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_FFVIEWER);
			else
				sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_XVIEWER);
		}else if(m_nViewerType == STREAM_XVIEWER2){
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_XVIEWER2);
		}else if(m_nViewerType == STREAM_FFVIEWER){
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_FFVIEWER);
		}else
			sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_MVIEWER2);

		sParams+= string(sParamBorder);
		sParams+= string(sParamHWAcceleration);  
		sParams+= string(sParamLabel);	
		sParams+= string(sParamLabel2);	
	}
	sParams+= string(sParamFlusso);	  
	sParams+= string(sParamGeometria);	  
	sParams+= string(sParamMagnify);
	sParams+= string(sParamWebsrv);	  

	sParams+= string(sParamLog);
	sParams+= string(sParamScreenshot);	
	sParams+= string(sParamSplashDir);	
	

	CMDLINE_INIT(g_config.m_iCmdLineType);
	char enc[2048];
	memset(enc, 0x00, sizeof(enc));
	CMDLINE_HASH(sParams.c_str(), enc);
	Log(ENG_LOG_INFO, "%s", sParams.c_str());

	char sParamParent[1024];
	sprintf(sParamParent, " -processgroup quad -parentprocess %s_%d ", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);

	sCommandLine = sCommandLine + string(" ") + string(enc) + string(sParamParent);
//	sCommandLine = sCommandLine + string(" ") + string(enc);

	return sCommandLine;
}

bool CViewerManager::ResetZoom(void){

	
	m_nZoomFactor = 1;
	m_nZoomPosX = -1;
	m_nZoomPosY = -1;

	if (!SaveConfig()){
		Log(ENG_LOG_WARNING, "Impossibile resettare lo stato di zoom per viewer %d", m_nId);
		return false;
	}
	return true;
}


bool CViewerManager::SetLogLevel(int sNewLevel){
	std::string url_to_open = string("http://") + m_sViewerWebAddress;
	url_to_open+= string(":") + CStringUtil::to_string(m_nViewerWebPort) + string("/setloglevel?level=") + CStringUtil::to_string(sNewLevel);  

	
	std::string sXMLrisposta = OpenUrlGet(url_to_open, this->GetLogger(), 200, 1000);
	if (sXMLrisposta.empty()){
		return false;
	}

	std::string  result = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("result"));
	std::string  error = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("error"));
	if(result.empty())
		return false;

	if (result != std::string("1")){
		Log(ENG_LOG_WARNING, "errore setloglevel, codice errore %s [%s]", result.c_str(), error.c_str());
		return false;
	}

	return true; 
}

bool CViewerManager::SetLabel(std::string sNewLabel, std::string sNewLabel2){	
	std::string url_to_open = string("http://") + m_sViewerWebAddress;
	url_to_open+= string(":") + CStringUtil::to_string(m_nViewerWebPort) + string("/setlabel?label=") + url_encode(sNewLabel);  
	if(!sNewLabel2.empty()){
		url_to_open +=  string("&label2=") + url_encode(sNewLabel2);
	}
	
	std::string sXMLrisposta = OpenUrlGet(url_to_open, this->GetLogger(), 200, 1000);
	if (sXMLrisposta.empty()){
		return false;
	}

	std::string  result = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("result"));
	std::string  error = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("error"));
	if(result.empty())
		return false;

	if (result != std::string("1")){
		Log(ENG_LOG_WARNING, "errore setlabel, codice errore %s [%s]", result.c_str(), error.c_str());
		return false;
	}
	
	m_sLabel = sNewLabel;
	if (!SaveConfig()){
		Log(ENG_LOG_WARNING, "Impossibile aggiornare lo stato per viewer %d, per un setlabel", m_nId);
		return false;
	}

	return true; 
}



bool CViewerManager::RequestSnapshot(){
	Log(ENG_LOG_DEBUG_PARANOIC, "RequestSnapshot()");
	
	if ((( m_nViewerMode == MODE_BROWSER )&&(g_config.m_bBrowserExternal))||
		( m_nViewerMode == MODE_DESKTOP )||
		( m_nViewerMode == MODE_DESKEXTEND )){
		if (!SendMsg(MSG_TYPE_SNAPSHOT, 0, 0, false, true)){
			Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di snapshot del viewer al thread.");
			return false;
		}
		return true;
	}
	Log(ENG_LOG_DEBUG_PARANOIC, "Viewer %d non e' in modalita' adatta, non chiedo la snapshot", m_nId);
	return true;
}	


bool CViewerManager::GetSnapshot(){
	Log(ENG_LOG_DEBUG_PARANOIC, "GetSnapshot(%d)", m_nId);
	if(m_sScreenshotPath.empty())
		return false;


	HDC hScreenDC = CreateDC("DISPLAY", NULL, NULL, NULL);     
//	HDC hScreenDC = GetDC(GetDesktopWindow());     
	HDC hMemoryDC = CreateCompatibleDC(hScreenDC);

//	int vw = GetSystemMetrics (SM_CXVIRTUALSCREEN); 
//	int vh = GetSystemMetrics (SM_CYVIRTUALSCREEN);
	int src_top = g_config.m_nOffsetY;
	int src_left = g_config.m_nOffsetX;
	int src_width = g_config.m_nQuadWidth;
	int src_height = g_config.m_nQuadHeight;
	int dst_top = 0;
	int dst_left = 0;
	int dst_width = g_config.m_nSnapshotWidth;
	int dst_height = g_config.m_nSnapshotHeight;

	if(dst_width < 0){
		if(g_config.m_nQuadWidth > 700){
			if((g_config.m_nQuadWidth / (g_config.m_nQuadHeight * 1.0)) < 0.66){ //9:16  monitor verticale
				dst_width = 360;
				dst_height = 640;
			}else if((g_config.m_nQuadWidth / (g_config.m_nQuadHeight * 1.0)) < 1){ //3:4  monitor verticale
				dst_width = 288;
				dst_height = 352;
			}else if((g_config.m_nQuadWidth / (g_config.m_nQuadHeight * 1.0)) > 1.5){ //16:9
				dst_width = 640;
				dst_height = 360;
			}else{ // 4:3
				dst_width = 352;
				dst_height = 288;
			}
		}else{
			dst_width = g_config.m_nQuadWidth;
			dst_height = g_config.m_nQuadHeight;
		}
	}
	Log(ENG_LOG_DEBUG,"getting snapshot of desktop [top=%d - left=%d][%d x %d] --> [%d x %d] [%s]", src_top, src_left, src_width, src_height, dst_width, dst_height, m_sScreenshotPath.c_str());

	// maybe worth checking these are positive values
	HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, dst_width, dst_height);

	// get a new bitmap
	SelectObject(hMemoryDC, hBitmap);
//	BitBlt(hMemoryDC, 0, 0, width, height, hScreenDC, left, top, SRCCOPY|CAPTUREBLT);
	SetStretchBltMode(hMemoryDC, HALFTONE);
	StretchBlt(hMemoryDC, dst_left, dst_top, dst_width, dst_height, hScreenDC, src_left, src_top, src_width, src_height, SRCCOPY|CAPTUREBLT);


/*
	// get the device context of the screen
//	HDC hScreenDC = CreateDC("DISPLAY", NULL, NULL, NULL);     
	HDC hScreenDC = GetDC(NULL);     
	// and a device context to put it in
	HDC hMemoryDC = CreateCompatibleDC(hScreenDC);

	int width = GetDeviceCaps(hScreenDC, HORZRES);
	int height = GetDeviceCaps(hScreenDC, VERTRES);
	Log(ENG_LOG_DEBUG,"getting snapshot of desktop [%d x %d]", width, height);

	// maybe worth checking these are positive values
	HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, width, height);

	// get a new bitmap
	SelectObject(hMemoryDC, hBitmap);
	BitBlt(hMemoryDC, 0, 0, width, height, hScreenDC, 0, 0, SRCCOPY);
*/
	// clean up
	DeleteDC(hMemoryDC);
	DeleteDC(hScreenDC);	


	CImage image;
	image.Attach(hBitmap);
	image.Save(m_sScreenshotPath.c_str());
	Log(ENG_LOG_DEBUG_PARANOIC,"[%s] [%s]", m_sScreenshotPath.c_str(), "image saved");

	if(!m_sThumbnailPath.empty()){
		CxImage img;
		if(img.CreateFromHBITMAP(hBitmap)){
			RGBQUAD q={128,128,128,0};
			if(img.Thumbnail((img.GetWidth()/2), (img.GetHeight()/2), q)){
				if(img.Save(m_sThumbnailPath.c_str()))
				{
					Log(ENG_LOG_VERBOSE, "thumbnail image %s saved", m_sThumbnailPath.c_str());
				}
				else
				{
					Log(ENG_LOG_WARNING, "save image %s failed", m_sThumbnailPath.c_str());
				}
			}
			else
			{
				Log(ENG_LOG_INFO, "thumbnail image not valid");
			}
		}
	}
	return true;
}	


bool CViewerManager::RespawnViewer(){
	Log(ENG_LOG_DEBUG_PARANOIC, "RespawnViewer()");
	
	if((m_nViewerMode == MODE_FREESTANDING)||(m_nViewerMode == MODE_ALARM)){
		if((m_fs_w<=0)||(m_fs_h<=0)){
			Log(ENG_LOG_DEBUG_PARANOIC, "Viewer %d e' libero, non faccio respawn", m_nId);
			return true;
		}
	}else if(m_nViewerMode == MODE_DESKTOP){
		Log(ENG_LOG_DEBUG_PARANOIC, "Modalita' desktop, non faccio respawn", m_nId);
		return true;
	}
	else if (m_nZoomFactor<=0){
		Log(ENG_LOG_DEBUG_PARANOIC, "Viewer %d e' in pausa, non faccio respawn", m_nId);
		return true;
	}
	
	if (!SendMsg(MSG_TYPE_RESPAWN, 0, 0, false, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di respawn del viewer al thread.");
		return false;
	}

	
	return true;
}	


bool CViewerManager::KillViewer(void){
	if (!SendMsg(MSG_TYPE_KILLVIEWER, 0, 0, true, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di kill del viewer al thread.");
		return false;
	}
	return true;

}




void CViewerManager::ParseMsg(unsigned int type, void* param1, int param2)
{
	switch (type) 
	{
		case MSG_TYPE_START_VIEWER: {
			Log(ENG_LOG_DEBUG_PARANOIC, "CViewerManager %d: Ricevuto un messaggio di tipo MSG_TYPE_START_VIEWER", m_PidViewer.GetPid());
			
			time_t now = time(NULL);
			m_nCountMalfunctions = 0;
			m_timeLastMalfunction = 0;
			if(m_timeLastHeartbeat <= 0)
				m_timeLastHeartbeat = now;
			
			if (param1 == NULL) {
				Log(ENG_LOG_WARNING, "Ricevuto un messaggio di tipo START senza parametro");
				break;
			}
			
			std::string* pCommandLine = (std::string*)param1;

			
//			if (!m_PidViewer.Init(pCommandLine->c_str(), false, true)){
			if (!m_PidViewer.Init(pCommandLine->c_str())){
				Log(ENG_LOG_WARNING, "CViewerManager (pid=%d): problema nell'istanza della riga di comando del viewer %d [%s]", m_PidViewer.GetPid(),  m_nId, PrintViewerType().c_str());
				break;
			}
//			if (!m_PidViewer.Stop()){//dentro la init c'e' gia' una stop()
				
//			}
			if (!m_PidViewer.Start()){
				Log(ENG_LOG_WARNING, "CViewerManager (pid=%d): problema nell'avvio di processo viewer %d [%s]", m_PidViewer.GetPid(),  m_nId, PrintViewerType().c_str());
			}else{
				Log(ENG_LOG_DEBUG, "CViewerManager (pid=%d): avviato viewer %d [%s]", m_PidViewer.GetPid(),  m_nId, PrintViewerType().c_str());
			}
			
			SAFE_DELETE(pCommandLine);
			break;
		}
		
		case MSG_TYPE_RESPAWN: {
			Log(ENG_LOG_DEBUG_PARANOIC, "CViewerManager [%d][%s](pid=%d): Ricevuto un messaggio di tipo MSG_TYPE_RESPAWN", m_nId, PrintViewerType().c_str(), m_PidViewer.GetPid());
			
			time_t now = time(NULL);
			int oldpid = m_PidViewer.GetPid();
	
			if(( !m_sHbtUrl.empty() )&&(m_timeLastHeartbeat > 0)&&((now - m_timeLastHeartbeat) > HBT_LOOP )){
				//invio dell'hearbeat alla sorgente
				Log(ENG_LOG_DEBUG, "CViewerManager (pid=%d): Invio heartbeat del viewer [%d] ad %s", m_PidViewer.GetPid(), m_nId, m_sHbtUrl.c_str());
				std::string ret = SendHeartbeat();
/*
				if( ret == "active"){
					now = time(NULL);
					m_timeLastHeartbeat = now;
					Log(ENG_LOG_TRACE, "CViewerManager (id=%d) Invio heartbeat ok", m_nId);
				}else if((now - m_timeLastHeartbeat) > MAX_HBT_VIEWER_DELAY ){
					Log(ENG_LOG_WARNING, "CViewerManager %d [%s]: comando di stop per mancanza di heartbeat verso l'ingresso [hbt=%s]",  m_nId, PrintViewerType().c_str(), ret.c_str());
					m_nCountMalfunctions = 0;
					m_timeLastMalfunction = 0;
					SendStopViewer();
					break;
				}
*/
			}

			if((m_nViewerMode == MODE_ALARM)&&(m_nViewerTimeout > 0)&&((now - m_timeStartViewer) > m_nViewerTimeout)){
				//e' un allarme con timeout: si spenge
				Log(ENG_LOG_WARNING, "CViewerManager %d [%s]: comando di stop dell'allarme per raggiunto timeout [timeout=%d sec]",  m_nId, PrintViewerType().c_str(), m_nViewerTimeout);
				SendStopAlarm();
				break;
			}/*else if(m_nViewerMode == MODE_DESKEXTEND){ //non serve se l'extender è lanciato fullscreen  e non c'è la barra di Win
				if(m_timeLastHeartbeat > 0){
					if((now - m_timeLastHeartbeat) > BRINGTOTOP_LOOP ){
						m_timeLastHeartbeat = now;
						BringToTop(oldpid);
					}
				}else{
					m_timeLastHeartbeat = now;
				}
			}*/

			int ret = m_PidViewer.Respawn();
			now = time(NULL);
			
			if (ret == IS_ALIVE){
				
				SaveStatus();
				if (GetStatus() == "malfunction"){
					m_nCountMalfunctions++;
					Log(ENG_LOG_DEBUG, "CViewerManager (pid=%d): Ricevuto un 'malfunction' (n. %d) dal viewer [%d][%s]", m_PidViewer.GetPid(), m_nCountMalfunctions, m_nId, PrintViewerType().c_str());
					if (m_nCountMalfunctions <= g_config.m_nMaxMalfunctions){
						m_timeLastMalfunction = now;
					}
				}
				else if(m_timeLastMalfunction > 0){
					if((now - m_timeLastMalfunction) > g_config.m_nMalfunctionResetTimeout ){
						//se e' trascorso abbastanza tempo dall'ultimo malfunction resetto il contatore
						Log(ENG_LOG_DEBUG, "CViewerManager (pid=%d): Reset del contatore di 'malfunction' (%d) del viewer [%d][%s] dopo %d secondi di attivita'", m_PidViewer.GetPid(), m_nCountMalfunctions, m_nId, PrintViewerType().c_str(), (now - m_timeLastMalfunction));
						m_nCountMalfunctions=0;
						m_timeLastMalfunction=0;
					}
					else if((!m_sPlaylistUrl.empty())&&((now - m_timeLastMalfunction) > 5 )){
						//se e' trascorso abbastanza tempo dall'ultimo malfunction resetto il contatore
						Log(ENG_LOG_DEBUG, "CViewerManager (pid=%d): Reset del contatore di 'malfunction' (%d) del viewer [%d][%s] in playlist'", m_PidViewer.GetPid(), m_nCountMalfunctions, m_nId, PrintViewerType().c_str());
						m_nCountMalfunctions=0;
						m_timeLastMalfunction=0;
					}
					else if((!m_sRollingUrl.empty())&&((now - m_timeLastMalfunction) > 5 )){
						//se e' trascorso abbastanza tempo dall'ultimo malfunction resetto il contatore
						Log(ENG_LOG_DEBUG, "CViewerManager (pid=%d): Reset del contatore di 'malfunction' (%d) del viewer [%d][%s] in rolling'", m_PidViewer.GetPid(), m_nCountMalfunctions, m_nId, PrintViewerType().c_str());
						m_nCountMalfunctions=0;
						m_timeLastMalfunction=0;
					}
				}

				if (m_nCountMalfunctions > g_config.m_nMaxMalfunctions){
					
					Log(ENG_LOG_ERR, "CViewerManager (pid=%d): Necessario riavvio del viewer [%d][%s]: troppi 'malfunction' (%d)", m_PidViewer.GetPid(), m_nId, PrintViewerType().c_str(), m_nCountMalfunctions);							
					if (KillViewer()){
						switch(m_nViewerMode)
						{
							case MODE_BROWSER:
								if (StartBrowser()){
									m_nCountMalfunctions=0;
									m_timeLastMalfunction=0;
								}
								break;
							case MODE_VIDEOWALL:
								if (StartVideowall()){
									m_nCountMalfunctions=0;
									m_timeLastMalfunction=0;
								}
								break;
							case MODE_FREESTANDING:
								if (StartFreestandingViewer()){
									m_nCountMalfunctions=0;
									m_timeLastMalfunction=0;
								}
								break;
							case MODE_ALARM:
								if (StartAlarmViewer()){
									m_nCountMalfunctions=0;
									m_timeLastMalfunction=0;
								}
								break;
							case MODE_DESKEXTEND:
								if (StartDesktopExtender()){
									m_nCountMalfunctions=0;
									m_timeLastMalfunction=0;
								}
								break;
							case MODE_QUAD:
							default:
								if (StartViewer()){
									m_nCountMalfunctions=0;
									m_timeLastMalfunction=0;
								}
								break;
						}
					}else{
						Log(ENG_LOG_ERR, "CViewerManager [%d][%s](pid=%d): Errore nell'invocare la kill per troppo malfunction, ci riprovo tra poco", m_nId, PrintViewerType().c_str(), m_PidViewer.GetPid());		
					}
				}

			}else if (ret == IS_RESTART){
				Log(ENG_LOG_ERR, "CViewerManager: Riavviato viewer [%d][%s](pid=%d) perche' il processo [old pid=%d] e' morto", m_nId, PrintViewerType().c_str(), m_PidViewer.GetPid(), oldpid);							
				m_nCountMalfunctions = 0;
				m_timeLastMalfunction = 0;
			}else if (ret == IS_DOWN){
				Log(ENG_LOG_ERR, "CViewerManager (pid=%d): Necessario riavvio del viewer [%d][%s]: non funzionante", m_PidViewer.GetPid(), m_nId, PrintViewerType().c_str());							
				if (KillViewer()){
					switch(m_nViewerMode)
					{
						case MODE_BROWSER:
							if (StartBrowser()){
								m_nCountMalfunctions=0;
								m_timeLastMalfunction=0;
							}
							break;
						case MODE_VIDEOWALL:
							if (StartVideowall()){
								m_nCountMalfunctions=0;
								m_timeLastMalfunction=0;
							}
							break;
						case MODE_FREESTANDING:
							if (StartFreestandingViewer()){
								m_nCountMalfunctions=0;
								m_timeLastMalfunction=0;
							}
							break;
						case MODE_ALARM:
							if (StartAlarmViewer()){
								m_nCountMalfunctions=0;
								m_timeLastMalfunction=0;
							}
							break;
						case MODE_QUAD:
						default:
							if (StartViewer()){
								m_nCountMalfunctions=0;
								m_timeLastMalfunction=0;
							}
							break;
					}
				}else{
					Log(ENG_LOG_ERR, "CViewerManager [%d][%s](pid=%d): Errore nell'invocare la kill per non funzionamento, ci riprovo tra poco", m_nId, PrintViewerType().c_str(), m_PidViewer.GetPid());		
				}
			}


			break;
		}
		case MSG_TYPE_KILLVIEWER: {
			Log(ENG_LOG_DEBUG_PARANOIC + 2, "CViewerManager [%d][%s](pid=%d): Ricevuto un messaggio di tipo MSG_TYPE_KILLVIEWER", m_nId, PrintViewerType().c_str(), m_PidViewer.GetPid());
			
			bool ret = m_PidViewer.Stop(); 
			
			m_nCountMalfunctions = 0;
			m_timeLastMalfunction = 0;
			break;
		}
		case MSG_TYPE_SNAPSHOT: {
			Log(ENG_LOG_DEBUG_PARANOIC + 2, "CViewerManager [%d][%s](pid=%d): Ricevuto un messaggio di tipo MSG_TYPE_SNAPSHOT", m_nId, PrintViewerType().c_str(), m_PidViewer.GetPid());
			
			bool ret = GetSnapshot(); 
			break;
		}
		case MSG_TYPE_TOPMOST: {
			Log(ENG_LOG_DEBUG_PARANOIC + 2, "CViewerManager [%d][%s](pid=%d): Ricevuto un messaggio di tipo MSG_TYPE_TOPMOST", m_nId, PrintViewerType().c_str(), m_PidViewer.GetPid());
			
			BringToTop(m_PidViewer.GetPid()); 
			break;
		}
		default:
			Log(ENG_LOG_ERR, "CViewerManager [%d][%s](pid=%d): Ricevuto un messaggio di tipo sconosciuto [%d]", m_nId, PrintViewerType().c_str(), m_PidViewer.GetPid(), type);
			break;
	}
}



void CViewerManager::PurgeMsg(unsigned int type, void* param1, int param2)
{
	switch (type) {
		case MSG_TYPE_START_VIEWER:{
			
			std::string* pCommandLine = (std::string*)param1;
			SAFE_DELETE(pCommandLine);
			break;
		}
		case MSG_TYPE_RESPAWN: {
			
			break;
		}
		case MSG_TYPE_KILLVIEWER: {
			
			break;
		}
		default:
			break;

	}
}

std::string CViewerManager::SendHeartbeat(void){
	if(m_sHbtUrl.empty())
		return "";

	struct http_call_info * pInfo = new http_call_info;
	pInfo->url = m_sHbtUrl;
	pInfo->postdata = "";
	pInfo->connectTimeout = 100;
	pInfo->readTimeout = 900;
	if (!g_manager.SendMsg(CQuadManager::MSG_TYPE_CHECKVIEWER_HEARTBEAT, pInfo, m_nId, true)){
		Log(ENG_LOG_WARNING, "CViewerManager [%d][%s](pid=%d): Problema nell'accodare la richiesta al thread. Non e' possibile inviare l'heartbeat", m_nId, PrintViewerType().c_str(), m_PidViewer.GetPid());
		SAFE_DELETE(pInfo);
	}
	return "";


/*	
	std::string sXMLrisposta = OpenUrlGet(m_sHbtUrl, this->GetLogger(), 200, 1000);
	if (sXMLrisposta.empty()){
		return "inactive";
	}

	std::string  status = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("status"));
	if(status.empty())
		return "inactive";
	return status;
*/
}
void CViewerManager::CheckHeartbeat(std::string result){
	time_t now = time(NULL);
	if( result == "active"){
		m_timeLastHeartbeat = now;
		Log(ENG_LOG_TRACE, "CViewerManager (id=%d) Invio heartbeat ok", m_nId);
	}else if((now - m_timeLastHeartbeat) > MAX_HBT_VIEWER_DELAY ){
		Log(ENG_LOG_WARNING, "CViewerManager %d [%s]: comando di stop per mancanza di heartbeat verso l'ingresso [hbt=%s]",  m_nId, PrintViewerType().c_str(), result.c_str());
		m_nCountMalfunctions = 0;
		m_timeLastMalfunction = 0;
		SendStopViewer();
	}
}
std::string CViewerManager::SendStopViewer(void){
	ostringstream os1;

	switch(m_nViewerMode)
	{
		case MODE_BROWSER:
			return "";
		case MODE_VIDEOWALL:
//			os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/stop_vw";
			os1 << g_config.m_sWebBase << "/stop_vw";
			break;
		case MODE_FREESTANDING:
//			os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/disconnect_fs?viewer_id=" << m_nId;
			os1 << g_config.m_sWebBase << "/disconnect_fs?viewer_id=" << m_nId;
			break;
		case MODE_QUAD:
		default:
//			os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/disconnect?viewer_id=" << m_nId;
			os1 << g_config.m_sWebBase << "/disconnect?viewer_id=" << m_nId;
			break;
	}
//	std::string stopurl = os1.str();
//	return OpenUrlGet(stopurl, this->GetLogger(), 100, 1000);

	struct http_call_info * pInfo = new http_call_info;
	pInfo->url = os1.str();
	pInfo->postdata = "";
	pInfo->connectTimeout = 100;
	pInfo->readTimeout = 900;
	if (!g_manager.SendMsg(CQuadManager::MSG_TYPE_CALL_URL, pInfo, 0, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta al thread. Non e' possibile fermare il viewer");
		SAFE_DELETE(pInfo);
	}
	return "";
}

std::string CViewerManager::SendStopAlarm(void){
	ostringstream os1;
//	os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/alarm/stop?viewer_id=" << m_nId;
	os1 << g_config.m_sWebBase << "/alarm/stop?viewer_id=" << m_nId;
//	std::string stopurl = os1.str();
//	return OpenUrlGet(stopurl, this->GetLogger(), 100, 900);

	struct http_call_info * pInfo = new http_call_info;
	pInfo->url = os1.str();
	pInfo->postdata = "";
	pInfo->connectTimeout = 100;
	pInfo->readTimeout = 900;
	if (!g_manager.SendMsg(CQuadManager::MSG_TYPE_CALL_URL, pInfo, 0, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta al thread. Non e' possibile fermare il viewer");
		SAFE_DELETE(pInfo);
	}
	return "";
}

std::string CViewerManager::PrintViewerMode(void){
	switch(m_nViewerMode)
	{
		case MODE_BROWSER:
			return std::string("MODE_BROWSER");
			break;
		case MODE_VIDEOWALL:
			return std::string("MODE_VIDEOWALL");
			break;
		case MODE_FREESTANDING:
			return std::string("MODE_FREESTANDING");
			break;
		case MODE_ALARM:
			return std::string("MODE_ALARM");
			break;
		case MODE_QUAD:
			return std::string("MODE_QUAD");
		default:
			return std::string("MODE_UNKNOWN");
			break;
	}
	return std::string("MODE_UNKNOWN");
}

std::string CViewerManager::PrintViewerType(void){
	switch(m_nViewerType)
	{
		case STREAM_MVIEWER2:
			return std::string("mviewer2");
			break;
		case BROWSER_VIEWER:
			return (std::string("Browser ") + m_sBrowserType);
			break;
		case STREAM_XVIEWER:
			return std::string("xviewer");
			break;
		case IEBROWSER_VIEWER:
			return std::string("IEbrowser");
			break;
		case STREAM_FFVIEWER:
			return std::string("ffviewer2");
		case STREAM_XVIEWER2:
			return std::string("xviewer2");
		case STREAM_NONE:
			return std::string("idle");
		case VNC_VIEWER:
			return std::string("vnc");
		default:
			return std::string("UNKNOWN");
			break;
	}
	return std::string("UNKNOWN");
}

BOOL CALLBACK EnumWindowsProc4Topmost( HWND hwnd, LPARAM lParam ) {
	DWORD dwPID;
	DWORD dwPIDtoFind = (DWORD)lParam;

	GetWindowThreadProcessId( hwnd, &dwPID );

	if( dwPID == dwPIDtoFind ) {
		BOOL bVisible = IsWindowVisible(hwnd);
//		if(SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW | (bVisible ? SWP_NOACTIVATE : 0))){
		if(SetWindowPos( hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW | (bVisible ? SWP_NOACTIVATE : 0))){
/*
			if(!RedrawWindow(hwnd, NULL, 0, RDW_FRAME | RDW_INVALIDATE | RDW_ALLCHILDREN ))
			{
				char message[1024];
				sprintf(message, "BringToTop CALLBACK (pid=%d) FAILED: %x", dwPIDtoFind, GetLastError());
				g_logger.LogMessage(ENG_LOG_DEBUG, message);
			}else{
				char message[1024];
				sprintf(message, "BringToTop CALLBACK (pid=%d) ok", dwPIDtoFind);
				g_logger.LogMessage(ENG_LOG_DEBUG, message);
			}
*/
		//always on top
//		SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE);
//		if(SetWindowPos( hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED )){
//		if(SetWindowPos( hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED )){
//		if(SetForegroundWindow( hwnd )){

			char message[1024];
			sprintf(message, "BringToTop CALLBACK (pid=%d) ok", dwPIDtoFind);
			g_logger.LogMessage(ENG_LOG_DEBUG, message);

		}else{
			char message[1024];
			sprintf(message, "BringToTop CALLBACK (pid=%d) FAILED: %x", dwPIDtoFind, GetLastError());
			g_logger.LogMessage(ENG_LOG_DEBUG, message);
			
		}
		// Or just SetFocus( hwnd );
		return FALSE;
	}

	return TRUE;
}

void CViewerManager::BringToTop(int pid){
	Log(ENG_LOG_DEBUG, "CViewerManager.BringToTop (pid=%d) ", pid);

	EnumWindows( EnumWindowsProc4Topmost, ( LPARAM )( pid ) );
}


void CViewerManager::RequestVODService()
{
	if(this->m_vod.service.source.empty())
		return;
	std::string url_to_open = m_vod.service.url;
	std::string postdata = m_vod.service.postdata;
	if ((m_sCodec == CODEC_H264)||(m_sCodec == CODEC_H265)||(m_sCodec == CODEC_MP4)||(m_sCodec == CODEC_MJPEG_RTSP)){
		search_and_replace(postdata, "$RTSP_URL$", m_sRtsp_url);
		search_and_replace(postdata, "$CODEC$", m_sCodec);
		m_vod.origin = m_sRtsp_url;
	}

	long http_response_code = -1;
	std::string sXMLrisposta = OpenUrlPost(url_to_open, postdata, &g_logger, 200, 2000, &http_response_code);
	if (sXMLrisposta.empty()){
		Log(ENG_LOG_ERR, "RequestVODStream [%s] -> Failed [http_response=%d]",url_to_open.c_str(), http_response_code);
		return;
	}

	std::string str = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("rtsp_url"));
	m_vod.dest = str;
	if((!m_vod.service.dest_ip.empty())&&(!m_vod.service.dest_ip_nat.empty())){
		search_and_replace(m_vod.dest, m_vod.service.dest_ip, m_vod.service.dest_ip_nat);
		Log(ENG_LOG_INFO, "RequestVODStream [%s][%s] -> [rtsp_url=%s][http_response=%d][NATTED rtsp_url=%s]", url_to_open.c_str(), postdata.c_str(), str.c_str(), http_response_code, m_vod.dest.c_str());
	}else{
		Log(ENG_LOG_INFO, "RequestVODStream [%s][%s] -> [rtsp_url=%s][http_response=%d]", url_to_open.c_str(), postdata.c_str(), m_vod.dest.c_str(), http_response_code);
	}
	m_vod.service.postdata = postdata;


	Log(ENG_LOG_DEBUG_PARANOIC, "Ricevuto XML\n%s\n", sXMLrisposta.c_str());
	return;
}

int CViewerManager::GetHeight(void){
	if (m_nZoomFactor == 1){
		return m_h;   
	}
	return m_h*m_nZoomFactor; 
}

int CViewerManager::GetWidth(void){
	if (m_nZoomFactor == 1){
		return m_w;   
	}
	return m_w*m_nZoomFactor; 
}

int CViewerManager::GetTop(void){
	if (m_nZoomFactor == 1){
		return ((m_nPosY*m_h)+g_config.m_nOffsetY);   
	}
	return ((m_nZoomPosY*m_h)+g_config.m_nOffsetY); 
}

int CViewerManager::GetLeft(void){
	if (m_nZoomFactor == 1){
		return ((m_nPosX*m_w)+g_config.m_nOffsetX);   
	}
	return ((m_nZoomPosX*m_w)+g_config.m_nOffsetX); 
}
