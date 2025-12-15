#pragma once
#include "FFParamsTemplate.h"
#include "DshowDeviceInfo.h"

//sezione [GENERAL]
#define CFG_HOME_DIR						0
#define CFG_UUID							1
#define CFG_LOG_FILE						2
#define CFG_LOG_LEVEL						3
#define CFG_DEBUG							4
#define CFG_WEB_PORT						5
#define CFG_MY_ADDRESS						6
#define CFG_WEB_PHP							7
#define CFG_WEB_ROOT						8
#define CFG_MAX_MALFUNCTIONS			    9
#define CFG_MALFUNCTION_RESET_TIMEOUT	    10
#define CFG_CHECK_UPDATE_PATH				11
#define CFG_SCREEN_GRABBER_WIDTH			12
#define CFG_SCREEN_GRABBER_HEIGHT			13
#define CFG_SCREEN_GRABBER_STARTX			14
#define CFG_SCREEN_GRABBER_STARTY			15
#define CFG_SCREEN_GRABBER_MAXFPS			16
#define CFG_SCREEN_GRABBER_DESKTOP_PARAMS	17
#define CFG_SCREEN_GRABBER_WINDOW_TITLE		18
#define CFG_SCREEN_GRABBER_WINDOW_PARAMS	19
#define CFG_LICENSE							20
#define CFG_CODEC_TEMPLATE_FILE				21
#define CFG_ANYWALLMANAGER_SENDSTREAM_URL	22
#define CFG_ANYWALLMANAGER_NOTIFY_URL		23
#define CFG_ANYWALLMANAGER_USER_KEY			24
#define CFG_ANYWALLMANAGER_USER				25
#define CFG_ANYWALLMANAGER_SENDSTREAM_METHOD	26

//sezione [SCREEN_CAPTURE]
#define CFG_ACTIVE			101
#define CFG_AGENT			102
#define CFG_CODEC			103
#define CFG_BITRATE			105
#define CFG_FPS				106
#define CFG_GOP				107
#define CFG_WIDTH			108
#define CFG_HEIGHT			109
#define CFG_DEST_ADDRESS	111
#define CFG_DEST_VIDEO_PORT	112
#define CFG_DEST_AUDIO_PORT	113
#define CFG_SDP				114
#define CFG_FTP_PROTOCOL	115
#define CFG_FTP_ADDRESS		116
#define CFG_FTP_DIR			117
#define CFG_FTP_USER		118
#define CFG_FTP_PWD			119
#define CFG_LABEL			120
#define CFG_DSHOW_FILTER	121
#define CFG_AUDIODSHOW_FILTER	122
#define CFG_AUDIO_ACTIVE	123
#define CFG_TEMPLATE_NAME	124
#define CFG_TRANSMISSION	125


#define SCREEN_CAPTURE_ID		"0"

#ifdef PBLICENSE_LIB
#define APPLICATION_CLSID		"{b3fff3e8-bc84-11eb-8529-0242ac130003}"
#define APPLICATION_CODE		"DKTS" //codice applicativo di 4 caratteri per la licenza
#define LICENSE_STATUS_VOID			0
#define LICENSE_STATUS_VALID		1
#define LICENSE_STATUS_PRE_EXPIRE	2
#define LICENSE_STATUS_EXPIRED		3

#define LICENSE_PRE_EXPIRE_LIMIT	2*30*24*60*60 //2 mesi in secondi
#endif //PBLICENSE_LIB

#include <tlab_config.h>
#include "sender_manager_defines.h"
#include "MonitorInfo.h"
#include "VersionNo.h"

class CSenderConfig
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

	CSenderConfig(void);
	~CSenderConfig(void);

	bool LoadConfig(std::string sConfigFile, char* error);
	void LoadLicenseFile();

	bool SaveConfig();
	void SetWebAddress(std::string address);
	bool SetChar(int ind, const char c, bool bSave);
	bool SetInt(int ind, const int i, bool bSave);
	bool SetFloat(int ind, const float f, bool bSave);
	bool SetString(int ind, const char* string, bool bSave);
	void GenerateUuid();

	std::string m_sConfigFile;
	std::string m_sHomeDir;
	std::string m_sUuid;
	std::string m_sCheckUpdatePath;
	std::string m_sAnywallManagerSendStreamUrl;
	std::string m_sAnywallManagerSendStreamMethod;
	std::string m_sAnywallManagerNotifyUrl;
	std::string m_sAnywallManagerUserKey;
	std::string m_sAnywallManagerUser;
#ifdef PBLICENSE_LIB
	std::string m_sLicense;
	std::string m_sProductKey;
	std::string m_sLicenseExpireDate;
	bool m_bLicenseValid;
	bool m_bLicenseVerified;
	int m_iLicenseStatus;
	std::string m_sLicenseStatusMsg;
	//ver 1.0.2
	std::string m_sLicensePrivateData;
	void VerifyLicense();
#endif
	std::string m_sLogFile;
	int m_nLogLevel;
	bool m_bIsDebug;

	void SaveCurrentTemplate(std::string profileId);
	void SaveFirstTemplate();
	std::string m_sCurrentTemplateName;
	std::string m_sCodecTemplateFile;
	CFFParamsTemplate m_codecTemplate;

	//ScreenCapture params
	bool m_bScreenCaptureActive;
	int m_nScreenCaptureFps;
	int m_nScreenCaptureBitrate;
	int m_nScreenCaptureWidth, m_nScreenCaptureHeight;
	std::string m_sScreenCaptureDestAddress;
	int m_nScreenCaptureDestVideoPort;
	int m_nScreenCaptureDestAudioPort;
	std::string m_sScreenCaptureSdp;
	std::string m_sScreenCaptureFtpProtocol;
	std::string m_sScreenCaptureFtpAddress;
	std::string m_sScreenCaptureFtpDir;
	std::string m_sScreenCaptureFtpUser;
	std::string m_sScreenCaptureFtpPwd;
	std::string m_sScreenCaptureCodec;
	std::string m_sScreenCaptureLabel;
	std::string m_sScreenCaptureAgent;
	std::string m_sScreenCaptureUuid;
	int m_nScreenCaptureGop;
	std::string m_sScreenCaptureDshowFilter;
	bool m_bScreenCaptureStatic;
	std::string m_sScreenCaptureTransmission;

	CList<CDshowDeviceInfo,CDshowDeviceInfo&> *m_dshowDeviceInfoList;//direct show devices
	bool m_bScreenCaptureAudioActive;
	std::string m_sScreenCaptureAudioDshowFilter;

	int m_nMaxMalfunctions; //numero massimo di 'malfunction' prima di riavviare il processo
	int m_nMalfunctionResetTimeout; //numero di secondi (per un viewer 'active') dopo i quali si resetta il contatore dei 'malfuntion'


	//parametri relativi all'interfaccia web
	std::string m_sSenderAddress;
	int m_nWebPort;
	std::string m_sPhpPath;
	std::string m_sWebRoot;

	//parametri relativi allo screen capture recorder
	CList<CMonitorInfo,CMonitorInfo&> *m_monitorInfoList;//Monitors
	int m_nScreenGrabberWidth;
	int m_nScreenGrabberHeight;
	int m_nScreenGrabberStartX;
	int m_nScreenGrabberStartY;
	int m_nScreenGrabberMaxFps;
	std::string m_sScreenGrabberDesktopParams;
	std::string m_sScreenGrabberWindowTitle;
	std::string m_sScreenGrabberWindowParams;
	void FindMonitorInfo();

	static CString GetAppVersion(){
		CString str;
		str.Format("%s", STRFILEVER);
		str.Replace(',', '.');
		str.Remove(' ');
		return str;
	};

private:
	CTlabConfig m_config;
};
