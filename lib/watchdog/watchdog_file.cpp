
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
#include <sys/stat.h>


#include "watchdog_file.h"



CWatchDogFile::CWatchDogFile(int wd_id, int timeout, wd_error_function_t func, char *filename) :
	CWatchDog(wd_id, timeout, func)
{
	strcpy(m_filename, filename);
}

CWatchDogFile::~CWatchDogFile()
{
	Stop();
}

void CWatchDogFile::WaitCheck(unsigned int millisec)
{
	if (millisec > 0) {
		usleep(millisec * 1000);
	}
	
	struct stat filestatus;
	if (stat(m_filename, &filestatus) == 0) {
		
		
		SetChecked();
		
		_unlink(m_filename);
	}
}


CWatchDogFileClient::CWatchDogFileClient(char* filename)
{
	strcpy(m_filename, filename);
}

bool CWatchDogFileClient::SendCheck()
{
	bool ret = false;
	FILE* fp = fopen(m_filename, "w");
	if (fp != NULL) {
		fclose(fp);
		ret = true;
	}

	return ret;
}

