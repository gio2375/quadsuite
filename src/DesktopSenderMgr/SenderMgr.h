
// SenderMgr.h : file di intestazione principale per l'applicazione PROJECT_NAME
//

#pragma once

#ifndef __AFXWIN_H__
	#error "includere 'stdafx.h' prima di includere questo file per PCH"
#endif

#include "resource.h"		// simboli principali

#include ".\senderconfig.h"
extern CSenderConfig g_config;

#include "LanguageSupport.h" // <-- Add this line

// CSenderMgrApp:
// Vedere SenderMgr.cpp per l'implementazione di questa classe
//

class CSenderMgrApp : public CWinAppEx
{
public:
	CSenderMgrApp();

	CLanguageSupport m_LanguageSupport; // <-- Add this line (in a public part of the class)

// Override
	public:
	virtual BOOL InitInstance();

// Implementazione

	DECLARE_MESSAGE_MAP()
};

extern CSenderMgrApp theApp;