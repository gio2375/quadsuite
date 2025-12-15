#if !defined(CSTREAMREPEATER)
#define CSTREAMREPEATER


#include <eng_message_thread.h>
#include <cenpidprocess.h>
#include <eng_log.h>
#include "Mp4ProxyUtils.h"

extern CEngLog g_logger;

#include "quad_manager_defines.h"

#define NONE_REPEAT -1
#define GENERIC2UDP_REPEAT 0
#define RTSP2UDP_REPEAT 1
#define UDP2UDP_REPEAT 2
#define SRT2UDP_REPEAT 3

#define INPUT_HBT_LOOP 3
#define MAX_INPUT_HBT_DELAY 30
#define MAX_HBT_REPEAT_DELAY 30


class CUdpStreamRepeater : public CEngMessageThread, CEngLogLoggable
{
	CEnPidProcess m_PidStreamRepeater;
	std::string m_sFileStatus;
	int m_nCountMalfunctions;  
	time_t m_timeStart;
	time_t m_timeLastHeartbeat;
	time_t m_timeLastInputHeartbeat;

	int m_nId;


	//parametri di ingresso
	int m_iRepeatType;
	bool m_bStatic;
	bool m_bDirect;
//	std::string m_sRtsp_url;
//	std::string m_sGenericUrl;
	std::string m_sUrl;
	std::string m_sVideoAddr;
	int m_nVideoPort;

	//parametri di uscita
	std::string m_sOutputVideoAddr;
	int m_nOutputVideoPort;

	//parametri per heartbeat
	std::string m_sHbtUrl;
	std::string m_sHbtMsg;



	void ParseMsg(unsigned int type, void* param1, int param2);
	void PurgeMsg(unsigned int type, void* param1, int param2);

public:
	static const int MSG_TYPE_START_REPEATER = MSG_THREAD_USER + 1;
	
	static const int MSG_TYPE_RESPAWN_REPEATER = MSG_THREAD_USER + 2;
	
	static const int MSG_TYPE_KILL_REPEATER = MSG_THREAD_USER + 3;

	CUdpStreamRepeater(CEngLog *pLogger, int id);
	~CUdpStreamRepeater(void);

	std::string PrepareStreamRepeaterCmdLine();
	bool StartStreamRepeater(); 
	bool StartStreamRepeater(int iRepeatType, bool bStatic, bool bDirect, std::string sUrl, 
								 std::string sVideoAddr, int nVideoPort,
								 std::string sOutputVideoAddr, int nOutputVideoPort,
								 std::string sHbtUrl, std::string sHbtMsg);
	void StopStreamRepeater();
	bool RespawnStreamRepeater();
	bool KillStreamRepeater(void);
	int GetUptime(){	
		if (m_timeStart == 0) {
			return 0;
		}
		time_t now = time(NULL);
		return (now - m_timeStart);
	};
	int GetId(){return m_nId;};
	std::string GetStatus(void);
	bool IsFree(){ return m_iRepeatType == NONE_REPEAT; };
	bool IsStatic(){ return m_bStatic; };
	bool IsDirect(){ return m_bDirect; };
	void Heartbeat(){m_timeLastHeartbeat = time(NULL);};

	int GetRepeatType(void){ return m_iRepeatType;};
	std::string GetUrl(void){ return utf8_encode(m_sUrl);};
	std::string PrintUrl(void){ return utf8_encode(m_sUrl);};
	std::string GetVideoAddr(void){ if (m_iRepeatType == UDP2UDP_REPEAT) return m_sVideoAddr; else return std::string("");};
	int GetVideoPort(void){ if (m_iRepeatType == UDP2UDP_REPEAT) return m_nVideoPort; else return -1;};
	std::string GetHbtUrl(void){ return m_sHbtUrl; };
	std::string GetHbtMsg(void){ return m_sHbtMsg; };

	std::string GetOutputVideoAddr(void){ return m_sOutputVideoAddr; };
	int GetOutputVideoPort(void){ return m_nOutputVideoPort; };
	bool SaveStatus(std::string sFileStatus = std::string(""));

protected:
	bool LoadStatus();
	std::string SendHeartbeat(void);
	std::string SendStopStreamRepeater(void);
};

#endif 