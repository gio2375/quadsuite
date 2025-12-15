
#ifndef WATCHDOG_THREAD_H
#define	WATCHDOG_THREAD_H

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/resource.h>
#endif

class CWatchDogThread
{
private:
#ifdef _WIN32
	HANDLE m_hthread;
	DWORD m_thread_pid;
#else
	pthread_t m_pthread;
	pid_t m_thread_pid;
#endif
	bool m_thread_running;
	bool m_thread_done;

public:
	CWatchDogThread();
	virtual ~CWatchDogThread();

protected:
	void terminate_thread();
	bool thread_running() { return m_thread_running; };
	bool start_thread();

#ifdef _WIN32
	
	void join(int millisec = 3000) { WaitForSingleObject(m_hthread, millisec); }
	DWORD pid() const { return m_thread_pid; }
#else
	void join() { pthread_join(m_pthread, NULL); }
	pid_t pid() const { return m_thread_pid; }
#endif

protected:
	virtual void worker_thread() = 0;
	virtual void do_thread_init() = 0;
	virtual void do_thread_terminate() = 0;

private:
#ifdef _WIN32
	static DWORD WINAPI thread_callback(void *param);	
#else
	static void *thread_callback(void *param);
#endif
	int thread_main();
};

#endif 
