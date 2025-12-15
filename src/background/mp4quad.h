

#pragma once
#ifndef __AFXWIN_H__
	#error: inclusione di "stdafx.h" prima dell'inclusione di questo file per PCH
#endif
#include "resource.h"		// simboli principali

// Cmp4quadApp: Per l'implementazione di questa classe, vedere mp4quad.cpp.


class Cmp4quadApp : public CWinApp
{
public:
	Cmp4quadApp();
	
	public:
	virtual BOOL InitInstance();
	
	DECLARE_MESSAGE_MAP()
};

extern Cmp4quadApp theApp;
