

#pragma once



class Cmp4quadDlg : public CDialog
{
	
public:
	int m_nWidth;
	int m_nHeight;
	int m_nOffsetX;
	int m_nOffsetY;
	bool m_bHideTaskBar;
	Cmp4quadDlg(CWnd* pParent = NULL);	

	
	enum { IDD = IDD_MP4QUAD_DIALOG };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	


	
protected:
	HICON m_hIcon;
	
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnDestroy();
private:

	
	void ReposWindow(void);
	void WindowToFullScreen(void);

	
	void MostraBarraExplorer(bool bshow);

public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
};
