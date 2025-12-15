#if !defined(CUNITINFONOTIFIER)
#define CUNITINFONOTIFIER


#include <eng_message_thread.h>
#include <cenpidprocess.h>
#include <eng_log.h>
#include "Mp4ProxyUtils.h"

extern CEngLog g_logger;

#include "quad_manager_defines.h"

#define FREE_NOTIFIER	0
#define ACTIVE_NOTIFIER	1
#define SLEEP_NOTIFIER	2


#define POST_NOTIFIER	0
#define PUT_NOTIFIER	1

#define XML_OUTPUT	0
#define JSON_OUTPUT	1

#define DEFAULT_NOTIFY_LOOP 30
#define NOTIFY_SLEEP_LOOP 300 //5 min
#define MAX_HBT_NOTIFY_DELAY 120 //2 min
//#define MAX_SLEEP_HBT_NOTIFY_DELAY (2*24*60*60) //2 giorni
#define MAX_SLEEP_HBT_NOTIFY_DELAY (2*60*60) //2 ore


#define HTTPSTATUS_OK	200 //"OK"
#define HTTPSTATUS_CREATED	201 //"Created"
#define HTTPSTATUS_ACCEPTED	202 //"Accepted"
#define HTTPSTATUS_MOVED_PERMANENTLY	301 //"Moved Permanently"
#define HTTPSTATUS_FOUND	302 //"Found"
#define HTTPSTATUS_NOT_MODIFIED	304 //"Not Modified"
#define HTTPSTATUS_TEMPORARY_REDIRECT	307 //"Temporary Redirect"
#define HTTPSTATUS_PERMANENT_REDIRECT	308 //"Permanent Redirect"
#define HTTPSTATUS_BAD_REQUEST	400 //"Bad Request"
#define HTTPSTATUS_UNAUTHORIZED	401 //"Unauthorized"
#define HTTPSTATUS_FORBIDDEN	403 //"Forbidden"
#define HTTPSTATUS_NOT_FOUND	404 //"Not Found"
#define HTTPSTATUS_METHOD_NOT_ALLOWED	405 //"Method Not Allowed"
#define HTTPSTATUS_NOT_ACCEPTABLE	406 //"Not Acceptable"
#define HTTPSTATUS_PRECONDITION_FAILED	412 //"Precondition Failed"
#define HTTPSTATUS_EXPECTATION_FAILED	417 //"Expectation Failed"
#define HTTPSTATUS_UNPROCESSABLE_ENTITY	422 //"Unprocessable Entity"
#define HTTPSTATUS_LOCKED	423 //"Locked"
#define HTTPSTATUS_FAILED_DEPENDENCY	424 //"Failed Dependency"
#define HTTPSTATUS_PRECONDITION_REQUIRED	428 //"Precondition Required"
#define HTTPSTATUS_UNAVAILABLE_FOR_LEGAL_REASONS	451 //"Unavailable For Legal Reasons"
#define HTTPSTATUS_INTERNAL_SERVER_ERROR	500 //"Internal Server Error"
#define HTTPSTATUS_NOT_IMPLEMENTED	501 //"Not Implemented"


class CUnitinfoNotifier : public CEngMessageThread, CEngLogLoggable
{
	std::string m_sFileStatus;
	time_t m_timeStart;
	time_t m_timeLastHeartbeat;
	time_t m_timeLastNotify;

	int m_nId;

	int m_iStatus;


	//parametri di ingresso
	int m_iNotifierType;
	bool m_bStatic;
	int m_iNotifyLoopSeconds;

	//parametri di uscita
	int m_iOutputType;
	std::string m_sServiceName;
	std::string m_sOutputAddr;
	int m_nOutputPort;
	std::string m_sUrl;
	std::string m_sPostdata;

	//file uploader
	bool m_bImageUploader;
	CEnPidProcess m_PidImageUploader;	
	std::string m_sImageUploaderUrl; //-url https://paperini1:8443/BVW2-display/img/paperini1/80/upload
//-nohash -src C:/prd/quad2/html/img/ -http -filter *19080.jpg -file 19080.jpg;19081.jpg;19082.jpg;19083.jpg;19084.jpg;19085.jpg;19086.jpg;19087.jpg;19088.jpg;19089.jpg;19090.jpg;19091.jpg;19092.jpg;19093.jpg;19094.jpg;19095.jpg 


	void ParseMsg(unsigned int type, void* param1, int param2);
	void PurgeMsg(unsigned int type, void* param1, int param2);

public:
	static const int MSG_TYPE_START_UNITINFO_NOTIFIER = MSG_THREAD_USER + 1;
	
	static const int MSG_TYPE_RESPAWN_UNITINFO_NOTIFIER = MSG_THREAD_USER + 2;
	
	static const int MSG_TYPE_KILL_UNITINFO_NOTIFIER = MSG_THREAD_USER + 3;

	CUnitinfoNotifier(CEngLog *pLogger, int id);
	~CUnitinfoNotifier(void);

	bool StartUnitinfoNotifier(); 
	bool StartUnitinfoNotifier(int iRepeatType, bool bStatic, int iNotifyLoopSeconds, 
								 std::string sServiceName, int iOutputType,
								 std::string sOutputAddr, int nOutputPort,
								 std::string sUrl, std::string sPostdata,
								 std::string sImageUploaderUrl);
	void StopUnitinfoNotifier();
	bool RespawnUnitinfoNotifier();
	bool KillUnitinfoNotifier(void);
	int GetUptime(){	
		if (m_timeStart == 0) {
			return 0;
		}
		time_t now = time(NULL);
		return (now - m_timeStart);
	};
	int GetId(){return m_nId;};
	std::string GetStatus(void);
	bool IsFree(){ return m_iStatus == FREE_NOTIFIER; };
	bool IsActive(){ return m_iStatus == ACTIVE_NOTIFIER; };
	bool IsSleeping(){ return m_iStatus == SLEEP_NOTIFIER; };
	bool IsPostNotifier(){ return m_iNotifierType == POST_NOTIFIER; };
	bool IsPutNotifier(){ return m_iNotifierType == PUT_NOTIFIER; };
	bool IsXml(){ return m_iOutputType == XML_OUTPUT; };
	bool IsJson(){ return m_iOutputType == JSON_OUTPUT; };
	bool IsStatic(){ return m_bStatic; };
	void Heartbeat(int httpStatusCode);

	int GetNotifierType(void){ return m_iNotifierType;};
	std::string GetServiceName(void){ return m_sServiceName; };
	std::string GetUrl(void){ return m_sUrl; };
	std::string GetPostdata(void){ return m_sPostdata; };
	std::string GetOutputAddr(void){ return m_sOutputAddr; };
	int GetOutputPort(void){ return m_nOutputPort; };
	int GetNotifyLoopSeconds(void){ return m_iNotifyLoopSeconds; };
	std::string GetImageUploaderUrl(void){ return m_sImageUploaderUrl; };
	bool SaveStatus(std::string sFileStatus = std::string(""));
	std::string PrepareImageUploaderCmdLine();

protected:
	bool LoadStatus();
	void SendNotify(void);
	void SendXmlPostNotify(void);
	void SendXmlPutNotify(void);
	void SendJsonPostNotify(void);
	void SendJsonPutNotify(void);
	std::string SendStopUnitinfoNotifier(void);
};

#endif 