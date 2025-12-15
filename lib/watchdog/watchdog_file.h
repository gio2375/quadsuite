

#ifndef WATCHDOG_FILE_H
#define WATCHDOG_FILE_H

#include "watchdog.h"


class CWatchDogFile : public CWatchDog {
	char m_filename[1024];
public:
	CWatchDogFile(int wd_id, int timeout, wd_error_function_t func, char* filename);
	virtual ~CWatchDogFile();

protected:
	
	void WaitCheck(unsigned int millisec);
	
	bool OnInit() {return true; };
	void OnTerminate() {};
};


class CWatchDogFileClient : public CWatchDogClient{
	char m_filename[1024];
public:
	CWatchDogFileClient(char *filename);

	bool SendCheck();
};

#endif 


