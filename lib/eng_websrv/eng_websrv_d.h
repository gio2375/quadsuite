


#if !defined(ENG_WEBSRV_D)
#define ENG_WEBSRV_D

#include <stdarg.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif


#include "eng_websrv_lib.h"





class CEngWebSrvD
{
public:
	
	CEngWebSrvD(void);
	
	virtual ~CEngWebSrvD(void);
	
	bool Start(int nWebPort);
	
	void Stop();
	
	bool IsActive();
	
	int GetWebPort() { return m_nWebPort; };
	
	void SetWatchDogFlag(bool val) {m_bWatchDogFlag = val; };
	
	bool GetWatchDogFlag() {return m_bWatchDogFlag; };

protected:
	
	virtual bool ProcessConnection(CEngWebSrvConnection* pConn) = 0;
	
	
	
	void Log(int level, const char fmt[], ...) {};

private:
	
#ifdef _WIN32
	static DWORD WINAPI ThreadCallback(void *param);	
#else
	static void *ThreadCallback(void *param);
#endif
	
	int ThreadMain();

private:
	
	int m_nWebPort;
	
	bool m_bThreadRunning;
	
	bool m_bThreadDone;
	
#ifdef _WIN32
	HANDLE m_hThread;
#else
	pthread_t m_pthread;
#endif
	
	
	
	bool m_bWatchDogFlag;
};


#endif 
