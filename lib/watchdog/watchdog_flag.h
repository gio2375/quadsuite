

#ifndef WATCHDOG_FLAG_H
#define WATCHDOG_FLAG_H

#include "watchdog.h"


class CWatchDogFlag : public CWatchDog {
public:
	CWatchDogFlag(int wd_id, int timeout, wd_error_function_t func);
	virtual ~CWatchDogFlag();

	friend class CWatchDogFlagClient; 

protected:
	
	void WaitCheck(unsigned int millisec);
	
	bool OnInit() { return true; };
	void OnTerminate() {};
};


class CWatchDogFlagClient : public CWatchDogClient {
	CWatchDogFlag *m_pWD;
public:
	CWatchDogFlagClient(CWatchDogFlag *pWD);

	bool SendCheck();
};

#endif 


