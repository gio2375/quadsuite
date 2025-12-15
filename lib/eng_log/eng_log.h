




#ifndef ENG_LOG_H
#define ENG_LOG_H

#include <stdio.h>
#include <stdarg.h>





#define ENG_LOG_VERSION "4.0.8"


#define ENG_NO_LOG				-1 

#define ENG_LOG_EMERG			0 
#define ENG_LOG_ALERT			1
#define ENG_LOG_CRIT			2
#define ENG_LOG_ERR				3
#define ENG_LOG_WARNING			4
#define ENG_LOG_NOTICE			5
#define ENG_LOG_INFO			6
#define ENG_LOG_DEBUG			7
#define ENG_LOG_TRACE			8
#define ENG_LOG_VERBOSE			9
#define ENG_LOG_DEBUG_PARANOIC	10




struct _eng_log {
	char log_file[1024]; 
	char app_name[1024]; 
	int log_level; 
	int log_debug; 
	int use_msec; 
	unsigned int max_file_size; 
	unsigned int max_num_files; 
	void* lock_data; 
};

typedef struct _eng_log eng_log_t;


#ifdef __cplusplus
extern "C" {
#endif

void englog_init(eng_log_t* logger);


void englog_destroy(eng_log_t* logger);


void englog_set_debug(eng_log_t* logger, int status);


void englog_set_level(eng_log_t* logger, int level);


int englog_set_file(eng_log_t* logger, const char* log_file);


void englog_set_app_name(eng_log_t* logger, const char* app_name);


void englog_get_file(eng_log_t* logger, char * name, int size);


int englog_get_level(eng_log_t* logger);


void englog_set_max_num_files(eng_log_t* logger, int num_files);


void englog_set_max_file_size(eng_log_t* logger, int size);


void englog_set_use_msec(eng_log_t* logger, int use_msec);


void englog_log(eng_log_t* logger, int level, const char fmt[], ...);


void englog_log_message(eng_log_t* logger, int level, const char* message);
#ifdef __cplusplus
}
#endif



#ifdef __cplusplus

class CEngLog {
	eng_log_t m_log;
public:
	
	CEngLog() { englog_init(&m_log); };
	
	~CEngLog() { englog_destroy(&m_log); };
	
	void Log(int level, const char fmt[], ...) { 
		char message[1024];
		va_list ap;
		
		va_start(ap, fmt);
		vsprintf(message, fmt, ap);
		va_end(ap);
		englog_log_message(&m_log, level, message);
	};
	
	void LogMessage(int level, const char* message) { englog_log_message(&m_log, level, message); };
	
	void GetFile(char* name, int size) { englog_get_file(&m_log, name, size); };
	
	int GetLevel() { return englog_get_level(&m_log); };
	
	bool SetFile(const char* name) { return (englog_set_file(&m_log, name) == 0); };
	
	void SetAppName(const char* name) { englog_set_app_name(&m_log, name); };
	
	void SetDebug(bool val) { englog_set_debug(&m_log, val ? 1 : 0); };
	
	void SetLevel(int level) { englog_set_level(&m_log, level); };
	
	void SetMaxNumFiles(int num) { englog_set_max_num_files(&m_log, num); }
	
	void SetUseMsec(bool bUseMsec = true) { englog_set_use_msec(&m_log, bUseMsec ? 1 : 0); }
	
	void SetMaxFileSize(int size) { englog_set_max_file_size(&m_log, size); };
};


class CEngLogLoggable {
	
	CEngLog* m_pLogger;

public:
	
	CEngLogLoggable() { m_pLogger = NULL; };
	
	
	void SetLogger(CEngLog* pLogger) { m_pLogger = pLogger; };
	
	
	CEngLog* GetLogger() { return m_pLogger; };

protected:
	
	void Log(int level, const char* format, ...) {
		if (m_pLogger == NULL) {
			return;
		}
		char message[1024];
		va_list ap;
		va_start(ap, format);
#ifdef _WIN32
		_vsnprintf(message, 1024, format, ap);
#else
		vsnprintf(message, 1024, format, ap);
#endif
		va_end(ap);
		m_pLogger->LogMessage(level, message);
	}
};
#endif 

#endif 
