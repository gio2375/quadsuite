#if !defined(CSCREENCAPTURE)
#define CSCREENCAPTURE


#include <eng_message_thread.h>
#include <cenpidprocess.h>
#include "Mp4ProxyUtils.h"


#include "sender_manager_defines.h"
#define MAX_HBT_DELAY 30

class CScreenCapture : public CEngMessageThread
{
	CEnPidProcess m_PidScreenCapture;
	std::string m_sFileStatus;
	std::string m_sSdpText;
	int m_nCountRestart;  
	time_t m_timeStart;
	time_t m_timeLastRestart;
	time_t m_timeLastSdpUpload;

	//parametri per heartbeat
	std::string m_sHbtMsg;
	time_t m_timeLastHeartbeat;

	void ParseMsg(unsigned int type, void* param1, int param2);
	void PurgeMsg(unsigned int type, void* param1, int param2);

public:
	static const int MSG_TYPE_START_SCREEN_CAPTURE = MSG_THREAD_USER + 1;
	
	static const int MSG_TYPE_RESPAWN = MSG_THREAD_USER + 2;
	
	static const int MSG_TYPE_KILL_SCREEN_CAPTURE = MSG_THREAD_USER + 3;

	CScreenCapture(CWnd* pParent = NULL);
	~CScreenCapture(void);

	std::string PrepareScreenCaptureCmdLine();
	bool StartScreenCapture();
	bool RespawnScreenCapture();
	int GetUptime(){	
		if (m_timeStart == 0) {
			return 0;
		}
		time_t now = time(NULL);
		return (now - m_timeStart);
	};
	std::string GetStatus();
	std::string GetSdpText();
	std::string GetHbtMsg(void){ return m_sHbtMsg; };
	void SetHbtMsg(std::string msg){m_sHbtMsg = msg;};
	bool Heartbeat(std::string msg);

protected:
	
	bool SaveStatus();
	bool PrepareSdp();
	bool UploadSdp();
	std::string LoadSdp();
	std::string SendStopScreenCapture(void);
	bool SFTPUpload(std::string localFilePath,
			   std::string ftpHost,
			   std::string ftpDir,
			   std::string ftpRemoteFileName,
			   std::string ftpUser,
			   std::string ftpPassword);

private:
	CWnd* m_pParent;
};

#endif 