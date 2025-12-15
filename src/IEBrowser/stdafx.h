// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently,
// but are changed infrequently

#pragma once

#include "UseMSPrivateAssemblies.h"

#ifndef VC_EXTRALEAN
#define VC_EXTRALEAN		// Exclude rarely-used stuff from Windows headers
#endif

// Modify the following defines if you have to target a platform prior to the ones specified below.
// Refer to MSDN for the latest info on corresponding values for different platforms.
#ifndef WINVER				// Allow use of features specific to Windows 95 and Windows NT 4 or later.
#define WINVER 0x0400		// Change this to the appropriate value to target Windows 98 and Windows 2000 or later.
#endif

#ifndef _WIN32_WINNT		// Allow use of features specific to Windows NT 4 or later.
#define _WIN32_WINNT 0x0400		// Change this to the appropriate value to target Windows 98 and Windows 2000 or later.
#endif						

#ifndef _WIN32_WINDOWS		// Allow use of features specific to Windows 98 or later.
#define _WIN32_WINDOWS 0x0410 // Change this to the appropriate value to target Windows Me or later.
#endif

#ifndef _WIN32_IE			// Allow use of features specific to IE 4.0 or later.
#define _WIN32_IE 0x0400	// Change this to the appropriate value to target IE 5.0 or later.
#endif

#define _ATL_CSTRING_EXPLICIT_CONSTRUCTORS	// some CString constructors will be explicit

// turns off MFC's hiding of some common and often safely ignored warning messages
#define _AFX_ALL_WARNINGS




#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions
#include <afxdisp.h>        // MFC Automation classes

//#include <afxdtctl.h>		// MFC support for Internet Explorer 4 Common Controls
#ifndef _AFX_NO_AFXCMN_SUPPORT
//#include <afxcmn.h>			// MFC support for Windows Common Controls
#endif // _AFX_NO_AFXCMN_SUPPORT

#include <afxcontrolbars.h>     // Supporto MFC per barre di controllo e barre multifunzione
#include <afxdhtml.h>        // Finestre di dialogo HTML


#include <afxmt.h>			// MFC multi-threading classes

#include <afxsock.h>		// MFC socket extensions

#include <ComDef.h>

#include <atlimage.h>

#include <iostream>
#include <tchar.h>
#include "PBCmdLineLib.h"
#include "PBLoggerLib.h"

#define WM_EXIT_APP				WM_USER + 6
#define WM_SET_URL				WM_USER + 7
#define ID_TIMER_REFRESH		1
#define ID_TIMER_SCREENSHOT		2
#define ID_TIMER_INFO_CONTROL	3


typedef struct _IEBROWSERPARAMS{
	bool loadLocalConfig;
	bool bStandAlone;
	CString webAddress;
	int nWebPort;
	CString url;
	CString postData;
	bool borderLess;
	bool fullscreen;
	bool topmost;

	//altezza, larghezza e posizione della finestra
	int width;
	int height;
	int pos_x;
	int pos_y;

	int refreshSecs;
	CString logFile;
	int loglevel;
	CString screenshot;
	int screenshotFreq;
	bool debug;

	//righe e colonne della griglia nella quale e' suddivisa l'immagine
	int magnify_rows;
	int magnify_cols;
	//riga e colonna dell'immagine magnificata
	int magnify_row;
	int magnify_col;
} IEBROWSERPARAMS;

typedef struct _SETURLSTRUCT{
	CString url;
	CString postData;
	int refreshSecs;
} SETURLSTRUCT;


