


#include "stdafx.h"
#include "mp4quad.h"
#include "mp4quadDlg.h"
//#include "CmdLine.h"
#include <stdlib.h>
#include <string>
#include "PBCmdLineLib.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif




BEGIN_MESSAGE_MAP(Cmp4quadApp, CWinApp)
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()




Cmp4quadApp::Cmp4quadApp()
{
	
	
}




Cmp4quadApp theApp;




BOOL Cmp4quadApp::InitInstance()
{
	// our cmd line parser object
//	CCmdLine cmdLine;
	bool bHideTaskBar=false;
	int nWidth=-1;
	int nHeight=-1;
	int nOffsetX=0;
	int nOffsetY=0;
/*
	// parse the command line.
	if (cmdLine.SplitLine(__argc, __argv) > 0)
	{
		bHideTaskBar = cmdLine.HasSwitch("-hidetaskbar");
		g_config.pos_x = cmdLine.Get( "-x", "40");
	}	
*/
	CMDLINE_INIT(999);
	int ret = CMDLINE_PARSE_ARGS(__argc, __argv);

	// our cmd line parser object
	bHideTaskBar = CMDLINE_HAS_SWITCH("-hidetaskbar");
	nWidth = CMDLINE_GET_INT( "-w", "-1");
	nHeight = CMDLINE_GET_INT( "-h", "-1");
	nOffsetX = CMDLINE_GET_INT( "-x", "0");
	nOffsetY = CMDLINE_GET_INT( "-y", "0");
	
	
	InitCommonControls();

	CWinApp::InitInstance();

	AfxEnableControlContainer();

	
	
	
/////   Setta il colore dei dialog dell'applicazione §(BK eTESTO)/////   /////
	SetDialogBkColor( RGB(0, 0, 0), RGB(255, 255, 255) );
	
	
	
	
	SetRegistryKey(_T("AutostradeTech"));

	Cmp4quadDlg dlg;
	dlg.m_bHideTaskBar = bHideTaskBar;
	dlg.m_nWidth = nWidth;
	dlg.m_nHeight = nHeight;
	dlg.m_nOffsetX = nOffsetX;
	dlg.m_nOffsetY = nOffsetY;
	m_pMainWnd = &dlg;
	INT_PTR nResponse = dlg.DoModal();
	if (nResponse == IDOK)
	{
		
		
	}
	else if (nResponse == IDCANCEL)
	{
		
		
	}

	
	
	return FALSE;
}
