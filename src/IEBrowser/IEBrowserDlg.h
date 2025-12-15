// IEBrowserDlg.h : header file
//

#pragma once
#include "MInternetBrowser.h"
#include "mongoose.h"




// CIEBrowserDlg dialog
class CIEBrowserDlg : public CDHtmlDialog
{
// Construction
public:
	CIEBrowserDlg(CWnd* pParent = NULL);	// standard constructor

// Dialog Data
	enum { IDD = IDD_IEBROWSER_DIALOG, IDH = IDR_HTML_IEBROWSER_DIALOG };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support


// Implementation
private:
	struct mg_context *m_web_ctx;
	struct mg_context * web_InitContext();


	BOOL m_bWasToolBarVisible;

	void StartNavigation();
	void BringToFullscreen();
protected:
	HICON m_hIcon;

	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
	DECLARE_DHTML_EVENT_MAP()
public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	afx_msg void OnSize(UINT nType, int cx, int cy);
protected:
//	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
public:
	afx_msg void OnDestroy();
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg LRESULT OnMsgExitApp( WPARAM wParam, LPARAM lParam );
	afx_msg LRESULT OnMsgSetUrl( WPARAM wParam, LPARAM lParam );

private:
	void SaveDefaultImage(void);
	void SaveScreenshot(void);
public:
	afx_msg void OnClose();
};
