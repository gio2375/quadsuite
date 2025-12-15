//#pragma once
#if !defined(CUNITINFOTHREAD)
#define CUNITINFOTHREAD

#include <stdlib.h>
#include <stdarg.h>
#include <eng_thread.h>
#include <eng_log.h>
//using namespace std;
class CQuadManager;

class CUnitinfoThread : public CEngThread
{
public:
	CUnitinfoThread(CEngLog *pLogger, int loopSecs, int startDelay);

	~CUnitinfoThread(void);

	bool Init();
	bool IsStarted(){return m_bStarted;};

	void Destroy(bool bImmediate = false);

protected:	
	int WorkerThread();

private:
	int m_loopSecs;
	int m_startDelay;
	bool m_bStarted;
};

#endif
