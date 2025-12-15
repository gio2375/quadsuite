// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//

#if !defined(AFX_STDAFX_H__717C441D_004D_4F37_B162_F93C6EDAA81C__INCLUDED_)
#define AFX_STDAFX_H__717C441D_004D_4F37_B162_F93C6EDAA81C__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define VC_EXTRALEAN		// Exclude rarely-used stuff from Windows headers

#include <afx.h>
//#include <afxwin.h>

#include <atlbase.h>
using namespace std ;
#include <string>
#include <time.h>


// TODO: reference additional headers your program requires here
#if defined(_AFXDLL)||defined(_USRDLL)
 #define DLLEXPORT __declspec(dllexport)
#elif defined(_MSC_VER)&&(_MSC_VER<1200)
 #define DLLEXPORT __declspec(dllimport)
#else
 #define DLLEXPORT
#endif

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_STDAFX_H__717C441D_004D_4F37_B162_F93C6EDAA81C__INCLUDED_)
