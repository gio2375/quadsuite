#include ".\quadconfig.h"
//#include <locale>
//#include <iostream>
#include <algorithm>
#include "PBCmdLineLib.h"
#include "stringutil.h"
#include "quad_manager_utils.h"
#include <eng_log.h>
extern CEngLog g_logger;

#include <sys/stat.h>
#include <errno.h>
//#include <iostream>
#ifdef _WIN32
#define stat _stat
#endif


static bool search_and_replace(std::string &str, const std::string &oldsubstr, const std::string &newsubstr) {
	std::string::size_type startidx;
	bool ret=false;
	startidx = str.find(oldsubstr);
	while(startidx != std::string::npos) {
		str.replace(startidx, oldsubstr.size(), newsubstr);
		ret = true;
		startidx = str.find(oldsubstr);
	}
  return ret;
}


#ifndef TEMP_LICENSE_FILE
#define TEMP_LICENSE_FILE "QuadManager.dll"
#endif


using namespace std;

CQuadConfig::CQuadConfig(void)
{
	m_monitor_info.valid=false;
	m_monitor_info.aspect="LANDSCAPE";
	m_nOffsetX=0;	
	m_nOffsetY=0;
	m_nOffsetX_orig=0;	
	m_nOffsetY_orig=0;
	m_iHwAcceleration = 1;
	m_sHwAccel = HWACCEL_AUTO;
	m_sCGRenderer = CG_RENDERER_SDL;
	m_bPreferFFViewer = true;
	m_bHideLabelOnVideowall = false;
	m_bChangeResolution = false;
	m_bKillBrowser = false;
	m_bHideTaskBar = false;
	m_bShowBackground = true;
	m_bIsDebug = false;
	m_bNoAudio = true;
	
	m_sHomeDir = DEFAULT_HOME_DIR;

	m_nStartViewerPort = 19080;
	m_nStartRepeaterInputPort = 19100;
	m_nStartRepeaterOutputPort = 19160;

	m_nDesktopSenderWidth = -1; 
	m_nDesktopSenderHeight = -1;
	m_nDesktopSenderBitrate = 2000;
	m_nDesktopSenderFps = 25;
	m_nDesktopSenderGop = 50;
	m_nDesktopSenderDestVideoPort = 19098;

	m_nWebPort=0;
	m_bWebSSL=false;
	m_bWebServerVerified = false;

	m_nInstance=0;

	m_iCmdLineType=0;

	m_sTransportProtocol = "udp";
	bLowLatency = false;

	m_nScreenshotFreq=30;

	m_fFreeDiskSpace=-1;
	m_fCpuUsage=-1;
	m_fMemoryUsage=-1;

	m_iCtrlAuthType = CTRL_AUTH_TYPE_NONE;
#ifdef PBLICENSE_LIB
	m_bLicenseValid=false;
	m_bLicenseVerified=false;
	m_iLicenseStatus=LICENSE_STATUS_VOID;
	m_iLicenseVersion=0;
	m_bShowLicenseAlert=false;
#endif //PBLICENSE_LIB
}

CQuadConfig::~CQuadConfig(void)
{
}

bool CQuadConfig::LoadConfig(std::string sConfigFile, char* error)
{
	char currentDirectory[MAX_PATH];
	memset(currentDirectory, 0x00, sizeof(currentDirectory));
	GetCurrentDirectory(MAX_PATH,currentDirectory);	
	if (strlen(currentDirectory) == 0){
		sprintf(currentDirectory, "%s", DEFAULT_HOME_DIR);
	}else{
		//siccome GetCurrentDirectory dovrebbe dare "c:/prd/quad2/bin" bisogna tornare al parent folder
		std::string homeDirectory = string(currentDirectory);
		size_t pos = homeDirectory.find_last_of("\\/");
		if(pos != std::string::npos){
			homeDirectory = homeDirectory.substr(0, pos) + string("/");
			strcpy(currentDirectory, homeDirectory.c_str());
		}
	}

	struct stat buf;
	int result = stat( sConfigFile.c_str(), &buf );
	// Check if statistics are valid:
	if( result != 0 )
	{
//		perror( "Problem getting information" );
		switch (errno)
		{
			case ENOENT:
				printf("File %s not found.\n", sConfigFile.c_str());
				break;
			default:
				message_printf(error, "Impossibile leggere il config file '%s': error %d (%s)", sConfigFile.c_str(), errno, strerror(errno));
				return false;
		}
	}

	char sParamPhp[1024];
	sprintf(sParamPhp, "%s%s%s", currentDirectory, BIN_SUBDIR, EXE_PHP); 
	char sParamWebRoot[1024];
	sprintf(sParamWebRoot, "%s%s", currentDirectory, HTML_SUBDIR); 

	char sParamBrowserPath[1024];
	sprintf(sParamBrowserPath, "%s%s%s", currentDirectory, BIN_SUBDIR, EXE_IEBROWSER); 

	tlab_config_key_t keys[] = {
		{ CFG_HOME_DIR,   "homeDir", "GENERAL", T_string, currentDirectory, DEFAULT_ACCEPTED},
		{ CFG_LOG_FILE,   "logFile", "GENERAL", T_string, "log/quadmanager.log", DEFAULT_ACCEPTED},
		{ CFG_LOG_LEVEL,  "logLevel", "GENERAL", T_int, "6", DEFAULT_ACCEPTED},
		{ CFG_WEB_ADDRESS, "webAddress", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_WEB_PORT,	  "webPort", "GENERAL", T_int, "80", DEFAULT_ACCEPTED},
		{ CFG_WEB_SSL, "webSSL", "GENERAL", T_int, "0", DEFAULT_ACCEPTED}, 
		{ CFG_VIEWER_LOCALHOST, "viewerLocalhost", "GENERAL", T_int, "1", DEFAULT_ACCEPTED}, 

		{ CFG_START_VIEWERS_PORT,	  "startViewersPort", "GENERAL", T_int, "19080", DEFAULT_ACCEPTED},
		{ CFG_OFFSET_X,	  "offsetX", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_OFFSET_Y,	  "offsetY", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		
		{ CFG_MAX_MALFUNCTIONS, "maxMalfunctions", "GENERAL", T_int, "6", DEFAULT_ACCEPTED},
		{ CFG_MALFUNCTION_RESET_TIMEOUT, "malfunctionResetTimeout", "GENERAL", T_int, "60", DEFAULT_ACCEPTED},
		
		{ CFG_HW_ACCELERATION, "hwAcceleration", "GENERAL", T_int, "1", DEFAULT_ACCEPTED}, 
		{ CFG_HW_ACCEL_TYPE, "hwaccel", "GENERAL", T_string, "auto", DEFAULT_ACCEPTED},
		{ CFG_CG_RENDERER, "cgRenderer", "GENERAL", T_string, "auto", DEFAULT_ACCEPTED},

		{ CFG_PREFER_FFVIEWER,	  "preferFFViewer",		 "GENERAL", T_int, "0", DEFAULT_ACCEPTED}, 
		{ CFG_LOW_LATENCY, "lowLatency", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},

		{ CFG_QUAD_SCREEN_SIZE_W, "quadSizeW", "GENERAL", T_int, "800", DEFAULT_ACCEPTED},
		{ CFG_QUAD_SCREEN_SIZE_H, "quadSizeH", "GENERAL", T_int, "600", DEFAULT_ACCEPTED},		
		{ CFG_QUAD_SCREEN_COLOR_BITDEPTH, "quadColorDepthBit", "GENERAL", T_int, "32", DEFAULT_ACCEPTED},
		{ CFG_QUAD_SCREEN_REFRESH_RATE, "quadRefreshRate", "GENERAL", T_int, "60", DEFAULT_ACCEPTED},

		{ CFG_CHANGE_RESOLUTION, "changeResolution", "GENERAL", T_int, "0", DEFAULT_ACCEPTED}, 
		{ CFG_KILL_BROWSER, "killBrowser", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_HIDE_TASK_BAR, "hideTaskBar", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
		{ CFG_DEBUG, "debug", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_SHOW_BACKGROUND, "showBackground", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},

		{ CFG_BROWSER_EXTERNAL, "browserExternal", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_BROWSER_TYPE, "browserType", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_BROWSER_CHROME, "browserChrome", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_BROWSER_IE, "browserIE", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_BROWSER_FIREFOX, "browserFirefox", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_BROWSER_QT, "browserQT", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_BROWSER_PATH, "browserPath", "GENERAL", T_string, sParamBrowserPath, DEFAULT_ACCEPTED},
		{ CFG_BROWSER_PARAMS, "browserParams", "GENERAL", T_string, DEFAULT_BROWSER_PARAMS, DEFAULT_ACCEPTED},

		{ CFG_LICENSE,		"activationCode", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_CHECK_UPDATE_PATH,   "checkUpdatePath", "GENERAL", T_string, "c:/prd/version_updater/bin/check_for_update.bat", DEFAULT_ACCEPTED},
		{ CFG_CTRL_AUTH_TYPE, "ctrlAuthType", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_CTRL_AUTH_LOCAL_USER, "ctrlAuthLocalUser", "GENERAL", T_string, "admin", DEFAULT_ACCEPTED},
//		{ CFG_CTRL_AUTH_LOCAL_PWD, "ctrlAuthLocalPwd", "GENERAL", T_string, "6c2feb5ff9df0925698f41704730bb11", DEFAULT_ACCEPTED},
		{ CFG_CTRL_AUTH_LOCAL_PWD, "ctrlAuthLocalPwd", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_CTRL_AUTH_REMOTE_LOGON, "ctrlAuthRemoteLogon", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_CTRL_AUTH_REMOTE_LOGON_PARAMS, "ctrlAuthRemoteLogonParams", "GENERAL", T_string, "", DEFAULT_ACCEPTED},

		{ CFG_FONT,		"labelFont", "GENERAL", T_int, "2", DEFAULT_ACCEPTED},
		{ CFG_FONTPATH,		"labelFontpath", "GENERAL", T_string, FONT_CALIBRI, DEFAULT_ACCEPTED},
		{ CFG_RGB_TEXT,		"labelRgb", "GENERAL", T_string, "207,214,222", DEFAULT_ACCEPTED},
		{ CFG_RGB_SHADOW,		"labelRgbShadow", "GENERAL", T_string, "10,36,53", DEFAULT_ACCEPTED},
		{ CFG_RGB_BACKGROUND,		"labelRgbBg", "GENERAL", T_string, "20,70,103", DEFAULT_ACCEPTED},
		{ CFG_LABEL_POLICY,		"labelPolicy", "GENERAL", T_int, "3", DEFAULT_ACCEPTED},
		{ CFG_RGB_BORDER,		"borderRgb", "GENERAL", T_string, "0,0,0", DEFAULT_ACCEPTED},
		{ CFG_WEB_PHP,		"webPhp", "GENERAL", T_string, sParamPhp, DEFAULT_ACCEPTED},
		{ CFG_WEB_ROOT,		"webRoot", "GENERAL", T_string, sParamWebRoot, DEFAULT_ACCEPTED},
		{ CFG_AUDIO, "audio", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_SPLASH_DIR,		"splashImgDir", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_INSTANCE,		"instance", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_TRASPORT_PROTOCOL,		"transportProtocol", "GENERAL", T_string, "udp", DEFAULT_ACCEPTED},
		{ CFG_START_REPEATERS_INPUT_PORT,	  "startRepeatersInputPort", "GENERAL", T_int, "19100", DEFAULT_ACCEPTED},
		{ CFG_START_REPEATERS_OUTPUT_PORT,	  "startRepeatersOutputPort", "GENERAL", T_int, "19160", DEFAULT_ACCEPTED},

		{ CFG_DESKTOP_SENDER_PARAMS,		"desktopSenderParams", "GENERAL", T_string, "-v 0 -re -fflags +genpts+igndts -max_delay 10 -avoid_negative_ts 1 -f gdigrab -draw_mouse 1 -offset_x $GRAB_X$ -offset_y $GRAB_Y$ -video_size $GRAB_W$x$GRAB_H$ -i desktop -an -s $WIDTH$x$HEIGHT$ -c:v libx264 -preset ultrafast -tune zerolatency -tune fastdecode -threads 0 -r $FPS$ -g $GOP$ -keyint_min $GOP$ -sc_threshold 0 -x264opts no-mbtree:bframes=1 -b:v $BITRATE$k -pix_fmt yuv420p -f mpegts udp://$VIDEO_ADDRESS$:$VIDEO_PORT$?pkt_size=1316", DEFAULT_ACCEPTED},
//		{ CFG_DESKTOP_SENDER_PARAMS,		"desktopSenderParams", "GENERAL", T_string, "-v 0 -re -rtbufsize 320M -f gdigrab -draw_mouse 1 -offset_x $GRAB_X$ -offset_y $GRAB_Y$ -video_size $GRAB_W$x$GRAB_H$ -i desktop -an -s $WIDTH$x$HEIGHT$ -c:v mjpeg -q:v 3 -threads 0 -r $FPS$ -pix_fmt yuvj420p -f mjpeg udp://$VIDEO_ADDRESS$:$VIDEO_PORT$/desktop.mpg", DEFAULT_ACCEPTED},
		{ CFG_DESKTOP_SENDER_WIDTH,	  "desktopSenderWidth", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_DESKTOP_SENDER_HEIGHT,	  "desktopSenderHeight", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_DESKTOP_SENDER_BITRATE,	  "desktopSenderBitrate", "GENERAL", T_int, "2000", DEFAULT_ACCEPTED},
		{ CFG_DESKTOP_SENDER_FPS,	  "desktopSenderFps", "GENERAL", T_int, "25", DEFAULT_ACCEPTED},
		{ CFG_DESKTOP_SENDER_GOP,	  "desktopSenderGop", "GENERAL", T_int, "50", DEFAULT_ACCEPTED},
		{ CFG_DESKTOP_SENDER_OUTPUT_PORT,	  "desktopSenderOutputPort", "GENERAL", T_int, "19098", DEFAULT_ACCEPTED},

		{ CFG_CTRL_MANAGER_ENABLED, "ctrlManagerEnabled", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_CTRL_MANAGER_PORT,	"ctrlManagerPort", "GENERAL", T_int, "8080", DEFAULT_ACCEPTED},
		{ CFG_DESKTOP_RECORDER_ENABLED, "desktopRecorderEnabled", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_DESKTOP_RECORDER_FILE_SECS, "desktopRecorderFileSecs", "GENERAL", T_int, "120", DEFAULT_ACCEPTED},
		{ CFG_DESKTOP_RECORDER_MAINTAIN_HOURS, "desktopRecorderMaintainHours", "GENERAL", T_int, "24", DEFAULT_ACCEPTED},

		{ CFG_SCREENSHOT_FREQ,	"screenshotFreq", "GENERAL", T_int, "30", DEFAULT_ACCEPTED},
		{ CFG_ARCHIVE_CONFIG,	"archive_config", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_HIDE_LABEL_ON_VIDEOWALL,	  "hideLabelOnVideowall", "GENERAL", T_int, "0", DEFAULT_ACCEPTED}, 
		{ CFG_ACTION_SCHEDULER_ENABLED, "actionSchedulerEnabled", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_LOGO,		"logo", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_LOGO_POS, "logoPosition", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
		{ CFG_LICENSE_ALERT,	  "showLicenseAlerts", "GENERAL", T_int, "0", DEFAULT_ACCEPTED}, 
		{ CFG_UNITINFO_NOTIFY_URL,	"unitinfoNotifyUrl", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_MASK,		"mask", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_VOD_CONFIG, "vodConfig", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
	};
	int num_config_keys = sizeof(keys) / sizeof(tlab_config_key_t);
	
	if ( !m_config.Init(keys, num_config_keys, sConfigFile.c_str()) ) {
		char message[1024];
		CTlabConfig::GetLastError(message, 1024);
		message_printf(error, "Impossibile inizializzare il config con il file '%s' (%s)",
			sConfigFile.c_str(), message);
		return false;
	}
	
	m_sConfigFile = sConfigFile;
	search_and_replace(m_sConfigFile, string("\\"), string("/"));

	m_nInstance = m_config.GetInt(CFG_INSTANCE);
	
	std::string homeDir = m_config.GetString(CFG_HOME_DIR);
	m_sHomeDir = add_dir_separator(m_config.GetString(CFG_HOME_DIR));
	search_and_replace(m_sHomeDir, string("\\"), string("/"));

	prepare_dirs(m_sHomeDir.c_str());

	
	
	m_sCheckUpdatePath = m_config.GetString(CFG_CHECK_UPDATE_PATH);
	search_and_replace(m_sCheckUpdatePath, string("\\"), string("/"));
	
	m_sLogFile = m_sHomeDir + string(m_config.GetString(CFG_LOG_FILE));
	m_nLogLevel = m_config.GetInt(CFG_LOG_LEVEL);


	if ( !g_logger.SetFile(m_sLogFile.c_str()) ) {

	}
	g_logger.SetAppName(APPLICATION_NAME);
	g_logger.SetLevel(m_nLogLevel);
	g_logger.SetMaxNumFiles(10);
	g_logger.SetMaxFileSize(5 * 1024 * 1024);
	g_logger.Log(ENG_LOG_WARNING, "************** starting Display Node ver. %s **************", QUAD_VERSION);


	

	m_bViewerLocalhost = (m_config.GetInt(CFG_VIEWER_LOCALHOST) == 0) ? false : true;
	m_sQuadBindAddress = m_config.GetString(CFG_WEB_ADDRESS);
	m_sQuadAddress = m_config.GetString(CFG_WEB_ADDRESS);
	m_nWebPort = m_config.GetInt(CFG_WEB_PORT);
	m_bWebSSL = (m_config.GetInt(CFG_WEB_SSL) == 0) ? false : true;
	m_nStartViewerPort = m_config.GetInt(CFG_START_VIEWERS_PORT);
	m_sPhpPath = m_config.GetString(CFG_WEB_PHP);
	search_and_replace(m_sPhpPath, string("\\"), string("/"));
	m_sWebRoot = m_config.GetString(CFG_WEB_ROOT);
	search_and_replace(m_sWebRoot, string("\\"), string("/"));

	m_nOffsetX_orig = m_config.GetInt(CFG_OFFSET_X);
	m_nOffsetX = m_nOffsetX_orig;
	m_nOffsetY_orig = m_config.GetInt(CFG_OFFSET_Y);
	m_nOffsetY = m_nOffsetY_orig;
	m_nQuadWidth_orig = m_config.GetInt(CFG_QUAD_SCREEN_SIZE_W);
	m_nQuadWidth = m_nQuadWidth_orig;
	m_nQuadHeight_orig = m_config.GetInt(CFG_QUAD_SCREEN_SIZE_H);
	m_nQuadHeight = m_nQuadHeight_orig;
	m_nQuadColordept = m_config.GetInt(CFG_QUAD_SCREEN_COLOR_BITDEPTH);
	m_nQuadRefreshrate = m_config.GetInt(CFG_QUAD_SCREEN_REFRESH_RATE);


	m_sSplashImgDir = m_config.GetString(CFG_SPLASH_DIR);


	m_bChangeResolution = (m_config.GetInt(CFG_CHANGE_RESOLUTION) == 0) ? false : true;
	m_bKillBrowser = (m_config.GetInt(CFG_KILL_BROWSER) == 0) ? false : true;
	m_bHideTaskBar = (m_config.GetInt(CFG_HIDE_TASK_BAR) == 0) ? false : true;
	m_bShowBackground = (m_config.GetInt(CFG_SHOW_BACKGROUND) == 0) ? false : true;
	m_bIsDebug = (m_config.GetInt(CFG_DEBUG) == 0) ? false : true;
	m_sBrowserChrome = m_config.GetString(CFG_BROWSER_CHROME);
	m_sBrowserIE = m_config.GetString(CFG_BROWSER_IE);
	m_sBrowserFirefox = m_config.GetString(CFG_BROWSER_FIREFOX);
	m_sBrowserQT = m_config.GetString(CFG_BROWSER_QT);
	m_sBrowserPath = m_config.GetString(CFG_BROWSER_PATH);
	m_sBrowserParams = m_config.GetString(CFG_BROWSER_PARAMS);
	m_bBrowserExternal = (m_config.GetInt(CFG_BROWSER_EXTERNAL) == 1) ? true : false;
	m_sBrowserType = m_config.GetString(CFG_BROWSER_TYPE);

	if(m_sBrowserType.empty())
	{
		if((m_sBrowserType == BROWSER_TYPE_CHROME)&&(m_sBrowserChrome.empty()))
		{
			m_sBrowserType = BROWSER_TYPE_INTERNAL;
		}
		else if((m_sBrowserType == BROWSER_TYPE_IE)&&(m_sBrowserIE.empty()))
		{
			m_sBrowserType = BROWSER_TYPE_INTERNAL;
		}
		else if((m_sBrowserType == BROWSER_TYPE_FIREFOX)&&(m_sBrowserFirefox.empty()))
		{
			m_sBrowserType = BROWSER_TYPE_INTERNAL;
		}
		else if((m_sBrowserType == BROWSER_TYPE_QT)&&(m_sBrowserQT.empty()))
		{
			m_sBrowserType = BROWSER_TYPE_INTERNAL;
		}
		if(m_bBrowserExternal)
		{
			if(m_sBrowserPath.empty())
			{
				m_sBrowserType = BROWSER_TYPE_INTERNAL;
			}
			else
			{
				m_sBrowserType = BROWSER_TYPE_GENERIC;
				std::string str = m_sBrowserPath;
				std::transform(str.begin(), str.end(), str.begin(), ::tolower);

				std::string::size_type chromeidx = str.find("chrome.exe");
				std::string::size_type ffoxidx = str.find("firefox.exe");
				std::string::size_type ieidx = str.find("iexplore.exe");
				std::string::size_type qtidx = str.find("qtweb.exe");
				if(chromeidx != std::string::npos) {
					m_sBrowserType = BROWSER_TYPE_CHROME;
					m_sBrowserChrome = m_sBrowserPath + string(" ") + m_sBrowserParams;
					SetConfigString(CFG_BROWSER_CHROME, m_sBrowserChrome.c_str(), true);
				}else if(ffoxidx != std::string::npos) {
					m_sBrowserType = BROWSER_TYPE_FIREFOX;
					m_sBrowserFirefox = m_sBrowserPath + string(" ") + m_sBrowserParams;
					SetConfigString(CFG_BROWSER_FIREFOX, m_sBrowserFirefox.c_str(), true);
				}else if(ieidx != std::string::npos) {
					m_sBrowserType = BROWSER_TYPE_IE;
					m_sBrowserIE = m_sBrowserPath + string(" ") + m_sBrowserParams;
					SetConfigString(CFG_BROWSER_IE, m_sBrowserIE.c_str(), true);
				}else if(qtidx != std::string::npos) {
					m_sBrowserType = BROWSER_TYPE_QT;
					m_sBrowserQT = m_sBrowserPath + string(" ") + m_sBrowserParams;
					SetConfigString(CFG_BROWSER_QT, m_sBrowserQT.c_str(), true);
				}
			}
		}
		else
		{
			m_sBrowserType = BROWSER_TYPE_INTERNAL;
		}
		SetConfigString(CFG_BROWSER_TYPE, m_sBrowserType.c_str(), true);
	}


	m_iLabelFont = m_config.GetInt(CFG_FONT);
	m_sLabelFontpath = m_config.GetString(CFG_FONTPATH);
	m_sLabelRgb = m_config.GetString(CFG_RGB_TEXT);
	m_sLabelRgbShadow = m_config.GetString(CFG_RGB_SHADOW);
	m_sLabelRgbBg = m_config.GetString(CFG_RGB_BACKGROUND);
	m_iLabelPolicy = m_config.GetInt(CFG_LABEL_POLICY);

	
	m_iHwAcceleration = m_config.GetInt(CFG_HW_ACCELERATION);
	m_sHwAccel = m_config.GetString(CFG_HW_ACCEL_TYPE);
	m_sCGRenderer = m_config.GetString(CFG_CG_RENDERER);
	m_bPreferFFViewer = (m_config.GetInt(CFG_PREFER_FFVIEWER) == 0) ? false : true;
	m_bHideLabelOnVideowall = (m_config.GetInt(CFG_HIDE_LABEL_ON_VIDEOWALL) == 1) ? true : false;
	bLowLatency = (m_config.GetInt(CFG_LOW_LATENCY) == 0) ? false : true;

	m_nMaxMalfunctions = m_config.GetInt(CFG_MAX_MALFUNCTIONS);
	m_nMalfunctionResetTimeout = m_config.GetInt(CFG_MALFUNCTION_RESET_TIMEOUT);

	m_sBorderRgb = m_config.GetString(CFG_RGB_BORDER);
	
	m_bNoAudio = (m_config.GetInt(CFG_AUDIO) == 0) ? true : false;
	m_sTransportProtocol = m_config.GetString(CFG_TRASPORT_PROTOCOL);

	m_nStartRepeaterInputPort = m_config.GetInt(CFG_START_REPEATERS_INPUT_PORT);
	m_nStartRepeaterOutputPort = m_config.GetInt(CFG_START_REPEATERS_OUTPUT_PORT);

	m_sDesktopSenderParams = m_config.GetString(CFG_DESKTOP_SENDER_PARAMS);
	m_nDesktopSenderWidth = m_config.GetInt(CFG_DESKTOP_SENDER_WIDTH);
	m_nDesktopSenderHeight = m_config.GetInt(CFG_DESKTOP_SENDER_HEIGHT);
	m_nDesktopSenderBitrate = m_config.GetInt(CFG_DESKTOP_SENDER_BITRATE);
	m_nDesktopSenderFps = m_config.GetInt(CFG_DESKTOP_SENDER_FPS);
	m_nDesktopSenderGop = m_config.GetInt(CFG_DESKTOP_SENDER_GOP);
	m_nDesktopSenderDestVideoPort = m_config.GetInt(CFG_DESKTOP_SENDER_OUTPUT_PORT);

	m_nScreenshotFreq = m_config.GetInt(CFG_SCREENSHOT_FREQ);

	m_bDesktopRecorderEnabled = (m_config.GetInt(CFG_DESKTOP_RECORDER_ENABLED) == 1);
	m_nDesktopRecorderFileSecs = m_config.GetInt(CFG_DESKTOP_RECORDER_FILE_SECS);
	m_nDesktopRecorderMaintainHours = m_config.GetInt(CFG_DESKTOP_RECORDER_MAINTAIN_HOURS);

	m_bCtrlManagerEnabled = (m_config.GetInt(CFG_CTRL_MANAGER_ENABLED) == 1);
	m_nCtrlManagerPort = m_config.GetInt(CFG_CTRL_MANAGER_PORT);

#ifdef PBLICENSE_LIB
	m_sLicense = m_config.GetString(CFG_LICENSE);
	m_sLicenseExpireDate = std::string("");
//	m_sLicensePrivateData = sConfigFile + std::string("_") + m_sQuadBindAddress + std::string("_") + CStringUtil::to_string(m_nWebPort);
	m_sLicensePrivateData = homeDir + sConfigFile + CStringUtil::to_string(m_nInstance) + m_sQuadBindAddress + CStringUtil::to_string(m_nWebPort) + CStringUtil::to_string(m_nStartViewerPort);
	m_sLicensePrivateData = CStringUtil::to_lowercase(m_sLicensePrivateData);
	m_bShowLicenseAlert = (m_config.GetInt(CFG_LICENSE_ALERT) == 1);
#endif //PBLICENSE_LIB

	m_iCtrlAuthType = m_config.GetInt(CFG_CTRL_AUTH_TYPE);
	m_sCtrlAuthLocalUser = m_config.GetString(CFG_CTRL_AUTH_LOCAL_USER);
//	m_sCtrlAuthLocalPwd = m_config.GetString(CFG_CTRL_AUTH_LOCAL_PWD);

	std::string pwd1 = m_config.GetString(CFG_CTRL_AUTH_LOCAL_PWD);
	if(!pwd1.empty()){
		char pwd[256];
		memset(pwd, 0x00, sizeof(pwd));
		CMDLINE_DEHASH_STRING(0, pwd1.c_str(), pwd);
		m_sCtrlAuthLocalPwd = pwd;
	}

	m_sCtrlAuthRemoteLogon = m_config.GetString(CFG_CTRL_AUTH_REMOTE_LOGON);
	m_sCtrlAuthRemoteLogonParams = m_config.GetString(CFG_CTRL_AUTH_REMOTE_LOGON_PARAMS);

	m_sArchiveConfig = m_config.GetString(CFG_ARCHIVE_CONFIG);
	m_bActionSchedulerEnabled = (m_config.GetInt(CFG_ACTION_SCHEDULER_ENABLED) == 1);

	m_sLogoImgName = m_config.GetString(CFG_LOGO);
	m_iLogoPosition = m_config.GetInt(CFG_LOGO_POS);
	m_sMaskImgName = m_config.GetString(CFG_MASK);


	m_sUnitinfoNotifyUrl = m_config.GetString(CFG_UNITINFO_NOTIFY_URL);

	m_sVodConfigFile = m_config.GetString(CFG_VOD_CONFIG);

	return true;
}

std::string CQuadConfig::GetConfigXml(){
	if(!m_sConfigFile.empty())
		return m_config.BuildXmlElement("config");
	return "";
}

bool CQuadConfig::SaveConfig(){
	if(!m_sConfigFile.empty())
		return m_config.WriteFile(m_sConfigFile.c_str());
	return false;
}

void CQuadConfig::SetWebAddress(string address){
	if(address.empty())
		return;
	m_sQuadAddress = address;
	m_config.SetString(CFG_WEB_ADDRESS, address.c_str());

}

std::string CQuadConfig::GenerateUuid(){
	UUID uuid;
	::ZeroMemory(&uuid, sizeof(UUID));
	::UuidCreate(&uuid);
	std::string sUuid = "";
    char* buffer;
    if (UuidToString(&uuid, (RPC_CSTR*)&buffer) == RPC_S_OK){
		sUuid = std::string(buffer);
        RpcStringFree((RPC_CSTR*)&buffer);
    }
	return sUuid;
}

void CQuadConfig::LoadLicenseFile(){
	std::string sLicenseFile="";
	sLicenseFile = m_sHomeDir + string(BIN_SUBDIR) + string(TEMP_LICENSE_FILE);

	if(m_sLicense.empty()){
		FILE* f1;
		f1=fopen(sLicenseFile.c_str(), "r+");
		if(f1==NULL)
		{
			return;
		}

		char buff[1000];
		while( !feof( f1 ) )
		{
			memset(buff, 0, sizeof(buff));
			fgets(buff, sizeof(buff), f1);
			if(strlen(buff)==0)
				continue;
			m_sLicense = std::string(buff);
			break;
		}
		SetConfigString(CFG_LICENSE, m_sLicense.c_str(), true);
		fclose(f1);	
	}
	remove(sLicenseFile.c_str());
}


void CQuadConfig::RemoveLicenseFile(){
	std::string sLicenseFile=m_sHomeDir + string(BIN_SUBDIR) + string(TEMP_LICENSE_FILE);
	remove(sLicenseFile.c_str());
}

bool CQuadConfig::SetConfigChar(int ind, const char c, bool bSave)
{
	bool ret;
	if((bSave)&&(!m_sConfigFile.empty()))
		ret = m_config.SetAndSaveChar(ind, c, m_sConfigFile.c_str());
	else
		ret = m_config.SetChar(ind, c);
	if(!ret)
		g_logger.Log(ENG_LOG_ERR, "SetConfigChar error param(%d)=%c", ind, c);
	return ret;
}
bool CQuadConfig::SetConfigInt(int ind, const int i, bool bSave)
{ 
	bool ret;
	if((bSave)&&(!m_sConfigFile.empty()))
		ret = m_config.SetAndSaveInt(ind, i, m_sConfigFile.c_str());
	else
		ret = m_config.SetInt(ind, i);
	if(!ret)
		g_logger.Log(ENG_LOG_ERR, "SetConfigInt error param(%d)=%d", ind, i);
	return ret;
}
bool CQuadConfig::SetConfigFloat(int ind, const float f, bool bSave)
{ 
	bool ret;
	if((bSave)&&(!m_sConfigFile.empty()))
		ret = m_config.SetAndSaveFloat(ind, f, m_sConfigFile.c_str());
	else
		ret = m_config.SetFloat(ind, f);
	if(!ret)
		g_logger.Log(ENG_LOG_ERR, "SetConfigFloat error param(%d)=%f", ind, f);
	return ret;
}
bool CQuadConfig::SetConfigString(int ind, const char* string, bool bSave)
{ 
	bool ret;
	if((bSave)&&(!m_sConfigFile.empty()))
		ret = m_config.SetAndSaveString(ind, string, m_sConfigFile.c_str());
	else
		ret = m_config.SetString(ind, string);
	if(!ret){
		char message[1024];
		CTlabConfig::GetLastError(message, 1024);
		g_logger.Log(ENG_LOG_ERR, "SetConfigString error param(%d)=%s [%s]", ind, string, message);
	}
	return ret;
}

void CQuadConfig::SetUnitinfoNotifyUrl(std::string url)
{
	if(url.empty()) return;
	if(url != m_sUnitinfoNotifyUrl){
		SetConfigString( CFG_UNITINFO_NOTIFY_URL, url.c_str(), true);
		m_sUnitinfoNotifyUrl = url;
	}
}

