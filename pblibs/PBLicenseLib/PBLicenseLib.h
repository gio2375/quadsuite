// The following ifdef block is the standard way of creating macros which make exporting 
// from a DLL simpler. All files within this DLL are compiled with the PBLICENSELIBRARY_EXPORTS
// symbol defined on the command line. this symbol should not be defined on any project
// that uses this DLL. This way any other project whose source files include this file see 
// PBLICENSEAPI functions as being imported from a DLL, whereas this DLL sees symbols
// defined with this macro as being exported.
#ifndef PBLICENSELIBRARY_DEFINE
#define PBLICENSELIBRARY_DEFINE


#ifdef PBLICENSELIBRARY_EXPORTS
#define PBLICENSEAPI __declspec(dllexport)
#else
#define PBLICENSEAPI __declspec(dllimport)
#endif


//////////////////////////////////////////////////////////////////////////////
// T auto pointer (not suitable for containers).
// This auto pointer uses T's member function to perform clean up, rather
// than `operator delete'.
//
template<typename T, typename R, R (T::*Close)()>
class PBLicenseSmartPtr
{
public:
    explicit PBLicenseSmartPtr(T* p = NULL)
        : m_p(p)
    {  // construct from object pointer
    }

    PBLicenseSmartPtr(PBLicenseSmartPtr& Other)
        : m_p(Other.Release())
    {  // construct from Other PBLicenseSmartPtr
   }

    PBLicenseSmartPtr& operator=(PBLicenseSmartPtr& Other)
    {  // assign Other
        Reset(Other.Release());
        return (*this);
    }

    ~PBLicenseSmartPtr()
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
struct IPBLicense
{
    virtual void Release() = 0;
	virtual bool LoadLicense( const char* s_application, const char* s_license) = 0;
	virtual bool CreateLicense( const char* s_application, int license_type, const char* s_password, char* s_license) = 0;
	virtual bool CreateLicense( const char* s_application, const char* s_expire_date, const char* s_password, char* s_license) = 0;
	virtual bool IsValid( ) = 0;
	virtual bool IsVerified( const char* s_application ) = 0;
	virtual bool VerifyExpirationDate( ) = 0;
	virtual bool GetExpirationDate(char* s_date) = 0;
	virtual bool VerifyApplication( const char* s_application ) = 0;
	virtual bool VerifyHardware( ) = 0;
	virtual bool GetProductKey(const char* s_application, char* s_key) = 0;
	virtual bool CreateLicenseFromProductKey( const char* s_product_key, int license_type, const char* s_password, char* s_license) = 0;
	virtual bool CreateLicenseFromProductKey( const char* s_product_key, const char* s_expire_date, const char* s_password, char* s_license) = 0;
	virtual bool HasExpirationDate( ) = 0;
	//ver. 1.0.2
	virtual bool LoadLicense2( const char* s_application, const char* s_privatedata, const char* s_license) = 0;
	virtual bool CreateLicense2( const char* s_application, const char* s_privatedata, int license_type, const char* s_password, char* s_license) = 0;
	virtual bool CreateLicense2( const char* s_application, const char* s_privatedata, const char* s_expire_date, const char* s_password, char* s_license) = 0;
	virtual bool GetProductKey2(const char* s_application, const char* s_privatedata, char* s_key) = 0;
	virtual bool CreateLicenseFromProductKey2( const char* s_product_key, int license_type, const char* s_password, char* s_license) = 0;
	virtual bool CreateLicenseFromProductKey2( const char* s_product_key, const char* s_expire_date, const char* s_password, char* s_license) = 0;
	virtual bool VerifySoftware( const char* s_privatedata ) = 0;
	virtual bool GetVersion( int* version ) = 0;
	virtual bool UpgradeLicense( const char* s_privatedata, char* s_license) = 0;
	virtual bool IsVerified2( const char* s_application, const char* s_privatedata ) = 0;
};



// Handle type. In C++ language the iterface type is used.
typedef IPBLicense* PBLICENSEHANDLE;
#else   // C

// Handle type. In C language there are no classes, so empty struct is used
// in order to ensure type safety.
typedef struct tagPBLICENSEHANDLE {} * PBLICENSEHANDLE;

#endif // __cplusplus

////////////////////////////////////////////////////////////////////////////////
// 
#ifdef __cplusplus
#   define EXTERN_C     extern "C"
#else
#   define EXTERN_C
#endif // __cplusplus

// Factory function that creates instances of the PBLicense object.
EXTERN_C
PBLICENSEAPI
PBLICENSEHANDLE
WINAPI
GetPBLicense(
    VOID);




#if _MSC_VER >= 1600    // VC++10.0 and higher
    
    // 1a. Use smart pointers from the Standard C++ library.
    typedef std::shared_ptr<IPBLicense> IPBLicensePtr;


#elif _MSC_VER >= 1300 && _MSC_VER < 1600   // VC++7.0 - VC++9.0

    // 1b. COM-Like usage with smart pointer.
    // No need to call `IPBLicense::Release'; the instance will
    // be released automatically in destructor of the smart pointer.
	typedef PBLicenseSmartPtr<IPBLicense, void, &IPBLicense::Release> IPBLicensePtr;

#endif // _MSC_VER


#define LICENSE_TYPE_FULL			11 
#define LICENSE_TYPE_NOLIMIT		10
#define LICENSE_TYPE_5YEAR			9
#define LICENSE_TYPE_3YEAR			8 
#define LICENSE_TYPE_2YEAR			7 
#define LICENSE_TYPE_YEAR			6 
#define LICENSE_TYPE_HALFYEAR		5 
#define LICENSE_TYPE_QUARTER		4 
#define LICENSE_TYPE_MONTH			3 
#define LICENSE_TYPE_WEEK			2 
#define LICENSE_TYPE_DAY			1 
#define LICENSE_TYPE_NONE			0  

EXTERN_C PBLICENSEAPI bool LICENSE_LOAD( const char* s_application, const char* s_license);
EXTERN_C PBLICENSEAPI bool LICENSE_CREATE_CUSTOM_LICENSE( const char* s_application, const char* s_expire_date, const char* s_password, char* s_license );
EXTERN_C PBLICENSEAPI bool LICENSE_CREATE_LICENSE( const char* s_application, int license_type, const char* s_password, char* s_license);
EXTERN_C PBLICENSEAPI bool LICENSE_IS_VALID();
EXTERN_C PBLICENSEAPI bool LICENSE_IS_VERIFIED(const char* s_application);
EXTERN_C PBLICENSEAPI bool LICENSE_HAS_EXPIRATION_DATE();
EXTERN_C PBLICENSEAPI bool LICENSE_GET_EXPIRATION_DATE(char* s_date);
EXTERN_C PBLICENSEAPI bool LICENSE_VERIFY_EXPIRATION_DATE();
EXTERN_C PBLICENSEAPI bool LICENSE_VERIFY_APPLICATION(const char* s_application);
EXTERN_C PBLICENSEAPI bool LICENSE_VERIFY_HARDWARE();
EXTERN_C PBLICENSEAPI bool LICENSE_GET_PRODUCT_KEY(const char* s_application, char* s_key);
EXTERN_C PBLICENSEAPI bool LICENSE_CREATE_CUSTOM_LICENSE_FROM_PRODUCT_KEY( const char* s_product_key, const char* s_expire_date, const char* s_password, char* s_license );
EXTERN_C PBLICENSEAPI bool LICENSE_CREATE_LICENSE_FROM_PRODUCT_KEY( const char* s_product_key, int license_type, const char* s_password, char* s_license);
//ver. 1.0.2
EXTERN_C PBLICENSEAPI bool LICENSE_GET_VERSION( int* version );
EXTERN_C PBLICENSEAPI bool LICENSE_VERIFY_SOFTWARE( const char* s_privatedata );
EXTERN_C PBLICENSEAPI bool LICENSE_LOAD_VER2( const char* s_application, const char* s_privatedata, const char* s_license);
EXTERN_C PBLICENSEAPI bool LICENSE_CREATE_CUSTOM_LICENSE_VER2( const char* s_application, const char* s_privatedata, const char* s_expire_date, const char* s_password, char* s_license );
EXTERN_C PBLICENSEAPI bool LICENSE_CREATE_LICENSE_VER2( const char* s_application, const char* s_privatedata, int license_type, const char* s_password, char* s_license);
EXTERN_C PBLICENSEAPI bool LICENSE_GET_PRODUCT_KEY_VER2(const char* s_application, const char* s_privatedata, char* s_key);
EXTERN_C PBLICENSEAPI bool LICENSE_CREATE_CUSTOM_LICENSE_FROM_PRODUCT_KEY_VER2( const char* s_product_key, const char* s_expire_date, const char* s_password, char* s_license );
EXTERN_C PBLICENSEAPI bool LICENSE_CREATE_LICENSE_FROM_PRODUCT_KEY_VER2( const char* s_product_key, int license_type, const char* s_password, char* s_license);
EXTERN_C PBLICENSEAPI bool LICENSE_UPGRADE_VER2( const char* s_privatedata, char* s_license);
EXTERN_C PBLICENSEAPI bool LICENSE_IS_VERIFIED_VER2(const char* s_application, const char* s_privatedata);

#endif // PBLICENSELIBRARY_DEFINE
