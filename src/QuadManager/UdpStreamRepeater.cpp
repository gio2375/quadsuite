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

#include "UdpStreamRepeater.h"

#include "QuadConfig.h"
extern CQuadConfig g_config;
#include "stringutil.h"
#include "quad_manager_utils.h"

using namespace std;


#define CFG_ID					0
#define CFG_TYPE				1
#define CFG_URL					3
#define CFG_VIDEOADDR			4	
#define CFG_VIDEOPORT			5
#define CFG_INPUT_HEARTBEAT		6
#define CFG_HEARTBEAT_MSG		7
#define CFG_OUTPUT_VIDEOADDR	8	
#define CFG_OUTPUT_VIDEOPORT	9
#define CFG_STATIC				10
#define CFG_DIRECT				11



CUdpStreamRepeater::CUdpStreamRepeater(CEngLog *pLogger, int id)
{
	this->SetLogger(pLogger);
	m_timeStart =0;

	std::string inst = "";
	if(g_config.m_nInstance > 0)
		inst =  CStringUtil::to_string(g_config.m_nInstance) + string("_");
	m_nId = id;
	m_iRepeatType = NONE_REPEAT;
	m_bStatic = false;
	m_bDirect = false;
	m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("repeater_") + inst + CStringUtil::to_string(id) + string(".status");

	if (!LoadStatus()){
		Log(ENG_LOG_WARNING, "Impossibile caricare lo stato per il repeater %d, sovrascrivo", id);
		if (!SaveStatus()){
			Log(ENG_LOG_WARNING, "Impossibile salvare lo stato per il repeater %d", id);
		}
	}

	if (!Init()){
		Log(ENG_LOG_WARNING, "Impossibile avviare il thread per gestire lo StreamRepeater %d", m_nId);
	}
}

CUdpStreamRepeater::~CUdpStreamRepeater(void)
{
	Log(ENG_LOG_DEBUG, "Fermo il thread per gestire lo StreamRepeater %d", m_nId);
	Destroy(true);
}

void CUdpStreamRepeater::ParseMsg(unsigned int type, void* param1, int param2)
{
	time_t now = time(NULL);
	switch (type) 
	{
		case MSG_TYPE_START_REPEATER: {
			Log(ENG_LOG_DEBUG_PARANOIC + 2, "Ricevuto un messaggio di tipo MSG_TYPE_START_REPEATER [%d]", m_nId);
			
			m_nCountMalfunctions = 0;
			m_timeLastHeartbeat = now;
			m_timeLastInputHeartbeat = now - 2;
			
			if (param1 == NULL) {
				Log(ENG_LOG_WARNING, "Ricevuto un messaggio di tipo START senza parametro [%d]", m_nId);
				break;
			}
			
			std::string* pCommandLine = (std::string*)param1;

			if(m_bDirect){
				Log(ENG_LOG_INFO, "Avviato StreamRepeater [%d]: connessione diretta", m_nId);
			}else{
				if (!m_PidStreamRepeater.Init(pCommandLine->c_str(), false, true)){
					Log(ENG_LOG_WARNING, "Thread: problema nell'istanza della riga di comando dello StreamRepeater %d", m_nId);
					break;
				}
				if (!m_PidStreamRepeater.Stop()){
					
				}
				if (!m_PidStreamRepeater.Start()){
					Log(ENG_LOG_WARNING, "Thread: problema nell'avvio di processo StreamRepeater %d", m_nId);
				}
				Log(ENG_LOG_DEBUG_PARANOIC, "Avviato processo StreamRepeater [%d][hbt: %s][hbt url: %s]: %s", m_nId, m_sHbtMsg.c_str(), m_sHbtUrl.c_str(), pCommandLine->c_str());
			}
			SAFE_DELETE(pCommandLine);
			break;
		}
		
		case MSG_TYPE_RESPAWN_REPEATER: {
			Log(ENG_LOG_DEBUG_PARANOIC + 2, "Ricevuto un messaggio di tipo MSG_TYPE_RESPAWN_REPEATER [%d]", m_nId);
			
			if(( !m_bStatic )&&( !m_sHbtMsg.empty() )&&(m_timeLastHeartbeat > 0)&&((now - m_timeLastHeartbeat) > MAX_HBT_REPEAT_DELAY )){
				Log(ENG_LOG_WARNING, "StreamRepeater %d: comando di stop per mancanza di heartbeat da parte dei client", m_nId);
				SendStopStreamRepeater();
			}
			if(( !m_sHbtUrl.empty() )&&(m_timeLastInputHeartbeat > 0)&&((now - m_timeLastInputHeartbeat) > INPUT_HBT_LOOP )){
				//invio dell'hearbeat alla sorgente
				Log(ENG_LOG_DEBUG, "StreamRepeater (pid=%d: Invio heartbeat del repeater [%d] ad %s", GetPid(), m_nId, m_sHbtUrl.c_str());
				if( SendHeartbeat() == "active"){
					now = time(NULL);
					m_timeLastInputHeartbeat = now;
					Log(ENG_LOG_DEBUG, "StreamRepeater (id=%d) Invio heartbeat ok", m_nId);
				}else if((now - m_timeLastInputHeartbeat) > MAX_INPUT_HBT_DELAY ){
					Log(ENG_LOG_WARNING, "StreamRepeater %d: comando di stop per mancanza di heartbeat verso l'ingresso", m_nId);
					SendStopStreamRepeater();
					break;
				}
			}

			if(m_bDirect){
				//salto il Respawn
				break;
			}


			int ret = m_PidStreamRepeater.Respawn(); 
			if (ret == IS_ALIVE){
				Log(ENG_LOG_DEBUG_PARANOIC, "processo StreamRepeater attivo: [id=%d] [pid=%d]", m_nId, this->GetPid());

			}else if (ret == IS_RESTART){
				char cmdLine[8192];
				memset(cmdLine, 0x00, sizeof(cmdLine));
				m_PidStreamRepeater.GetCommandLine(cmdLine);
				Log(ENG_LOG_DEBUG, "processo StreamRepeater [%d] riavviato: %s", m_nId, cmdLine);				
				m_nCountMalfunctions = 0;
			}else{
				Log(ENG_LOG_DEBUG_PARANOIC, "processo StreamRepeater non attivo %d", m_nId);
			}
			break;
		}
		case MSG_TYPE_KILL_REPEATER: {
			Log(ENG_LOG_DEBUG_PARANOIC + 2, "Ricevuto un messaggio di tipo MSG_TYPE_KILL_REPEATER %d", m_nId);
			
			if(!m_bDirect){
				bool ret = m_PidStreamRepeater.Stop(); 
			}

			
			m_nCountMalfunctions = 0;
			m_timeLastHeartbeat = 0;
			m_timeLastInputHeartbeat = 0;
			break;
		}
		default:
			break;
	}
}



void CUdpStreamRepeater::PurgeMsg(unsigned int type, void* param1, int param2)
{
	switch (type) {
		case MSG_TYPE_START_REPEATER:{
			
			std::string* pCommandLine = (std::string*)param1;
			SAFE_DELETE(pCommandLine);
			break;
		}
		case MSG_TYPE_RESPAWN_REPEATER: {
			
			break;
		}
		case MSG_TYPE_KILL_REPEATER: {
			
			break;
		}

	}
}

bool CUdpStreamRepeater::StartStreamRepeater(int iRepeatType, bool bStatic, bool bDirect, std::string sUrl, 
								 std::string sVideoAddr, int nVideoPort,
								 std::string sOutputVideoAddr, int nOutputVideoPort,
								 std::string sHbtUrl, std::string sHbtMsg){
	m_iRepeatType = iRepeatType;
	m_bStatic = bStatic;
	m_bDirect = bDirect;
	m_sUrl = sUrl;
	m_sVideoAddr = sVideoAddr;
	m_nVideoPort = nVideoPort;
	m_sOutputVideoAddr = sOutputVideoAddr;
	m_nOutputVideoPort = nOutputVideoPort;
	m_sHbtUrl = sHbtUrl;
	m_sHbtMsg = sHbtMsg;

	return StartStreamRepeater();
}
bool CUdpStreamRepeater::StartStreamRepeater(){
	if (!SaveStatus()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}
	
	if (IsFree()){		
		KillStreamRepeater();
		Log(ENG_LOG_DEBUG, "Questo repeater [%d] e' spento, non avvio", m_nId);
		return true;  
	}

	std::string * pCommandLine = NULL;
	pCommandLine = new std::string();
	if (pCommandLine==NULL){
		Log(ENG_LOG_WARNING, "Problema nel generare la riga di comando. Non e' possibile attivare lo StreamRepeater");
		return false;
	}

	if(m_bDirect)
		*pCommandLine = std::string("solo heartbeat");
	else
		*pCommandLine = PrepareStreamRepeaterCmdLine();

	if(strlen(pCommandLine->c_str()) <= 0){
		Log(ENG_LOG_WARNING, "Nessuna riga di comando generata. Non e' possibile attivare lo StreamRepeater");
		return false;
	}

	Log(ENG_LOG_INFO, "command line StreamRepeater: %s",  pCommandLine->c_str());    

	
	if (!SendMsg(MSG_TYPE_START_REPEATER, pCommandLine)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di avvio dello StreamRepeater al thread. Non e' possibile attivare lo StreamRepeater");
		SAFE_DELETE(pCommandLine);
		return false;
	}
	m_timeStart = time(NULL);
	
	return true;
}

std::string CUdpStreamRepeater::PrepareStreamRepeaterCmdLine(){
	char sParamOutput[1024];
	std::string sCommandLine="";
	sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(FFMPEG_SUBDIR) + string(EXE_FFMPEG);
	if(m_iRepeatType == UDP2UDP_REPEAT)
//		sprintf(sParamOutput, "-v 0 -rtbufsize 1500M -timeout 5000000 -i udp://%s:%d -c:v copy -f mpegts udp://%s:%d", m_sVideoAddr.c_str(), m_nVideoPort, m_sOutputVideoAddr.c_str(), m_nOutputVideoPort); 
//		sprintf(sParamOutput, "-v 0 -i udp://%s:%d -q:v 3 -q:a 3 -f mpegts udp://%s:%d", m_sVideoAddr.c_str(), m_nVideoPort, m_sOutputVideoAddr.c_str(), m_nOutputVideoPort); 
//		sprintf(sParamOutput, "-v 0 -buffer_size 1500M -i udp://%s:%d -c:v copy -c:a copy -q:v 1 -q:a 1 -f mpegts udp://%s:%d", m_sVideoAddr.c_str(), m_nVideoPort, m_sOutputVideoAddr.c_str(), m_nOutputVideoPort); 
//		sprintf(sParamOutput, "-v 0 -fflags +genpts+igndts -avoid_negative_ts 1 -i udp://%s:%d -c:v copy -c:a copy -f mpegts udp://%s:%d", m_sVideoAddr.c_str(), m_nVideoPort, m_sOutputVideoAddr.c_str(), m_nOutputVideoPort); 
		sprintf(sParamOutput, "-v 0 -fflags +genpts+igndts -avoid_negative_ts 1 -i udp://%s:%d -c:v copy -c:a copy -f mpegts udp://%s:%d?pkt_size=1316", m_sVideoAddr.c_str(), m_nVideoPort, m_sOutputVideoAddr.c_str(), m_nOutputVideoPort); 
	else if(m_iRepeatType == GENERIC2UDP_REPEAT)
		sprintf(sParamOutput, "-v 0 -rtbufsize 1500M -i %s -c:v copy -f mpegts udp://%s:%d?pkt_size=1316", m_sUrl.c_str(), m_sOutputVideoAddr.c_str(), m_nOutputVideoPort); 
	else if(m_iRepeatType == RTSP2UDP_REPEAT)
		sprintf(sParamOutput, "-v 0 -rtbufsize 1500M -buffer_size 1500M -reorder_queue_size 25 -stimeout 5000000 -i %s -c:v copy -c:a copy -f mpegts udp://%s:%d?pkt_size=1316", m_sUrl.c_str(), m_sOutputVideoAddr.c_str(), m_nOutputVideoPort); 
	else if(m_iRepeatType == SRT2UDP_REPEAT){
		sprintf(sParamOutput, "\"%s\" \"udp://%s:%d?ttl=16&adapter=%s\"", m_sUrl.c_str(), m_sOutputVideoAddr.c_str(), m_nOutputVideoPort, m_sOutputVideoAddr.c_str()); 
		sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(SRT_SUBDIR) + string(EXE_SRT_REPEATER);
	}else
		return string("");

	sCommandLine+= string(" ");	
	sCommandLine+= string(sParamOutput);
	Log(ENG_LOG_INFO, "command line StreamRepeater %d: %s", m_nId, sCommandLine.c_str());


	return sCommandLine;
}





bool CUdpStreamRepeater::RespawnStreamRepeater(){
	Log(ENG_LOG_DEBUG_PARANOIC, "RespawnStreamRepeater(%d)", m_nId);
	
	if (!SendMsg(MSG_TYPE_RESPAWN_REPEATER)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di respawn al repeater.");
		return false;
	}

	
	return true;
}	





bool CUdpStreamRepeater::KillStreamRepeater(void){
	if (!SendMsg(MSG_TYPE_KILL_REPEATER, 0, 0, false, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di kill del repeater.");
		return false;
	}
	return true;

}
bool CUdpStreamRepeater::LoadStatus(){

	struct stat filestatus;
	if (stat(m_sFileStatus.c_str(), &filestatus) != 0 ) {
		Log(ENG_LOG_WARNING, "Impossibile trovare il file di stato %s",
			m_sFileStatus.c_str());
		return false;
	}

	CTlabConfig config;
	tlab_config_key_t keys[] = {		
		{ CFG_ID,			"id", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_TYPE,			"type", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_URL,		"url", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_VIDEOADDR,   "videoaddr", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_VIDEOPORT,   "videoport", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_INPUT_HEARTBEAT,	"input_heartbeat", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_HEARTBEAT_MSG,	"heartbeat_msg", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_OUTPUT_VIDEOADDR,   "output_videoaddr", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_OUTPUT_VIDEOPORT,   "output_videoport", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_STATIC,   "static", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_DIRECT,   "direct", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
	};
	int num_config_keys = sizeof(keys) / sizeof(tlab_config_key_t);
	
	if ( !config.Init(keys, num_config_keys, m_sFileStatus.c_str()) ) {
		char message[1024];
		CTlabConfig::GetLastError(message, 1024);
		Log(ENG_LOG_WARNING,  "Impossibile inizializzare il config con il file '%s' (%s)",
			m_sFileStatus.c_str(), message);
		return false;
	}

	
	m_iRepeatType = config.GetInt(CFG_TYPE);
	m_bStatic = (config.GetInt(CFG_STATIC) == 1);
	m_bDirect = (config.GetInt(CFG_DIRECT) == 1);
	m_sUrl = config.GetString(CFG_URL);
	m_sVideoAddr = config.GetString(CFG_VIDEOADDR);
	m_nVideoPort = config.GetInt(CFG_VIDEOPORT);
	m_sHbtUrl = config.GetString(CFG_INPUT_HEARTBEAT);	
	m_sHbtMsg = config.GetString(CFG_HEARTBEAT_MSG);	
	m_sOutputVideoAddr = config.GetString(CFG_OUTPUT_VIDEOADDR);
	m_nOutputVideoPort = config.GetInt(CFG_OUTPUT_VIDEOPORT);
	

	Log(ENG_LOG_DEBUG, "Repeater [%d]: ripristinato lo stato dal file %s", m_nId, m_sFileStatus.c_str() );

	//alcuni controlli
	if(m_iRepeatType != NONE_REPEAT){
		if((!m_bStatic)&&(m_sHbtUrl.empty() || m_sHbtMsg.empty())){
			Log(ENG_LOG_DEBUG, "Repeater [%d]: reset necessario per mancanza di parametri heartbeat", m_nId );
			m_iRepeatType = NONE_REPEAT;
			m_bStatic = false;
			m_bDirect = false;
			m_sUrl = "";
			m_sVideoAddr = "";
			m_nVideoPort = -1;
			m_sOutputVideoAddr = "";
			m_nOutputVideoPort = -1;
			m_sHbtUrl = "";
			m_sHbtMsg = "";
		}
	}
	
	return true;	
}


bool CUdpStreamRepeater::SaveStatus(std::string sFileStatus){
	std::string sFileStatusPath;
	if(sFileStatus.empty())
		sFileStatusPath = m_sFileStatus;
	else
		sFileStatusPath = sFileStatus;
	FILE* fp = fopen(sFileStatusPath.c_str(), "w");
	if (fp == NULL) {
		Log(ENG_LOG_WARNING, "Impossibile aprire il file %s",
				sFileStatusPath.c_str());
		return false;
	}
	
	fprintf(fp, "id=%d\n", m_nId );
	fprintf(fp, "type=%d\n", m_iRepeatType );
	fprintf(fp, "static=%d\n", m_bStatic );
	fprintf(fp, "direct=%d\n", m_bDirect );
	fprintf(fp, "url=%s\n", m_sUrl.c_str() );
	fprintf(fp, "videoaddr=%s\n", m_sVideoAddr.c_str());
	fprintf(fp, "videoport=%d\n", m_nVideoPort );
	fprintf(fp, "input_heartbeat=%s\n", m_sHbtUrl.c_str() );
	fprintf(fp, "heartbeat_msg=%s\n", m_sHbtMsg.c_str() );
	fprintf(fp, "output_videoaddr=%s\n", m_sOutputVideoAddr.c_str());
	fprintf(fp, "output_videoport=%d\n", m_nOutputVideoPort );

	fclose(fp);

	Log(ENG_LOG_DEBUG_PARANOIC, "Salvato lo stato sul file %s",
				sFileStatusPath.c_str());
	return true;
}


std::string CUdpStreamRepeater::SendStopStreamRepeater(void){
	ostringstream os1;
//	os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/repeater/stop?id=" << m_nId;
	os1 << g_config.m_sWebBase << "/repeater/stop?id=" << m_nId;
	std::string stopurl = os1.str();
	return OpenUrlGet(stopurl, this->GetLogger(), 200, 2000);
}


std::string CUdpStreamRepeater::SendHeartbeat(void){
	Log(ENG_LOG_DEBUG, "SendHeartbeat --> %s", m_sHbtUrl.c_str());
	if(m_sHbtUrl.empty()){
		return "";
	}
	
	std::string sXMLrisposta = OpenUrlGet(m_sHbtUrl, this->GetLogger(), 200, 2000);
	if (sXMLrisposta.empty()){
		return "inactive";
	}

	std::string  status = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("status"));
	if(status.empty())
		return "inactive";
	return status;
}

void CUdpStreamRepeater::StopStreamRepeater()
{
	m_iRepeatType = NONE_REPEAT;
	m_sUrl = "";
	m_sVideoAddr = "";
	m_nVideoPort = -1;
	m_sHbtUrl = "";	
	m_sHbtMsg = "";	
	m_sOutputVideoAddr = "";
	m_nOutputVideoPort = -1;
	m_bStatic = false;
	m_bDirect = false;

	if (!SaveStatus()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}
	
	KillStreamRepeater();
	return;
}