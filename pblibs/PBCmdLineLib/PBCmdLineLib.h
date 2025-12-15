// The following ifdef block is the standard way of creating macros which make exporting 
// from a DLL simpler. All files within this DLL are compiled with the PBCMDLINELIBRARY_EXPORTS
// symbol defined on the command line. this symbol should not be defined on any project
// that uses this DLL. This way any other project whose source files include this file see 
// PBCMDLINEAPI functions as being imported from a DLL, whereas this DLL sees symbols
// defined with this macro as being exported.

/**
necessary includes:

#include <string>
#include <vector>
using namespace std;
**/

#ifndef PBCMDLINELIBRARY_DEFINE
#define PBCMDLINELIBRARY_DEFINE


#ifdef PBCMDLINELIBRARY_EXPORTS
#define PBCMDLINEAPI __declspec(dllexport)
#else
#define PBCMDLINEAPI __declspec(dllimport)
#endif


//////////////////////////////////////////////////////////////////////////////
// T auto pointer (not suitable for containers).
// This auto pointer uses T's member function to perform clean up, rather
// than `operator delete'.
//
template<typename T, typename R, R (T::*Close)()>
class PBCmdLineSmartPtr
{
public:
    explicit PBCmdLineSmartPtr(T* p = NULL)
        : m_p(p)
    {  // construct from object pointer
    }

    PBCmdLineSmartPtr(PBCmdLineSmartPtr& Other)
        : m_p(Other.Release())
    {  // construct from Other PBCmdLineSmartPtr
   }

    PBCmdLineSmartPtr& operator=(PBCmdLineSmartPtr& Other)
    {  // assign Other
        Reset(Other.Release());
        return (*this);
    }

    ~PBCmdLineSmartPtr()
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


#ifdef __cplusplus

// COM-Like abstract interface.
// This interface doesn't require __declspec(dllexport/dllimport) specifier.
// Method calls are dispatched via virtual table.
// Any C++ compiler can use it.
// Instances are obtained via factory function.
struct IPBCmdLine
{
    virtual void Release() = 0;
	virtual bool InitCmdLine(int cmdtype) = 0;
	virtual int ParseCmdLine(int argc, char *argv[]) = 0;
	virtual int ParseCmdLine(const char* s_cmdline) = 0;
	virtual void StopCmdLine(void) = 0;
	virtual void HashCmdline( const char* s_cmdline, char* s_result) = 0;
	virtual void HashString( int type, const char* s_input, char* s_result) = 0;
	virtual void DehashString( int type, const char* s_input, char* s_result) = 0;
	virtual void GetParam( const char* name, const char* def_value, char* s_result) = 0;
	virtual bool HasSwitch(const char* name) = 0;
	virtual int GetNumParams() = 0;
	virtual bool Verify() = 0;
};



// Handle type. In C++ language the iterface type is used.
typedef IPBCmdLine* PBCMDLINEHANDLE;
#else   // C

// Handle type. In C language there are no classes, so empty struct is used
// in order to ensure type safety.
typedef struct tagPBCMDLINEHANDLE {} * PBCMDLINEHANDLE;

#endif // __cplusplus

////////////////////////////////////////////////////////////////////////////////
// 
#ifdef __cplusplus
#   define EXTERN_C     extern "C"
#else
#   define EXTERN_C
#endif // __cplusplus

// Factory function that creates instances of the PBCmdLine object.
EXTERN_C
PBCMDLINEAPI
PBCMDLINEHANDLE
WINAPI
GetPBCmdLine(
    VOID);




#if _MSC_VER >= 1600    // VC++10.0 and higher
    
    // 1a. Use smart pointers from the Standard C++ library.
    typedef std::shared_ptr<IPBCmdLine> IPBCmdLinePtr;


#elif _MSC_VER >= 1300 && _MSC_VER < 1600   // VC++7.0 - VC++9.0

    // 1b. COM-Like usage with smart pointer.
    // No need to call `IPBCmdLine::Release'; the instance will
    // be released automatically in destructor of the smart pointer.
	typedef PBCmdLineSmartPtr<IPBCmdLine, void, &IPBCmdLine::Release> IPBCmdLinePtr;

#endif // _MSC_VER


EXTERN_C PBCMDLINEAPI bool CMDLINE_INIT(int type);
EXTERN_C PBCMDLINEAPI void CMDLINE_STOP();
EXTERN_C PBCMDLINEAPI int CMDLINE_PARSE_ARGS(int argc, char *argv[]);
EXTERN_C PBCMDLINEAPI int CMDLINE_PARSE(const char* s_cmdline);
EXTERN_C PBCMDLINEAPI void CMDLINE_HASH(const char* s_cmdline, char* s_result);
EXTERN_C PBCMDLINEAPI void CMDLINE_HASH_STRING(int type, const char* s_input, char* s_result);
EXTERN_C PBCMDLINEAPI void CMDLINE_DEHASH_STRING(int type, const char* s_input, char* s_result);
EXTERN_C PBCMDLINEAPI int CMDLINE_GET_INT(const char* name, const char* def_value);
EXTERN_C PBCMDLINEAPI void CMDLINE_GET_STRING(const char* name, const char* def_value, std::string &s_result);
EXTERN_C PBCMDLINEAPI bool CMDLINE_HAS_SWITCH(const char* name);
EXTERN_C PBCMDLINEAPI int CMDLINE_GET_NUM_PARAMS();
EXTERN_C PBCMDLINEAPI bool CMDLINE_VERIFY();


#endif // PBCMDLINELIBRARY_DEFINE
