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
#include <sys/timeb.h>
#else
#include <unistd.h>
#include <sys/time.h>
#endif


#include <signal.h>
#include <time.h>
#include <sys/types.h>

#include <sstream>
#include <iostream>
#include <list>
#include <iterator>

#include <tlab_config.h>
#include <cenpidprocess.h>

#include "UnitinfoNotifier.h"

#include "QuadConfig.h"
extern CQuadConfig g_config;
#include "stringutil.h"
#include "quad_manager_utils.h"

#include "CQuadManager.h"
extern CQuadManager g_manager;

#include "PBCmdLineLib.h"


using namespace std;

//#define CURL_STATICLIB


extern "C" {
#include "curl/curl.h"
#include "curl/easy.h"
}

//#include "json/xml2json.hpp" //NON FUNZIONA!!!

#define CFG_ID				0
#define CFG_STATUS			1
#define CFG_TYPE			2
#define CFG_SERVICE_NAME	3
#define CFG_URL				4
#define CFG_POSTDATA		5
#define CFG_OUTPUT_ADDR		6	
#define CFG_OUTPUT_PORT		7
#define CFG_STATIC			8
#define CFG_OUTPUT_TYPE		9
#define CFG_LOOP_SECS		10
#define CFG_IMAGE_URL		11



CUnitinfoNotifier::CUnitinfoNotifier(CEngLog *pLogger, int id)
{
	this->SetLogger(pLogger);
	m_timeStart =0;

	std::string inst = "";
	if(g_config.m_nInstance > 0)
		inst =  CStringUtil::to_string(g_config.m_nInstance) + string("_");
	m_nId = id;
	m_iStatus = FREE_NOTIFIER;
	m_iNotifierType = POST_NOTIFIER;
	m_iOutputType = XML_OUTPUT;
	m_iNotifyLoopSeconds = DEFAULT_NOTIFY_LOOP;
	m_bStatic = false;
	m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("unitinfo_notifier_") + inst + CStringUtil::to_string(id) + string(".status");

	m_bImageUploader=false;

	if (!LoadStatus()){
		Log(ENG_LOG_WARNING, "Impossibile caricare lo stato per il UnitinfoNotifier %d, sovrascrivo", id);
		if (!SaveStatus()){
			Log(ENG_LOG_WARNING, "Impossibile salvare lo stato per il UnitinfoNotifier %d", id);
		}
	}

	if (!Init()){
		Log(ENG_LOG_WARNING, "Impossibile avviare il thread per gestire lo UnitinfoNotifier %d", m_nId);
	}

}

CUnitinfoNotifier::~CUnitinfoNotifier(void)
{
	Log(ENG_LOG_DEBUG, "Fermo il thread per gestire lo UnitinfoNotifier %d", m_nId);
	Destroy(true);
}

void CUnitinfoNotifier::Heartbeat(int httpStatusCode){
	switch(httpStatusCode){
		case HTTPSTATUS_OK:
		case HTTPSTATUS_CREATED:
		case HTTPSTATUS_ACCEPTED:
		case HTTPSTATUS_FOUND:
		{
			if(IsActive()){
				m_timeLastHeartbeat = time(NULL);
			}else if(IsSleeping()){
				m_timeLastHeartbeat = time(NULL);
				Log(ENG_LOG_INFO, "UnitinfoNotifier %d: si passa in active mode a seguito di heartbeat da parte del server", m_nId);
				m_iStatus = ACTIVE_NOTIFIER;
			}
			break;
		}
		case HTTPSTATUS_METHOD_NOT_ALLOWED:
		case HTTPSTATUS_NOT_ACCEPTABLE:
		case HTTPSTATUS_PRECONDITION_FAILED:
		case HTTPSTATUS_EXPECTATION_FAILED:
		case HTTPSTATUS_UNPROCESSABLE_ENTITY:
		case HTTPSTATUS_LOCKED:
		case HTTPSTATUS_FAILED_DEPENDENCY:
		case HTTPSTATUS_PRECONDITION_REQUIRED:
		{
			if(IsSleeping()){
				m_timeLastHeartbeat = time(NULL);
			}
			break;
		}
		case HTTPSTATUS_NOT_FOUND:
		default:
		{
			break;
		}
	}
}

void CUnitinfoNotifier::ParseMsg(unsigned int type, void* param1, int param2)
{
	time_t now = time(NULL);
	switch (type) 
	{
		case MSG_TYPE_START_UNITINFO_NOTIFIER: {
			Log(ENG_LOG_DEBUG_PARANOIC + 2, "Ricevuto un messaggio di tipo MSG_TYPE_START_UNITINFO_NOTIFIER [%d]", m_nId);
			
			m_timeLastHeartbeat = now;
			m_timeLastNotify = now - 2;


			if ((m_bImageUploader)&&(param1 != NULL)) {
				std::string* pCommandLine = (std::string*)param1;

				if (!m_PidImageUploader.Init(pCommandLine->c_str())){
					Log(ENG_LOG_WARNING, "CUnitinfoNotifier (pid=%d): problema nell'istanza della riga di comando del FileUploader %d", m_PidImageUploader.GetPid(),  m_nId);
					break;
				}
				if (!m_PidImageUploader.Start()){
					Log(ENG_LOG_WARNING, "CUnitinfoNotifier (pid=%d): problema nell'avvio di processo FileUploader %d", m_PidImageUploader.GetPid(),  m_nId);
				}else{
					Log(ENG_LOG_DEBUG, "CUnitinfoNotifier (pid=%d): avviato FileUploader %d", m_PidImageUploader.GetPid(),  m_nId);
				}
				
				SAFE_DELETE(pCommandLine);
			}
			
			break;
		}
		
		case MSG_TYPE_RESPAWN_UNITINFO_NOTIFIER: {
			Log(ENG_LOG_DEBUG_PARANOIC + 2, "Ricevuto un messaggio di tipo MSG_TYPE_RESPAWN_UNITINFO_NOTIFIER [%d]", m_nId);
			if( IsStatic() ){
				if((now - m_timeLastNotify) > DEFAULT_NOTIFY_LOOP ){
					//invio dell'unitinfo al server
					Log(ENG_LOG_DEBUG, "UnitinfoNotifier %d: Invio unitinfo ad %s", m_nId, m_sServiceName.c_str());
					SendNotify();
				}
			}else{
/*
				if(IsActive()){
					if((now - m_timeLastHeartbeat) > MAX_HBT_NOTIFY_DELAY ){
						Log(ENG_LOG_WARNING, "UnitinfoNotifier %d: si passa in sleeping mode per mancanza di heartbeat da parte del server", m_nId);
						m_iStatus = SLEEP_NOTIFIER;
					}
					else if((now - m_timeLastNotify) > DEFAULT_NOTIFY_LOOP ){
						//invio dell'unitinfo al server
						Log(ENG_LOG_DEBUG, "UnitinfoNotifier %d: Invio unitinfo ad %s", m_nId, m_sServiceName.c_str());
						SendNotify();
					}
				}
				else if( IsSleeping() ){
					if((now - m_timeLastHeartbeat) > MAX_SLEEP_HBT_NOTIFY_DELAY ){
						Log(ENG_LOG_WARNING, "UnitinfoNotifier %d: si ferma il notifier per mancanza di risposta da parte del server", m_nId);
						SendStopUnitinfoNotifier();
					}
					else if((now - m_timeLastNotify) > NOTIFY_SLEEP_LOOP ){
						//invio dell'unitinfo al server
						Log(ENG_LOG_DEBUG, "UnitinfoNotifier %d: Invio unitinfo ad %s", m_nId, m_sServiceName.c_str());
						SendNotify();
					}
				}
*/

				if((now - m_timeLastHeartbeat) > MAX_HBT_NOTIFY_DELAY ){
					Log(ENG_LOG_WARNING, "UnitinfoNotifier %d: si ferma il notifier per mancanza di heartbeat da parte del server", m_nId);
					SendStopUnitinfoNotifier();
				}
				else if((now - m_timeLastNotify) > DEFAULT_NOTIFY_LOOP ){
					//invio dell'unitinfo al server
					Log(ENG_LOG_DEBUG, "UnitinfoNotifier %d: Invio unitinfo ad %s", m_nId, m_sServiceName.c_str());
					SendNotify();
				}
			}

			if(m_bImageUploader){
				int oldpid = m_PidImageUploader.GetPid();
				int ret = m_PidImageUploader.Respawn();
				if (ret == IS_ALIVE){
				}else if (ret == IS_RESTART){
					Log(ENG_LOG_ERR, "UnitinfoNotifier: Riavviato FileUploader [%d](pid=%d) perche' il processo [old pid=%d] e' morto", m_nId, m_PidImageUploader.GetPid(), oldpid);							
				}else if (ret == IS_DOWN){
					Log(ENG_LOG_ERR, "UnitinfoNotifier (pid=%d): Necessario riavvio del FileUploader [%d]: non funzionante", m_PidImageUploader.GetPid(), m_nId);							
					if (KillUnitinfoNotifier()){
						StartUnitinfoNotifier();
					}
				}
			}
			break;
		}
		case MSG_TYPE_KILL_UNITINFO_NOTIFIER: {
			Log(ENG_LOG_DEBUG_PARANOIC + 2, "Ricevuto un messaggio di tipo MSG_TYPE_KILL_UNITINFO_NOTIFIER %d", m_nId);
			m_timeLastHeartbeat = 0;
			m_timeLastNotify = 0;

			if(m_bImageUploader){
				bool ret = m_PidImageUploader.Stop();
			}
			break;
		}
		default:
			break;
	}
}



void CUnitinfoNotifier::PurgeMsg(unsigned int type, void* param1, int param2)
{
	switch (type) {
		case MSG_TYPE_START_UNITINFO_NOTIFIER:{
			if(param1){
				std::string* pCommandLine = (std::string*)param1;
				SAFE_DELETE(pCommandLine);
			}
			break;
		}
		case MSG_TYPE_RESPAWN_UNITINFO_NOTIFIER: {
			
			break;
		}
		case MSG_TYPE_KILL_UNITINFO_NOTIFIER: {
			
			break;
		}

	}
}

bool CUnitinfoNotifier::StartUnitinfoNotifier(int iNotifierType, bool bStatic, int iNotifyLoopSeconds, 
								 std::string sServiceName, int iOutputType,
								 std::string sOutputAddr, int nOutputPort,
								 std::string sUrl, std::string sPostdata,
								 std::string sImageUploaderUrl){
	m_iStatus = ACTIVE_NOTIFIER;
	m_iNotifierType = iNotifierType;
	m_bStatic = bStatic;
	m_iNotifyLoopSeconds = iNotifyLoopSeconds;
	m_sServiceName = sServiceName;
	m_iOutputType = iOutputType; //si lascia XML, ma forse no
	m_sOutputAddr = sOutputAddr;
	m_nOutputPort = nOutputPort;
	m_sUrl = sUrl;
	m_sPostdata = sPostdata;
	m_sImageUploaderUrl = sImageUploaderUrl;
	m_bImageUploader=(!m_sImageUploaderUrl.empty());

	return StartUnitinfoNotifier();
}
bool CUnitinfoNotifier::StartUnitinfoNotifier(){
	if (!SaveStatus()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}
	
	if (IsFree()){		
		KillUnitinfoNotifier();
		Log(ENG_LOG_DEBUG, "Questo UnitinfoNotifier [%d] e' spento, non avvio", m_nId);
		return true;  
	}

	std::string * pCommandLine = NULL;
	pCommandLine = new std::string();
	if (pCommandLine==NULL){
		Log(ENG_LOG_WARNING, "Problema nel generare la riga di comando. Non e' possibile attivare l' ImageUploader");
		return false;
	}
	if(!m_sImageUploaderUrl.empty()){
		*pCommandLine = PrepareImageUploaderCmdLine();
		Log(ENG_LOG_INFO, "command line ImageUploader %d: %s", m_nId,  pCommandLine->c_str());   
	}

	
	if (!SendMsg(MSG_TYPE_START_UNITINFO_NOTIFIER, pCommandLine, 0, true)){	
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di avvio dello UnitinfoNotifier al thread. Non e' possibile attivare lo UnitinfoNotifier");
		return false;
	}
	m_timeStart = time(NULL);
	
	return true;
}

bool CUnitinfoNotifier::RespawnUnitinfoNotifier(){
	Log(ENG_LOG_DEBUG_PARANOIC, "RespawnUnitinfoNotifier(%d)", m_nId);
	
	if (!SendMsg(MSG_TYPE_RESPAWN_UNITINFO_NOTIFIER)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di respawn al UnitinfoNotifier.");
		return false;
	}

	
	return true;
}	





bool CUnitinfoNotifier::KillUnitinfoNotifier(void){
	if (!SendMsg(MSG_TYPE_KILL_UNITINFO_NOTIFIER, 0, 0, false, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di kill del UnitinfoNotifier.");
		return false;
	}
	return true;

}
bool CUnitinfoNotifier::LoadStatus(){

	struct stat filestatus;
	if (stat(m_sFileStatus.c_str(), &filestatus) != 0 ) {
		Log(ENG_LOG_WARNING, "Impossibile trovare il file di stato %s",
			m_sFileStatus.c_str());
		return false;
	}

	CTlabConfig config;
	tlab_config_key_t keys[] = {		
		{ CFG_ID,			"id", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_STATUS,		"status", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_TYPE,			"type", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_SERVICE_NAME,		"service_name", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_URL,	"url", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_POSTDATA,	"postdata", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_OUTPUT_ADDR,   "output_addr", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_OUTPUT_PORT,   "output_port", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_STATIC,   "static", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_OUTPUT_TYPE,   "output_type", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_LOOP_SECS,   "loop_seconds", "GENERAL", T_int, "30", DEFAULT_ACCEPTED},
		{ CFG_IMAGE_URL,	"imageUrl", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
	};
	int num_config_keys = sizeof(keys) / sizeof(tlab_config_key_t);
	
	if ( !config.Init(keys, num_config_keys, m_sFileStatus.c_str()) ) {
		char message[1024];
		CTlabConfig::GetLastError(message, 1024);
		Log(ENG_LOG_WARNING,  "Impossibile inizializzare il config con il file '%s' (%s)",
			m_sFileStatus.c_str(), message);
		return false;
	}

	m_iStatus = config.GetInt(CFG_STATUS);
	m_iNotifierType = config.GetInt(CFG_TYPE);
	m_bStatic = (config.GetInt(CFG_STATIC) == 1);
	m_sServiceName = config.GetString(CFG_SERVICE_NAME);	
	m_sUrl = config.GetString(CFG_URL);	
	m_sPostdata = config.GetString(CFG_POSTDATA);	
	m_sOutputAddr = config.GetString(CFG_OUTPUT_ADDR);
	m_nOutputPort = config.GetInt(CFG_OUTPUT_PORT);
	m_iOutputType = config.GetInt(CFG_OUTPUT_TYPE); //si lascia XML, ma forse  no
	m_iNotifyLoopSeconds = config.GetInt(CFG_LOOP_SECS);
	m_sImageUploaderUrl = config.GetString(CFG_IMAGE_URL);	
	m_bImageUploader=(!m_sImageUploaderUrl.empty());
	

	Log(ENG_LOG_DEBUG, "Notifier [%d]: ripristinato lo stato dal file %s", m_nId, m_sFileStatus.c_str() );

	//alcuni controlli
	if(m_iStatus != FREE_NOTIFIER){
		if((!m_bStatic)&&(m_sUrl.empty())){
			Log(ENG_LOG_DEBUG, "Notifier [%d]: reset necessario per mancanza di parametri", m_nId );
			m_iStatus = FREE_NOTIFIER;
			m_iNotifierType = POST_NOTIFIER;
			m_bStatic = false;
			m_sOutputAddr = "";
			m_nOutputPort = -1;
			m_iOutputType = XML_OUTPUT;
			m_sUrl = "";
			m_sPostdata = "";
			m_iNotifyLoopSeconds = DEFAULT_NOTIFY_LOOP;
			m_sImageUploaderUrl = "";	
			m_bImageUploader=false;
		}else{
			Log(ENG_LOG_INFO, "Notifier [%d]: [static = %d][method = %s][output = %s][address = %s][service = %s][url = %s][loop seconds = %d][imageUrl = %s]",m_nId, (m_bStatic?1:0), (m_iNotifierType==POST_NOTIFIER?"POST":"PUT"), (m_iOutputType==XML_OUTPUT?"xml":"json"), m_sOutputAddr.c_str(), m_sServiceName.c_str(), m_sUrl.c_str(), m_iNotifyLoopSeconds, m_sImageUploaderUrl.c_str());
		}
	}
	
	return true;	
}


bool CUnitinfoNotifier::SaveStatus(std::string sFileStatus){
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
	fprintf(fp, "status=%d\n", m_iStatus );
	fprintf(fp, "type=%d\n", m_iNotifierType );
	fprintf(fp, "static=%d\n", m_bStatic );
	fprintf(fp, "service_name=%s\n", m_sServiceName.c_str() );
	fprintf(fp, "url=%s\n", m_sUrl.c_str() );
	fprintf(fp, "postdata=%s\n", m_sPostdata.c_str() );
	fprintf(fp, "output_addr=%s\n", m_sOutputAddr.c_str());
	fprintf(fp, "output_port=%d\n", m_nOutputPort );
	fprintf(fp, "output_type=%d\n", m_iOutputType );
	fprintf(fp, "loop_seconds=%d\n", m_iNotifyLoopSeconds );
	fprintf(fp, "imageUrl=%s\n", m_sImageUploaderUrl.c_str() );

	fclose(fp);

	Log(ENG_LOG_DEBUG_PARANOIC, "Salvato lo stato sul file %s",
				sFileStatusPath.c_str());
	return true;
}


std::string CUnitinfoNotifier::SendStopUnitinfoNotifier(void){
	ostringstream os1;
//	os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/notify/stop?id=" << m_nId;
	os1 << g_config.m_sWebBase << "/notify/stop?id=" << m_nId;
//	std::string stopurl = os1.str();
//	return OpenUrlGet(stopurl, this->GetLogger(), 200, 2000);

	struct http_call_info * pInfo = new http_call_info;
	pInfo->url = os1.str();
	pInfo->postdata = "";
	pInfo->connectTimeout = 100;
	pInfo->readTimeout = 900;
	if (!g_manager.SendMsg(CQuadManager::MSG_TYPE_CALL_URL, pInfo, 0, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta al thread. Non e' possibile fermare lo unitinfo notifier");
		SAFE_DELETE(pInfo);
	}
	return "";
}

void CUnitinfoNotifier::StopUnitinfoNotifier()
{
	m_iStatus = FREE_NOTIFIER;
	if (!SaveStatus()){
		Log(ENG_LOG_WARNING, "Problema nel salvare il file di stato");
	}
	
	KillUnitinfoNotifier();
	return;
}

void CUnitinfoNotifier::SendNotify(void){
	if (IsPutNotifier()){
		if(IsXml())
			SendXmlPutNotify();
		else
			SendJsonPutNotify();
	}else {
		if(IsXml())
			SendXmlPostNotify();
		else
			SendJsonPostNotify();
	}
	m_timeLastNotify = time(NULL);
	return;
}

void CUnitinfoNotifier::SendXmlPostNotify(void){
	Log(ENG_LOG_TRACE, "SendXmlPostNotify [%d] --> %s [%s]", m_nId, m_sServiceName.c_str(), m_sUrl.c_str());
	if(m_sUrl.empty()){
		return;
	}

	std::string sUrl;
	sUrl = m_sUrl;
	search_and_replace(sUrl, string("$SERVICE"), m_sServiceName);
	search_and_replace(sUrl, string("$ADDRESS"), m_sOutputAddr);
	std::string sPort = CStringUtil::string_format("%d", m_nOutputPort);
	search_and_replace(sUrl, string("$PORT"), sPort);

	std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n";
	xml += "<unit>\r\n";
	xml += g_config.m_sUnitinfoModule;
	xml += "</unit>\r\n";

	std::list <std::string> headers;
	std::string postdata = m_sPostdata;
	if(postdata.empty()){
//		headers.push_back("Content-Type: text/xml");
		headers.push_back("Content-Type: application/xml");
		postdata = xml;
	}else{
		if(postdata == "$UNITINFO"){
			headers.push_back("Content-Type: application/xml");
			postdata = xml;
		}else{
			headers.push_back("Content-Type: application/x-www-form-urlencoded");
			search_and_replace(postdata, string("$SERVICE"), www_form_urlencode(m_sServiceName));
			search_and_replace(postdata, string("$ADDRESS"), m_sOutputAddr);
			search_and_replace(postdata, string("$PORT"), sPort);
			search_and_replace(postdata, string("$UNITINFO"), www_form_urlencode(xml));
		}
	}
//	Log(ENG_LOG_DEBUG, "Notifier [%d]: sending POST notify to %s", m_nId, sUrl.c_str());
//	Log(ENG_LOG_DEBUG, "Notifier [%d]: post data length %d", m_nId, postdata.size());

//	headers.push_back("Content-Type: application/x-www-form-urlencoded");
//	headers.push_back("Content-Type: text/xml");
//	headers.push_back("Content-Type: text/plain");
	std::string length = CStringUtil::string_format("Content-Length: %d", postdata.length());
	headers.push_back(length);
	headers.push_back("Connection: close");

	long http_response_code = -1;
	std::string sXMLrisposta = OpenUrlPost(sUrl, postdata, &g_logger, 500, 2000, &http_response_code, &headers);
	Log(ENG_LOG_DEBUG, "SendPostNotify [%d][length %d]  %s -->[http %d] %s", m_nId, postdata.length(), sUrl.c_str(), http_response_code, sXMLrisposta.c_str());
	Heartbeat(http_response_code);
	return;
}


void CUnitinfoNotifier::SendXmlPutNotify(void){
	Log(ENG_LOG_TRACE, "SendXmlPutNotify [%d] --> %s [%s]", m_nId, m_sServiceName.c_str(), m_sUrl.c_str());
	if(m_sUrl.empty()){
		return;
	}

	std::string sUrl;
	sUrl = m_sUrl;
	search_and_replace(sUrl, string("$SERVICE"), m_sServiceName);
	search_and_replace(sUrl, string("$ADDRESS"), m_sOutputAddr);
	std::string sPort = CStringUtil::string_format("%d", m_nOutputPort);
	search_and_replace(sUrl, string("$PORT"), sPort);

	std::string xml = "";
	xml += "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n";
	xml += "<unit>\r\n";
	xml += g_config.m_sUnitinfoModule;
	xml += "</unit>\r\n";
//	Log(ENG_LOG_DEBUG_PARANOIC, "Notifier [%d]: sending POST notify to %s", m_nId, sUrl.c_str());
//	Log(ENG_LOG_DEBUG_PARANOIC, "Notifier [%d]: post data %s", m_nId, postdata.c_str());

	std::list <std::string> headers;
	headers.push_back("Content-Type: text/xml");
//	headers.push_back("Content-Type: application/xml");
	headers.push_back("Connection: close");
	long http_response_code = -1;
	std::string sXMLrisposta = OpenUrlPut(sUrl, xml, &g_logger, 500, 2000, &http_response_code, &headers);
	Log(ENG_LOG_DEBUG, "SendXmlPutNotify [%d][length %d]  %s -->[http %d] %s", m_nId, xml.length(), sUrl.c_str(), http_response_code, sXMLrisposta.c_str());
	Heartbeat(http_response_code);
	return;
}

void CUnitinfoNotifier::SendJsonPostNotify(void){
	Log(ENG_LOG_TRACE, "SendJsonPostNotify [%d] --> %s [%s]", m_nId, m_sServiceName.c_str(), m_sUrl.c_str());
	if(m_sUrl.empty()){
		return;
	}

	std::string sUrl;
	sUrl = m_sUrl;
	search_and_replace(sUrl, string("$SERVICE"), m_sServiceName);
	search_and_replace(sUrl, string("$ADDRESS"), m_sOutputAddr);
	std::string sPort = CStringUtil::string_format("%d", m_nOutputPort);
	search_and_replace(sUrl, string("$PORT"), sPort);

	std::string json = g_config.m_sJsoninfoModule;  
//	std::string json = xml2json(xml.c_str());  //NON FUNZIONA!!!

	std::list <std::string> headers;
//	Log(ENG_LOG_DEBUG, "Notifier [%d]: sending POST notify to %s", m_nId, sUrl.c_str());
//	Log(ENG_LOG_DEBUG, "Notifier [%d]: post data length %d", m_nId, postdata.size());

	headers.push_back("Content-Type: application/json");
	std::string length = CStringUtil::string_format("Content-Length: %d", json.length());
	headers.push_back(length);
	headers.push_back("Connection: close");

	long http_response_code = -1;
	std::string sXMLrisposta = OpenUrlPost(sUrl, json, &g_logger, 500, 2000, &http_response_code, &headers);
	Log(ENG_LOG_DEBUG, "SendJsonPostNotify [%d][length %d]  %s -->[http %d] %s", m_nId, json.length(), sUrl.c_str(), http_response_code, sXMLrisposta.c_str());
	Heartbeat(http_response_code);
	return;
}


void CUnitinfoNotifier::SendJsonPutNotify(void){
	Log(ENG_LOG_TRACE, "SendJsonPutNotify [%d] --> %s [%s]", m_nId, m_sServiceName.c_str(), m_sUrl.c_str());
	if(m_sUrl.empty()){
		return;
	}

	std::string sUrl;
	sUrl = m_sUrl;
	search_and_replace(sUrl, string("$SERVICE"), m_sServiceName);
	search_and_replace(sUrl, string("$ADDRESS"), m_sOutputAddr);
	std::string sPort = CStringUtil::string_format("%d", m_nOutputPort);
	search_and_replace(sUrl, string("$PORT"), sPort);

	std::string json = g_config.m_sJsoninfoModule;  
//	std::string json = xml2json(xml.c_str());  //NON FUNZIONA!!!
//	Log(ENG_LOG_DEBUG_PARANOIC, "Notifier [%d]: sending POST notify to %s", m_nId, sUrl.c_str());
//	Log(ENG_LOG_DEBUG_PARANOIC, "Notifier [%d]: post data %s", m_nId, postdata.c_str());

	std::list <std::string> headers;
	headers.push_back("Content-Type: application/json");
	headers.push_back("Connection: close");

	long http_response_code = -1;
	std::string sXMLrisposta = OpenUrlPut(sUrl, json, &g_logger, 500, 2000, &http_response_code, &headers);
	Log(ENG_LOG_DEBUG, "SendJsonPutNotify [%d][length %d]  %s -->[http %d] %s", m_nId, json.length(), sUrl.c_str(), http_response_code, sXMLrisposta.c_str());
	Heartbeat(http_response_code);
	return;
}

std::string CUnitinfoNotifier::PrepareImageUploaderCmdLine(){
	char sParamLog[1024];
	memset(sParamLog, 0x00, sizeof(sParamLog));
	char sParamUrl[1024];
	memset(sParamUrl, 0x00, sizeof(sParamUrl));
	char sParamSourceDir[1024];
	memset(sParamSourceDir, 0x00, sizeof(sParamSourceDir));
	std::string sParamFileFilter;
	char sParam[1024];
	memset(sParam, 0x00, sizeof(sParam));

	std::string sUrl = m_sImageUploaderUrl;
	search_and_replace(sUrl, string("$SERVICE"), m_sServiceName);
	search_and_replace(sUrl, string("$ADDRESS"), m_sOutputAddr);
	std::string sPort = CStringUtil::string_format("%d", m_nOutputPort);
	search_and_replace(sUrl, string("$PORT"), sPort);

	sprintf(sParamLog, " -l %s%sFileUploader.log -z %d", g_config.m_sHomeDir.c_str(), LOG_SUBDIR, g_config.m_nLogLevel);

	bool bHttp=true;
	if ((strncmp(sUrl.c_str(), "http://", 7))&&(strncmp(sUrl.c_str(), "https://", 8))&&(strncmp(sUrl.c_str(), "HTTP://", 7))&&(strncmp(sUrl.c_str(), "HTTPS://", 8))) {
		bHttp = false;
	}
	sprintf(sParamUrl, " %s -url %s", (bHttp?"-http":"-ftp"), sUrl.c_str()); 

	sprintf(sParamSourceDir, " -src %s%s", g_config.m_sHomeDir.c_str(), IMG_SUBDIR);

	sParamFileFilter = std::string(" -file ");
	for(int i=0; i<MAX_NUM_VIEWERS; i++){
		sprintf(sParam, "%s%d.jpg", (i>0?";":""), g_config.m_nStartViewerPort+i);
		sParamFileFilter += std::string(sParam);
	}

	std::string sCommandLine, sParams;
	sCommandLine = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_FILE_UPLOADER);

	sParams+= sParamFileFilter;
	sParams+= string(sParamLog);
	sParams+= string(sParamUrl);	  
	sParams+= string(sParamSourceDir);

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

