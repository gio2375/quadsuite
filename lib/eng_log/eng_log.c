


 
 
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifdef WIN32
#include <windows.h>
#include <sys/timeb.h>
#include <winsock.h>
#define stat _stat
#define vsnprintf _vsnprintf
#define snprintf _snprintf
#else
#include <unistd.h>
#include <sys/time.h>
#endif


#include "eng_log.h"



#ifdef DEBUG
#define DEFAULT_DEBUG_STATUS 1
#else
#define DEFAULT_DEBUG_STATUS 0
#endif

#define DEFAULT_LEVEL ENG_LOG_ERR

#define MAX_NUM_FILES 5
#define MAX_FILE_SIZE 1024 * 1024
#define MAX_MSG_SIZE 1024


#define USE_LOCK


#ifdef USE_LOCK
#ifdef WIN32
#define WIN32_LOCK
#endif

#ifdef WIN32_LOCK
#include <windows.h>
#else
#include <pthread.h>
#endif

#endif 



static void get_current_time(struct timeval *pTv)
{
#ifdef _WIN32
	struct _timeb temp;
	_ftime(&temp);
	pTv->tv_sec = (long)temp.time;
	pTv->tv_usec = (long)temp.millitm * 1000;
#else
	gettimeofday(pTv, NULL);
#endif
}


static void log_create_mutex(eng_log_t* logger)
{
#ifdef USE_LOCK
#ifdef WIN32_LOCK
	HANDLE mutex;
	mutex = CreateMutex(NULL, FALSE, NULL);
	logger->lock_data = (void*)mutex;
#else
	pthread_mutex_t* mutex;
	mutex = (pthread_mutex_t*)malloc(sizeof(pthread_mutex_t));
	pthread_mutex_init(mutex, NULL);
	logger->lock_data = (void*)mutex;
#endif 
#endif
}

static void log_delete_mutex(eng_log_t* logger)
{
#ifdef USE_LOCK
#ifdef WIN32_LOCK
	HANDLE mutex;
	if (logger->lock_data == NULL) {
		return;
	}
	mutex = (HANDLE)logger->lock_data;
	CloseHandle(mutex);
#else
	pthread_mutex_t* mutex;
	if (logger->lock_data == NULL) {
		return;
	}
	mutex = (pthread_mutex_t*)logger->lock_data;
	pthread_mutex_destroy(mutex);
	free(logger->lock_data);
	logger->lock_data = NULL;
#endif 
#endif
}

static void log_lock(eng_log_t* logger)
{
#ifdef USE_LOCK
#ifdef WIN32_LOCK
	HANDLE mutex;
	if (logger->lock_data == NULL) {
		return;
	}
	mutex = (HANDLE)logger->lock_data;
	WaitForSingleObject(mutex, INFINITE);
#else
	pthread_mutex_t* mutex;
	if (logger->lock_data == NULL) {
		return;
	}
	mutex = (pthread_mutex_t*)logger->lock_data;
	pthread_mutex_lock(mutex);
#endif 
#endif
}

static void log_unlock(eng_log_t* logger)
{
#ifdef USE_LOCK
#ifdef WIN32_LOCK
	HANDLE mutex;
	mutex = (HANDLE)logger->lock_data;
	ReleaseMutex(mutex);
#else
	pthread_mutex_t* mutex;
	if (logger->lock_data == NULL) {
		return;
	}
	mutex = (pthread_mutex_t*)logger->lock_data;
	pthread_mutex_unlock(mutex);
#endif
#endif
}


static void roll_if_needed(char* log_file, unsigned int max_file_size,
						   unsigned int max_num_files)
{
	struct stat filestatus;
	unsigned int i, size;
	char oldname[MAX_MSG_SIZE], newname[MAX_MSG_SIZE];

	if ( stat(log_file, &filestatus) != 0 ) {
#ifdef DEBUG
		printf("Impossibile recuperare lo stato di %s\n", log_file);
#endif
		return;
	}
	size = (unsigned int)filestatus.st_size;
	
	if (size < max_file_size) {
		
		return;
	}
	
	for (i = max_num_files - 1; i > 1; i--) {
		sprintf(newname, "%s.%d", log_file, i);
		sprintf(oldname, "%s.%d", log_file, i-1);
		if ( stat(oldname, &filestatus) != 0 ) {
			continue;
		}
		if ( stat(newname, &filestatus) == 0 ) {
			_unlink(newname);
		}
		rename(oldname, newname);
	}
	sprintf(newname, "%s.1", log_file);
	if ( stat(newname, &filestatus) == 0 ) {
		_unlink(newname);
	}
	rename(log_file, newname);
}




void englog_init(eng_log_t* logger)
{
	log_create_mutex(logger);
	logger->log_debug = DEFAULT_DEBUG_STATUS;
	logger->log_level = DEFAULT_LEVEL;
	strcpy(logger->log_file, "");
	logger->max_file_size = MAX_FILE_SIZE;
	logger->max_num_files = MAX_NUM_FILES;
	logger->use_msec = 1;
}

void englog_destroy(eng_log_t* logger)
{
	log_delete_mutex(logger);
	logger->log_debug = DEFAULT_DEBUG_STATUS;
	logger->log_level = DEFAULT_LEVEL;
	strcpy(logger->log_file, "");
	logger->max_file_size = MAX_FILE_SIZE;
	logger->max_num_files = MAX_NUM_FILES;
}

void englog_set_debug(eng_log_t* logger, int status)
{
	log_lock(logger);
	logger->log_debug = status;
	log_unlock(logger);
}

void englog_set_level(eng_log_t* logger, int level)
{
	log_lock(logger);
	logger->log_level = level;
	log_unlock(logger);
}

int englog_set_file(eng_log_t* logger, const char* log_file)
{
	FILE* fp;
	struct stat filestatus;
	int rc = 0;

	log_lock(logger);
	strncpy(logger->log_file, log_file, 1024);
	
	if ( stat(log_file, &filestatus) != 0) {
		
		fp = fopen(log_file, "w");
		if (fp != NULL) {
			fclose(fp);
		} else {
			rc = -1;
		}
	}
	log_unlock(logger);
	return rc;
}

void englog_set_app_name(eng_log_t* logger, const char* app_name)
{
	log_lock(logger);
	strncpy(logger->app_name, app_name, 1024);
	log_unlock(logger);
}

void englog_get_file(eng_log_t* logger, char* name, int size)
{
	log_lock(logger);
	strncpy(name, logger->log_file, size);
	log_unlock(logger);
}


int englog_get_level(eng_log_t* logger)
{
	int ret;
	log_lock(logger);
	ret = logger->log_level;
	log_unlock(logger);
	return ret;
}

void englog_set_max_num_files(eng_log_t* logger, int num_files)
{
	log_lock(logger);
	logger->max_num_files = num_files;
	log_unlock(logger);
}

void englog_set_max_file_size(eng_log_t* logger, int size)
{
	log_lock(logger);
	logger->max_file_size = size;
	log_unlock(logger);
}

void englog_set_use_msec(eng_log_t* logger, int use_msec)
{
	log_lock(logger);
	logger->use_msec = use_msec;
	log_unlock(logger);
}


void englog_log_message(eng_log_t* logger, int level, const char* message)
{
	FILE* fp;
	char logmsg[MAX_MSG_SIZE], time_msg[MAX_MSG_SIZE], name_msg[MAX_MSG_SIZE]="", level_msg[MAX_MSG_SIZE]="unknown";
	struct timeval curr_time;
	time_t curr_sec;
	int curr_msec;
	int debug = 0;


	log_lock(logger);
	if (logger->log_level < level) {
		goto end;
	}

	switch(level)
	{
		case ENG_LOG_EMERG:
			sprintf(level_msg, " (LOG_EMERG)");
			break;
		case ENG_LOG_ALERT:
			sprintf(level_msg, " (LOG_ALERT)");
			break;
		case ENG_LOG_CRIT:
			sprintf(level_msg, " (LOG_CRIT)");
			break;
		case ENG_LOG_ERR:
			sprintf(level_msg, " (LOG_ERR)");
			break;
		case ENG_LOG_WARNING:
			sprintf(level_msg, " (LOG_WARNING)");
			break;
		case ENG_LOG_NOTICE:
			sprintf(level_msg, " (LOG_NOTICE)");
			break;
		case ENG_LOG_INFO:
			sprintf(level_msg, " (LOG_INFO)");
			break;
		case ENG_LOG_DEBUG:
			sprintf(level_msg, " (LOG_DEBUG)");
			break;
		case ENG_LOG_TRACE:
			sprintf(level_msg, " (ENG_LOG_TRACE)");
			break;
		case ENG_LOG_VERBOSE:
			sprintf(level_msg, " (ENG_LOG_VERBOSE)");
			break;
		case ENG_LOG_DEBUG_PARANOIC:
			sprintf(level_msg, " (LOG_DEBUG_PARANOIC)");
			break;
		default:
			sprintf(level_msg, " (%d: unknown log level)", level);
			break;

	}



	debug = logger->log_debug;

	if (strlen(logger->log_file) == 0) {
		goto end;
	}

	get_current_time(&curr_time);
	curr_sec = curr_time.tv_sec;
	curr_msec = curr_time.tv_usec / 1000;

	if (logger->use_msec) {
		sprintf(time_msg, "%.19s.%03d", ctime(&curr_sec), curr_msec);
	} else {
		sprintf(time_msg, "%.19s", ctime(&curr_sec));
	}

	
	if (strlen(logger->app_name) > 0) {
		sprintf(name_msg, " (%s)", logger->app_name);
	}

	snprintf(logmsg, MAX_MSG_SIZE, "%s%s (thread 0x%05x)%s: %s", time_msg, name_msg, GetCurrentThreadId(), level_msg, message);

	
	fp = fopen(logger->log_file, "a+");
	if (fp == NULL){
		goto end;
	}
	fprintf(fp, "%s\n", logmsg);
	fclose(fp);
	
	roll_if_needed(logger->log_file, logger->max_file_size, logger->max_num_files);

end:
	log_unlock(logger);
	if (debug) {
		printf("%s\n", message);fflush(stdout);
	}
	return;
}


void englog_log(eng_log_t* logger, int level, const char fmt[], ...)
{
	char logmsg[MAX_MSG_SIZE];
	va_list ap;
	
	va_start(ap, fmt);
	vsnprintf(logmsg, MAX_MSG_SIZE, fmt, ap);
	va_end(ap);
	
	englog_log_message(logger, level, logmsg);
}
