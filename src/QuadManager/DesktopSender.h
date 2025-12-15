#if !defined(CDESKTOPSENDER)
#define CDESKTOPSENDER


#include <eng_message_thread.h>
#include <cenpidprocess.h>
#include <eng_log.h>
#include "Mp4ProxyUtils.h"

extern CEngLog g_logger;

#include "quad_manager_defines.h"
#define MAX_HBT_SENDER_DELAY 30

class CDesktopSender : public CEngMessageThread, CEngLogLoggable
{
	CEnPidProcess m_PidDesktopSender;
	std::string m_sFileStatus;
	int m_nCountRestart;  
	time_t m_timeStart;
	time_t m_timeLastRestart;

	bool m_bIdle;

	//parametri di ingresso
	bool m_bStatic;
	std::string m_sVideoAddr;
	int m_nVideoPort;

	//parametri per heartbeat
	std::string m_sHbtMsg;
	time_t m_timeLastHeartbeat;

	void ParseMsg(unsigned int type, void* param1, int param2);
	void PurgeMsg(unsigned int type, void* param1, int param2);

public:
	static const int MSG_TYPE_START_DESKTOP_SENDER = MSG_THREAD_USER + 1;
	
	static const int MSG_TYPE_RESPAWN_DESKTOP_SENDER = MSG_THREAD_USER + 2;
	
	static const int MSG_TYPE_KILL_DESKTOP_SENDER = MSG_THREAD_USER + 3;

	CDesktopSender(CEngLog *pLogger);
	~CDesktopSender(void);

	std::string PrepareDesktopSenderCmdLine();
	bool StartDesktopSender();
	bool StartDesktopSender(bool bStatic, std::string sVideoAddr, int nVideoPort, std::string sHbtMsg);
	void StopDesktopSender();
	bool RespawnDesktopSender();
	int GetUptime(){	
		if (m_timeStart == 0) {
			return 0;
		}
		time_t now = time(NULL);
		return (now - m_timeStart);
	};
	std::string GetStatus();
	std::string GetHbtMsg(void){ return m_sHbtMsg; };
	std::string GetVideoAddr(void){ return m_sVideoAddr; };
	int GetVideoPort(void){ return m_nVideoPort; };
	void SetHbtMsg(std::string msg){m_sHbtMsg = msg;};
	bool Heartbeat(std::string msg);
	bool IsIdle(){ return m_bIdle; };
	bool IsStatic(){ return m_bStatic; };
	bool KillDesktopSender(void);
	bool SaveStatus(std::string sFileStatus = std::string(""));

protected:	
	bool LoadStatus();
	std::string SendStopDesktopSender(void);
};

#endif 