#ifndef _ENG_MESSAGE_THREAD_H_
#define	_ENG_MESSAGE_THREAD_H_

#include <eng_thread.h>


class CEngThreadMsgQueue;
class CEngThreadSyncEvent;


class CEngMessageThread : protected CEngThread
{
protected:
	
	static const int MSG_THREAD_STOP = 512;
	
	static const int MSG_THREAD_STOP_NO_PARSE = MSG_THREAD_STOP + 1;
	
	static const int MSG_THREAD_WATCHDOG = MSG_THREAD_STOP + 2;

public:
	
	static const int MSG_THREAD_USER = 1024;

public:
	
	CEngMessageThread();

	
	virtual ~CEngMessageThread();

	
	bool Init(int timeout = 1000);

	
	void Destroy(bool bImmediate = false);

	
	bool SendMsg(unsigned int type, void* param1 = NULL, int param2 = 0, bool bForceSend = false, bool bNoRepeat = false);

	
	void IncreaseNoCheckSizeOffset(unsigned int size);

	
	int GetQueueSize();

	
	void SetMaxQueueSize(unsigned int size);

	
	bool GetWatchDogFlag();

	
	void CleanWatchdogFlag();

protected:
	
	virtual void ParseMsg(unsigned int type, void* param1, int param2) = 0;

	
	virtual void PurgeMsg(unsigned int type, void* param1, int param2) = 0;

	
	virtual void SetWatchdogFlag() { 
		m_bWatchDogFlag = true; 
	};

	
	int WorkerThread();

private:
	
	CEngThreadMsgQueue		*m_pMsgQueue;
	
	CEngThreadSyncEvent		*m_pStartThreadSync;
	
	bool					m_bStartThreadSyncSent;
	
	bool					m_bMessageSent;
	
	bool					m_bLoopMessageStarted;
	
	
	bool m_bWatchDogFlag;
};

#endif 
