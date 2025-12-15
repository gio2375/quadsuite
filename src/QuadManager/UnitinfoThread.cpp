#include "UnitinfoThread.h"
//#include "CQuadManager.h"

#ifdef _WIN32
#define msleep(a) Sleep(a)
#else
#define msleep(a) usleep(a * 1000)
#endif

static void my_log_function(int level, void* h, const char* message)
{
	CEngLog* pLogger = (CEngLog*)h;
	if (pLogger != NULL) {
		pLogger->LogMessage(level, message);
	}
}

CUnitinfoThread::CUnitinfoThread(CEngLog *pLogger, int loopSecs, int startDelay)
{
	strcpy(m_class_name, "UnitinfoThread");
	eng_thread_log_func_t func = my_log_function;
	CEngThread::SetThreadLogFunction(func, pLogger);

	m_loopSecs = loopSecs;
	m_startDelay = startDelay;
	m_bStarted = false;

	if (!Init()){
		ThreadLog(THREAD_LOG_WARNING, "Impossibile avviare il thread per gestire le unitinfo");
	}
}

CUnitinfoThread::~CUnitinfoThread(void)
{
	Destroy(true);
}

bool CUnitinfoThread::Init()
{

	
	if ( !StartThread() ) {
		return false;
	}
	m_bStarted = true;
	return true;
}

void CUnitinfoThread::Destroy(bool bImmediate)
{
	if ( !IsRunning() ) {
		return;
	}

	ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "stopping thread [%d] ..", GetPid());
	StopThread();
	ThreadLog(THREAD_LOG_DEBUG_PARANOIC, "thread stopped");
	
}

int CUnitinfoThread::WorkerThread()
{
	int rc = -1;
	int i=0;
	int max = m_startDelay * 10;

	if(m_startDelay > 0){
		while ( IsRunning() && (i < max) ) {
			msleep(100);
			i++;
		}
	}


	ThreadLog(THREAD_LOG_TRACE, "WorkerThread: Inizio del loop Unitinfo");
	i=0;
	max = m_loopSecs * 10;

	while ( IsRunning() ) {
		if ( i < max ) {
			msleep(100);
			i++;
			continue;
		}
		//si fa la unitinfo
		rc = 0;
		i = 0;
	}
	
	ThreadLog(THREAD_LOG_TRACE, "Si esce dal thread Unitinfo");

	


	
	return rc;
}

