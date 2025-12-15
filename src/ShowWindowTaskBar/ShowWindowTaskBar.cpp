// ShowWindowTaskBar.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include "ShowWindowTaskBar.h"
#include "CmdLine.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#define PROGRAM_NAME "ShowWindowTaskBar"
#define PROGRAM_VERSION "1.0.1"


// The one and only application object

CWinApp theApp;

using namespace std;


static void usage()
{
	printf("%s versione %s\n", PROGRAM_NAME, PROGRAM_VERSION);	
	printf("OPZIONI:\n");
	printf("-show : mostra la task bar di Windows ed esce\n");
	printf("-hide : nasconde la task bar di Windows ed esce\n");
	printf("-help : stampa l'help ed esce\n");
}

void showWindowTaskBar()
{
  	CWnd* pTaskBar = CWnd::FindWindow(_T("Shell_TrayWnd"),"");
	if(pTaskBar && ::IsWindow(*pTaskBar))
	{
		bool bWasToolBarVisible = pTaskBar->IsWindowVisible();
		if(!bWasToolBarVisible)
			pTaskBar->ShowWindow(SW_SHOW);
	}
}

void hideWindowTaskBar()
{
  	CWnd* pTaskBar = CWnd::FindWindow(_T("Shell_TrayWnd"),"");
	if(pTaskBar && ::IsWindow(*pTaskBar))
	{
		bool bWasToolBarVisible = pTaskBar->IsWindowVisible();
		if(bWasToolBarVisible)
			pTaskBar->ShowWindow(SW_HIDE);
	}
}
int _tmain(int argc, TCHAR* argv[], TCHAR* envp[])
{
	int nRetCode = 0;

	// initialize MFC and print and error on failure
	if (!AfxWinInit(::GetModuleHandle(NULL), NULL, ::GetCommandLine(), 0))
	{
		// TODO: change error code to suit your needs
		_tprintf(_T("Fatal Error: MFC initialization failed\n"));
		nRetCode = 1;
	}
	else
	{
		// our cmd line parser object
		CCmdLine cmdLine;

		// parse the command line.
		if (cmdLine.SplitLine(argc, argv) > 0)
		{
			//mostra la barra
			if(cmdLine.HasSwitch("-show"))
			{
				showWindowTaskBar();
				return 0;
			}
			//mostra la barra
			else if(cmdLine.HasSwitch("-hide"))
			{
				hideWindowTaskBar();
				return 0;
			}
			//mostra le opzioni
			else if(cmdLine.HasSwitch("-help"))
			{
				usage();
				return 0;
			}
		}
		usage();
		return -1;

	}

	return nRetCode;
}
