#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>
#endif


#include "eng_daemon_monitor.h"






#ifdef _WIN32
#define PIDFILE_DIR "c:"
#define getpid _getpid
#define stat _stat
#define snprintf _snprintf
#else
#define PIDFILE_DIR "/var/run"
#endif




#define SAFE_DELETE(p) { if( p != 0 ) { delete p; p = 0; } }
#ifdef _WIN32
#define msleep(a) Sleep(a)
#else
#define msleep(a) usleep(a * 1000)
#endif

















CEngDaemonMonitor::CEngDaemonMonitor(void)
{
	m_bStop = false;
	m_bVerbose = false;
	m_nSuspectRestartCounter = 0;;
	m_nMaxNumSuspectRestart = 5;
	m_nMinRestartInterval = 10;
	m_program_pid = -1;
	m_child_pid = -1;
	strcpy(m_sProgramName, "");
	m_nMsecWaitAfterCrash = 0;
}

CEngDaemonMonitor::~CEngDaemonMonitor(void)
{
}

bool CEngDaemonMonitor::BuildPidFileName(const char* program_name, char* pid_file, int max_size)
{
	char prog_name[1024];
	
	if (program_name != NULL) {
		
		if ( strlen(program_name) == 0) {
			
			return false;
		}
		strncpy(prog_name, program_name, 1024);
	} else {
		
		if ( strlen(m_sProgramName) == 0) {
			
			return false;
		}
		strncpy(prog_name, m_sProgramName, 1024);
	}
	snprintf(pid_file, max_size, "%s/%s.pid", PIDFILE_DIR, prog_name);
	
	return true;
}

bool CEngDaemonMonitor::SavePidFile(const char* program_name)
{
	char pid_file[1024];
	FILE* fp;

	
	m_program_pid = getpid();
	
	if ( !BuildPidFileName(program_name, pid_file, 1024) ) {
		
		
		
		return false;
	}
	fp = fopen(pid_file, "w");
	if (fp == NULL) {
		
		return false;
	}
	if (m_child_pid <= 0) {
		
		fprintf(fp, "%d\n",	m_program_pid);
	} else {
		
		fprintf(fp, "%d %d\n",	m_program_pid, m_child_pid);
	}
	fclose(fp);

	
	return true;
}

void CEngDaemonMonitor::DeletePidFile(const char* program_name)
{
	char pid_file[1024];
	BuildPidFileName(program_name, pid_file, 1024);
	_unlink(pid_file);
}

bool CEngDaemonMonitor::CheckPreviousInstance(const char* program_name, const char* argv0)
{
#ifdef _WIN32
	
	return false;
#else
	char pid_file[1024], file_line[1024], cmdline_file[1024];
	FILE* fp;
	struct stat filestatus;
	char* cp;
	int new_pid;
	char cmd[1024];
	
	if (argv0 == NULL) {
		strncpy(cmd, program_name, 1023);
	} else {
		strncpy(cmd, argv0, 1023);
	}
		
	
	if ( !BuildPidFileName(program_name, pid_file, 1024) ) {
		return false;
	}
	if ( stat(pid_file, &filestatus) != 0 ) {
		
		
		return false;
	}
	
	fp = fopen(pid_file, "r");
	if (fp == NULL) {
		
		return false;
	}
	if ( fgets(file_line, 1020, fp) == NULL) {
		
		fclose(fp);
		return false;
	}
	fclose(fp);
	
	
	cp = strchr(file_line, '\n');
	if (cp != NULL) {
		*cp = 0;
	}
	
	cp = strchr(file_line, '\r');
	if (cp != NULL) {
		*cp = 0;
	}
	
	
	cp = strchr(file_line, ' ');
	if (cp != NULL) {
		*cp = 0;
	}
	cp = strchr(file_line, '\t');
	if (cp != NULL) {
		*cp = 0;
	}
	
	
	new_pid = atoi(file_line);
	
	
	
	
	sprintf(cmdline_file, "/proc/%d/cmdline", new_pid);
	
	fp = fopen(cmdline_file, "r");
	if (fp == NULL) {
		
		
		return false;
	}
	if ( fgets(file_line, 1020, fp) == NULL) {
		
		fclose(fp);
		return false;
	}
	fclose(fp);
	
	
	if ( strstr(file_line, cmd) == NULL) {
		
		return false;
	}
	
	return true;
#endif
}

int CEngDaemonMonitor::DoDaemon()
{
	int nRc = 1;
	
	m_program_pid = getpid();
	
	

#ifndef _WIN32
	m_nSuspectRestartCounter = 0;
	while (!m_bStop) {
		
		m_child_pid = fork();
		if (m_child_pid == 0) {
			
			nRc = DaemonMain();
			exit(nRc);
		}
		
		
		
		SavePidFile();
		
		time_t start_time, end_time;
		
		start_time = time(NULL);		
		nRc = 0;
		
		while (true) {
			int rc;
			if (m_bStop) {
				
				kill(m_child_pid, SIGTERM);
				
				waitpid(m_child_pid, &rc, 0);
				if (WIFEXITED(rc)) {
					nRc = WEXITSTATUS(rc);
				}
				break;
			}
			if (waitpid(m_child_pid, &rc, WNOHANG) == m_child_pid) {
				
				m_child_pid = 0;
				if (WIFEXITED(rc)) {
					nRc = WEXITSTATUS(rc);
				}
				if (m_bVerbose) {
					printf("Figlio uscito con codice %d\n", nRc);
				}
				break;
			}
			msleep(100);
		}
		if (m_bStop) {
			break;
		}
		
		end_time = time(NULL);
		
		int diff = end_time - start_time;
		
		if ( diff < m_nMinRestartInterval) {
			m_nSuspectRestartCounter++;
			if (m_bVerbose) {
				printf("Figlio terminato troppo presto %d / %d\n", m_nSuspectRestartCounter, m_nMaxNumSuspectRestart);
			}
			if (m_nSuspectRestartCounter >= m_nMaxNumSuspectRestart) {
				m_bStop = true;
				break;
			}
		} else {
			m_nSuspectRestartCounter = 0;
		}
		
		if (m_nMsecWaitAfterCrash > 0) {
			msleep(m_nMsecWaitAfterCrash);
		}
	}
#else 
	nRc = nRc = DaemonMain();
#endif
	return nRc;
}





