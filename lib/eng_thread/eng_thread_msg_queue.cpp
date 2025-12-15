#include <stdio.h>

#include "eng_thread_msg_queue.h"


#define MAX_QUEUE_SIZE_DEFAULT 10

CEngThreadMsgQueue::CEngThreadMsgQueue(void)
{
	m_pMessageQueue = NULL;
	
	m_nMaxSize = MAX_QUEUE_SIZE_DEFAULT;
	m_nNoCheckOffset = 0;
}

CEngThreadMsgQueue::~CEngThreadMsgQueue(void)
{
	Purge();
	m_nMaxSize = MAX_QUEUE_SIZE_DEFAULT;
	m_nNoCheckOffset = 0;
}

void CEngThreadMsgQueue::Purge(eng_thread_purge_msg_function_t *pFunc)
{
	CEngThreadMsg *p;

	m_msg_queue_mutex.Lock();
	while (m_pMessageQueue != NULL) {
		p = m_pMessageQueue->GetNext();
		if (pFunc) {
			
			(*pFunc)(p);
		}
		delete m_pMessageQueue;
		m_pMessageQueue = p;
	}
	m_msg_queue_mutex.Unlock();
}

bool CEngThreadMsgQueue::Push(CEngThreadMsg * newmsg, bool bForceSend)
{
	unsigned int count = 0;
	bool bRet = false;
	
	m_msg_queue_mutex.Lock();
	if (m_pMessageQueue == NULL) {
		m_pMessageQueue = newmsg;
		bRet = true;
	} else {
		CEngThreadMsg *p = m_pMessageQueue;
		while (p->GetNext() != NULL) {
	    	p = p->GetNext();
			count++;
		}
		
		unsigned int max = m_nMaxSize + m_nNoCheckOffset;
		if ( (count <= max ) || bForceSend ){
			
			p->SetNext(newmsg);
			bRet = true;
			
			m_nNoCheckOffset = (m_nNoCheckOffset > 0) ? (m_nNoCheckOffset-1) : (0);
		}
	}
	m_msg_queue_mutex.Unlock();
	
	m_sem_sync.Set();

	return (bRet);
}

int CEngThreadMsgQueue::GetSize()
{
	int ret = 0;
	CEngThreadMsg *p;
	m_msg_queue_mutex.Lock();
	p = m_pMessageQueue;
	while (p != NULL) {
    	p = p->GetNext();
		ret++;
    }
	m_msg_queue_mutex.Unlock();

    return (ret);
}


CEngThreadMsg *CEngThreadMsgQueue::Pop(void)
{
	CEngThreadMsg *pRet = NULL;

	if (m_pMessageQueue == NULL) {
		return (NULL);
	}

	m_msg_queue_mutex.Lock();
	if (m_pMessageQueue != NULL) {
		pRet = m_pMessageQueue;
		m_pMessageQueue = pRet->GetNext();
    }
	m_msg_queue_mutex.Unlock();
    if (pRet) {
		pRet->SetNext(NULL);
    }
    return (pRet);
}

void CEngThreadMsgQueue::IncreaseNoCheckSizeOffset(unsigned int size)
{
	m_msg_queue_mutex.Lock();
	m_nNoCheckOffset += size;
	m_msg_queue_mutex.Unlock();
}









