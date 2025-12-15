#if !defined(CDESKTOPRECORDER)
#define CDESKTOPRECORDER


#include <eng_message_thread.h>
#include <cenpidprocess.h>
#include <eng_log.h>
#include "Mp4ProxyUtils.h"

extern CEngLog g_logger;

#include "quad_manager_defines.h"
#define FILE_CONTROL_SECONDS 60
#define FILE_CLEAN_SECONDS 300

class CDesktopRecorder : public CEngMessageThread, CEngLogLoggable
{
	CEnPidProcess m_PidDesktopRecorder;
	int m_nCountRestart;  
	time_t m_timeStart;
	time_t m_timeLastRestart;
	time_t m_timeLastControl;
	time_t m_timeLastClean;

	bool m_bIdle;

	//parametri di ingresso
	int m_nX;
	int m_nY;
	int m_nW;
	int m_nH;


	void ParseMsg(unsigned int type, void* param1, int param2);
	void PurgeMsg(unsigned int type, void* param1, int param2);

public:
	static const int MSG_TYPE_START_DESKTOP_RECORDER = MSG_THREAD_USER + 1;
	
	static const int MSG_TYPE_RESPAWN_DESKTOP_RECORDER = MSG_THREAD_USER + 2;
	
	static const int MSG_TYPE_KILL_DESKTOP_RECORDER = MSG_THREAD_USER + 3;

	CDesktopRecorder(CEngLog *pLogger);
	~CDesktopRecorder(void);

	std::string PrepareDesktopRecorderCmdLine();
	bool StartDesktopRecorder();
	bool StartDesktopRecorder(int nX, int nY, int nW, int nH);
	void StopDesktopRecorder();
	bool RespawnDesktopRecorder();
	int GetUptime(){	
		if (m_timeStart == 0) {
			return 0;
		}
		time_t now = time(NULL);
		return (now - m_timeStart);
	};
	std::string GetStatus();
	bool IsIdle(){ return m_bIdle; };
	bool KillDesktopRecorder(void);

protected:	
	std::string SendStopDesktopRecorder(void);
	void ControlDesktopRecorder();
	void CleanDesktopRecorder();
	void CleanFolder(const char* folderPath, int maintainHours, const char* fileMask);
};

#endif 