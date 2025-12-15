#ifndef _ENG_THREAD_SYNC_H_
#define _ENG_THREAD_SYNC_H_


#ifdef _WIN32


#define USE_WIN32_THREADS
#endif


#ifdef USE_WIN32_THREADS
#include <windows.h>
#else 
#include <time.h>
#include <pthread.h>
#endif 

#ifdef _WIN32
#include <sys/timeb.h>
#else
#include <sys/time.h>
#endif



class CEngThreadMutex {
#ifdef USE_WIN32_THREADS
	HANDLE m_mutex;
#else
	pthread_mutex_t m_mutex;
#endif

public:

	
	CEngThreadMutex() {
#ifdef USE_WIN32_THREADS
		m_mutex = CreateMutex(NULL, FALSE, NULL);
#else
		pthread_mutex_init(&m_mutex, NULL);
#endif
	}

	
	~CEngThreadMutex() {
#ifdef USE_WIN32_THREADS
		CloseHandle(m_mutex);
		m_mutex = NULL;
#else
		pthread_mutex_destroy(&m_mutex);
#endif
	}

	
	void Lock()	{
#ifdef USE_WIN32_THREADS
		WaitForSingleObject(m_mutex, INFINITE);
#else
		pthread_mutex_lock(&m_mutex);
#endif
	}

	
	void Unlock() {
#ifdef USE_WIN32_THREADS
		ReleaseMutex(m_mutex);
#else
		pthread_mutex_unlock(&m_mutex);
#endif
	}
};



class CEngThreadSyncEvent {
#ifdef USE_WIN32_THREADS
	HANDLE m_condition;
#else
	pthread_cond_t m_condition;
	pthread_mutex_t m_mutex;
#endif
	bool m_bWaiting;

public:
	
	CEngThreadSyncEvent() {
#ifdef USE_WIN32_THREADS
		m_condition = CreateEvent(NULL, FALSE, FALSE, NULL);
#else
		pthread_cond_init(&m_condition, NULL);
		pthread_mutex_init(&m_mutex, NULL);
#endif
		m_bWaiting = false;
	}

	
	~CEngThreadSyncEvent() {
#ifdef USE_WIN32_THREADS
		CloseHandle(m_condition);
#else
		pthread_cond_destroy(&m_condition);
		pthread_mutex_destroy(&m_mutex);
#endif
	}

	
	void Set() {
		if ( !m_bWaiting ) {
			return;
		}
#ifdef USE_WIN32_THREADS
		
		PulseEvent(m_condition);
#else
		pthread_cond_signal(&m_condition);
#endif
	}

	
	bool Wait(int msec) {
#ifdef USE_WIN32_THREADS
		DWORD rc;
		m_bWaiting = true;
		if (msec > 0) {
			rc = WaitForSingleObject(m_condition, msec);
		} else {
			rc = WaitForSingleObject(m_condition, INFINITE);
		}
		if (rc != WAIT_OBJECT_0) {
			return false;
		}
		ResetEvent(m_condition);
		m_bWaiting = false;
		return true;
#else 
		unsigned int current_sec, current_usec;
		struct timespec end_wait;
		unsigned int end_sec, end_usec;
		
		get_current_time(&current_sec, &current_usec);
		
		end_sec = current_sec + (msec / 1000);
		end_usec = current_usec + (msec % 1000);
		if (end_usec > 1000000) {
			end_sec += (end_usec / 1000000);
			end_usec = (end_usec % 1000000);
		}
		end_wait.tv_sec = end_sec;
		end_wait.tv_nsec = end_usec * 1000;
		m_bWaiting = true;
		int rc = pthread_cond_timedwait(&m_condition, &m_mutex, &end_wait);
		m_bWaiting = false;
		return (rc == 0);
#endif 
	}

private:
	static void get_current_time(unsigned int *sec, unsigned int *usec) {
#ifdef _WIN32
		struct _timeb temp;
		_ftime(&temp);
		*sec = (unsigned int)temp.time;
		*usec = (unsigned int)(temp.millitm * 1000);
#else 
		struct timeval temp;
		gettimeofday(&temp, NULL);
		*sec = temp.tv_sec;
		*usec = temp.tv_usec;
#endif 
	}

};


#endif  


