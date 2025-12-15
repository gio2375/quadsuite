#pragma once

#define CFG_HOME_DIR						0
#define CFG_LOG_FILE						1
#define CFG_LOG_LEVEL						2
#define CFG_WEB_PORT						3
#define CFG_WEB_ADDRESS						4
#define CFG_START_VIEWERS_PORT				5
#define CFG_OFFSET_X						6
#define CFG_OFFSET_Y						7
#define CFG_MAX_MALFUNCTIONS			    8
#define CFG_MALFUNCTION_RESET_TIMEOUT	    9
#define CFG_PREFER_FFVIEWER					10
#define CFG_QUAD_SCREEN_SIZE_W				11
#define CFG_QUAD_SCREEN_SIZE_H				12
#define CFG_QUAD_SCREEN_COLOR_BITDEPTH		13
#define CFG_QUAD_SCREEN_REFRESH_RATE		14
#define CFG_VIEWER_LOCALHOST				15
#define CFG_CHECK_UPDATE_PATH				16
#define CFG_FONT							17
#define CFG_FONTPATH						18
#define CFG_RGB_TEXT						19
#define CFG_RGB_SHADOW						20
#define CFG_RGB_BACKGROUND					21
#define CFG_LABEL_POLICY					22
#define CFG_HW_ACCELERATION					23
#define CFG_RGB_BORDER						24
#define CFG_WEB_PHP							25
#define CFG_WEB_ROOT						26
#define CFG_CHANGE_RESOLUTION				27
#define CFG_KILL_BROWSER					28
#define CFG_HIDE_TASK_BAR					29
#define CFG_SHOW_BACKGROUND					30
#define CFG_STATUS_ROW						31
#define CFG_STATUS_COL						32
#define CFG_STATUS_MODE						33
#define CFG_STATUS_BROWSER_ROW				34
#define CFG_STATUS_BROWSER_COL				35
#define CFG_STATUS_VW_ROW					36
#define CFG_STATUS_VW_COL					37
#define CFG_DEBUG							38
#define CFG_AUDIO							39
#define CFG_SPLASH_DIR						40
#define CFG_INSTANCE						41
#define CFG_TRASPORT_PROTOCOL				42
#define CFG_START_REPEATERS_INPUT_PORT		43
#define CFG_START_REPEATERS_OUTPUT_PORT		44
#define CFG_LICENSE							45
#define CFG_LOW_LATENCY						46
#define CFG_DESKTOP_SENDER_WIDTH			47
#define CFG_DESKTOP_SENDER_HEIGHT			48
#define CFG_DESKTOP_SENDER_BITRATE			49
#define CFG_DESKTOP_SENDER_FPS				50
#define CFG_DESKTOP_SENDER_GOP				51
#define CFG_DESKTOP_SENDER_OUTPUT_PORT		52
#define CFG_DESKTOP_SENDER_PARAMS			53
#define CFG_BROWSER_PARAMS					54
#define CFG_BROWSER_PATH					55
#define CFG_BROWSER_EXTERNAL				56
#define CFG_BROWSER_TYPE					57
#define CFG_BROWSER_CHROME					58
#define CFG_BROWSER_IE						59
#define CFG_BROWSER_FIREFOX					60
#define CFG_BROWSER_QT						61
#define CFG_CTRL_MANAGER_ENABLED			62
#define CFG_CTRL_MANAGER_PORT				63
#define CFG_SCREENSHOT_FREQ					64
#define CFG_CTRL_AUTH_TYPE					65
#define CFG_CTRL_AUTH_LOCAL_USER			66
#define CFG_CTRL_AUTH_LOCAL_PWD				67
#define CFG_CTRL_AUTH_REMOTE_LOGON			68
#define CFG_CTRL_AUTH_REMOTE_LOGON_PARAMS	69
#define CFG_ARCHIVE_CONFIG					70
#define CFG_DESKTOP_RECORDER_ENABLED		71
#define CFG_DESKTOP_RECORDER_FILE_SECS		72
#define CFG_DESKTOP_RECORDER_MAINTAIN_HOURS	73
#define CFG_HIDE_LABEL_ON_VIDEOWALL			74
#define CFG_ACTION_SCHEDULER_ENABLED		75
#define CFG_HW_ACCEL_TYPE					76
#define CFG_CG_RENDERER						77
#define CFG_LOGO							78
#define CFG_LOGO_POS						79
#define CFG_LICENSE_ALERT					80
#define CFG_UNITINFO_NOTIFY_URL				81
#define CFG_MASK							82
#define CFG_VOD_CONFIG						83
#define CFG_WEB_SSL							84



#define APPLICATION_CODE		"QUAD" //codice applicativo di 4 caratteri per la licenza

#define CTRL_AUTH_TYPE_NONE		0
#define CTRL_AUTH_TYPE_LOCAL	1
#define CTRL_AUTH_TYPE_REMOTE	2
 
#include <tlab_config.h>

#include <eng_message_thread.h>
#include <cenpidprocess.h>
#include <eng_log.h>
#include "Mp4ProxyUtils.h"


#include <mongoose.h>
#include "quad_manager_defines.h"
#include <map>
#include <fstream>

/* Session information structure. */
/* This is the name of the cookie carrying the session ID. */
#define SESSION_COOKIE_NAME "MGSESSIONID"
struct session {
  /* Session ID. Must be unique and hard to guess. */
  std::string id;
  /*
   * Time when the session was created and time of last activity.
   * Used to clean up stale sessions.
   */
  time_t created;
  time_t last_used; /* Time when the session was last active. */

  /* address this session is associated with. */
  std::string address;

  //$x_key contiene la sequenza che l'utente usera' per elaborare $a_key
  char x_key[30];
  //$a_key contiene la chiave che viene inviata all'utente insieme a $x_key
  char a_key[30];
  //$b_key contiene la chiave elaborata
  char b_key[30];
  bool isAuthenticated;
  bool hasCookie;
  std::string user;
};
#define NUM_SESSIONS 10

#ifdef PBLICENSE_LIB
#define LICENSE_STATUS_VOID			0
#define LICENSE_STATUS_VALID		1
#define LICENSE_STATUS_PRE_EXPIRE	2
#define LICENSE_STATUS_EXPIRED		3

#define LICENSE_PRE_EXPIRE_LIMIT	2*30*24*60*60 //2 mesi in secondi
#endif //PBLICENSE_LIB

struct http_call_info{
	std::string url;
	std::string postdata;
	int connectTimeout;
	int readTimeout;
};

struct monitor_info{
	bool valid;
	std::string deviceName;
	int id;
	int positionTop;
	int positionLeft;
	int logicalWidth;
	int logicalHeight;
	int zoomScaling;
	int physicalWidth;
	int physicalHeight;
	int bitPerPixel;
	int screenFrequency; //in Hz
	int displayOrientation; // 0 DMDO_DEFAULT (LANDSCAPE), 1 DMDO_90 (PORTRAIT), 2 DMDO_180 (LANDSCAPE), 3 DMDO_270 (PORTRAIT)
	std::string aspect;
	bool isVertical;
};



class CQuadConfig
{
public:

	static void message_printf(char* message, const char*fmt, ...)
	{
		if (message == NULL) {
			return;
		}
		va_list ap;

		va_start(ap, fmt);
		vsprintf(message, fmt, ap);
		va_end(ap);
	}
	static std::string add_dir_separator(const char* dir)
	{
		char str[1024];
		strcpy(str, dir);
		if ( (str[strlen(str) - 1] != '/') &&
			(str[strlen(str) - 1] != '\\') ) {
			
			strcat(str, "/");
		}
		return std::string(str);
	}
	static std::string GenerateUuid();

	CQuadConfig(void);
	~CQuadConfig(void);

	bool LoadConfig(std::string sConfigFile, char* error);
	bool SetConfigChar(int ind, const char c, bool bSave);
	bool SetConfigInt(int ind, const int i, bool bSave);
	bool SetConfigFloat(int ind, const float f, bool bSave);
	bool SetConfigString(int ind, const char* string, bool bSave);
	void LoadLicenseFile();
	void RemoveLicenseFile();
	std::string GetConfigXml();

	bool SaveConfig();
	void SetWebAddress(std::string address);

	int m_nInstance; //numero di istanza del quad (default 0)

	std::string m_sConfigFile;
	std::string m_sHomeDir;
	std::string m_sCheckUpdatePath;
	std::string m_sLogFile;
	int m_nLogLevel;
	bool m_bIsDebug;
	bool m_bNoAudio;

	int m_nOffsetX_orig, m_nOffsetY_orig, m_nQuadWidth_orig, m_nQuadHeight_orig;
	int m_nOffsetX;
	int m_nOffsetY;
	int m_nQuadWidth, m_nQuadHeight, m_nQuadColordept, m_nQuadRefreshrate;
	monitor_info m_monitor_info;

	bool m_bChangeResolution;
	bool m_bKillBrowser;
	bool m_bHideTaskBar;
	bool m_bShowBackground;
	int m_nSnapshotWidth, m_nSnapshotHeight;

	std::string m_sBrowserType;
	std::string m_sBrowserChrome;
	std::string m_sBrowserIE;
	std::string m_sBrowserFirefox;
	std::string m_sBrowserQT;
	std::string m_sBrowserPath;
	std::string m_sBrowserParams;
	bool m_bBrowserExternal;

	std::string m_sSplashImgDir;
	int m_iHwAcceleration;
	std::string m_sHwAccel;
	std::string m_sCGRenderer;
	bool m_bPreferFFViewer;
	bool m_bHideLabelOnVideowall;

	std::string m_sTransportProtocol;
	bool bLowLatency;

	int m_iLabelFont;
	std::string m_sLabelFontpath;
	std::string m_sLabelRgb;
	std::string m_sLabelRgbShadow;
	std::string m_sLabelRgbBg;
	std::string m_sBorderRgb;
	int m_iLabelPolicy;

	int m_nMaxMalfunctions; //numero massimo di 'malfunction' prima di riavviare il viewer
	int m_nMalfunctionResetTimeout; //numero di secondi (per un viewer 'active') dopo i quali si resetta il contatore dei 'malfuntion'


	//parametri relativi all'interfaccia web
	std::string m_sQuadBindAddress;
	std::string m_sQuadAddress;
	std::string m_sQuadHostname;
	std::string m_sWebBase;
	int m_nWebPort;
	bool m_bWebSSL;
	bool m_bWebServerVerified;
	bool m_bViewerLocalhost;
	int m_nStartViewerPort;
	std::string m_sPhpPath;
	std::string m_sWebRoot;
	int m_nStartRepeaterInputPort;
	int m_nStartRepeaterOutputPort;

	//parametri relativi al desktop sender
	std::string m_sDesktopSenderParams;
	int m_nDesktopSenderWidth, m_nDesktopSenderHeight;
	int m_nDesktopSenderBitrate;
	int m_nDesktopSenderFps;
	int m_nDesktopSenderGop;
	int m_nDesktopSenderDestVideoPort;

	int m_iCmdLineType;

	//parametri relativi al control manager
	bool m_bCtrlManagerEnabled;
	int m_nCtrlManagerPort;

	//parametri relativi al desktop recorder
	bool m_bDesktopRecorderEnabled;
	int m_nDesktopRecorderFileSecs;
	int m_nDesktopRecorderMaintainHours;

	int m_nScreenshotFreq;

	//parametri relativi al controllo accessi
	int m_iCtrlAuthType;
	std::string m_sCtrlAuthLocalUser;
	std::string m_sCtrlAuthLocalPwd;
	std::string m_sCtrlAuthRemoteLogon;
	std::string m_sCtrlAuthRemoteLogonParams;
	struct session m_sessions[NUM_SESSIONS];


	//caricamento della configurazione da archivio
	std::string m_sArchiveConfig;

	//parametri relativi allo scheduler
	bool m_bActionSchedulerEnabled;

	//unitinfo
	std::string m_sUnitinfoModule;
	std::string m_sJsoninfoModule;
	time_t m_timeLastUnitinfoModule;
	std::string m_sUnitinfoNotifyUrl;
	void SetUnitinfoNotifyUrl(std::string url);

	//logo
	std::string m_sLogoImgName;
	int m_iLogoPosition;
	//maschera
	std::string m_sMaskImgName;
	//VOD config
	std::string m_sVodConfigFile;

	//disk space
	double m_fFreeDiskSpace;
	//CPU usage
	double m_fCpuUsage;
	//Memory usage
	double m_fMemoryUsage;

#ifdef PBLICENSE_LIB
	std::string m_sLicense;
	std::string m_sProductKey;
	std::string m_sLicenseExpireDate;
	bool m_bLicenseValid;
	bool m_bLicenseVerified;
	int m_iLicenseStatus;
	std::string m_sLicenseStatusMsg;
	bool m_bShowLicenseAlert;
	//ver 1.0.2
	int m_iLicenseVersion;
	std::string m_sLicensePrivateData;
#endif //PBLICENSE_LIB


private:
	CTlabConfig m_config;
};
