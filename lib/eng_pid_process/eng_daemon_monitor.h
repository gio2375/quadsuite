#ifndef _ENG_DAEMON_MONITOR_H_
#define _ENG_DAEMON_MONITOR_H_


class CEngDaemonMonitor
{
protected:
	
	int m_program_pid;
	
	int m_child_pid;

	
	bool m_bStop;
	
	int m_nSuspectRestartCounter;
	
	int m_nMaxNumSuspectRestart;
	
	
	int m_nMinRestartInterval;
	
	int m_nMsecWaitAfterCrash;
	
	
	char m_sProgramName[1024];
	
	bool m_bVerbose;
	
public:
	CEngDaemonMonitor();
	virtual ~CEngDaemonMonitor();
	
	int DoDaemon();
	
	void SetStopFlag(bool val) { 
		m_bStop = val; 
		SetStopFlagInternal(val);
	};
	
	void SetProgramName(const char* program_name) { strncpy(m_sProgramName, program_name, 1024); };
	
	bool SavePidFile(const char* program_name = NULL);
	
	bool CheckPreviousInstance(const char* program_name, const char* argv0 = NULL);
	
	void DeletePidFile(const char* program_name = NULL);
	
	int GetPid() { return m_program_pid; };
	
	int GetChildPid() { return m_child_pid; };
	
	void SetVerbose() { m_bVerbose = true; };
	
	void SetMsecWaitAfterCrash(int msec) { m_nMsecWaitAfterCrash = msec; };
	
protected:
	
	virtual int DaemonMain() = 0;
	
	void SetStopFlagInternal(bool val) {} ;
	
	bool BuildPidFileName(const char* program_name, char* pid_file, int max_size);
};

#endif 



