

#include "wd_thread.h"

static int rc = 0;

CWatchDogThread::CWatchDogThread() :
#ifdef _WIN32
				m_hthread(NULL),	
#else
                m_pthread(0),
#endif
                m_thread_running(false),
                m_thread_done(true),
                m_thread_pid(0)
{
}

CWatchDogThread::~CWatchDogThread()
{
}



#ifdef _WIN32
DWORD WINAPI CWatchDogThread::thread_callback(void* data)
{
	CWatchDogThread *pThread = static_cast < CWatchDogThread * >(data);
	return pThread->thread_main();
}
#else
void* CWatchDogThread::thread_callback(void* data)
{
	CWatchDogThread *pThread = static_cast < CWatchDogThread * >(data);
	pThread->m_thread_pid = (int)getpid();
	rc = pThread->thread_main();
	return (void*)(&rc);
}
#endif

int CWatchDogThread::thread_main()
{
	try {
		do_thread_init();
		worker_thread();
		do_thread_terminate();
	}
	catch(...) {
		return 1;
	}
	m_thread_done = true;
	m_thread_running = false;
	return (0);
}

void CWatchDogThread::terminate_thread()
{
#ifdef _WIN32
	m_thread_running = false;
	if (m_hthread != NULL) {
		WaitForSingleObject(m_hthread, 4000);
		m_hthread = NULL;
	}
	return;
#else
	int die_wait = 0;

	if (m_thread_done) {
		if (m_pthread != 0) {
			pthread_join(m_pthread, NULL);
			m_pthread = 0;
		}
		return;
	}
	m_thread_running = false;
	while ((!m_thread_done) && (die_wait++ < 300)) {
		usleep(10000);
	}
	if (die_wait >= 300) {
		if (pthread_cancel(m_pthread)) {
			m_pthread = 0;
			return;
		}
	}
	pthread_join(m_pthread, NULL);
	m_pthread = 0;
#endif
}

bool CWatchDogThread::start_thread()
{
	m_thread_running = true;
	m_thread_done = false;
	int err = 0;
#ifdef _WIN32
	m_hthread = CreateThread(NULL, 0, thread_callback,
		(void *)this, NULL, &m_thread_pid);
	if (m_hthread == NULL) {
		err = -1;
	}
#else
	err = pthread_create(&m_pthread, NULL, thread_callback, this);
#endif
	if (err != 0) {
		m_thread_running = false;
		m_thread_done = true;
		return false;
	}
	return true;
}

