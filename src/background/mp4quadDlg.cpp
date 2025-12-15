

#include <cmath>
#include <direct.h>

#include "stdafx.h"
#include "mp4quad.h"
#include "mp4quadDlg.h"
#include ".\mp4quaddlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif




class CAboutDlg : public CDialog
{
public:
	CAboutDlg();


	enum { IDD = IDD_ABOUTBOX };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    


protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()






Cmp4quadDlg::Cmp4quadDlg(CWnd* pParent )
	: CDialog(Cmp4quadDlg::IDD, pParent)
{
	m_nWidth=-1;
	m_nHeight=-1;
	m_nOffsetX=0;
	m_nOffsetY=0;
	m_bHideTaskBar=false;
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void Cmp4quadDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(Cmp4quadDlg, CDialog)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	
	ON_WM_DESTROY()
	ON_WM_TIMER()
	ON_WM_ERASEBKGND()
	ON_WM_CTLCOLOR()
END_MESSAGE_MAP()




BOOL Cmp4quadDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	

	
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		CString strAboutMenu;
		strAboutMenu.LoadString(IDS_ABOUTBOX);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	
	
	SetIcon(m_hIcon, TRUE);			
	SetIcon(m_hIcon, FALSE);		

	//pDC->SetBkColor(RGB( 0, 0, 0 ));
	
	if(m_bHideTaskBar)
		MostraBarraExplorer(false);
	
	ReposWindow();

	
	ShowCursor(FALSE); 
	return TRUE;  
}

void Cmp4quadDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}





void Cmp4quadDlg::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); 

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
/*
		CPaintDC dc(this); // device context for painting
		dc.SetBkColor(RGB(0,0,0));
		CRect rc;
		GetClientRect(&rc);
		dc.FillSolidRect(&rc, RGB(60,60,60));
*/
		CDialog::OnPaint();
	}
}



HCURSOR Cmp4quadDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void Cmp4quadDlg::OnDestroy()
{
	CDialog::OnDestroy();

	if(m_bHideTaskBar)
		MostraBarraExplorer(true);

}

void Cmp4quadDlg::ReposWindow(void)
{
	if((m_nWidth <= 0)||(m_nHeight <= 0)){
		WindowToFullScreen();
		return;
	}
	CRect WndRect;
	WINDOWPLACEMENT lpwndpl;
	GetWindowPlacement(&lpwndpl);
	lpwndpl.rcNormalPosition.top = m_nOffsetY;
	lpwndpl.rcNormalPosition.left = m_nOffsetX;
	lpwndpl.rcNormalPosition.right = lpwndpl.rcNormalPosition.left + m_nWidth;
	lpwndpl.rcNormalPosition.bottom = lpwndpl.rcNormalPosition.top + m_nHeight;
	SetWindowPlacement(&lpwndpl); 
	return;
}







void Cmp4quadDlg::WindowToFullScreen(void)
{
	CRect WndRect;
	WINDOWPLACEMENT lpwndpl;
	GetWindowPlacement(&lpwndpl);
	lpwndpl.flags = WPF_RESTORETOMAXIMIZED;
	lpwndpl.showCmd = SW_SHOWMAXIMIZED;
	SetWindowPlacement(&lpwndpl); 
	GetClientRect(WndRect);
	m_nWidth = WndRect.Width();
	m_nHeight = WndRect.Height();
	m_nOffsetX = WndRect.left;
	m_nOffsetY = WndRect.top;
	
//	SetWindowPlacement(&lpwndpl); 
	return;
}





void Cmp4quadDlg::MostraBarraExplorer(bool bshow)
{
#ifdef _DEBUG
	return;
#endif 
	CWnd* pTaskBar = CWnd::FindWindow(_T("Shell_TrayWnd"),"");
	if(pTaskBar && ::IsWindow(*pTaskBar))
	{
		BOOL bWasToolBarVisible = pTaskBar->IsWindowVisible();
		if (bshow && (!bWasToolBarVisible)){
			pTaskBar->ShowWindow(SW_SHOW);
		} else if( (!bshow) && (bWasToolBarVisible)){
			pTaskBar->ShowWindow(SW_HIDE);
		}
	}
}


BOOL Cmp4quadDlg::PreTranslateMessage(MSG* pMsg)
{
	// TODO: Add your specialized code here and/or call the base class
	switch( pMsg->message )
	{
		case WM_KEYDOWN:
			if(pMsg->wParam == VK_ESCAPE) // Was it ESC?
			{
			   OnClose();
			}
			if(  (GetKeyState( VK_CONTROL ) < 0) && (pMsg->wParam == 0x43) ) //CTRL+C
			{
			   OnClose();
			}
			break;
		default: 
//			TRACE("CWebResourceDlg::PreTranslateMessage [%X]\n", pMsg->message);
			break;
	}

	return CDialog::PreTranslateMessage(pMsg);
}

BOOL Cmp4quadDlg::OnEraseBkgnd(CDC* pDC)
{
	// TODO: Add your message handler code here and/or call default
	pDC->SetBkColor(RGB( 0, 0, 0 ));
	CRect rc;
	GetClientRect(&rc);
	pDC->FillSolidRect(&rc, RGB(60,60,60));
	return TRUE;

	return CDialog::OnEraseBkgnd(pDC);
}

HBRUSH Cmp4quadDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);

	// TODO:  Change any attributes of the DC here
	pDC->SetBkColor(RGB( 0, 0, 0 ));
	CRect rc;
	GetClientRect(&rc);
	pDC->FillSolidRect(&rc, RGB(60,60,60));

	// TODO:  Return a different brush if the default is not desired
	return hbr;
}
