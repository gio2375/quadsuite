#include <stdio.h>
#include <stdarg.h>
#include <string.h>


#ifndef WIN32
#include <errno.h>
#else
#define vsnprintf _vsnprintf
#define snprintf _snprintf
#endif

#include "eng_thread.h"

#define ENG_THREAD_VERSION "1.0.5"






#define SAFE_DELETE(p) { if (p) {delete p; p = NULL;} }^M





static int rc = 0;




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








char* CEngThread::GetVersion()
{
	return ENG_THREAD_VERSION;
}

CEngThread::CEngThread() :
#ifdef _WIN32
		m_hthread(NULL),	
#else
		m_pthread(0),
#endif
		m_bThreadRunning(false),
		m_bThreadDone(true),
		m_thread_pid(0),
		m_log_func(NULL),
		m_log_func_handler(NULL)
{
	strcpy(m_class_name, "EngThread");
}

CEngThread::~CEngThread()
{
}



#ifdef _WIN32
DWORD WINAPI CEngThread::StaticThreadCallback(void* data)
{
	CEngThread *pThread = static_cast < CEngThread * >(data);
	return pThread->ThreadMain();
}
#else
void* CEngThread::StaticThreadCallback(void* data)
{
	
	CEngThread *pThread = static_cast < CEngThread * >(data);
	pThread->m_thread_pid = (int)getpid();
	rc = pThread->ThreadMain();
	return (void*)(&rc);
}
#endif

int CEngThread::ThreadMain()
{
	int rc = 0;

	

	m_bThreadDone = false;
	m_bThreadRunning = true;
	try {
		BeforeWorkerThread();
		rc = WorkerThread();
		AfterWorkerThread();
	}
	catch(...) {
		m_bThreadDone = true;
		m_bThreadRunning = false;
		return 1;
	}
	m_bThreadDone = true;
	m_bThreadRunning = false;
	return (rc);
}

void CEngThread::StopThread()
{
	bool was_active = false;
	int pid = (int)m_thread_pid;
	
#ifdef _WIN32
	m_bThreadRunning = false;
	if (m_hthread != NULL) {
		was_active = true;
		ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "Stopping thread..");

//		GenerateConsoleCtrlEvent(CTRL_C_EVENT, pid);

		DWORD rc = WaitForSingleObject(m_hthread, 4000);  
		if ( rc !=  WAIT_OBJECT_0) {
			ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "Thread NOT ended [code=%d]", rc);
//			ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "Thread NOT ended [code=%d], now Terminate Process", rc);
//			TerminateProcess(m_hthread, 1);
		} 
		GetExitCodeProcess(m_hthread, &rc);
		ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "Thread ended [exit code=%d], now closing handle", rc);
		rc = CloseHandle(m_hthread);
		ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "Closing handle closed [%d]", rc);


		m_hthread = NULL;
	}
#else
	int die_wait = 0;

	if (m_bThreadDone) {
		if (m_pthread != 0) {
			was_active = true;
			pthread_join(m_pthread, NULL);
			m_pthread = 0;
		}
		return;
	}
	if (m_pthread != 0) {
		was_active = true;
		m_bThreadRunning = false;
		while ((!m_bThreadDone) && (die_wait++ < 300)) {
			usleep(10000);
		}
		if (die_wait >= 300) {
			if (pthread_cancel(m_pthread)) {
				m_pthread = 0;
				ThreadLog(THREAD_LOG_WARNING, "Impossibile eliminare un Thread");
				return;
			}
		}
		pthread_join(m_pthread, NULL);
	}
	m_pthread = 0;
#endif
	m_bThreadRunning = false;
	m_bThreadDone = true;
	
	if (was_active) {
		ThreadLog(THREAD_LOG_DEBUG, "Thread eliminato");
	}
}

bool CEngThread::StartThread()
{
	m_bThreadRunning = true;
	m_bThreadDone = false;
	m_thread_pid = 0;
	int err = 0;
#ifdef _WIN32
	m_hthread = CreateThread(NULL, 0, StaticThreadCallback,
		(void *)this, NULL, &m_thread_pid);
	if (m_hthread == NULL) {
		err = -1;
		ThreadLog(THREAD_LOG_ERR, "Impossibile creare un thread: %s", strerror(errno));
	}
#else
	err = pthread_create(&m_pthread, NULL, StaticThreadCallback, this);
	if (err == 0) {
		
		int die_wait = 0;
		while ( (m_thread_pid == 0) && (die_wait++ < 30) ) {
			usleep(100);
		}
	}
#endif
	if (err != 0) {
		ThreadLog(THREAD_LOG_ERR, "Impossibile creare un thread: %s", strerror(errno));
		m_bThreadRunning = false;
		m_bThreadDone = true;
		return false;
	}
	ThreadLog(THREAD_LOG_DEBUG, "Thread %d creato con successo", m_thread_pid);
	return true;
}


void CEngThread::ThreadLog(int level, const char fmt[], ...)
{
	if (m_log_func == NULL) {
		return;
	}
	char tmp_logmsg[1024], log_msg[1024];
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(tmp_logmsg, 1024, fmt, ap);
	va_end(ap);
	
	snprintf(log_msg, 1024, "%s %d: %s", m_class_name, GetPid(), tmp_logmsg);
	
	
	(m_log_func)(level, m_log_func_handler, log_msg);
}


void CEngThread::SetThreadLogFunction(eng_thread_log_func_t func, void* handler)
{
	m_log_func = func;
	m_log_func_handler = handler;
}









