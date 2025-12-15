#include "stdafx.h"
#include "resource.h"
#include ".\senderconfig.h"
#include "regutil.h"
#include "stringutil.h"

CSenderConfig g_config;


using namespace std;

CSenderConfig::CSenderConfig(void)
{
	m_bScreenCaptureActive = false;
	m_bIsDebug = false;
	
	m_sHomeDir = DEFAULT_HOME_DIR;


	m_nWebPort=0;

	m_monitorInfoList=new CList<CMonitorInfo,CMonitorInfo&>;
	m_dshowDeviceInfoList=new CList<CDshowDeviceInfo,CDshowDeviceInfo&>;

#ifdef PBLICENSE_LIB
	m_bLicenseValid=false;
	m_bLicenseVerified=false;
	m_iLicenseStatus=LICENSE_STATUS_VOID;
#endif
}

CSenderConfig::~CSenderConfig(void)
{
	if(m_monitorInfoList){
		m_monitorInfoList->RemoveAll();
		delete m_monitorInfoList;
	}
	if(m_dshowDeviceInfoList){
		m_dshowDeviceInfoList->RemoveAll();
		delete m_dshowDeviceInfoList;
	}
}

bool CSenderConfig::LoadConfig(std::string sConfigFile, char* error)
{
	char sParamPhp[1024];
	sprintf(sParamPhp, "%s%s%s", m_sHomeDir.c_str(), BIN_SUBDIR, EXE_PHP); 
	char sParamWebRoot[1024];
	sprintf(sParamWebRoot, "%s%s", m_sHomeDir.c_str(), HTML_SUBDIR); 

	tlab_config_key_t keys[] = {
		{ CFG_HOME_DIR,   "homeDir", "GENERAL", T_string, DEFAULT_HOME_DIR, DEFAULT_ACCEPTED},
		{ CFG_UUID, "uuid", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_LOG_FILE,   "logFile", "GENERAL", T_string, "log/sendermanager.log", DEFAULT_ACCEPTED},
		{ CFG_LOG_LEVEL,  "logLevel", "GENERAL", T_int, "6", DEFAULT_ACCEPTED},
		{ CFG_DEBUG, "debug", "GENERAL", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_WEB_PORT,	  "webPort", "GENERAL", T_int, "80", DEFAULT_ACCEPTED},
		{ CFG_MY_ADDRESS, "webAddress", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_WEB_PHP,		"webPhp", "GENERAL", T_string, sParamPhp, DEFAULT_ACCEPTED},
		{ CFG_WEB_ROOT,		"webRoot", "GENERAL", T_string, sParamWebRoot, DEFAULT_ACCEPTED},
		{ CFG_MAX_MALFUNCTIONS, "maxMalfunctions", "GENERAL", T_int, "6", DEFAULT_ACCEPTED},
		{ CFG_MALFUNCTION_RESET_TIMEOUT, "malfunctionResetTimeout", "GENERAL", T_int, "60", DEFAULT_ACCEPTED},
		{ CFG_CHECK_UPDATE_PATH,   "checkUpdatePath", "GENERAL", T_string, "c:/prd/version_updater/bin/check_for_update.bat", DEFAULT_ACCEPTED},
		{ CFG_ANYWALLMANAGER_SENDSTREAM_URL,	"anywallmanager_sendstream_url", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_ANYWALLMANAGER_SENDSTREAM_METHOD,	"anywallmanager_sendstream_method", "GENERAL", T_string, "GET", DEFAULT_ACCEPTED},
		{ CFG_ANYWALLMANAGER_NOTIFY_URL,	"anywallmanager_notify_url", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_ANYWALLMANAGER_USER_KEY,		"anywallmanager_user_key", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_ANYWALLMANAGER_USER,		"anywallmanager_user", "GENERAL", T_string, "", DEFAULT_ACCEPTED},

		{ CFG_SCREEN_GRABBER_WIDTH,	  "screenGrabberWidth", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_SCREEN_GRABBER_HEIGHT,	  "screenGrabberHeight", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_SCREEN_GRABBER_STARTX,	  "screenGrabberStartX", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_SCREEN_GRABBER_STARTY,	  "screenGrabberStartY", "GENERAL", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_SCREEN_GRABBER_MAXFPS,	  "screenGrabberMaxFps", "GENERAL", T_int, "25", DEFAULT_ACCEPTED},
		{ CFG_SCREEN_GRABBER_DESKTOP_PARAMS, "screenGrabberDesktopParams", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_SCREEN_GRABBER_WINDOW_TITLE,	"screenGrabberWindowTitle", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_SCREEN_GRABBER_WINDOW_PARAMS,	"screenGrabberWindowParams", "GENERAL", T_string, "", DEFAULT_ACCEPTED},

		{ CFG_LICENSE,		"activationCode", "GENERAL", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_CODEC_TEMPLATE_FILE,		"codecTemplate", "GENERAL", T_string, "", DEFAULT_ACCEPTED},

		{ CFG_ACTIVE, "senderActive",	"SCREEN_CAPTURE", T_int, "0", DEFAULT_ACCEPTED}, 
		{ CFG_TEMPLATE_NAME, "TemplateName", "SCREEN_CAPTURE", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_TRANSMISSION, "Transmission", "SCREEN_CAPTURE", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_AGENT, "Agent", "SCREEN_CAPTURE", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_FPS, "Fps", "SCREEN_CAPTURE", T_int, "25", DEFAULT_ACCEPTED},
		{ CFG_BITRATE, "Bitrate", "SCREEN_CAPTURE", T_int, "512", DEFAULT_ACCEPTED},
		{ CFG_WIDTH, "Width", "SCREEN_CAPTURE", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_HEIGHT, "Height", "SCREEN_CAPTURE", T_int, "-1", DEFAULT_ACCEPTED},
		{ CFG_DEST_ADDRESS, "DestAddress", "SCREEN_CAPTURE", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_DEST_VIDEO_PORT, "DestVideoPort", "SCREEN_CAPTURE", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_DEST_AUDIO_PORT, "DestAudioPort", "SCREEN_CAPTURE", T_int, "0", DEFAULT_ACCEPTED},
		{ CFG_SDP, "Sdp", "SCREEN_CAPTURE", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_FTP_PROTOCOL, "FtpProtocol", "SCREEN_CAPTURE", T_string, "ftp", DEFAULT_ACCEPTED},
		{ CFG_FTP_ADDRESS, "FtpAddress", "SCREEN_CAPTURE", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_FTP_DIR, "FtpDir", "SCREEN_CAPTURE", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_FTP_USER, "FtpUser", "SCREEN_CAPTURE", T_string, "movies", DEFAULT_ACCEPTED},
		{ CFG_FTP_PWD, "FtpPwd", "SCREEN_CAPTURE", T_string, "movies", DEFAULT_ACCEPTED},
		{ CFG_CODEC, "Codec", "SCREEN_CAPTURE", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_LABEL, "Label", "SCREEN_CAPTURE", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_GOP, "Gop", "SCREEN_CAPTURE", T_int, "50", DEFAULT_ACCEPTED},
		{ CFG_DSHOW_FILTER, "DshowFilter", "SCREEN_CAPTURE", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_AUDIODSHOW_FILTER, "AudioDshowFilter", "SCREEN_CAPTURE", T_string, "", DEFAULT_ACCEPTED},
		{ CFG_AUDIO_ACTIVE, "AudioActive",	"SCREEN_CAPTURE", T_int, "0", DEFAULT_ACCEPTED}, 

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

	std::string homeDir = m_config.GetString(CFG_HOME_DIR);
	m_sHomeDir = add_dir_separator(m_config.GetString(CFG_HOME_DIR));
	
	m_sCheckUpdatePath = m_config.GetString(CFG_CHECK_UPDATE_PATH);
	m_nMaxMalfunctions = m_config.GetInt(CFG_MAX_MALFUNCTIONS);
	m_nMalfunctionResetTimeout = m_config.GetInt(CFG_MALFUNCTION_RESET_TIMEOUT);
	
	m_sLogFile = m_sHomeDir + string(m_config.GetString(CFG_LOG_FILE));
	m_nLogLevel = m_config.GetInt(CFG_LOG_LEVEL);
	m_bIsDebug = (m_config.GetInt(CFG_DEBUG) == 0) ? false : true;
	
	m_sUuid = m_config.GetString(CFG_UUID);
	m_sSenderAddress = m_config.GetString(CFG_MY_ADDRESS);
	m_nWebPort = m_config.GetInt(CFG_WEB_PORT);
	m_sPhpPath = m_config.GetString(CFG_WEB_PHP);
	m_sWebRoot = m_config.GetString(CFG_WEB_ROOT);
	m_sAnywallManagerSendStreamUrl = m_config.GetString(CFG_ANYWALLMANAGER_SENDSTREAM_URL);
	m_sAnywallManagerSendStreamMethod = m_config.GetString(CFG_ANYWALLMANAGER_SENDSTREAM_METHOD);
	m_sAnywallManagerNotifyUrl = m_config.GetString(CFG_ANYWALLMANAGER_NOTIFY_URL);
	m_sAnywallManagerUserKey = m_config.GetString(CFG_ANYWALLMANAGER_USER_KEY);
	m_sAnywallManagerUser = m_config.GetString(CFG_ANYWALLMANAGER_USER);
	m_nScreenGrabberWidth = m_config.GetInt(CFG_SCREEN_GRABBER_WIDTH);
	m_nScreenGrabberHeight = m_config.GetInt(CFG_SCREEN_GRABBER_HEIGHT);
	m_nScreenGrabberStartX = m_config.GetInt(CFG_SCREEN_GRABBER_STARTX);
	m_nScreenGrabberStartY = m_config.GetInt(CFG_SCREEN_GRABBER_STARTY);
	m_nScreenGrabberMaxFps = m_config.GetInt(CFG_SCREEN_GRABBER_MAXFPS);
	m_sScreenGrabberDesktopParams = m_config.GetString(CFG_SCREEN_GRABBER_DESKTOP_PARAMS);
	m_sScreenGrabberWindowTitle = m_config.GetString(CFG_SCREEN_GRABBER_WINDOW_TITLE);
	m_sScreenGrabberWindowParams = m_config.GetString(CFG_SCREEN_GRABBER_WINDOW_PARAMS);
#ifdef PBLICENSE_LIB
	m_sLicense = m_config.GetString(CFG_LICENSE);
	m_sLicenseExpireDate = std::string("");
	m_sLicensePrivateData = homeDir + m_sConfigFile;
	m_sLicensePrivateData = CStringUtil::to_lowercase(m_sLicensePrivateData);
#endif





	//////TEMPORANEO//////////
	////serve per inserire la sezione GENERAL nel file di configurazione (stile file INI)
//	m_config.WriteFile(sConfigFile.c_str());
	////da eliminare nelle versioni successive


	if(((int)m_sLogFile.size()) > 0)
	{
		std::vector<const char*> logargs;  

		logargs.push_back("--rotating_log=1");
		logargs.push_back("--appname=sendernode");
		CString param1;
		param1.Format("--filename=%s", m_sLogFile.c_str());
		logargs.push_back(param1);
		CString param2;
		param2.Format("--loglevel=%d", m_nLogLevel);
		logargs.push_back(param2);
		CString param3;
		param3.Format("--add_debug_trace=%d", m_bIsDebug);
		logargs.push_back(param3);
		CString param4;
		param4.Format("--max_file_size=%d", 5 * 1024 * 1024);
		logargs.push_back(param4);
		CString param5;
		param5.Format("--max_num_files=%d", 5);
		logargs.push_back(param5);
		LOG_INIT(logargs.size(), &logargs[0])

	}
	LOG_NOTICE( "****************************************************************************");
	LOG_NOTICE( "****** start Sender Manager ver. %s ****** (built on %s %s) ", g_config.GetAppVersion(), __DATE__, __TIME__);


	m_sCodecTemplateFile = m_config.GetString(CFG_CODEC_TEMPLATE_FILE);
	if ( m_sCodecTemplateFile.empty() ) {
		LOG_ERROR("Impossibile inizializzare il sender:  parametro 'codecTemplate' mancante");
		return false;
	}
	m_codecTemplate.FreeTemplate();
	CFile ft;
	char buf[512];	
	if( !ft.Open( m_sCodecTemplateFile.c_str(),  CFile::modeRead ) ) 
	{
		LOG_ERROR("Impossibile aprire il file template dei codec <%s>", m_sCodecTemplateFile.c_str());
		return false;
	}

	CArchive arct( &ft, CArchive::load, 512, buf );
	m_codecTemplate.Load(arct);
	LOG_NOTICE("Loaded template from %s", m_sCodecTemplateFile.c_str());
	try
	{
		ft.Close();
	}
	catch(...){}

	//ScreenCapture params
	m_bScreenCaptureActive = (m_config.GetInt(CFG_ACTIVE) == 0) ? false : true;
	m_sCurrentTemplateName = m_config.GetString(CFG_TEMPLATE_NAME);
	m_sScreenCaptureTransmission = m_config.GetString(CFG_TRANSMISSION);
	m_sScreenCaptureUuid = m_sUuid + std::string("-") + std::string(SCREEN_CAPTURE_ID);
	m_sScreenCaptureAgent = m_config.GetString(CFG_AGENT);
	m_nScreenCaptureFps = m_config.GetInt(CFG_FPS);
	m_nScreenCaptureBitrate = m_config.GetInt(CFG_BITRATE);
	m_nScreenCaptureWidth = m_config.GetInt(CFG_WIDTH);
	m_nScreenCaptureHeight = m_config.GetInt(CFG_HEIGHT);
	m_sScreenCaptureDestAddress = m_config.GetString(CFG_DEST_ADDRESS);
	m_bScreenCaptureStatic = (!m_sScreenCaptureDestAddress.empty());
	m_nScreenCaptureDestVideoPort = m_config.GetInt(CFG_DEST_VIDEO_PORT);
	m_nScreenCaptureDestAudioPort = m_config.GetInt(CFG_DEST_AUDIO_PORT);
	m_sScreenCaptureSdp = m_config.GetString(CFG_SDP);
	m_sScreenCaptureFtpProtocol = m_config.GetString(CFG_FTP_PROTOCOL);
	m_sScreenCaptureFtpAddress = m_config.GetString(CFG_FTP_ADDRESS);
	m_sScreenCaptureFtpDir = m_config.GetString(CFG_FTP_DIR);
	m_sScreenCaptureFtpUser = m_config.GetString(CFG_FTP_USER);
	m_sScreenCaptureFtpPwd = m_config.GetString(CFG_FTP_PWD);
	m_sScreenCaptureCodec = m_config.GetString(CFG_CODEC);
	m_sScreenCaptureLabel = m_config.GetString(CFG_LABEL);
	m_nScreenCaptureGop = m_config.GetInt(CFG_GOP);
	m_sScreenCaptureDshowFilter = m_config.GetString(CFG_DSHOW_FILTER);
	m_sScreenCaptureAudioDshowFilter = m_config.GetString(CFG_AUDIODSHOW_FILTER);
	m_bScreenCaptureAudioActive = (m_config.GetInt(CFG_AUDIO_ACTIVE) == 0) ? false : true;

	if(m_sCurrentTemplateName.empty())
		SaveFirstTemplate();

	if(m_sUuid.empty()){
		GenerateUuid();
	}

#ifdef PBLICENSE_LIB
	LoadLicenseFile();
	bool ok = LICENSE_LOAD_VER2( APPLICATION_CODE, m_sLicensePrivateData.c_str(), m_sLicense.c_str());
	if(!ok)
		ok = LICENSE_LOAD(APPLICATION_CODE, m_sLicense.c_str());
	int ver=0;
	LICENSE_GET_VERSION(&ver);

	if(ok){
		LOG_NOTICE("codice attivazione letto correttamente");
		if(ver==1){
			char license[256];
			memset(license, 0x00, sizeof(license));
			ok = LICENSE_UPGRADE_VER2(m_sLicensePrivateData.c_str(), license);
			if(!ok){
				//se l'upgrade non riesce, si invalida la licenza
				LOG_ERROR( "upgrade codice attivazione da ver 1 a ver 2 FALLITO");
				m_bLicenseValid=false;
				m_bLicenseVerified=false;
				m_sLicenseStatusMsg = std::string(CString(MAKEINTRESOURCE(IDS_NOTLICENSED_CODE)));
			}else{
				if(g_config.SetString(CFG_LICENSE, license, true)){
					LOG_INFO( "upgrade codice attivazione da ver 1 a ver 2 ESEGUITO: %s", license);
					m_sLicense = std::string(license);
					ok = LICENSE_LOAD_VER2( APPLICATION_CODE, m_sLicensePrivateData.c_str(), m_sLicense.c_str());
					LOG_INFO( "license [%s] upgraded - version: 2", m_sLicense.c_str());
				}else{
					LOG_ERROR( "upgrade codice attivazione da ver 1 a ver 2 FALLITO");
					m_bLicenseValid=false;
					m_bLicenseVerified=false;
					m_sLicenseStatusMsg = std::string(CString(MAKEINTRESOURCE(IDS_NOTLICENSED_CODE)));
				}
			}

		}


		m_bLicenseValid=true;
		VerifyLicense();
	}
	else
	{
		LOG_NOTICE("Lettura codice attivazione FALLITO: non valido");
		m_bLicenseValid=false;
		m_bLicenseVerified=false;
//		m_sLicenseStatusMsg = std::string("Codice attivazione non valido.");
		m_sLicenseStatusMsg = std::string(CString(MAKEINTRESOURCE(IDS_NOTLICENSED_CODE)));
	}
	char product_key[256];
	memset(product_key, 0x00, sizeof(product_key));
	LICENSE_GET_PRODUCT_KEY_VER2(APPLICATION_CODE, m_sLicensePrivateData.c_str(), product_key);
	m_sProductKey = product_key;
	LOG_TRACE( "priv: %s - product_key: %s", m_sLicensePrivateData.c_str(), m_sProductKey.c_str());

	if(m_bLicenseVerified == false){
		m_bScreenCaptureActive = false;
	}
#endif

	return true;
}

#ifdef PBLICENSE_LIB
void CSenderConfig::VerifyLicense()
{
	int ver=-1;
	LICENSE_GET_VERSION(&ver);
	bool verified = false;
	if(ver == 1)
		verified = LICENSE_IS_VERIFIED(APPLICATION_CODE);
	else if(ver == 2)
		verified = LICENSE_IS_VERIFIED_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str());
	LOG_DEBUG( "License %sverified (version %d)",verified?"":"NOT ", ver);
	if(verified)
	{
		m_bLicenseVerified=true;
		char date[256];
		memset(date, 0x00, sizeof(date));
		LICENSE_GET_EXPIRATION_DATE(date);
		m_sLicenseExpireDate = std::string(date);
		m_iLicenseStatus=LICENSE_STATUS_VALID;
		if( LICENSE_HAS_EXPIRATION_DATE() ){
			std::tm tm1 = {0};
			sscanf_s(m_sLicenseExpireDate.c_str(), "%2d/%2d/%4d", &tm1.tm_mday, &tm1.tm_mon, &tm1.tm_year);
			tm1.tm_year -= 1900; // Year since 1900
			tm1.tm_mon -= 1;     // 0-11

			time_t expire_time = mktime(&tm1);
			time_t pre_exire_time = expire_time - LICENSE_PRE_EXPIRE_LIMIT; 
			time_t now = time(NULL);
			if(now > pre_exire_time){
				LOG_NOTICE( "La licenza sta per scadere [data_scadenza=%s] ", m_sLicenseExpireDate.c_str());
				m_sLicenseStatusMsg = std::string(CString(MAKEINTRESOURCE(IDS_LICENSED_PRE_EXPIRE)))+m_sLicenseExpireDate;
				m_iLicenseStatus=LICENSE_STATUS_PRE_EXPIRE;
			}else{
//				m_sLicenseStatusMsg = std::string("Prodotto registrato con periodo di valutazione. Data scadenza: ")+m_sLicenseExpireDate;
				m_sLicenseStatusMsg = std::string(CString(MAKEINTRESOURCE(IDS_LICENSED_WITH_EVALUATION)))+m_sLicenseExpireDate;
			}


		}else{
//				m_sLicenseStatusMsg = std::string("Prodotto registrato correttamente. Data scadenza: ")+m_sLicenseExpireDate;
			m_sLicenseStatusMsg = std::string(CString(MAKEINTRESOURCE(IDS_LICENSED_NO_EVALUATION)))+m_sLicenseExpireDate;
		}
	}
	else
	{
		m_bLicenseVerified=false;
		if(LICENSE_VERIFY_APPLICATION(APPLICATION_CODE) == false){
//				m_sLicenseStatusMsg = std::string("Codice attivazione non valido. Rilasciato per altra applicazione");
			m_sLicenseStatusMsg = std::string(CString(MAKEINTRESOURCE(IDS_NOTLICENSED_APPLICATION)));
			m_iLicenseStatus=LICENSE_STATUS_VOID;
		}
		else if(LICENSE_VERIFY_HARDWARE() == false){
//				m_sLicenseStatusMsg = std::string("Codice attivazione non valido. Rilasciato per altro PC");
			m_sLicenseStatusMsg = std::string(CString(MAKEINTRESOURCE(IDS_NOTLICENSED_HARDWARE)));
			m_iLicenseStatus=LICENSE_STATUS_VOID;
		}
		else if((ver == 2)&&(LICENSE_VERIFY_SOFTWARE(m_sLicensePrivateData.c_str()) == false)){
			m_sLicenseStatusMsg = std::string(CString(MAKEINTRESOURCE(IDS_NOTLICENSED_SOFTWARE)));
			m_iLicenseStatus=LICENSE_STATUS_VOID;
		}
		else if(LICENSE_VERIFY_EXPIRATION_DATE() == false){
			char date[256];
			memset(date, 0x00, sizeof(date));
			LICENSE_GET_EXPIRATION_DATE(date);
			m_sLicenseExpireDate = std::string(date);
//				m_sLicenseStatusMsg = std::string("Periodo di valutazione terminato. Data scadenza: ")+m_sLicenseExpireDate;
			m_sLicenseStatusMsg = std::string(CString(MAKEINTRESOURCE(IDS_NOTLICENSED_EXPIRED)))+m_sLicenseExpireDate;
			m_iLicenseStatus=LICENSE_STATUS_EXPIRED;
		}else{
//				m_sLicenseStatusMsg = std::string("Codice attivazione non valido.");
			m_sLicenseStatusMsg = std::string(CString(MAKEINTRESOURCE(IDS_NOTLICENSED_CODE)));
			m_iLicenseStatus=LICENSE_STATUS_VOID;
		}
	}
	LOG_NOTICE("%s", g_config.m_sLicenseStatusMsg.c_str());

}
#endif

void CSenderConfig::LoadLicenseFile(){
	std::string sLicenseFile="";
	sLicenseFile = g_config.m_sHomeDir + string(BIN_SUBDIR) + string("DesktopSender.dll");

	if(m_sLicense.empty()){
		FILE* f1;
		f1=fopen(sLicenseFile.c_str(), "r+");
		if(f1==NULL)
		{
			return;
		}

		std::string regpath = std::string("Software\\Classes\\PBLicense\\") + std::string(APPLICATION_CODE);
		//si cerca la chiave nel registry
		std::string regvalue = CRegUtil::getkey(HKEY_CURRENT_USER, regpath);
		if(!regvalue.empty()){
			//se la chiave e' gia' stata scritta
			//la licenza temporanea e' gia' stata letta una volta
			//quindi salto e la cancello
		}else{
			//leggo una chiave temporanea
			char buff[1000];
			while( !feof( f1 ) )
			{
				memset(buff, 0, sizeof(buff));
				fgets(buff, sizeof(buff), f1);
				if(strlen(buff)==0)
					continue;
				CString lic=buff;
				m_sLicense = std::string(buff);
				break;
			}
			g_config.SetString(CFG_LICENSE, m_sLicense.c_str(), true);

			//ho letto la chiave temporanea percio' scrivo nel registry
			CRegUtil::createkey(HKEY_CURRENT_USER, regpath, APPLICATION_CLSID);
		}			
		fclose(f1);	
	}
	remove(sLicenseFile.c_str());
}

void CSenderConfig::GenerateUuid(){
	UUID uuid;
	::ZeroMemory(&uuid, sizeof(UUID));
	::UuidCreate(&uuid);

    char* buffer;
    if (UuidToString(&uuid, (RPC_CSTR*)&buffer) == RPC_S_OK){
		m_sUuid = std::string(buffer);
		m_sScreenCaptureUuid = m_sUuid + std::string("-") + std::string(SCREEN_CAPTURE_ID);
		SetString(CFG_UUID, m_sUuid.c_str(), true);
		LOG_NOTICE( "Generato nuovo UUID = %s", m_sUuid.c_str());
        RpcStringFree((RPC_CSTR*)&buffer);
    }
    else{
		LOG_ERROR("Error: Cannot format given GUID to a string.");
    }
}

bool CSenderConfig::SaveConfig(){
	
	if(!m_sConfigFile.empty())
		return m_config.WriteFile(m_sConfigFile.c_str());
	return false;
}

void CSenderConfig::SetWebAddress(string address){
	if(address.empty())
		return;
	m_sSenderAddress = address;
	m_config.SetString(CFG_MY_ADDRESS, address.c_str());

}

bool CSenderConfig::SetChar(int ind, const char c, bool bSave)
{
	if((bSave)&&(!m_sConfigFile.empty()))
		return m_config.SetAndSaveChar(ind, c, m_sConfigFile.c_str());
	else
		return m_config.SetChar(ind, c);
}
bool CSenderConfig::SetInt(int ind, const int i, bool bSave)
{ 
	if((bSave)&&(!m_sConfigFile.empty()))
		return m_config.SetAndSaveInt(ind, i, m_sConfigFile.c_str());
	else
		return m_config.SetInt(ind, i);
}
bool CSenderConfig::SetFloat(int ind, const float f, bool bSave)
{ 
	if((bSave)&&(!m_sConfigFile.empty()))
		return m_config.SetAndSaveFloat(ind, f, m_sConfigFile.c_str());
	else
		return m_config.SetFloat(ind, f);
}
bool CSenderConfig::SetString(int ind, const char* string, bool bSave)
{ 
	if((bSave)&&(!m_sConfigFile.empty()))
		return m_config.SetAndSaveString(ind, string, m_sConfigFile.c_str());
	else
		return m_config.SetString(ind, string);
}

BOOL CALLBACK MonitorEnumProc(HMONITOR hMonitor, HDC hdcMonitor, LPRECT lprcMonitor, LPARAM dwData)
{
    int *Count = (int*)dwData;
    (*Count)++;
	CMonitorInfo mi;
	mi.LogicalName.Format("Monitor %d", *Count);
	mi.LogicalRect.top = lprcMonitor->top;
	mi.LogicalRect.left = lprcMonitor->left;
	mi.LogicalRect.bottom = lprcMonitor->bottom;
	mi.LogicalRect.right = lprcMonitor->right;
//	LOG_NOTICE("info of monitor[%d] = [%d, %d, %d, %d]", *Count, lprcMonitor->top, lprcMonitor->left, lprcMonitor->bottom, lprcMonitor->right);

	MONITORINFOEX mm;
	mm.cbSize = sizeof(mm);
	if(GetMonitorInfo(hMonitor, &mm)){
		LOG_DEBUG("added MonitorInfo: %s - GetMonitorInfo [%d, %d, %d x %d, %s]", mi.LogicalName, mi.LogicalRect.top, mi.LogicalRect.left, mi.LogicalRect.Width(), mi.LogicalRect.Height(), mm.szDevice);

		DEVMODE devm;
		ZeroMemory(&devm, sizeof(DEVMODE));
		devm.dmSize = sizeof(DEVMODE);
		if(EnumDisplaySettingsEx(mm.szDevice, ENUM_CURRENT_SETTINGS, &devm, EDS_ROTATEDMODE)){
			mi.bitPerPixel = devm.dmBitsPerPel;
			mi.screenFrequency = devm.dmDisplayFrequency;
			mi.displayOrientation = devm.dmDisplayOrientation;
			mi.isVertical = (devm.dmDisplayOrientation == DMDO_90) || (devm.dmDisplayOrientation == DMDO_270);
			LOG_DEBUG( "added MonitorInfo: %s  - EnumDisplaySettingsEx [%d bit, %d hz, orientation %s (%x)]", mi.LogicalName, devm.dmBitsPerPel, devm.dmDisplayFrequency, (mi.isVertical?"PORTRAIT":"LANDSCAPE"), devm.dmDisplayOrientation);
		}

		HDC source_hdc = CreateDC(NULL, mm.szDevice, NULL, NULL);
		if (source_hdc) {
			mi.LogicalRect.right = mi.LogicalRect.left + GetDeviceCaps(source_hdc, HORZRES);
			mi.LogicalRect.bottom = mi.LogicalRect.top + GetDeviceCaps(source_hdc, VERTRES);
			mi.PhysicalSize.cx = GetDeviceCaps(source_hdc, DESKTOPHORZRES);
			mi.PhysicalSize.cy = GetDeviceCaps(source_hdc, DESKTOPVERTRES);
			if(mi.LogicalRect.Height() != 0){
				float ScreenScalingFactor = (float)mi.PhysicalSize.cy / (float)mi.LogicalRect.Height();
				mi.zoomScaling = (int)(ScreenScalingFactor*100);
			}
			LOG_DEBUG( "added MonitorInfo: %s  - GetDeviceCaps: [LOGICAL DESKTOP %d x %d] ", mi.LogicalName, mi.LogicalRect.Width(), mi.LogicalRect.Height());
			LOG_DEBUG( "added MonitorInfo: %s  - GetDeviceCaps: [PHYSICAL DESKTOP %d x %d] [zoom: %d%%]", mi.LogicalName, mi.PhysicalSize.cx, mi.PhysicalSize.cy, mi.zoomScaling);

			DeleteDC(source_hdc);
		}
	}else{
//		mi.LogicalRect.CopyRect(lprcMonitor);
		mi.LogicalRect.top = lprcMonitor->top;
		mi.LogicalRect.left = lprcMonitor->left;
		mi.LogicalRect.bottom = lprcMonitor->bottom;
		mi.LogicalRect.right = lprcMonitor->right;
		LOG_DEBUG("added MonitorInfo: %s - MonitorEnumProc [%d, %d, %d, %d]", mi.LogicalName, mi.LogicalRect.top, mi.LogicalRect.left, mi.LogicalRect.bottom, mi.LogicalRect.right);
	}
	g_config.m_monitorInfoList->AddTail(mi);

	if((g_config.m_nScreenGrabberWidth < 0)&&(g_config.m_nScreenGrabberHeight < 0)&&(mi.LogicalRect.top == 0)&&(mi.LogicalRect.left==0)){
		//inizializzazione parametri
		g_config.m_nScreenGrabberStartY = mi.LogicalRect.top;
		g_config.m_nScreenGrabberStartX = mi.LogicalRect.left;
		g_config.m_nScreenGrabberWidth = mi.LogicalRect.Width();
		g_config.m_nScreenGrabberHeight = mi.LogicalRect.Height();
	}




/*
	w = GetSystemMetrics(SM_CXSCREEN);
	h = GetSystemMetrics(SM_CYSCREEN);
	LOG_INFO("added MonitorInfo: %s - GetSystemMetrics [%d x %d]", mi.LogicalName, w, h);
*/




    return TRUE;
}

int compareMonitorInfoFn(const void * v1, const void * v2)
{
	CMonitorInfo *mon1 = (CMonitorInfo *)v1;
	CMonitorInfo *mon2 = (CMonitorInfo *)v2;
	return ((mon1->LogicalRect.top * 100000) + mon1->LogicalRect.left) > ((mon2->LogicalRect.top * 100000) + mon2->LogicalRect.left);
}

void CSenderConfig::FindMonitorInfo()
{
/*
    HDC source_hdc = GetDC(NULL);
    if (source_hdc) {

		int horzres = GetDeviceCaps(source_hdc, HORZRES);
		int vertres = GetDeviceCaps(source_hdc, VERTRES);
		LOG_INFO("GetDeviceCaps: [RES %d x %d]", horzres, vertres);
		int desktophorzres = GetDeviceCaps(source_hdc, DESKTOPHORZRES);
		int desktopvertres = GetDeviceCaps(source_hdc, DESKTOPVERTRES);
		LOG_INFO("GetDeviceCaps: [DESKTOP %d x %d]", desktophorzres, desktopvertres);

		// desktop -- get the right height and width for scaling DPI 
		RECT virtual_rect;		
		virtual_rect.left = GetSystemMetrics(SM_XVIRTUALSCREEN);
		virtual_rect.top = GetSystemMetrics(SM_YVIRTUALSCREEN);
		virtual_rect.right = (virtual_rect.left + GetSystemMetrics(SM_CXVIRTUALSCREEN)) * desktophorzres / horzres;
		virtual_rect.bottom = (virtual_rect.top + GetSystemMetrics(SM_CYVIRTUALSCREEN)) * desktopvertres / vertres;

		LOG_INFO("GetDeviceCaps: virtual_rect - [VIRTUAL X=%d  Y=%d  W=%d  H=%d]", virtual_rect.left, virtual_rect.top, virtual_rect.right-virtual_rect.left, virtual_rect.bottom-virtual_rect.top);
		ReleaseDC(NULL, source_hdc);
    }
*/

    int Count = 0;
	if (EnumDisplayMonitors(NULL, NULL, MonitorEnumProc, (LPARAM)&Count)){
		LOG_NOTICE("number of monitors = %d", Count);

		if(m_monitorInfoList){
			CArray<CMonitorInfo,CMonitorInfo&> vector;
			POSITION pos = m_monitorInfoList->GetHeadPosition();		
			int i=0;
			while(pos != NULL)
			{
				vector.Add(m_monitorInfoList->GetNext(pos));
			}
			// sort array
			qsort(vector.GetData(), vector.GetSize(), sizeof(CMonitorInfo), compareMonitorInfoFn);
			// empty list and fill it with the sorted data
			m_monitorInfoList->RemoveAll();
			int n=vector.GetCount();
			for(i=0;i<n;i++)
			{
				vector[i].LogicalName.Format("Monitor %d", i+1);
				LOG_DEBUG("added MonitorInfo: %s - reordered [%d, %d, %d, %d]", vector[i].LogicalName, vector[i].LogicalRect.top, vector[i].LogicalRect.left, vector[i].LogicalRect.bottom, vector[i].LogicalRect.right);
				m_monitorInfoList->AddTail(vector[i]);
			}
		}
        return;
	}
	LOG_ERROR("EnumDisplayMonitors failed");
}

void CSenderConfig::SaveCurrentTemplate(std::string profileId)
{ 
	CString sDescription, sCodec, sCodecDescription, sAgent, sTransmission, sTransmissionDescription;

	if(m_codecTemplate.GetTemplateInfo(profileId.c_str(), sDescription, sCodec, sCodecDescription, sAgent, sTransmission, sTransmissionDescription)){
		if(!SetString(CFG_CODEC, sCodec, true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [codec=%s] ", sCodec);
			return;
		}
		m_sScreenCaptureCodec = std::string(sCodec);
		LOG_NOTICE( "cambiato parametro [codec=%s]", sCodec);


		if(!SetString(CFG_AGENT, sAgent, true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [agent=%s] ", std::string(sAgent).c_str());
			return;
		}
		m_sScreenCaptureAgent = std::string(sAgent);
		LOG_NOTICE( "cambiato parametro [agent=%s]", m_sScreenCaptureAgent.c_str());

		if(!SetString(CFG_TRANSMISSION, sTransmission, true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [transmission=%s] ", sTransmission);
			return;
		}
		m_sScreenCaptureTransmission = std::string(sTransmission);
		LOG_NOTICE( "cambiato parametro [transmission=%s]", sTransmission);


		if(!SetString(CFG_TEMPLATE_NAME, profileId.c_str(), true)){
			LOG_NOTICE( "fallito il salvataggio del parametro [TemplateName=%s] ", std::string(profileId).c_str());
			return;
		}
		m_sCurrentTemplateName = profileId;
		LOG_NOTICE( "cambiato parametro [TemplateName=%s]", m_sCurrentTemplateName.c_str());
	}
}

void CSenderConfig::SaveFirstTemplate()
{ 
	int numCodecs = g_config.m_codecTemplate.GetNumCodecs();
	CString sId, sDescription, sCodec, sCodecDescription, sAgent, sTransmission, sTransmissionDescription;
	if(numCodecs > 0){
		if(g_config.m_codecTemplate.GetTemplateInfo(0, sId, sDescription, sCodec, sCodecDescription, sAgent, sTransmission, sTransmissionDescription)){
			if(!SetString(CFG_CODEC, sCodec, true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [codec=%s] ", sCodec);
				return;
			}
			m_sScreenCaptureCodec = std::string(sCodec);
			LOG_NOTICE( "cambiato parametro [codec=%s]", sCodec);


			if(!SetString(CFG_AGENT, sAgent, true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [agent=%s] ", std::string(sAgent).c_str());
				return;
			}
			m_sScreenCaptureAgent = std::string(sAgent);
			LOG_NOTICE( "cambiato parametro [agent=%s]", m_sScreenCaptureAgent.c_str());

			if(!SetString(CFG_TRANSMISSION, sTransmission, true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [transmission=%s] ", sTransmission);
				return;
			}
			m_sScreenCaptureTransmission = std::string(sTransmission);
			LOG_NOTICE( "cambiato parametro [transmission=%s]", sTransmission);


			if(!SetString(CFG_TEMPLATE_NAME, sId, true)){
				LOG_NOTICE( "fallito il salvataggio del parametro [TemplateName=%s] ", sId);
				return;
			}
			m_sCurrentTemplateName = std::string(sId);
			LOG_NOTICE( "cambiato parametro [TemplateName=%s]", m_sCurrentTemplateName.c_str());
		}
	}

}

