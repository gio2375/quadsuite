
#if !defined(CQUADMANAGER)
#define CQUADMANAGER

#include <eng_message_thread.h>
#include <cenpidprocess.h>
#include <tlab_config.h>
#include "quad_manager_defines.h"
#include "VodManager.h"

#include <mongoose.h>
#include <SDL.h>
#include <SDL_mutex.h>

typedef HANDLE pthread_mutex_t;

class CViewerManager;
class CUdpStreamRepeater;
class CDesktopSender;
class CDesktopRecorder;
class CUnitinfoNotifier;
class CTlabConfig;

class CQuadManager : public CEngMessageThread
{
private:
	//CEngMessageThread methods
	void ParseMsg(unsigned int type, void* param1, int param2);
	void PurgeMsg(unsigned int type, void* param1, int param2);

	time_t m_timeStart;
	bool m_bNeedStop;
	bool m_bNeedRestart;
	bool m_bInitialized;
	bool m_bQuadDisabled;
			
	CUdpStreamRepeater **m_pUdpStreamRepeaterArray;
	CDesktopSender *m_pDesktopSender;
	CDesktopRecorder *m_pDesktopRecorder;
	CUnitinfoNotifier **m_pUnitinfoNotifierArray;
	
	std::string m_sAgentVersion;
	
	CViewerManager **m_pViewerArray;

	
	std::string m_sFileStatus;
	
	int m_nRow, m_nCol;
	
	int m_nNumViewers;   
	//modalita' di funzionamento (MODE_QUAD, MODE_BROWSER, MODE_VIDEOWALL, MODE_FREESTANDING, MODE_DESKTOP, MODE_ALARM, MODE_DESKEXTEND)
	int m_nCurrentMode;
	int m_nPreviousMode;
	
	

	std::string m_sViewerAddress;
	
	int m_nScreenWidth, m_nScreenHeight, m_nScreenColordept, m_nScreenRefreshrate;

	
    int m_nPosX_array[16], m_nPosY_array[16]; 
	
	int m_nIdMatrix[4][4];

	CTlabConfig m_cfg_status;	
	CEnPidProcess m_PidBackground;
	CEnPidProcess m_PidCtrlManager;
	CEnPidProcess m_PidScheduler;
	CVodManager m_VodManager;

//	pthread_mutex_t m_mutex;     // Protects (max|num)_threads
	SDL_mutex *m_mutex;
protected:
	int GetPosX(int id);
	int GetPosY(int id);
	void ShowTaskbar(); //si mostra la barra di windows
	void HideTaskbar(); //si nasconde la barra di windows
	void StartBackground();//si mostra l'immagine di sfondo
	void StopBackground();//si toglie l'immagine di sfondo
	void StartCtrlManager();
	void StartDesktopRecorder();
	void StartActionScheduler();
	void StopActionScheduler();
	void PrintInfoModuleViewer(struct mg_connection *conn, int id, CViewerManager* pViewer,  std::string spaces, std::string sUrlBase);
	void PrintJsoninfo(struct mg_connection *conn);
	void PrintUnitinfoModuleViewer(struct mg_connection *conn, int id, CViewerManager* pViewer,  std::string spaces, std::string sUrlBase, bool extrainfo = false);
	void PrintJsoninfoModuleViewer(struct mg_connection *conn, int id, CViewerManager* pViewer,  std::string sUrlBase);
	void PrintBrowserRedirectPage(struct mg_connection *conn, CViewerManager* pViewer, std::string sUrlBase);
	void PrintBrowserZoomRedirectPage(struct mg_connection *conn, CViewerManager* pViewer, std::string sUrlBase);
	void PrintViewerRollingInfo(struct mg_connection *conn, CViewerManager* pViewer);
	std::string LoadUnitinfo(std::string sUrlBase);
	std::string GetUnitinfoModuleViewer(int id, CViewerManager* pViewer, std::string sUrlBase, bool extrainfo = false);
	std::string GetJsoninfoModuleViewer(int id, CViewerManager* pViewer, std::string sUrlBase, bool extrainfo = false);
	std::string GetViewerRollingInfo(CViewerManager* pViewer);
	std::string GetViewerRollingJsoninfo(CViewerManager* pViewer);

	
	void CambiaRisoluzione(bool bForce = false);
	void KillApplication(std::string app);
	void KillApplicationByQuery(std::string app, std::string cmdline);
	bool RunCommandSilent(char* strCommand, int maxWait = 1);
	void KillBrowsers();
	void CleanAlarms();

	bool LoadStatus(int requested_mode = MODE_UNKNOWN);
	
	bool SaveStatus(std::string sFileStatus = std::string(""));
	bool LoadConfigFromArchive(std::string configname);


	void DeleteAllViewers();
	bool AllocaStreamViewers(int new_num_viewers);
	bool AllocaBrowserViewer();
	bool AllocaVideowallViewer();
	bool AllocaVideowallViewer2(int x, int y, int w, int h);
	bool AllocaFreestandingViewers();
	bool AllocaAlarmViewers();
	void DeleteAllUnitinfoNotifiers();
	bool AllocaUnitinfoNotifiers();
	void DeleteAllRepeaters();
	bool AllocaRepeaters();
	bool AllocaDesktopMode();
	void DeleteDesktopSender();
	bool AllocaDesktopSender();
	void DeleteDesktopRecorder();
	bool AllocaDesktopRecorder();
	void DeleteDesktopExtender();
	bool AllocaDesktopExtender();
	CViewerManager* GetFreeViewer();
	CViewerManager* GetViewerByEventId(std::string eventId);
	CViewerManager* GetViewerById(int id);
	CUdpStreamRepeater* GetFreeRepeater();
	CUdpStreamRepeater* GetRepeaterByHeartbeat(std::string hbt);
	CUdpStreamRepeater* GetRepeaterById(int id);
	CUnitinfoNotifier* GetFreeNotifier();
	CUnitinfoNotifier* GetSleepingNotifier();
	CUnitinfoNotifier* GetNotifierByService(std::string service);
	CUnitinfoNotifier* GetNotifierById(int id);


	bool GetZoomBounds(int id_viewer, int factor, int *pZoomArray, int *zoom_posx, int *zoom_posy);
	int GetIdFromXY(int x, int y);
	void FindMonitorInfo();
	void FindPrimaryDesktopInfo();
	bool InitAlarmMode(void);
	bool ExitFromAlarmMode(void);
	bool SendNotifyToVideomanager();
	bool ExitFromDesktopExtenderMode(void);

	bool StartGetUnitinfoThread(void);
	void StopGetUnitinfoThread(void);
	bool StartDailyOperationsThread(void);
	void StopDailyOperationsThread(void);
	bool StartGetSnapshotThread(void);
	void StopGetSnapshotThread(void);
	bool StartCheckStatusThread(void);
	void StopCheckStatusThread(void);
public:
    //CEngMessageThread messages
	static const int MSG_TYPE_CALL_URL = MSG_THREAD_USER + 1;	
	static const int MSG_TYPE_CHECKVIEWER_HEARTBEAT = MSG_THREAD_USER + 2;
	static const int MSG_TYPE_STOPVIEWER = MSG_THREAD_USER + 3;

	CQuadManager(void);
	virtual ~CQuadManager(void);

	int GetNumRows(){return m_nRow;};
	int GetNumCols(){return m_nCol;};
	int GetNumViewers(){return m_nNumViewers;};
	
	bool InitManager(char* error = 0);
	void VerifyWebServer();
	bool IsDisabled(){ return m_bQuadDisabled; };
	bool IsEnabled(){ return !m_bQuadDisabled; };

	void CheckViewersStatus();
	void CheckRepeatersStatus();
	void CheckUnitinfoNotifiersStatus();
	void CheckDesktopSenderStatus();
	void CheckDesktopRecorderStatus();
	void CheckDiskSpace();
	void CheckCpuUsage();
	void CheckMemoryUsage();
	void GetViewersSnapshot();
	
	
//	void Log(int level, const char fmt[], ...);
	void GetLogFile(char *pLogFile);

	void SaveLastConfig();
	void RestoreLastConfig();
	
	void DestroyManager();

	std::string GetUnitinfoModule(bool bForceReload = false);

	
	void SetNeedStop(bool val = true) { m_bNeedStop = val; };
	bool WantStop() { return m_bNeedStop; };

	void SetNeedRestart(bool val = true) { m_bNeedRestart = val; };
	bool WantRestart() { return m_bNeedRestart; };


	void setAgentVersion(std::string version){m_sAgentVersion=version;};
	int GetCurrentMode(void){return m_nCurrentMode;}; 
	
	int GetPreviousMode(void){return m_nPreviousMode;}; 
	void SetPreviousMode(int oldMode){m_nPreviousMode=oldMode;}; 

	std::string web_get_param_post(const struct mg_request_info *request_info, const char *post_data, const char *paramName, const int paramLenght = 128);
	std::string web_get_param(const struct mg_request_info *request_info, const char *paramName, const int paramLenght = 128, const char *post_data = NULL);
	std::string web_get_postdata(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_show_xml_cmd_response(struct mg_connection *conn, std::string command, std::string result, std::string error, bool addUnitinfo = true);
	void web_show_404(struct mg_connection *conn, const struct mg_request_info *request_info, void *user_data);
	void web_manage_unitinfo_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_commandinfo_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_info_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_reboot_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_restart_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_exit_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_check_update_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_browser_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_restore_browser_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_setparam_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_configure_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_safetyconf_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_connect_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_disconnect_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_disconnect_vw_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_killdecoder_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_zoom_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_setlabel_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_stop_browser_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_browser_redirect_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_browser_zoom_redirect_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_magnify_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_vw_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_stop_vw_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_quad_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_svg_image_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_preview_page(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_get_image_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_stop_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_connect_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_disconnect_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_reset_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_modify_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_move_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_preview_fs_page(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_repeater_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_stop_repeater_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_repeater_heartbeat_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_licensed_requests(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_desktop_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_stop_desktop_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_desktop_sender_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_stop_desktop_sender_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_desktop_sender_heartbeat_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void * web_manage_get_shot_php_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void * web_manage_browser_shot_php_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_echo_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_playlist_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_safetyconnect_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_rolling_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_viewerinfo_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_config_xml_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_config_get_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_config_put_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_config_save_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_config_load_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_config_delete_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_config_list_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_clock_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_alarm_start_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_alarm_stop_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_alarm_clear_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_notify_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_stop_notify_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_start_deskextend_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_stop_deskextend_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_setviewerloglevel_request(struct mg_connection *conn, const struct mg_request_info *request_info);

	//gestione login e sessioni
	struct session* web_create_session(std::string address, const char *id = NULL, bool hasCookie = false);
	struct session* web_get_session(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_destroy_session(struct session *s);
	void web_redirect_to(struct mg_connection *conn, std::string location, const char* extraHeader);
	void web_manage_login_request(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_logout_request(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_internal_login(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_external_login(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_authorized_requests(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_admin_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_quad_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_viewer_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_browser_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_videowall_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_fs_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_new_viewer_fs_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_viewer_fs_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_desktop_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_alarm_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_repeater_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_repeater_config_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_desktop_sender_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_show_error_page(struct mg_connection *conn, std::string msg, std::string nextPage, struct session *s);
	void web_show_response_page(struct mg_connection *conn, std::string title, std::string msg, std::string nextPage, struct session *s);
	void web_manage_notifier_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_notifier_config_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_desktop_extender_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);

#ifdef PBLICENSE_LIB
	void ShowLicenseAlert();
	void VerifyLicense();
	void web_manage_license_request(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_license_create_request(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s);
	void web_manage_update_license_request(struct mg_connection *conn, const struct mg_request_info *request_info);
	void web_manage_delete_license_request(struct mg_connection *conn, const struct mg_request_info *request_info);
#endif //PBLICENSE_LIB
private:
	struct mg_context * m_web_ctx;
	struct mg_context * web_InitContext();
	std::string FindWebAddress(void);
	std::string FindHostname(void);
	int GetUptime(void);
	char fromHexEscape(const char* aString);
	std::string toHexEscape(char val);
	std::string Escape(std::string aString);
	void ShutdownWeb();
	void SetCurrentMode(int newMode){m_nCurrentMode=newMode;}; 
	std::string GetUrlBase();
	time_t m_timeLastSnapshot;
	bool ChangeManagerMode(int newMode);
	

#ifdef _WIN32
	HANDLE m_hThread_GetUnitinfo;
	static DWORD WINAPI Thread_GetUnitinfoCallback(void *param);	
	HANDLE m_hThread_DailyOperations;
	static DWORD WINAPI Thread_DailyOperationsCallback(void *param);	
	HANDLE m_hThread_GetSnapshot;
	static DWORD WINAPI Thread_GetSnapshotCallback(void *param);	
	HANDLE m_hThread_CheckStatus;
	static DWORD WINAPI Thread_CheckStatusCallback(void *param);	
#else
	pthread_t m_hThread_GetUnitinfo;
	static void *Thread_GetUnitinfoCallback(void *param);
	pthread_t m_pThread_DailyOperations;
	static void *Thread_DailyOperationsCallback(void *param);
	pthread_t m_pThread_GetSnapshot;
	static void *Thread_GetSnapshotCallback(void *param);
	pthread_t m_pThread_CheckStatus;
	static void *Thread_CheckStatusCallback(void *param);
#endif
	int Thread_GetUnitinfo();
	int Thread_DailyOperations();
	int Thread_GetSnapshot();
	int Thread_CheckStatus();
};


#endif 
