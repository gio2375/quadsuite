

#if !defined(CVIEWERMANAGER)
#define CVIEWERMANAGER



#include <eng_message_thread.h>
#include <cenpidprocess.h>
#include <eng_log.h>
#include "Mp4ProxyUtils.h"
#include "VodManager.h"

extern CEngLog g_logger;

#include "quad_manager_defines.h"

class CViewerManager : public CEngMessageThread, CEngLogLoggable
{

	//CEngMessageThread methods
	void ParseMsg(unsigned int type, void* param1, int param2);
	void PurgeMsg(unsigned int type, void* param1, int param2);

	CEnPidProcess m_PidViewer;	
	
	std::string m_sViewerWebAddress;
	int m_nViewerWebPort;
	
	std::string m_sViewerLogFile;
	int m_nViewerLogLevel;
	
	std::string m_sViewerVersion;
	
	std::string m_sFileStatus;

	int m_nCountMalfunctions;  
	time_t m_timeLastMalfunction;
	time_t m_timeLastHeartbeat;

	//tipo di viewer (STREAM_MVIEWER2, BROWSER_VIEWER, STREAM_XVIEWER, IEBROWSER_VIEWER)
	int m_nViewerType;
	//modalita' di funzionamento del viewer (MODE_QUAD, MODE_BROWSER, MODE_VIDEOWALL, MODE_FREESTANDING, MODE_DESKTOP, MODE_ALARM, MODE_DESKEXTEND)
	int m_nViewerMode;
	
	int m_nId;
	
	// posizioni e zoom nella griglia (in modalita' MODE_QUAD)
	int m_nPosX, m_nPosY;
	int m_nZoomFactor, m_nZoomPosX, m_nZoomPosY;
	
	//larghezza e altezza del viewer in pixel
	int m_w, m_h;

	//viewer free-standing
	double m_fs_x, m_fs_y, m_fs_w, m_fs_h;
	double m_fs_magnify_x, m_fs_magnify_y, m_fs_magnify_w, m_fs_magnify_h;
	
	int m_nMagnifyRows, m_nMagnifyCols, m_nMagnifyRow, m_nMagnifyCol;

	//stato del viewer
	std::string m_sStatus;
	time_t m_timeStartViewer;
	std::string m_viewerValidationTime;
	
	//parametri per gli stream live da telecamera
	std::string m_sCodec;
	std::string m_sVideoAddr;
	int m_nVideoPort;
	std::string m_sRtsp_url;
	std::string m_sJpg_url;
	std::string m_sTunnelUrl;
	std::string m_sPlaylistUrl;
	std::string m_sRollingUrl;
	//parametri aggiuntivi degli stream live
	std::string m_sLabel;
	std::string m_sLabel2;
	std::string m_sExtraInfo;
	std::string m_sC_tel;
	std::string m_sMediaType;
	std::string m_sBorderColor;
	std::string m_sBorderSize;
	std::string m_sLogo;
	int m_nViewerTimeout;

	//parametri per il browser
	std::string m_sBrowserUrl;
	std::string m_sBrowserPostData;
	int m_nBrowserRefreshrate;
	std::string m_sBrowserType;

	//parametri per il videowall
	std::string m_sVideowallId;

	//parametri per heartbeat
	std::string m_sHbtUrl;

	//parametri comuni
	std::string m_sScreenshotPath;
	std::string m_sThumbnailPath;

	//VOD request
	vod_request m_vod;
	
	std::string PrepareViewerCmdLine();
	std::string PrepareBrowserCmdLine();
	std::string PrepareVideowallCmdLine();
	std::string PrepareFreestandingViewerCmdLine();
	std::string PrepareAlarmCmdLine();
	std::string PrepareDesktopExtenderCmdLine();

	void DeleteFile(std::string path);
	std::string GetStatusFromViewer(void);
	void SaveStatus();
public:
	
    
	static const int MSG_TYPE_START_VIEWER = MSG_THREAD_USER + 1;
	
	static const int MSG_TYPE_RESPAWN = MSG_THREAD_USER + 2;
	
	static const int MSG_TYPE_KILLVIEWER = MSG_THREAD_USER + 3;

	static const int MSG_TYPE_SNAPSHOT = MSG_THREAD_USER + 4;

	static const int MSG_TYPE_TOPMOST = MSG_THREAD_USER + 5;

	

	CViewerManager(CEngLog *pLogger, int id, int posx, int posy, int w, int h,
							   int nViewerWebPort, std::string sViewerWebAddress, 
							   std::string sViewerLogFile, int nViewerLogLevel, 
							   int nViewerType = STREAM_MVIEWER2, int nViewerMode = MODE_QUAD);

	//freestanding constructor
	CViewerManager(CEngLog *pLogger, int id, 
								int nViewerWebPort, std::string sViewerWebAddress,
								std::string sViewerLogFile, int nViewerLogLevel, 
							    int nViewerType = STREAM_XVIEWER, int nViewerMode = MODE_FREESTANDING);
	//desktop constructor
	CViewerManager(CEngLog *pLogger, int id, int nViewerWebPort, std::string sViewerWebAddress);
	~CViewerManager(void);

	
	bool LoadConfig();
	bool SaveConfig(std::string sFileStatus = std::string(""));

	
	
	
	bool MagnifyViewer(int magnify_rows, int magnify_cols, int magnify_row, int magnify_col);
	
	bool StartViewer(void);
	
	bool StartViewer(int w, int h);
	
	bool StartViewer(std::string sCodec, std::string sRtsp_url, std::string sJpg_url, 
								 std::string sVideoAddr, int nVideoPort, 
								 std::string sTunnelUrl, std::string sMediaType,
								 std::string sLabel, std::string sC_tel, 
								 std::string sBorderColor, std::string sBorderSize,
								 int magnify_rows, int magnify_cols, int magnify_row, int magnify_col,
								 std::string sUrl, std::string sPostdata, int nRefreshrate, 
								 std::string sVideowallId, std::string sHbtUrl,
								 std::string sExtraInfo);

	bool StartPlaylistViewer(std::string sPlaylistUrl, std::string sLabel, std::string sC_tel, 
								 std::string sBorderColor, std::string sBorderSize,
								 int magnify_rows, int magnify_cols, int magnify_row, int magnify_col,
								 std::string sExtraInfo);
	bool StartRollingViewer(std::string sRollingUrl, std::string sLabel, std::string sC_tel, 
								 std::string sBorderColor, std::string sBorderSize,
								 int magnify_rows, int magnify_cols, int magnify_row, int magnify_col,
								 std::string sExtraInfo);

	bool StartBrowser(std::string sUrl, std::string sPostdata, int nRefreshrate, std::string sType, std::string sExtraInfo);
	bool StartBrowser();
	void StopBrowser();
	
	bool StartViewer(int new_zoom_factor, int zoom_posx, int zoom_posy);

	bool StartVideowall();
	bool StartVideowall(std::string sCodec, std::string sRtsp_url, std::string sJpg_url, 
						 std::string sVideoAddr, int nVideoPort,
						 std::string sTunnelUrl, std::string sMediaType, std::string sC_tel,
						 int magnify_rows, int magnify_cols, int magnify_row, int magnify_col,
						 std::string sUrl, std::string sPostdata, int nRefreshrate,
						 std::string sVideowallId, std::string sHbtUrl,
						 std::string sExtraInfo,
						 std::string sLabel);
	bool StartFreestandingViewer();
	bool StartFreestandingViewer(double x, double y, double w, double h, double zoom_x, double zoom_y, double zoom_w, double zoom_h);
	bool StartFreestandingViewer(double x, double y, double w, double h,
								 std::string sCodec, std::string sRtsp_url, std::string sJpg_url, 
								 std::string sVideoAddr, int nVideoPort, 
								 std::string sTunnelUrl, std::string sMediaType,
								 std::string sLabel, std::string sC_tel, 
								 std::string sBorderColor, std::string sBorderSize,
								 double zoom_x, double zoom_y, double zoom_w, double zoom_h,
								 std::string sUrl, std::string sPostdata, int nRefreshrate,
								 std::string sVideowallId, std::string sHbtUrl,
								 std::string sExtraInfo);
	void StopFreestandingViewer();
	bool IsFree(){return (m_fs_w<=0 && m_fs_h<=0);};


	bool StartAlarmViewer();
	bool StartAlarmViewer(double x, double y, double w, double h);
	bool StartAlarmViewer(double x, double y, double w, double h,
								 std::string sCodec, std::string sRtsp_url, std::string sJpg_url, 
								 std::string sVideoAddr, int nVideoPort, 
								 std::string sTunnelUrl, std::string sMediaType,
								 std::string sLabel, std::string sC_tel, 
								 std::string sBorderColor, std::string sBorderSize,
								 std::string sHbtUrl,
								 std::string sEventId, std::string sExtraInfo,
								 std::string sLogo,
								 int nAlarmTimeout);
	bool StartAlarmRolling(double x, double y, double w, double h,
								 std::string sRollingUrl, std::string sLabel, std::string sC_tel, 
								 std::string sBorderColor, std::string sBorderSize,
								 std::string sEventId, std::string sExtraInfo,
								 std::string sLogo,
								 int nAlarmTimeout);
	void StopAlarmViewer();

	bool StartDesktopExtender(std::string host, int port, std::string sPwd);
	bool StartDesktopExtender();
	void StopDesktopExtender();


	bool IsRolling(){return (!m_sRollingUrl.empty());};
	bool IsPlaylist(){return (!m_sPlaylistUrl.empty());};

	void CopyFromViewer(CViewerManager* pViewer);

	bool StartIdleViewer();
	
	bool RespawnViewer();
	bool RequestSnapshot();
	bool GetSnapshot();
	void DeleteSnapshot();

	
	bool ResetZoom(void);
	
	bool setDefaultValues(void);

	bool ResetInfo(int id, int posX, int posY);

	
	bool SetLabel(std::string sNewLabel, std::string sNewLabel2);
	bool SetLogLevel(int sNewLevel);
	
	
	int GetUptime(void){return m_PidViewer.GetUptime();};
	std::string GetValidationTime(void){ return m_viewerValidationTime;};
	void SetValidationTime();
	void ResetValidationTime(){ m_viewerValidationTime = std::string("0");};

	
	bool KillViewer(void);

	std::string GetViewerAddress(void){ return m_sViewerWebAddress;};
	int GetViewerPort(void){return m_nViewerWebPort;};
	
	std::string GetViewerVersion(void){ return m_sViewerVersion;};
	
	int GetActualPosX(void);
	int GetActualPosY(void);
	
	int GetZoomFactor(void){return m_nZoomFactor;};
	
	int GetOriginalPosX(void) { return m_nPosX; };
	int GetOriginalPosY(void) { return m_nPosY; };

	int GetTop(void);
	int GetLeft(void);
	int GetWidth(void);
	int GetHeight(void);

	int GetId(){return m_nId;};
	std::string GetStatus(void){return m_sStatus;};
	bool IsActive(void){return m_sStatus == VIEWER_STATUS_ACTIVE;};
	bool IsInactive(void){return m_sStatus == VIEWER_STATUS_INACTIVE;};
	bool IsPaused(void){return m_sStatus == VIEWER_STATUS_PAUSED;};
	bool IsMalfunction(void){return m_sStatus == VIEWER_STATUS_MALFUNCTION;};
	
	

	int GetViewerMode(void){return m_nViewerMode;};
	std::string PrintViewerMode(void);
	int GetViewerType(void){return m_nViewerType;};
	std::string PrintViewerType(void);
	std::string GetBrowserUrl(void){return m_sBrowserUrl;};
	std::string PrintBrowserUrl(void){return utf8_encode(m_sBrowserUrl);};
	std::string GetBrowserPostdata(void){if(m_sBrowserPostData.empty()) return std::string("not present"); else return std::string("present");};
	std::string GetBrowserPostdataRaw(void){return m_sBrowserPostData;};
	int GetBrowserRefreshrate(void){return m_nBrowserRefreshrate;};
	std::string GetBrowserType(void){return m_sBrowserType;};
	std::string GetBorderColor(){return m_sBorderColor;};
	std::string GetBorderSize(){return m_sBorderSize;};
	std::string GetLogo(){return m_sLogo;};
	int GetViewerTimeout(){return m_nViewerTimeout;};
	
	std::string GetCTel(void) { if (m_sCodec != CODEC_IDLE) return m_sC_tel; else return std::string("");};
	std::string GetCodec(void){ if (m_sCodec != CODEC_IDLE) return m_sCodec; else return std::string("");};
	std::string GetMediaType(void){ if (m_sCodec != CODEC_IDLE) return m_sMediaType; else return std::string("");};
	std::string GetLabel(void){ if (m_sCodec != CODEC_IDLE) return m_sLabel; else return std::string("");};
	std::string PrintLabel(void){ if (m_sCodec != CODEC_IDLE) return utf8_encode(m_sLabel); else return std::string("");};
	void SetLabel2(std::string label2){ m_sLabel2 = label2;};
	std::string GetLabel2(void){ if (m_sCodec != CODEC_IDLE) return m_sLabel2; else return std::string("");};
	std::string PrintLabel2(void){ if (m_sCodec != CODEC_IDLE) return utf8_encode(m_sLabel2); else return std::string("");};

	std::string GetRtspUrl(void){ if ((m_sCodec == CODEC_MP4)||(m_sCodec == CODEC_H264)||(m_sCodec == CODEC_H265)||(m_sCodec == CODEC_MJPEG_RTSP)||(m_sCodec == CODEC_RTP_URL)) return utf8_encode(m_sRtsp_url); else return std::string("");};
	std::string PrintRtspUrl(void){ if ((m_sCodec == CODEC_MP4)||(m_sCodec == CODEC_H264)||(m_sCodec == CODEC_H265)||(m_sCodec == CODEC_MJPEG_RTSP)||(m_sCodec == CODEC_RTP_URL)) return utf8_encode(m_sRtsp_url); else return std::string("");};
	std::string GetJpgUrl(void){ if (m_sCodec == CODEC_JPG) return m_sJpg_url; else return std::string("");};
	std::string PrintJpgUrl(void){ if (m_sCodec == CODEC_JPG) return utf8_encode(m_sJpg_url); else return std::string("");};
	
//	std::string GetVideoAddr(void){ if ( (m_sMediaType == "multicast") && ((m_sCodec == CODEC_MP1) || (m_sCodec == CODEC_MP4CS) || (m_sCodec == CODEC_UDP_MULTICAST)) ) return m_sVideoAddr; else return std::string("");};
//	int GetVideoPort(void){ if ( (m_sMediaType == "multicast") && ((m_sCodec == CODEC_MP1) || (m_sCodec == CODEC_MP4CS) || (m_sCodec == CODEC_UDP_MULTICAST)) ) return m_nVideoPort; else return -1;};
	std::string GetVideoAddr(void){ if (m_sCodec != CODEC_IDLE) return m_sVideoAddr; else return std::string("");};
	int GetVideoPort(void){ if (m_sCodec != CODEC_IDLE) return m_nVideoPort; else return -1;};
	
	std::string GetTunnelUrl(void){ if ( (m_sMediaType == "unicast") && ((m_sCodec == CODEC_MP1) || (m_sCodec == CODEC_MP4CS)) ) return m_sTunnelUrl; else return std::string("");};
	std::string PrintTunnelUrl(void){ if ( (m_sMediaType == "unicast") && ((m_sCodec == CODEC_MP1) || (m_sCodec == CODEC_MP4CS)) ) return utf8_encode(m_sTunnelUrl); else return std::string("");};

	std::string GetWebUrl(void){ if (m_sCodec == CODEC_WEB_URL) return utf8_encode(m_sBrowserUrl); else return std::string("");};
	std::string GetWebImg(void){ if (m_sCodec == CODEC_WEB_IMG) return utf8_encode(m_sBrowserUrl); else return std::string("");};
	std::string GetVideowallId(void){return m_sVideowallId;};

	int GetMagnifyRows(void){return m_nMagnifyRows;};
	int GetMagnifyCols(void){return m_nMagnifyCols;};
	int GetMagnifyRow(void){return m_nMagnifyRow;};
	int GetMagnifyCol(void){return m_nMagnifyCol;};
	
	double GetFreestandingX(void) { return m_fs_x; };
	double GetFreestandingY(void) { return m_fs_y; };
	double GetFreestandingW(void) { return m_fs_w; };
	double GetFreestandingH(void) { return m_fs_h; };
	double GetFreestandingMagnifyX(void) { return m_fs_magnify_x; };
	double GetFreestandingMagnifyY(void) { return m_fs_magnify_y; };
	double GetFreestandingMagnifyW(void) { return m_fs_magnify_w; };
	double GetFreestandingMagnifyH(void) { return m_fs_magnify_h; };

	std::string GetHbtUrl(void){ return m_sHbtUrl; };

	std::string GetExtraInfo(void){ if (m_sCodec != CODEC_IDLE) return m_sExtraInfo; else return std::string("");};
	std::string PrintExtraInfo(void){ if (m_sCodec != CODEC_IDLE) return utf8_encode(m_sExtraInfo); else return std::string("");};
//	std::string PrintExtraInfo(void){ return GetExtraInfo();};
	std::string GetPlaylistUrl(void){ if (m_sCodec != CODEC_IDLE) return m_sPlaylistUrl; else return std::string("");};
	std::string PrintPlaylistUrl(void){ if (m_sCodec != CODEC_IDLE) return utf8_encode(m_sPlaylistUrl); else return std::string("");};
	std::string GetRollingUrl(void){ if (m_sCodec != CODEC_IDLE) return m_sRollingUrl; else return std::string("");};
	std::string PrintRollingUrl(void){ if (m_sCodec != CODEC_IDLE) return utf8_encode(m_sRollingUrl); else return std::string("");};
	void CheckHeartbeat(std::string result);
	void BringToTop(int pid);
	void SetVOD(vod_service vs){m_vod.service = vs; m_vod.origin.clear(); m_vod.dest.clear();};

protected:
	std::string SendHeartbeat(void);
	std::string SendStopViewer(void);
	std::string SendStopAlarm(void);
	void RequestVODService(void);
};


#endif 
