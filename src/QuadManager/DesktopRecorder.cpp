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
#include "DesktopRecorder.h"

#include "QuadConfig.h"
extern CQuadConfig g_config;
#include "stringutil.h"
#include "quad_manager_utils.h"
#include "Mp4ProxyUtils.h"

extern bool g_want_stop;
using namespace std;

void TimetToFileTime( time_t t, LPFILETIME pft )
{
    LONGLONG ll = Int32x32To64(t, 10000000) + 116444736000000000;
    pft->dwLowDateTime = (DWORD) ll;
    pft->dwHighDateTime = ll >>32;
}
	
CDesktopRecorder::CDesktopRecorder(CEngLog *pLogger)
{
	this->SetLogger(pLogger);
	m_timeStart =0;
	m_nCountRestart = 0;
	m_timeLastRestart = 0;
	m_bIdle = true;
	m_nX = 0;
	m_nY = 0;
	m_nW = 0;
	m_nH = 0;

	if (!Init()){
		Log(ENG_LOG_WARNING, "Impossibile avviare il thread per gestire lo DesktopRecorder");
	}

	char folderPath[1000];
	sprintf(folderPath, "%s%s", g_config.m_sHomeDir.c_str(), TEMP_SUBDIR);
	char fileMask[1000];
	sprintf(fileMask, "%s_%d*.*", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);
	CleanFolder(folderPath, 1, fileMask);
}

CDesktopRecorder::~CDesktopRecorder(void)
{
	Log(ENG_LOG_DEBUG,  "Fermo il thread per gestire lo DesktopRecorder");
	Destroy(true);
}

std::string CDesktopRecorder::PrepareDesktopRecorderCmdLine(){
	std::string sDesktopRecorderEXE = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(FFMPEG_SUBDIR) + string(EXE_FFMPEG);

	char sParamGeneral[1024];
	char sParamInput[1024];
	char sParamFilter[1024];
	char sParamCodec[1024];
	char sParamOutput[1024];

	sprintf(sParamGeneral, " -v 0 -re -rtbufsize 320M"); 
	sprintf(sParamInput, " -f gdigrab -draw_mouse 1 -offset_x %d -offset_y %d -video_size %dx%d -i desktop -an -s %dx%d", m_nX, m_nY, m_nW, m_nH, m_nW, m_nH);
	sprintf(sParamFilter, " -filter_complex \"drawtext=fontfile=arial.ttf:fontcolor=white:bordercolor=0x666666:borderw=1:shadowcolor=0x444444:shadowx=2:shadowy=2:text='%%{localtime}':x=(w-text_w-5):y=3:fontsize=24\"");
	sprintf(sParamCodec, " -c:v libx264 -q:v 3 -pass 1 -profile:v baseline -level 3.0 -r 25.000 -pix_fmt yuv420p -force_key_frames:v 00:00:00.000 -movflags faststart -threads 0 -f segment -strftime 1 -segment_time %d -segment_format mov -segment_format_options movflags=+faststart", g_config.m_nDesktopRecorderFileSecs);
//	sprintf(sParamOutput, " -passlogfile \"%s%s%s_%d.log\" -y \"%s%s%s_%d-%%Y-%%m-%%d_%%H-%%M-%%S.mp4\"", g_config.m_sHomeDir.c_str(), TEMP_SUBDIR, g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort, g_config.m_sHomeDir.c_str(), TEMP_SUBDIR, g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);
	sprintf(sParamOutput, " -passlogfile \"%s%s%s_%d.log\" -y \"%s%s%s_%d_D%%Y%%m%%d_H%%H%%M%%S.mp4\"", g_config.m_sHomeDir.c_str(), TEMP_SUBDIR, g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort, g_config.m_sHomeDir.c_str(), TEMP_SUBDIR, g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);



	std::string sCommandLine, sParams;
	sCommandLine = sDesktopRecorderEXE;
	sParams = sParamGeneral;
	sParams+= string(sParamInput);	  
	sParams+= string(sParamFilter);	  
	sParams+= string(sParamCodec);
	sParams+= string(sParamOutput);	  	

	sCommandLine = sCommandLine + string(" ") + sParams;
	g_logger.Log(ENG_LOG_DEBUG, "command line DesktopRecorder: %s", sCommandLine.c_str());

	return sCommandLine;
}


bool CDesktopRecorder::StartDesktopRecorder(int nX, int nY, int nW, int nH){
	m_nX = nX;
	m_nY = nY;
	m_nW = nW;
	m_nH = nH;

	return StartDesktopRecorder();
}
bool CDesktopRecorder::StartDesktopRecorder(void){
	if((m_nW <= 0)||(m_nH <= 0)){
		Log(ENG_LOG_WARNING,  "Impossibile avviare il desktop recorder. Mancano parametri");
		m_bIdle = true;
		return false;
	}

	m_bIdle = false;
	std::string * pCommandLine = NULL;
	pCommandLine = new std::string();
	if (pCommandLine==NULL){
		Log(ENG_LOG_WARNING,  "Problema nel generare la riga di comando. Non e' possibile attivare il DesktopRecorder");
		return false;
	}
	*pCommandLine = PrepareDesktopRecorderCmdLine();

	if(strlen(pCommandLine->c_str()) <= 0){
		Log(ENG_LOG_WARNING,  "Nessuna riga di comando generata. Non e' possibile attivare il DesktopRecorder");
		return false;
	}

	Log(ENG_LOG_INFO, "command line DesktopRecorder: %s",  pCommandLine->c_str());    

	
	if (!SendMsg(MSG_TYPE_START_DESKTOP_RECORDER, pCommandLine)){
		Log(ENG_LOG_WARNING,  "Problema nell'accodare la richiesta di avvio del DesktopRecorder al thread. Non e' possibile attivare il DesktopRecorder");
		SAFE_DELETE(pCommandLine);
		return false;
	}
	m_timeStart = time(NULL);
	
	return true;
}


void CDesktopRecorder::ParseMsg(unsigned int type, void* param1, int param2)
{
	switch (type) 
	{
		case MSG_TYPE_START_DESKTOP_RECORDER: {
			Log(ENG_LOG_DEBUG_PARANOIC, "Ricevuto un messaggio di tipo MSG_TYPE_START_DESKTOP_RECORDER");
			
			m_nCountRestart = 0;
			m_timeLastRestart = 0;
			
			if (param1 == NULL) {
				Log(ENG_LOG_WARNING,  "Ricevuto un messaggio di tipo START senza parametro");
				break;
			}
			
			std::string* pCommandLine = (std::string*)param1;
			
			if (!m_PidDesktopRecorder.Init(pCommandLine->c_str(), false, false)){
				Log(ENG_LOG_WARNING,  "Thread: problema nell'istanza della riga di comando del Desktop Recorder");
				break;
			}
			if (!m_PidDesktopRecorder.Stop()){
				
			}
			if (!m_PidDesktopRecorder.Start()){
				Log(ENG_LOG_WARNING,  "Thread: problema nell'avvio di processo Desktop Recorder");
			}
			Log(ENG_LOG_DEBUG_PARANOIC, "Avviato processo DesktopRecorder: %s", pCommandLine->c_str());
			
			SAFE_DELETE(pCommandLine);
			m_timeLastControl = time(NULL);
			m_timeLastClean = time(NULL);
			break;
		}
		
		case MSG_TYPE_RESPAWN_DESKTOP_RECORDER: {
			Log(ENG_LOG_DEBUG_PARANOIC, "Ricevuto un messaggio di tipo MSG_TYPE_RESPAWN_DESKTOP_RECORDER");
			
			time_t now = time(NULL);

			if((m_timeLastControl > 0)&&((now - m_timeLastControl) > FILE_CONTROL_SECONDS )){
				ControlDesktopRecorder();
				m_timeLastControl = now;
				break;
			}
			if((m_timeLastClean > 0)&&((now - m_timeLastClean) > FILE_CLEAN_SECONDS )){
				CleanDesktopRecorder();
				m_timeLastClean = now;
				break;
			}

			int ret = m_PidDesktopRecorder.Respawn(); 
			if (ret == IS_ALIVE){
				Log(ENG_LOG_DEBUG_PARANOIC, "processo Desktop Recorder attivo: %d", this->GetPid());
				if(m_nCountRestart > 2)
					m_nCountRestart = 0;
			}else if (ret == IS_RESTART){
				char cmdLine[8192];
				memset(cmdLine, 0x00, sizeof(cmdLine));
				m_PidDesktopRecorder.GetCommandLine(cmdLine);
				Log(ENG_LOG_DEBUG,  "processo Desktop Recorder riavviato: %s", cmdLine);				
				m_nCountRestart++;
				m_timeLastRestart = time(NULL);
			}else{
				Log(ENG_LOG_DEBUG_PARANOIC, "processo Desktop Recorder non attivo");

				if(!m_bIdle)
					m_nCountRestart++;
			}
			break;
		}
		case MSG_TYPE_KILL_DESKTOP_RECORDER: {
			Log(ENG_LOG_DEBUG_PARANOIC, "Ricevuto un messaggio di tipo MSG_TYPE_KILL_DESKTOP_RECORDER");
			
			bool ret = m_PidDesktopRecorder.Stop(); 
			
			m_nCountRestart = 0;
			m_timeLastRestart = 0;
			m_timeLastControl = 0;
			m_timeLastClean = 0;
			break;
		}
		default:
			break;
	}
}



void CDesktopRecorder::PurgeMsg(unsigned int type, void* param1, int param2)
{
	switch (type) {
		case MSG_TYPE_START_DESKTOP_RECORDER:{
			
			std::string* pCommandLine = (std::string*)param1;
			SAFE_DELETE(pCommandLine);
			break;
		}
		case MSG_TYPE_RESPAWN_DESKTOP_RECORDER: {
			
			break;
		}
		case MSG_TYPE_KILL_DESKTOP_RECORDER: {
			
			break;
		}

	}
}


bool CDesktopRecorder::RespawnDesktopRecorder(){
	Log(ENG_LOG_DEBUG_PARANOIC, "RespawnDesktopRecorder()");
	
	if (!SendMsg(MSG_TYPE_RESPAWN_DESKTOP_RECORDER)){
		Log(ENG_LOG_WARNING,  "Problema nell'accodare la richiesta di respawn del recorder al thread.");
		return false;
	}

	
	return true;
}	

std::string CDesktopRecorder::GetStatus(){
	if(m_bIdle)
		return std::string("inactive");
	if (m_nCountRestart <= 0) {
		return std::string("active");
	}
	return std::string("malfunction");
}


std::string CDesktopRecorder::SendStopDesktopRecorder(void){
	m_nX = 0;
	m_nY = 0;
	m_nW = 0;
	m_nH = 0;
	m_bIdle = true;
	bool ret = m_PidDesktopRecorder.Stop(); 		
	m_nCountRestart = 0;
	m_timeLastRestart = 0;
	m_timeLastControl = 0;
	m_timeLastClean = 0;
	return string("ok");

	ostringstream os1;
//	os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/desktop_recorder/stop";
	os1 << g_config.m_sWebBase << "/desktop_recorder/stop";
	std::string stopurl = os1.str();
	return OpenUrlGet(stopurl, this->GetLogger(), 200, 2000);


}
void CDesktopRecorder::StopDesktopRecorder()
{
	m_nX = 0;
	m_nY = 0;
	m_nW = 0;
	m_nH = 0;
	m_bIdle = true;
	
	KillDesktopRecorder();
	return;
}
bool CDesktopRecorder::KillDesktopRecorder(void){
	if (!SendMsg(MSG_TYPE_KILL_DESKTOP_RECORDER, 0, 0, false, true)){
		Log(ENG_LOG_WARNING, "Problema nell'accodare la richiesta di kill del recorder.");
		return false;
	}
	return true;

}

void CDesktopRecorder::ControlDesktopRecorder()
{
	Log(ENG_LOG_VERBOSE, "ControlDesktopRecorder entry");
	std::string scriptPath;
	scriptPath = string("\"") + g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_CTRL_DESKTOP_RECORDER) + string("\"");	

	char sParams[1000];
//	sprintf(sParams, " \"%s_%d-*.mp4\" \"%s%s\" \"%s%s\"", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort, g_config.m_sHomeDir.c_str(), TEMP_SUBDIR, g_config.m_sHomeDir.c_str(), RECORD_SUBDIR);
	sprintf(sParams, " \"%s_%d_D*.mp4\" \"%s%s\" \"%s%s\"", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort, g_config.m_sHomeDir.c_str(), TEMP_SUBDIR, g_config.m_sHomeDir.c_str(), RECORD_SUBDIR);

	time_t t0 = time(NULL);

	Log(ENG_LOG_TRACE, "ControlDesktopRecorder run %s %s", scriptPath.c_str(), sParams);

	SHELLEXECUTEINFO ShExecInfo = {0};
	ShExecInfo.cbSize = sizeof(SHELLEXECUTEINFO);
	ShExecInfo.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
	ShExecInfo.hwnd = NULL;
	ShExecInfo.lpVerb = NULL;
	ShExecInfo.lpFile = scriptPath.c_str();
	ShExecInfo.lpParameters = sParams;	
	ShExecInfo.lpDirectory = NULL;
	ShExecInfo.nShow = SW_HIDE;
	ShExecInfo.hInstApp = NULL;	
	int ret = ShellExecuteEx(&ShExecInfo);
	if(ret==0)
	{
		Log(ENG_LOG_ERR, "ControlDesktopRecorder script fallito [%d]", GetLastError());
		return;
	}
	if(ShExecInfo.hProcess){
		DWORD rc;
		int i=0;
		int MAX_CYCLES = 20; //si aspetta al massimo 2 secondi
		while(i < MAX_CYCLES){
			if(g_want_stop){
				Log(ENG_LOG_TRACE, "ControlDesktopRecorder exit: application want stop");
				break;
			}
			i++;
			rc = WaitForSingleObject(ShExecInfo.hProcess, 100);
			if(GetExitCodeProcess(ShExecInfo.hProcess, &rc)){
				if(	rc!=STILL_ACTIVE ){
					time_t t1 = time(NULL);
					Log(ENG_LOG_TRACE, "ControlDesktopRecorder script eseguito in  [%d cycles of 100ms]  [%d] sec", i, (int(t1-t0)));
					break;
				}
			}
		}
		if(i >= MAX_CYCLES){
			time_t t1 = time(NULL);
			Log(ENG_LOG_TRACE, "ControlDesktopRecorder script non terminato dopo [%d] sec", t1-t0);
		}

/*
		rc = WaitForSingleObject(ShExecInfo.hProcess, 10000);
		time_t t1 = time(NULL);
		if (rc != WAIT_OBJECT_0) {
			Log(ENG_LOG_ERR, "ControlDesktopRecorder script fallito dopo [%d] sec", t1-t0);
		}
		else
		{
			Log(ENG_LOG_TRACE, "ControlDesktopRecorder script eseguito in [%d] sec", t1-t0);
		}
*/
	}
	CloseHandle(ShExecInfo.hProcess);

	Log(ENG_LOG_VERBOSE, "ControlDesktopRecorder exit");
	return;
}

void CDesktopRecorder::CleanDesktopRecorder()
{
	Log(ENG_LOG_VERBOSE, "CleanDesktopRecorder entry");

	char folderPath[1000];
	sprintf(folderPath, "%s%s", g_config.m_sHomeDir.c_str(), RECORD_SUBDIR);
	char fileMask[1000];
//	sprintf(fileMask, "%s_%d-*.mp4", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);
	sprintf(fileMask, "%s_%d*.mp4", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);
	CleanFolder(folderPath, g_config.m_nDesktopRecorderMaintainHours, fileMask);


/*
	std::string scriptPath;
	scriptPath = string("\"") + g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_CLEAN_DESKTOP_RECORDER) + string("\"");	

	char sParams[1000];
	sprintf(sParams, " \"%s_%d-*.mp4\" %d \"%s%s\"", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort, g_config.m_nDesktopRecorderMaintainHours, g_config.m_sHomeDir.c_str(), RECORD_SUBDIR);

	time_t t0 = time(NULL);

	Log(ENG_LOG_TRACE, "CleanDesktopRecorder run %s %s", scriptPath.c_str(), sParams);

	SHELLEXECUTEINFO ShExecInfo = {0};
	ShExecInfo.cbSize = sizeof(SHELLEXECUTEINFO);
	ShExecInfo.fMask = SEE_MASK_NOCLOSEPROCESS;
	ShExecInfo.hwnd = NULL;
	ShExecInfo.lpVerb = NULL;
	ShExecInfo.lpFile = scriptPath.c_str();
	ShExecInfo.lpParameters = sParams;	
	ShExecInfo.lpDirectory = NULL;
	ShExecInfo.nShow = SW_HIDE;
	ShExecInfo.hInstApp = NULL;	
	int ret = ShellExecuteEx(&ShExecInfo);
	if(ret==0)
	{
		Log(ENG_LOG_ERR, "CleanDesktopRecorder script fallito [%d]", GetLastError());
		return;
	}
	if(ShExecInfo.hProcess){
		DWORD rc;
		rc = WaitForSingleObject(ShExecInfo.hProcess, 10000);
		time_t t1 = time(NULL);
		if (rc != WAIT_OBJECT_0) {
			Log(ENG_LOG_ERR, "CleanDesktopRecorder script fallito dopo [%d] sec", t1-t0);
		}
		else
		{
			Log(ENG_LOG_TRACE, "CleanDesktopRecorder script eseguito in [%d] sec", t1-t0);
		}
	}
	CloseHandle(ShExecInfo.hProcess);
*/
	Log(ENG_LOG_VERBOSE, "CleanDesktopRecorder exit");
	return;
}

void CDesktopRecorder::CleanFolder(const char* folderPath, int maintainHours, const char* fileMask)
{
	WIN32_FIND_DATA		findData;
	char				searchPath[1000];
	if(fileMask=="")
		sprintf_s(searchPath, "%s*", folderPath);
	else
		sprintf_s(searchPath, "%s%s", folderPath, fileMask);
	HANDLE h = FindFirstFile(searchPath, &findData);

	time_t t = time(NULL) - (maintainHours * 60 * 60);
	FILETIME target_time;
	TimetToFileTime(t, &target_time);
	long deleted=0;

	if (h != INVALID_HANDLE_VALUE)
	{
		do
		{
			if ((!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) && (findData.cFileName[0] != '.'))
			{
				DWORD dw = findData.dwFileAttributes;
				if(CompareFileTime(&findData.ftCreationTime, &target_time) < 0)
				{
					std::string name = std::string(findData.cFileName);
					std::string path = folderPath + name;
					if( _unlink( path.c_str() ) == -1 )
					{
						Log(ENG_LOG_TRACE, "Could not delete %s: error [%d]", name.c_str(), errno );
					}
					else
					{
						Log(ENG_LOG_TRACE, "Deleted %s", name.c_str() );
						deleted++;
					}
				}
			}
		}
		while ((!g_want_stop)&&(FindNextFile(h, &findData)));
	}
	FindClose(h);
	Log(ENG_LOG_INFO, "CleanFolder [%s] [%d hours] Deleted %d files", searchPath, maintainHours, deleted);
	return;
}





