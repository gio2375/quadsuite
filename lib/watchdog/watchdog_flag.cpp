
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#define usleep(t) Sleep(t/1000)
#else
#include <unistd.h>
#endif

#include "watchdog_flag.h"



CWatchDogFlag::CWatchDogFlag(int wd_id, int timeout, wd_error_function_t func) :
	CWatchDog(wd_id, timeout, func)
{
}

CWatchDogFlag::~CWatchDogFlag()
{
	Stop();
}

void CWatchDogFlag::WaitCheck(unsigned int millisec)
{
	if (millisec > 0) {
		usleep(millisec * 1000);
	}
}

CWatchDogFlagClient::CWatchDogFlagClient(CWatchDogFlag *pWD) :
	m_pWD(pWD)
{
}

bool CWatchDogFlagClient::SendCheck()
{
	if (m_pWD == NULL) {
		return false;
	}
	m_pWD->SetChecked();
	return true;
}

