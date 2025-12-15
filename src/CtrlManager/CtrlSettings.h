// Settings.h: interface for the CSettings class.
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

class CCtrlSettings  
{
public:
	void ConfigureLogger();

	std::string utf8_encode(std::string str);
	std::string escapeHTML(std::string s);


	bool OpenCtrlProcess();
	int CheckProcess();
	bool CheckUrl(void);
   	

	///////////////////////////////////////////////////
	////////////parametri da leggere///////////////////
	///////////////////////////////////////////////////
	std::string DirectoryTemporanea; 
	int CtrlPid;
	std::string CtrlUrl; 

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




	CCtrlSettings();
	virtual ~CCtrlSettings();
	
private:
	HANDLE QuadHandle;
};
#endif // !defined(AFX_CTRLSETTINGS_H__1102D515_5D08_40E7_B84A_BB99DF1245A3__INCLUDED_)
