#include <stdio.h>
#include <stdarg.h>
#include <string.h>


#include "eng_thread_sync.h"
#include "eng_thread_msg_queue.h"
#include "eng_message_thread.h"


#ifdef WIN32
#define msleep(ms) Sleep(ms)
#else
#define msleep(ms) usleep(ms*1000)
#endif





#define SAFE_DELETE(p) { if (p) {delete p; p = NULL;} }






static void message_printf(char* message, const char*fmt, ...)
{
	if (message == NULL) {
		return;
	}
	va_list ap;
	va_start(ap, fmt);
	vsprintf(message, fmt, ap);
	va_end(ap);
}






CEngMessageThread::CEngMessageThread()
{
	strcpy(m_class_name, "EngMessageThread");
	m_pMsgQueue = new CEngThreadMsgQueue();
	m_pStartThreadSync = new CEngThreadSyncEvent();
	m_bStartThreadSyncSent = false;
	m_bMessageSent = false;
	m_bLoopMessageStarted = false;
}

CEngMessageThread::~CEngMessageThread()
{
	
	
	Destroy(true);
	SAFE_DELETE(m_pMsgQueue);
	SAFE_DELETE(m_pStartThreadSync);
}

bool CEngMessageThread::Init(int timeout)
{
	
	
	
	
	bool bSyncReceived = false;
	
	m_bStartThreadSyncSent = false;

	m_bLoopMessageStarted = false;
	
	m_bWatchDogFlag = false;
	
	m_bMessageSent = false;
	
	if ( !StartThread() ) {
		return false;
	}
	if(timeout <= 0) {
		timeout = 1000;
	}
	
	m_bWatchDogFlag = false;
	
	if (m_pStartThreadSync) {
		int wait_time, remain;
		wait_time = 200;
		remain = timeout;
		if (wait_time > remain) {
			wait_time = remain;
		}
		
		while ( (remain > 0) && !m_bStartThreadSyncSent ) {
			ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "Init: remain = %d, wait_time = %d", remain, wait_time);
			if ( m_pStartThreadSync->Wait(wait_time) ) {
				ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "Init: Ricevuto un messaggio di sync");
				bSyncReceived = true;
				break;
			}
			remain -= wait_time;
			if (remain <= 0) {
				break;
			}
			if (wait_time > remain) {
				wait_time = remain;
			}
		}
		
		if ( !m_bStartThreadSyncSent && !bSyncReceived ) {
			ThreadLog(THREAD_LOG_DEBUG, "Init: Ferma il thread in quanto non ha ricevuto il messaggio di sync");
			Destroy(true);
			return false;
		}
	}
	ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "Inizializzazione del message manager terminata");
	
	m_bMessageSent = false;

	return true;
};

void CEngMessageThread::Destroy(bool bImmediate)
{
	unsigned int msg_type;

	if ( !IsRunning() ) {
		return;
	}

	if (bImmediate) {
		msg_type = MSG_THREAD_STOP_NO_PARSE;
//		msg_type = 1027;
	} else {
		msg_type = MSG_THREAD_STOP;
	}
	
	CEngThreadMsg* pMsg;
	unsigned int type;
	void* param1;
	int param2;
	pMsg = m_pMsgQueue->Pop();
	while (pMsg != NULL) {
		type = pMsg->GetType();
		pMsg->GetMsg(&param1, &param2);		
		PurgeMsg(type, param1, param2);
		delete pMsg;	
		pMsg = m_pMsgQueue->Pop();
	}
	
	SendMsg(msg_type, NULL, 0, true);

	ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "stopping thread [%d] ..", GetPid());
	StopThread();
	ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "thread stopped");
	
	m_bMessageSent = false;
}

bool CEngMessageThread::SendMsg(unsigned int msg_type, void *param1, 
		int param2, bool bForceSend, bool bNoRepeat)
{
	char msg[256];
	sprintf(msg, "Invio di un messaggio di tipo %d, force=%d", msg_type, bForceSend);
	ThreadLog(THREAD_LOG_DEBUG_PARANOIC, msg);
	if ( !IsRunning() ) {
		ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "SendMsg saltato: EngMessageThread fermo");
		return false;
	}
	if(m_bLoopMessageStarted == false) {
//		ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "SendMsg saltato: Loop ricezione messaggi non avviato");
//		return true;
	}
	if(bNoRepeat){
		CEngThreadMsg* pMsg;
		unsigned int type;
		pMsg = m_pMsgQueue->Pop();
		while (pMsg != NULL) {
			type = pMsg->GetType();
			if(msg_type == type){
				ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "SendMsg saltato: messaggio %d gia' presente", msg_type);
				return true;
			}
			pMsg = m_pMsgQueue->Pop();
		}
	}
	CEngThreadMsg *pMsg = new CEngThreadMsg(msg_type, param1, param2);
	if (pMsg == NULL) {
		ThreadLog(THREAD_LOG_WARNING, "Impossibile allocare un messaggio");
		return false;
	}
	if ( ! m_pMsgQueue->Push(pMsg, bForceSend) ) {
		delete pMsg;
		ThreadLog(THREAD_LOG_DEBUG, "Impossibile inviare un messaggio di tipo %d", msg_type);
		return false;
	}
	m_bMessageSent = true;
	return true;
};

void CEngMessageThread::IncreaseNoCheckSizeOffset(unsigned int size)
{
	m_pMsgQueue->IncreaseNoCheckSizeOffset(size);
}

int CEngMessageThread::GetQueueSize()
{
	return m_pMsgQueue->GetSize();
}

void CEngMessageThread::SetMaxQueueSize(unsigned int size)
{
	m_pMsgQueue->SetMaxSize(size);
}

bool CEngMessageThread::GetWatchDogFlag()
{
	return m_bWatchDogFlag;
};

void CEngMessageThread::CleanWatchdogFlag()
{
	m_bWatchDogFlag = false;
	
	
	
	SendMsg(CEngMessageThread::MSG_THREAD_WATCHDOG);
};


int CEngMessageThread::WorkerThread()
{
	int rc = -1;
	CEngThreadMsg* pMsg;
	unsigned int type;
	void* param1;
	int param2;

	m_bStartThreadSyncSent = false;
	m_bLoopMessageStarted = false;
	
	ThreadLog(THREAD_LOG_DEBUG_PARANOIC+1, "WorkerThread: Inizio");

	if (m_pMsgQueue == NULL) {
		ThreadLog(THREAD_LOG_WARNING, "WorkerThread: Coda dei messaggi non allocata: esce dal thread");
		return -1;
	}

	if (m_pStartThreadSync) {
		
		m_pStartThreadSync->Set();
		m_bStartThreadSyncSent = true;
	} else {
		ThreadLog(THREAD_LOG_WARNING, "WorkerThread: Sincronismo non inviato");
	}
	ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "WorkerThread: Inizio del loop di ricezione messaggi");
	m_bLoopMessageStarted = true;
	while ( IsRunning() ) {
		
		SetWatchdogFlag();
		
		if ( !m_pMsgQueue->Wait(200) ) {
			if (!m_bMessageSent) {
				continue;
			}
		}
		
		while ( (pMsg = m_pMsgQueue->Pop()) != NULL ) {
			
			SetWatchdogFlag();
			
			type = pMsg->GetType();
			pMsg->GetMsg(&param1, &param2);
			
	
			if (type == CEngMessageThread::MSG_THREAD_STOP_NO_PARSE) {
				ThreadLog(THREAD_LOG_DEBUG_PARANOIC+2, "Ricevuto un messaggio di tipo MSG_THREAD_STOP_NO_PARSE");
				delete pMsg;
				rc = 0;
				break;
			}
			if (type == CEngMessageThread::MSG_THREAD_WATCHDOG) {
				ThreadLog(THREAD_LOG_DEBUG_PARANOIC+2, "Ricevuto un messaggio di tipo MSG_THREAD_WATCHDOG");
				
				delete pMsg;
				rc = 0;
				continue;
			}
			ThreadLog(THREAD_LOG_DEBUG_PARANOIC+2, "Ricevuto un messaggio di tipo %d", type);
	
			
			ParseMsg(type, param1, param2);
	
			if (type == CEngMessageThread::MSG_THREAD_STOP) {
				ThreadLog(THREAD_LOG_DEBUG_PARANOIC+2, "Ricevuto un messaggio di tipo MSG_THREAD_STOP");
				delete pMsg;
				rc = 0;
				break;
			}
			delete pMsg;
		}
		m_bMessageSent = false;
	}
	

	
	if(m_pMsgQueue){
		ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "Svuota la coda dei messaggi");
		pMsg = m_pMsgQueue->Pop();
		while (pMsg != NULL) {
			
			type = pMsg->GetType();
			pMsg->GetMsg(&param1, &param2);
			
			PurgeMsg(type, param1, param2);
			delete pMsg;
			
			pMsg = m_pMsgQueue->Pop();
		}
	}
	
	return rc;
}

