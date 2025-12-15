/*****************************************************************//**
 * \file   PBLoggerLib.h
 * \brief  The following ifdef block is the standard way of creating macros which make exporting
 * from a DLL simpler. All files within this DLL are compiled with the PBLOGGERLIBRARY_EXPORTS
 * symbol defined on the command line. this symbol should not be defined on any project
 * that uses this DLL. This way any other project whose source files include this file see
 * PBLOGGERAPI functions as being imported from a DLL, whereas this DLL sees symbols
 * defined with this macro as being exported.
 * 
 * \author aless
 * \date   November 2022
 *********************************************************************/

#ifndef PBLOGGERLIBRARY_DEFINE
#define PBLOGGERLIBRARY_DEFINE


#ifdef PBLOGGERLIBRARY_EXPORTS
#define PBLOGGERAPI __declspec(dllexport)
#else
#define PBLOGGERAPI __declspec(dllimport)
#endif


//////////////////////////////////////////////////////////////////////////////
// T auto pointer (not suitable for containers).
// This auto pointer uses T's member function to perform clean up, rather
// than `operator delete'.
//
template<typename T, typename R, R (T::*Close)()>
class PBLoggerSmartPtr
{
public:
    explicit PBLoggerSmartPtr(T* p = NULL)
        : m_p(p)
    {  // construct from object pointer
    }

    PBLoggerSmartPtr(PBLoggerSmartPtr& Other)
        : m_p(Other.Release())
    {  // construct from Other PBLoggerSmartPtr
    }

    PBLoggerSmartPtr& operator=(PBLoggerSmartPtr& Other)
    {  // assign Other
        Reset(Other.Release());
        return (*this);
    }

    ~PBLoggerSmartPtr()
    {  // close and destroy
        if(m_p)
        {
            (m_p->*Close)();
            m_p = NULL;
        }
    }

    T& operator*() const
    {  // return T
        return (*m_p);
    }

    T** operator&()
    {  // return the address of the wrapped pointer
        Reset();
        return &m_p;
    }

    T* operator->() const
    {  // return wrapped pointer
        return Get();
    }

    operator bool() const
    {  // check wrapped pointer for NULL 
        return m_p != NULL;
    }

    T* Get() const
    {  // return wrapped pointer
        return m_p;
    }

    T* Release()
    {  // return wrapped pointer and give up ownership
        T* pTmp = m_p;
        m_p = NULL;
        return pTmp;
    }

    void Reset(T* p = NULL)
    {  // destroy the object and store new pointer
        if(p != m_p)
        {
            if(m_p)
                (m_p->*Close)();
        }

        m_p = p;
    }

private:
    T* m_p;    // the wrapped raw pointer
};


////////////////////////////////////////////////////////////////////////////////
// Defines 
////////////////////////////////////////////////////////////////////////////////
#define STR(x)   #x
#define SHOW_DEFINE(x) printf("%s=%s\n", #x, STR(x))

#define MAX_NUM_FILES 5
#define MAX_FILE_SIZE 1024 * 1024
#define MAX_MSG_SIZE 2048

#define LOG_LEVEL_EMERG			0 
#define LOG_LEVEL_ALERT			1
#define LOG_LEVEL_CRIT			2
#define LOG_LEVEL_ERROR			3
#define LOG_LEVEL_WARNING		4
#define LOG_LEVEL_NOTICE		5
#define LOG_LEVEL_INFO			6
#define LOG_LEVEL_DEBUG			7
#define LOG_LEVEL_TRACE			8
#define LOG_LEVEL_VERBOSE		9
#define LOG_LEVEL_PARANOIC		10
////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////
// Options 
////////////////////////////////////////////////////////////////////////////////
// "--filename" 
// "--appname 
// "--username 
// "--logdir" 
// "--loglevel" 
// "--max_lines" 
// "--max_file_size" 
// "--max_num_files" 
// "--add_debug_trace" 
// "--rotating_log" 
// "--daily_log" 

////////////////////////////////////////////////////////////////////////////////


#ifdef __cplusplus

// COM-Like abstract interface.
// This interface doesn't require __declspec(dllexport/dllimport) specifier.
// Method calls are dispatched via virtual table.
// Any C++ compiler can use it.
// Instances are obtained via factory function.
struct IPBLogger
{
    virtual void Release() = 0;
	virtual bool InitLogger() = 0;
	virtual bool InitLogger(int argc, const char *const *argv) = 0;
	virtual bool InitRotatingLogger(const char* t_filename, const char* t_appname, const char* t_username, int t_level, bool add_debug_trace = false, int max_file_bytes_size = MAX_FILE_SIZE, int max_num_files = MAX_NUM_FILES) = 0;
	virtual bool InitDailyLogger (const char* t_logdir, const char* t_appname, const char* t_username, int t_level, bool add_debug_trace = false) = 0;
	virtual void StopLogger(void) = 0;
	virtual void doLog( const char* s_level, int level, const char* file, const char* function, int line, const char fmt[], ...) = 0;
	virtual void doLogResultCode( const char* s_level, int level, unsigned long dwCode, const char* file, const char* function, int line, const char fmt[], ...) = 0;
	virtual void doLogNoCRLF( const char* s_level, int level, const char* file, const char* function, int line, const char fmt[], ...) = 0;
	virtual bool AddOption(const char* t_name, const char* t_value) = 0;
	virtual void SetLevel(int level) = 0;
};



// Handle type. In C++ language the iterface type is used.
typedef IPBLogger* PBLOGGERHANDLE;
#else   // C

// Handle type. In C language there are no classes, so empty struct is used
// in order to ensure type safety.
typedef struct tagPBLOGGERHANDLE {} * PBLOGGERHANDLE;

#endif // __cplusplus

////////////////////////////////////////////////////////////////////////////////
// 
#ifdef __cplusplus
#   define EXTERN_C     extern "C"
#else
#   define EXTERN_C
#endif // __cplusplus

// Factory function that creates instances of the PBLogger object.
EXTERN_C
PBLOGGERAPI
PBLOGGERHANDLE
WINAPI
GetPBLogger(
    VOID);




#if _MSC_VER >= 1600    // VC++10.0 and higher
    
    // 1a. Use smart pointers from the Standard C++ library.
    typedef std::shared_ptr<IPBLogger> IPBLoggerPtr;
//  typedef std::shared_ptr<::IPBLogger> IPBLoggerPtr;


#elif _MSC_VER >= 1300 && _MSC_VER < 1600   // VC++7.0 - VC++9.0

    // 1b. COM-Like usage with smart pointer.
    // No need to call `IPBLogger::Release'; the instance will
    // be released automatically in destructor of the smart pointer.
	typedef PBLoggerSmartPtr<IPBLogger, void, &IPBLogger::Release> IPBLoggerPtr;

#endif // _MSC_VER

EXTERN_C
PBLOGGERAPI
extern int g_loglevel;

EXTERN_C
PBLOGGERAPI
extern IPBLoggerPtr g_logger;

EXTERN_C
PBLOGGERAPI
void INIT_ROTATING_LOG(const char* t_filename, const char* t_appname, const char* t_username, int t_level, bool add_debug_trace = false, int max_file_bytes_size = MAX_FILE_SIZE, int max_num_files = MAX_NUM_FILES);
EXTERN_C
PBLOGGERAPI
void INIT_DAILY_LOGGER (const char* t_logdir, const char* t_appname, const char* t_username, int t_level, bool add_debug_trace = false);

#define LOG_ADD_OPTION(name, value) {if(g_logger)g_logger->AddOption(name, value);}
#define LOG_INIT(argc, argv) {if(g_logger)g_logger->InitLogger(argc, argv);}
#define LOG_START() {if(g_logger)g_logger->InitLogger();}
#define LOG_STOP()  {if(g_logger)g_logger->StopLogger();}
#define LOG_SET_LEVEL(level)  {if(g_logger)g_logger->SetLevel(level);}


#if _MSC_VER >= 1400    // VC++8.0 and higher
#define LOG(level, text, ...) {if((g_logger)&&(level <= g_loglevel))g_logger->doLog(#level, level, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}
#define LOG_CODE(level, code, text, ...) {if(g_logger)g_logger->doLogResultCode(#level, level, code, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}

#define LOG_EMERG(text, ...) LOG(LOG_LEVEL_EMERG, text, __VA_ARGS__)
#define LOG_ALERT(text, ...) LOG(LOG_LEVEL_ALERT, text, __VA_ARGS__)
#define LOG_CRIT(text, ...) LOG(LOG_LEVEL_CRIT, text, __VA_ARGS__)
#define LOG_ERROR(text, ...) LOG(LOG_LEVEL_ERROR, text, __VA_ARGS__)
#define LOG_WARNING(text, ...) LOG(LOG_LEVEL_WARNING, text, __VA_ARGS__)
#define LOG_NOTICE(text, ...) LOG(LOG_LEVEL_NOTICE, text, __VA_ARGS__)
#define LOG_INFO(text, ...) LOG(LOG_LEVEL_INFO, text, __VA_ARGS__)
#define LOG_DEBUG(text, ...) LOG(LOG_LEVEL_DEBUG, text, __VA_ARGS__)
#define LOG_TRACE(text, ...) LOG(LOG_LEVEL_TRACE, text, __VA_ARGS__)
#define LOG_VERBOSE(text, ...) LOG(LOG_LEVEL_VERBOSE, text, __VA_ARGS__)
#define LOG_PARANOIC(text, ...) LOG(LOG_LEVEL_PARANOIC, text, __VA_ARGS__)

#define LOG_ERROR_CODE(code, text, ...) LOG_CODE(LOG_LEVEL_ERROR, code, text, __VA_ARGS__)
#define LOG_RESULT_CODE(code, text, ...) LOG_CODE(LOG_LEVEL_INFO, code, text, __VA_ARGS__)

#define LOG_NO_CRLF(text, ...) {if(g_logger)g_logger->doLogNoCRLF("LOG_LEVEL_INFO", LOG_LEVEL_INFO, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}

#define LOG_EMERG_NO_CRLF(text, ...) {if(g_logger)g_logger->doLogNoCRLF("LOG_LEVEL_EMERG", LOG_LEVEL_EMERG, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}
#define LOG_ALERT_NO_CRLF(text, ...) {if(g_logger)g_logger->doLogNoCRLF("LOG_LEVEL_ALERT", LOG_LEVEL_ALERT, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}
#define LOG_CRIT_NO_CRLF(text, ...) {if(g_logger)g_logger->doLogNoCRLF("LOG_LEVEL_CRIT", LOG_LEVEL_CRIT, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}
#define LOG_ERROR_NO_CRLF(text, ...) {if(g_logger)g_logger->doLogNoCRLF("LOG_LEVEL_ERROR", LOG_LEVEL_ERROR, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}
#define LOG_WARNING_NO_CRLF(text, ...) {if(g_logger)g_logger->doLogNoCRLF("LOG_LEVEL_WARNING", LOG_LEVEL_WARNING, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}
#define LOG_NOTICE_NO_CRLF(text, ...) {if(g_logger)g_logger->doLogNoCRLF("LOG_LEVEL_NOTICE", LOG_LEVEL_NOTICE, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}
#define LOG_INFO_NO_CRLF(text, ...) {if(g_logger)g_logger->doLogNoCRLF("LOG_LEVEL_INFO", LOG_LEVEL_INFO, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}
#define LOG_DEBUG_NO_CRLF(text, ...) {if(g_logger)g_logger->doLogNoCRLF("LOG_LEVEL_DEBUG", LOG_LEVEL_DEBUG, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}
#define LOG_TRACE_NO_CRLF(text, ...) {if(g_logger)g_logger->doLogNoCRLF("LOG_LEVEL_TRACE", LOG_LEVEL_TRACE, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}
#define LOG_VERBOSE_NO_CRLF(text, ...) {if(g_logger)g_logger->doLogNoCRLF("LOG_LEVEL_VERBOSE", LOG_LEVEL_VERBOSE, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}
#define LOG_PARANOIC_NO_CRLF(text, ...) {if(g_logger)g_logger->doLogNoCRLF("LOG_LEVEL_PARANOIC", LOG_LEVEL_PARANOIC, __FILE__, __FUNCTION__, __LINE__, text, __VA_ARGS__);}
#endif

#endif // PBLOGGERLIBRARY_DEFINE
