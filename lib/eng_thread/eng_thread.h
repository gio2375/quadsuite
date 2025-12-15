#ifndef _ENG_THREAD_H_
#define	_ENG_THREAD_H_

#include <stdarg.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/resource.h>
#endif




typedef void (*eng_thread_log_func_t)(int loglevel, 
										   void* pLogHandler,
										   const char *message);


class CEngThread
{
#ifdef _WIN32
	HANDLE m_hthread;
	DWORD m_thread_pid;
#else
	pthread_t m_pthread;
	pid_t m_thread_pid;
#endif
	bool m_bThreadRunning;
	bool m_bThreadDone;
	
	
	eng_thread_log_func_t m_log_func;
	void* m_log_func_handler;
	
protected:
	
	char m_class_name[256];

protected:
	
	static const int THREAD_LOG_EMERG = 0;
	static const int THREAD_LOG_ALERT = 1;
	static const int THREAD_LOG_CRIT = 2;
	static const int THREAD_LOG_ERR = 3;
	static const int THREAD_LOG_WARNING = 4;
	static const int THREAD_LOG_NOTICE	= 5;
	static const int THREAD_LOG_INFO = 6;
	static const int THREAD_LOG_DEBUG = 7;
	static const int THREAD_LOG_TRACE = 8;
	static const int THREAD_LOG_VERBOSE = 9;
	static const int THREAD_LOG_DEBUG_PARANOIC	= 10;


public:
	
	CEngThread();
	
	virtual ~CEngThread();
	
	bool StartThread();
	
	void StopThread();
	
	bool IsRunning() { return m_bThreadRunning; };
	
	bool IsStopped() { return (!m_bThreadRunning && m_bThreadDone); };
	
#ifdef _WIN32
	DWORD GetPid() const { return m_thread_pid; }
#else
	pid_t GetPid() const { return m_thread_pid; }
#endif

	
	void SetThreadLogFunction(eng_thread_log_func_t func, void* handler);

protected:
	
#ifdef _WIN32
	void Join(int millisec = 3000) { WaitForSingleObject(m_hthread, millisec); }
#else
	void Join() { pthread_join(m_pthread, NULL); }
#endif

	
	virtual int WorkerThread() = 0;
	
	virtual void BeforeWorkerThread() {};
	
	virtual void AfterWorkerThread() {};
	
	void ThreadLog(int level, const char fmt[], ...);

public:
	
	static char* GetVersion();

private:
#ifdef _WIN32
	static DWORD WINAPI StaticThreadCallback(void *param);	
#else
	static void *StaticThreadCallback(void *param);
#endif
	int ThreadMain();
};

#endif 
