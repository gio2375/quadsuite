// SchedulerSettings.h: interface for the CSchedulerSettings class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_CTRLSETTINGS_H__1102D515_5D08_40E7_B84A_BB99DF1245A3__INCLUDED_)
#define AFX_CTRLSETTINGS_H__1102D515_5D08_40E7_B84A_BB99DF1245A3__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


#define	K_APPSTATUS_NOAPP				0
#define	K_APPSTATUS_LIVING				1
#define	K_APPSTATUS_DEATH				2

#include <atlbase.h>

class CSchedulerSettings  
{
public:
	void ConfigureLogger();
	bool CaricaTemplate();
   	

	///////////////////////////////////////////////////
	////////////parametri da leggere///////////////////
	///////////////////////////////////////////////////
	std::string PathSchedulerTemplate;
	CSchedulerTemplate m_template;

	std::string DirectoryTemporanea; 

	std::string HttpServerAddress;
	UINT HttpServerPort;
	std::string PhpPath;
	std::string WebRoot;

	std::string LogFile; 
	int LogLevel;
	int LogMaxFileBytesSize;
	int LogMaxNumFiles;
	std::string LogName; 
	std::string WinUser; 

	CSchedulerSettings();
	virtual ~CSchedulerSettings();
	
private:
};
#endif // !defined(AFX_CTRLSETTINGS_H__1102D515_5D08_40E7_B84A_BB99DF1245A3__INCLUDED_)
