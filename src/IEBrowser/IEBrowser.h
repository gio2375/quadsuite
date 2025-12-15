// IEBrowser.h : main header file for the PROJECT_NAME application
//

#pragma once

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols


// CIEBrowserApp:
// See IEBrowser.cpp for the implementation of this class
//

class CIEBrowserApp : public CWinAppEx
{
public:
	CIEBrowserApp();

// Overrides
	public:
	virtual BOOL InitInstance();

// Implementation

	DECLARE_MESSAGE_MAP()
	virtual int ExitInstance();

private:
	HRESULT LoadConfig();
};

extern CIEBrowserApp theApp;