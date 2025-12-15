
// SenderMgrDlg.h : file di intestazione
//

#pragma once
#include "mongoose.h"
#include <dshow.h>

typedef HANDLE pthread_mutex_t;

class CScreenCapture;

#define MAIN_W 520
#define MAIN_H 280
#define SETTINGS_W 900
#define SETTINGS_H 460
#define GRABBER_SETTINGS_W 850
#define GRABBER_SETTINGS_H 580
#define LICENSE_W 800
#define LICENSE_H 400
#define ANYWALL_SETTINGS_W 750
#define ANYWALL_SETTINGS_H 480
#define ADVANCED_SETTINGS_W 950
#define ADVANCED_SETTINGS_H 640
#define CODEC_SETTINGS_W 750
#define CODEC_SETTINGS_H 450
#define MANUAL_SETTINGS_W 900
#define MANUAL_SETTINGS_H 550

#define MAIN_PAGE 1
#define SETTINGS_PAGE 2
#define GRABBER_SETTINGS_PAGE 3
#define LICENSE_PAGE 4
#define ANYWALL_SETTINGS_PAGE 5
#define ADVANCED_SETTINGS_PAGE 6
#define CODEC_SETTINGS_PAGE 7
#define MANUAL_SETTINGS_PAGE 7

#define CONFIG_FILENAME "SenderMgr.dat"

#ifdef PBLICENSE_LIB
#define ID_TIMER_CONTROL_LICENSE		1
#define CONTROL_LICENSE_MINUTES			60
#endif

#define ID_TIMER_CHECK_STATUS		2

#ifdef DEMO_VERSION
#define DEMO_VERSION_DIFF_TIME		365/*giorni*/ * 24/*ore*/ * 60/*minuti*/ * 60/*secondi*/
//#define DEMO_VERSION_DIFF_TIME		4/*ore*/ * 60/*minuti*/ * 60/*secondi*/
#endif

// finestra di dialogo CSenderMgrDlg
class CSenderMgrDlg : public CDHtmlDialog
{
	DECLARE_DYNCREATE(CSenderMgrDlg)
// Costruzione
public:
	void InviaNotificaAnywall();
	void CercaAggiornamenti();
	void StartWindowSearch();
	void SalvaConfigurazioneAnywallStreaming(LPCSTR sendstreamUrl, LPCSTR sendstreamMethod, LPCSTR sendstreamUseDefault);
	void SalvaConfigurazioneAnywallNotify(LPCSTR notifyUrl);
	void SalvaConfigurazioneSoftwareUpdate(LPCSTR software_update_url);
	void SalvaLicenza(LPCSTR licenza);
	void SalvaImpostazioniGrabber(LPCSTR width, 
							  LPCSTR height, 
							  LPCSTR start_x, 
							  LPCSTR start_y, 
							  LPCSTR maxFps,
							  LPCSTR windowTitle,
							  LPCSTR AudioDshowFilter);
	void SalvaImpostazioniManuali(LPCSTR destAddress, 
							  LPCSTR destPort, 
							  LPCSTR sdp, 
							  LPCSTR label, 
							  LPCSTR ftpProtocol, 
							  LPCSTR ftpAddress, 
							  LPCSTR ftpDir, 
							  LPCSTR ftpUser, 
							  LPCSTR ftpPwd, 
							  LPCSTR audioActive, 
							  LPCSTR destAudioPort);
	void SalvaProfiloCodec(LPCSTR id);
	void SalvaImpostazioniCodec(LPCSTR width, 
							  LPCSTR height, 
							  LPCSTR bitrate, 
							  LPCSTR framerate, 
							  LPCSTR gop,
							  LPCSTR audioActive);
	void CambiaLingua(LPCSTR langid);
	void PrintLog(LPCSTR text);
	void SendToVideowall_old(LPCSTR videoaddr, LPCSTR videoport, LPCSTR bstatic);
	bool CallJScript(const CString strFunc,CComVariant* pVarResult = NULL);
	bool CallJScript(const CString strFunc,const CString strArg1,CComVariant* pVarResult = NULL);
	bool CallJScript(const CString strFunc,const CString strArg1,const CString strArg2,CComVariant* pVarResult = NULL);
	bool CallJScript(const CString strFunc,const CString strArg1,const CString strArg2,const CString strArg3,CComVariant* pVarResult = NULL);
	bool CallJScript(const CString strFunc,const CStringArray& paramArray,CComVariant* pVarResult = NULL);
	HRESULT STDMETHODCALLTYPE TranslateAccelerator (LPMSG lpMsg, const GUID *pguidCmdGroup, DWORD nCmdID);
	HRESULT STDMETHODCALLTYPE ShowContextMenu (DWORD dwID, POINT * ppt, IUnknown * pcmdtReserved, IDispatch * pdispReserved);
	void *web_handle_call(struct mg_connection *conn, struct mg_request_info *request_info);
	CSenderMgrDlg(CWnd* pParent = NULL);	// costruttore standard

// Dati della finestra di dialogo
	enum { IDD = IDD_SENDERMGR_DIALOG, IDH = IDR_HTML_SENDERMGR_DIALOG };


	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// supporto DDX/DDV

	HRESULT OnButtonOK(IHTMLElement *pElement);
	HRESULT OnButtonSettings(IHTMLElement *pElement);
	HRESULT OnButtonGrabberSettings(IHTMLElement *pElement);
	HRESULT OnButtonStart(IHTMLElement *pElement);
	HRESULT OnButtonStop(IHTMLElement *pElement);
	HRESULT OnButtonMain(IHTMLElement *pElement);
	HRESULT OnButtonLicense(IHTMLElement *pElement);
	HRESULT OnButtonAnywall(IHTMLElement *pElement);
	HRESULT OnButtonAdvancedSettings(IHTMLElement *pElement);
	HRESULT OnButtonCodecSettings(IHTMLElement *pElement);
	HRESULT OnButtonManualSettings(IHTMLElement *pElement);

	static const CString GetSystemErrorMessage(DWORD dwError);

// Implementazione
protected:
	int m_iCurrentPage;
	HICON m_hIcon;

	// Funzioni generate per la mappa dei messaggi
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
	DECLARE_DHTML_EVENT_MAP()
	DECLARE_DISPATCH_MAP()
	DECLARE_EVENTSINK_MAP()
	void Hack_OnBeforeNavigate2(LPDISPATCH pDisp, VARIANT FAR* URL, VARIANT FAR* Flags, VARIANT FAR* TargetFrameName, VARIANT FAR* PostData, VARIANT FAR* Headers, BOOL FAR* Cancel);

	void KillApplication(std::string app);
	bool StartScreenCaptureProcess(std::string hbt_msg = "");
	void DeleteScreenCaptureProcess();
	bool AllocaScreenCaptureProcess();


// Implementation
private:
	CScreenCapture *m_pScreenCapture;
	struct mg_context *m_web_ctx;
	struct mg_context * web_InitContext();
	std::string FindWebAddress(void);
	void web_set_option(char **options, const char *name, const char *value);
	pthread_mutex_t m_mutex;     // Protects (max|num)_threads
	time_t m_timeStart;
	bool m_bNeedStop;
	bool GetJScript(CComPtr<IDispatch>& spDisp);
	CComPtr<IHTMLDocument2> m_pphtmlDoc;

	void web_show_xml_cmd_response(struct mg_connection *conn, std::string command, std::string result, std::string error);
	void web_show_404(struct mg_connection *conn, const struct mg_request_info *request_info, void *user_data);
	void web_manage_reboot_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_restart_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_exit_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_check_update_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_unitinfo_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_setparam_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_admin_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_mainpage_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_screen_capture_set_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_stop_screen_capture_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_screen_capture_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_encalive_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_videomanager_notify_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_sdp_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_heartbeat_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_stream_session_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_anywall_redirect_request(struct mg_connection *conn, const struct mg_request_info *request_info);
#ifdef PBLICENSE_LIB
	void web_manage_license_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_update_license_request(struct mg_connection *conn, const struct mg_request_info *request_info);
#endif
	std::string web_get_param(const struct mg_request_info *request_info, const char *paramName, const int paramLenght = 128);
	std::string web_get_param(const char *query_string, const char *post_data, const char *paramName);
	std::string web_get_postdata(struct mg_connection *conn, int maxBytes = 150000);
	void web_show_error_page(struct mg_connection *conn, std::string msg, std::string nextPage);
	void web_show_response_page(struct mg_connection *conn, std::string title, std::string msg, std::string nextPage);
	bool SendNotifyToVideomanager();
	std::string GetUnitinfo();
	int GetUptime(void);
	HRESULT EnumerateDevices(REFGUID category, IEnumMoniker **ppEnum);
	void FindDshowDeviceInfo();
public:
	virtual void OnFinalRelease();
	BOOL IsExternalDispatchSafe() { return TRUE; }
	virtual void OnDocumentComplete(LPDISPATCH pDisp, LPCTSTR szUrl);
	afx_msg void OnDestroy();
	afx_msg LRESULT OnMsgExitApp( WPARAM wParam, LPARAM lParam );
	afx_msg LRESULT OnMsgRestartApp( WPARAM wParam, LPARAM lParam );
	afx_msg LRESULT OnMsgStopSender( WPARAM wParam, LPARAM lParam );
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnClose();
};
