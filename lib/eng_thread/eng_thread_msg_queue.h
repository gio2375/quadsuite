#ifndef _ENG_THREAD_MSG_QUEUE_
#define _ENG_THREAD_MSG_QUEUE_

#include "eng_thread_sync.h"


class CEngThreadMsg {
	friend class CEngThreadMsgQueue;
public:
	
	CEngThreadMsg(unsigned int type, void *msg1 = NULL, int msg2 = 0) {
		m_type = type;
		m_next = NULL;
		m_msg1 = msg1;
		m_msg2 = msg2;
	}
	
	virtual ~CEngThreadMsg() {
		m_type = 0;
		m_next = NULL;
		m_msg1 = NULL;
		m_msg2 = 0;
	}
	
	void GetMsg(void** msg1, int *msg2) {
		*msg1 = m_msg1;
    	*msg2 = m_msg2;
	}
	
	unsigned int GetType(void) { return m_type;};

protected:
	CEngThreadMsg *GetNext(void) { return m_next; };
	void SetNext (CEngThreadMsg *next) { m_next = next; };
private:
	CEngThreadMsg *m_next;
	unsigned int m_type;
	void *m_msg1;
	int m_msg2;
};

typedef void (*eng_thread_purge_msg_function_t)(CEngThreadMsg* pMsg);


class CEngThreadMsgQueue {
public:
	
	CEngThreadMsgQueue(void);

	
	virtual ~CEngThreadMsgQueue(void);

	
	bool Push(CEngThreadMsg *msg, bool bForceSend = false);
	
	bool Wait(int msec = 100000) { return (m_sem_sync.Wait(msec)); };
	
	CEngThreadMsg *Pop(void);
	
	int GetSize();
	
	void SetMaxSize(unsigned int size) { m_nMaxSize = size; };
	
	void IncreaseNoCheckSizeOffset(unsigned int size);
	
	void Purge(eng_thread_purge_msg_function_t *pFunc = NULL);

private:
	
	CEngThreadMsg *m_pMessageQueue;
	
	CEngThreadMutex m_msg_queue_mutex;
	
	unsigned int m_nMaxSize;
	
	
	unsigned int m_nNoCheckOffset;
	
	CEngThreadSyncEvent m_sem_sync;
};

#endif 

