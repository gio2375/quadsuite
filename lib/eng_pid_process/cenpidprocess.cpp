#include <sys/types.h>
#include <signal.h>
#include <sys/types.h>
#include <time.h>
#ifndef _WIN32
#include <sys/wait.h>
#include <sys/time.h>
#include <errno.h>
#endif
#include <stdlib.h>
#include <string.h>
#include <stdio.h>


#include "cenpidprocess.h"

#define RET_CODE_ERROR 0xffffffff


#ifndef _WIN32

static int tv_diff_millisec(struct timeval t1, struct timeval t2)
{
	int t1_millisec = (int)( (long long)t1.tv_sec * 1000 + t1.tv_usec / 1000 );
	int t2_millisec = (int)( (long long)t2.tv_sec * 1000 + t2.tv_usec / 1000 );
	return (t1_millisec - t2_millisec);
}
#endif

static char* my_strdup(const char* str)
{
	char* ret;
	int size = (int)strlen(str) + 5;
	ret = (char*)calloc(size, 1);
	if (ret == NULL) {
		return ret;
	}
	strcpy(ret, str);
	return ret;
}

static char* my_tolower(const char* str)
{
	char* ret;
	int size = (int)strlen(str) + 5;
	ret = (char*)calloc(size, 1);
	if (ret == NULL) {
		return ret;
	}
	for(int i=0; i<(int)strlen(str); i++){
		ret[i] = tolower(str[i]);
	}
	return ret;
}


static void msleep(int msec)
{
#ifdef _WIN32
	Sleep(msec);
#else
	usleep(msec * 1000);
#endif
}


#ifdef _WIN32
static DWORD GetWin32Priority(int priority)
{
	DWORD flag;
	if (priority < -15) {
		flag = REALTIME_PRIORITY_CLASS;
	} else if (priority < -10) {
		flag = HIGH_PRIORITY_CLASS; 
	} else if (priority < -5) {
		flag = ABOVE_NORMAL_PRIORITY_CLASS;
	} else if (priority < 5) {
		flag = NORMAL_PRIORITY_CLASS;
	} else if (priority < 15) {
		flag = BELOW_NORMAL_PRIORITY_CLASS;
	} else {
		flag = IDLE_PRIORITY_CLASS;
	}
	return flag;
}
#endif



int CEnPidProcess::ExecProcess(const char* sCmdline, int timeout)
{
	CEnPidProcess proc;
	
	if ( !proc.Init(sCmdline) ) {
		return -1;
	}
	if ( !proc.Start() ) {
		return -1;
	}
	
	if (timeout > 0) {
		if ( !proc.WaitProcess(timeout) ) {
			return -1;
		}
		return proc.GetRetCode();
	}
	while (true) {
		if (proc.WaitProcess(timeout)) {
			break;
		}
	}
	return proc.GetRetCode();
}


CEnPidProcess::CEnPidProcess():
m_log_func(NULL),
m_log_func_handler(NULL)
{
	m_pid = -1;
	m_argc = 0;
	memset(&m_argv[0], 0, sizeof(m_argv) );
	m_nRetCode = RET_CODE_ERROR;
	strcpy(m_cmdLine, "");
	m_timeStart = 0;
	m_bIsShell=false;
	m_bIsChild=false;
	m_bIsDesktop=false;
	m_dwThreadID = -1;
}

CEnPidProcess::~CEnPidProcess()
{
	Stop();
	m_nRetCode = RET_CODE_ERROR;
	ClearArgument();
}


bool CEnPidProcess::IsAlive()
{
	if (m_pid < 0){
		return false;
	}
	bool b_ok = true;
#ifndef _WIN32
	int rc;
	pid_t ret_pid = waitpid(m_pid, &rc, WNOHANG | WUNTRACED);
	
	if (ret_pid < 0) {
		b_ok = false;
	}
	if (ret_pid == m_pid) {
		b_ok = false;
		if ( WIFSIGNALED(rc) ) {
			
		}
	} else if ( WIFSTOPPED(rc) ) {
		
		b_ok = false;
	}
	if (!b_ok) {
		
		if ( WIFEXITED(rc) ) {
			m_nRetCode = WEXITSTATUS(rc);
			
		} else {
			
		}
	}
#else
//	b_ok = (WaitForSingleObject(m_pinfo.hProcess, 1) ==  WAIT_TIMEOUT);
	DWORD rc;
	DWORD pid = m_pinfo.dwProcessId;
	if(GetExitCodeProcess(m_pinfo.hProcess, &rc)){
		if(	rc==STILL_ACTIVE ){
/*
			HANDLE hProcess = OpenProcess( PROCESS_QUERY_INFORMATION, FALSE, pid );
			if( hProcess == NULL ){
				ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "OpenProcess of %d returns NULL", pid);
			}else{
				ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "OpenProcess of %d returns an HANDLE with pid=%d", pid, ::GetProcessId(hProcess));
				CloseHandle( hProcess );
			}
			DWORD PID = ::GetProcessId(m_pinfo.hProcess);
			ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "GetProcessId return %d: before %d and %d", PID, pid, m_pinfo.dwProcessId);
*/
			b_ok = true;
		}else{
			ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "GetExitCodeProcess return NOT ACTIVE [ret=0x%X]: try with WaitForSingleObject", rc);
			rc = WaitForSingleObject(m_pinfo.hProcess, 1);
			b_ok = (rc ==  WAIT_TIMEOUT);
		}
	}else{
		ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "GetExitCodeProcess failed [0x%X] : try with WaitForSingleObject", GetLastError());
		rc = WaitForSingleObject(m_pinfo.hProcess, 1);
		b_ok = (rc ==  WAIT_TIMEOUT);
	}
#endif
	if ( !b_ok ) {
//		ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "WaitForSingleObject failed [ret=%d]: now stop process", b_ok);
		ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "WaitForSingleObject failed [0x%X] : now stop process", rc);
		Stop();
	}
	return b_ok;
}


bool CEnPidProcess::Init(const char *cmd, bool isShell, bool isChild)
{
	int offset_index;
	char cmd_tmp[8192];
	char* cp;

	m_bIsShell = isShell;
	m_bIsChild = isChild;

	
	if (cmd == NULL){
		return false;
	}
	if ( ((int)strlen(cmd) <= 0) || (strlen(cmd) >= 8192) ) {
		return false;
	}
	strcpy(cmd_tmp, cmd);
	
	if (!Reset()){
		return false;
	}

	m_argc = 0;
	offset_index = 0;
	
	while ( (cmd_tmp[offset_index] == ' ') && (offset_index < (int)strlen(cmd_tmp)) ) {
		offset_index++;
	}
	
	while(offset_index < (int) strlen(cmd_tmp)){
		char arg[8192];
		int arg_size;
		char* offset = &cmd_tmp[offset_index];
		
		cp = strchr(offset, ' ');
		if (cp == NULL) {
			
			
			
			arg_size = (int)strlen(cmd_tmp) - offset_index;
		} else {
			
			
			arg_size = (int)(cp - offset);
		}
		if (arg_size == 0){
			break;
		}
		
		offset_index += arg_size;
		
		while ( (cmd_tmp[offset_index] == ' ') && (offset_index < (int)strlen(cmd_tmp)) ) {
			offset_index++;
		}
		
		strncpy(arg, offset, arg_size);
		arg[arg_size] = 0;
		m_argv[m_argc] = my_strdup(arg);
		
		
		m_argc++;
	}
	

	
	m_nPriority = 0;
	
	strcpy(m_cmdLine, cmd);

	
	m_nRetCode = RET_CODE_ERROR;

	return true;
}


bool CEnPidProcess::Init(int argc, char *argv[])
{
	
	if ((argc <= 0) || (argc > MAX_NUM_ARGS)) {
		return false;
	}
	int i;
	
	for (i=0;i<argc;i++) {
		
		if ((argv[i]==NULL) ||
			((int)strlen(argv[i]) <= 0) || 
			((int)strlen(argv[i]) >= 1024)) {
			return false;
		}
	}
	
	if (!Reset()){
		return false;
	}
	m_argc = argc;
	strcpy(m_cmdLine, "");
	for (i=0;i<m_argc;i++) {
		m_argv[i] = my_strdup(argv[i]);
		
		sprintf(m_cmdLine, "%s %s", m_cmdLine, m_argv[i]);
		
	}
	
	m_nPriority = 0;
	
	m_nRetCode = RET_CODE_ERROR;
	return true;
}



bool CEnPidProcess::ClearArgument()
{
	int i;
	for (i = 0; i < MAX_NUM_ARGS; i++){
		if (m_argv[i] != NULL){
			free(m_argv[i]);
			m_argv[i] = NULL;
		}
	}

	strcpy(m_cmdLine, "");
	return true;
}


bool CEnPidProcess::Start()
{
	if ( IsAlive() ) {
		ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "starting skipped: is alive");
		return true;
	}

	if (m_argc <= 0){ 
		if (m_pid < 0){ 
			ProcessLog(THREAD_LOG_TRACE, "starting skipped: none arguments and pid found");
			return false;
		}
		ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "starting skipped: none arguments found");
		return true;
	}
#ifndef _WIN32
	

	pid_t temp_pid;
	temp_pid = fork();
	if (temp_pid == 0) {
		
		if (execv(m_argv[0], m_argv) < 0) {
			
			exit(1);
		}
	}

	
	if (temp_pid <= 0) {
		
		return false;
	}
	m_pid = temp_pid;
#else

/*
	char *cmd_tmp = my_tolower(m_cmdLine);
	bool isShell = (cmd_tmp != NULL)&&(strstr(cmd_tmp, ".bat") != NULL);
	if (cmd_tmp != NULL){
		free(cmd_tmp);
		cmd_tmp = NULL;
	}
*/
	m_dwThreadID = GetCurrentThreadId();
	ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "starting process..");
	if(m_bIsShell){
		SHELLEXECUTEINFO ShExecInfo = {0};
		ShExecInfo.cbSize = sizeof(SHELLEXECUTEINFO);
		ShExecInfo.fMask = SEE_MASK_NOCLOSEPROCESS;
		ShExecInfo.hwnd = NULL;
		ShExecInfo.lpVerb = NULL;
		ShExecInfo.lpFile = m_cmdLine;      
		ShExecInfo.lpParameters = NULL;   
		ShExecInfo.lpDirectory = NULL;
		ShExecInfo.nShow = SW_HIDE;
		ShExecInfo.hInstApp = NULL; 
		if(!ShellExecuteEx(&ShExecInfo)){
			ProcessLog(THREAD_LOG_TRACE, "starting shell FAILED [ret=0x%X]", GetLastError());
			return false;
		}

		m_pid = GetProcessId(ShExecInfo.hProcess); // retrieve PID
		m_pinfo.hProcess = ShExecInfo.hProcess;
		m_pinfo.hThread = NULL;
		ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "started shell [pid=%d]", m_pid);

	}else{
		DWORD dwPriorityFlag = GetWin32Priority(m_nPriority);
	
		STARTUPINFO startinfo;
		memset(&startinfo, 0, sizeof(startinfo));
		startinfo.cb = sizeof(STARTUPINFO);
		startinfo.lpDesktop = NULL;
		if(m_bIsDesktop){
			startinfo.dwFlags = dwPriorityFlag;
		}else{
			startinfo.dwFlags = STARTF_USESHOWWINDOW | dwPriorityFlag;
			startinfo.wShowWindow = SW_HIDE;
		}
		if(m_bIsChild){
			startinfo.hStdInput = NULL;
			startinfo.hStdOutput = NULL;
			startinfo.hStdError = NULL;

			if (!::CreateProcess(NULL, m_cmdLine, NULL, NULL, TRUE,
				0, NULL, NULL,
				&startinfo, &m_pinfo) ) {
				ProcessLog(THREAD_LOG_TRACE, "starting child process FAILED [ret=0x%X]", GetLastError());
				return false;
			}	
			m_pid = m_pinfo.dwProcessId;
			ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "started child process [pid=%d]", m_pid);
		}else{
			if (!::CreateProcess(NULL, m_cmdLine, NULL, NULL, FALSE,
				DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP  , NULL, NULL,
				&startinfo, &m_pinfo) ) {
				ProcessLog(THREAD_LOG_TRACE, "starting process FAILED [ret=0x%X]", GetLastError());
				return false;
			}		
			m_pid = m_pinfo.dwProcessId;
			ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "started process [pid=%d][isDesktop=%d]", m_pid, m_bIsDesktop);
		}




			
	}


	

#endif
	m_timeStart = time(NULL);

	return true;
}


bool CEnPidProcess::Stop()
{
	if (m_pid >= 0){
#ifndef _WIN32
		int rc, res;
		res = kill(m_pid, SIGTERM);
		if (res == -1) {
			kill(m_pid, SIGKILL);
		}
		
		
		waitpid(m_pid, &rc, 0);
		if (m_nRetCode == RET_CODE_ERROR) {
			if (WIFEXITED(rc)) {
				if (m_nRetCode != RET_CODE_ERROR) {
					m_nRetCode = WEXITSTATUS(rc);
				}
			}
		}
#else
		ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "terminating process ..");
		DWORD rc = TerminateProcess(m_pinfo.hProcess, 1);
/*
		ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "sending CTRL_C_EVENT ..");
		GenerateConsoleCtrlEvent(CTRL_C_EVENT, m_pid);
//		ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "sending CTRL_BREAK_EVENT ..");
//		GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, m_pid);

//		DWORD rc = WaitForSingleObject(m_pinfo.hProcess, 1000);  
		DWORD rc = WaitForSingleObject(m_pinfo.hProcess, 50);  
		if ( rc !=  WAIT_OBJECT_0) {
			ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "process NOT ended [code=%d], now Terminate Process", rc);
			TerminateProcess(m_pinfo.hProcess, 1);
		}
*/
		GetExitCodeProcess(m_pinfo.hProcess, &rc);
		m_nRetCode = rc;
		ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "process ended [exit code=%d], now closing handle", rc);

		CloseHandle(m_pinfo.hProcess);
		CloseHandle(m_pinfo.hThread);
#endif
		m_pid = -1;
	}
	return true;
}



bool CEnPidProcess::Reset()
{
	Stop();
	ClearArgument();
	m_nRetCode = 0;
	return true;
}


int CEnPidProcess::Respawn(int sleepBeforeRestart)
{
	if (IsAlive()){
		return IS_ALIVE;
	}
	if (sleepBeforeRestart > 0) {
		msleep(sleepBeforeRestart);
	}
	int oldpid = m_pid;
	if (Start()){
		ProcessLog(THREAD_LOG_DEBUG_PARANOIC, "process [old pid=%d] is down: restarted [pid=%d]", oldpid, m_pid);
		return IS_RESTART;
	}
	return IS_DOWN;
}


bool CEnPidProcess::WaitProcess(int timeout, int step)
{
	bool ret = false;
#ifndef _WIN32
	
	struct timeval start_tv, current_tv;
	gettimeofday(&start_tv, NULL);
	while (true) {
		
		usleep(step * 1000);
		
		if ( !IsAlive() ) {
			ret = true;
			Stop();
			break;
		}
		
		gettimeofday(&current_tv, NULL);
		int diff = tv_diff_millisec(current_tv, start_tv);
		if (diff >= timeout) {
			break;
		}
	}
#else
	
	DWORD rc = WaitForSingleObject(m_pinfo.hProcess, timeout);
	if (rc == WAIT_OBJECT_0) {
		Stop();
		ret = true;
	}
#endif
	return ret;
}




bool CEnPidProcess::BuildCommandLine(char* cmd, int size)
{
	int i;
	
	strcpy(cmd, "");
	for (i = 0; i < m_argc; i++) {
		if ( (strlen(cmd) + strlen(m_argv[i])) > (unsigned int)size ) {
			return false;
		}
		strcat(cmd, m_argv[i]);
		if (i != (m_argc-1)) {
			strcat(cmd, " ");
		}
	}
	return true;
}

int CEnPidProcess::GetUptime()
{
	if (m_timeStart == 0) {
		return 0;
	}
	time_t now = time(NULL);
	return (now - m_timeStart);
}

CEnPidProcess& CEnPidProcess::operator = (CEnPidProcess &process)
{
	int argc=0, i;
	char **process_argv=NULL;
	m_pid = process.GetPid();
	m_nPriority = process.GetPriority();
	m_nRetCode = process.GetRetCode();
	process.GetCommandLine(&m_cmdLine[8192]);
	process_argv = process.GetArgV();
	for (i=0; i<MAX_NUM_ARGS; i++) {
		m_argv[i] = process_argv[i];
	}
	m_argc = process.GetArgC();
	m_timeStart = process.GetTimeStart();
#ifdef _WIN32
	m_pinfo = process.GetProcessInfo();
#endif
	m_dwThreadID = process.GetThreadID();
	return (*this);	
}

void CEnPidProcess::ProcessLog(int level, const char fmt[], ...)
{
	if (m_log_func == NULL) {
		return;
	}
	char tmp_logmsg[1024], log_msg[1024];
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(tmp_logmsg, 1024, fmt, ap);
	va_end(ap);
	DWORD dwThreadID = GetCurrentThreadId();
	sprintf(log_msg, "CEnPidProcess (pid=%d)(thread=%d): %s", GetPid(), GetThreadID(), tmp_logmsg);
	
	
	(m_log_func)(level, m_log_func_handler, log_msg);
}


void CEnPidProcess::SetProcessLogFunction(eng_thread_log_func_t func, void* handler)
{
	m_log_func = func;
	m_log_func_handler = handler;
}