#ifndef CENPIDPROCESS_H
#define CENPIDPROCESS_H

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>
#include <signal.h>

#ifndef _WIN32
#include <unistd.h>
#else
#include <windows.h>
#endif

#define IS_ALIVE   0
#define IS_RESTART 1
#define IS_DOWN    2

#define ENPIDPROCESS_VERSION "1.1.4"


typedef void (*eng_thread_log_func_t)(int loglevel, 
										   void* pLogHandler,
										   const char *message);


class CEnPidProcess {
	eng_thread_log_func_t m_log_func;
	void* m_log_func_handler;

public:
	static const int MAX_NUM_ARGS = 1024;
public:
	CEnPidProcess();
	~CEnPidProcess();
	
	bool IsAlive();
	
	bool Init(const char *cmd, bool isShell=false, bool isChild=false);
	
	bool Init(int argc, char *argv[]);
	
	bool ClearArgument();
	
	bool Stop();
	
	bool Start();
	
	bool Reset();
	
	int Respawn(int sleepBeforeRestart = 0);
	
	int GetPid(){return m_pid;};
	
	int GetThreadID(){return m_dwThreadID;};
	
	int GetArgC(){return m_argc;};
	
	char** GetArgV(){return m_argv;};
	
	char* GetArgVIndex(int index){return m_argv[index];};
	
	int GetPriority() { return m_nPriority; };
	
	time_t GetTimeStart() { return m_timeStart; };
	
	void GetCommandLine(char *cmdLine) { strcpy(cmdLine, m_cmdLine); };
#ifdef _WIN32
	
	PROCESS_INFORMATION GetProcessInfo(){ return m_pinfo; };
#endif 
	
	bool WaitProcess(int timeout, int step = 1);
	
	void SetDesideredPriority(int priority) { m_nPriority = priority; };
	
	unsigned int GetRetCode() { return m_nRetCode; };
	
	bool BuildCommandLine(char* cmd, int size);
	
	int GetUptime();
	CEnPidProcess& operator = (CEnPidProcess &process);

	void SetProcessLogFunction(eng_thread_log_func_t func, void* handler);
	void SetDesktopProcess(bool isDesktop){m_bIsDesktop=isDesktop;};

public:
	static int ExecProcess(const char* sCmdline, int timeout = -1);

protected:
	void ProcessLog(int level, const char fmt[], ...);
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



	int m_pid;
	DWORD m_dwThreadID;
	
	char *m_argv[MAX_NUM_ARGS];
	int m_argc;

	bool m_bIsShell;
	bool m_bIsChild;
	bool m_bIsDesktop;
	
	char m_cmdLine[8192];
#ifdef _WIN32
	PROCESS_INFORMATION m_pinfo;
#endif
	
	int m_nPriority;
	
	unsigned int m_nRetCode;
	
	time_t m_timeStart;
#ifndef _WIN32
	
	
#endif
};

#endif

