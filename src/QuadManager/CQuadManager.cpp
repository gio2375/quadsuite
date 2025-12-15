

//#include <fstream>
//#include <iostream>
//#include <stdlib.h>
//#include <stdio.h>
#include <algorithm>

//#include <signal.h>
//#include <time.h>
//#include <sys/types.h>
#include <sys/stat.h>

#ifdef _WIN32
//#include <winsock2.h>
//#include <ws2tcpip.h>
//#include <windows.h>
//#include <direct.h>
//#include <string>

#define stat _stat
#define mkdir _mkdir
#else
#include <unistd.h>
#include <dirent.h>
#endif

//#include <process.h>
#include <io.h>
#include <map>
/*
#include <vector>
#include <string>
#include <sstream>
*/

#include <atlstr.h>
#include <SetupApi.h>
#pragma comment(lib, "setupapi.lib")


#include "CQuadManager.h"
#include "CViewerManager.h"
#include "UdpStreamRepeater.h"
#include "DesktopSender.h"
#include "DesktopRecorder.h"
#include "UnitinfoNotifier.h"
#include "quad_manager_utils.h"
#include "Mp4ProxyUtils.h"   
#include "stringutil.h"
#include "xml/rapidxml.hpp"
#include "xml/rapidxml_utils.hpp"
#include "xml/rapidxml_print.hpp"

extern bool g_want_stop;
#include "QuadConfig.h"
extern CQuadConfig g_config;

#include <eng_log.h>
//l'unica istanza del logger
CEngLog g_logger;

#include "PBLicenseLib.h"
#include "PBCmdLineLib.h"

extern CQuadManager g_manager;

using namespace std;


#ifdef _WIN32
/*
static int pthread_mutex_init(pthread_mutex_t *mutex, void *unused) {
  unused = NULL;
  *mutex = CreateMutex(NULL, FALSE, NULL);
  return *mutex == NULL ? -1 : 0;
}

static int pthread_mutex_destroy(pthread_mutex_t *mutex) {
  return CloseHandle(*mutex) == 0 ? -1 : 0;
}

static int pthread_mutex_lock(pthread_mutex_t *mutex) {
	g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "pthread_mutex_lock %x", mutex);
  return WaitForSingleObject(*mutex, INFINITE) == WAIT_OBJECT_0? 0 : -1;
}

static int pthread_mutex_unlock(pthread_mutex_t *mutex) {
	g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "pthread_mutex_unlock %x", mutex);
  return ReleaseMutex(*mutex) == 0 ? -1 : 0;
}
*/
static int pthread_mutex_init(SDL_mutex **mutex, void *unused) {
  unused = NULL;
  *mutex = SDL_CreateMutex();
  return *mutex != NULL;
}

static int pthread_mutex_destroy(SDL_mutex **mutex) {
	if(*mutex!=NULL)
		SDL_DestroyMutex(*mutex);
	return 1;
}

static int pthread_mutex_lock(SDL_mutex **mutex) {
	g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "SDL_LockMutex %x", *mutex);
	return SDL_LockMutex(*mutex);
}

static int pthread_mutex_unlock(SDL_mutex **mutex) {
	g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "SDL_UnlockMutex %x", *mutex);
  return SDL_UnlockMutex(*mutex);
}
#endif

static float CalculateCPULoad(unsigned long long idleTicks, unsigned long long totalTicks)
{
   static unsigned long long _previousTotalTicks = 0;
   static unsigned long long _previousIdleTicks = 0;

   unsigned long long totalTicksSinceLastTime = totalTicks-_previousTotalTicks;
   unsigned long long idleTicksSinceLastTime  = idleTicks-_previousIdleTicks;

   float ret = 1.0f-((totalTicksSinceLastTime > 0) ? ((float)idleTicksSinceLastTime)/totalTicksSinceLastTime : 0);

   _previousTotalTicks = totalTicks;
   _previousIdleTicks  = idleTicks;
   return ret;
}

static unsigned long long FileTimeToInt64(const FILETIME & ft) {return (((unsigned long long)(ft.dwHighDateTime))<<32)|((unsigned long long)ft.dwLowDateTime);}

// Returns 1.0f for "CPU fully pinned", 0.0f for "CPU idle", or somewhere in between
// You'll need to call this at regular intervals, since it measures the load between
// the previous call and the current one.  Returns -1.0 on error.
float GetCPULoad()
{
   FILETIME idleTime, kernelTime, userTime;
   return GetSystemTimes(&idleTime, &kernelTime, &userTime) ? CalculateCPULoad(FileTimeToInt64(idleTime), FileTimeToInt64(kernelTime)+FileTimeToInt64(userTime)) : -1.0f;
}

 DWORD GetProcessorCount() 
 {
      SYSTEM_INFO sysinfo;  
      DWORD dwNumberOfProcessors; 
      GetSystemInfo(&sysinfo); 
      dwNumberOfProcessors = sysinfo.dwNumberOfProcessors; 
      return dwNumberOfProcessors; 
 } 
 vector<PCTSTR> GetValidCounterNames() 
 { 
     vector<PCTSTR> validCounterNames; 
     DWORD dwNumberOfProcessors = GetProcessorCount(); 
     DWORD index; 
     vector<PCTSTR> vszProcessNames; 
     TCHAR * szCounterName; 
     validCounterNames.push_back(TEXT("\\Processor(_Total)\\% Processor Time")); 
     validCounterNames.push_back(TEXT("\\Processor(_Total)\\% Idle Time")); 
     // skip some codes
     return validCounterNames;
 } 

void Log(int level, const char fmt[], ...)
{
	char message[1024];
	va_list ap;

	va_start(ap, fmt);
	vsprintf(message, fmt, ap);
	va_end(ap);
	g_logger.LogMessage(level, message);
}

static void my_log_function(int level, void* h, const char* message)
{
	CEngLog* pLogger = (CEngLog*)h;
	if (pLogger != NULL) {
		pLogger->LogMessage(level, message);
	}
}

static void die(const char *fmt, ...) {
  va_list ap;
  char msg[200];

  va_start(ap, fmt);
  _vsnprintf(msg, sizeof(msg), fmt, ap);
  va_end(ap);

#if defined(_WIN32)
  MessageBox(NULL, msg, "Error", MB_OK);
#else
  fprintf(stderr, "%s\n", msg);
#endif

  exit(EXIT_ON_DIE);
}

static char *sdup(const char *str) {
  char *p;
  if ((p = (char *) malloc(strlen(str) + 1)) != NULL) {
    strcpy(p, str);
  }
  return p;
}

static void set_option(char **options, const char *name, const char *value) {
  int i;

  for (i = 0; i < MAX_WEB_OPTIONS - 3; i++) {
    if (options[i] == NULL) {
      options[i] = sdup(name);
      options[i + 1] = sdup(value);
      options[i + 2] = NULL;
	  g_logger.Log(ENG_LOG_DEBUG, "web option: %s = %s", name, value);
      break;
    }
  }

  if (i == MAX_WEB_OPTIONS - 3) {
    die("%s", "Too many options specified");
  }
}
std::string ip_to_string(long ip)
{
	try{
		char str[20];
		sprintf(str, "%hu.%hu.%hu.%hu", (ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
		return std::string(str);
	}catch(...){return std::string("");}
}

//Mongoose ver. 3.7
//static void * web_manager_callback( enum mg_event event, struct mg_connection *conn, const struct mg_request_info *request_info )
static void * web_manager_callback( enum mg_event event, struct mg_connection *conn )
{
	struct mg_request_info *request_info = mg_get_request_info(conn);//Mongoose ver. 3.7
    if( event == MG_NEW_REQUEST ) 
    {
		g_logger.Log(ENG_LOG_DEBUG, "web_manager_callback [%s] [from %s] - %s - %s", request_info->request_method, ip_to_string(request_info->remote_ip).c_str(), request_info->uri, request_info->query_string);
		if(g_logger.GetLevel() >= ENG_LOG_DEBUG_PARANOIC){
			for(int i=0; i<request_info->num_headers; i++){
				if((request_info->http_headers[i].name)&&(request_info->http_headers[i].value))
					g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "web_manager_callback header - %s = %s", request_info->http_headers[i].name, request_info->http_headers[i].value);
			}
		}

		///////////////////////////////////////////////////////////////////////////////////////////////////
		////AZIONI GENERICHE DA FARE IN QUALSIASI MODALITA'
		///////////////////////////////////////////////////////////////////////////////////////////////////
		if(!strncmp( request_info->uri, "/anywall/", 9 ))
		{
			g_manager.web_manage_licensed_requests(conn, request_info);
		}
		else if(!strncmp( request_info->uri, "/repeater/", 10 ))
		{
			g_manager.web_manage_licensed_requests(conn, request_info);
		}
		else if(!strncmp( request_info->uri, "/desktop_sender/", 16 ))
		{
			g_manager.web_manage_licensed_requests(conn, request_info);
		}
		else if(!strncmp( request_info->uri, "/notify/", 8 ))
		{
			g_manager.web_manage_licensed_requests(conn, request_info);
		}
		else if(!strncmp( request_info->uri, "/notifier_", 10 ))
		{
			g_manager.web_manage_authorized_requests(conn, request_info, NULL);
		}

		else if(!strncmp( request_info->uri, "/repeater_", 10 ))
		{
			g_manager.web_manage_authorized_requests(conn, request_info, NULL);
		}
		else if(!strcmp( request_info->uri, "/admin" ))
		{
			g_manager.web_manage_authorized_requests(conn, request_info, NULL);
		}
		else if(!strcmp( request_info->uri, "/logout" ))
		{
			g_manager.web_manage_authorized_requests(conn, request_info, NULL);
		}
		else if(!strcmp( request_info->uri, "/reboot" ))
		{
			g_manager.web_manage_reboot_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/restart" ))
		{
			g_manager.web_manage_restart_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/exit" ))
		{
			g_manager.web_manage_exit_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/check_update" ))
		{
			g_manager.web_manage_check_update_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/echo" ))
		{
			g_manager.web_manage_echo_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/commandinfo" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_commandinfo_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/unitinfo" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_unitinfo_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/info" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_info_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/setparam" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_setparam_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/start_browser" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_start_browser_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/restore_browser" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_restore_browser_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/start_vw" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_licensed_requests(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/start_desktop" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_start_desktop_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/start_quad" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_start_quad_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/svg_image" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_svg_image_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/preview" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_preview_page(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/get_image" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_get_image_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/get_shot.php" ))&&g_manager.IsEnabled())
		{
			return g_manager.web_manage_get_shot_php_request(conn, request_info);
		}
/*		else if((!strcmp( request_info->uri, "/browser_shot.php" ))&&g_manager.IsEnabled())
		{
			return g_manager.web_manage_browser_shot_php_request(conn, request_info);
		}*/
		else if((!strcmp( request_info->uri, "/start_fs" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_licensed_requests(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/config/xml" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_config_xml_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/config/get" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_config_get_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/config/put" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_config_put_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/config/save" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_config_save_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/config/load" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_config_load_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/config/delete" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_config_delete_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/config/list" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_config_list_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/safetyconf" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_safetyconf_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/safetyconnect" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_safetyconnect_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/alarm/start" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_alarm_start_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/alarm/stop" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_alarm_stop_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/alarm/clear" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_alarm_clear_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/videomanager_notify" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_authorized_requests(conn, request_info, NULL);
		}
		else if((!strcmp( request_info->uri, "/desktop_sender_main" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_authorized_requests(conn, request_info, NULL);
		}
		else if(!strcmp( request_info->uri, "/start_desktop_extender" )&&g_manager.IsEnabled())
		{
			g_manager.web_manage_start_deskextend_request(conn, request_info);
		}
#ifdef PBLICENSE_LIB
		else if((!strcmp( request_info->uri, "/license_create" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_license_create_request(conn, request_info, NULL);
		}
		else if((!strcmp( request_info->uri, "/license" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_authorized_requests(conn, request_info, NULL);
		}
		else if((!strcmp( request_info->uri, "/update_license" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_update_license_request(conn, request_info);
		}
		else if((!strcmp( request_info->uri, "/delete_license" ))&&g_manager.IsEnabled())
		{
			g_manager.web_manage_delete_license_request(conn, request_info);
		}
#endif //PBLICENSE_LIB

		///////////////////////////////////////////////////////////////////////////////////////////////////
		////AZIONI DA FARE IN MODALITA' QUAD
		///////////////////////////////////////////////////////////////////////////////////////////////////
		else if(g_manager.GetCurrentMode() == MODE_QUAD)
		{
			if(!strcmp( request_info->uri, "/configure" ))
			{
				g_manager.web_manage_configure_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/connect" ))
			{
				g_manager.web_manage_connect_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/disconnect" ))
			{
				g_manager.web_manage_disconnect_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/killdecoder" ))
			{
				g_manager.web_manage_killdecoder_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/zoom" ))
			{
				g_manager.web_manage_zoom_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/setlabel" ))
			{
				g_manager.web_manage_setlabel_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/setviewerloglevel" ))
			{
				g_manager.web_manage_setviewerloglevel_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/magnify" ))
			{
				g_manager.web_manage_magnify_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/start_playlist" ))
			{
				g_manager.web_manage_start_playlist_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/start_rolling" ))
			{
				g_manager.web_manage_start_rolling_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/viewerinfo" ))
			{
				g_manager.web_manage_viewerinfo_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/start_clock" ))
			{
				g_manager.web_manage_start_clock_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/viewer" ))
			{
				g_manager.web_manage_authorized_requests(conn, request_info, NULL);
			}
			else if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
			{
				g_manager.web_manage_authorized_requests(conn, request_info, NULL);
			}
			else
			{
				return 0; // Let mongoose do its default handling
			}
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////
		////AZIONI DA FARE IN MODALITA' BROWSER
		///////////////////////////////////////////////////////////////////////////////////////////////////
		else if(g_manager.GetCurrentMode() == MODE_BROWSER)
		{
			if(!strcmp( request_info->uri, "/browser/index" ))
			{
				g_manager.web_manage_browser_redirect_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/browser/zoom" ))
			{
				g_manager.web_manage_browser_zoom_redirect_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/stop_browser" ))
			{
				g_manager.web_manage_stop_browser_request(conn, request_info);
			}
			else if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
			{
//				g_manager.web_manage_browser_page(conn, request_info);
				g_manager.web_manage_authorized_requests(conn, request_info, NULL);
			}
			else
			{
				return 0; // Let mongoose do its default handling
			}
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////
		////AZIONI DA FARE IN MODALITA' VIDEOWALL
		///////////////////////////////////////////////////////////////////////////////////////////////////
		else if(g_manager.GetCurrentMode() == MODE_VIDEOWALL)
		{
			if(!strcmp( request_info->uri, "/stop_vw" ))
			{
				g_manager.web_manage_stop_vw_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/disconnect" ))
			{
				g_manager.web_manage_disconnect_vw_request(conn, request_info);
			}
			else if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
			{
//				g_manager.web_manage_videowall_page(conn, request_info);
				g_manager.web_manage_authorized_requests(conn, request_info, NULL);
			}
			else
			{
				return 0; // Let mongoose do its default handling
			}
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////
		////AZIONI DA FARE IN MODALITA' FREESTANDING
		///////////////////////////////////////////////////////////////////////////////////////////////////
		else if(g_manager.GetCurrentMode() == MODE_FREESTANDING)
		{
			if(!strcmp( request_info->uri, "/stop_fs" ))
			{
				g_manager.web_manage_stop_fs_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/reset_fs" ))
			{
				g_manager.web_manage_reset_fs_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/new_viewer_fs" ))
			{
//				g_manager.web_manage_new_viewer_fs_page(conn, request_info);
				g_manager.web_manage_authorized_requests(conn, request_info, NULL);
			}
			else if(!strcmp( request_info->uri, "/viewer_fs" ))
			{
//				g_manager.web_manage_viewer_fs_page(conn, request_info);
				g_manager.web_manage_authorized_requests(conn, request_info, NULL);
			}
			else if(!strcmp( request_info->uri, "/connect_fs" ))
			{
				g_manager.web_manage_connect_fs_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/modify_fs" ))
			{
				g_manager.web_manage_modify_fs_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/move_fs" ))
			{
				g_manager.web_manage_move_fs_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/disconnect_fs" ))
			{
				g_manager.web_manage_disconnect_fs_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/setlabel" ))
			{
				g_manager.web_manage_setlabel_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/setviewerloglevel" ))
			{
				g_manager.web_manage_setviewerloglevel_request(conn, request_info);
			}
			else if(!strcmp( request_info->uri, "/preview" ))
			{
				g_manager.web_manage_preview_fs_page(conn, request_info);
			}
			else if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
			{
//				g_manager.web_manage_fs_page(conn, request_info);
				g_manager.web_manage_authorized_requests(conn, request_info, NULL);
			}
			else
			{
				return 0; // Let mongoose do its default handling
			}
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////
		////AZIONI DA FARE IN MODALITA' DESKTOP
		///////////////////////////////////////////////////////////////////////////////////////////////////
		else if(g_manager.GetCurrentMode() == MODE_DESKTOP)
		{
			if(!strcmp( request_info->uri, "/stop_desktop" )&&g_manager.IsEnabled())
			{
				g_manager.web_manage_stop_desktop_request(conn, request_info);
			}
			else if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
			{
				g_manager.web_manage_authorized_requests(conn, request_info, NULL);
			}
			else
			{
				return 0; // Let mongoose do its default handling
			}
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////
		////AZIONI DA FARE IN MODALITA' DESKTOP EXTENDER
		///////////////////////////////////////////////////////////////////////////////////////////////////
		else if(g_manager.GetCurrentMode() == MODE_DESKEXTEND)
		{
			if(!strcmp( request_info->uri, "/stop_desktop_extender" )&&g_manager.IsEnabled())
			{
				g_manager.web_manage_stop_deskextend_request(conn, request_info);
			}
			else if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
			{
				g_manager.web_manage_authorized_requests(conn, request_info, NULL);
			}
			else
			{
				return 0; // Let mongoose do its default handling
			}
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////
		///////////////////////////////////////////////////////////////////////////////////////////////////
		///////////////////////////////////////////////////////////////////////////////////////////////////
		////AZIONI DA FARE IN MODALITA' ALARM
		///////////////////////////////////////////////////////////////////////////////////////////////////
		else if(g_manager.GetCurrentMode() == MODE_ALARM)
		{

			if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
			{
				g_manager.web_manage_authorized_requests(conn, request_info, NULL);
			}
			else
			{
				return 0; // Let mongoose do its default handling
			}
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////
		///////////////////////////////////////////////////////////////////////////////////////////////////
		else
		{
			return 0; // Let mongoose do its default handling
		}
		return "ok"; // We're done, tell mongoose
	}
	if( event == MG_INIT_SSL ) 
    {
//		SSL_CTX *ssl_context = request_info->ev_data;
		g_logger.Log(ENG_LOG_DEBUG, "web_manager_callback: event MG_INIT_SSL from %s",  ip_to_string(request_info->remote_ip).c_str());
		return 0; // Let mongoose do its default handling
	}
	else
	{
		g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "web_manager_callback: event not handled [%d] [from %s]", event, ip_to_string(request_info->remote_ip).c_str());
	}
 
    return 0; // Let mongoose do its default handling


}



CQuadManager::CQuadManager() :
	m_web_ctx(NULL),
	m_bNeedStop(false), m_pViewerArray(NULL),
	m_timeStart(0),
	m_bInitialized(false),
	m_bQuadDisabled(false)
{
	

	CURL_start();

	
	m_nRow = 1;
	m_nCol = 1;	

	
    SetCurrentMode(MODE_QUAD);
    SetPreviousMode(MODE_UNKNOWN);
	
	m_nScreenWidth = 800;
	m_nScreenHeight = 600;
	m_nScreenColordept = 32;
	m_nScreenRefreshrate = 60;

	
	m_nIdMatrix[0][0] = 0;
	m_nIdMatrix[1][0] = 1;
	m_nIdMatrix[2][0] = 4;
	m_nIdMatrix[3][0] = 9;

	m_nIdMatrix[0][1] = 2;
	m_nIdMatrix[1][1] = 3;
	m_nIdMatrix[2][1] = 5;
	m_nIdMatrix[3][1] = 10;

	m_nIdMatrix[0][2] = 6;
	m_nIdMatrix[1][2] = 7;
	m_nIdMatrix[2][2] = 8;
	m_nIdMatrix[3][2] = 11;

	m_nIdMatrix[0][3] = 12;
	m_nIdMatrix[1][3] = 13;
	m_nIdMatrix[2][3] = 14;
	m_nIdMatrix[3][3] = 15;

	

	
	

	m_nPosX_array[0] = 0;
	m_nPosX_array[1] = 1;
	m_nPosX_array[2] = 0;
	m_nPosX_array[3] = 1;
	m_nPosX_array[4] = 2;
	m_nPosX_array[5] = 2;
	m_nPosX_array[6] = 0;
	m_nPosX_array[7] = 1;
	m_nPosX_array[8] = 2;
	m_nPosX_array[9] = 3;
	m_nPosX_array[10] = 3;
	m_nPosX_array[11] = 3;
	m_nPosX_array[12] = 0;
	m_nPosX_array[13] = 1;
	m_nPosX_array[14] = 2;
	m_nPosX_array[15] = 3;


	
	

	m_nPosY_array[0] = 0;
	m_nPosY_array[1] = 0;
	m_nPosY_array[2] = 1;
	m_nPosY_array[3] = 1;
	m_nPosY_array[4] = 0;
	m_nPosY_array[5] = 1;
	m_nPosY_array[6] = 2;
	m_nPosY_array[7] = 2;
	m_nPosY_array[8] = 2;
	m_nPosY_array[9] = 0;
	m_nPosY_array[10] = 1;
	m_nPosY_array[11] = 2;
	m_nPosY_array[12] = 3;
	m_nPosY_array[13] = 3;
	m_nPosY_array[14] = 3;
	m_nPosY_array[15] = 3;

	(void) pthread_mutex_init(&m_mutex, NULL);
}


CQuadManager::~CQuadManager()
{
	g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager destructor");
	Destroy();
	StopBackground();
	m_PidCtrlManager.Stop();
	StopActionScheduler();
	CURL_stop();
	pthread_mutex_destroy(&m_mutex);
}



bool CQuadManager::InitManager(char* error)
{
	m_timeStart = time(NULL);
	struct stat filestatus;
	
	m_timeLastSnapshot = 0;	
	
	std::string sTemp = g_config.m_sHomeDir.substr(0, g_config.m_sHomeDir.size() - 1); 
	if ( stat(sTemp.c_str(), &filestatus) != 0) {
		message_printf(error, "Impossibile trovare la directory %s", g_config.m_sHomeDir.c_str());
		return false;
	}

	
//	prepare_dirs(g_config.m_sHomeDir.c_str());

	std::string inst = "";
	if(g_config.m_nInstance > 0)
		inst = string("_") + CStringUtil::to_string(g_config.m_nInstance);
	m_sFileStatus = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("quad_manager") + inst + string(".status");
/*	
	if ( !g_logger.SetFile(g_config.m_sLogFile.c_str()) ) {

	}
	g_logger.SetAppName(APPLICATION_NAME);
	g_logger.SetLevel(g_config.m_nLogLevel);
	g_logger.SetMaxNumFiles(10);
	g_logger.SetMaxFileSize(5 * 1024 * 1024);
	Log(ENG_LOG_WARNING, "************** avvio Display Node ver. %s **************", m_sAgentVersion.c_str());
*/	
	if (!g_config.m_sArchiveConfig.empty()){
		if(LoadConfigFromArchive(g_config.m_sArchiveConfig))
			g_logger.Log(ENG_LOG_INFO, "Lettura configurazione <%s> effettuata", g_config.m_sArchiveConfig.c_str());
		else
			g_logger.Log(ENG_LOG_WARNING, "Lettura configurazione <%s> FALLITA", g_config.m_sArchiveConfig.c_str());
		g_config.m_sArchiveConfig = ""; 
		g_config.SetConfigString(CFG_ARCHIVE_CONFIG, "", true);
	}	

#ifdef PBLICENSE_LIB
//	g_config.LoadLicenseFile();
	g_config.RemoveLicenseFile();
	bool ok = LICENSE_LOAD_VER2( APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), g_config.m_sLicense.c_str());
	if(!ok)
		ok = LICENSE_LOAD(APPLICATION_CODE, g_config.m_sLicense.c_str());
	int ver=0;
	LICENSE_GET_VERSION(&ver);
	g_config.m_iLicenseVersion = ver;
	g_logger.Log(ENG_LOG_INFO, "license [%s] %sloaded - version: %d", g_config.m_sLicense.c_str(), ok?"":"NOT ", ver);
	if(ok){
		g_logger.Log(ENG_LOG_TRACE, "codice attivazione letto correttamente");
		if(ver==1){
			char license[256];
			memset(license, 0x00, sizeof(license));
			ok = LICENSE_UPGRADE_VER2(g_config.m_sLicensePrivateData.c_str(), license);
			if(!ok){
				g_logger.Log(ENG_LOG_ERR, "upgrade codice attivazione da ver 1 a ver 2 FALLITO");
				//rileggo la licenza nella dll
				LICENSE_LOAD(APPLICATION_CODE, g_config.m_sLicense.c_str());
			}else{
				if(g_config.SetConfigString(CFG_LICENSE, license, true)){
					g_logger.Log(ENG_LOG_INFO, "upgrade codice attivazione da ver 1 a ver 2 ESEGUITO: %s", license);
					g_config.m_sLicense = std::string(license);
					ok = LICENSE_LOAD_VER2( APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), g_config.m_sLicense.c_str());
					g_logger.Log(ENG_LOG_INFO, "license [%s] upgraded - version: 2", g_config.m_sLicense.c_str());
				}else{
					g_logger.Log(ENG_LOG_ERR, "upgrade codice attivazione da ver 1 a ver 2 FALLITO");
					//rileggo la licenza nella dll
					LICENSE_LOAD(APPLICATION_CODE, g_config.m_sLicense.c_str());
				}
			}

		}
		g_config.m_bLicenseValid=true;
		VerifyLicense();
		g_logger.Log(ENG_LOG_TRACE, "%s", g_config.m_sLicenseStatusMsg.c_str());
	}
	else
	{
		g_logger.Log(ENG_LOG_TRACE, "Lettura codice attivazione FALLITO: non valido");
		g_config.m_bLicenseValid=false;
		g_config.m_bLicenseVerified=false;
		g_config.m_iLicenseStatus=LICENSE_STATUS_VOID;
		g_config.m_sLicenseStatusMsg = std::string("Codice attivazione non valido.");
	}
	char product_key[256];
	memset(product_key, 0x00, sizeof(product_key));
	LICENSE_GET_PRODUCT_KEY_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), product_key);
	g_config.m_sProductKey = product_key;
//	g_logger.Log(ENG_LOG_DEBUG, "priv: %s - product_key: %s", g_config.m_sLicensePrivateData.c_str(), g_config.m_sProductKey.c_str());
#endif //PBLICENSE_LIB

	m_nScreenWidth = g_config.m_nQuadWidth;
	m_nScreenHeight = g_config.m_nQuadHeight;
	m_nScreenColordept = g_config.m_nQuadColordept;
	m_nScreenRefreshrate = g_config.m_nQuadRefreshrate;

	FindMonitorInfo();
	if (m_nScreenHeight < 0 || m_nScreenWidth < 0) {
//		FindPrimaryDesktopInfo();
		g_config.m_nQuadWidth = g_config.m_monitor_info.logicalWidth;
		g_config.m_nQuadHeight = g_config.m_monitor_info.logicalHeight;
		m_nScreenWidth = g_config.m_nQuadWidth;
		m_nScreenHeight = g_config.m_nQuadHeight;
		g_config.m_nOffsetX = g_config.m_monitor_info.positionLeft;
		g_config.m_nOffsetY = g_config.m_monitor_info.positionTop;
		if (m_nScreenHeight < 0 || m_nScreenWidth < 0) {
			g_logger.Log(ENG_LOG_WARNING, "Dimensioni schermo non accettabili %d x %d",m_nScreenWidth ,m_nScreenHeight);
			message_printf(error, "Dimensioni schermo non accettabili %d x %d",m_nScreenWidth ,m_nScreenHeight);
			return false;
		}
	}
	g_logger.Log(ENG_LOG_INFO, "Quad avviato nell'area (%d, %d)-->(%d x %d)", g_config.m_nOffsetX, g_config.m_nOffsetY, m_nScreenWidth ,m_nScreenHeight);
	g_logger.Log(ENG_LOG_INFO, "Monitor %d info: %s [LOGICAL (%d, %d)-->(%d x %d)] [PHYSICAL %d x %d, %d bit, %d Hz, zoom %d%%, %s]", g_config.m_monitor_info.id, g_config.m_monitor_info.deviceName.c_str(), g_config.m_monitor_info.positionLeft, g_config.m_monitor_info.positionTop, g_config.m_monitor_info.logicalWidth, g_config.m_monitor_info.logicalHeight, g_config.m_monitor_info.physicalWidth, g_config.m_monitor_info.physicalHeight, g_config.m_monitor_info.bitPerPixel, g_config.m_monitor_info.screenFrequency, g_config.m_monitor_info.zoomScaling, g_config.m_monitor_info.aspect.c_str());

	g_config.m_nSnapshotWidth = g_config.m_nQuadWidth;
	g_config.m_nSnapshotHeight = g_config.m_nQuadHeight;
	if((g_config.m_nQuadHeight > 0)&&(g_config.m_nQuadWidth > 700)){
		if((g_config.m_nQuadWidth / (g_config.m_nQuadHeight * 1.0)) < 0.66){ //9:16  monitor verticale
			g_config.m_nSnapshotWidth = 360;
			g_config.m_nSnapshotHeight = 640;
		}else if((g_config.m_nQuadWidth / (g_config.m_nQuadHeight * 1.0)) < 1){ //3:4  monitor verticale
			g_config.m_nSnapshotWidth = 288;
			g_config.m_nSnapshotHeight = 352;
		}else if((g_config.m_nQuadWidth / (g_config.m_nQuadHeight * 1.0)) > 1.5){ //16:9
			g_config.m_nSnapshotWidth = 640;
			g_config.m_nSnapshotHeight = 360;
		}else{ // 4:3
			g_config.m_nSnapshotWidth = 352;
			g_config.m_nSnapshotHeight = 288;
		}
	}
	
	if (g_config.m_iHwAcceleration == 1) 
		g_logger.Log(ENG_LOG_INFO, "Quad avviato con accelerazione hardware");
	else if (g_config.m_iHwAcceleration == 2) 
		g_logger.Log(ENG_LOG_INFO, "Quad avviato con accelerazione hardware bilanciata");
	else
		g_logger.Log(ENG_LOG_INFO, "Quad avviato senza accelerazione hardware");

	if (g_config.m_nMaxMalfunctions <=0){
		g_logger.Log(ENG_LOG_WARNING, "maxMalfunctions non accettabile %d. Forzo al valore a 6", g_config.m_nMaxMalfunctions);
		g_config.m_nMaxMalfunctions = 6; 
	}

	//poi si ammazzano i ShowWindowTaskBar.exe
	KillApplication(std::string(EXE_SHOWWINDOWTASKBAR));

	if(!g_config.m_sVodConfigFile.empty())
		m_VodManager.LoadVodServiceConfiguration(g_config.m_sVodConfigFile);
	if(m_VodManager.isActive())
		g_logger.Log(ENG_LOG_INFO, "Quad avviato con VOD service manager");

	if(g_config.m_bChangeResolution){
		//poi, nel caso, bisogna lanciare changeres.exe
		CambiaRisoluzione(true);
	}



	bool ret = LoadStatus();
#ifdef PBLICENSE_LIB
		//se la licenza non e' buona ma fosse necessaria, si avvia in QUAD mode
		if((ret==true)&&(g_config.m_bLicenseVerified == false)){
			if((m_nCurrentMode == MODE_VIDEOWALL)||(m_nCurrentMode == MODE_FREESTANDING)){
				g_logger.Log(ENG_LOG_WARNING, "Modalita' %d non supportata: avvio il Display Node", m_nCurrentMode);
				SetCurrentMode(MODE_QUAD);
				LoadStatus(MODE_QUAD);
				ret = false;
			}
		}
#endif //PBLICENSE_LIB
	//si verifica la scadenza
	if(CMDLINE_VERIFY() == false){
		SetCurrentMode(MODE_DESKTOP);
		m_bQuadDisabled = true;
	}

	if (ret == false){		
		if (!SaveStatus()){						
			g_logger.Log(ENG_LOG_ERR, "Non e' stato possibile salvare il file di stato %s", m_sFileStatus.c_str());
		}
	}
	if ( !g_config.m_sQuadAddress.empty() )
		g_logger.Log(ENG_LOG_INFO, "Avvio server web su %s:%d", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);


	//////TEMPORANEO//////////
	////serve per inserire la sezione GENERAL nel file di configurazione (stile file INI)
//	g_config.SaveConfig();
	////da eliminare nelle versioni successive

	if (!Init()){
		Log(ENG_LOG_WARNING, "Impossibile avviare il thread per gestire i messaggi al manager");
	}


	m_web_ctx = web_InitContext();
	if(m_web_ctx)
	{
		if ( g_config.m_sQuadAddress.empty() )
		{
			std::string listen_address = FindWebAddress();
			g_logger.Log(ENG_LOG_DEBUG, "Indirizzo principale di ascolto del web server = %s", listen_address.c_str());
			g_config.SetWebAddress( listen_address );
		}
		g_config.m_sQuadHostname = FindHostname();

		if((g_config.m_bViewerLocalhost)||(g_config.m_sQuadAddress.empty()))
			m_sViewerAddress = std::string ( "127.0.0.1" );
		else
			m_sViewerAddress = g_config.m_sQuadAddress;

		Log(ENG_LOG_INFO, "Server web avviato in http%s su %s(%s) porta %d", (g_config.m_bWebSSL?"s":""), g_config.m_sQuadAddress.c_str(), g_config.m_sQuadHostname.c_str(), g_config.m_nWebPort);
		if(g_config.m_bWebSSL){
			if(g_config.m_nWebPort==443)
				g_config.m_sWebBase= CStringUtil::string_format("https://%s", g_config.m_sQuadAddress.c_str());
			else
				g_config.m_sWebBase= CStringUtil::string_format("https://%s:%d", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);
		}else{
			if(g_config.m_nWebPort==80)
				g_config.m_sWebBase= CStringUtil::string_format("http://%s", g_config.m_sQuadAddress.c_str());
			else
				g_config.m_sWebBase= CStringUtil::string_format("http://%s:%d", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);
		}
	}else{
		Log(ENG_LOG_ERR, "Avvio server web FALLITO");
		message_printf(error, "Avvio server web FALLITO");
		return false;
	}


	char sCmdlineQuery[1024];
	sprintf(sCmdlineQuery, "%s_%d", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);

	//prima si ammazzano gli mviewer2
	KillApplicationByQuery(std::string("mviewer.exe"), std::string(sCmdlineQuery));

	//poi si ammazzano gli xviewer
	KillApplicationByQuery(std::string("xviewer.exe"), std::string(sCmdlineQuery));

	//poi si ammazzano gli ffviewer
	KillApplicationByQuery(std::string("ffviewer2.exe"), std::string(sCmdlineQuery));

	//poi si ammazzano gli iebrowser
	KillApplicationByQuery(std::string(EXE_IEBROWSER), std::string(sCmdlineQuery));

	//poi si ammazzano gli fffmpeg.exe
	KillApplicationByQuery(std::string(EXE_FFMPEG), std::string(sCmdlineQuery));

	//poi si ammazzano i background
	KillApplicationByQuery(std::string(EXE_BACKGROUND), std::string(sCmdlineQuery));

	//poi si ammazzano lo scheduler
	KillApplicationByQuery(std::string(EXE_SCHEDULER), std::string(sCmdlineQuery));


	char sParams[1024];
	sprintf(sParams, " -processgroup quad -parentprocess %s_%d -w %d -h %d -x %d -y %d ", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort, g_config.m_nQuadWidth, g_config.m_nQuadHeight, g_config.m_nOffsetX, g_config.m_nOffsetY);
	//si lancia il background
	std::string sBackgroundEXE = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_BACKGROUND) + string(sParams);
	m_PidBackground.Init(sBackgroundEXE.c_str());
	

	if(g_config.m_bCtrlManagerEnabled)
		StartCtrlManager();
	if(g_config.m_bDesktopRecorderEnabled)
		StartDesktopRecorder();
	if(g_config.m_bActionSchedulerEnabled)
		StartActionScheduler();

	ret = true;
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
	switch(m_nCurrentMode)
	{
		case MODE_BROWSER:
			//si ammazzano i possibili figli del browser
			KillBrowsers();
			//si toglie la barra di windows
			HideTaskbar();
			if (!(AllocaBrowserViewer())){
				Log(ENG_LOG_ERR, "Impossibile avviare il browser");
				message_printf(error, "Impossibile avviare il browser");
				ret = false;
			}	
			if (!(m_pViewerArray[0]->StartBrowser())){
				Log(ENG_LOG_ERR, "errore nell'avvio del browser");
				message_printf(error, "errore durante l'avvio del browser");
				ret = false;
			}
			break;
		case MODE_VIDEOWALL:
			//si toglie la barra di windows
			HideTaskbar();
			StartBackground();
			if (!(AllocaVideowallViewer())){
				Log(ENG_LOG_ERR, "Impossibile avviare il viewer videowall");
				message_printf(error, "Impossibile avviare il viewer videowall");
				ret = false;
			}	
			if (!(m_pViewerArray[0]->StartVideowall())){
				Log(ENG_LOG_WARNING, "errore nell'avvio del videowall");
				message_printf(error, "errore durante l'avvio del videowall");
				ret = false;
			}
			break;
		case MODE_FREESTANDING:
			//si toglie la barra di windows
			HideTaskbar();
			StartBackground();
			if (!(AllocaFreestandingViewers())){
				Log(ENG_LOG_ERR, "Impossibile avviare i viewer freestanding");
				message_printf(error, "Impossibile avviare i viewer freestanding");
				ret = false;
			}	
			break;
		case MODE_DESKTOP:
			if (!(AllocaDesktopMode())){
				Log(ENG_LOG_ERR, "Impossibile avviare il client desktop");
				message_printf(error, "Impossibile avviare il client desktop");
				ret = false;
			}	
			break;
		case MODE_ALARM:
			//si toglie la barra di windows
			HideTaskbar();
			StartBackground();
			if (!(AllocaAlarmViewers())){
				Log(ENG_LOG_ERR, "Impossibile avviare i viewer allarme");
				message_printf(error, "Impossibile avviare i viewer allarme");
				ret = false;
			}	
			break;
		case MODE_DESKEXTEND:
			//si toglie la barra di windows
			HideTaskbar();
			if (!(AllocaDesktopExtender())){
				Log(ENG_LOG_ERR, "Impossibile avviare il DesktopExtender");
				message_printf(error, "Impossibile avviare il DesktopExtender");
				ret = false;
			}	
			if (!(m_pViewerArray[0]->StartDesktopExtender())){
				Log(ENG_LOG_ERR, "errore nell'avvio del DesktopExtender");
				message_printf(error, "errore durante l'avvio del DesktopExtender");
				ret = false;
			}
			break;
		case MODE_UNKNOWN:
			//non fa nulla
//			StartBackground();
			break;
		case MODE_QUAD:
		default:
			//si toglie la barra di windows
			HideTaskbar();
			StartBackground();
			if (!(AllocaStreamViewers(m_nRow * m_nCol))){
				Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
				message_printf(error, "Impossibile avviare %d viewers", m_nNumViewers);
				ret = false;
			}
			break;
	}

	if (!(AllocaRepeaters())){
		Log(ENG_LOG_ERR, "Impossibile avviare i repeaters");
		message_printf(error, "Impossibile avviare i repeaters");
		ret = false;
	}	
	if (!(AllocaUnitinfoNotifiers())){
		Log(ENG_LOG_ERR, "Impossibile avviare gli untinfo notifiers");
		message_printf(error, "Impossibile avviare gli untinfo notifiers");
		ret = false;
	}	

	if (!(AllocaDesktopSender())){
		Log(ENG_LOG_ERR, "Impossibile avviare il desktop sender");
		message_printf(error, "Impossibile avviare il desktop sender");
		ret = false;
	}	

	if (!(StartGetUnitinfoThread())){
		Log(ENG_LOG_ERR, "Impossibile avviare il thread GetUnitinfo");
		message_printf(error, "Impossibile avviare il thread GetUnitinfo");
		ret = false;
	}	

	if (!(StartDailyOperationsThread())){
		Log(ENG_LOG_ERR, "Impossibile avviare il thread DailyOperations");
		message_printf(error, "Impossibile avviare il thread DailyOperations");
		ret = false;
	}	

	if (!(StartGetSnapshotThread())){
		Log(ENG_LOG_ERR, "Impossibile avviare il thread GetSnapshot");
		message_printf(error, "Impossibile avviare il thread GetSnapshot");
		ret = false;
	}	

	if (!(StartCheckStatusThread())){
		Log(ENG_LOG_ERR, "Impossibile avviare il thread CheckStatus");
		message_printf(error, "Impossibile avviare il thread CheckStatus");
		ret = false;
	}	

	m_bInitialized = true;
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);

	return ret;
}

void CQuadManager::ParseMsg(unsigned int type, void* param1, int param2)
{
	switch (type) 
	{
		case MSG_TYPE_CALL_URL: {
			Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager: Ricevuto un messaggio di tipo MSG_TYPE_CALL_URL");
			if (param1 == NULL) {
				Log(ENG_LOG_WARNING, "Ricevuto un messaggio di tipo CALL_URL senza parametro");
				break;
			}
			struct http_call_info * pInfo = (http_call_info*)param1;
			Log(ENG_LOG_WARNING, "CQuadManager: calling [%s]..", pInfo->url.c_str());
			if(pInfo->postdata.empty())
				std::string ret = OpenUrlGet(pInfo->url, &g_logger, pInfo->connectTimeout, pInfo->readTimeout);
			else
				std::string ret = OpenUrlPost(pInfo->url, pInfo->postdata, &g_logger, pInfo->connectTimeout, pInfo->readTimeout);
			SAFE_DELETE(pInfo);
			break;
		}
		case MSG_TYPE_CHECKVIEWER_HEARTBEAT: {
			Log(ENG_LOG_DEBUG_PARANOIC + 2, "CQuadManager: Ricevuto un messaggio di tipo MSG_TYPE_CHECKVIEWER_HEARTBEAT");
			if ((param1 == NULL)||(param2 < 0)) {
				Log(ENG_LOG_WARNING, "Ricevuto un messaggio di tipo CHECKVIEWER_HEARTBEAT senza parametri");
				break;
			}
			struct http_call_info * pInfo = (http_call_info*)param1;
			int viewer_id = param2;
			Log(ENG_LOG_WARNING, "CQuadManager: calling [%s]..", pInfo->url.c_str());
			std::string result = "";
			if(pInfo->postdata.empty())
				result = OpenUrlGet(pInfo->url, &g_logger, pInfo->connectTimeout, pInfo->readTimeout);
			else
				result = OpenUrlPost(pInfo->url, pInfo->postdata, &g_logger, pInfo->connectTimeout, pInfo->readTimeout);
			SAFE_DELETE(pInfo);

			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
			CViewerManager *pViewer = GetViewerById(viewer_id);

			if (pViewer == NULL){
				Log(ENG_LOG_WARNING, "Impossibile notificare l'heartbeat: viewer %d inesistente", viewer_id);
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
/*
			if (pViewer->IsFree()){
				Log(ENG_LOG_WARNING, "Impossibile notificare l'heartbeat: viewer %d gia' libero", viewer_id);
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
*/
			std::string  status = CStringUtil::getElementTextFromXml(result, std::string("status"));

			pViewer->CheckHeartbeat(status);
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			break;			
		}
		case MSG_TYPE_STOPVIEWER: {
			Log(ENG_LOG_DEBUG_PARANOIC + 2, "CQuadManager: Ricevuto un messaggio di tipo MSG_TYPE_STOPVIEWER");
			if (param2 < 0) {
				Log(ENG_LOG_WARNING, "Ricevuto un messaggio di tipo STOPVIEWER senza parametro");
				break;
			}
			break;
		}
		default:
			Log(ENG_LOG_ERR, "CQuadManager: Ricevuto un messaggio di tipo sconosciuto [%d]", type);
			break;
	}
}



void CQuadManager::PurgeMsg(unsigned int type, void* param1, int param2)
{
	switch (type) {
		case MSG_TYPE_CHECKVIEWER_HEARTBEAT: 
		case MSG_TYPE_CALL_URL:{
			struct http_call_info * pInfo = (http_call_info*)param1;
			SAFE_DELETE(pInfo);
//			std::string* pUrl = (std::string*)param1;
//			SAFE_DELETE(pUrl);
			break;
		}
		case MSG_TYPE_STOPVIEWER: {
			
			break;
		}
		default:
			break;

	}
}



bool CQuadManager::LoadConfigFromArchive(std::string configname)
{

	std::string src = g_config.m_sHomeDir + string(ARCHIVE_SUBDIR) + string(STATUS_SUBDIR) + configname;
	std::replace(src.begin(), src.end(), '/', '\\');


	char sSrcDir[MAX_PATH];
	sprintf(sSrcDir, "%s\\*.*\0\0", src.c_str());

	std::string statusdir = std::string(STATUS_SUBDIR);
	statusdir.erase(statusdir.find_last_not_of("/")+1);
	std::string dest = g_config.m_sHomeDir + statusdir;
	std::replace(dest.begin(), dest.end(), '/', '\\');
	char sDestDir[MAX_PATH];
	sprintf(sDestDir, "%s\0\0", dest.c_str());

	Log(ENG_LOG_INFO, "SHFileOperation: FO_COPY from [%s] to [%s]", sSrcDir, sDestDir);


	SHFILEOPSTRUCT s;
	ZeroMemory(&s, sizeof(SHFILEOPSTRUCT));
	s.wFunc = FO_COPY;
	s.pFrom = sSrcDir;
	s.pTo = sDestDir;
	s.fFlags = FOF_NO_UI | FOF_FILESONLY;
	int retop = SHFileOperation( &s );

	bool ret = (retop == 0);
	if(!ret){
		Log(ENG_LOG_ERR, "SHFileOperation failed (0x00%x) (aborted %d)", retop, s.fAnyOperationsAborted);

		//si riprova con una chiamata di sistema
		char sCmd[1024];
		sprintf(sCmd, "COPY /Y \"%s\\*.*\" \"%s\" >nul 2>&1", src.c_str(), dest.c_str());
/*
		std::string sCmd = std::string("COPY /Y \"") + src;	
		sCmd += std::string("\" \"");
		sCmd += dest;
		sCmd += std::string("\" >nul 2>&1");   
*/
		g_logger.Log(ENG_LOG_INFO, "Eseguo %s", sCmd);
		int retcode = system(sCmd);
		Log(ENG_LOG_INFO, "Eseguito comando <%s>. Ricevuta risposta %d", sCmd, retcode);


	}

/*
	sprintf(sSrcDir, "%s\0\0", src.c_str());
	ZeroMemory(&s, sizeof(SHFILEOPSTRUCT));
	s.wFunc = FO_DELETE;
	s.pFrom = sSrcDir;
	s.fFlags = FOF_SILENT | FOF_NOCONFIRMMKDIR | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_NO_UI;
	SHFileOperation( &s );
*/
	return ret;
}

void CQuadManager::ShowTaskbar()
{
	if(g_config.m_bHideTaskBar){
		std::string sShowWindowTaskBarEXE = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_SHOWWINDOWTASKBAR);	
		sShowWindowTaskBarEXE += std::string(" -show");   
		sShowWindowTaskBarEXE += std::string(" >nul 2>&1");   
		g_logger.Log(ENG_LOG_INFO, "Eseguo %s", sShowWindowTaskBarEXE.c_str());
		int retcode = system(sShowWindowTaskBarEXE.c_str());
		if (retcode != 0)
			Log(ENG_LOG_WARNING, "Eseguito comando <%s>. Ricevuta risposta %d", sShowWindowTaskBarEXE.c_str(), retcode);
	}
}
void CQuadManager::HideTaskbar()
{
	if(g_config.m_bHideTaskBar){
		//si nasconde la barra di windows
		std::string sShowWindowTaskBarEXE = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_SHOWWINDOWTASKBAR);	
		sShowWindowTaskBarEXE += std::string(" -hide");   
		sShowWindowTaskBarEXE += std::string(" >nul 2>&1");   
		g_logger.Log(ENG_LOG_INFO, "Eseguo %s", sShowWindowTaskBarEXE.c_str());
		int retcode = system(sShowWindowTaskBarEXE.c_str());
		if (retcode != 0)
			Log(ENG_LOG_WARNING, "Eseguito comando <%s>. Ricevuta risposta %d", sShowWindowTaskBarEXE.c_str(), retcode);
	}
}

void CQuadManager::StartBackground()
{
	if(g_config.m_bShowBackground){
		if (!m_PidBackground.Start())
			g_logger.Log(ENG_LOG_WARNING, "Eseguibile %s non trovato", EXE_BACKGROUND);
	}
}
void CQuadManager::StopBackground()
{
	if (!m_PidBackground.Stop())
		g_logger.Log(ENG_LOG_WARNING, "Eseguibile %s non fermato", EXE_BACKGROUND);
}
void CQuadManager::StopActionScheduler()
{
	m_PidScheduler.Stop();
}
void CQuadManager::StartActionScheduler()
{
	//si lancia lo scheduler
	std::string sSchedulerEXE = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_SCHEDULER);

	char sParamCfg[1024];
	char sParamLog[1024];
	char sParamTempDir[1024];
	char sParamCtrlUrl[1024];



	sprintf(sParamCfg, " -s %s%s%s", g_config.m_sHomeDir.c_str(), CONF_SUBDIR, "scheduler.conf");
	sprintf(sParamLog, " -l %s%s%s%d.log -z %d", g_config.m_sHomeDir.c_str(), LOG_SUBDIR, "scheduler", g_config.m_nInstance, g_config.m_nLogLevel);
	sprintf(sParamTempDir, " -t %s%s", g_config.m_sHomeDir.c_str(), TEMP_SUBDIR);
	sprintf(sParamCtrlUrl, " -processgroup quad -parentprocess %s_%d", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);



	std::string sCommandLine, sParams;
	sCommandLine = sSchedulerEXE;
	sParams= string(sParamCfg);
	sParams+= string(sParamLog);	  
	sParams+= string(sParamTempDir);	  
	sParams+= string(sParamCtrlUrl);	  	

	sCommandLine = sCommandLine + string(" ") + sParams;
	g_logger.Log(ENG_LOG_DEBUG, "command line scheduler: %s", sCommandLine.c_str());
	m_PidScheduler.Init(sCommandLine.c_str());
	if (!m_PidScheduler.Start())
		g_logger.Log(ENG_LOG_WARNING, "Eseguibile %s non trovato", sCommandLine.c_str());
}


void CQuadManager::StartCtrlManager()
{
	//si lancia il control manager
	std::string sCtrlManagerEXE = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_CTRL_MANAGER);

	char sParamLog[1024];
	char sParamWebsrv[1024];
	char sParamTempDir[1024];
	char sParamPid[1024];
	char sParamCtrlUrl[1024];


	sprintf(sParamLog, "-l %s%s%d.log -z %d", g_config.m_sHomeDir.c_str(), LOG_SUBDIR, g_config.m_nCtrlManagerPort, g_config.m_nLogLevel);
	sprintf(sParamWebsrv, " -c %s -d %d", g_config.m_sQuadAddress.c_str(), g_config.m_nCtrlManagerPort); 
	sprintf(sParamTempDir, " -t %s%s", g_config.m_sHomeDir.c_str(), STATUS_SUBDIR);
	sprintf(sParamPid, " -p %d", GetCurrentProcessId());
//	sprintf(sParamCtrlUrl, " -u http://%s:%d/info", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);
	sprintf(sParamCtrlUrl, " -u %s/info", g_config.m_sWebBase.c_str());


	std::string sCommandLine, sParams;
	sCommandLine = sCtrlManagerEXE;
	sParams = sParamLog;
	sParams+= string(sParamWebsrv);	  
	sParams+= string(sParamTempDir);	  
	sParams+= string(sParamPid);
	sParams+= string(sParamCtrlUrl);	  	

	sCommandLine = sCommandLine + string(" ") + sParams;
	g_logger.Log(ENG_LOG_DEBUG, "command line control manager: %s", sCommandLine.c_str());
/*
	sCommandLine += std::string(" >nul 2>&1");   
	g_logger.Log(ENG_LOG_INFO, "Eseguo %s", sCommandLine.c_str());
	int retcode = system(sCommandLine.c_str());
	if (retcode != 0)
		Log(ENG_LOG_WARNING, "Eseguito comando <%s>. Ricevuta risposta %d", sCommandLine.c_str(), retcode);
	return;
*/
	m_PidCtrlManager.Init(sCommandLine.c_str());
	if (!m_PidCtrlManager.Start())
		g_logger.Log(ENG_LOG_WARNING, "Eseguibile %s non trovato", sCommandLine.c_str());
}

void CQuadManager::StartDesktopRecorder()
{
	AllocaDesktopRecorder();
	if((m_pDesktopRecorder)&&(m_pDesktopRecorder->StartDesktopRecorder(g_config.m_nOffsetX, g_config.m_nOffsetY, m_nScreenWidth, m_nScreenHeight))){
		g_logger.Log(ENG_LOG_DEBUG, "StartDesktopRecorder eseguito");
	}else
		g_logger.Log(ENG_LOG_ERR, "StartDesktopRecorder FALLITO");
	return;


	//si lancia il Desktop Recorder
	std::string sDesktopRecorderEXE = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(FFMPEG_SUBDIR) + string(EXE_FFMPEG);

	char sParamGeneral[1024];
	char sParamInput[1024];
	char sParamFilter[1024];
	char sParamCodec[1024];
	char sParamOutput[1024];

/*
  -passlogfile out.log -y out-%%Y-%%m-%%d_%%H-%%M-%%S.mp4

*/
	sprintf(sParamGeneral, " -v 0 -re -rtbufsize 320M"); 
	sprintf(sParamInput, " -f gdigrab -draw_mouse 1 -offset_x %d -offset_y %d -video_size %dx%d -i desktop -an -s %dx%d", g_config.m_nOffsetX, g_config.m_nOffsetY, m_nScreenWidth, m_nScreenHeight, m_nScreenWidth, m_nScreenHeight);
	sprintf(sParamFilter, " -filter_complex \"drawtext=fontfile=arial.ttf:fontcolor=white:bordercolor=0x666666:borderw=1:shadowcolor=0x444444:shadowx=2:shadowy=2:text='%%{localtime}':x=(w-text_w-5):y=3:fontsize=24\"");
	sprintf(sParamCodec, " -c:v libx264 -q:v 3 -pass 1 -profile:v baseline -level 3.0 -r 25.000 -pix_fmt yuv420p -force_key_frames:v 00:00:00.000 -movflags faststart -y -threads 0 -f segment -strftime 1 -segment_time 120 -segment_format mov -segment_format_options movflags=+faststart");
	sprintf(sParamOutput, " -passlogfile \"%s%s%s_%d.log\" -y \"%s%s%s_%d-%%Y-%%m-%%d_%%H-%%M-%%S.mp4\"", g_config.m_sHomeDir.c_str(), TEMP_SUBDIR, g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort, g_config.m_sHomeDir.c_str(), TEMP_SUBDIR, g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);



	std::string sCommandLine, sParams;
	sCommandLine = sDesktopRecorderEXE;
	sParams = sParamGeneral;
	sParams+= string(sParamInput);	  
	sParams+= string(sParamFilter);	  
	sParams+= string(sParamCodec);
	sParams+= string(sParamOutput);	  	

	sCommandLine = sCommandLine + string(" ") + sParams;
	g_logger.Log(ENG_LOG_DEBUG, "command line control manager: %s", sCommandLine.c_str());

}

void CQuadManager::ShutdownWeb()
{
	if(m_web_ctx)
	{
		Log(ENG_LOG_INFO, "mg_stop..");
		mg_stop(m_web_ctx);
		m_web_ctx = NULL;
	}
}



void CQuadManager::CambiaRisoluzione(bool bForce)
{
	//se le caratteristiche sono identiche non si fa niente
	if((bForce == false)&&
	   (m_nScreenWidth == g_config.m_nQuadWidth) &&
	   (m_nScreenHeight == g_config.m_nQuadHeight) &&
	   (m_nScreenColordept == g_config.m_nQuadColordept) &&
	   (m_nScreenRefreshrate == g_config.m_nQuadRefreshrate))
	   return;
	m_nScreenWidth = g_config.m_nQuadWidth;
	m_nScreenHeight = g_config.m_nQuadHeight;
	m_nScreenColordept = g_config.m_nQuadColordept;
	m_nScreenRefreshrate = g_config.m_nQuadRefreshrate;

	std::string sChangeresEXE = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_CHANGERES);	
	sChangeresEXE += std::string(" -quiet");   
	sChangeresEXE += std::string(" -width=") + CStringUtil::to_string(m_nScreenWidth);   
	sChangeresEXE += std::string(" -height=") + CStringUtil::to_string(m_nScreenHeight);   
	sChangeresEXE += std::string(" -depth=") + CStringUtil::to_string(m_nScreenColordept);   
	sChangeresEXE += std::string(" -refresh=") + CStringUtil::to_string(m_nScreenRefreshrate);   
	sChangeresEXE += std::string(" >nul 2>&1");   
	g_logger.Log(ENG_LOG_INFO, "Eseguo %s", sChangeresEXE.c_str());
	int retcode = system(sChangeresEXE.c_str());
	if (retcode != 0)
		Log(ENG_LOG_WARNING, "Eseguito comando <%s>. Ricevuta risposta %d", sChangeresEXE.c_str(), retcode);
}

void CQuadManager::KillBrowsers()
{
	if(g_config.m_bKillBrowser){
		//poi si ammazzano i possibili figli del browser
		KillApplication(std::string(EXE_INTERNET_EXPLORER));
		KillApplication(std::string(EXE_FIREFOX));
		KillApplication(std::string(EXE_CHROME));
	}	
}

void CQuadManager::DestroyManager()
{
	g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::DestroyManager");
	if(!m_bInitialized){
		g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::DestroyManager skipped: already destroyed");
		return;
	}
	Log(ENG_LOG_DEBUG, "Fermo il thread per gestire i messaggi");
	Destroy(true);

	ShutdownWeb();

	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
	DeleteAllViewers();
	DeleteAllRepeaters();
	DeleteAllUnitinfoNotifiers();
	DeleteDesktopSender();
	DeleteDesktopRecorder();
	StopGetUnitinfoThread();
	StopDailyOperationsThread();
	StopGetSnapshotThread();
	StopCheckStatusThread();
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);

	KillBrowsers();

	ShowTaskbar();
	
	m_bInitialized = false;
}

void CQuadManager::KillApplication(std::string app)
{
	std::string sKillEXE = g_config.m_sHomeDir + std::string(BIN_SUBDIR) + std::string(EXE_KILL);
	sKillEXE += std::string(" /IM ") + app + std::string(" /F >nul 2>&1");   
	g_logger.Log(ENG_LOG_DEBUG, "KillApplication %s", app.c_str());
	int retcode = system(sKillEXE.c_str());
	Log(ENG_LOG_DEBUG, "Eseguito comando <%s>. Ricevuta risposta %d", sKillEXE.c_str(), retcode);
}

void CQuadManager::KillApplicationByQuery(std::string app, std::string cmdline)
{
	char sCommandLine[1024];
	sprintf(sCommandLine, "wmic process where 'name=\"%s\" and commandline like \"%%%s%%\"' call terminate", app.c_str(), cmdline.c_str());
	Log(ENG_LOG_DEBUG, "Eseguo %s", sCommandLine);
	if(!RunCommandSilent(sCommandLine))
		Log(ENG_LOG_WARNING, "Comando <%s> fallito.", sCommandLine);
}

bool CQuadManager::RunCommandSilent(char* strCommand, int maxWait)
{
	if(maxWait < 1)
		maxWait = 1;
	STARTUPINFO StartupInfo;
	PROCESS_INFORMATION ProcessInfo;
	char Args[4096];
	char *pEnvCMD = NULL;
	char *pDefaultCMD = "CMD.EXE";
	
	memset(&StartupInfo, 0, sizeof(StartupInfo));
	StartupInfo.cb = sizeof(STARTUPINFO);
	StartupInfo.dwFlags = STARTF_USESHOWWINDOW;
	StartupInfo.wShowWindow = SW_HIDE;

	Args[0] = 0;

	pEnvCMD = getenv("COMSPEC");

	if(pEnvCMD){
		
		strcpy(Args, pEnvCMD);
	}
	else{
		strcpy(Args, pDefaultCMD);
	}

	// "/c" option - Do the command then terminate the command window
	strcat(Args, " /c "); 
	//the application you would like to run from the command window
	strcat(Args, strCommand);  

	time_t t0 = time(NULL);
	if (!CreateProcess( NULL, Args, NULL, NULL, FALSE,
		CREATE_NEW_CONSOLE, 
		NULL, 
		NULL,
		&StartupInfo,
		&ProcessInfo))
	{
		Log(ENG_LOG_TRACE,  "RunCommandSilent fallito: %d", GetLastError());
		return false;		
	}
	if(ProcessInfo.hProcess){
		DWORD rc;
		int i=0;
		int MAX_CYCLES = 10 * maxWait; //si aspetta al massimo 10 secondi
		while(i < MAX_CYCLES){
			if(g_want_stop){
				Log(ENG_LOG_TRACE, "RunCommandSilent exit: application want stop");
				return true;
			}
			i++;
			rc = WaitForSingleObject(ProcessInfo.hProcess, 100);
			if(GetExitCodeProcess(ProcessInfo.hProcess, &rc)){
				if(	rc!=STILL_ACTIVE ){
					time_t t1 = time(NULL);
					Log(ENG_LOG_TRACE, "RunCommandSilent comando eseguito in [%d cycles of 100ms]  [%d] sec", i, (int(t1-t0)));
					break;
				}
			}
		}
		if(i >= MAX_CYCLES){
			time_t t1 = time(NULL);
			Log(ENG_LOG_TRACE, "RunCommandSilent non terminato dopo [%d] sec", t1-t0);
		}
	}
	CloseHandle(ProcessInfo.hThread);
	CloseHandle(ProcessInfo.hProcess);

	return true;
	
}


/*
*	non blocca i thread
*/
void CQuadManager::DeleteAllRepeaters()
{
	try
	{
		Log(ENG_LOG_VERBOSE, "DeleteAllRepeaters init");
		//elimina tutti i repeaters
		if (m_pUdpStreamRepeaterArray != NULL)
		{	
			for (int i=0 ; i<MAX_NUM_REPEATERS; i++){
				if (m_pUdpStreamRepeaterArray[i] != NULL){
					Log(ENG_LOG_DEBUG_PARANOIC, "Deleting repeater %d", i);
					SAFE_DELETE(m_pUdpStreamRepeaterArray[i]); 
					Log(ENG_LOG_DEBUG_PARANOIC, "Deleted repeater %d", i);
				}
			}
		}
	}catch(...)
	{
		Log(ENG_LOG_ERR, "Eccezione nella distruzione dei repeaters");
	}
	SAFE_DELETE_ARRAY(m_pUdpStreamRepeaterArray);
	Log(ENG_LOG_VERBOSE, "DeleteAllRepeaters exit");
}
/*
*	non blocca i thread
*/
void CQuadManager::DeleteAllUnitinfoNotifiers()
{
	try
	{
		Log(ENG_LOG_VERBOSE, "DeleteAllUnitinfoNotifiers init");
		//elimina tutti i repeaters
		if (m_pUnitinfoNotifierArray != NULL)
		{	
			for (int i=0 ; i<MAX_NUM_NOTIFIERS; i++){
				if (m_pUnitinfoNotifierArray[i] != NULL){
					Log(ENG_LOG_DEBUG_PARANOIC, "Deleting notifier %d", i);
					SAFE_DELETE(m_pUnitinfoNotifierArray[i]); 
					Log(ENG_LOG_DEBUG_PARANOIC, "Deleted notifier %d", i);
				}
			}
		}
	}catch(...)
	{
		Log(ENG_LOG_ERR, "Eccezione nella distruzione dei unitinfo notifiers");
	}
	SAFE_DELETE_ARRAY(m_pUnitinfoNotifierArray);
	Log(ENG_LOG_VERBOSE, "DeleteAllUnitinfoNotifiers exit");
}

/*
*	non blocca i thread
*/
void CQuadManager::CleanAlarms()
{
	try
	{
		Log(ENG_LOG_TRACE, "CleanAlarms init");
		//pulisce tutti i viewers
		if (m_pViewerArray != NULL)
		{	
			for (int i=0 ; i<m_nNumViewers; i++){
				if (m_pViewerArray[i] != NULL){
					Log(ENG_LOG_VERBOSE, "Stopping viewer %d", i);
					m_pViewerArray[i]->StopAlarmViewer();
					Log(ENG_LOG_TRACE, "Stopped viewer %d", i);
				}
			}
		}
	}catch(...)
	{
		Log(ENG_LOG_ERR, "Eccezione nella pulitura dei viewers");
	}
	Log(ENG_LOG_TRACE, "CleanAlarms exit");
}


/*
*	non blocca i thread
*/
void CQuadManager::DeleteAllViewers()
{
	try
	{
		Log(ENG_LOG_VERBOSE, "DeleteAllViewers init");
		//elimina tutti i viewers
		if (m_pViewerArray != NULL)
		{	
			for (int i=0 ; i<m_nNumViewers; i++){
				if (m_pViewerArray[i] != NULL){
					Log(ENG_LOG_DEBUG_PARANOIC, "Deleting viewer %d [%s]", i, m_pViewerArray[i]->GetLabel().c_str());
					SAFE_DELETE(m_pViewerArray[i]); 
					Log(ENG_LOG_DEBUG_PARANOIC, "Deleted viewer %d", i);
				}
			}
		}
	}catch(...)
	{
		Log(ENG_LOG_ERR, "Eccezione nella distruzione dei viewers");
	}
	m_nNumViewers =	0;
	SAFE_DELETE_ARRAY(m_pViewerArray);
	Log(ENG_LOG_VERBOSE, "DeleteAllViewers exit");
}

bool CQuadManager::AllocaDesktopMode()
{
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaDesktopMode init");			
	DeleteAllViewers();
	
	m_nNumViewers =	1; //c'e' un solo desktop
	m_nCol = 1;
	m_nRow = 1;

	
	m_pViewerArray = new CViewerManager*[m_nNumViewers];
	if (m_pViewerArray == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione dell'array di thread di gestione dei viewers");
		return false;
	}
	
	m_pViewerArray[0] = new CViewerManager(&g_logger, 0, g_config.m_nStartViewerPort, m_sViewerAddress);  
	if (m_pViewerArray[0] == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del thread di gestione del desktop");
		return false;
	}
	m_pViewerArray[0]->DeleteSnapshot();
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaDesktopMode exit");			
	return true;
}

bool CQuadManager::AllocaDesktopExtender()
{
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaDesktopExtender init");			
	DeleteAllViewers();
	
	m_nNumViewers =	1; //c'e' un solo extender
	m_nCol = 1;
	m_nRow = 1;

	
	m_pViewerArray = new CViewerManager*[m_nNumViewers];
	if (m_pViewerArray == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione dell'array di thread di gestione dei viewers");
		return false;
	}
	
	std::string sViewer_webaddr = m_sViewerAddress;
	
	int nViewer_loglevel = g_logger.GetLevel();
		
	int nViewer_webport = g_config.m_nStartViewerPort;
	char browserfile[1024];
	sprintf(browserfile, "extender.log");
	std::string sViewer_logfile = g_config.m_sHomeDir + LOG_SUBDIR + string(browserfile);
	
	
	m_pViewerArray[0] = new CViewerManager(&g_logger, 0, 
											nViewer_webport, sViewer_webaddr ,
											sViewer_logfile, nViewer_loglevel, 
											VNC_VIEWER, MODE_DESKEXTEND);  
	if (m_pViewerArray[0] == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del thread di gestione del desktop extender");
		return false;
	}
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaDesktopExtender exit");			
	return true;
}



bool CQuadManager::AllocaBrowserViewer()
{
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaBrowserViewer init");			
	DeleteAllViewers();
	
	m_nNumViewers =	1; //c'e' un solo browser
	m_nCol = 1;
	m_nRow = 1;

	
	m_pViewerArray = new CViewerManager*[m_nNumViewers];
	if (m_pViewerArray == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione dell'array di thread di gestione dei viewers");
		return false;
	}
	
	int nViewersize_w = (int) (m_nScreenWidth / m_nCol);
	int nViewersize_h = (int) (m_nScreenHeight / m_nRow);
	Log(ENG_LOG_DEBUG, "Dimensioni: Prima [%d x %d]", nViewersize_w, nViewersize_h);

	nViewersize_w -= nViewersize_w % 2;
	nViewersize_h -= nViewersize_h % 2;
	Log(ENG_LOG_DEBUG, "Dimensioni: Adesso [%d x %d]", nViewersize_w, nViewersize_h);


	std::string sViewer_webaddr = m_sViewerAddress;
	
	int nViewer_loglevel = g_logger.GetLevel();
		
	int nViewer_webport = g_config.m_nStartViewerPort;
	char browserfile[1024];
	sprintf(browserfile, "browser.log");
	std::string sViewer_logfile = g_config.m_sHomeDir + LOG_SUBDIR + string(browserfile);
	
	
	m_pViewerArray[0] = new CViewerManager(&g_logger, 0, m_nPosX_array[0], m_nPosY_array[0], 
		nViewersize_w, nViewersize_h, 
		nViewer_webport, sViewer_webaddr ,
		sViewer_logfile, nViewer_loglevel, 
		BROWSER_VIEWER, MODE_BROWSER);  
	if (m_pViewerArray[0] == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del thread di gestione del browser");
		return false;
	}
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaBrowserViewer exit");			
	return true;
}

bool CQuadManager::AllocaVideowallViewer2(int x, int y, int w, int h)
{
	DeleteAllViewers();
	
	m_nNumViewers =	1; //c'e' un solo viewer
	m_nCol = 1;
	m_nRow = 1;

	
	m_pViewerArray = new CViewerManager*[m_nNumViewers];
	if (m_pViewerArray == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione dell'array di thread di gestione dei viewers");
		return false;
	}
	
	int nViewersize_w = w;
	int nViewersize_h = h;
	Log(ENG_LOG_DEBUG, "Dimensioni: Prima [%d x %d]", nViewersize_w, nViewersize_h);

	nViewersize_w -= nViewersize_w % 2;
	nViewersize_h -= nViewersize_h % 2;
	Log(ENG_LOG_DEBUG, "Dimensioni: Adesso [%d x %d]", nViewersize_w, nViewersize_h);


	std::string sViewer_webaddr = m_sViewerAddress;
	
	int nViewer_loglevel = g_logger.GetLevel();
		
	int nViewer_webport = g_config.m_nStartViewerPort;
	char vwfile[1024];
	sprintf(vwfile, "videowall.log");
	std::string sViewer_logfile = g_config.m_sHomeDir + LOG_SUBDIR + string(vwfile);
	
	
	m_pViewerArray[0] = new CViewerManager(&g_logger, 0, x, y, 
		nViewersize_w, nViewersize_h, 
		nViewer_webport, sViewer_webaddr ,
		sViewer_logfile, nViewer_loglevel, 
		STREAM_MVIEWER2, MODE_VIDEOWALL);  
	if (m_pViewerArray[0] == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del thread di gestione del videowall");
		return false;
	}
	return true;
}





bool CQuadManager::AllocaVideowallViewer()
{
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaVideowallViewer init");			
	DeleteAllViewers();
	
	m_nNumViewers =	1; //c'e' un solo viewer
	m_nCol = 1;
	m_nRow = 1;

	
	m_pViewerArray = new CViewerManager*[m_nNumViewers];
	if (m_pViewerArray == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione dell'array di thread di gestione dei viewers");
		return false;
	}
	
	int nViewersize_w = (int) (m_nScreenWidth / m_nCol);
	int nViewersize_h = (int) (m_nScreenHeight / m_nRow);
	Log(ENG_LOG_DEBUG, "Dimensioni: Prima [%d x %d]", nViewersize_w, nViewersize_h);

	nViewersize_w -= nViewersize_w % 2;
	nViewersize_h -= nViewersize_h % 2;
	Log(ENG_LOG_DEBUG, "Dimensioni: Adesso [%d x %d]", nViewersize_w, nViewersize_h);


	std::string sViewer_webaddr = m_sViewerAddress;
	
	int nViewer_loglevel = g_logger.GetLevel();
		
	int nViewer_webport = g_config.m_nStartViewerPort;
	char vwfile[1024];
	sprintf(vwfile, "videowall.log");
	std::string sViewer_logfile = g_config.m_sHomeDir + LOG_SUBDIR + string(vwfile);
	
	
	m_pViewerArray[0] = new CViewerManager(&g_logger, 0, m_nPosX_array[0], m_nPosY_array[0], 
		nViewersize_w, nViewersize_h, 
		nViewer_webport, sViewer_webaddr ,
		sViewer_logfile, nViewer_loglevel, 
		STREAM_MVIEWER2, MODE_VIDEOWALL);  
	if (m_pViewerArray[0] == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del thread di gestione del videowall");
		return false;
	}
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaVideowallViewer exit");			
	return true;
}



/*
*	non blocca i thread
*/
bool CQuadManager::AllocaStreamViewers(int new_num_viewers)
{
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaStreamViewers init");			
	DeleteAllViewers();

	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaStreamViewers A : %d viewers", new_num_viewers);			
	m_nNumViewers =	new_num_viewers;
	m_pViewerArray = new CViewerManager*[m_nNumViewers];
	if (m_pViewerArray == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione dell'array di thread di gestione dei viewers");
		return false;
	}
	
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaStreamViewers B");			
	
	int nViewersize_w = (int) (m_nScreenWidth / m_nCol);
	int nViewersize_h = (int) (m_nScreenHeight / m_nRow);
	Log(ENG_LOG_DEBUG, "Dimensioni: Prima [%d x %d]", nViewersize_w, nViewersize_h);

	nViewersize_w -= nViewersize_w % 2;
	nViewersize_h -= nViewersize_h % 2;
	Log(ENG_LOG_DEBUG, "Dimensioni: Adesso [%d x %d]", nViewersize_w, nViewersize_h);
	
	std::string sViewer_webaddr = m_sViewerAddress;
	
	int nViewer_loglevel = g_logger.GetLevel();

	if(m_nCol == m_nRow)
	{
		for (int i=0; i<m_nNumViewers ; i++){
			
			int nViewer_webport = g_config.m_nStartViewerPort + i;
			char viewerfile[1024];
			sprintf(viewerfile, "viewer_%d.log", i);
			std::string sViewer_logfile = g_config.m_sHomeDir + LOG_SUBDIR + string(viewerfile);
			
			
			m_pViewerArray[i] = new CViewerManager(&g_logger, i, m_nPosX_array[i], m_nPosY_array[i], 
				nViewersize_w, nViewersize_h, 
				nViewer_webport, sViewer_webaddr ,
				sViewer_logfile, nViewer_loglevel);  
			if (m_pViewerArray[i] == NULL){
				Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del thread di gestione del viewer %d",i);
				return false;
			}
			
			Log(ENG_LOG_DEBUG_PARANOIC, "StartViewer %d ..", i);			
			if (!m_pViewerArray[i]->StartViewer()){
				Log(ENG_LOG_CRIT, "Errore durante l'avvio del viewer %d",i);
				return false;
			}
			Log(ENG_LOG_TRACE, "StartViewer %d done", i);	
		}
	}
	else
	{
		int id = -1;
		for (int row=0; row<m_nRow ; row++){
			for (int col=0; col<m_nCol ; col++){
				id++;
				int i = m_nIdMatrix[col][row];
				int nViewer_webport = g_config.m_nStartViewerPort + id;
				char viewerfile[1024];
				sprintf(viewerfile, "viewer_%d.log", id);
				std::string sViewer_logfile = g_config.m_sHomeDir + LOG_SUBDIR + string(viewerfile);				
				
				m_pViewerArray[id] = new CViewerManager(&g_logger, id, m_nPosX_array[i], m_nPosY_array[i], 
					nViewersize_w, nViewersize_h, 
					nViewer_webport, sViewer_webaddr ,
					sViewer_logfile, nViewer_loglevel);  
				if (m_pViewerArray[id] == NULL){
					Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del thread di gestione del viewer %d", id);
					return false;
				}
				
				Log(ENG_LOG_DEBUG_PARANOIC, "StartViewer %d ..", id);			
				if (!m_pViewerArray[id]->StartViewer()){
					Log(ENG_LOG_CRIT, "Errore durante l'avvio del viewer %d", id);
					return false;
				}
				Log(ENG_LOG_TRACE, "StartViewer %d [%d][%d] done", id, row, col);	
			}
		}
	}
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaStreamViewers end");			

	return true;
}


/*
*	non blocca i thread
*/
CViewerManager* CQuadManager::GetFreeViewer()
{
	for (int i=0; i<m_nNumViewers ; i++){
		if (m_pViewerArray[i] == NULL){
			continue;
		}
		if (m_pViewerArray[i]->IsFree()){
			Log(ENG_LOG_DEBUG_PARANOIC, "Viewer %d is free", i);	
			return m_pViewerArray[i];
		}
	}
	//se si arriva qua, non ha trovato viewer liberi: si prende il primo
	if((m_nNumViewers>0)&&(m_pViewerArray[0]!=NULL))
		return m_pViewerArray[0];
	return NULL;
}

/*
*	non blocca i thread
*/
CViewerManager* CQuadManager::GetViewerByEventId(std::string eventId)
{
	if(m_pViewerArray){
		for (int i=0; i<m_nNumViewers ; i++){
			if (m_pViewerArray[i] == NULL){
				continue;
			}
			if (( !m_pViewerArray[i]->IsFree() ) &&(m_pViewerArray[i]->GetVideowallId() == eventId)){
				Log(ENG_LOG_DEBUG_PARANOIC, "Found viewer %d with event ID: %s", i, eventId.c_str());	
				return m_pViewerArray[i];
			}
		}
	}
	return NULL;
}

/*
*	non blocca i thread
*/
CViewerManager* CQuadManager::GetViewerById(int id)
{
	if((m_pViewerArray)&&
	   (id >= 0)&&
	   (id < m_nNumViewers)&&
	   (m_pViewerArray[id] != NULL)){
		Log(ENG_LOG_DEBUG_PARANOIC, "Found viewer with ID: %d", id);	
		return m_pViewerArray[id];
	}
	return NULL;
}

CUdpStreamRepeater* CQuadManager::GetFreeRepeater()
{
	if(m_pUdpStreamRepeaterArray){
		for (int i=0; i<MAX_NUM_REPEATERS ; i++){
			if (m_pUdpStreamRepeaterArray[i] == NULL){
				continue;
			}
			if (m_pUdpStreamRepeaterArray[i]->IsFree()){
				Log(ENG_LOG_DEBUG_PARANOIC, "Repeater %d is free", i);	
				return m_pUdpStreamRepeaterArray[i];
			}
		}
	}
	return NULL;
}
CUdpStreamRepeater* CQuadManager::GetRepeaterByHeartbeat(std::string hbt)
{
	if(m_pUdpStreamRepeaterArray){
		for (int i=0; i<MAX_NUM_REPEATERS ; i++){
			if (m_pUdpStreamRepeaterArray[i] == NULL){
				continue;
			}
			if (( !m_pUdpStreamRepeaterArray[i]->IsFree() ) &&(m_pUdpStreamRepeaterArray[i]->GetHbtMsg() == hbt)){
				Log(ENG_LOG_DEBUG_PARANOIC, "Found repeater %d with heartbeat %s", i, hbt.c_str());	
				return m_pUdpStreamRepeaterArray[i];
			}
		}
	}
	return NULL;
}
CUdpStreamRepeater* CQuadManager::GetRepeaterById(int id)
{
	if(m_pUdpStreamRepeaterArray){
		for (int i=0; i<MAX_NUM_REPEATERS ; i++){
			if (m_pUdpStreamRepeaterArray[i] == NULL){
				continue;
			}
			if (m_pUdpStreamRepeaterArray[i]->GetId() == id){
				Log(ENG_LOG_DEBUG_PARANOIC, "Found repeater with id %d", id);	
				return m_pUdpStreamRepeaterArray[i];
			}
		}
	}
	return NULL;
}
CUnitinfoNotifier* CQuadManager::GetNotifierByService(std::string service)
{
	if(m_pUnitinfoNotifierArray){
		for (int i=0; i<MAX_NUM_NOTIFIERS ; i++){
			if (m_pUnitinfoNotifierArray[i] == NULL){
				continue;
			}
			if (( !m_pUnitinfoNotifierArray[i]->IsFree() ) &&(m_pUnitinfoNotifierArray[i]->GetServiceName() == service)){
				Log(ENG_LOG_DEBUG_PARANOIC, "Found notifier %d with service %s", i, service.c_str());	
				return m_pUnitinfoNotifierArray[i];
			}
		}
	}
	return NULL;
}
CUnitinfoNotifier* CQuadManager::GetNotifierById(int id)
{
	if(m_pUnitinfoNotifierArray){
		for (int i=0; i<MAX_NUM_NOTIFIERS ; i++){
			if (m_pUnitinfoNotifierArray[i] == NULL){
				continue;
			}
			if (m_pUnitinfoNotifierArray[i]->GetId() == id){
				Log(ENG_LOG_DEBUG_PARANOIC, "Found notifier with id %d", id);	
				return m_pUnitinfoNotifierArray[i];
			}
		}
	}
	return NULL;
}
CUnitinfoNotifier* CQuadManager::GetFreeNotifier()
{
	if(m_pUnitinfoNotifierArray){
		for (int i=0; i<MAX_NUM_NOTIFIERS ; i++){
			if (m_pUnitinfoNotifierArray[i] == NULL){
				continue;
			}
			if (m_pUnitinfoNotifierArray[i]->IsFree()){
				Log(ENG_LOG_DEBUG_PARANOIC, "Notifier %d is free", i);	
				return m_pUnitinfoNotifierArray[i];
			}
		}
	}
	return NULL;
}
CUnitinfoNotifier* CQuadManager::GetSleepingNotifier()
{
	if(m_pUnitinfoNotifierArray){
		for (int i=0; i<MAX_NUM_NOTIFIERS ; i++){
			if (m_pUnitinfoNotifierArray[i] == NULL){
				continue;
			}
			if (m_pUnitinfoNotifierArray[i]->IsSleeping()){
				Log(ENG_LOG_DEBUG_PARANOIC, "Notifier %d is sleeping", i);	
				return m_pUnitinfoNotifierArray[i];
			}
		}
	}
	return NULL;
}
bool CQuadManager::AllocaDesktopRecorder()
{
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaDesktopRecorder init");			
	DeleteDesktopRecorder();
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaDesktopRecorder A");			
	m_pDesktopRecorder = new CDesktopRecorder(&g_logger);
	if (m_pDesktopRecorder == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del desktop Recorder");
		return false;
	}
	if (!m_pDesktopRecorder->IsIdle()){
		Log(ENG_LOG_DEBUG_PARANOIC, "AllocaDesktopRecorder ..");			
		if (!m_pDesktopRecorder->StartDesktopRecorder()){
			Log(ENG_LOG_CRIT, "Errore durante l'avvio del desktop Recorder");
			return false;
		}
	}

	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaDesktopRecorder end");			
	return true;
}


void CQuadManager::DeleteDesktopRecorder()
{
	try
	{
		Log(ENG_LOG_VERBOSE, "DeleteDesktopRecorder init");
		if (m_pDesktopRecorder != NULL){
			SAFE_DELETE(m_pDesktopRecorder); 
		}
	}catch(...)
	{
		Log(ENG_LOG_ERR, "Eccezione nella distruzione del desktop Recorder");
	}
	Log(ENG_LOG_VERBOSE, "DeleteDesktopRecorder exit");
}

bool CQuadManager::AllocaDesktopSender()
{
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaDesktopSender init");			
	DeleteDesktopSender();
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaDesktopSender A");			
	m_pDesktopSender = new CDesktopSender(&g_logger);
	if (m_pDesktopSender == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del desktop sender");
		return false;
	}
	if (!m_pDesktopSender->IsIdle()){
		Log(ENG_LOG_DEBUG_PARANOIC, "StartDesktopSender ..");			
		if (!m_pDesktopSender->StartDesktopSender()){
			Log(ENG_LOG_CRIT, "Errore durante l'avvio del desktop sender");
			return false;
		}
	}

	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaDesktopSender end");			
	return true;
}


void CQuadManager::DeleteDesktopSender()
{
	try
	{
		Log(ENG_LOG_VERBOSE, "DeleteDesktopSender init");
		if (m_pDesktopSender != NULL){
			SAFE_DELETE(m_pDesktopSender); 
		}
	}catch(...)
	{
		Log(ENG_LOG_ERR, "Eccezione nella distruzione del desktop sender");
	}
	Log(ENG_LOG_VERBOSE, "DeleteDesktopSender exit");
}


bool CQuadManager::AllocaUnitinfoNotifiers()
{
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaUnitinfoNotifiers init");			
	DeleteAllUnitinfoNotifiers();

	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaUnitinfoNotifiers A");			
	m_pUnitinfoNotifierArray = new CUnitinfoNotifier*[MAX_NUM_NOTIFIERS];
	if (m_pUnitinfoNotifierArray == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione dell'array di thread di gestione dei unitinfo notifiers");
		return false;
	}
	
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaUnitinfoNotifiers B");			
	
	for (int i=0; i<MAX_NUM_NOTIFIERS ; i++){
		m_pUnitinfoNotifierArray[i] = new CUnitinfoNotifier(&g_logger, i);  
		if (m_pUnitinfoNotifierArray[i] == NULL){
			Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del thread di gestione del unitinfo notifier %d",i);
			return false;
		}
		
		Log(ENG_LOG_DEBUG_PARANOIC, "StartUnitinfoNotifier %d ..", i);			
		if (!m_pUnitinfoNotifierArray[i]->StartUnitinfoNotifier()){
			Log(ENG_LOG_CRIT, "Errore durante l'avvio del unitinfo notifier %d",i);
			return false;
		}
		Log(ENG_LOG_DEBUG_PARANOIC, "StartUnitinfoNotifier %d done", i);	
//		Sleep(5000);
	}
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaUnitinfoNotifiers end");			

	return true;
}




bool CQuadManager::AllocaRepeaters()
{
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaRepeaters init");			
	DeleteAllRepeaters();

	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaRepeaters A");			
	m_pUdpStreamRepeaterArray = new CUdpStreamRepeater*[MAX_NUM_REPEATERS];
	if (m_pUdpStreamRepeaterArray == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione dell'array di thread di gestione dei repeaters");
		return false;
	}
	
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaRepeaters B");			
	
	for (int i=0; i<MAX_NUM_REPEATERS ; i++){
		m_pUdpStreamRepeaterArray[i] = new CUdpStreamRepeater(&g_logger, i);  
		if (m_pUdpStreamRepeaterArray[i] == NULL){
			Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del thread di gestione del repeater %d",i);
			return false;
		}
		
		Log(ENG_LOG_DEBUG_PARANOIC, "StartStreamRepeater %d ..", i);			
		if (!m_pUdpStreamRepeaterArray[i]->StartStreamRepeater()){
			Log(ENG_LOG_CRIT, "Errore durante l'avvio del repeater %d",i);
			return false;
		}
		Log(ENG_LOG_DEBUG_PARANOIC, "StartStreamRepeater %d done", i);	
//		Sleep(5000);
	}
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaRepeaters end");			

	return true;
}

bool CQuadManager::AllocaFreestandingViewers()
{
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaFreestandingViewers init");			
	DeleteAllViewers();

	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaFreestandingViewers A");			
	m_nNumViewers =	MAX_NUM_VIEWERS;
	m_pViewerArray = new CViewerManager*[m_nNumViewers];
	if (m_pViewerArray == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione dell'array di thread di gestione dei viewers");
		return false;
	}
	
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaFreestandingViewers B");			
	
	std::string sViewer_webaddr = m_sViewerAddress;
	
	int nViewer_loglevel = g_logger.GetLevel();
	for (int i=0; i<m_nNumViewers ; i++){
		
		int nViewer_webport = g_config.m_nStartViewerPort + i;
		char viewerfile[1024];
		sprintf(viewerfile, "viewer_%d.log", i);
		std::string sViewer_logfile = g_config.m_sHomeDir + LOG_SUBDIR + string(viewerfile);
		
		
		m_pViewerArray[i] = new CViewerManager(&g_logger, i, 
												nViewer_webport, sViewer_webaddr ,
												sViewer_logfile, nViewer_loglevel);  
		if (m_pViewerArray[i] == NULL){
			Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del thread di gestione del viewer %d",i);
			return false;
		}
		
		Log(ENG_LOG_DEBUG_PARANOIC, "StartFreestandingViewer %d ..", i);			
		if (!m_pViewerArray[i]->StartFreestandingViewer()){
			Log(ENG_LOG_CRIT, "Errore durante l'avvio del viewer %d",i);
			return false;
		}
		Log(ENG_LOG_DEBUG_PARANOIC, "StartViewer %d done", i);	
//		Sleep(5000);
	}
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaFreestandingViewers end");			

	return true;
}



bool CQuadManager::AllocaAlarmViewers()
{
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaAlarmViewers init");			
	DeleteAllViewers();

	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaAlarmViewers A");			
	m_nNumViewers =	MAX_NUM_VIEWERS;
	m_pViewerArray = new CViewerManager*[m_nNumViewers];
	if (m_pViewerArray == NULL){
		Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione dell'array di thread di gestione dei viewers");
		return false;
	}
	
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaAlarmViewers B");			
	
	std::string sViewer_webaddr = m_sViewerAddress;
	
	int nViewer_loglevel = g_logger.GetLevel();
	for (int i=0; i<m_nNumViewers ; i++){
		
		int nViewer_webport = g_config.m_nStartViewerPort + i;
		char viewerfile[1024];
		sprintf(viewerfile, "viewer_%d.log", i);
		std::string sViewer_logfile = g_config.m_sHomeDir + LOG_SUBDIR + string(viewerfile);
		
		
		m_pViewerArray[i] = new CViewerManager(&g_logger, i, 
												nViewer_webport, sViewer_webaddr ,
												sViewer_logfile, nViewer_loglevel,
												STREAM_XVIEWER, MODE_ALARM);  
		if (m_pViewerArray[i] == NULL){
			Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del thread di gestione del viewer %d",i);
			return false;
		}
	}
	Log(ENG_LOG_DEBUG_PARANOIC, "AllocaAlarmViewers end");			

	return true;
}

int CQuadManager::GetIdFromXY(int x, int y){
	for(int k=0; k<m_nNumViewers; k++){
		if((m_pViewerArray[k]->GetOriginalPosX() == x)&&(m_pViewerArray[k]->GetOriginalPosY() == y)){
			return k;
		}
	}
	return -1;
//	return m_nIdMatrix[x][y];
}


int CQuadManager::GetUptime(){
	if (m_timeStart == 0) {
		return 0;
	}
	time_t now = time(NULL);
	return (now - m_timeStart);
}





bool CQuadManager::GetZoomBounds(int id_viewer, int factor, int *pZoomArray, int *zoom_posx, int *zoom_posy){

    
	

	
	int x = m_pViewerArray[id_viewer]->GetOriginalPosX();
	int y = m_pViewerArray[id_viewer]->GetOriginalPosY();

	
	int end_x = x + (factor-1);
	int end_y = y + (factor-1);

	
	
	
	
	if (end_x > (m_nCol-1)){
		
		int delta = end_x - (m_nCol-1);  
		x = x - delta;
		end_x = m_nCol-1; 
		
		if (x < 0) {
			
			return false;
		}
	}
	if (end_y > (m_nRow-1)){
		
		int delta = end_y - (m_nRow-1);  
		y = y - delta;
		end_y = m_nRow-1; 
		
		if (y < 0) {
			
			return false;
		}
	}
	
	
	

	
	
	
	for (int x0=x; x0<=end_x ; x0++){
		for (int y0=y; y0<=end_y ; y0++){
			
			int id0 = GetIdFromXY(x0,y0);
			Log(ENG_LOG_DEBUG, "GetZoomBounds:  pZoomArray[%d]=%d per viewer x=%d, y=%d ", id0, pZoomArray[id0], x0, y0);
			if (id0 < 0){  
				Log(ENG_LOG_WARNING, "Viewer %d non zoommabile di %d", id_viewer, factor);
				return false;
			}
			if (pZoomArray[id0] != 1){  
				Log(ENG_LOG_WARNING, "Viewer %d non zoommabile di %d, in quanto copre il viewer %d attualmente in zoom factor %d",
					id_viewer, factor, id0, pZoomArray[id0]);
				return false;
			}
		}
	}

	
	*zoom_posx=x;
	*zoom_posy=y;

	return true;
}




/*
void CQuadManager::Log(int level, const char fmt[], ...)
{
	char message[1024];
	va_list ap;

	va_start(ap, fmt);
	vsprintf(message, fmt, ap);
	va_end(ap);
	g_logger.LogMessage(level, message);
}
*/
void CQuadManager::GetLogFile(char *pLogFile) { 
	g_logger.GetFile(pLogFile, 1024);
	return;
}

bool CQuadManager::LoadStatus(int requested_mode)
{

	struct stat filestatus;
	if (stat(m_sFileStatus.c_str(), &filestatus) != 0 ) {
		Log(ENG_LOG_WARNING, "Impossibile trovare il file di stato %s", m_sFileStatus.c_str());

		FILE* fp = fopen(m_sFileStatus.c_str(), "w");
		if (fp == NULL) {
			Log(ENG_LOG_WARNING, "Impossibile generare il file %s",
					m_sFileStatus.c_str());
			return false;
		}
		fprintf(fp, "mode=1\n");
		fprintf(fp, "row=1\n");
		fprintf(fp, "col=1\n");
		fprintf(fp, "browser_row=1\n" );
		fprintf(fp, "browser_col=1\n" );
		fprintf(fp, "vw_row=1\n" );
		fprintf(fp, "vw_col=1\n" );
		fclose(fp);
//		return false;
	}

	tlab_config_key_t keys[] = {
		{ CFG_STATUS_ROW,   "row", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
		{ CFG_STATUS_COL,   "col", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
		{ CFG_STATUS_BROWSER_ROW,   "browser_row", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
		{ CFG_STATUS_BROWSER_COL,   "browser_col", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
		{ CFG_STATUS_VW_ROW,   "vw_row", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
		{ CFG_STATUS_VW_COL,   "vw_col", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
		{ CFG_STATUS_MODE,   "mode", "GENERAL", T_int, "1", DEFAULT_ACCEPTED},
	};
	int num_config_keys = sizeof(keys) / sizeof(tlab_config_key_t);
	
	if ( !m_cfg_status.Init(keys, num_config_keys, m_sFileStatus.c_str()) ) {
		char message[1024];
		CTlabConfig::GetLastError(message, 1024);
		Log(ENG_LOG_WARNING, "Impossibile inizializzare il config con il file '%s' (%s)",
			m_sFileStatus.c_str(), message);
		return false;
	}

	if(requested_mode == MODE_UNKNOWN){
		m_nCurrentMode= m_cfg_status.GetInt(CFG_STATUS_MODE);
//		Log(ENG_LOG_INFO, "letto il CurrentMode dal file (%d)", m_nCurrentMode);
	}else{
		m_nCurrentMode= requested_mode;
//		Log(ENG_LOG_INFO, "impostato il CurrentMode a (%d)", m_nCurrentMode);
	}
	switch(m_nCurrentMode)
	{
		case MODE_BROWSER:
			m_nRow = m_cfg_status.GetInt(CFG_STATUS_BROWSER_ROW);
			m_nCol= m_cfg_status.GetInt(CFG_STATUS_BROWSER_COL);
			break;
		case MODE_VIDEOWALL:
			m_nRow = m_cfg_status.GetInt(CFG_STATUS_VW_ROW);
			m_nCol= m_cfg_status.GetInt(CFG_STATUS_VW_COL);
			break;
		case MODE_QUAD:
		default:
			m_nRow = m_cfg_status.GetInt(CFG_STATUS_ROW);
			m_nCol= m_cfg_status.GetInt(CFG_STATUS_COL);
			break;
	}

	Log(ENG_LOG_DEBUG, "Ripristinato lo stato %d dal file %s", m_nCurrentMode, m_sFileStatus.c_str() );
	return true;
}



/*
*	non blocca i thread
*/
bool CQuadManager::SaveStatus(std::string sFileStatus)
{
	std::string sFileStatusPath;
	if(sFileStatus.empty())
		sFileStatusPath = m_sFileStatus;
	else
		sFileStatusPath = sFileStatus;
	m_cfg_status.SetInt(CFG_STATUS_MODE, m_nCurrentMode);
	switch(m_nCurrentMode)
	{
		case MODE_BROWSER:
			m_cfg_status.SetInt(CFG_STATUS_BROWSER_ROW, m_nRow);
			m_cfg_status.SetInt(CFG_STATUS_BROWSER_COL, m_nCol);
			break;
		case MODE_VIDEOWALL:
			m_cfg_status.SetInt(CFG_STATUS_VW_ROW, m_nRow);
			m_cfg_status.SetInt(CFG_STATUS_VW_COL, m_nCol);
			break;
		case MODE_QUAD:
			m_cfg_status.SetInt(CFG_STATUS_ROW, m_nRow);
			m_cfg_status.SetInt(CFG_STATUS_COL, m_nCol);
			break;
		default:
			break;
	}
	if(!m_sFileStatus.empty())
		return m_cfg_status.WriteFile(sFileStatusPath.c_str());
	return true;
}

void CQuadManager::GetViewersSnapshot(){
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::GetViewersSnapshot");
	bool ok=false;
	if((m_nCurrentMode == MODE_BROWSER)||
		(m_nCurrentMode == MODE_DESKTOP)||
		(m_nCurrentMode == MODE_DESKEXTEND))
		ok=true;
	if(!ok)
		return;
	time_t now = time(NULL);
	if(now < (m_timeLastSnapshot + g_config.m_nScreenshotFreq))
		return;
	m_timeLastSnapshot = time(NULL);

	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	for (int i=0; i<m_nNumViewers; i++){
		if (m_pViewerArray[i] != NULL){
			if (!(m_pViewerArray[i]->RequestSnapshot())){
				Log(ENG_LOG_WARNING, "Impossibile fare RequestSnapshot del viewer %d", i);
			}
		}
	}

	pthread_mutex_unlock(&m_mutex);
}

void CQuadManager::CheckViewersStatus(){
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckViewersStatus <--");
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);


	for (int i=0; i<m_nNumViewers; i++){
		if (m_pViewerArray[i] != NULL){
			if (!(m_pViewerArray[i]->RespawnViewer())){
				Log(ENG_LOG_WARNING, "Impossibile fare respawn del viewer %d", i);
			}
		}
	}
	pthread_mutex_unlock(&m_mutex);
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckViewersStatus -->");

}
void CQuadManager::CheckDesktopSenderStatus(){
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckDesktopSenderStatus <--");
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if ((m_pDesktopSender != NULL) && (m_pDesktopSender->IsIdle() == false)){
		if (!(m_pDesktopSender->RespawnDesktopSender())){
			Log(ENG_LOG_WARNING, "Impossibile fare respawn del desktop sender");
		}
	}
	pthread_mutex_unlock(&m_mutex);
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckDesktopSenderStatus -->");

}
void CQuadManager::CheckDiskSpace(){
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckDiskSpace <--");

	DWORD SectorsPerCluster=0;
	DWORD BytesPerSector=0;
	DWORD NumberOfFreeClusters=0;
	DWORD TotalNumberOfClusters=0;
	double FreeSpacePercent;

	int drvNbr = PathGetDriveNumber(g_config.m_sHomeDir.c_str());
	if (drvNbr == -1){   // fn returns -1 on error
		Log(ENG_LOG_ERR, "CQuadManager::CheckDiskSpace error: PathGetDriveNumber [%s] failed", g_config.m_sHomeDir.c_str());
		return;
	}
	char drv[4] = {};   // temp buffer for root 

	// Turn drive number into root      http://msdn.microsoft.com/en-us/library/bb773567(v=vs.85)
	PathBuildRoot(drv, drvNbr);
	if (strlen(drv) == 0){ 
		Log(ENG_LOG_ERR, "CQuadManager::CheckDiskSpace error: PathBuildRoot [%s] failed", g_config.m_sHomeDir.c_str());
		return;
	}
	
	if( GetDiskFreeSpace( drv, &SectorsPerCluster, &BytesPerSector, &NumberOfFreeClusters, &TotalNumberOfClusters) ){
		if((double)TotalNumberOfClusters > 0){
			FreeSpacePercent=((double)(NumberOfFreeClusters) * 100.0) / ((double)TotalNumberOfClusters);
			g_config.m_fFreeDiskSpace = FreeSpacePercent;
			Log(ENG_LOG_DEBUG, "CQuadManager::CheckDiskSpace: %f", g_config.m_fFreeDiskSpace);
		}
	}else{ 
		Log(ENG_LOG_ERR, "CQuadManager::CheckDiskSpace error: GetDiskFreeSpace [%s] failed [ret=0x%X]", g_config.m_sHomeDir.c_str(), GetLastError());
		return;
	}
	
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckDiskSpace -->");

}
void CQuadManager::CheckCpuUsage(){
    g_config.m_fCpuUsage = (double) (GetCPULoad() * 100.0);

	Log(ENG_LOG_DEBUG, "CQuadManager::CheckCpuUsage: %f", g_config.m_fCpuUsage);
}

void CQuadManager::CheckMemoryUsage(){
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckMemoryUsage <--");


	MEMORYSTATUSEX memInfo;
	memInfo.dwLength = sizeof(MEMORYSTATUSEX);
	GlobalMemoryStatusEx(&memInfo);
	
	if( GlobalMemoryStatusEx(&memInfo) ){
		g_config.m_fMemoryUsage = (double) memInfo.dwMemoryLoad;
		Log(ENG_LOG_DEBUG, "CQuadManager::CheckMemoryUsage: %f", g_config.m_fMemoryUsage);
	}else{ 
		Log(ENG_LOG_ERR, "CQuadManager::CheckMemoryUsage error: GlobalMemoryStatusEx failed [ret=0x%X]", GetLastError());
		return;
	}
	
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckMemoryUsage -->");

}


void CQuadManager::CheckDesktopRecorderStatus(){
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckDesktopRecorderStatus <--");
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if ((m_pDesktopRecorder != NULL) && (m_pDesktopRecorder->IsIdle() == false)){
		if (!(m_pDesktopRecorder->RespawnDesktopRecorder())){
			Log(ENG_LOG_WARNING, "Impossibile fare respawn del desktop recorder");
		}
	}
	pthread_mutex_unlock(&m_mutex);
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckDesktopRecorderStatus -->");

}
void CQuadManager::CheckRepeatersStatus(){
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckRepeatersStatus <--");
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if(m_pUdpStreamRepeaterArray){
		for (int i=0; i<MAX_NUM_REPEATERS; i++){
			if ((m_pUdpStreamRepeaterArray[i] != NULL) && (m_pUdpStreamRepeaterArray[i]->IsFree() == false)){
				if (!(m_pUdpStreamRepeaterArray[i]->RespawnStreamRepeater())){
					Log(ENG_LOG_WARNING, "Impossibile fare respawn del repeater %d", i);
				}
			}
		}
	}
	pthread_mutex_unlock(&m_mutex);
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckRepeatersStatus -->");

}



void CQuadManager::CheckUnitinfoNotifiersStatus(){
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckUnitinfoNotifiersStatus <--");
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if(m_pUnitinfoNotifierArray){
		for (int i=0; i<MAX_NUM_NOTIFIERS; i++){
			if ((m_pUdpStreamRepeaterArray[i] != NULL) && (m_pUnitinfoNotifierArray[i]->IsFree() == false)){
				if (!(m_pUnitinfoNotifierArray[i]->RespawnUnitinfoNotifier())){
					Log(ENG_LOG_WARNING, "Impossibile fare respawn del notifier %d", i);
				}
			}
		}
	}
	pthread_mutex_unlock(&m_mutex);
	Log(ENG_LOG_DEBUG_PARANOIC, "CQuadManager::CheckUnitinfoNotifiersStatus -->");

}

std::string CQuadManager::toHexEscape(char val) {
	char str[7];
	memset(str, 0x00, sizeof(str));
	sprintf(str, "%%%X", val&0x0FF);
	string buf = std::string(str);
	delete[] str;
	return buf;
}

char CQuadManager::fromHexEscape(const char* aString) {
	unsigned int res = 0;
	sscanf(aString, "%X", &res);
	return static_cast<char>(res);
}

std::string CQuadManager::Escape(std::string aString) {
	if(aString=="")
		return "";
	string prima = aString;
	string dopo = "";
	for(int i=0; i< prima.length(); i++)
	{
		dopo += toHexEscape(prima[i]);

	}
	return dopo;
}

//static struct mg_context * web_InitContext()
struct mg_context * CQuadManager::web_InitContext()
{
	if (g_config.m_nWebPort <= 0) {
		g_logger.Log(ENG_LOG_ERR, "web_InitContext: Inizializzazione WebContext saltata");
		return NULL;
	}
	char *options[MAX_WEB_OPTIONS];
	options[0] = NULL;
	char bindparam[50];
	memset(bindparam, 0x00, sizeof(bindparam));
	if (g_config.m_sQuadAddress.empty()) {
//		sprintf(bindparam, "%d", g_config.m_nWebPort);
		sprintf(bindparam, "%d%s", g_config.m_nWebPort, (g_config.m_bWebSSL?"s":""));
		g_logger.Log(ENG_LOG_INFO, "web_InitContext: Inizializzazione WebContext in http%s su tutti gli ip disponibili", (g_config.m_bWebSSL?"s":""));
	}else if ( g_config.m_sQuadAddress.compare( std::string ( "localhost" ) ) == 0 ){
		sprintf(bindparam, "127.0.0.1:%d%s", g_config.m_nWebPort, (g_config.m_bWebSSL?"s":""));
		g_config.m_sQuadAddress = "127.0.0.1";
		g_logger.Log(ENG_LOG_INFO, "web_InitContext: Inizializzazione WebContext in http%s per localhost", (g_config.m_bWebSSL?"s":""));
	}else{
		sprintf(bindparam, "%s:%d%s", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort, (g_config.m_bWebSSL?"s":""));
		g_logger.Log(ENG_LOG_INFO, "web_InitContext: Inizializzazione WebContext su http%s://%s:%d/", (g_config.m_bWebSSL?"s":""), g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort);
	}

	char optionValue[200];
	memset(optionValue, 0x00, sizeof(optionValue));

	if(!g_config.m_sPhpPath.empty())
	{
		set_option(options, "cgi_interpreter", g_config.m_sPhpPath.c_str());
		set_option(options, "cgi_pattern", "**.cgi$|**.htm$|**.php$");//Mongoose ver. 3.7 (permette di limitare l'interprete a specifiche directory; es. "/cgi-bin/**.cgi")
	}
	if(!g_config.m_sWebRoot.empty())
	{
		set_option(options, "document_root", g_config.m_sWebRoot.c_str());
	}

	if(g_config.m_bWebSSL){
	//	set_option(options, "ssl_certificate", "c:/prd/quad2/bin/localhost.server.pem");
	//	set_option(options, "ssl_certificate", "c:/prd/quad2/bin/ssl.pem");
		memset(optionValue, 0x00, sizeof(optionValue));
		sprintf(optionValue, "%s%sweb.server.pem", g_config.m_sHomeDir.c_str(), BIN_SUBDIR);
		set_option(options, "ssl_certificate", optionValue);
	}
	
	if(g_config.m_bIsDebug)
	{
		set_option(options, "enable_directory_listing", "yes");
		memset(optionValue, 0x00, sizeof(optionValue));
		sprintf(optionValue, "%s%smongoose-access.log", g_config.m_sHomeDir.c_str(), LOG_SUBDIR);
		set_option(options, "access_log_file", optionValue);
		memset(optionValue, 0x00, sizeof(optionValue));
		sprintf(optionValue, "%s%smongoose-error.log", g_config.m_sHomeDir.c_str(), LOG_SUBDIR);
		set_option(options, "error_log_file", optionValue);
	}


//	set_option(ctx, "listening_ports", "localhost:8081"); //NOT OK
//	set_option(ctx, "listening_ports", "127.0.0.1:8081"); //OK
	set_option(options, "listening_ports", bindparam);
	set_option(options, "num_threads", "15");
	set_option(options, "extra_mime_types", "m3u8=application/x-mpegURL");

/*
  "C", "cgi_pattern", "**.cgi$|**.pl$|**.php$",
  "E", "cgi_environment", NULL,
  "G", "put_delete_auth_file", NULL,
  "I", "cgi_interpreter", NULL,
  "P", "protect_uri", NULL,
  "R", "authentication_domain", "mydomain.com",
  "S", "ssi_pattern", "**.shtml$|**.shtm$",
  "T", "throttle", NULL,
  "a", "access_log_file", NULL,
  "d", "enable_directory_listing", "yes",
  "e", "error_log_file", NULL,
  "g", "global_auth_file", NULL,
  "i", "index_files", "index.html,index.htm,index.cgi,index.shtml,index.php",
  "k", "enable_keep_alive", "no",
  "l", "access_control_list", NULL,
  "m", "extra_mime_types", NULL,
  "p", "listening_ports", "8080",
  "r", "document_root",  ".",
  "s", "ssl_certificate", NULL,
  "t", "num_threads", "20",
  "u", "run_as_user", NULL,
  "w", "url_rewrite_patterns", NULL,
  "x", "hide_files_patterns", NULL,*/


    struct mg_context *ctx;
	ctx = mg_start(&web_manager_callback, this, (const char **) options); //Mongoose ver. 3.7
	for (int i = 0; options[i] != NULL; i++) {
		free(options[i]);
	}
	if(ctx == NULL) {
		g_logger.Log(ENG_LOG_ERR, "CQuadManager.web_InitContext - ERRORE: WebContext non inizializzato");
		return NULL;
	}
	g_logger.Log(ENG_LOG_INFO, "WebContext inizializzato su %s (mg_version:%s)", bindparam, mg_version());

	return ctx;
}

void CQuadManager::web_show_xml_cmd_response(struct mg_connection *conn, std::string command, std::string result, std::string error, bool addUnitinfo)
{
    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "Content-Type: text/xml\r\n");
	mg_printf(conn, "Cache: no-cache\r\n");
	mg_printf(conn, "Connection: close\r\n\r\n");
    mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n");
	mg_printf(conn, "<unit>\r\n");
	mg_printf(conn, "<command>%s</command>\r\n", command.c_str());
	mg_printf(conn, "<cmd_result>%s</cmd_result>\r\n", result.c_str());
	mg_printf(conn, "<result>%s</result>\r\n", result.c_str());
	mg_printf(conn, "<error>%s</error>\r\n", error.c_str());
	if(addUnitinfo){
		std::string xml = LoadUnitinfo(GetUrlBase());
		mg_write(conn, xml.c_str(), xml.size());
	}
	mg_printf(conn, "</unit>\r\n");
	return;
}


void CQuadManager::web_show_404(struct mg_connection *conn, const struct mg_request_info *request_info, void *user_data)
{
	g_logger.Log(ENG_LOG_WARNING, "[web_show_404] received unmanaged call [%s] [from %s] - %s - %s", request_info->request_method, ip_to_string(request_info->remote_ip).c_str(), request_info->uri, request_info->query_string);
    mg_printf(conn, "%s", "HTTP/1.1 404 Not Found\r\n");
    mg_printf(conn, "%s", "Content-Type: text/plain\r\n\r\n");
    mg_printf(conn, "%s", "Error 404: Not Found ");
    mg_printf(conn, "%s", "Page not found");
	return;
}

void CQuadManager::web_manage_reboot_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	std::string sRebootEXE = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_REBOOT);
	Log(ENG_LOG_WARNING, "Ricevuta una richiesta di reboot da: %s", ip_to_string(request_info->remote_ip).c_str() );
	Log(ENG_LOG_DEBUG, "Eseguito %s", sRebootEXE.c_str());
	int retcode = system(sRebootEXE.c_str());

	if (retcode != 0){
		std::string error_msg = "codice di errore " +  CStringUtil::to_string(errno);
		Log(ENG_LOG_WARNING, "Ricevuta una richiesta di reboot: %s", error_msg.c_str() );
		web_show_xml_cmd_response(conn, "reboot", "0", error_msg.c_str(), false);
		return;
	}
	Log(ENG_LOG_WARNING, "Reboot completato");
	web_show_xml_cmd_response(conn, "reboot", "1", "");
	return;
}

void CQuadManager::web_manage_restart_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	Log(ENG_LOG_WARNING, "Ricevuta una richiesta di restart da: %s", ip_to_string(request_info->remote_ip).c_str() );
	SetNeedRestart();
	Log(ENG_LOG_WARNING, "Comandata una restart");		
	web_show_xml_cmd_response(conn, "restart", "1", "");
	return;





	std::string sRestartEXE = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_RESTART);
	HINSTANCE hInstance = ShellExecute( NULL, "open", sRestartEXE.c_str(), NULL, NULL, SW_SHOWMINIMIZED );
	if((int)hInstance < 32 ){
//		ERROR_FILE_NOT_FOUND
		std::string error_msg = "codice di errore " +  CStringUtil::to_string((int)hInstance);
		Log(ENG_LOG_WARNING, "Ricevuta una richiesta di restart: %s", error_msg.c_str() );
		web_show_xml_cmd_response(conn, "restart", "0", error_msg.c_str(), false);
		return;
	}

	g_logger.Log(ENG_LOG_WARNING, "Eseguito %s", sRestartEXE.c_str());
	web_show_xml_cmd_response(conn, "restart", "1", "");

/*
	int retcode = system(sRestartEXE.c_str());
	if (retcode != 0){
		std::string error_msg = "codice di errore " +  to_string(retcode);
		Log(ENG_LOG_WARNING, "Ricevuta una richiesta di restart: %s", error_msg.c_str() );
		goto send_answer;
	}
*/
/*
	//lo _spawnl, a differenza del comando system, permette di avviare un processo asincrono
	int pid = _spawnl (_P_NOWAIT, sRestartEXE.c_str(), NULL);
	if (pid == -1){
		std::string error_msg = "codice di errore " +  to_string(errno);
		Log(ENG_LOG_WARNING, "Ricevuta una richiesta di restart: %s", error_msg.c_str() );
		goto send_answer;
	}
*/
}

void CQuadManager::web_manage_exit_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	int nTimeExit;
	char value[128];
	if(request_info->query_string)
	{
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "value", value, sizeof(value)) == -1)
			web_show_xml_cmd_response(conn, "exit", "0", "value parameter not found", false);
		else{
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di exit" );
			try
			{
				nTimeExit = atoi(value);
				if (nTimeExit == -1) {
					//il valore -1 forza l'azione
				}else{
					int nTimeNow  = (int) (time(NULL));
					if (nTimeExit + 120 < nTimeNow){
						//se il comando e' piu' vecchio di 2 minuti
						Log(ENG_LOG_WARNING, "comando di exit scaduto");
						web_show_xml_cmd_response(conn, "exit", "0", "comando di exit scaduto", false);
						return;
					}
				}
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di exit da: %s", ip_to_string(request_info->remote_ip).c_str() );
				SetNeedStop();
				Log(ENG_LOG_WARNING, "Comandata una exit");		
				web_show_xml_cmd_response(conn, "exit", "1", "");
				return;
			}
			catch(...)
			{
				web_show_xml_cmd_response(conn, "exit", "0", "exception on value atoi", false);
				Log(ENG_LOG_WARNING, "Eccezione in atoi(%s)", value );
			}
		}
	}
	else
		web_show_xml_cmd_response(conn, "exit", "0", "none parameter found", false);
	return;
}

void CQuadManager::web_manage_check_update_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	int nTimeExit;
	char value[128];
	if(request_info->query_string)
	{
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "value", value, sizeof(value)) == -1)
			web_show_xml_cmd_response(conn, "check_update", "0", "value parameter not found", false);
		else{
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di check_update" );
			try
			{
				nTimeExit = atoi(value);
				if (nTimeExit == -1) {
					//il valore -1 forza l'azione
				}else{
					int nTimeNow  = (int) (time(NULL));
					if (nTimeExit + 120 < nTimeNow){
						//se il comando e' piu' vecchio di 2 minuti
						Log(ENG_LOG_WARNING, "comando di check_update scaduto");
						web_show_xml_cmd_response(conn, "check_update", "0", "comando di check_update scaduto", false);
						return;
					}
				}
				Log(ENG_LOG_WARNING, "Eseguo %s", g_config.m_sCheckUpdatePath.c_str());
/*
				std::string sCheckUpdateEXE = std::string("start ") + g_config.m_sCheckUpdatePath;  
				int retcode = system(sCheckUpdateEXE.c_str());
				if (retcode != 0){
					std::string error_msg = "codice di errore " +  to_string(retcode);
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di check_update: %s", error_msg.c_str() );
					goto send_answer;
				}
*/
				HINSTANCE hInstance = ShellExecute( NULL, "open", g_config.m_sCheckUpdatePath.c_str(), NULL, NULL, SW_SHOWNORMAL );
				if((int)hInstance < 32 ){
					std::string error_msg = "codice di errore " +  CStringUtil::to_string((int)hInstance);
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di check_update [%s]: %s", g_config.m_sCheckUpdatePath.c_str(), error_msg.c_str() );
					web_show_xml_cmd_response(conn, "check_update", "0", error_msg.c_str(), false);
					return;
				}
				Log(ENG_LOG_DEBUG, "Richiesta di check_update eseguita" );
				web_show_xml_cmd_response(conn, "check_update", "1", "");
				return;
			}
			catch(...)
			{
				web_show_xml_cmd_response(conn, "check_update", "0", "exception on value atoi", false);
				Log(ENG_LOG_WARNING, "Eccezione in atoi(%s)", value );
			}
		}
	}
	else
		web_show_xml_cmd_response(conn, "check_update", "0", "none parameter found", false);
	return;
}

void CQuadManager::web_manage_viewerinfo_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	std::string sUrlBase = GetUrlBase();
	string sViewer_id;
	int nViewer_id;
	string sType;
	std::string spaces = "\t";

	if(request_info->query_string)
	{
		try{

			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di viewerinfo senza il parametro 'viewer_id'");
				web_show_xml_cmd_response(conn, "viewerinfo", "0", "Specificare viewer_id", false);
				return;
			}
			nViewer_id = atoi(sViewer_id.c_str());

			sType = web_get_param(request_info, "type");
			if ( sType.empty() ) {
				sType = "xml";
			}
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_viewerinfo_request");
			web_show_xml_cmd_response(conn, "viewerinfo", "0", "Errore in <viewerinfo>", false);
			return;
		}
		try
		{
			
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di viewerinfo per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "viewerinfo", "0", "Viewer_id inesistente", false);
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			if(sType == "json"){
				mg_printf(conn, "HTTP/1.1 200 OK\r\n");
				mg_printf(conn, "Content-Type: application/json\r\n");
				mg_printf(conn, "Cache: no-cache\r\n");
				mg_printf(conn, "Connection: close\r\n\r\n");
				mg_printf(conn, "{\r\n");
				mg_printf(conn, "\"modulelist\":");
				mg_printf(conn, " [ \r\n");

				PrintJsoninfoModuleViewer(conn, nViewer_id, m_pViewerArray[nViewer_id], sUrlBase);

				mg_printf(conn, "\r\n ] \r\n");
				mg_printf(conn, "}\r\n");

			}else{
				mg_printf(conn, "HTTP/1.1 200 OK\r\n");
				mg_printf(conn, "Connection: close\r\n");
				mg_printf(conn, "Content-Type: text/xml\r\n");
				mg_printf(conn, "Cache: no-cache\r\n\r\n");
				mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n");
				PrintUnitinfoModuleViewer(conn, nViewer_id, m_pViewerArray[nViewer_id], spaces, sUrlBase, true);
			}

			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_viewerinfo_request");
			web_show_xml_cmd_response(conn, "viewerinfo", "0", "Errore in <viewerinfo>", false);
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "viewerinfo", "0", "none parameter found", false);
}


void CQuadManager::web_manage_info_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	std::string sUrlBase = GetUrlBase();
    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
	mg_printf(conn, "Connection: close\r\n");
    mg_printf(conn, "Content-Type: text/xml\r\n");
	mg_printf(conn, "Cache: no-cache\r\n\r\n");
    mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n");
	mg_printf(conn, "<unit ");
	mg_printf(conn, "type=\"quad\" ");
	mg_printf(conn, "agent=\"%s\" ", APPLICATION_NAME);
	mg_printf(conn, "version=\"%s\" ", m_sAgentVersion.c_str());
	mg_printf(conn, "protocol=\"%s\" ", PROTOCOL);
	mg_printf(conn, "uptime=\"%d\" ", GetUptime());

	char host[1025];
	const char *host_header;
	if ((host_header = mg_get_header(conn, "Host")) == NULL || sscanf(host_header, "%1024[^:]", host) == 0) {
		mg_printf(conn, "address=\"%s\" ", g_config.m_sQuadAddress.c_str());
	}else{
		mg_printf(conn, "address=\"%s\" ", host);
	}
//	mg_printf(conn, "address=\"%s\" ", g_config.m_sQuadAddress.c_str());

	mg_printf(conn, "port=\"%d\" ", g_config.m_nWebPort);
	if(m_nCurrentMode == MODE_QUAD)
	{
		mg_printf(conn, "mode=\"quad\" ");
	}
	else if(m_nCurrentMode == MODE_BROWSER)
	{
		mg_printf(conn, "mode=\"browser\" ");
	}
	else if(m_nCurrentMode == MODE_VIDEOWALL)
	{
		mg_printf(conn, "mode=\"videowall\" ");
	}
	else if(m_nCurrentMode == MODE_FREESTANDING)
	{
		mg_printf(conn, "mode=\"freestanding\" ");
	}
	else if(m_nCurrentMode == MODE_DESKTOP)
	{
		mg_printf(conn, "mode=\"desktop\" ");
	}
	else if(m_nCurrentMode == MODE_ALARM)
	{
		mg_printf(conn, "mode=\"alarm\" ");
	}
	if(g_config.m_monitor_info.valid){
		mg_printf(conn, "physical_screen_width=\"%d\" ", g_config.m_monitor_info.physicalWidth);
		mg_printf(conn, "physical_screen_height=\"%d\" ", g_config.m_monitor_info.physicalHeight);
		mg_printf(conn, "screen_width=\"%d\" ", g_config.m_monitor_info.logicalWidth);
		mg_printf(conn, "screen_height=\"%d\" ", g_config.m_monitor_info.logicalHeight);
		mg_printf(conn, "screen_colordepth=\"%d\" ", g_config.m_monitor_info.bitPerPixel);
		mg_printf(conn, "screen_refreshrate=\"%d\" ", g_config.m_monitor_info.screenFrequency);
		mg_printf(conn, "screen_orientation=\"%s\" ", g_config.m_monitor_info.aspect.c_str());
		mg_printf(conn, "screen_scaling=\"%d\" ", g_config.m_monitor_info.zoomScaling);
	}else{
		mg_printf(conn, "screen_width=\"%d\" ", m_nScreenWidth);
		mg_printf(conn, "screen_height=\"%d\" ", m_nScreenHeight);
		mg_printf(conn, "screen_colordepth=\"%d\" ", m_nScreenColordept);
		mg_printf(conn, "screen_refreshrate=\"%d\" ", m_nScreenRefreshrate);
	}
	mg_printf(conn, "rows=\"%d\" ", m_nRow);
	mg_printf(conn, "cols=\"%d\" ", m_nCol);


	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
	
	if (m_pViewerArray != NULL){
		std::string tlclist = "";
		for (int i=0 ; i<m_nNumViewers ; i++) {
			if ((m_pViewerArray[i] != NULL)&&( !m_pViewerArray[i]->GetCTel().empty() )){
				if(!tlclist.empty())
					tlclist += std::string(",");
				tlclist += m_pViewerArray[i]->GetCTel();
			}
		}
		mg_printf(conn, "tlclist=\"%s\" ", tlclist.c_str());
		mg_printf(conn, ">\r\n");

		
		for (int i=0 ; i<m_nNumViewers ; i++) {
			
			if((m_pViewerArray[i] != NULL)&&(!m_pViewerArray[i]->IsPaused())){
				PrintInfoModuleViewer(conn, i, m_pViewerArray[i], "\t", sUrlBase);
			}
		}
	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);
	

	mg_printf(conn, "</unit>\r\n");
}
std::string CQuadManager::GetUrlBase(){
	std::string ret = g_config.m_sWebBase + std::string("/");
	return ret;
	ostringstream os1; 
	os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/"; 
	return os1.str();
}
void CQuadManager::web_manage_commandinfo_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
	mg_printf(conn, "Connection: close\r\n");
    mg_printf(conn, "Content-Type: text/xml\r\n");
	mg_printf(conn, "Cache: no-cache\r\n\r\n");
    mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
	mg_printf(conn, "<commands>\r\n");

	std::string sUrlBase = GetUrlBase();
	mg_printf(conn, "<exit>%s%s%d</exit>\r\n", sUrlBase.c_str(), "exit?value=", (int)(time(NULL)));
	mg_printf(conn, "<check_update>%s%s%d</check_update>\r\n", sUrlBase.c_str(), "check_update?value=", (int)(time(NULL)));
	mg_printf(conn, "<reboot>%s%s</reboot>\r\n", sUrlBase.c_str(), "reboot");
	mg_printf(conn, "<restart>%s%s</restart>\r\n", sUrlBase.c_str(), "restart");
	mg_printf(conn, "<safetyconf>%s%s</safetyconf>\r\n", sUrlBase.c_str(), "safetyconf");
	if(m_nCurrentMode != MODE_QUAD)
	{
		mg_printf(conn, "<start_quad>%s%s</start_quad>\r\n", sUrlBase.c_str(), "start_quad");
	}
	mg_printf(conn, "<start_browser>%s%s</start_browser>\r\n", sUrlBase.c_str(), "start_browser?url=&amp;URL&amp;refresh=&amp;REFRESH_INTERVAL&amp;type=&amp;TYPE, dati POST in POST");
	mg_printf(conn, "<start_vw>%s%s</start_vw>\r\n", sUrlBase.c_str(), "start_vw?codec=&amp;CODEC&amp;rtsp_url=&amp;RTSP_URL&amp;media=&amp;MEDIA&amp;videoaddr=&amp;VIDEOADDR&amp;videoport=&amp;VIDEOPORT&amp;tunnel_url=&amp;TUNNEL_URL&amp;jpg_url=&amp;JPG_URL&amp;live_url=&amp;LIVE_URL&amp;url=&amp;URL&amp;refresh=&amp;REFRESH_INTERVAL&amp;c_tel=&amp;C_TEL&amp;label=&amp;LABEL&amp;border_color=&amp;BORDER_COLOR&amp;border_size=&amp;BORDER_SIZE&amp;rows=&amp;ROWS&amp;cols=&amp;COLS&amp;row=&amp;ROW&amp;col=&amp;COL&amp;videowall_id=&amp;VIDEOWALL_ID");
	if(m_nCurrentMode != MODE_DESKTOP)
	{
		mg_printf(conn, "<start_desktop>%s%s</start_desktop>\r\n", sUrlBase.c_str(), "start_desktop");
	}
	if(m_nCurrentMode != MODE_FREESTANDING)
	{
		mg_printf(conn, "<start_fs>%s%s</start_fs>\r\n", sUrlBase.c_str(), "start_fs");
	}
	if(m_nCurrentMode == MODE_QUAD)
	{
		mg_printf(conn, "<configure>%s%s</configure>\r\n", sUrlBase.c_str(), "configure?row=&amp;ROW&amp;col=&amp;COL");
		mg_printf(conn, "<viewer_address>%s</viewer_address>", m_sViewerAddress.c_str());
		mg_printf(conn, "<accepted_codecs>\r\n");
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_H264);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_H265);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_MJPEG_RTSP);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_MP4);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_MP4CS);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_MP1);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_JPG);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_RTP_URL);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_UDP_MULTICAST);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_WEB_URL);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_WEB_IMG);
		mg_printf(conn, "</accepted_codecs>\r\n");

		string sViewerId = string("viewer_id=&amp;VIEWER_ID");
		mg_printf(conn, "<connect>%s%s%s%s</connect>\r\n", sUrlBase.c_str(), "connect?", sViewerId.c_str(), "&amp;codec=&amp;CODEC&amp;rtsp_url=&amp;RTSP_URL&amp;media=&amp;MEDIA&amp;videoaddr=&amp;VIDEOADDR&amp;videoport=&amp;VIDEOPORT&amp;tunnel_url=&amp;TUNNEL_URL&amp;jpg_url=&amp;JPG_URL&amp;live_url=&amp;LIVE_URL&amp;url=&amp;URL&amp;refresh=&amp;REFRESH_INTERVAL&amp;c_tel=&amp;C_TEL&amp;label=&amp;LABEL&amp;border_color=&amp;BORDER_COLOR&amp;border_size=&amp;BORDER_SIZE&amp;rows=&amp;ROWS&amp;cols=&amp;COLS&amp;row=&amp;ROW&amp;col=&amp;COL&amp;videowall_id=&amp;VIDEOWALL_ID");
	
		mg_printf(conn, "<disconnect>%s%s%s</disconnect>\r\n", sUrlBase.c_str(), "disconnect?", sViewerId.c_str());
		mg_printf(conn, "<killdecoder>%s%s%s</killdecoder>\r\n", sUrlBase.c_str(), "killdecoder?", sViewerId.c_str());
		mg_printf(conn, "<zoom>%s%s%s%s</zoom>\r\n", sUrlBase.c_str(), "zoom?", sViewerId.c_str(), "&amp;factor=&amp;FACTOR");
		mg_printf(conn, "<setlabel>%s%s%s%s</setlabel>\r\n", sUrlBase.c_str(), "setlabel?", sViewerId.c_str(), "&amp;label=&amp;LABEL");
		mg_printf(conn, "<magnify>%s%s%s%s</magnify>\r\n", sUrlBase.c_str(), "magnify?", sViewerId.c_str(), "&amp;rows=&amp;ROWS&amp;cols=&amp;COLS&amp;row=&amp;ROW&amp;col=&amp;COL");

	}
	else if(m_nCurrentMode == MODE_BROWSER)
	{
		mg_printf(conn, "<stop_browser>%s%s</stop_browser>\r\n", sUrlBase.c_str(), "stop_browser");
		mg_printf(conn, "<browser_shot>%s%s</browser_shot>\r\n", sUrlBase.c_str(), "browser_shot.php");
	}
	else if(m_nCurrentMode == MODE_VIDEOWALL)
	{
		mg_printf(conn, "<accepted_codecs>\r\n");
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_H264);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_H265);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_MJPEG_RTSP);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_MP4);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_MP4CS);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_MP1);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_JPG);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_RTP_URL);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_UDP_MULTICAST);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_WEB_URL);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_WEB_IMG);
		mg_printf(conn, "</accepted_codecs>\r\n");
		mg_printf(conn, "<stop_vw>%s%s</stop_vw>\r\n", sUrlBase.c_str(), "stop_vw");
		mg_printf(conn, "<vw_shot>%s%s</vw_shot>\r\n", sUrlBase.c_str(), "vw_shot.php");
	}
	else if(m_nCurrentMode == MODE_FREESTANDING)
	{
		mg_printf(conn, "<accepted_codecs>\r\n");
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_H264);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_H265);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_MJPEG_RTSP);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_MP4);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_MP4CS);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_MP1);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_JPG);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_RTP_URL);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_UDP_MULTICAST);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_WEB_URL);
		mg_printf(conn, "<codec>%s</codec>\r\n", CODEC_WEB_IMG);
		mg_printf(conn, "</accepted_codecs>\r\n");
		mg_printf(conn, "<stop_fs>%s%s</stop_fs>\r\n", sUrlBase.c_str(), "stop_fs");
	}
	else if(m_nCurrentMode == MODE_DESKTOP)
	{
		mg_printf(conn, "<stop_desktop>%s%s</stop_desktop>\r\n", sUrlBase.c_str(), "stop_desktop");
	}

	mg_printf(conn, "</commands>\r\n");
}

void CQuadManager::web_manage_unitinfo_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	std::string notifyTo = web_get_param(request_info, "notifyTo");
	if(!notifyTo.empty())
	{
		g_config.SetUnitinfoNotifyUrl(notifyTo);
	}
	std::string result = web_get_param(request_info, "result");
	if(result == "json")
	{
		PrintJsoninfo(conn);
		return;
	}
    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "Content-Type: text/xml\r\n");
	mg_printf(conn, "Cache: no-cache\r\n");
	mg_printf(conn, "Connection: close\r\n\r\n");
    mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n");
	mg_printf(conn, "<unit>\r\n");
	std::string xml = GetUnitinfoModule();
	mg_write(conn, xml.c_str(), xml.size());
	mg_printf(conn, "</unit>\r\n");
}
void CQuadManager::web_manage_restore_browser_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	KillBrowsers();

	if(GetCurrentMode() == MODE_BROWSER)
	{
		web_show_xml_cmd_response(conn, "restore_browser", "0", "Applicazione gia' in modalita' browser");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}
	SetPreviousMode(GetCurrentMode());
	SetCurrentMode(MODE_BROWSER);

	//si ammazza il background
	StopBackground();

	m_nRow = 1;
	m_nCol = 1;
	if (!(AllocaBrowserViewer())){
		Log(ENG_LOG_ERR, "Impossibile avviare il browser");
		web_show_xml_cmd_response(conn, "restore_browser", "0", "Impossibile avviare il browser");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}

	if (!(m_pViewerArray[0]->StartBrowser())){
		web_show_xml_cmd_response(conn, "restore_browser", "0", "errore durante l'avvio del browser");
		Log(ENG_LOG_WARNING, "errore nell'avvio del browser");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}

	//si salva lo stato del manager
	//in modo da poter riprendere il tutto se riavvia
	SaveStatus();

	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);

	Log(ENG_LOG_WARNING, "Comandata una restore_browser");		
	web_show_xml_cmd_response(conn, "restore_browser", "1", "");
	return;
}


void CQuadManager::web_manage_start_deskextend_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	std::string method(request_info->request_method);
	std::string postdata="";
	if (method == "POST") {
		try{
			//reading the post data that comes in
			int bytes = 0;
			char buffer[513];
			std::ostringstream os;
			memset(buffer, 0x00, sizeof(buffer));
			while ((bytes = mg_read(conn, buffer, sizeof (buffer)-1)) > 0) {
				os << buffer;
				memset(buffer, 0x00, sizeof(buffer));
				if(bytes < 512)
					break;
			}
			postdata = os.str();
		}catch(...)
		{
			postdata = std::string("");
		}
	}

	std::string sHost = web_get_param_post(request_info, postdata.c_str(), "host");
	if ( sHost.empty() ) {
		Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_deskextend senza il parametro 'host'");
		web_show_xml_cmd_response(conn, "start_deskextend", "0", "Specificare host");
		return;
	}
	g_logger.Log(ENG_LOG_DEBUG, "host = %s", sHost.c_str());

	std::string sPassword = web_get_param_post(request_info, postdata.c_str(), "password");
	g_logger.Log(ENG_LOG_DEBUG, "password = %s", sPassword.c_str());


	std::string sPort = web_get_param_post(request_info, postdata.c_str(), "port");
	g_logger.Log(ENG_LOG_DEBUG, "port = %s", sPort.c_str());
	int nPort = -1;
	try{
		if (sPort.length() > 0)
			nPort = atoi(sPort.c_str());
	}catch(...){nPort = -1;}

	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	bool needToSave=false;
	switch(m_nCurrentMode)
	{
		case MODE_DESKEXTEND:
			break;
		case MODE_ALARM:
			CleanAlarms(); 
			//si prosegue..
		case MODE_VIDEOWALL:
			//si ammazza il background
			StopBackground();
			SetPreviousMode(MODE_UNKNOWN);
			break;
		case MODE_QUAD:
		case MODE_FREESTANDING:
			//si ammazza il background
			StopBackground();
			SetPreviousMode(GetCurrentMode());
			break;
		case MODE_DESKTOP:
			HideTaskbar();
			SetPreviousMode(GetCurrentMode());
			break;
		default:
			break;
	}
	if(GetCurrentMode() != MODE_DESKEXTEND)
	{
		needToSave=true;
		SetCurrentMode(MODE_DESKEXTEND);
	}


	m_nRow = 1;
	m_nCol = 1;
	if (!(AllocaDesktopExtender())){
		Log(ENG_LOG_ERR, "Impossibile avviare il DesktopExtender");
		web_show_xml_cmd_response(conn, "start_deskextend", "0", "Impossibile avviare il Desktop Extender");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}

	if (!(m_pViewerArray[0]->StartDesktopExtender(sHost, nPort, sPassword))){
		web_show_xml_cmd_response(conn, "start_deskextend", "0", "errore durante l'avvio del Desktop Extender");
		Log(ENG_LOG_WARNING, "errore nell'avvio del Desktop Extender");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}

	//si salva lo stato del manager
	//in modo da poter riprendere il tutto se riavvia
	if(needToSave)
		SaveStatus();

	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);

	// si forza la cattura dello snapshot
	m_timeLastSnapshot = 0;
	GetViewersSnapshot();


	Log(ENG_LOG_WARNING, "Comandata una start_deskextend");		
	web_show_xml_cmd_response(conn, "start_deskextend", "1", "");
	return;
}




void CQuadManager::web_manage_start_browser_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if(request_info->query_string)
	{
		std::string sType = web_get_param(request_info, "type");
		if(sType.empty())
			sType = g_config.m_sBrowserType;

		std::string url = web_get_param(request_info, "url");
//		char url[1024];
//		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "url", url, sizeof(url)) == -1){
		if(url.empty()){
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_browser senza 'url' ");
			web_show_xml_cmd_response(conn, "start_browser", "0", "Specificare url");
			return;
		}
		
//		char sRefresh[10];
//		memset(sRefresh, 0x00, sizeof(sRefresh));
		std::string sRefresh = web_get_param(request_info, "refresh");
//		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "refresh", sRefresh, sizeof(sRefresh)) == -1){
		if(sRefresh.empty()){
			Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di start_browser senza 'refresh' ");
		}

		std::string sExtraInfo = web_get_param(request_info, "extra_info");
		if (!sExtraInfo.empty()){
			Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di start_browser con 'extra_info' = %s", sExtraInfo.c_str());
		}

		std::string method(request_info->request_method);
		std::string postdata;
		if (method == "POST") {
			//reading the post data that comes in
			int max_request=150000;
			int bytes = 0;
			char buffer[1000];
			while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
				postdata = postdata.append(buffer, bytes);
				if(postdata.length()>max_request){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_browser con troppi bytes in POST");
					web_show_xml_cmd_response(conn, "start_browser", "0", "troppi bytes in POST");
					return;
				}
			}
		}else{
			char sPostData[1024];
			if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "postdata", sPostData, sizeof(sPostData)) != -1){
				if(strcmp(sPostData, "not present")!=0)
					postdata = string(sPostData);
			}
		}
		if ( !postdata.empty()) {
			Log(ENG_LOG_DEBUG_PARANOIC, "POST <%s> ", postdata.c_str());
		}else{
//			sPostData = pConnection->FindParam("postdata");
		}
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);

		KillBrowsers();
		if(GetCurrentMode() == MODE_DESKTOP)
		{
			HideTaskbar(); //si nasconde la barra di windows
		}

		bool needToSave=false;
		if(GetCurrentMode() != MODE_BROWSER)
		{
			needToSave=true;
			SetPreviousMode(GetCurrentMode());
			SetCurrentMode(MODE_BROWSER);

			//si ammazza il background
			StopBackground();
		}

		m_nRow = 1;
		m_nCol = 1;
		if (!(AllocaBrowserViewer())){
			Log(ENG_LOG_ERR, "Impossibile avviare il browser");
			web_show_xml_cmd_response(conn, "start_browser", "0", "Impossibile avviare il browser");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}


		int nRefresh = -1;
		try{
			if (!sRefresh.empty())
				nRefresh = atoi(sRefresh.c_str());
		}catch(...){
			Log(ENG_LOG_ERR, "Exception on parse refresh param: assumed -1");
			nRefresh = -1;
		}
		if (!(m_pViewerArray[0]->StartBrowser(url, postdata, nRefresh, sType, sExtraInfo))){
			web_show_xml_cmd_response(conn, "start_browser", "0", "errore durante l'avvio del browser");
			Log(ENG_LOG_WARNING, "errore nell'avvio del browser");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

		//si salva lo stato del manager
		//in modo da poter riprendere il tutto se riavvia
		if(needToSave)
			SaveStatus();

		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);

		// si forza la cattura dello snapshot
		m_timeLastSnapshot = 0;
		GetViewersSnapshot();


		Log(ENG_LOG_WARNING, "Comandata una start_browser");		
		web_show_xml_cmd_response(conn, "start_browser", "1", "");
		return;
	}
	else
		web_show_xml_cmd_response(conn, "start_browser", "0", "none parameter found");
	return;
}


void CQuadManager::web_manage_setparam_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if(request_info->query_string)
	{
		bool bSaveParams=false;
		char paramValue[512];
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "viewerLocalhost", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "viewerLocalhost", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [viewerLocalhost=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [viewerLocalhost]", false);
						return;
					}
					g_config.m_bViewerLocalhost = (v==1);
					if(g_config.m_bViewerLocalhost)
						m_sViewerAddress = std::string ( "127.0.0.1" );
					else
						m_sViewerAddress = g_config.m_sQuadAddress;

					Log(ENG_LOG_EMERG, "cambiato parametro [viewerLocalhost=%d]", v);
					bSaveParams=true;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "webSSL", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "webSSL", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [webSSL=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [webSSL]", false);
						return;
					}
					g_config.m_bWebSSL = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [webSSL=%d]", v);
					bSaveParams=true;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "quadSizeW", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
//				if(v>0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "quadSizeW", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [quadSizeW=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [quadSizeW]", false);
						return;
					}
//				}
				g_config.m_nQuadWidth_orig = v;
				Log(ENG_LOG_EMERG, "cambiato parametro [quadSizeW=%d]", v);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "quadSizeH", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
//				if(v>0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "quadSizeH", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [quadSizeH=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [quadSizeH]", false);
						return;
					}
//				}
				g_config.m_nQuadHeight_orig = v;
				Log(ENG_LOG_EMERG, "cambiato parametro [quadSizeH=%d]", v);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "quadColorDepthBit", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if(v>0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "quadColorDepthBit", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [quadColorDepthBit=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [quadColorDepthBit]", false);
						return;
					}
				}
				g_config.m_nQuadColordept = v;
				Log(ENG_LOG_EMERG, "cambiato parametro [quadColorDepthBit=%d]", v);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "quadRefreshRate", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if(v>0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "quadRefreshRate", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [quadRefreshRate=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [quadRefreshRate]", false);
						return;
					}
				}
				g_config.m_nQuadRefreshrate = v;
				Log(ENG_LOG_EMERG, "cambiato parametro [quadRefreshRate=%d]", v);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "offsetX", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
//				if(v>=0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "offsetX", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [offsetX=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [offsetX]", false);
						return;
					}
//				}
				g_config.m_nOffsetX_orig = v;
				Log(ENG_LOG_EMERG, "cambiato parametro [offsetX=%d]", v);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "offsetY", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
//				if(v>=0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "offsetY", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [offsetY=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [offsetY]", false);
						return;
					}
//				}
				g_config.m_nOffsetY_orig = v;
				Log(ENG_LOG_EMERG, "cambiato parametro [offsetY=%d]", v);
				bSaveParams=true;
			}
		}		
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "logLevel", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if(v>0){
					g_config.m_nLogLevel = v;
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "logLevel", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [logLevel=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [logLevel]", false);
						return;
					}
				}
				g_logger.SetLevel(g_config.m_nLogLevel);
				Log(ENG_LOG_EMERG, "cambiato parametro [logLevel=%d]", v);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "hwAcceleration", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if(v>=0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "hwAcceleration", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [hwAcceleration=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [hwAcceleration]", false);
						return;
					}
					g_config.m_iHwAcceleration = v;
					Log(ENG_LOG_EMERG, "cambiato parametro [hwAcceleration=%d]", v);
					bSaveParams=true;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "hwaccel", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 ) {
				if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "hwaccel", paramValue)){
					Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [hwaccel=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
					web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [hwaccel]", false);
					return;
				}
				g_config.m_sHwAccel = std::string(paramValue);
				Log(ENG_LOG_EMERG, "cambiato parametro [hwaccel=%s]", paramValue);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "cgRenderer", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 ) {
				if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "cgRenderer", paramValue)){
					Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [cgRenderer=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
					web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [cgRenderer]", false);
					return;
				}
				g_config.m_sCGRenderer = std::string(paramValue);
				Log(ENG_LOG_EMERG, "cambiato parametro [cgRenderer=%s]", paramValue);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "preferFFViewer", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "preferFFViewer", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [preferFFViewer=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [preferFFViewer]", false);
						return;
					}
					g_config.m_bPreferFFViewer = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [preferFFViewer=%d]", v);
					bSaveParams=true;
				}
			}
		}

		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "changeResolution", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "changeResolution", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [changeResolution=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [changeResolution]", false);
						return;
					}
					g_config.m_bChangeResolution = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [changeResolution=%d]", v);
					bSaveParams=true;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "killBrowser", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "killBrowser", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [killBrowser=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [killBrowser]", false);
						return;
					}
					g_config.m_bKillBrowser = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [killBrowser=%d]", v);
					bSaveParams=true;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "hideTaskBar", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "hideTaskBar", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [hideTaskBar=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [hideTaskBar]", false);
						return;
					}
					g_config.m_bHideTaskBar = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [hideTaskBar=%d]", v);
					bSaveParams=true;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "showBackground", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "showBackground", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [showBackground=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [showBackground]", false);
						return;
					}
					g_config.m_bShowBackground = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [showBackground=%d]", v);
					bSaveParams=true;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "audio", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "audio", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [audio=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [audio]", false);
						return;
					}
					g_config.m_bNoAudio = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [audio=%d]", v);
					bSaveParams=true;
				}
			}
		}

		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "transportProtocol", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 ) {
				if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "transportProtocol", paramValue)){
					Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [transportProtocol=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
					web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [transportProtocol]", false);
					return;
				}
				g_config.m_sTransportProtocol = std::string(paramValue);
				Log(ENG_LOG_EMERG, "cambiato parametro [transportProtocol=%s]", paramValue);
				bSaveParams=true;
			}
		}

		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "lowLatency", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "lowLatency", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [lowLatency=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [lowLatency]", false);
						return;
					}
					g_config.bLowLatency = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [lowLatency=%d]", v);
					bSaveParams=true;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "maxMalfunctions", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if(v>0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "maxMalfunctions", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [maxMalfunctions=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [maxMalfunctions]", false);
						return;
					}
					g_config.m_nMaxMalfunctions =  v;
					Log(ENG_LOG_EMERG, "cambiato parametro [maxMalfunctions=%d]", v);
					bSaveParams=true;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "malfunctionResetTimeout", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if(v>0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "malfunctionResetTimeout", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [malfunctionResetTimeout=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [malfunctionResetTimeout]", false);
						return;
					}
					g_config.m_nMalfunctionResetTimeout =  v;
					Log(ENG_LOG_EMERG, "cambiato parametro [malfunctionResetTimeout=%d]", v);
					bSaveParams=true;
				}
			}
		}

		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "hideLabelOnVideowall", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "hideLabelOnVideowall", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [hideLabelOnVideowall=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [hideLabelOnVideowall]", false);
						return;
					}
					g_config.m_bHideLabelOnVideowall = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [hideLabelOnVideowall=%d]", v);
					bSaveParams=true;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "labelFont", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 ) {
				try{
					int v = atoi(paramValue);
					if(v>=-1){
						if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "labelFont", paramValue)){
							Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [labelFont=%d] in %s", v, g_config.m_sConfigFile.c_str());
							web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [labelFont]", false);
							return;
						}
						g_config.m_iLabelFont = v;
						Log(ENG_LOG_EMERG, "cambiato parametro [labelFont=%d]", v);
						bSaveParams=true;
					}
				}catch(...){
					Log(ENG_LOG_EMERG, "eccezione nel salvataggio del parametro [labelFont=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
					web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [labelFont]", false);
					return;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "labelFontpath", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 ) {
				if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "labelFontpath", paramValue)){
					Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [labelFontpath=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
					web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [labelFontpath]", false);
					return;
				}
				g_config.m_sLabelFontpath = std::string(paramValue);
				Log(ENG_LOG_EMERG, "cambiato parametro [labelFontpath=%s]", paramValue);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "labelPolicy", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if(v>=0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "labelPolicy", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [labelPolicy=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [labelPolicy]", false);
						return;
					}
				}
				g_config.m_iLabelPolicy = v;
				Log(ENG_LOG_EMERG, "cambiato parametro [labelPolicy=%d]", v);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "labelRgb", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_RGB(std::string(paramValue))) {
				if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "labelRgb", paramValue)){
					Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [labelRgb=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
					web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [labelRgb]", false);
					return;
				}
				g_config.m_sLabelRgb = std::string(paramValue);
				Log(ENG_LOG_EMERG, "cambiato parametro [labelRgb=%s]", paramValue);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "labelRgbShadow", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_RGB(std::string(paramValue))) {
				if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "labelRgbShadow", paramValue)){
					Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [labelRgbShadow=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
					web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [labelRgbShadow]", false);
					return;
				}
				g_config.m_sLabelRgbShadow = std::string(paramValue);
				Log(ENG_LOG_EMERG, "cambiato parametro [labelRgbShadow=%s]", paramValue);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "labelRgbBg", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_RGB(std::string(paramValue))) {
				if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "labelRgbBg", paramValue)){
					Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [labelRgbBg=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
					web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [labelRgbBg]", false);
					return;
				}
				g_config.m_sLabelRgbBg = std::string(paramValue);
				Log(ENG_LOG_EMERG, "cambiato parametro [labelRgbBg=%s]", paramValue);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "borderRgb", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_RGB(std::string(paramValue))) {
				if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "borderRgb", paramValue)){
					Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [borderRgb=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
					web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [borderRgb]", false);
					return;
				}
				g_config.m_sBorderRgb = std::string(paramValue);
				Log(ENG_LOG_EMERG, "cambiato parametro [borderRgb=%s]", paramValue);
				bSaveParams=true;
			}
		}

		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "actionSchedulerEnabled", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "actionSchedulerEnabled", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [actionSchedulerEnabled=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [actionSchedulerEnabled]", false);
						return;
					}
					g_config.m_bActionSchedulerEnabled = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [actionSchedulerEnabled=%d]", v);
					bSaveParams=true;
					if(g_config.m_bActionSchedulerEnabled)
						StartActionScheduler();
					else
						StopActionScheduler();
				}
			}
		}

		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "desktopRecorderEnabled", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "desktopRecorderEnabled", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [desktopRecorderEnabled=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [desktopRecorderEnabled]", false);
						return;
					}
					g_config.m_bDesktopRecorderEnabled = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [desktopRecorderEnabled=%d]", v);
					bSaveParams=true;
					if(g_config.m_bDesktopRecorderEnabled)
						StartDesktopRecorder();
					else
						DeleteDesktopRecorder();
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "desktopRecorderFileSecs", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if(v >= 30){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "desktopRecorderFileSecs", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [desktopRecorderFileSecs=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [desktopRecorderFileSecs]", false);
						return;
					}
					g_config.m_nDesktopRecorderFileSecs = v;
					Log(ENG_LOG_EMERG, "cambiato parametro [desktopRecorderFileSecs=%d]", v);
					bSaveParams=true;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "desktopRecorderMaintainHours", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if(v>0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "desktopRecorderMaintainHours", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [desktopRecorderMaintainHours=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [desktopRecorderMaintainHours]", false);
						return;
					}
					g_config.m_nDesktopRecorderMaintainHours = v;
					Log(ENG_LOG_EMERG, "cambiato parametro [desktopRecorderMaintainHours=%d]", v);
					bSaveParams=true;
				}
			}
		}

		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "ctrlManagerEnabled", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "ctrlManagerEnabled", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [ctrlManagerEnabled=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [ctrlManagerEnabled]", false);
						return;
					}
					g_config.m_bCtrlManagerEnabled = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [ctrlManagerEnabled=%d]", v);
					bSaveParams=true;
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "ctrlManagerPort", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if(v>0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "ctrlManagerPort", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [ctrlManagerPort=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [ctrlManagerPort]", false);
						return;
					}
				}
				g_config.m_nCtrlManagerPort = v;
				Log(ENG_LOG_EMERG, "cambiato parametro [ctrlManagerPort=%d]", v);
				bSaveParams=true;
			}
		}

		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "screenshotFreq", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if(v>0){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "screenshotFreq", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [screenshotFreq=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [screenshotFreq]", false);
						return;
					}
					g_config.m_nScreenshotFreq = v;
					Log(ENG_LOG_EMERG, "cambiato parametro [screenshotFreq=%d]", v);
					bSaveParams=true;
				}else{
					Log(ENG_LOG_WARNING, "valore del parametro 'screenshotFreq' non accettabile: [%d]", v);
				}
			}
		}

		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "ctrlAuthType", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==CTRL_AUTH_TYPE_NONE)||(v==CTRL_AUTH_TYPE_LOCAL)||(v==CTRL_AUTH_TYPE_REMOTE)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "ctrlAuthType", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [ctrlAuthType=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [ctrlAuthType]", false);
						return;
					}
					g_config.m_iCtrlAuthType = v;
					Log(ENG_LOG_EMERG, "cambiato parametro [ctrlAuthType=%d]", v);
					bSaveParams=true;
				}else{
					Log(ENG_LOG_WARNING, "valore del parametro 'ctrlAuthType' non accettabile: [%d]", v);
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "ctrlAuthLocalUser", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 ) {
				if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "ctrlAuthLocalUser", paramValue)){
					Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [ctrlAuthLocalUser=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
					web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [ctrlAuthLocalUser]", false);
					return;
				}
				g_config.m_sCtrlAuthLocalUser = std::string(paramValue);
				Log(ENG_LOG_EMERG, "cambiato parametro [ctrlAuthLocalUser=%s]", paramValue);
				bSaveParams=true;
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "ctrlAuthLocalPwd", paramValue, sizeof(paramValue)) != -1){
			char pwd[256];
			memset(pwd, 0x00, sizeof(pwd));
			if(strlen(paramValue)>0)
				CMDLINE_HASH_STRING(0, paramValue, pwd);

			if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "ctrlAuthLocalPwd", pwd)){
				Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [ctrlAuthLocalPwd=%s] in %s", pwd, g_config.m_sConfigFile.c_str());
				web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [ctrlAuthLocalPwd]", false);
				return;
			}
			g_config.m_sCtrlAuthLocalPwd = paramValue;
			Log(ENG_LOG_EMERG, "cambiato parametro [ctrlAuthLocalPwd=%s (%s)]", pwd, paramValue);
			bSaveParams=true;
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "webAddress", paramValue, sizeof(paramValue)) != -1){
			if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "webAddress", paramValue)){
				Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [webAddress=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
				web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [webAddress]", false);
				return;
			}
			Log(ENG_LOG_EMERG, "cambiato parametro [webAddress=%s]", paramValue);
			bSaveParams=true;
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "webPort", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 ) {
				if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "webPort", paramValue)){
					Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [webPort=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
					web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [webPort]", false);
					return;
				}
				Log(ENG_LOG_EMERG, "cambiato parametro [webPort=%s]", paramValue);
				bSaveParams=true;
			}
		}







		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "logoPosition", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v>=0)&&(v<4)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "logoPosition", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [logoPosition=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [logoPosition]", false);
						return;
					}
					g_config.m_iLogoPosition = v;
					Log(ENG_LOG_EMERG, "cambiato parametro [logoPosition=%d]", v);
					bSaveParams=true;
				}else{
					Log(ENG_LOG_WARNING, "valore del parametro 'logoPosition' non accettabile: [%d]", v);
				}
			}
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "logo", paramValue, sizeof(paramValue)) != -1){
			if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "logo", paramValue)){
				Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [logo=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
				web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [logo]", false);
				return;
			}
			g_config.m_sLogoImgName = std::string(paramValue);
			Log(ENG_LOG_EMERG, "cambiato parametro [logo=%s]", paramValue);
			bSaveParams=true;
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "mask", paramValue, sizeof(paramValue)) != -1){
			if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "mask", paramValue)){
				Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [mask=%s] in %s", paramValue, g_config.m_sConfigFile.c_str());
				web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [mask]", false);
				return;
			}
			g_config.m_sMaskImgName = std::string(paramValue);
			Log(ENG_LOG_EMERG, "cambiato parametro [mask=%s]", paramValue);
			bSaveParams=true;
		}
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "showLicenseAlerts", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				if((v==0)||(v==1)){
					if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "showLicenseAlerts", paramValue)){
						Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [showLicenseAlerts=%d] in %s", v, g_config.m_sConfigFile.c_str());
						web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [showLicenseAlerts]", false);
						return;
					}
					g_config.m_bShowLicenseAlert = (v==1);
					Log(ENG_LOG_EMERG, "cambiato parametro [showLicenseAlerts=%d]", v);
					bSaveParams=true;
				}
			}
		}


		if(bSaveParams)
			web_show_xml_cmd_response(conn, "setparam", "1", "", false);
		else
			web_show_xml_cmd_response(conn, "setparam", "0", "nessun parametro cambiato", false);
		return;

	}
	else
		web_show_xml_cmd_response(conn, "setparam", "0", "none parameter found", false);
	return;
}

void CQuadManager::web_manage_configure_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sRow;
	int nRow;
	string sCol;
	int nCol;
	string sForce="0";
	bool bForce=false;
	if(request_info->query_string)
	{
		try{
			sRow = web_get_param(request_info, "row");
			if ( sRow.empty() || (!CStringUtil::is_number(sRow))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di configure senza il parametro 'row'");
				web_show_xml_cmd_response(conn, "configure", "0", "Specificare row", false);
				return;
			}
			nRow = atoi(sRow.c_str());
			if(nRow<=0){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di configure con parametro 'row' sbagliato (%d)", nRow);
				web_show_xml_cmd_response(conn, "configure", "0", "Specificare row in modo corretto", false);
				return;
			}
			sCol = web_get_param(request_info, "col");
			if ( sCol.empty() || (!CStringUtil::is_number(sCol))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di configure senza il parametro 'col'");
				web_show_xml_cmd_response(conn, "configure", "0", "Specificare col", false);
				return;
			}
			nCol = atoi(sCol.c_str());
			if(nCol<=0){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di configure con parametro 'col' sbagliato (%d)", nCol);
				web_show_xml_cmd_response(conn, "configure", "0", "Specificare col in modo corretto", false);
				return;
			}

			sForce = web_get_param(request_info, "force");
			bForce = (( !sForce.empty() ) && ( sForce.compare("1") == 0));
/*
			if ( nCol != nRow ) {
				Log(ENG_LOG_WARNING, "Row diverso da col:  non supportato");
				web_show_xml_cmd_response(conn, "configure", "0", "Row diverso da col: non supportato");
				return;
			}
*/
			if ( nRow == m_nRow && nCol == m_nCol && bForce == false ) {
				Log(ENG_LOG_WARNING, "row,col uguali agli attuali: non effettuo modifiche");
				web_show_xml_cmd_response(conn, "configure", "1", "row e col uguali agli attuali: non effettuo modifiche");
				return;
			}
			if ( nRow <= 0 || nRow > 4 ) {
				Log(ENG_LOG_WARNING, "row,col possono assumere un valore compreso tra 1 e 4");
				web_show_xml_cmd_response(conn, "configure", "0", "row e col possono assumere un valore compreso tra 1 e 4");
				return;
			}
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_configure_request");
			web_show_xml_cmd_response(conn, "configure", "0", "Errore in <configure>");
			return;
		}
		try{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			Log(ENG_LOG_DEBUG_PARANOIC, "adesso si fa il reset dello zoom dei %d viewers", m_nNumViewers);			
			for (int i=0 ; i<m_nNumViewers; i++){
				if (m_pViewerArray[i] != NULL){
					if (!m_pViewerArray[i]->ResetZoom()){
						Log(ENG_LOG_WARNING, "Errore durante il reset zoom del viewer %d", i);
					}
				}
			}
			Log(ENG_LOG_INFO, "ricevuta una richiesta di configure con row=%d e col=%d", nRow, nCol);			
			m_nRow = nRow;
			m_nCol = nCol;
			Log(ENG_LOG_DEBUG_PARANOIC, "adesso si costruiscono i %d viewers", m_nRow * m_nCol);

			if (!(AllocaStreamViewers(m_nRow * m_nCol))){
				Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
				web_show_xml_cmd_response(conn, "configure", "0", "Impossibile avviare i viewers");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			Log(ENG_LOG_DEBUG_PARANOIC, "adesso si salva lo stato..");
			SaveStatus();
			Log(ENG_LOG_DEBUG_PARANOIC, "fatto");
			web_show_xml_cmd_response(conn, "configure", "1", "");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_configure_request");
			web_show_xml_cmd_response(conn, "configure", "0", "Errore in <configure>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "configure", "0", "none parameter found");
	return;
}

void CQuadManager::web_manage_safetyconf_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	switch(m_nCurrentMode)
	{
		case MODE_BROWSER:
			if (!LoadStatus(MODE_QUAD)){	
				web_show_xml_cmd_response(conn, "safetyconf", "0", "errore durante il ripristino dei viewers");
				return;
			}
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			m_pViewerArray[0]->StopBrowser();

			KillBrowsers();

			StartBackground();

			//si sbloccano gli altri thread
			pthread_mutex_unlock(&m_mutex);
			break;
		case MODE_DESKTOP:
			//si toglie la barra di windows
			HideTaskbar();
		case MODE_VIDEOWALL:
		case MODE_FREESTANDING:
		case MODE_ALARM:
			if (!LoadStatus(MODE_QUAD)){	
				web_show_xml_cmd_response(conn, "safetyconf", "0", "errore durante il ripristino dei viewers");
				return;
			}

			StartBackground();
			break;
		case MODE_QUAD:
		default:
			break;
	}


	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	//questo per resettare le informazioni di tutti i viewers
	for(int i=0; i<4; i++)
	{
		for(int j=0; j<4; j++)
		{
			m_pViewerArray[0]->ResetInfo(m_nIdMatrix[i][j], i, j);
		}
	}

	m_nRow = 1;
	m_nCol = 1;
	if (!(AllocaStreamViewers(m_nRow * m_nCol))){
		Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
		web_show_xml_cmd_response(conn, "safetyconf", "0", "Impossibile avviare i viewers");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}

	SaveStatus();
	Log(ENG_LOG_WARNING, "safetyconf completato");
	web_show_xml_cmd_response(conn, "safetyconf", "1", "");
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);
	return;
}

void CQuadManager::web_manage_safetyconnect_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	int nViewer_id = 0;
	string sCodec;
	string sJgp_url, sVideoAddr, sVideoPort, sTunnelUrl, sMediaType, sRtsp_url;
	string sC_tel;
	string sLabel, sLabel2, sExtraInfo;
	string sBorderColor, sBorderSize;
	std::string sVideowallId;
	string sHbtUrl;
	string sZoomRows, sZoomCols, sZoomRow, sZoomCol;
	int nZoomRows, nZoomCols, nZoomRow, nZoomCol;
	if(request_info->query_string)
	{
		try{
			sHbtUrl = web_get_param(request_info, "hbt_url");
			url_decode(sHbtUrl);

			sCodec = web_get_param(request_info, "codec");
			if ( sCodec.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di safetyconnect senza il parametro 'codec'");
				web_show_xml_cmd_response(conn, "safetyconnect", "0", "Specificare codec");
				return;
			}
			if (sCodec != CODEC_JPG && 
				sCodec != CODEC_MP1 && 
				sCodec != CODEC_MP4 && 
				sCodec != CODEC_MP4CS && 
				sCodec != CODEC_H264 && 
				sCodec != CODEC_H265 && 
				sCodec != CODEC_MJPEG_RTSP && 
				sCodec != CODEC_UDP_MULTICAST && 
				sCodec != CODEC_RTP_URL && 
				sCodec != CODEC_WEB_URL && 
				sCodec != CODEC_WEB_IMG){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per 'safetyconnect' non supportato: %s", sCodec.c_str());
				web_show_xml_cmd_response(conn, "safetyconnect", "0", "codec non supportato");
				return;
			}
			if (sCodec == CODEC_JPG){
				sJgp_url = web_get_param(request_info, "jpg_url");
				sMediaType = std::string("unicast");
				if (sJgp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di safetyconnect per codec jpg_url con parametro jpg_url non specificato");
					web_show_xml_cmd_response(conn, "safetyconnect", "0", "jpg_url non specificato");
					return;
				}
				url_decode(sJgp_url);
			}else if (sCodec == CODEC_MP4){
				sRtsp_url = web_get_param(request_info, "rtsp_url");
				sMediaType = std::string("unicast");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di safetyconnect per codec %s con parametro rtsp_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "safetyconnect", "0", "rtsp_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
				sTunnelUrl = web_get_param(request_info, "tunnel_url");
				url_decode(sTunnelUrl);
			}else if ((sCodec == CODEC_H264)||(sCodec == CODEC_H265)||(sCodec == CODEC_MJPEG_RTSP)){
				sRtsp_url = web_get_param(request_info, "rtsp_url");
				sMediaType = std::string("unicast");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di safetyconnect per codec %s con parametro rtsp_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "safetyconnect", "0", "rtsp_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
				sTunnelUrl = web_get_param(request_info, "tunnel_url");
				url_decode(sTunnelUrl);
			}else if (sCodec == CODEC_RTP_URL){
				sMediaType = web_get_param(request_info, "media");
				if (sMediaType.empty() || sMediaType == "multicast"){
					sMediaType = std::string("multicast");  
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast", sCodec.c_str());
				}else if (sMediaType == "unicast"){
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo unicast", sCodec.c_str());
				}else{
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di safetyconnect per codec rtp con parametro media non corretto");
					web_show_xml_cmd_response(conn, "safetyconnect", "0", "parametro media non specificato correttamente");
					return;
				}
				sRtsp_url = web_get_param(request_info, "live_url");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di safetyconnect per codec %s con parametro live_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "safetyconnect", "0", "live_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
			}else if ( (sCodec == CODEC_MP1) || (sCodec == CODEC_MP4CS) || (sCodec == CODEC_UDP_MULTICAST)){
				sMediaType = web_get_param(request_info, "media");
				if (sMediaType.empty() || sMediaType == "multicast"){
					sMediaType = std::string("multicast");  
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast", sCodec.c_str());
					
					sVideoAddr = web_get_param(request_info, "videoaddr");
					sVideoPort = web_get_param(request_info, "videoport");
					if (sVideoAddr.empty() || sVideoPort.empty() || atoi(sVideoPort.c_str()) == 0){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di safetyconnect per codec mp1, mp4_rtpxqt o udp con parametri video_addr video_port non corretto");
						web_show_xml_cmd_response(conn, "safetyconnect", "0", "parametri video_addr e video_port non specificati correttamente");
						return;
					}
				}else if (sMediaType == "unicast"){
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo unicast", sCodec.c_str());
					
					sTunnelUrl = web_get_param(request_info, "tunnel_url");
					if (sTunnelUrl.empty()){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di safetyconnect per codec mp1 o mp4_rtpxqt con parametro tunnel_url non corretto");
						web_show_xml_cmd_response(conn, "safetyconnect", "0", "parametro tunnel_url non specificato correttamente");
						return;
					}
					url_decode(sTunnelUrl);
					Log(ENG_LOG_DEBUG, "Ricevuta una richiesta con tunneler %s", sTunnelUrl.c_str());
				}else{
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di safetyconnect per codec mp1 o mp4_rtpxqt con parametro media non corretto");
					web_show_xml_cmd_response(conn, "safetyconnect", "0", "parametro media non specificato correttamente");
					return;
				}
			}
			sC_tel = web_get_param(request_info, "c_tel");
			if (sC_tel.empty()){
				Log(ENG_LOG_VERBOSE, "Ricevuta una richiesta di safetyconnect per 'c_tel' vuoto");
			}
			
			sLabel = web_get_param(request_info, "label");
			if (sLabel.empty()){
				Log(ENG_LOG_VERBOSE, "Ricevuta una richiesta di safetyconnect per 'label' vuoto");
			}
			sLabel2 = web_get_param(request_info, "label2");

			sExtraInfo = web_get_param(request_info, "extra_info");
			if (!sExtraInfo.empty()){
				Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di safetyconnect con 'extra_info' = %s", sExtraInfo.c_str());
			}

			
			sBorderColor = web_get_param(request_info, "border_color");
			if (sBorderColor.empty()){
				Log(ENG_LOG_VERBOSE, "Ricevuta una richiesta di safetyconnect con 'border_color' vuoto");
			}
			
			sBorderSize = web_get_param(request_info, "border_size");
			if (sBorderSize.empty()){
				Log(ENG_LOG_VERBOSE, "Ricevuta una richiesta di safetyconnect con 'border_size' vuoto");
			}

			nZoomRows=1;
			sZoomRows = web_get_param(request_info, "rows");
			if (( !sZoomRows.empty()) && (CStringUtil::is_number(sZoomRows))) {
				try{nZoomRows = atoi(sZoomRows.c_str());}catch(...){nZoomRows=1;}
				if(nZoomRows < 1)
					nZoomRows=1;
			}
			nZoomCols=1;
			sZoomCols = web_get_param(request_info, "cols");
			if (( !sZoomCols.empty()) && (CStringUtil::is_number(sZoomCols))) {
				try{nZoomCols = atoi(sZoomCols.c_str());}catch(...){nZoomCols=1;}
				if(nZoomCols < 1)
					nZoomCols=1;
			}
			nZoomRow=0;
			sZoomRow = web_get_param(request_info, "row");
			if (( !sZoomRow.empty()) && (CStringUtil::is_number(sZoomRow))) {
				try{nZoomRow = atoi(sZoomRow.c_str());}catch(...){nZoomRows=0;}
				if(nZoomRow < 0)
					nZoomRow=0;
			}
			nZoomCol=0;
			sZoomCol = web_get_param(request_info, "col");
			if (( !sZoomCol.empty()) && (CStringUtil::is_number(sZoomCol))) {
				try{nZoomCol = atoi(sZoomCol.c_str());}catch(...){nZoomCol=0;}
				if(nZoomCol < 0)
					nZoomCol=0;
			}

			if (nZoomRow > nZoomRows-1){
				nZoomRow = nZoomRows-1;
			}
			if (nZoomCol > nZoomCols-1){
				nZoomCol = nZoomCols-1;
			}
			sVideowallId = web_get_param(request_info, "videowall_id");
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_safetyconnect_request");
			web_show_xml_cmd_response(conn, "safetyconnect", "0", "Errore in <safetyconnect>");
			return;
		}
		try
		{

			switch(m_nCurrentMode)
			{
				case MODE_BROWSER:
					if (!LoadStatus(MODE_QUAD)){	
						web_show_xml_cmd_response(conn, "safetyconnect", "0", "errore durante il ripristino dei viewers");
						return;
					}
					//si bloccano gli altri thread
					pthread_mutex_lock(&m_mutex);

					m_pViewerArray[0]->StopBrowser();

					KillBrowsers();

					StartBackground();

					//si sbloccano gli altri thread
					pthread_mutex_unlock(&m_mutex);
					break;
				case MODE_DESKTOP:
					//si toglie la barra di windows
					HideTaskbar();
				case MODE_VIDEOWALL:
				case MODE_FREESTANDING:
				case MODE_ALARM:
					if (!LoadStatus(MODE_QUAD)){	
						web_show_xml_cmd_response(conn, "safetyconnect", "0", "errore durante il ripristino dei viewers");
						return;
					}

					StartBackground();
					break;
				case MODE_QUAD:
				default:
					break;
			}


			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			//questo per resettare le informazioni di tutti i viewers
			for(int i=0; i<4; i++)
			{
				for(int j=0; j<4; j++)
				{
					m_pViewerArray[0]->ResetInfo(m_nIdMatrix[i][j], i, j);
				}
			}

			m_nRow = 1;
			m_nCol = 1;
			DeleteAllViewers();

			m_nNumViewers =	1;
			m_pViewerArray = new CViewerManager*[m_nNumViewers];
			if (m_pViewerArray == NULL){
				Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione dell'array di thread di gestione dei viewers");
				web_show_xml_cmd_response(conn, "safetyconnect", "0", "Errore di memoria durante l'allocazione dell'array di thread di gestione dei viewers");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}			
			int nViewersize_w = (int) (m_nScreenWidth / m_nCol);
			int nViewersize_h = (int) (m_nScreenHeight / m_nRow);

			nViewersize_w -= nViewersize_w % 2;
			nViewersize_h -= nViewersize_h % 2;
			
			std::string sViewer_webaddr = m_sViewerAddress;
			
			int nViewer_loglevel = g_logger.GetLevel();
				
			int nViewer_webport = g_config.m_nStartViewerPort;
			char viewerfile[1024];
			sprintf(viewerfile, "viewer_%d.log", 0);
			std::string sViewer_logfile = g_config.m_sHomeDir + LOG_SUBDIR + string(viewerfile);
			
			
			m_pViewerArray[0] = new CViewerManager(&g_logger, 0, m_nPosX_array[0], m_nPosY_array[0], 
				nViewersize_w, nViewersize_h, 
				nViewer_webport, sViewer_webaddr ,
				sViewer_logfile, nViewer_loglevel);  
			if (m_pViewerArray[0] == NULL){
				Log(ENG_LOG_CRIT, "Errore di memoria durante l'allocazione del thread di gestione del viewer");
				web_show_xml_cmd_response(conn, "safetyconnect", "0", "Errore di memoria durante l'allocazione del thread di gestione del viewer");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			if(!sLabel2.empty()) m_pViewerArray[0]->SetLabel2(sLabel2);

			if (!(m_pViewerArray[0]->StartViewer(sCodec, sRtsp_url, sJgp_url, 
				sVideoAddr, atoi(sVideoPort.c_str()), sTunnelUrl, sMediaType, sLabel, sC_tel, 
				sBorderColor, sBorderSize,
				nZoomRows, nZoomCols, nZoomRow, nZoomCol,
				"", "", 0,
				sVideowallId, sHbtUrl,
				sExtraInfo))){
				Log(ENG_LOG_WARNING, "errore nell'avvio del viewer %d", nViewer_id);
				web_show_xml_cmd_response(conn, "safetyconnect", "0", "errore durante l'avvio del viewer");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}




			SaveStatus();
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			Log(ENG_LOG_INFO, "safetyconnect completato");
			web_show_xml_cmd_response(conn, "safetyconnect", "1", "");

			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_safetyconnect_request");
			web_show_xml_cmd_response(conn, "safetyconnect", "0", "Errore in <safetyconnect>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "safetyconnect", "0", "none parameter found");
	return;
}

void CQuadManager::web_manage_start_clock_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sViewer_id;
	int nViewer_id;
	string sUrl = GetUrlBase() + "clock/clock.php";
	std::string sExtraInfo;
	if(request_info->query_string)
	{
		try{
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_clock senza il parametro 'viewer_id'");
				web_show_xml_cmd_response(conn, "start_clock", "0", "Specificare viewer_id");
				return;
			}
			nViewer_id = atoi(sViewer_id.c_str());

			std::string sExtraInfo = web_get_param(request_info, "extra_info");

		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_clock_request");
			web_show_xml_cmd_response(conn, "start_clock", "0", "Errore in <start_clock>");
			return;
		}
		try
		{
			
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_clock per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "start_clock", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			if (!(m_pViewerArray[nViewer_id]->StartViewer(CODEC_WEB_URL, "", "", "", -1, "", "" , "", "", "", "", 1, 1, 0, 0, sUrl, "", -1, "", "", sExtraInfo))){
				Log(ENG_LOG_WARNING, "errore nell'avvio del viewer %d", nViewer_id);
				web_show_xml_cmd_response(conn, "start_clock", "0", "errore durante l'avvio del viewer");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			web_show_xml_cmd_response(conn, "start_clock", "1", "");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_clock_request");
			web_show_xml_cmd_response(conn, "start_clock", "0", "Errore in <start_clock>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "start_clock", "0", "none parameter found");
	return;
}



void CQuadManager::web_manage_connect_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sViewer_id;
	int nViewer_id;
	string sCodec;
	string sJgp_url, sVideoAddr, sVideoPort, sTunnelUrl, sMediaType, sRtsp_url;
	string sC_tel;
	string sLabel, sLabel2, sExtraInfo;
	string sBorderColor, sBorderSize;
	string sUrl, sPostdata, sRefreshrate;
	int nRefreshrate=-1;
	std::string sVideowallId;
	string sHbtUrl;
	string sZoomRows, sZoomCols, sZoomRow, sZoomCol;
	int nZoomRows, nZoomCols, nZoomRow, nZoomCol;
	vod_service vod;


	std::string postdata = web_get_postdata(conn, request_info);

	if(request_info->query_string)
	{
		try{
			sHbtUrl = web_get_param(request_info, "hbt_url");
			url_decode(sHbtUrl);
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect senza il parametro 'viewer_id'");
				web_show_xml_cmd_response(conn, "connect", "0", "Specificare viewer_id");
				return;
			}

			sCodec = web_get_param(request_info, "codec");
			if ( sCodec.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect senza il parametro 'codec'");
				web_show_xml_cmd_response(conn, "connect", "0", "Specificare codec");
				return;
			}
			nViewer_id = atoi(sViewer_id.c_str());
			if (sCodec != CODEC_JPG && 
				sCodec != CODEC_MP1 && 
				sCodec != CODEC_MP4 && 
				sCodec != CODEC_MP4CS && 
				sCodec != CODEC_H264 && 
				sCodec != CODEC_H265 && 
				sCodec != CODEC_MJPEG_RTSP && 
				sCodec != CODEC_UDP_MULTICAST && 
				sCodec != CODEC_RTP_URL && 
				sCodec != CODEC_WEB_URL && 
				sCodec != CODEC_WEB_IMG){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per 'connect' non supportato: %s", sCodec.c_str());
				web_show_xml_cmd_response(conn, "connect", "0", "codec non supportato");
				return;
			}
			if (sCodec == CODEC_JPG){
				sJgp_url = web_get_param(request_info, "jpg_url");
				sMediaType = std::string("unicast");
				if (sJgp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per codec jpg_url con parametro jpg_url non specificato");
					web_show_xml_cmd_response(conn, "connect", "0", "jpg_url non specificato");
					return;
				}
				url_decode(sJgp_url);
			}else if ((sCodec == CODEC_H264)||(sCodec == CODEC_H265)||(sCodec == CODEC_MP4)||(sCodec == CODEC_MJPEG_RTSP)){
				sRtsp_url = web_get_param(request_info, "rtsp_url");
				sMediaType = std::string("unicast");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per codec %s con parametro rtsp_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "connect", "0", "rtsp_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
				sTunnelUrl = web_get_param(request_info, "tunnel_url");
				url_decode(sTunnelUrl);
				m_VodManager.FindService(sRtsp_url, vod);
			}else if (sCodec == CODEC_RTP_URL){
				sMediaType = web_get_param(request_info, "media");
				if (sMediaType.empty() || sMediaType == "multicast"){
					sMediaType = std::string("multicast");  
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast", sCodec.c_str());
				}else if (sMediaType == "unicast"){
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo unicast", sCodec.c_str());
				}else{
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per codec rtp con parametro media non corretto");
					web_show_xml_cmd_response(conn, "connect", "0", "parametro media non specificato correttamente");
					return;
				}
				sRtsp_url = web_get_param(request_info, "live_url");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per codec %s con parametro live_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "connect", "0", "live_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
			}else if ( (sCodec == CODEC_MP1) || (sCodec == CODEC_MP4CS) || (sCodec == CODEC_UDP_MULTICAST)){
				sMediaType = web_get_param(request_info, "media");
				if (sMediaType.empty() || sMediaType == "multicast"){
					sMediaType = std::string("multicast");  
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast", sCodec.c_str());
					
					sVideoAddr = web_get_param(request_info, "videoaddr");
					sVideoPort = web_get_param(request_info, "videoport");
					if (sVideoAddr.empty() || sVideoPort.empty() || atoi(sVideoPort.c_str()) == 0){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per codec mp1, mp4_rtpxqt o udp con parametri video_addr video_port non corretto");
						web_show_xml_cmd_response(conn, "connect", "0", "parametri video_addr e video_port non specificati correttamente");
						return;
					}
				}else if (sMediaType == "unicast"){
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo unicast", sCodec.c_str());
					
					sTunnelUrl = web_get_param(request_info, "tunnel_url");
					if (sTunnelUrl.empty()){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per codec mp1 o mp4_rtpxqt con parametro tunnel_url non corretto");
						web_show_xml_cmd_response(conn, "connect", "0", "parametro tunnel_url non specificato correttamente");
						return;
					}
					url_decode(sTunnelUrl);
					Log(ENG_LOG_DEBUG, "Ricevuta una richiesta con tunneler %s", sTunnelUrl.c_str());
				}else{
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per codec mp1 o mp4_rtpxqt con parametro media non corretto");
					web_show_xml_cmd_response(conn, "connect", "0", "parametro media non specificato correttamente");
					return;
				}
			}else if (sCodec == CODEC_WEB_URL){
				sUrl = web_get_param(request_info, "url");
				if (sUrl.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per iebrowser senza 'url' ");
					web_show_xml_cmd_response(conn, "connect", "0", "Specificare url");
					return;
				}
				
				sRefreshrate = web_get_param(request_info, "refresh");
				if ( sRefreshrate.empty() || (!CStringUtil::is_number(sRefreshrate))) {
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per iebrowser senza 'refresh' ");
					sRefreshrate = string("-1");
				}
				nRefreshrate = atoi(sRefreshrate.c_str());
/*
				std::string method(request_info->request_method);
				if (method == "POST") {
					//reading the post data that comes in
					int max_request=150000;
					int bytes = 0;
					char buffer[1000];
					while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
						sPostdata = sPostdata.append(buffer, bytes);
						if(sPostdata.length()>max_request){
							Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per iebrowser con troppi bytes in POST");
							web_show_xml_cmd_response(conn, "connect", "0", "troppi bytes in POST");
							return;
						}
					}
				}else{
					char sPostData[1024];
					if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "postdata", sPostData, sizeof(sPostData)) != -1){
						if(strcmp(sPostData, "not present")!=0)
							sPostdata = string(sPostData);
					}
				}
*/
				std::string method(request_info->request_method);
				std::string postdata;
				if (method == "POST") {
					//reading the post data that comes in
					int max_request=150000;
					int bytes = 0;
					char buffer[1000];
					while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
						postdata = postdata.append(buffer, bytes);
						if(postdata.length()>max_request){
							Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per iebrowser con troppi bytes in POST");
							web_show_xml_cmd_response(conn, "connect", "0", "troppi bytes in POST");
							return;
						}
					}
				}else{
					char sPostData[1024];
					if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "postdata", sPostData, sizeof(sPostData)) != -1){
						if(strcmp(sPostData, "not present")!=0)
							postdata = string(sPostData);
					}
				}
				sPostdata = postdata;
				if ( !sPostdata.empty()) {
					Log(ENG_LOG_DEBUG_PARANOIC, "POST <%s> ", sPostdata.c_str());
				}
			}else if (sCodec == CODEC_WEB_IMG){
				sUrl = web_get_param(request_info, "url");
				if (sUrl.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per iebrowser senza 'url' ");
					web_show_xml_cmd_response(conn, "connect", "0", "Specificare url");
					return;
				}
				
				sRefreshrate = web_get_param(request_info, "refresh");
				if ( sRefreshrate.empty() || (!CStringUtil::is_number(sRefreshrate))) {
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per iebrowser senza 'refresh' ");
					sRefreshrate = string("-1");
				}
				nRefreshrate = atoi(sRefreshrate.c_str());
			}
			sC_tel = web_get_param(request_info, "c_tel");
			if (sC_tel.empty()){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per 'c_tel' vuoto");
			}
			
			sLabel = web_get_param(request_info, "label");
			sLabel2 = web_get_param(request_info, "label2");

			sExtraInfo = web_get_param_post(request_info, postdata.c_str(), "extra_info", postdata.size());
			if (!sExtraInfo.empty()){
				Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di connect con 'extra_info' = <%s>", sExtraInfo.c_str());
			}

			
			sBorderColor = web_get_param(request_info, "border_color");
			sBorderSize = web_get_param(request_info, "border_size");

			nZoomRows=1;
			sZoomRows = web_get_param(request_info, "rows");
			if (( !sZoomRows.empty()) && (CStringUtil::is_number(sZoomRows))) {
				try{nZoomRows = atoi(sZoomRows.c_str());}catch(...){nZoomRows=1;}
				if(nZoomRows < 1)
					nZoomRows=1;
			}
			nZoomCols=1;
			sZoomCols = web_get_param(request_info, "cols");
			if (( !sZoomCols.empty()) && (CStringUtil::is_number(sZoomCols))) {
				try{nZoomCols = atoi(sZoomCols.c_str());}catch(...){nZoomCols=1;}
				if(nZoomCols < 1)
					nZoomCols=1;
			}
			nZoomRow=0;
			sZoomRow = web_get_param(request_info, "row");
			if (( !sZoomRow.empty()) && (CStringUtil::is_number(sZoomRow))) {
				try{nZoomRow = atoi(sZoomRow.c_str());}catch(...){nZoomRows=0;}
				if(nZoomRow < 0)
					nZoomRow=0;
			}
			nZoomCol=0;
			sZoomCol = web_get_param(request_info, "col");
			if (( !sZoomCol.empty()) && (CStringUtil::is_number(sZoomCol))) {
				try{nZoomCol = atoi(sZoomCol.c_str());}catch(...){nZoomCol=0;}
				if(nZoomCol < 0)
					nZoomCol=0;
			}

			if (nZoomRow > nZoomRows-1){
				nZoomRow = nZoomRows-1;
			}
			if (nZoomCol > nZoomCols-1){
				nZoomCol = nZoomCols-1;
			}
			sVideowallId = web_get_param(request_info, "videowall_id");
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_connect_request");
			web_show_xml_cmd_response(conn, "connect", "0", "Errore in <connect>");
			return;
		}
		try
		{
			
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "connect", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			m_pViewerArray[nViewer_id]->SetVOD(vod);
			if(!sLabel2.empty()) m_pViewerArray[nViewer_id]->SetLabel2(sLabel2);

			if (!(m_pViewerArray[nViewer_id]->StartViewer(sCodec, sRtsp_url, sJgp_url, 
				sVideoAddr, atoi(sVideoPort.c_str()), sTunnelUrl, sMediaType, sLabel, sC_tel, 
				sBorderColor, sBorderSize,
				nZoomRows, nZoomCols, nZoomRow, nZoomCol,
				sUrl, sPostdata, nRefreshrate,
				sVideowallId, sHbtUrl,
				sExtraInfo))){
				Log(ENG_LOG_WARNING, "errore nell'avvio del viewer %d", nViewer_id);
				web_show_xml_cmd_response(conn, "connect", "0", "errore durante l'avvio del viewer");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			web_show_xml_cmd_response(conn, "connect", "1", "");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_connect_request");
			web_show_xml_cmd_response(conn, "connect", "0", "Errore in <connect>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "connect", "0", "none parameter found");
	return;
}

void CQuadManager::web_manage_disconnect_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sViewer_id;
	int nViewer_id;
	if(request_info->query_string)
	{
		try{
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di disconnect senza il parametro 'viewer_id'");
				web_show_xml_cmd_response(conn, "disconnect", "0", "Specificare viewer_id");
				return;
			}
			nViewer_id = atoi(sViewer_id.c_str());
		}catch(...)
		{
				Log(ENG_LOG_WARNING, "Eccezione in web_manage_disconnect_request");
				web_show_xml_cmd_response(conn, "disconnect", "0", "Errore in <disconnect>");
				return;
		}
		try{		
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di disconnect per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "disconnect", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			if (!(m_pViewerArray[nViewer_id]->StartIdleViewer())){
				Log(ENG_LOG_WARNING, "errore nell'avvio del viewer %d in idle", nViewer_id);
				web_show_xml_cmd_response(conn, "disconnect", "0", "errore durante l'avvio del viewer in idle");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			web_show_xml_cmd_response(conn, "disconnect", "1", "");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_disconnect_request");
			web_show_xml_cmd_response(conn, "disconnect", "0", "Errore in <disconnect>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "disconnect", "0", "none parameter found");
	return;
}

void CQuadManager::web_manage_disconnect_vw_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	int nViewer_id = 0;

	try{		
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);


		if (!(m_pViewerArray[nViewer_id]->StartIdleViewer())){
			Log(ENG_LOG_WARNING, "errore nell'avvio del viewer %d in idle", nViewer_id);
			web_show_xml_cmd_response(conn, "disconnect", "0", "errore durante l'avvio del viewer in idle");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		web_show_xml_cmd_response(conn, "disconnect", "1", "");
		return;
	}catch(...)
	{
		Log(ENG_LOG_WARNING, "Eccezione in web_manage_disconnect_request");
		web_show_xml_cmd_response(conn, "disconnect", "0", "Errore in <disconnect>");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}

	return;
}

void CQuadManager::web_manage_killdecoder_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sViewer_id;
	int nViewer_id;
	if(request_info->query_string)
	{
		try{
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di killdecoder senza il parametro 'viewer_id'");
				web_show_xml_cmd_response(conn, "killdecoder", "0", "Specificare viewer_id");
				return;
			}
			nViewer_id = atoi(sViewer_id.c_str());
		}catch(...)
		{
				Log(ENG_LOG_WARNING, "Eccezione in web_manage_killdecoder_request");
				web_show_xml_cmd_response(conn, "killdecoder", "0", "Errore in <killdecoder>");
				return;
		}
		try{			
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di killdecoder per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "killdecoder", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			if (!(m_pViewerArray[nViewer_id]->KillViewer() )){
				Log(ENG_LOG_WARNING, "errore durante la kill del viewer %d", nViewer_id);
				web_show_xml_cmd_response(conn, "killdecoder", "0", "errore durante la kill");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			web_show_xml_cmd_response(conn, "killdecoder", "1", "");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_killdecoder_request");
			web_show_xml_cmd_response(conn, "killdecoder", "0", "Errore in <killdecoder>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "killdecoder", "0", "none parameter found");
	return;
}

void CQuadManager::web_manage_zoom_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sViewer_id;
	int nViewer_id;
	if(request_info->query_string)
	{
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di zoom senza il parametro 'viewer_id'");
				web_show_xml_cmd_response(conn, "zoom", "0", "Specificare viewer_id");
				return;
			}
			nViewer_id = atoi(sViewer_id.c_str());

		try{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
			
			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di zoom per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "zoom", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			string sZoomFactor = web_get_param(request_info, "factor");
			if ( sZoomFactor.empty() || (!CStringUtil::is_number(sZoomFactor))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di zoom senza il parametro 'factor'");
				web_show_xml_cmd_response(conn, "zoom", "0", "Specificare factor");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			int nZoomFactor = atoi(sZoomFactor.c_str());
			
			if (nZoomFactor < 1){
				Log(ENG_LOG_WARNING, "Parametro 'factor' non accettabile");
				web_show_xml_cmd_response(conn, "zoom", "0", "Parametro 'factor' non accettabile");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			if (nZoomFactor > m_nRow){
				char temp_string[1024];
				sprintf(temp_string, "Parametro 'factor' non accettabile, deve esser compreso tra 1 e %d in questa configurazione", m_nRow);
				Log(ENG_LOG_WARNING, temp_string);
				web_show_xml_cmd_response(conn, "zoom", "0", string(temp_string));
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			if (nZoomFactor > m_nCol){
				char temp_string[1024];
				sprintf(temp_string, "Parametro 'factor' non accettabile, deve esser compreso tra 1 e %d in questa configurazione", m_nCol);
				Log(ENG_LOG_WARNING, temp_string);
				web_show_xml_cmd_response(conn, "zoom", "0", string(temp_string));
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			if (nZoomFactor == m_pViewerArray[nViewer_id]->GetZoomFactor()){
				Log(ENG_LOG_WARNING, "Parametro 'factor' uguale al fattore attuale, comando ignorato");
				web_show_xml_cmd_response(conn, "zoom", "0", "Parametro 'factor' uguale al fattore attuale, comando ignorato");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			if (m_pViewerArray[nViewer_id]->GetZoomFactor() == 0){
				Log(ENG_LOG_WARNING, "Viewer attualmente paused, comando ignorato");
				web_show_xml_cmd_response(conn, "zoom", "0", "Viewer attualmente paused, comando ignorato");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			int *pZoom_array_now = NULL; 
			int *pZoom_array_next = NULL; 
			pZoom_array_now = new int[m_nNumViewers];
			pZoom_array_next = new int[m_nNumViewers];
			if ( (pZoom_array_now == NULL)|| (pZoom_array_next == NULL)){
				Log(ENG_LOG_WARNING, "Errore interno di allocazione, comando ignorato");
				web_show_xml_cmd_response(conn, "zoom", "0", "Errore interno di allocazione, comando ignorato");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			for (int i=0; i<m_nNumViewers ; i++){
				if (m_pViewerArray[i] != NULL){
					pZoom_array_now[i] = m_pViewerArray[i]->GetZoomFactor();
					pZoom_array_next[i] = m_pViewerArray[i]->GetZoomFactor();
				}
			}
			
			int actual_zoom_factor = m_pViewerArray[nViewer_id]->GetZoomFactor();

			if (actual_zoom_factor > 1){
				
				pZoom_array_next[nViewer_id] = 1;
				
				int x1 = m_pViewerArray[nViewer_id]->GetActualPosX();
				int y1 = m_pViewerArray[nViewer_id]->GetActualPosY();
				int x2 = x1 + actual_zoom_factor; 
				int y2 = y1 + actual_zoom_factor;
				for (int x=x1; x<x2; x++){
					for (int y=y1; y<y2; y++){
						int temp_id = GetIdFromXY(x,y);
						if(temp_id >= 0)
							pZoom_array_next[temp_id] = 1;
					}
				}
			}
			
			int zoom_posx = -1;
			int zoom_posy = -1;
			
			if (nZoomFactor > 1){
				
				if (!GetZoomBounds(nViewer_id, nZoomFactor, pZoom_array_next, &zoom_posx, &zoom_posy)){
					Log(ENG_LOG_WARNING, "Impossibile effettuare zoom pari a %d per viewer %d, copre altri zoom in corso, comando ignorato", nZoomFactor, nViewer_id);
					web_show_xml_cmd_response(conn, "zoom", "0", "Impossibile effettuare questo zoom, copre altri zoom in corso, comando ignorato");
					//si sbloccano i thread
					pthread_mutex_unlock(&m_mutex);
					return;
				}
			
				
				int x1 = zoom_posx;
				int y1 = zoom_posy;
				int x2 = x1 + nZoomFactor;  
				int y2 = y1 + nZoomFactor;
				for (int x=x1; x<x2; x++){
					for (int y=y1; y<y2; y++){
						int temp_id = GetIdFromXY(x,y);
						if(temp_id >= 0)
							pZoom_array_next[temp_id] = 0;
					}
				}
				
				pZoom_array_next[nViewer_id] = nZoomFactor;
			}
			
			if (!m_pViewerArray[nViewer_id]->StartViewer(nZoomFactor, zoom_posx, zoom_posy)){
				Log(ENG_LOG_WARNING, "Impossibile avviare lo zoom per viewer %d, errore interno nell'invio al thread", nViewer_id);
				web_show_xml_cmd_response(conn, "zoom", "0", "Impossibile avviare lo zoom, errore interno");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			for (int i=0; i<m_nNumViewers ; i++){
				if (i==nViewer_id) continue; 
				if (pZoom_array_now[i] != pZoom_array_next[i]){
					if (m_pViewerArray[i] != NULL){					
						if (!m_pViewerArray[i]->StartViewer(pZoom_array_next[i], -1,-1)){
							Log(ENG_LOG_WARNING, "Impossibile resettare lo zoom per viewer %d, durante lo zoom di %d, errore interno nell'invio al thread", i, nViewer_id);
						}
					}
				}
			}

			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			SAFE_DELETE_ARRAY(pZoom_array_next);
			SAFE_DELETE_ARRAY(pZoom_array_now);
			
			web_show_xml_cmd_response(conn, "zoom", "1", "");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_zoom_request");
			web_show_xml_cmd_response(conn, "zoom", "0", "Errore in <zoom>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "zoom", "0", "none parameter found");
	return;
}

void CQuadManager::web_manage_setviewerloglevel_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sViewer_id;
	int nViewer_id;
	string sNewLevel;
	int nNewLevel;
	if(request_info->query_string)
	{
		try{
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di setviewerloglevel senza il parametro 'viewer_id'");
				web_show_xml_cmd_response(conn, "setviewerloglevel", "0", "Specificare viewer_id");
				return;
			}
			nViewer_id = atoi(sViewer_id.c_str());
			
			
			sNewLevel = web_get_param(request_info, "level");
			if ( sNewLevel.empty() || (!CStringUtil::is_number(sNewLevel))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di setviewerloglevel senza il parametro 'level'");
				web_show_xml_cmd_response(conn, "setviewerloglevel", "0", "Specificare level");
				return;
			}
			nNewLevel = atoi(sNewLevel.c_str());
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_setviewerloglevel_request");
			web_show_xml_cmd_response(conn, "setviewerloglevel", "0", "Errore in <setviewerloglevel>");
			return;
		}
		try
		{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
		
			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di setviewerloglevel per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "setviewerloglevel", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			if (!m_pViewerArray[nViewer_id]->SetLogLevel(nNewLevel)){
				Log(ENG_LOG_WARNING, "errore di setviewerloglevel, comando ignorato");
				web_show_xml_cmd_response(conn, "setviewerloglevel", "0", "errore di SetLogLevel, comando ignorato");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			Log(ENG_LOG_DEBUG, "Eseguita una setviewerloglevel di <loglevel=%s> per il viewer %d ", sNewLevel.c_str(), nViewer_id);
			
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			
			web_show_xml_cmd_response(conn, "setviewerloglevel", "1", "");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_setviewerloglevel_request");
			web_show_xml_cmd_response(conn, "setviewerloglevel", "0", "Errore in <setviewerloglevel>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "setviewerloglevel", "0", "none parameter found");
	return;
}


void CQuadManager::web_manage_setlabel_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sViewer_id;
	int nViewer_id;
	string sNewLabel, sNewLabel2;
	if(request_info->query_string)
	{
		try{
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di setlabel senza il parametro 'viewer_id'");
				web_show_xml_cmd_response(conn, "setlabel", "0", "Specificare viewer_id");
				return;
			}
			nViewer_id = atoi(sViewer_id.c_str());
			
			
			sNewLabel = web_get_param(request_info, "label");
			if ( sNewLabel.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di setlabel senza il parametro 'label'");
				web_show_xml_cmd_response(conn, "setlabel", "0", "Specificare label");
				return;
			}
			sNewLabel2 = web_get_param(request_info, "label2");
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_setlabel_request");
			web_show_xml_cmd_response(conn, "setlabel", "0", "Errore in <setlabel>");
			return;
		}
		try
		{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
		
			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di setlabel per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "setlabel", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			if (!m_pViewerArray[nViewer_id]->SetLabel(sNewLabel, sNewLabel2)){
				Log(ENG_LOG_WARNING, "errore di setlabel, comando ignorato");
				web_show_xml_cmd_response(conn, "setlabel", "0", "errore di setlabel, comando ignorato");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
/*			if (!m_pViewerArray[nViewer_id]->StartViewer()){
				Log(ENG_LOG_WARNING, "riavviare il viewer %d, errore interno nell'invio al thread", nViewer_id);
				goto send_answer;
			}
*/			
			Log(ENG_LOG_DEBUG, "Eseguita una setlabel di <%s> per il viewer %d ", sNewLabel.c_str(), nViewer_id);
			
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			
			web_show_xml_cmd_response(conn, "setlabel", "1", "");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_setlabel_request");
			web_show_xml_cmd_response(conn, "setlabel", "0", "Errore in <setlabel>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "setlabel", "0", "none parameter found");
	return;
}

void CQuadManager::web_manage_start_quad_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
	switch(m_nCurrentMode)
	{
		case MODE_BROWSER:
			m_pViewerArray[0]->StopBrowser();

			KillBrowsers();
			break;
		case MODE_ALARM:
			CleanAlarms();
			break;
		case MODE_DESKTOP:
			//si toglie la barra di windows
			HideTaskbar();
			break;
		case MODE_VIDEOWALL:
		case MODE_FREESTANDING:
		case MODE_DESKEXTEND:
			break;

		case MODE_QUAD:
		default:
			//si sbloccano gli altri thread
			pthread_mutex_unlock(&m_mutex);
			web_show_xml_cmd_response(conn, "start_quad", "1", "applicazione gia' in modalita' quad");
			return;
	}

	if (!LoadStatus(MODE_QUAD)){	
		//si sbloccano gli altri thread
		pthread_mutex_unlock(&m_mutex);
		web_show_xml_cmd_response(conn, "start_quad", "0", "errore durante il ripristino dei viewers");
		return;
	}

	StartBackground();

	if (!(AllocaStreamViewers(m_nRow * m_nCol))){
		//si sbloccano gli altri thread
		pthread_mutex_unlock(&m_mutex);
		Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
		web_show_xml_cmd_response(conn, "start_quad", "0", "errore durante l'avvio dei viewer");
		return;
	}
	SaveStatus();

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);

	g_logger.Log(ENG_LOG_WARNING, "Eseguita una richiesta di start_quad");
	web_show_xml_cmd_response(conn, "start_quad", "1", "");
	return;
}

void CQuadManager::web_manage_browser_redirect_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if(m_nCurrentMode !=  MODE_BROWSER){
		mg_printf(conn, "%s", "HTTP/1.1 404 Not Found\r\n");
		mg_printf(conn, "%s", "Content-Type: text/plain\r\n\r\n");
		mg_printf(conn, "%s", "Error 404: Not Found ");
		mg_printf(conn, "%s", "Page not found");
		return;
	}
	std::string sUrlBase = GetUrlBase();

	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if (m_pViewerArray != NULL){
		if (m_pViewerArray[0] != NULL){
			PrintBrowserRedirectPage(conn, m_pViewerArray[0], sUrlBase);
		}
	}

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);
}

void CQuadManager::web_manage_browser_zoom_redirect_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if(m_nCurrentMode !=  MODE_BROWSER){
		mg_printf(conn, "%s", "HTTP/1.1 404 Not Found\r\n");
		mg_printf(conn, "%s", "Content-Type: text/plain\r\n\r\n");
		mg_printf(conn, "%s", "Error 404: Not Found ");
		mg_printf(conn, "%s", "Page not found");
		return;
	}
	std::string sUrlBase = GetUrlBase();

	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if (m_pViewerArray != NULL){
		if (m_pViewerArray[0] != NULL){
			PrintBrowserZoomRedirectPage(conn, m_pViewerArray[0], sUrlBase);
		}
	}

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);
}

void CQuadManager::web_manage_stop_browser_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if (!LoadStatus(MODE_QUAD)){	
		web_show_xml_cmd_response(conn, "stop_browser", "0", "errore durante il ripristino dei viewers");
		return;
	}
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	m_pViewerArray[0]->StopBrowser();

	KillBrowsers();

	StartBackground();

	if (!(AllocaStreamViewers(m_nRow * m_nCol))){
		pthread_mutex_unlock(&m_mutex);
		Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
		web_show_xml_cmd_response(conn, "stop_browser", "0", "errore durante l'avvio dei viewer");
		return;
	}

	SaveStatus();

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);

	g_logger.Log(ENG_LOG_WARNING, "Eseguita una richiesta di stop_browser");
	web_show_xml_cmd_response(conn, "stop_browser", "1", "");
}


void CQuadManager::web_manage_stop_deskextend_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	int previousMode = GetPreviousMode();
	if(previousMode == MODE_UNKNOWN)
		previousMode = MODE_QUAD;

	if(previousMode == MODE_BROWSER){
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);
		KillBrowsers();

		SetPreviousMode(MODE_UNKNOWN);
		SetCurrentMode(MODE_BROWSER);

		//si ammazza il background
		StopBackground();

		m_nRow = 1;
		m_nCol = 1;
		if (!(AllocaBrowserViewer())){
			Log(ENG_LOG_ERR, "Impossibile avviare il browser");
			web_show_xml_cmd_response(conn, "stop_desktop_extender", "0", "Impossibile avviare il browser");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

		if (!(m_pViewerArray[0]->StartBrowser())){
			web_show_xml_cmd_response(conn, "stop_desktop_extender", "0", "errore durante l'avvio del browser");
			Log(ENG_LOG_WARNING, "errore nell'avvio del browser");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

		//si salva lo stato del manager
		//in modo da poter riprendere il tutto se riavvia
		SaveStatus();
		g_logger.Log(ENG_LOG_WARNING, "Ripristinata la modalita' browser");

		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
	}else if(previousMode == MODE_QUAD){
		if (!LoadStatus(MODE_QUAD)){	
			web_show_xml_cmd_response(conn, "stop_desktop_extender", "0", "errore durante il ripristino dei viewers");
			return;
		}
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);

		StartBackground();

		if (!(AllocaStreamViewers(m_nRow * m_nCol))){
			pthread_mutex_unlock(&m_mutex);
			Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
			web_show_xml_cmd_response(conn, "stop_desktop_extender", "0", "errore durante l'avvio dei viewer");
			return;
		}
		SaveStatus();
		g_logger.Log(ENG_LOG_WARNING, "Ripristinata la modalita' quad");

		//si sbloccano gli altri thread
		pthread_mutex_unlock(&m_mutex);	
	}else if(previousMode == MODE_DESKTOP){
		//si mostra la barra di windows
		ShowTaskbar();

		if (!LoadStatus(MODE_DESKTOP)){	
			Log(ENG_LOG_ERR, "Impossibile ripristinare la modalita' desktop");
			return;
		}

		//si ammazza il background
		StopBackground();

		m_nRow = 1;
		m_nCol = 1;
		if (!(AllocaDesktopMode())){
			Log(ENG_LOG_ERR, "Impossibile avviare il client desktop");
			return;
		}
		SaveStatus();
		g_logger.Log(ENG_LOG_WARNING, "Ripristinata la modalita' desktop");

	}else if(previousMode == MODE_FREESTANDING){
		if (!LoadStatus(MODE_FREESTANDING)){	
			Log(ENG_LOG_ERR, "Impossibile ripristinare la modalita' freestanding");
			return;
		}
		StartBackground();

		if (!(AllocaFreestandingViewers())){
			Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
			return;
		}
		SaveStatus();
		g_logger.Log(ENG_LOG_WARNING, "Ripristinata la modalita' freestanding");

	}else{
		g_logger.Log(ENG_LOG_WARNING, "Nessuna modalita' da ripristinare: %d", previousMode);
	}



	g_logger.Log(ENG_LOG_WARNING, "Eseguita una richiesta di stop_desktop_extender");
	web_show_xml_cmd_response(conn, "stop_desktop_extender", "1", "");
}



/*
*	non blocca i thread
*/
bool CQuadManager::ChangeManagerMode(int newMode)
{
	if(newMode == MODE_BROWSER){
		KillBrowsers();

		SetCurrentMode(MODE_BROWSER);

		//si toglie la barra di windows
		HideTaskbar();
		//si ammazza il background
		StopBackground();

		m_nRow = 1;
		m_nCol = 1;
		if (!(AllocaBrowserViewer())){
			Log(ENG_LOG_ERR, "Impossibile avviare il browser");
			return false;
		}

		if (!(m_pViewerArray[0]->StartBrowser())){
			Log(ENG_LOG_WARNING, "errore nell'avvio del browser");
			return false;
		}

		//si salva lo stato del manager
		//in modo da poter riprendere il tutto se riavvia
		SaveStatus();

	}else if(newMode == MODE_QUAD){
		if (!LoadStatus(MODE_QUAD)){	
			Log(ENG_LOG_ERR, "Impossibile ripristinare i viewers");
			return false;
		}
		//si toglie la barra di windows
		HideTaskbar();
		StartBackground();

		if (!(AllocaStreamViewers(m_nRow * m_nCol))){
			Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
			return false;
		}
		SaveStatus();

	}else if(newMode == MODE_DESKTOP){
		//si mostra la barra di windows
		ShowTaskbar();

		if (!LoadStatus(MODE_DESKTOP)){	
			Log(ENG_LOG_ERR, "Impossibile ripristinare la modalita' desktop");
			return false;
		}

		//si ammazza il background
		StopBackground();

		m_nRow = 1;
		m_nCol = 1;
		if (!(AllocaDesktopMode())){
			Log(ENG_LOG_ERR, "Impossibile avviare il client desktop");
			return false;
		}
		SaveStatus();

	}else if(newMode == MODE_FREESTANDING){
		if (!LoadStatus(MODE_FREESTANDING)){	
			Log(ENG_LOG_ERR, "Impossibile ripristinare la modalita' freestanding");
			return false;
		}
		StartBackground();

		if (!(AllocaFreestandingViewers())){
			Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
			return false;
		}
		SaveStatus();

	}else if(newMode == MODE_ALARM){
		SetCurrentMode(MODE_ALARM);

		//si toglie la barra di windows
		HideTaskbar();
		StartBackground();

		if (!(AllocaAlarmViewers())){
			Log(ENG_LOG_ERR, "Impossibile inizializzare i %d viewers", m_nNumViewers);
			return false;
		}
		SaveStatus();
	}else if(newMode == MODE_DESKEXTEND){
		SetCurrentMode(MODE_DESKEXTEND);
		//si toglie la barra di windows
		HideTaskbar();
		if (!(AllocaDesktopExtender())){
			Log(ENG_LOG_ERR, "Impossibile avviare il DesktopExtender");
			return false;
		}	
		if (!(m_pViewerArray[0]->StartDesktopExtender())){
			Log(ENG_LOG_ERR, "errore nell'avvio del DesktopExtender");
			return false;
		}
	}
	return true;
}



/*
*	non blocca i thread
*/
bool CQuadManager::ExitFromAlarmMode(void)
{
	if(m_nCurrentMode != MODE_ALARM){
		g_logger.Log(ENG_LOG_INFO, "not in ALARM mode");
		return true;
	}

	//si esce dalla modalita' allarmi
	int previousMode = GetPreviousMode();
	if(previousMode == MODE_UNKNOWN)
		previousMode = MODE_QUAD;

	if(previousMode == MODE_BROWSER){
		KillBrowsers();

		SetPreviousMode(MODE_UNKNOWN);
		SetCurrentMode(MODE_BROWSER);

		//si ammazza il background
		StopBackground();

		m_nRow = 1;
		m_nCol = 1;
		if (!(AllocaBrowserViewer())){
			Log(ENG_LOG_ERR, "Impossibile avviare il browser");
			return false;
		}

		if (!(m_pViewerArray[0]->StartBrowser())){
			Log(ENG_LOG_WARNING, "errore nell'avvio del browser");
			return false;
		}

		//si salva lo stato del manager
		//in modo da poter riprendere il tutto se riavvia
		SaveStatus();

	}else if(previousMode == MODE_QUAD){
		if (!LoadStatus(MODE_QUAD)){	
			Log(ENG_LOG_ERR, "Impossibile ripristinare i viewers");
			return false;
		}
		StartBackground();

		if (!(AllocaStreamViewers(m_nRow * m_nCol))){
			Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
			return false;
		}
		SaveStatus();

	}else if(previousMode == MODE_DESKTOP){
		//si mostra la barra di windows
		ShowTaskbar();

		if (!LoadStatus(MODE_DESKTOP)){	
			Log(ENG_LOG_ERR, "Impossibile ripristinare la modalita' desktop");
			return false;
		}

		//si ammazza il background
		StopBackground();

		m_nRow = 1;
		m_nCol = 1;
		if (!(AllocaDesktopMode())){
			Log(ENG_LOG_ERR, "Impossibile avviare il client desktop");
			return false;
		}
		SaveStatus();

	}else if(previousMode == MODE_FREESTANDING){
		if (!LoadStatus(MODE_FREESTANDING)){	
			Log(ENG_LOG_ERR, "Impossibile ripristinare la modalita' freestanding");
			return false;
		}
		StartBackground();

		if (!(AllocaFreestandingViewers())){
			Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
			return false;
		}
		SaveStatus();

	}
	return true;
}
/*
*	non blocca i thread
*/
bool CQuadManager::InitAlarmMode(void)
{
	bool needChangeMode = false;
	switch(m_nCurrentMode)
	{
		case MODE_ALARM:
			g_logger.Log(ENG_LOG_DEBUG, "applicazione gia' in modalita' alarm");
			return true;
		case MODE_BROWSER:

			if((m_pViewerArray)&&(m_pViewerArray[0]))
				m_pViewerArray[0]->StopBrowser();

			KillBrowsers();

			g_logger.Log(ENG_LOG_DEBUG, "si passa dalla modalita' MODE_BROWSER alla MODE_ALARM");
			SetPreviousMode(MODE_BROWSER);
			needChangeMode = true;
			break;
		case MODE_FREESTANDING:
			g_logger.Log(ENG_LOG_DEBUG, "si passa dalla modalita' MODE_FREESTANDING alla MODE_ALARM");
			SetPreviousMode(MODE_FREESTANDING);
			needChangeMode = true;
			break;
		case MODE_VIDEOWALL:
			g_logger.Log(ENG_LOG_DEBUG, "si passa dalla modalita' MODE_VIDEOWALL alla MODE_ALARM");
			SetPreviousMode(MODE_UNKNOWN);
			needChangeMode = true;
			break;
		case MODE_DESKTOP:
			g_logger.Log(ENG_LOG_DEBUG, "si passa dalla modalita' MODE_DESKTOP alla MODE_ALARM");
			SetPreviousMode(MODE_DESKTOP);
			needChangeMode = true;
			//si toglie la barra di windows
			HideTaskbar();
			break;
		case MODE_QUAD:
			g_logger.Log(ENG_LOG_DEBUG, "si passa dalla modalita' MODE_QUAD alla MODE_ALARM");
			SetPreviousMode(MODE_QUAD);
			needChangeMode = true;
			break;
		default:
			g_logger.Log(ENG_LOG_ERR, "applicazione in modalita' sconosciuta: %d", GetCurrentMode());
			SetPreviousMode(MODE_UNKNOWN);
			needChangeMode = true;
			break;
	}
	if(needChangeMode){
		SetCurrentMode(MODE_ALARM);

		StartBackground();

		if (!(AllocaAlarmViewers())){
			Log(ENG_LOG_ERR, "Impossibile inizializzare i %d viewers", m_nNumViewers);
			return false;
		}
		SaveStatus();
	}
	return true;
}

void CQuadManager::web_manage_alarm_start_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	std::string sValue = "";
	std::string sType = "xml";
	std::string sEventId = "";
	std::string sCodec;
	std::string sPlaylist_url;
	std::string sHbtUrl;
	std::string sJgp_url, sVideoAddr, sVideoPort, sTunnelUrl, sMediaType, sRtsp_url;
	std::string sC_tel = "";
	std::string sLabel, sLabel2, sExtraInfo;
	std::string sBorderColor, sBorderSize;
	std::string sLogo;
	std::string sAlarmTimeout;
	int nAlarmTimeout = -1;

	std::string method(request_info->request_method);
	std::string postdata="";
	bool isRolling = false;
	vod_service vod;

	char content_length[1025];
	memset(content_length, 0x00, sizeof(content_length));
	const char *content_length_header;

	if ((content_length_header = mg_get_header(conn, "Content-Length")) == NULL || sscanf(content_length_header, "%1024[^:]", content_length) == 0) {
		g_logger.Log(ENG_LOG_DEBUG, "web_manager_callback impossibile ricavare Content-Length dalla chiamata");
	}else{
		g_logger.Log(ENG_LOG_DEBUG, "Content-Length = %s", content_length);
	}
	int buffer_length = 1000;
	if((content_length)&&(strlen(content_length) > 0)){
		try{
			buffer_length = atoi(content_length) + 1;
		}catch(...){}
	}


	if (method == "POST") {
		try{
			//reading the post data that comes in
			int bytes = 0;
			char buffer[513];
			std::ostringstream os;
			memset(buffer, 0x00, sizeof(buffer));
			while ((bytes = mg_read(conn, buffer, sizeof (buffer)-1)) > 0) {
				os << buffer;
				memset(buffer, 0x00, sizeof(buffer));
				if(bytes < 512)
					break;
			}
			postdata = os.str();
/*
			if ( !postdata.empty()) {
				//trim trailing spaces
				postdata.erase(postdata.find_last_not_of("\n\r\t")+1);
			}
*/
		}catch(...)
		{
			postdata = std::string("");
		}
	}

	try{
		std::string sRolling = web_get_param_post(request_info, postdata.c_str(), "rolling");
		isRolling = (!sRolling.empty()) && (sRolling == "1");

		sEventId = web_get_param_post(request_info, postdata.c_str(), "event_id");
		if ( sEventId.empty() ) {
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_start senza il parametro 'event_id'");
			web_show_xml_cmd_response(conn, "alarm_start", "0", "Specificare event_id");
			return;
		}
		g_logger.Log(ENG_LOG_DEBUG, "event_id = %s", sEventId.c_str());


		sHbtUrl = web_get_param_post(request_info, postdata.c_str(), "hbt_url");
		url_decode(sHbtUrl);

		sCodec = web_get_param_post(request_info, postdata.c_str(), "codec");
		if ((!isRolling) && ( !sCodec.empty() )) {

			if (sCodec != CODEC_JPG && 
				sCodec != CODEC_MP1 && 
				sCodec != CODEC_MP4 && 
				sCodec != CODEC_MP4CS && 
				sCodec != CODEC_H264 && 
				sCodec != CODEC_H265 && 
				sCodec != CODEC_MJPEG_RTSP && 
				sCodec != CODEC_UDP_MULTICAST && 
				sCodec != CODEC_RTP_URL && 
				sCodec != CODEC_WEB_URL && 
				sCodec != CODEC_WEB_IMG){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_start con codec non supportato: %s", sCodec.c_str());
				web_show_xml_cmd_response(conn, "alarm_start", "0", "codec non supportato");
				return;
			}
			if (sCodec == CODEC_JPG){
				sJgp_url = web_get_param_post(request_info, postdata.c_str(), "jpg_url");
				sMediaType = std::string("unicast");
				if (sJgp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_start per codec jpg_url con parametro jpg_url non specificato");
					web_show_xml_cmd_response(conn, "alarm_start", "0", "jpg_url non specificato");
					return;
				}
				url_decode(sJgp_url);
			}else if ((sCodec == CODEC_H264)||(sCodec == CODEC_H265)||(sCodec == CODEC_MP4)||(sCodec == CODEC_MJPEG_RTSP)){
				sRtsp_url = web_get_param_post(request_info, postdata.c_str(), "rtsp_url");
				sMediaType = std::string("unicast");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_start per codec %s con parametro rtsp_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "alarm_start", "0", "rtsp_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
				sTunnelUrl = web_get_param_post(request_info, postdata.c_str(), "tunnel_url");
				url_decode(sTunnelUrl);
				m_VodManager.FindService(sRtsp_url, vod);
			}else if (sCodec == CODEC_RTP_URL){
				sMediaType = web_get_param_post(request_info, postdata.c_str(), "media");
				if (sMediaType.empty() || sMediaType == "multicast"){
					sMediaType = std::string("multicast");  
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast", sCodec.c_str());
				}else if (sMediaType == "unicast"){
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo unicast", sCodec.c_str());
				}else{
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_start per codec rtp con parametro media non corretto");
					web_show_xml_cmd_response(conn, "alarm_start", "0", "parametro media non specificato correttamente");
					return;
				}
				sRtsp_url = web_get_param_post(request_info, postdata.c_str(), "live_url");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_start per codec %s con parametro live_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "alarm_start", "0", "live_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
			}else if ( (sCodec == CODEC_MP1) || (sCodec == CODEC_MP4CS) || (sCodec == CODEC_UDP_MULTICAST)){
				sMediaType = web_get_param_post(request_info, postdata.c_str(), "media");
				if (sMediaType.empty() || sMediaType == "multicast"){
					sMediaType = std::string("multicast");  
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast", sCodec.c_str());
					
					sVideoAddr = web_get_param_post(request_info, postdata.c_str(), "videoaddr");
					sVideoPort = web_get_param_post(request_info, postdata.c_str(), "videoport");
					if (sVideoAddr.empty() || sVideoPort.empty() || atoi(sVideoPort.c_str()) == 0){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_start per codec mp1, mp4_rtpxqt o udp con parametri video_addr video_port non corretto");
						web_show_xml_cmd_response(conn, "alarm_start", "0", "parametri video_addr e video_port non specificati correttamente");
						return;
					}
				}else if (sMediaType == "unicast"){
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo unicast", sCodec.c_str());
					
					sTunnelUrl = web_get_param_post(request_info, postdata.c_str(), "tunnel_url");
					if (sTunnelUrl.empty()){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_start per codec mp1 o mp4_rtpxqt con parametro tunnel_url non corretto");
						web_show_xml_cmd_response(conn, "alarm_start", "0", "parametro tunnel_url non specificato correttamente");
						return;
					}
					url_decode(sTunnelUrl);
					Log(ENG_LOG_DEBUG, "Ricevuta una richiesta con tunneler %s", sTunnelUrl.c_str());
				}else{
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_start per codec mp1 o mp4_rtpxqt con parametro media non corretto");
					web_show_xml_cmd_response(conn, "alarm_start", "0", "parametro media non specificato correttamente");
					return;
				}
			}

		}

		sC_tel = web_get_param_post(request_info, postdata.c_str(), "c_tel");
		if (!sC_tel.empty()){
			g_logger.Log(ENG_LOG_DEBUG, "c_tel = %s", sC_tel.c_str());
		}
			


		sValue = web_get_param_post(request_info, postdata.c_str(), "type");
		if ( !sValue.empty() ){
			sType = sValue;
			g_logger.Log(ENG_LOG_DEBUG, "type = %s", sValue.c_str());
		}
		
		sLabel = web_get_param_post(request_info, postdata.c_str(), "label");
		if (!sLabel.empty()){
			g_logger.Log(ENG_LOG_DEBUG, "label = %s", sLabel.c_str());
		}
		sLabel2 = web_get_param(request_info, "label2");

		sExtraInfo = web_get_param_post(request_info, postdata.c_str(), "extra_info", postdata.size());
		if (!sExtraInfo.empty()){
			g_logger.Log(ENG_LOG_DEBUG, "extra_info = %s", sExtraInfo.c_str());
		}
		
		sBorderColor = web_get_param_post(request_info, postdata.c_str(), "border_color");
		if (!sBorderColor.empty()){
			Log(ENG_LOG_DEBUG, "border_color = %s", sBorderColor.c_str());
		}
		
		sBorderSize = web_get_param_post(request_info, postdata.c_str(), "border_size");
		if (!sBorderSize.empty()){
			Log(ENG_LOG_DEBUG, "border_size = %s", sBorderSize.c_str());
		}
		
		sLogo = web_get_param_post(request_info, postdata.c_str(), "icon");
		if (!sLogo.empty()){
			Log(ENG_LOG_DEBUG, "icon = %s", sLogo.c_str());
		}



		sAlarmTimeout = web_get_param(request_info, "alarm_timeout");
		if ( (!sAlarmTimeout.empty()) && (CStringUtil::is_number(sAlarmTimeout))) {
			nAlarmTimeout = atoi(sAlarmTimeout.c_str());
		}

	}catch(...)
	{
		Log(ENG_LOG_WARNING, "Eccezione in web_manage_alarm_start_request");
		web_show_xml_cmd_response(conn, "alarm_start", "0", "Errore in <alarm_start>");
		return;
	}

	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if(!InitAlarmMode()){
		web_show_xml_cmd_response(conn, "alarm_start", "0", "Errore in <InitAlarmMode>");
		//si sbloccano gli altri thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}

	CViewerManager* pViewer = GetViewerByEventId(sEventId);
	if(pViewer != NULL){
		Log(ENG_LOG_DEBUG, "Trovato vecchio allarme: lo rinnovo");
		//si ferma il vecchio allarme
		pViewer->StopAlarmViewer();
	}else{
		pViewer = GetFreeViewer();
	}
	if(pViewer == NULL){
		web_show_xml_cmd_response(conn, "alarm_start", "0", "nessun viewer libero");
		//si sbloccano gli altri thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}
	std::string sViewer_id = CStringUtil::to_string(pViewer->GetId());

	pViewer->SetVOD(vod);

	if(isRolling){
		std::string inst = "";
		if(g_config.m_nInstance > 0)
			inst =  CStringUtil::to_string(g_config.m_nInstance) + string("_");
		std::string playlistpath = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("alarm_") + inst + sViewer_id + string(".xml");
		sPlaylist_url = playlistpath;
		if(sType == "xml"){ //xml
			try{
				sValue = web_get_param_post(request_info, postdata.c_str(), "xml", postdata.size());
				if ( sValue.empty() ){
					g_logger.Log(ENG_LOG_NOTICE, "comandata una alarm_start senza xml");
					web_show_xml_cmd_response(conn, "alarm_start", "0", "None xml found");
					//si sbloccano gli altri thread
					pthread_mutex_unlock(&m_mutex);
					return;
				}
				g_logger.Log(ENG_LOG_DEBUG, "xml size = %d", sValue.size());

				char* xml;
				xml = (char *)malloc(sValue.length()+2);
				memset(xml, 0x00, sValue.length()+2);
				memcpy(xml, sValue.c_str(), sValue.size());
	//			g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "%s", xml);  //non stampare l'xml: potrebbe essere troppo lungo e schiantare

				FILE* f1;
				f1=fopen(playlistpath.c_str(), "w");
				if(f1==NULL)
				{
					g_logger.Log(ENG_LOG_ERR, "alarm_start: Failed to save rolling into %s", playlistpath.c_str() );
					web_show_xml_cmd_response(conn, "alarm_start", "0", "Failed to save rolling");
					//si sbloccano gli altri thread
					pthread_mutex_unlock(&m_mutex);
					return;
				}

				fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n", f1);

				rapidxml::xml_document<> doc;
				rapidxml::xml_node<> * root_node;


				// Parse the xml into doc 
				g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "parsing xml of size %d", strlen(xml));

				// Parse the xml into doc 
				doc.parse<0>(xml);

				// Find our root node
				root_node = doc.first_node("TLCLIST");
				if(root_node)
				{
					fputs("<TLCLIST", f1);
					for (rapidxml::xml_attribute<> *attr = root_node->first_attribute();
						 attr; attr = attr->next_attribute())
					{
						if(strstr(attr->name(), "rollname") != NULL)
							fprintf(f1, " %s=\"%s\"", attr->name(), utf8_encode(std::string(attr->value())).c_str());
						else
							fprintf(f1, " %s=\"%s\"", attr->name(), attr->value());
					}
					fputs(" >\n", f1);

					// Iterate over the <TLC> nodes
					rapidxml::xml_node<> * tlc_node = root_node->first_node("TLC");
					for ( ; tlc_node; tlc_node = tlc_node->next_sibling())
		//			for (rapidxml::xml_node<> * tlc_node = root_node->first_node("TLC"); tlc_node; tlc_node = tlc_node->next_sibling())
					{
						rapidxml::xml_attribute<> * url = tlc_node->first_attribute("url");
						if(url == NULL){
							continue;
						}
						std::string t_url = std::string(url->value());

						rapidxml::xml_attribute<> * c_tel = tlc_node->first_attribute("c_tel");
						std::string t_c_tel = "";
						if(c_tel != NULL){
							t_c_tel = std::string(c_tel->value());
						}
						
						rapidxml::xml_attribute<> * t_des = tlc_node->first_attribute("t_des");
						std::string t_t_des = "";
						if(t_des != NULL){
							t_t_des = std::string(t_des->value());
							url_decode(t_t_des);
						}
						
						rapidxml::xml_attribute<> * duration = tlc_node->first_attribute("duration");
						std::string t_duration = std::string("60");
						if(duration != NULL){
							t_duration = std::string(duration->value());
						}
					
						rapidxml::xml_attribute<> * t_tunnel_url = tlc_node->first_attribute("tunnel_url");
						std::string t_t_tunnel_url = "";
						if(t_tunnel_url != NULL){
							t_t_tunnel_url = std::string(t_tunnel_url->value());
						}

						fprintf(f1, "<TLC url=\"%s\" c_tel=\"%s\" duration=\"%s\" t_des=\"%s\" tunnel_url=\"%s\"></TLC>\n", utf8_encode(t_url).c_str(), t_c_tel.c_str(), t_duration.c_str(), utf8_encode(t_t_des).c_str(), utf8_encode(t_t_tunnel_url).c_str());
						g_logger.Log(ENG_LOG_DEBUG, "<TLC c_tel='%s' url='%s' duration='%s' t_des='%s' tunnel_url='%s'/>", t_c_tel.c_str(), utf8_encode(t_url).c_str(), t_duration.c_str(), utf8_encode(t_t_des).c_str(), utf8_encode(t_t_tunnel_url).c_str());
	//					url_decode(t_t_des);

	//					if(!t_c_tel.empty()){
	//						if(!sC_tel.empty())
	//							sC_tel = sC_tel + std::string(",") + t_c_tel;
	//						else
	//							sC_tel = t_c_tel;
	//					}

					}
				}else{
					fputs("<TLCLIST>\n", f1);
				}
				fputs("</TLCLIST>\n", f1);
				fclose(f1);		
				doc.clear();
				free(xml);

			}catch(...){
				g_logger.Log(ENG_LOG_ERR, "alarm_start - error on parse xml");
				web_show_xml_cmd_response(conn, "alarm_start", "0", "error on parse xml");
				//si sbloccano gli altri thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

		}else if(sType == "json"){ //json
			//json non implementato
			g_logger.Log(ENG_LOG_ERR, "alarm_start - json non implementato");
			web_show_xml_cmd_response(conn, "alarm_start", "0", "json non implementato");
			//si sbloccano gli altri thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}else{
			g_logger.Log(ENG_LOG_ERR, "alarm_start - parametri mancanti [type=%s]", sType.c_str());
			web_show_xml_cmd_response(conn, "alarm_start", "0", "parametri mancanti");
			return;
		}
	}


	try
	{

		bool needRealloc = false;
		bool gotFree = false;
		int nActiveViewers = 0;

		if (m_pViewerArray != NULL)
		{	
			for (int i=0 ; i<m_nNumViewers; i++){
				if (m_pViewerArray[i] != NULL){
					if (!m_pViewerArray[i]->IsFree()){
						nActiveViewers++;
					}
				}
			}
		}
		//ci si aggiunge anche il prossimo
		nActiveViewers++;

		int nCol = m_nCol;
		int nRow = m_nRow;
		if(nActiveViewers > 12){
			nCol = 4;
			nRow = 4;
		}else if(nActiveViewers > 9){
			nCol = 4;
			nRow = 3;
		}else if(nActiveViewers > 6){
			nCol = 3;
			nRow = 3;
		}else if(nActiveViewers > 4){
			nCol = 3;
			nRow = 2;
		}else if(nActiveViewers > 1){
			nCol = 2;
			nRow = 2;
		}else{
			nCol = 1;
			nRow = 1;
		}

		double nViewersize_w = (100.0 / nCol);
		double nViewersize_h = (100.0 / nRow);
		double nViewersize_x = 0.0;
		double nViewersize_y = 0.0;
		Log(ENG_LOG_DEBUG, "Dimensioni percentuali : [%f x %f]", nViewersize_w, nViewersize_h);

		double newViewer_x = 0.0;
		double newViewer_y = 0.0;


		bool repos = (nCol != m_nCol) || (nRow != m_nRow);

		//si riposizionano i viewer, se del caso
//		if( (nCol != m_nCol) || (nRow != m_nRow) ){
			m_nCol = nCol;
			m_nRow = nRow;

			if (m_pViewerArray != NULL)
			{	
				for(int i=0; i<m_nRow; i++){
					for (int j=0; j<m_nCol; j++){

						// m_nIdMatrix[j][i]);

						if ((m_pViewerArray[(j+(i*m_nCol))] != NULL) && repos && (!m_pViewerArray[(j+(i*m_nCol))]->IsFree())){
							Log(ENG_LOG_DEBUG_PARANOIC, "KillViewer %d ..", (j+(i*m_nCol)));
							if(!m_pViewerArray[(j+(i*m_nCol))]->KillViewer()){
								Log(ENG_LOG_CRIT, "Errore durante il riavvio del viewer %d", (j+(i*m_nCol)));
							}
							Log(ENG_LOG_DEBUG, "StartAlarmViewer %d ..", (j+(i*m_nCol)));	
							nViewersize_x = j * (100.0 / nCol);
							nViewersize_y = i * (100.0 / nRow);

							Log(ENG_LOG_DEBUG, "riavvio del viewer %d nella posizione [%f, %f] per le dimensioni [%f x %f]", (j+(i*m_nCol)), nViewersize_x, nViewersize_y, nViewersize_w, nViewersize_h);
							if (!m_pViewerArray[(j+(i*m_nCol))]->StartAlarmViewer(nViewersize_x, nViewersize_y, nViewersize_w, nViewersize_h)){
								Log(ENG_LOG_CRIT, "Errore durante l'avvio del viewer %d", (j+(i*m_nCol)));
								//si sbloccano gli altri thread
								pthread_mutex_unlock(&m_mutex);
								web_show_xml_cmd_response(conn, "alarm_start", "0", "errore durante l'avvio dei viewer");
								return;
							}
							Log(ENG_LOG_DEBUG, "StartAlarmViewer %d done", (j+(i*m_nCol)));	
						}
//						if(m_nIdMatrix[j][i] == pViewer->GetId()){
						if((j+(i*m_nCol)) == pViewer->GetId()){
							newViewer_x = j * (100.0 / nCol);
							newViewer_y = i * (100.0 / nRow);
						}
					}
				}




/*
				for (int i=0 ; i<m_nNumViewers; i++){
					if ((m_pViewerArray[i] != NULL) && (!m_pViewerArray[i]->IsFree())){
						Log(ENG_LOG_DEBUG_PARANOIC, "KillViewer %d ..", i);
						if(!m_pViewerArray[i]->KillViewer()){
							Log(ENG_LOG_CRIT, "Errore durante il riavvio del viewer %d", i);
						}
						Log(ENG_LOG_DEBUG_PARANOIC, "StartAlarmViewer %d ..", i);	
						nViewersize_x = m_nPosX_array[i] * (100.0 / nCol);
						nViewersize_y = m_nPosY_array[i] * (100.0 / nRow);

						if (!m_pViewerArray[i]->StartAlarmViewer(nViewersize_x, nViewersize_y, nViewersize_w, nViewersize_h)){
							Log(ENG_LOG_CRIT, "Errore durante l'avvio del viewer %d",i);
							web_show_xml_cmd_response(conn, "alarm_start", "0", "errore durante l'avvio dei viewer");
							return;
						}
						Log(ENG_LOG_DEBUG_PARANOIC, "StartAlarmViewer %d done", i);	
					}
				}
*/
			}
//		}

		nViewersize_x = m_nPosX_array[pViewer->GetId()] * (100.0 / nCol);
		nViewersize_y = m_nPosY_array[pViewer->GetId()] * (100.0 / nRow);

		if(!sLabel2.empty()) pViewer->SetLabel2(sLabel2);

		if(isRolling){
			if (!(pViewer->StartAlarmRolling(newViewer_x, newViewer_y, nViewersize_w, nViewersize_h,
											sPlaylist_url, sLabel, sC_tel, 
											sBorderColor, sBorderSize,
											sEventId, sExtraInfo,
											sLogo,
											nAlarmTimeout))){
					Log(ENG_LOG_WARNING, "errore nell'avvio del viewer %d", pViewer->GetId());
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				web_show_xml_cmd_response(conn, "alarm_start", "0", "errore durante l'avvio del viewer");
				return;
			}
		}else{
			Log(ENG_LOG_DEBUG, "avvio del viewer %d nella posizione [%f, %f] per le dimensioni [%f x %f]", pViewer->GetId(), newViewer_x, newViewer_y, nViewersize_w, nViewersize_h);
			if (!(pViewer->StartAlarmViewer(newViewer_x, newViewer_y, nViewersize_w, nViewersize_h,
											sCodec, sRtsp_url, sJgp_url, 
											sVideoAddr, atoi(sVideoPort.c_str()), sTunnelUrl, sMediaType, sLabel, sC_tel, 
											sBorderColor, sBorderSize,
											sHbtUrl,
											sEventId, sExtraInfo,
											sLogo,
											nAlarmTimeout))){
				Log(ENG_LOG_WARNING, "errore nell'avvio del viewer %d", pViewer->GetId());
				web_show_xml_cmd_response(conn, "alarm_start", "0", "errore durante l'avvio del viewer");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
		}

		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);

		web_show_xml_cmd_response(conn, "alarm_start", "1", "");
		return;
	}catch(...)
	{
		Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_rolling_request");
		web_show_xml_cmd_response(conn, "alarm_start", "0", "Errore in <alarm_start>");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);

	web_show_xml_cmd_response(conn, "alarm_start", "0", "Alarm not started");
	return;


}



void CQuadManager::web_manage_start_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
	switch(m_nCurrentMode)
	{
		case MODE_BROWSER:
			m_pViewerArray[0]->StopBrowser();
			KillBrowsers();
			break;
		case MODE_ALARM:
			CleanAlarms();
			break;
		case MODE_DESKTOP:
			//si toglie la barra di windows
			HideTaskbar();
			break;
		case MODE_VIDEOWALL:
		case MODE_QUAD:
		case MODE_DESKEXTEND:
			break;
		case MODE_FREESTANDING:
		default:
			//si sbloccano gli altri thread
			pthread_mutex_unlock(&m_mutex);
			web_show_xml_cmd_response(conn, "start_fs", "1", "applicazione gia' in modalita' freestanding");
			return;
	}

	if (!LoadStatus(MODE_FREESTANDING)){	
		//si sbloccano gli altri thread
		pthread_mutex_unlock(&m_mutex);
		web_show_xml_cmd_response(conn, "start_fs", "0", "errore durante il ripristino dei viewers");
		return;
	}

	StartBackground();

	if (!(AllocaFreestandingViewers())){
		//si sbloccano gli altri thread
		pthread_mutex_unlock(&m_mutex);
		Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
		web_show_xml_cmd_response(conn, "start_fs", "0", "errore durante l'avvio dei viewer");
		return;
	}
	SaveStatus();

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);

	g_logger.Log(ENG_LOG_WARNING, "Eseguita una richiesta di start_fs");
	web_show_xml_cmd_response(conn, "start_fs", "1", "");
}

void CQuadManager::web_manage_stop_desktop_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if (!LoadStatus(MODE_QUAD)){	
		web_show_xml_cmd_response(conn, "stop_desktop", "0", "errore durante il ripristino dei viewers");
		return;
	}
	//si toglie la barra di windows
	HideTaskbar();
	StartBackground();

	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);


	if (!(AllocaStreamViewers(m_nRow * m_nCol))){
		pthread_mutex_unlock(&m_mutex);
		Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
		web_show_xml_cmd_response(conn, "stop_desktop", "0", "errore durante l'avvio dei viewer");
		return;
	}
	SaveStatus();

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);

	g_logger.Log(ENG_LOG_WARNING, "Eseguita una richiesta di stop_desktop");
	web_show_xml_cmd_response(conn, "stop_desktop", "1", "");
}

void CQuadManager::web_manage_start_desktop_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
	switch(m_nCurrentMode)
	{
		case MODE_BROWSER:
			SetPreviousMode(MODE_BROWSER);
			m_pViewerArray[0]->StopBrowser();
			KillBrowsers();
			break;
		case MODE_ALARM:
			SetPreviousMode(MODE_UNKNOWN);
			CleanAlarms(); 
			break;
		case MODE_VIDEOWALL:
		case MODE_DESKEXTEND:
			SetPreviousMode(MODE_UNKNOWN);
			break;
		case MODE_QUAD:
		case MODE_FREESTANDING:
			SetPreviousMode(GetCurrentMode());
			break;
		case MODE_DESKTOP:
		default:
			//si sbloccano gli altri thread
			pthread_mutex_unlock(&m_mutex);
			web_show_xml_cmd_response(conn, "start_desktop", "1", "applicazione gia' in modalita' desktop");
			return;
	}
	ShowTaskbar(); //si mostra la barra di windows

	if (!LoadStatus(MODE_DESKTOP)){	
		//si sbloccano gli altri thread
		pthread_mutex_unlock(&m_mutex);
		web_show_xml_cmd_response(conn, "start_desktop", "0", "errore durante il ripristino della modalita' desktop");
		return;
	}

	//si ammazza il background
	StopBackground();

	m_nRow = 1;
	m_nCol = 1;
	if (!(AllocaDesktopMode())){
		//si sbloccano gli altri thread
		pthread_mutex_unlock(&m_mutex);
		Log(ENG_LOG_ERR, "Impossibile avviare il client desktop");
		web_show_xml_cmd_response(conn, "start_desktop", "0", "errore durante l'avvio della modalita' desktop");
		return;
	}
	SaveStatus();

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);

	// si forza la cattura dello snapshot
	m_timeLastSnapshot = 0;
	GetViewersSnapshot();

	g_logger.Log(ENG_LOG_WARNING, "Eseguita una richiesta di start_desktop");
	web_show_xml_cmd_response(conn, "start_desktop", "1", "");
}

void CQuadManager::web_manage_connect_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sCodec;
	string sJgp_url, sVideoAddr, sVideoPort, sTunnelUrl, sMediaType, sRtsp_url;
	string sC_tel;
	string sLabel, sLabel2, sExtraInfo;
	string sBorderColor, sBorderSize;
	string sUrl, sPostdata, sRefreshrate;
	int nRefreshrate=-1;
	std::string sVideowallId;
	string sX, sY, sW, sH;
	double nX, nY, nW, nH;
	string sZoomX, sZoomY, sZoomW, sZoomH;
	double nZoomX, nZoomY, nZoomW, nZoomH;
	string sHbtUrl;

//	string sZoomRows, sZoomCols, sZoomRow, sZoomCol;
//	int nZoomRows, nZoomCols, nZoomRow, nZoomCol;
	if(request_info->query_string)
	{
		try{
			sHbtUrl = web_get_param(request_info, "hbt_url");
			url_decode(sHbtUrl);
			sCodec = web_get_param(request_info, "codec");
			if ( sCodec.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs senza il parametro 'codec'");
				web_show_xml_cmd_response(conn, "connect_fs", "0", "Specificare codec");
				return;
			}
			if (sCodec != CODEC_JPG && 
				sCodec != CODEC_MP1 && 
				sCodec != CODEC_MP4 && 
				sCodec != CODEC_MP4CS && 
				sCodec != CODEC_H264 && 
				sCodec != CODEC_H265 && 
				sCodec != CODEC_MJPEG_RTSP && 
				sCodec != CODEC_UDP_MULTICAST && 
				sCodec != CODEC_RTP_URL && 
				sCodec != CODEC_WEB_URL && 
				sCodec != CODEC_WEB_IMG){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per 'connect' non supportato: %s", sCodec.c_str());
				web_show_xml_cmd_response(conn, "connect_fs", "0", "codec non supportato");
				return;
			}
			if (sCodec == CODEC_JPG){
				sJgp_url = web_get_param(request_info, "jpg_url");
				sMediaType = std::string("unicast");
				if (sJgp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per codec jpg_url con parametro jpg_url non specificato");
					web_show_xml_cmd_response(conn, "connect_fs", "0", "jpg_url non specificato");
					return;
				}
				url_decode(sJgp_url);
			}else if (sCodec == CODEC_MP4){
				sRtsp_url = web_get_param(request_info, "rtsp_url");
				sMediaType = std::string("unicast");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per codec %s con parametro rtsp_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "connect_fs", "0", "rtsp_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
				sTunnelUrl = web_get_param(request_info, "tunnel_url");
				url_decode(sTunnelUrl);
			}else if ((sCodec == CODEC_H264)||(sCodec == CODEC_H265)||(sCodec == CODEC_MJPEG_RTSP)){
				sRtsp_url = web_get_param(request_info, "rtsp_url");
				sMediaType = std::string("unicast");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per codec %s con parametro rtsp_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "connect_fs", "0", "rtsp_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
				sTunnelUrl = web_get_param(request_info, "tunnel_url");
				url_decode(sTunnelUrl);
			}else if (sCodec == CODEC_RTP_URL){
				sMediaType = web_get_param(request_info, "media");
				if (sMediaType.empty() || sMediaType == "multicast"){
					sMediaType = std::string("multicast");  
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast", sCodec.c_str());
				}else if (sMediaType == "unicast"){
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo unicast", sCodec.c_str());
				}else{
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per codec rtp con parametro media non corretto");
					web_show_xml_cmd_response(conn, "connect_fs", "0", "parametro media non specificato correttamente");
					return;
				}
				sRtsp_url = web_get_param(request_info, "live_url");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per codec %s con parametro live_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "connect_fs", "0", "live_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
			}else if ( (sCodec == CODEC_MP1) || (sCodec == CODEC_MP4CS) || (sCodec == CODEC_UDP_MULTICAST)){
				sMediaType = web_get_param(request_info, "media");
				if (sMediaType.empty() || sMediaType == "multicast"){
					sMediaType = std::string("multicast");  
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast", sCodec.c_str());
					
					sVideoAddr = web_get_param(request_info, "videoaddr");
					sVideoPort = web_get_param(request_info, "videoport");
					if (sVideoAddr.empty() || sVideoPort.empty() || atoi(sVideoPort.c_str()) == 0){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per codec mp1, mp4_rtpxqt o udp con parametri video_addr video_port non corretto");
						web_show_xml_cmd_response(conn, "connect_fs", "0", "parametri video_addr e video_port non specificati correttamente");
						return;
					}
				}else if (sMediaType == "unicast"){
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo unicast", sCodec.c_str());
					
					sTunnelUrl = web_get_param(request_info, "tunnel_url");
					if (sTunnelUrl.empty()){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per codec mp1 o mp4_rtpxqt con parametro tunnel_url non corretto");
						web_show_xml_cmd_response(conn, "connect_fs", "0", "parametro tunnel_url non specificato correttamente");
						return;
					}
					url_decode(sTunnelUrl);
				}else{
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per codec mp1 o mp4_rtpxqt con parametro media non corretto");
					web_show_xml_cmd_response(conn, "connect_fs", "0", "parametro media non specificato correttamente");
					return;
				}
			}else if (sCodec == CODEC_WEB_URL){
				sUrl = web_get_param(request_info, "url");
				if (sUrl.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per iebrowser senza 'url' ");
					web_show_xml_cmd_response(conn, "connect_fs", "0", "Specificare url");
					return;
				}
				
				sRefreshrate = web_get_param(request_info, "refresh");
				if ( sRefreshrate.empty() || (!CStringUtil::is_number(sRefreshrate))) {
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per iebrowser senza 'refresh' ");
					sRefreshrate = string("-1");
				}
				nRefreshrate = atoi(sRefreshrate.c_str());

				std::string method(request_info->request_method);
				if (method == "POST") {
					//reading the post data that comes in
					int max_request=150000;
					int bytes = 0;
					char buffer[1000];
					while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
						sPostdata = sPostdata.append(buffer, bytes);
						if(sPostdata.length()>max_request){
							Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per iebrowser con troppi bytes in POST");
							web_show_xml_cmd_response(conn, "connect_fs", "0", "troppi bytes in POST");
							return;
						}
					}
				}else{
					char sPostData[1024];
					if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "postdata", sPostData, sizeof(sPostData)) != -1){
						if(strcmp(sPostData, "not present")!=0)
							sPostdata = string(sPostData);
					}
				}
				if ( !sPostdata.empty()) {
					Log(ENG_LOG_DEBUG_PARANOIC, "POST <%s> ", sPostdata.c_str());
				}
			}else if (sCodec == CODEC_WEB_IMG){
				sUrl = web_get_param(request_info, "url");
				if (sUrl.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per iebrowser senza 'url' ");
					web_show_xml_cmd_response(conn, "connect_fs", "0", "Specificare url");
					return;
				}
				
				sRefreshrate = web_get_param(request_info, "refresh");
				if ( sRefreshrate.empty() || (!CStringUtil::is_number(sRefreshrate))) {
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect per iebrowser senza 'refresh' ");
					sRefreshrate = string("-1");
				}
				nRefreshrate = atoi(sRefreshrate.c_str());
			}
			sC_tel = web_get_param(request_info, "c_tel");
			if (sC_tel.empty()){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs per 'c_tel' vuoto");
			}
			
			sLabel = web_get_param(request_info, "label");
			if (sLabel.empty()){
				
				Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di connect_fs per 'label' vuoto");
			}
			sLabel2 = web_get_param(request_info, "label2");

			sExtraInfo = web_get_param(request_info, "extra_info");
			if (!sExtraInfo.empty()){
				Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di connect_fs con 'extra_info' = %s", sExtraInfo.c_str());
			}
			
			sBorderColor = web_get_param(request_info, "border_color");
			if (sBorderColor.empty()){
				
				Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di connect_fs con 'border_color' vuoto");
			}
			
			sBorderSize = web_get_param(request_info, "border_size");
			if (sBorderSize.empty()){
				
				Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di connect_fs con 'border_size' vuoto");
			}

			sX = web_get_param(request_info, "x");
			if ( sX.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs senza il parametro 'x'");
				web_show_xml_cmd_response(conn, "connect_fs", "0", "Specificare x");
				return;
			}
			nX = atof(sX.c_str());
			
			sY = web_get_param(request_info, "y");
			if ( sY.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs senza il parametro 'y'");
				web_show_xml_cmd_response(conn, "connect_fs", "0", "Specificare y");
				return;
			}
			nY = atof(sY.c_str());
			
			sW = web_get_param(request_info, "w");
			if ( sW.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs senza il parametro 'w'");
				web_show_xml_cmd_response(conn, "connect_fs", "0", "Specificare w");
				return;
			}
			nW = atof(sW.c_str());
			
			sH = web_get_param(request_info, "h");
			if ( sH.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs senza il parametro 'h'");
				web_show_xml_cmd_response(conn, "connect_fs", "0", "Specificare h");
				return;
			}
			nH = atof(sH.c_str());

			if ((nX < 0.0) || (nY < 0.0) || (nW < 1.0) || (nH < 1.0) || ((nX + nW) > 100.0) || ((nY + nH) > 100.0)){
//			if ((nW < 1) || (nH < 1)){
				char temp_string[1024];
				sprintf(temp_string, "Parametri 'connect_fs' non accettabili");
				Log(ENG_LOG_WARNING, temp_string);
				web_show_xml_cmd_response(conn, "connect_fs", "0", string(temp_string));
				return;
			}




			sZoomX = web_get_param(request_info, "zoom_x");
			if ( sZoomX.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs senza il parametro 'zoom_x'");
				web_show_xml_cmd_response(conn, "connect_fs", "0", "Specificare zoom_x");
				return;
			}
			nZoomX = atof(sZoomX.c_str());
			
			sZoomY = web_get_param(request_info, "zoom_y");
			if ( sZoomY.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs senza il parametro 'zoom_y'");
				web_show_xml_cmd_response(conn, "connect_fs", "0", "Specificare zoom_y");
				return;
			}
			nZoomY = atof(sZoomY.c_str());
			
			sZoomW = web_get_param(request_info, "zoom_w");
			if ( sZoomW.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs senza il parametro 'zoom_w'");
				web_show_xml_cmd_response(conn, "connect_fs", "0", "Specificare zoom_w");
				return;
			}
			nZoomW = atof(sZoomW.c_str());
			
			sZoomH = web_get_param(request_info, "zoom_h");
			if ( sZoomH.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs senza il parametro 'zoom_h'");
				web_show_xml_cmd_response(conn, "connect_fs", "0", "Specificare zoom_h");
				return;
			}
			nZoomH = atof(sZoomH.c_str());

			if ((nZoomX < 0.0) || (nZoomY < 0.0) || (nZoomW < 0.0) || (nZoomH < 0.0) || ((nZoomX + nZoomW) > 100.0) || ((nZoomY + nZoomH) > 100.0)){
				char temp_string[1024];
				sprintf(temp_string, "Parametri 'connect_fs' non accettabili");
				Log(ENG_LOG_WARNING, temp_string);
				web_show_xml_cmd_response(conn, "connect_fs", "0", string(temp_string));
				return;
			}

			sVideowallId = web_get_param(request_info, "videowall_id");
			if (sVideowallId.empty()){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di connect_fs senza 'videowall_id' ");
				web_show_xml_cmd_response(conn, "connect_fs", "0", "Specificare videowall_id");
				return;
			}
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_connect_fs_request");
			web_show_xml_cmd_response(conn, "connect_fs", "0", "Errore in <connect_fs>");
			return;
		}
		try
		{
			
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			CViewerManager* pViewer = GetFreeViewer();


			if (pViewer == NULL){
				Log(ENG_LOG_WARNING, "Impossibile accettare una richiesta di connect_fs: nessuno libero");
				web_show_xml_cmd_response(conn, "connect_fs", "0", "Nessun viewer libero");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			if(!sLabel2.empty()) pViewer->SetLabel2(sLabel2);

			if (!(pViewer->StartFreestandingViewer(nX, nY, nW, nH, 
													sCodec, sRtsp_url, sJgp_url, 
													sVideoAddr, atoi(sVideoPort.c_str()), sTunnelUrl, sMediaType, sLabel, sC_tel, 
													sBorderColor, sBorderSize,
													nZoomX, nZoomY, nZoomW, nZoomH,
													sUrl, sPostdata, nRefreshrate,
													sVideowallId, sHbtUrl,
													sExtraInfo))){
				Log(ENG_LOG_WARNING, "errore nell'avvio del viewer %d", pViewer->GetId());
				web_show_xml_cmd_response(conn, "connect_fs", "0", "errore durante l'avvio del viewer");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			web_show_xml_cmd_response(conn, "connect_fs", "1", "");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_connect_fs_request");
			web_show_xml_cmd_response(conn, "connect_fs", "0", "Errore in <connect_fs>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "connect_fs", "0", "none parameter found");
	return;
}
void CQuadManager::web_manage_modify_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sViewer_id;
	int nViewer_id;
	string sCodec;
	string sJgp_url, sVideoAddr, sVideoPort, sTunnelUrl, sMediaType, sRtsp_url;
	string sC_tel;
	string sLabel, sLabel2, sExtraInfo;
	string sBorderColor, sBorderSize;
	string sUrl, sPostdata, sRefreshrate;
	int nRefreshrate=-1;
	std::string sVideowallId;
	string sX, sY, sW, sH;
	double nX, nY, nW, nH;
	string sZoomX, sZoomY, sZoomW, sZoomH;
	double nZoomX, nZoomY, nZoomW, nZoomH;
	string sHbtUrl;

//	string sZoomRows, sZoomCols, sZoomRow, sZoomCol;
//	int nZoomRows, nZoomCols, nZoomRow, nZoomCol;
	if(request_info->query_string)
	{
		try{
			sHbtUrl = web_get_param(request_info, "hbt_url");
			url_decode(sHbtUrl);
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs senza il parametro 'viewer_id'");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare viewer_id");
				return;
			}
			nViewer_id = atoi(sViewer_id.c_str());
		}catch(...)
		{
				Log(ENG_LOG_WARNING, "Eccezione in web_manage_modify_fs_request");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Errore in <modify_fs>");
				return;
		}
		try{

			sCodec = web_get_param(request_info, "codec");
			if ( sCodec.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs senza il parametro 'codec'");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare codec");
				return;
			}
			if (sCodec != CODEC_JPG && 
				sCodec != CODEC_MP1 && 
				sCodec != CODEC_MP4 && 
				sCodec != CODEC_MP4CS && 
				sCodec != CODEC_H264 && 
				sCodec != CODEC_H265 && 
				sCodec != CODEC_MJPEG_RTSP && 
				sCodec != CODEC_UDP_MULTICAST && 
				sCodec != CODEC_RTP_URL && 
				sCodec != CODEC_WEB_URL && 
				sCodec != CODEC_WEB_IMG){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per 'connect' non supportato: %s", sCodec.c_str());
				web_show_xml_cmd_response(conn, "modify_fs", "0", "codec non supportato");
				return;
			}
			if (sCodec == CODEC_JPG){
				sJgp_url = web_get_param(request_info, "jpg_url");
				sMediaType = std::string("unicast");
				if (sJgp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per codec jpg_url con parametro jpg_url non specificato");
					web_show_xml_cmd_response(conn, "modify_fs", "0", "jpg_url non specificato");
					return;
				}
				url_decode(sJgp_url);
			}else if (sCodec == CODEC_MP4){
				sRtsp_url = web_get_param(request_info, "rtsp_url");
				sMediaType = std::string("unicast");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per codec %s con parametro rtsp_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "modify_fs", "0", "rtsp_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
				sTunnelUrl = web_get_param(request_info, "tunnel_url");
				url_decode(sTunnelUrl);
			}else if ((sCodec == CODEC_H264)||(sCodec == CODEC_H265)||(sCodec == CODEC_MJPEG_RTSP)){
				sRtsp_url = web_get_param(request_info, "rtsp_url");
				sMediaType = std::string("unicast");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per codec %s con parametro rtsp_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "modify_fs", "0", "rtsp_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
				sTunnelUrl = web_get_param(request_info, "tunnel_url");
				url_decode(sTunnelUrl);
			}else if (sCodec == CODEC_RTP_URL){
				sMediaType = web_get_param(request_info, "media");
				if (sMediaType.empty() || sMediaType == "multicast"){
					sMediaType = std::string("multicast");  
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast", sCodec.c_str());
				}else if (sMediaType == "unicast"){
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo unicast", sCodec.c_str());
				}else{
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per codec rtp con parametro media non corretto");
					web_show_xml_cmd_response(conn, "modify_fs", "0", "parametro media non specificato correttamente");
					return;
				}
				sRtsp_url = web_get_param(request_info, "live_url");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per codec %s con parametro live_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "modify_fs", "0", "live_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
			}else if ( (sCodec == CODEC_MP1) || (sCodec == CODEC_MP4CS) || (sCodec == CODEC_UDP_MULTICAST)){
				sMediaType = web_get_param(request_info, "media");
				if (sMediaType.empty() || sMediaType == "multicast"){
					sMediaType = std::string("multicast");  
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast", sCodec.c_str());
					
					sVideoAddr = web_get_param(request_info, "videoaddr");
					sVideoPort = web_get_param(request_info, "videoport");
					if (sVideoAddr.empty() || sVideoPort.empty() || atoi(sVideoPort.c_str()) == 0){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per codec mp1, mp4_rtpxqt o udp con parametri video_addr video_port non corretto");
						web_show_xml_cmd_response(conn, "modify_fs", "0", "parametri video_addr e video_port non specificati correttamente");
						return;
					}
				}else if (sMediaType == "unicast"){
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo unicast", sCodec.c_str());
					
					sTunnelUrl = web_get_param(request_info, "tunnel_url");
					if (sTunnelUrl.empty()){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per codec mp1 o mp4_rtpxqt con parametro tunnel_url non corretto");
						web_show_xml_cmd_response(conn, "modify_fs", "0", "parametro tunnel_url non specificato correttamente");
						return;
					}
					url_decode(sTunnelUrl);
				}else{
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per codec mp1 o mp4_rtpxqt con parametro media non corretto");
					web_show_xml_cmd_response(conn, "modify_fs", "0", "parametro media non specificato correttamente");
					return;
				}
			}else if (sCodec == CODEC_WEB_URL){
				sUrl = web_get_param(request_info, "url");
				if (sUrl.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per iebrowser senza 'url' ");
					web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare url");
					return;
				}
				
				sRefreshrate = web_get_param(request_info, "refresh");
				if ( sRefreshrate.empty() || (!CStringUtil::is_number(sRefreshrate))) {
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per iebrowser senza 'refresh' ");
					sRefreshrate = string("-1");
				}
				nRefreshrate = atoi(sRefreshrate.c_str());

				std::string method(request_info->request_method);
				if (method == "POST") {
					//reading the post data that comes in
					int max_request=150000;
					int bytes = 0;
					char buffer[1000];
					while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
						sPostdata = sPostdata.append(buffer, bytes);
						if(sPostdata.length()>max_request){
							Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per iebrowser con troppi bytes in POST");
							web_show_xml_cmd_response(conn, "modify_fs", "0", "troppi bytes in POST");
							return;
						}
					}
				}else{
					char sPostData[1024];
					if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "postdata", sPostData, sizeof(sPostData)) != -1){
						if(strcmp(sPostData, "not present")!=0)
							sPostdata = string(sPostData);
					}
				}
				if ( !sPostdata.empty()) {
					Log(ENG_LOG_DEBUG_PARANOIC, "POST <%s> ", sPostdata.c_str());
				}
			}else if (sCodec == CODEC_WEB_IMG){
				sUrl = web_get_param(request_info, "url");
				if (sUrl.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per iebrowser senza 'url' ");
					web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare url");
					return;
				}
				
				sRefreshrate = web_get_param(request_info, "refresh");
				if ( sRefreshrate.empty() || (!CStringUtil::is_number(sRefreshrate))) {
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per iebrowser senza 'refresh' ");
					sRefreshrate = string("-1");
				}
				nRefreshrate = atoi(sRefreshrate.c_str());
			}
			sC_tel = web_get_param(request_info, "c_tel");
			if (sC_tel.empty()){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per 'c_tel' vuoto");
			}
			
			sLabel = web_get_param(request_info, "label");
			if (sLabel.empty()){
				
				Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di modify_fs per 'label' vuoto");
			}
			sLabel2 = web_get_param(request_info, "label2");

			sExtraInfo = web_get_param(request_info, "extra_info");
			if (sExtraInfo.empty()){
				Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di modify_fs con 'extra_info' vuoto");
			}
			
			sBorderColor = web_get_param(request_info, "border_color");
			if (sBorderColor.empty()){
				
				Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di modify_fs con 'border_color' vuoto");
			}
			
			sBorderSize = web_get_param(request_info, "border_size");
			if (sBorderSize.empty()){
				
				Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di modify_fs con 'border_size' vuoto");
			}

			sX = web_get_param(request_info, "x");
			if ( sX.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs senza il parametro 'x'");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare x");
				return;
			}
			nX = atof(sX.c_str());
			
			sY = web_get_param(request_info, "y");
			if ( sY.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs senza il parametro 'y'");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare y");
				return;
			}
			nY = atof(sY.c_str());
			
			sW = web_get_param(request_info, "w");
			if ( sW.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs senza il parametro 'w'");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare w");
				return;
			}
			nW = atof(sW.c_str());
			
			sH = web_get_param(request_info, "h");
			if ( sH.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs senza il parametro 'h'");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare h");
				return;
			}
			nH = atof(sH.c_str());

			if ((nX < 0.0) || (nY < 0.0) || (nW < 1.0) || (nH < 1.0) || ((nX + nW) > 100.0) || ((nY + nH) > 100.0)){
//			if ((nW < 1) || (nH < 1)){
				char temp_string[1024];
				sprintf(temp_string, "Parametri 'modify_fs' non accettabili");
				Log(ENG_LOG_WARNING, temp_string);
				web_show_xml_cmd_response(conn, "modify_fs", "0", string(temp_string));
				return;
			}


			sZoomX = web_get_param(request_info, "zoom_x");
			if ( sZoomX.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs senza il parametro 'zoom_x'");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare zoom_x");
				return;
			}
			nZoomX = atof(sZoomX.c_str());
			
			sZoomY = web_get_param(request_info, "zoom_y");
			if ( sZoomY.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs senza il parametro 'zoom_y'");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare zoom_y");
				return;
			}
			nZoomY = atof(sZoomY.c_str());
			
			sZoomW = web_get_param(request_info, "zoom_w");
			if ( sZoomW.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs senza il parametro 'zoom_w'");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare zoom_w");
				return;
			}
			nZoomW = atof(sZoomW.c_str());
			
			sZoomH = web_get_param(request_info, "zoom_h");
			if ( sZoomH.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs senza il parametro 'zoom_h'");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare zoom_h");
				return;
			}
			nZoomH = atof(sZoomH.c_str());

			if ((nZoomX < 0.0) || (nZoomY < 0.0) || (nZoomW < 0.0) || (nZoomH < 0.0) || ((nZoomX + nZoomW) > 100.0) || ((nZoomY + nZoomH) > 100.0)){
				char temp_string[1024];
				sprintf(temp_string, "Parametri 'modify_fs' non accettabili");
				Log(ENG_LOG_WARNING, temp_string);
				web_show_xml_cmd_response(conn, "modify_fs", "0", string(temp_string));
				return;
			}

			sVideowallId = web_get_param(request_info, "videowall_id");
			if (sVideowallId.empty()){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs senza 'videowall_id' ");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Specificare videowall_id");
				return;
			}
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_modify_fs_request");
			web_show_xml_cmd_response(conn, "modify_fs", "0", "Errore in <modify_fs>");
			return;
		}
		try
		{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di modify_fs per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "modify_fs", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			CViewerManager* pViewer = m_pViewerArray[nViewer_id];


			if (pViewer == NULL){
				Log(ENG_LOG_WARNING, "Impossibile accettare una richiesta di modify_fs: viewer inesistente");
				web_show_xml_cmd_response(conn, "modify_fs", "0", "viewer inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			if(!sLabel2.empty()) pViewer->SetLabel2(sLabel2);

			if (!(pViewer->StartFreestandingViewer(nX, nY, nW, nH, 
													sCodec, sRtsp_url, sJgp_url, 
													sVideoAddr, atoi(sVideoPort.c_str()), sTunnelUrl, sMediaType, sLabel, sC_tel, 
													sBorderColor, sBorderSize,
													nZoomX, nZoomY, nZoomW, nZoomH,
													sUrl, sPostdata, nRefreshrate,
													sVideowallId, sHbtUrl,
													sExtraInfo))){
				Log(ENG_LOG_WARNING, "errore nell'avvio del viewer %d", pViewer->GetId());
				web_show_xml_cmd_response(conn, "modify_fs", "0", "errore durante l'avvio del viewer");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			web_show_xml_cmd_response(conn, "modify_fs", "1", "");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_modify_fs_request");
			web_show_xml_cmd_response(conn, "modify_fs", "0", "Errore in <modify_fs>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "modify_fs", "0", "none parameter found");
	return;
}


void CQuadManager::web_manage_move_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sViewer_id;
	int nViewer_id;
	string sX, sY, sW, sH;
	double nX, nY, nW, nH;
	string sZoomX, sZoomY, sZoomW, sZoomH;
	double nZoomX, nZoomY, nZoomW, nZoomH;
	if(request_info->query_string)
	{
		try{
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di move_fs senza il parametro 'viewer_id'");
				web_show_xml_cmd_response(conn, "move_fs", "0", "Specificare viewer_id");
				return;
			}
			nViewer_id = atoi(sViewer_id.c_str());
		}catch(...)
		{
				Log(ENG_LOG_WARNING, "Eccezione in web_manage_move_fs_request");
				web_show_xml_cmd_response(conn, "move_fs", "0", "Errore in <move_fs>");
				return;
		}
		try{
			sX = web_get_param(request_info, "x");
			if ( sX.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di move_fs senza il parametro 'x'");
				web_show_xml_cmd_response(conn, "move_fs", "0", "Specificare x");
				return;
			}
			nX = atof(sX.c_str());
			
			sY = web_get_param(request_info, "y");
			if ( sY.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di move_fs senza il parametro 'y'");
				web_show_xml_cmd_response(conn, "move_fs", "0", "Specificare y");
				return;
			}
			nY = atof(sY.c_str());
			
			sW = web_get_param(request_info, "w");
			if ( sW.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di move_fs senza il parametro 'w'");
				web_show_xml_cmd_response(conn, "move_fs", "0", "Specificare w");
				return;
			}
			nW = atof(sW.c_str());
			
			sH = web_get_param(request_info, "h");
			if ( sH.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di move_fs senza il parametro 'h'");
				web_show_xml_cmd_response(conn, "move_fs", "0", "Specificare h");
				return;
			}
			nH = atof(sH.c_str());

			if ((nX < 0.0) || (nY < 0.0) || (nW < 1.0) || (nH < 1.0) || ((nX + nW) > 100.0) || ((nY + nH) > 100.0)){
//			if ((nW < 1) || (nH < 1)){
				char temp_string[1024];
				sprintf(temp_string, "Parametri 'move_fs' non accettabili");
				Log(ENG_LOG_WARNING, temp_string);
				web_show_xml_cmd_response(conn, "move_fs", "0", string(temp_string));
				return;
			}


			sZoomX = web_get_param(request_info, "zoom_x");
			if ( sZoomX.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di move_fs senza il parametro 'zoom_x'");
				web_show_xml_cmd_response(conn, "move_fs", "0", "Specificare zoom_x");
				return;
			}
			nZoomX = atof(sZoomX.c_str());
			
			sZoomY = web_get_param(request_info, "zoom_y");
			if ( sZoomY.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di move_fs senza il parametro 'zoom_y'");
				web_show_xml_cmd_response(conn, "move_fs", "0", "Specificare zoom_y");
				return;
			}
			nZoomY = atof(sZoomY.c_str());
			
			sZoomW = web_get_param(request_info, "zoom_w");
			if ( sZoomW.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di move_fs senza il parametro 'zoom_w'");
				web_show_xml_cmd_response(conn, "move_fs", "0", "Specificare zoom_w");
				return;
			}
			nZoomW = atof(sZoomW.c_str());
			
			sZoomH = web_get_param(request_info, "zoom_h");
			if ( sZoomH.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di move_fs senza il parametro 'zoom_h'");
				web_show_xml_cmd_response(conn, "move_fs", "0", "Specificare zoom_h");
				return;
			}
			nZoomH = atof(sZoomH.c_str());

			if ((nZoomX < 0.0) || (nZoomY < 0.0) || (nZoomW < 0.0) || (nZoomH < 0.0) || ((nZoomX + nZoomW) > 100.0) || ((nZoomY + nZoomH) > 100.0)){
				char temp_string[1024];
				sprintf(temp_string, "Parametri 'move_fs' non accettabili");
				Log(ENG_LOG_WARNING, temp_string);
				web_show_xml_cmd_response(conn, "move_fs", "0", string(temp_string));
				return;
			}


		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_move_fs_request");
			web_show_xml_cmd_response(conn, "move_fs", "0", "Errore in <move_fs>");
			return;
		}
		try
		{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di move_fs per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "move_fs", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			CViewerManager* pViewer = m_pViewerArray[nViewer_id];


			if (pViewer == NULL){
				Log(ENG_LOG_WARNING, "Impossibile accettare una richiesta di move_fs: viewer inesistente");
				web_show_xml_cmd_response(conn, "move_fs", "0", "viewer inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			if (!(pViewer->StartFreestandingViewer(nX, nY, nW, nH, nZoomX, nZoomY, nZoomW, nZoomH))){
				Log(ENG_LOG_WARNING, "errore nell'avvio del viewer %d", pViewer->GetId());
				web_show_xml_cmd_response(conn, "move_fs", "0", "errore durante l'avvio del viewer");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			web_show_xml_cmd_response(conn, "move_fs", "1", "");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_move_fs_request");
			web_show_xml_cmd_response(conn, "move_fs", "0", "Errore in <move_fs>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "move_fs", "0", "none parameter found");
	return;
}

void CQuadManager::web_manage_disconnect_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sViewer_id;
	int nViewer_id;
	if(request_info->query_string)
	{
		try{
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di disconnect_fs senza il parametro 'viewer_id'");
				web_show_xml_cmd_response(conn, "disconnect_fs", "0", "Specificare viewer_id");
				return;
			}
			nViewer_id = atoi(sViewer_id.c_str());
		}catch(...)
		{
				Log(ENG_LOG_WARNING, "Eccezione in web_manage_disconnect_fs_request");
				web_show_xml_cmd_response(conn, "disconnect_fs", "0", "Errore in <disconnect_fs>");
				return;
		}
		try{		
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di disconnect_fs per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "disconnect_fs", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			m_pViewerArray[nViewer_id]->StopFreestandingViewer();

			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			web_show_xml_cmd_response(conn, "disconnect_fs", "1", "");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_disconnect_fs_request");
			web_show_xml_cmd_response(conn, "disconnect_fs", "0", "Errore in <disconnect_fs>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "disconnect_fs", "0", "none parameter found");
	return;
}
void CQuadManager::web_manage_preview_fs_page(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	std::string sUrlBase = GetUrlBase();
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"refresh\" content=\"30\">\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nPreview del Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<STYLE>\n");
	mg_printf(conn, ".thebody {\n");
	mg_printf(conn, "		margin:0px 0px 0px 0px;\n");
	mg_printf(conn, "		padding:0px 0px 0px 0px;\n");
	mg_printf(conn, "		background-color:#B8CEE6;\n");
	mg_printf(conn, "		overflow:hidden;\n");
	mg_printf(conn, "		vertical-align: middle; \n");
	mg_printf(conn, "		zoom:100%%;\n");
	mg_printf(conn, "		TEXT-DECORATION: none;\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</STYLE>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");

	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
	if (m_pViewerArray != NULL){
		for (int i=0 ; i<m_nNumViewers ; i++) {			
			if (m_pViewerArray[i] != NULL){
				if(m_pViewerArray[i]->IsFree())
					continue;
				mg_printf(conn, "	<div style='position:absolute;left:%.2f%%;top:%.2f%%;width:%.2f%%;height:%.2f%%;overflow-y:hidden;overflow-x:hidden;display:block;background-color:#808080;border:none;' >\r\n", 
					m_pViewerArray[i]->GetFreestandingX(), 
					m_pViewerArray[i]->GetFreestandingY(), 
					m_pViewerArray[i]->GetFreestandingW(), 
					m_pViewerArray[i]->GetFreestandingH());
				mg_printf(conn, "	    <img src='get_shot.php?image=%d.jpg' valign='middle' width='100%%' height='100%%' >\r\n", m_pViewerArray[i]->GetViewerPort());
				mg_printf(conn, "	</div>\r\n");


			}
		}
	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);

//	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");
	return;
}

void CQuadManager::web_manage_alarm_clear_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if(m_nCurrentMode != MODE_ALARM){
		web_show_xml_cmd_response(conn, "alarm_clear", "0", "not in ALARM mode", false);
		return;
	}
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	CleanAlarms();
	bool ret = ExitFromAlarmMode();

	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);

	if(!ret){
		web_show_xml_cmd_response(conn, "alarm_clear", "0", "error on mode rollback");
		return;
	}

	web_show_xml_cmd_response(conn, "alarm_clear", "1", "");
	return;
}


void CQuadManager::web_manage_alarm_stop_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if(m_nCurrentMode != MODE_ALARM){
		web_show_xml_cmd_response(conn, "alarm_stop", "0", "not in ALARM mode", false);
		return;
	}
	string event_id;
	string sViewer_id;
	int nViewer_id=-1;
	CViewerManager* pViewer = NULL;
	if(request_info->query_string)
	{
		web_show_xml_cmd_response(conn, "alarm_stop", "1", "");
		try{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);


			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( (!sViewer_id.empty()) && (CStringUtil::is_number(sViewer_id))) {
				nViewer_id = atoi(sViewer_id.c_str());
				pViewer = GetViewerById(nViewer_id);

				if (pViewer == NULL){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_stop per 'viewer_id' inesistente: %s", sViewer_id.c_str());
					//si sbloccano i thread
					pthread_mutex_unlock(&m_mutex);
					return;
				}
				if (pViewer->IsFree()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_stop per il viewer %s gia' libero", sViewer_id.c_str());
					//si sbloccano i thread
					pthread_mutex_unlock(&m_mutex);
					return;
				}
			}else{
				event_id = web_get_param(request_info, "event_id");
				if ( event_id.empty() ) {
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_stop senza il parametro 'event_id'");
					//si sbloccano i thread
					pthread_mutex_unlock(&m_mutex);
					return;
				}
				pViewer = GetViewerByEventId(event_id);
			}

			if (pViewer == NULL){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di alarm_stop per 'event_id' inesistente: %s", event_id.c_str());
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			//prima si ferma l'allarme
			pViewer->StopAlarmViewer();

			bool needChangeMode = true;
			bool needRealloc = false;
			bool gotFree = false;
			int nActiveViewers = 0;

			if (m_pViewerArray != NULL)
			{
				for(int i=0; i<m_nNumViewers; i++){
					if (m_pViewerArray[i] != NULL){
						if (m_pViewerArray[i]->IsFree()){
							gotFree = true;
						}else{
							nActiveViewers++;
							//c'e' almeno un viewer attivo; non si esce dala modalita' allarmi
							needChangeMode = false;
							//se si e' trovato almeno un viewer libero vanno riallocati
							if(gotFree){
								Log(ENG_LOG_DEBUG_PARANOIC, "Realloc needed for viewer %d", i);
								needRealloc = true;
							}
						}
					}
				}
			}


			//si esce dalla modalita' allarmi
			if(needChangeMode){
				if(!ExitFromAlarmMode()){
					//si sbloccano i thread
					pthread_mutex_unlock(&m_mutex);
					return;
				}
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}//if(needChangeMode){


			double nViewersize_w = 100.0 / m_nCol;
			double nViewersize_h = 100.0 / m_nRow;
			double nViewersize_x = 0.0;
			double nViewersize_y = 0.0;

			//c'e' bisogno di riallocare i viewer
			if(needRealloc){
				if (m_pViewerArray != NULL)
				{	
					for (int i=0 ; i<m_nNumViewers; i++){
						if ((m_pViewerArray[i] != NULL) && (!m_pViewerArray[i]->IsFree())){
							for (int j=0 ; j<i; j++){
								if ((m_pViewerArray[j] != NULL) && (m_pViewerArray[j]->IsFree())){
									Log(ENG_LOG_DEBUG, "il viewer %d sara' riallocato nella posizione %d", i, j);
									m_pViewerArray[j]->CopyFromViewer(m_pViewerArray[i]);
									Log(ENG_LOG_DEBUG, "libero il viewer %d", i);
									m_pViewerArray[i]->StopAlarmViewer();
									Log(ENG_LOG_DEBUG, "avvio il viewer %d nella posizione [%f, %f] per le dimensioni [%f x %f]", j, nViewersize_x, nViewersize_y, nViewersize_w, nViewersize_h);
									m_pViewerArray[j]->StartAlarmViewer(nViewersize_x, nViewersize_y, nViewersize_w, nViewersize_h);
									break;
								}
							}
						}
					}
				}
			}

			if(nActiveViewers > 12){
				m_nCol = 4;
				m_nRow = 4;
			}else if(nActiveViewers > 9){
				m_nCol = 4;
				m_nRow = 3;
			}else if(nActiveViewers > 6){
				m_nCol = 3;
				m_nRow = 3;
			}else if(nActiveViewers > 4){
				m_nCol = 3;
				m_nRow = 2;
			}else if(nActiveViewers > 1){
				m_nCol = 2;
				m_nRow = 2;
			}else{
				m_nCol = 1;
				m_nRow = 1;
			}

			nViewersize_w = 100.0 / m_nCol;
			nViewersize_h = 100.0 / m_nRow;
			nViewersize_x = 0.0;
			nViewersize_y = 0.0;


			//infine si riposizionano i viewer
			if (m_pViewerArray != NULL)
			{	
				for(int i=0; i<m_nRow; i++){
					for (int j=0; j<m_nCol; j++){

						// m_nIdMatrix[j][i]);

						if ((m_pViewerArray[(j+(i*m_nCol))] != NULL) && (!m_pViewerArray[(j+(i*m_nCol))]->IsFree())){
							Log(ENG_LOG_DEBUG_PARANOIC, "KillViewer %d ..", (j+(i*m_nCol)));
							if(!m_pViewerArray[(j+(i*m_nCol))]->KillViewer()){
								Log(ENG_LOG_CRIT, "Errore durante il riavvio del viewer %d", (j+(i*m_nCol)));
							}
							Log(ENG_LOG_DEBUG, "StartAlarmViewer %d ..", (j+(i*m_nCol)));	
							nViewersize_x = j * (100.0 / m_nCol);
							nViewersize_y = i * (100.0 / m_nRow);

							Log(ENG_LOG_DEBUG, "riavvio del viewer %d nella posizione [%f, %f] per le dimensioni [%f x %f]", (j+(i*m_nCol)), nViewersize_x, nViewersize_y, nViewersize_w, nViewersize_h);
							if (!m_pViewerArray[(j+(i*m_nCol))]->StartAlarmViewer(nViewersize_x, nViewersize_y, nViewersize_w, nViewersize_h)){
								Log(ENG_LOG_CRIT, "Errore durante l'avvio del viewer %d", (j+(i*m_nCol)));
								//si sbloccano i thread
								pthread_mutex_unlock(&m_mutex);
								return;
							}
							Log(ENG_LOG_DEBUG, "StartAlarmViewer %d done", (j+(i*m_nCol)));	
						}
					}
				}

/*
				for (int i=0 ; i<m_nNumViewers; i++){
					if ((m_pViewerArray[i] != NULL) && (!m_pViewerArray[i]->IsFree())){
						Log(ENG_LOG_DEBUG_PARANOIC, "KillViewer %d ..", i);
						if(!m_pViewerArray[i]->KillViewer()){
							Log(ENG_LOG_CRIT, "Errore durante il riavvio del viewer %d", i);
						}
						Log(ENG_LOG_DEBUG_PARANOIC, "StartAlarmViewer %d ..", i);	
						nViewersize_x = m_nPosX_array[i] * (100.0 / m_nCol);
						nViewersize_y = m_nPosY_array[i] * (100.0 / m_nRow);
						if (!m_pViewerArray[i]->StartAlarmViewer(nViewersize_x, nViewersize_y, nViewersize_w, nViewersize_h)){
							Log(ENG_LOG_CRIT, "Errore durante l'avvio del viewer %d",i);
							web_show_xml_cmd_response(conn, "alarm_stop", "0", "errore durante l'avvio dei viewer");
							return;
						}
						Log(ENG_LOG_DEBUG_PARANOIC, "StartAlarmViewer %d done", i);	
					}
				}
*/
			}

			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_alarm_stop_request");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "alarm_stop", "0", "none parameter found");
}


void CQuadManager::web_manage_stop_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if (!LoadStatus(MODE_QUAD)){	
		web_show_xml_cmd_response(conn, "stop_fs", "0", "errore durante il ripristino dei viewers");
		return;
	}
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	StartBackground();

	if (!(AllocaStreamViewers(m_nRow * m_nCol))){
		pthread_mutex_unlock(&m_mutex);
		Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
		web_show_xml_cmd_response(conn, "stop_fs", "0", "errore durante l'avvio dei viewer");
		return;
	}
	SaveStatus();

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);

	g_logger.Log(ENG_LOG_WARNING, "Eseguita una richiesta di stop_fs");
	web_show_xml_cmd_response(conn, "stop_fs", "1", "");
}
void CQuadManager::web_manage_reset_fs_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	//questo per resettare le informazioni di tutti i viewers
	for (int i=0 ; i<m_nNumViewers; i++){
		if ((m_pViewerArray[i] != NULL)&&(!m_pViewerArray[i]->IsFree())){
			if (!m_pViewerArray[i]->setDefaultValues()){
				Log(ENG_LOG_WARNING, "Errore durante il reset del viewer %d", i);
			}
			if (!m_pViewerArray[i]->SaveConfig()){
				Log(ENG_LOG_WARNING, "Errore durante il salvataggio dello stato del viewer %d", i);
			}
		}
	}

	if (!(AllocaFreestandingViewers())){
		Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
		web_show_xml_cmd_response(conn, "reset_fs", "0", "Impossibile avviare i viewers");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}

	Log(ENG_LOG_WARNING, "reset_fs completato");
	web_show_xml_cmd_response(conn, "reset_fs", "1", "");
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);
	return;
}


void CQuadManager::web_manage_stop_vw_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	int previousMode = GetPreviousMode();
	if(previousMode == MODE_UNKNOWN)
		previousMode = MODE_QUAD;

	if(previousMode == MODE_BROWSER){
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);
		KillBrowsers();

		SetPreviousMode(MODE_UNKNOWN);
		SetCurrentMode(MODE_BROWSER);

		//si ammazza il background
		StopBackground();

		m_nRow = 1;
		m_nCol = 1;
		if (!(AllocaBrowserViewer())){
			Log(ENG_LOG_ERR, "Impossibile avviare il browser");
			web_show_xml_cmd_response(conn, "stop_vw", "0", "Impossibile avviare il browser");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

		if (!(m_pViewerArray[0]->StartBrowser())){
			web_show_xml_cmd_response(conn, "stop_vw", "0", "errore durante l'avvio del browser");
			Log(ENG_LOG_WARNING, "errore nell'avvio del browser");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

		//si salva lo stato del manager
		//in modo da poter riprendere il tutto se riavvia
		SaveStatus();

		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
	}else if(previousMode == MODE_QUAD){
		if (!LoadStatus(MODE_QUAD)){	
			web_show_xml_cmd_response(conn, "stop_vw", "0", "errore durante il ripristino dei viewers");
			return;
		}
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);

		StartBackground();

		if (!(AllocaStreamViewers(m_nRow * m_nCol))){
			pthread_mutex_unlock(&m_mutex);
			Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
			web_show_xml_cmd_response(conn, "stop_vw", "0", "errore durante l'avvio dei viewer");
			return;
		}
		SaveStatus();

		//si sbloccano gli altri thread
		pthread_mutex_unlock(&m_mutex);	
	}



	g_logger.Log(ENG_LOG_WARNING, "Eseguita una richiesta di stop_vw");
	web_show_xml_cmd_response(conn, "stop_vw", "1", "");
}
void CQuadManager::web_manage_magnify_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if(request_info->query_string)
	{
		bool bSaveParams=false;
		string sViewer_id;
		int nViewer_id;

		sViewer_id = web_get_param(request_info, "viewer_id");
		if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di magnify senza il parametro 'viewer_id'");
			web_show_xml_cmd_response(conn, "magnify", "0", "Specificare viewer_id");
			return;
		}
		nViewer_id = atoi(sViewer_id.c_str());

		try{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
			
			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di magnify per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "magnify", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			
			string sZoomRows = web_get_param(request_info, "rows");
			if ( sZoomRows.empty() || (!CStringUtil::is_number(sZoomRows))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di magnify senza il parametro 'rows'");
				web_show_xml_cmd_response(conn, "magnify", "0", "Specificare rows");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			int nZoomRows = atoi(sZoomRows.c_str());
			
			string sZoomCols = web_get_param(request_info, "cols");
			if ( sZoomCols.empty() || (!CStringUtil::is_number(sZoomCols))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di magnify senza il parametro 'cols'");
				web_show_xml_cmd_response(conn, "magnify", "0", "Specificare cols");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			int nZoomCols = atoi(sZoomCols.c_str());
			
			string sZoomRow = web_get_param(request_info, "row");
			if ( sZoomRow.empty() || (!CStringUtil::is_number(sZoomRow))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di magnify senza il parametro 'row'");
				web_show_xml_cmd_response(conn, "magnify", "0", "Specificare row");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			int nZoomRow = atoi(sZoomRow.c_str());
			
			string sZoomCol = web_get_param(request_info, "col");
			if ( sZoomCol.empty() || (!CStringUtil::is_number(sZoomCol))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di magnify senza il parametro 'col'");
				web_show_xml_cmd_response(conn, "magnify", "0", "Specificare col");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			int nZoomCol = atoi(sZoomCol.c_str());

			if ((nZoomRows < 1) || (nZoomCols < 1) || (nZoomRow < 0) || (nZoomCol < 0) || (nZoomRow > nZoomRows-1) || (nZoomCol > nZoomCols-1)){
				char temp_string[1024];
				sprintf(temp_string, "Parametri 'magnify' non accettabili");
				Log(ENG_LOG_WARNING, temp_string);
				web_show_xml_cmd_response(conn, "magnify", "0", string(temp_string));
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}


			if (!(m_pViewerArray[nViewer_id]->MagnifyViewer(nZoomRows, nZoomCols, nZoomRow, nZoomCol) )){
				Log(ENG_LOG_WARNING, "errore durante la magnify del viewer %d", nViewer_id);
				web_show_xml_cmd_response(conn, "magnify", "0", "errore durante la magnify");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			web_show_xml_cmd_response(conn, "magnify", "1", "");

			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_magnify_request");
			web_show_xml_cmd_response(conn, "magnify", "0", "Errore in <magnify>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "magnify", "0", "none parameter found");
	return;
}

void CQuadManager::web_manage_start_vw_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sCodec, sC_tel;
	string sJgp_url, sVideoAddr, sVideoPort, sTunnelUrl, sMediaType, sRtsp_url;
	string sZoomRows, sZoomCols, sZoomRow, sZoomCol;
	int nZoomRows, nZoomCols, nZoomRow, nZoomCol;
	string sUrl, sPostdata, sRefreshrate;
	int nRefreshrate=-1;
	std::string sVideowallId;
	string sHbtUrl, sExtraInfo;
	string sLabel, sLabel2;

	if(request_info->query_string)
	{
		try{
			sHbtUrl = web_get_param(request_info, "hbt_url");
			url_decode(sHbtUrl);
			sCodec = web_get_param(request_info, "codec");
			if ( sCodec.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw senza il parametro 'codec'");
				web_show_xml_cmd_response(conn, "start_vw", "0", "Specificare codec");
				return;
			}
			if (sCodec != CODEC_JPG && 
				sCodec != CODEC_MP1 && 
				sCodec != CODEC_MP4 && 
				sCodec != CODEC_MP4CS && 
				sCodec != CODEC_H264 && 
				sCodec != CODEC_H265 && 
				sCodec != CODEC_MJPEG_RTSP && 
				sCodec != CODEC_UDP_MULTICAST && 
				sCodec != CODEC_RTP_URL && 
				sCodec != CODEC_WEB_URL && 
				sCodec != CODEC_WEB_IMG){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per 'codec' non supportato: %s", sCodec.c_str());
				web_show_xml_cmd_response(conn, "start_vw", "0", "codec non supportato");
				return;
			}
			if (sCodec == CODEC_JPG){
				sJgp_url = web_get_param(request_info, "jpg_url");
				sMediaType = std::string("unicast");
				if (sJgp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per codec jpg_url con parametro jpg_url non specificato");
					web_show_xml_cmd_response(conn, "start_vw", "0", "jpg_url non specificato");
					return;
				}
				url_decode(sJgp_url);
			}else if (sCodec == CODEC_MP4){
				sRtsp_url = web_get_param(request_info, "rtsp_url");
				sMediaType = std::string("unicast");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per codec %s con parametro rtsp_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "start_vw", "0", "rtsp_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
			}else if ((sCodec == CODEC_H264)||(sCodec == CODEC_H265)||(sCodec == CODEC_MJPEG_RTSP)){
				sRtsp_url = web_get_param(request_info, "rtsp_url");
				sMediaType = std::string("unicast");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per codec %s con parametro rtsp_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "start_vw", "0", "rtsp_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
			}else if (sCodec == CODEC_RTP_URL){
				sMediaType = web_get_param(request_info, "media");
				if (sMediaType.empty() || sMediaType == "multicast"){
					sMediaType = std::string("multicast");  
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast", sCodec.c_str());
				}else if (sMediaType == "unicast"){
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo unicast", sCodec.c_str());
				}else{
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per codec rtp con parametro media non corretto");
					web_show_xml_cmd_response(conn, "start_vw", "0", "parametro media non specificato correttamente");
					return;
				}
				sRtsp_url = web_get_param(request_info, "live_url");
				if (sRtsp_url.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per codec %s con parametro live_url non specificato", sCodec.c_str());
					web_show_xml_cmd_response(conn, "start_vw", "0", "live_url non specificato");
					return;
				}
				url_decode(sRtsp_url);
			}else if ( (sCodec == CODEC_MP1) || (sCodec == CODEC_MP4CS) ){
				sMediaType = web_get_param(request_info, "media");
				if (sMediaType.empty() || sMediaType == "multicast"){
					sMediaType = std::string("multicast");  
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast", sCodec.c_str());
					
					sVideoAddr = web_get_param(request_info, "videoaddr");
					sVideoPort = web_get_param(request_info, "videoport");
					if (sVideoAddr.empty() || sVideoPort.empty() || atoi(sVideoPort.c_str()) == 0){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per codec mp1 o mp4_rtpxqt con parametro videoaddr o videoport non corretto");
						web_show_xml_cmd_response(conn, "start_vw", "0", "parametri videoaddr e videoport non specificati correttamente");
						return;
					}
				}else if (sMediaType == "unicast"){
					Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo unicast", sCodec.c_str());
					
					sTunnelUrl = web_get_param(request_info, "tunnel_url");
					if (sTunnelUrl.empty()){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per codec mp1 o mp4_rtpxqt con parametro tunnel_url non corretto");
						web_show_xml_cmd_response(conn, "start_vw", "0", "parametro tunnel_url non specificato correttamente");
						return;
					}
					url_decode(sTunnelUrl);
				}else{
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per codec mp1 o mp4_rtpxqt con parametro media non corretto");
					web_show_xml_cmd_response(conn, "start_vw", "0", "parametro media non specificato correttamente");
					return;
				}
			}else if (sCodec == CODEC_UDP_MULTICAST){
				sMediaType = std::string("multicast");  
				
				sVideoAddr = web_get_param(request_info, "videoaddr");
				sVideoPort = web_get_param(request_info, "videoport");
				if (sVideoAddr.empty() || sVideoPort.empty() || atoi(sVideoPort.c_str()) == 0){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per codec udp con parametro videoaddr o videoport non corretto");
					web_show_xml_cmd_response(conn, "start_vw", "0", "parametri videoaddr e videoport non specificati correttamente");
					return;
				}
				Log(ENG_LOG_DEBUG, "richiesta di codec %s di tipo multicast [videoaddr=%s][videoport=%s]", sCodec.c_str(), sVideoAddr.c_str(), sVideoPort.c_str());
			}else if (sCodec == CODEC_WEB_URL){
				sUrl = web_get_param(request_info, "url");
				if (sUrl.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per iebrowser senza 'url' ");
					web_show_xml_cmd_response(conn, "start_vw", "0", "Specificare url");
					return;
				}
				
				sRefreshrate = web_get_param(request_info, "refresh");
				if ( sRefreshrate.empty() || (!CStringUtil::is_number(sRefreshrate))) {
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per iebrowser senza 'refresh' ");
					sRefreshrate = string("-1");
				}
				nRefreshrate = atoi(sRefreshrate.c_str());

				std::string method(request_info->request_method);
				if (method == "POST") {
					//reading the post data that comes in
					int max_request=150000;
					int bytes = 0;
					char buffer[1000];
					while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
						sPostdata = sPostdata.append(buffer, bytes);
						if(sPostdata.length()>max_request){
							Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per iebrowser con troppi bytes in POST");
							web_show_xml_cmd_response(conn, "start_vw", "0", "troppi bytes in POST");
							return;
						}
					}
				}else{
					char sPostData[1024];
					if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "postdata", sPostData, sizeof(sPostData)) != -1){
						if(strcmp(sPostData, "not present")!=0)
							sPostdata = string(sPostData);
					}
				}
				if ( !sPostdata.empty()) {
					Log(ENG_LOG_DEBUG_PARANOIC, "POST <%s> ", sPostdata.c_str());
				}
			}else if (sCodec == CODEC_WEB_IMG){
				sUrl = web_get_param(request_info, "url");
				if (sUrl.empty()){
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per iebrowser senza 'url' ");
					web_show_xml_cmd_response(conn, "start_vw", "0", "Specificare url");
					return;
				}
				
				sRefreshrate = web_get_param(request_info, "refresh");
				if ( sRefreshrate.empty() || (!CStringUtil::is_number(sRefreshrate))) {
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw per iebrowser senza 'refresh' ");
					sRefreshrate = string("-1");
				}
				nRefreshrate = atoi(sRefreshrate.c_str());
			}

			sC_tel = web_get_param(request_info, "c_tel");
			if (sC_tel.empty()){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw con 'c_tel' vuoto");
			}
			
			sLabel = web_get_param(request_info, "label");
			if (sLabel.empty()){
				Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di connect per 'label' vuoto");
			}
			sLabel2 = web_get_param(request_info, "label2");

			sZoomRows = web_get_param(request_info, "rows");
			if ( sZoomRows.empty() || (!CStringUtil::is_number(sZoomRows))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw senza il parametro 'rows'");
				web_show_xml_cmd_response(conn, "start_vw", "0", "Specificare rows");
				return;
			}
			nZoomRows = atoi(sZoomRows.c_str());
			
			sZoomCols = web_get_param(request_info, "cols");
			if ( sZoomCols.empty() || (!CStringUtil::is_number(sZoomCols))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw senza il parametro 'cols'");
				web_show_xml_cmd_response(conn, "start_vw", "0", "Specificare cols");
				return;
			}
			nZoomCols = atoi(sZoomCols.c_str());
			
			sZoomRow = web_get_param(request_info, "row");
			if ( sZoomRow.empty() || (!CStringUtil::is_number(sZoomRow))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw senza il parametro 'row'");
				web_show_xml_cmd_response(conn, "start_vw", "0", "Specificare row");
				return;
			}
			nZoomRow = atoi(sZoomRow.c_str());
			
			sZoomCol = web_get_param(request_info, "col");
			if ( sZoomCol.empty() || (!CStringUtil::is_number(sZoomCol))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw senza il parametro 'col'");
				web_show_xml_cmd_response(conn, "start_vw", "0", "Specificare col");
				return;
			}
			nZoomCol = atoi(sZoomCol.c_str());

			if ((nZoomRows < 1) || (nZoomCols < 1) || (nZoomRow < 0) || (nZoomCol < 0) || (nZoomRow > nZoomRows-1) || (nZoomCol > nZoomCols-1)){
				char temp_string[1024];
				sprintf(temp_string, "Parametri 'start_vw' non accettabili");
				Log(ENG_LOG_WARNING, temp_string);
				web_show_xml_cmd_response(conn, "start_vw", "0", string(temp_string));
				return;
			}

			sVideowallId = web_get_param(request_info, "videowall_id");
			if (sVideowallId.empty()){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_vw senza 'videowall_id' ");
				web_show_xml_cmd_response(conn, "start_vw", "0", "Specificare videowall_id");
				return;
			}

			sExtraInfo = web_get_param(request_info, "extra_info");
			if (!sExtraInfo.empty()){
				Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di start_vw con 'extra_info' = %s", sExtraInfo.c_str());
			}
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_vw_request");
			web_show_xml_cmd_response(conn, "start_vw", "0", "Errore in <start_vw>");
			return;
		}
		try
		{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			if(GetCurrentMode() == MODE_BROWSER)
			{
				KillBrowsers();
			}
			if(GetCurrentMode() == MODE_DESKTOP)
			{
				HideTaskbar(); //si nasconde la barra di windows
			}

			bool needToSave=false;
			if(GetCurrentMode() != MODE_VIDEOWALL)
			{
				needToSave=true;
				m_nRow = 1;
				m_nCol = 1;
				SetPreviousMode(GetCurrentMode());
				SetCurrentMode(MODE_VIDEOWALL);
			}



			if (!(AllocaVideowallViewer())){
				Log(ENG_LOG_ERR, "Impossibile avviare il videowall");
				web_show_xml_cmd_response(conn, "start_vw", "0", "Impossibile avviare il videowall");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			if(!sLabel2.empty()) m_pViewerArray[0]->SetLabel2(sLabel2);

			if (!(m_pViewerArray[0]->StartVideowall(sCodec, sRtsp_url, sJgp_url, 
				sVideoAddr, atoi(sVideoPort.c_str()), sTunnelUrl, sMediaType, sC_tel,
				nZoomRows, nZoomCols, nZoomRow, nZoomCol,
				sUrl, sPostdata, nRefreshrate,
				sVideowallId, sHbtUrl,
				sExtraInfo, sLabel))){
				Log(ENG_LOG_WARNING, "errore nell'avvio del videowall");
				web_show_xml_cmd_response(conn, "start_vw", "0", "errore durante l'avvio del videowall");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			//si salva lo stato del manager
			//in modo da poter riprendere il tutto se riavvia
			if(needToSave)
				SaveStatus();

			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			Log(ENG_LOG_WARNING, "Comandata una start_vw");		
			web_show_xml_cmd_response(conn, "start_vw", "1", "");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_vw_request");
			web_show_xml_cmd_response(conn, "start_vw", "0", "Errore in <start_vw>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "start_vw", "0", "none parameter found");
	return;
}



void CQuadManager::web_manage_svg_image_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sUrl, sRefresh;
	string sWidth, sHeight;
	string sZoomRows, sZoomCols, sZoomRow, sZoomCol;
	int nZoomRows, nZoomCols, nZoomRow, nZoomCol;

	if(request_info->query_string)
	{
		try{

			sRefresh = web_get_param(request_info, "refresh");
			if ( sRefresh.empty() ) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di svg_image senza 'refresh' ");
				sRefresh="-1";
			}			


			std::string method(request_info->request_method);
			if (method == "POST") {
				//reading the post data that comes in
				int max_request=150000;
				int bytes = 0;
				char buffer[1000];
				while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
					sUrl = sUrl.append(buffer, bytes);
					if(sUrl.length()>max_request){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di svg_image con troppi bytes in POST");
						web_show_xml_cmd_response(conn, "svg_image", "0", "troppi bytes in POST");
						return;
					}
				}
			}else{
				sUrl = web_get_param(request_info, "url", 512);
				if ( sUrl.empty() ) {
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di svg_image senza il parametro 'url'");
					web_show_xml_cmd_response(conn, "svg_image", "0", "Specificare url");
					return;
				}
			}
			if ( !sUrl.empty()) {
				Log(ENG_LOG_TRACE, "url <%s> ", sUrl.c_str());
			}

			sWidth = web_get_param(request_info, "width");
			if ( sWidth.empty() || (!CStringUtil::is_number(sWidth))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di svg_image senza il parametro 'width'");
				sWidth="100%";
			}

			sHeight = web_get_param(request_info, "height");
			if ( sHeight.empty() || (!CStringUtil::is_number(sHeight))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di svg_image senza il parametro 'height'");
				sWidth="100%";
			}


			sZoomRows = web_get_param(request_info, "rows");
			if ( sZoomRows.empty() || (!CStringUtil::is_number(sZoomRows))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di svg_image senza il parametro 'rows'");
				sZoomRows="1";
			}
			nZoomRows = atoi(sZoomRows.c_str());
			
			sZoomCols = web_get_param(request_info, "cols");
			if ( sZoomCols.empty() || (!CStringUtil::is_number(sZoomCols))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di svg_image senza il parametro 'cols'");
				sZoomCols="1";
			}
			nZoomCols = atoi(sZoomCols.c_str());
			
			sZoomRow = web_get_param(request_info, "row");
			if ( sZoomRow.empty() || (!CStringUtil::is_number(sZoomRow))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di svg_image senza il parametro 'row'");
				sZoomRow="0";
			}
			nZoomRow = atoi(sZoomRow.c_str());
			
			sZoomCol = web_get_param(request_info, "col");
			if ( sZoomCol.empty() || (!CStringUtil::is_number(sZoomCol))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di svg_image senza il parametro 'col'");
				sZoomCol="0";
			}
			nZoomCol = atoi(sZoomCol.c_str());

			if ((nZoomRows < 1) || (nZoomCols < 1) || (nZoomRow < 0) || (nZoomCol < 0) || (nZoomRow > nZoomRows-1) || (nZoomCol > nZoomCols-1)){
				char temp_string[1024];
				sprintf(temp_string, "Parametri 'svg_image' non accettabili");
				Log(ENG_LOG_WARNING, temp_string);
				web_show_xml_cmd_response(conn, "svg_image", "0", string(temp_string));
				return;
			}


			mg_printf(conn, "HTTP/1.1 200 OK\r\n");
			mg_printf(conn, "Content-Type: image/svg+xml\r\n");
			mg_printf(conn, "Cache: no-cache\r\n");
			mg_printf(conn, "Expires: 0\r\n");
			mg_printf(conn, "Cache-Control: no-store, no-cache, private, must-revalidate\r\n");
			mg_printf(conn, "Pragma: no-cache\r\n");
			mg_printf(conn, "Accept-Ranges: bytes\r\n");
			mg_printf(conn, "Content-Type: image/svg+xml\r\n");
			mg_printf(conn, "Connection: close\r\n\r\n");
			mg_printf(conn, "<!DOCTYPE svg PUBLIC '-//W3C//DTD SVG 1.1//EN' 'http://www.w3.org/Graphics/SVG/1.1/DTD/svg11.dtd'>\r\n");
//mg_printf(conn, "<meta http-equiv='X-UA-Compatible' content='IE=Edge' />\r\n");
			mg_printf(conn, "<svg width='%s' height='%s' version='1.1' \r\n", sWidth.c_str(), sHeight.c_str());
			mg_printf(conn, "	xmlns='http://www.w3.org/2000/svg'\r\n");
			mg_printf(conn, "	xmlns:xlink='http://www.w3.org/1999/xlink'\r\n");
			mg_printf(conn, "	preserveAspectRatio='xMinYMin meet'  \r\n");
			mg_printf(conn, "	style='shape-rendering:geometricPrecision; text-rendering:geometricPrecision; image-rendering:optimizeQuality'\r\n");
			mg_printf(conn, "	zoomAndPan='disable'	 \r\n");
			mg_printf(conn, "	onload='InitSvg(evt);'\r\n");
			mg_printf(conn, "	>\r\n");
			mg_printf(conn, "  <script language='javascript' type='text/javascript'>\r\n");
			mg_printf(conn, "  <![CDATA[\r\n");
			mg_printf(conn, "	var SVGDocument = null;\r\n");
			mg_printf(conn, "	var SVGRoot = null;\r\n");
			mg_printf(conn, "	function InitSvg(evt){\r\n");
			mg_printf(conn, "//	alert('InitSvg');\r\n");
			mg_printf(conn, "		if(SVGDocument==null){\r\n");
			mg_printf(conn, "			SVGDocument = evt.target.ownerDocument;\r\n");
			mg_printf(conn, "			SVGRoot = SVGDocument.documentElement;      \r\n");
			mg_printf(conn, "			refreshImg();\r\n");
			mg_printf(conn, "		}\r\n");
			mg_printf(conn, "	}\r\n");
			mg_printf(conn, "	function refreshImg() {\r\n");
			mg_printf(conn, "		try{\r\n");
			mg_printf(conn, "			var w='%s';\r\n", sWidth.c_str());
			mg_printf(conn, "			var h='%s';\r\n", sHeight.c_str());
			mg_printf(conn, "			var rows='%s';\r\n", sZoomRows.c_str());
			mg_printf(conn, "			var cols='%s';\r\n", sZoomCols.c_str());
			mg_printf(conn, "			var row='%s';\r\n", sZoomRow.c_str());
			mg_printf(conn, "			var col='%s';\r\n", sZoomCol.c_str());
			mg_printf(conn, "			if(w == '100%'){\r\n");
			mg_printf(conn, "				SVGDocument.getElementById('TheMap').setAttribute('width', (cols*100+'%'));\r\n");
			mg_printf(conn, "				SVGDocument.getElementById('TheMap').setAttribute('x', (-100*col+'%'));\r\n");
			mg_printf(conn, "			}else{\r\n");
			mg_printf(conn, "				SVGDocument.getElementById('TheMap').setAttribute('width', w*cols);\r\n");
			mg_printf(conn, "				SVGDocument.getElementById('TheMap').setAttribute('x', -w*col);\r\n");
			mg_printf(conn, "			}\r\n");
			mg_printf(conn, "			if(h == '100%'){\r\n");
			mg_printf(conn, "				SVGDocument.getElementById('TheMap').setAttribute('height', (rows*100+'%'));\r\n");
			mg_printf(conn, "				SVGDocument.getElementById('TheMap').setAttribute('y', (-100*row+'%'));\r\n");
			mg_printf(conn, "			}else{\r\n");
			mg_printf(conn, "				SVGDocument.getElementById('TheMap').setAttribute('height', h*rows);\r\n");
			mg_printf(conn, "				SVGDocument.getElementById('TheMap').setAttribute('y', -h*row);\r\n");
			mg_printf(conn, "			}			\r\n");
			mg_printf(conn, "			var url='%s';\r\n", sUrl.c_str());
			mg_printf(conn, "			var hasQuestionMark = false;\r\n");
			mg_printf(conn, "			hasQuestionMark = (url.indexOf('?')!=-1);\r\n");
			mg_printf(conn, "			url = url + (hasQuestionMark ? '&' : '?') + 'index='+Math.random();\r\n");
			mg_printf(conn, "			SVGDocument.getElementById('TheMap').setAttribute('xlink:href', url);\r\n");
			mg_printf(conn, "			alert(url);\r\n");
			mg_printf(conn, "			var refreshrate = %s;\r\n", sRefresh.c_str());
			mg_printf(conn, "			if(refreshrate > 0){\r\n");
			mg_printf(conn, "				setTimeout('refreshImg()', refreshrate * 1000);\r\n");
			mg_printf(conn, "			}\r\n");
			mg_printf(conn, "		}catch(e){}\r\n");
			mg_printf(conn, "	}	\r\n");
			mg_printf(conn, "  ]]>\r\n");
			mg_printf(conn, "  </script>\r\n");
			mg_printf(conn, "	<image id='TheMap' x='0' y='0'  width='100%' height='100%' xlink:href='' />    \r\n");
			mg_printf(conn, "</svg>\r\n");

		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_svg_image_request");
			web_show_xml_cmd_response(conn, "svg_image", "0", "Errore in <svg_image>");
			return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "svg_image", "0", "none parameter found");
	return;
}


void CQuadManager::web_manage_preview_page(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	if(g_manager.GetCurrentMode() == MODE_FREESTANDING)
	{
		return web_manage_preview_fs_page(conn, request_info);
	}else if(g_manager.GetCurrentMode() == MODE_ALARM)
	{
		return web_manage_preview_fs_page(conn, request_info);
	}

    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	mg_printf(conn, "\r\n");
	std::string sUrlBase = GetUrlBase();
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"refresh\" content=\"30\">\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nPreview del Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<STYLE>\n");
	mg_printf(conn, ".thebody {\n");
	mg_printf(conn, "		margin:0px 0px 0px 0px;\n");
	mg_printf(conn, "		padding:0px 0px 0px 0px;\n");
	mg_printf(conn, "		background-color:#B8CEE6;\n");
	mg_printf(conn, "		overflow:hidden;\n");
	mg_printf(conn, "		vertical-align: middle; \n");
	mg_printf(conn, "		zoom:100%%;\n");
	mg_printf(conn, "		TEXT-DECORATION: none;\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</STYLE>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");

	if(g_manager.GetCurrentMode() == MODE_BROWSER)
	{
		mg_printf(conn, "	<img src='get_shot.php?image=%d.jpg&amp;type=browser' valign='middle' width='100%%' height='100%%' >\r\n", g_config.m_nStartViewerPort);
	}else if(g_manager.GetCurrentMode() == MODE_DESKTOP)
	{
		mg_printf(conn, "	<img src='get_shot.php?image=%d.jpg&amp;type=desktop' valign='middle' width='100%%' height='100%%' >\r\n", g_config.m_nStartViewerPort);
	}else
	{
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);

		if (m_pViewerArray != NULL){
			
			for (int i=0 ; i<m_nNumViewers ; i++) {
				
				if (m_pViewerArray[i] != NULL){
					std::string status = m_pViewerArray[i]->GetStatus();
					if(status == "paused")
						continue;
					int col = m_pViewerArray[i]->GetActualPosX();
					int row = m_pViewerArray[i]->GetActualPosY();
					int colspan = m_pViewerArray[i]->GetZoomFactor();
					int rowspan = m_pViewerArray[i]->GetZoomFactor();
					if((col<0)||(row<0)||(colspan<=0)||(rowspan<=0))
						continue;
					float top = (100.0 / m_nRow) * row;
					float left = (100.0 / m_nCol) * col;
					float height = (100.0 / m_nRow) * rowspan;
					float width = (100.0 / m_nCol) * colspan;
					mg_printf(conn, "	<div style='position:absolute;left:%.2f%%;top:%.2f%%;width:%.2f%%;height:%.2f%%;overflow-y:hidden;overflow-x:hidden;display:block;background-color:#808080;border:none;' >\r\n", left, top, width, height);
					if(status == "inactive")
						mg_printf(conn, "	    <img src='get_shot.php?image=00.jpg' valign='middle' width='100%%' height='100%%' >\r\n");
					else
						mg_printf(conn, "	    <img src='get_shot.php?image=%d.jpg' valign='middle' width='100%%' height='100%%' >\r\n", m_pViewerArray[i]->GetViewerPort());
					mg_printf(conn, "	</div>\r\n");


				}
			}
		}
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
	}

//	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");
	return;
}

void * CQuadManager::web_manage_browser_shot_php_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	try{		
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);

		if ((m_nNumViewers <= 0)||(m_pViewerArray==NULL)||(m_pViewerArray[0]==NULL)){
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di browser_shot.php non gestibile");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return 0;
		}
		ostringstream os1;
		std::string imgpath;
		os1 << g_config.m_sHomeDir << IMG_SUBDIR << m_pViewerArray[0]->GetViewerPort() << ".jpg";
		imgpath = os1.str();
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);

		Log(ENG_LOG_DEBUG_PARANOIC, "Redirected from browser_shot.php on: %s", imgpath.c_str());
		mg_send_file(conn, imgpath.c_str());

		return "ok";
	}catch(...)
	{
		Log(ENG_LOG_WARNING, "Eccezione in web_manage_browser_shot_php_request");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return 0;
	}
}

/*
void * CQuadManager::web_manage_desktop_shot_php_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	try{		
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);

		if ((m_nNumViewers <= 0)||(m_pViewerArray==NULL)||(m_pViewerArray[0]==NULL)){
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di browser_shot.php non gestibile");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return 0;
		}
		ostringstream os1;
		std::string imgpath;
		os1 << g_config.m_sHomeDir << IMG_SUBDIR << m_pViewerArray[0]->GetViewerPort() << ".jpg";
		imgpath = os1.str();
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);

		Log(ENG_LOG_DEBUG_PARANOIC, "Redirected from browser_shot.php on: %s", imgpath.c_str());
		mg_send_file(conn, imgpath.c_str());

		return "ok";
	}catch(...)
	{
		Log(ENG_LOG_WARNING, "Eccezione in web_manage_desktop_shot_php_request");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return 0;
	}
}
*/

void * CQuadManager::web_manage_get_shot_php_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{

	string sViewer_id;
	int nViewer_id;
	if(request_info->query_string)
	{
		try{
			sViewer_id = web_get_param(request_info, "id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				return 0;
			}
			nViewer_id = atoi(sViewer_id.c_str());
		}catch(...)
		{
				Log(ENG_LOG_WARNING, "Eccezione in web_manage_get_shot_php_request");
				return 0;
		}
		try{		
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di get_shot.php per 'id' inesistente: %d", nViewer_id);
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return 0;
			}
			ostringstream os1;
			std::string imgpath;
			os1 << g_config.m_sHomeDir << IMG_SUBDIR << m_pViewerArray[nViewer_id]->GetViewerPort() << ".jpg";
			imgpath = os1.str();
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			Log(ENG_LOG_DEBUG_PARANOIC, "Redirected from get_shot.php on: %s", imgpath.c_str());
			mg_send_file(conn, imgpath.c_str());

			return "ok";
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_get_shot_php_request");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return 0;
		}
	}
	return 0;
}




void CQuadManager::web_manage_get_image_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	std::string sUrlBase = GetUrlBase();

	string sViewer_id;
	int nViewer_id;
	if(request_info->query_string)
	{
		try{
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di get_image senza il parametro 'viewer_id'");
				web_show_xml_cmd_response(conn, "get_image", "0", "Specificare viewer_id");
				return;
			}
			nViewer_id = atoi(sViewer_id.c_str());
		}catch(...)
		{
				Log(ENG_LOG_WARNING, "Eccezione in web_manage_get_image_request");
				web_show_xml_cmd_response(conn, "get_image", "0", "Errore in <get_image>");
				return;
		}
		try{		
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			if (nViewer_id >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di get_image per 'viewer_id' inesistente: %d", nViewer_id);
				web_show_xml_cmd_response(conn, "get_image", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			ostringstream os1;
			std::string imgpath;
			os1 << g_config.m_sHomeDir << IMG_SUBDIR << m_pViewerArray[nViewer_id]->GetViewerPort() << ".jpg";
			imgpath = os1.str();
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			Log(ENG_LOG_DEBUG_PARANOIC, "Redirected from get_image on: %s", imgpath.c_str());
			mg_send_file(conn, imgpath.c_str());

			return;



/*
			Log(ENG_LOG_DEBUG_PARANOIC, "Redirected on: %sget_shot.php?image=%d.jpg", sUrlBase.c_str(), m_pViewerArray[nViewer_id]->GetViewerPort());
			mg_printf(conn, "HTTP/1.1 301 Moved Permanently\r\n");
//			mg_printf(conn, "Location: %sget_shot.php?image=%d.jpg&index=%d\r\n\r\n", sUrlBase.c_str(), m_pViewerArray[nViewer_id]->GetViewerPort(), time(NULL));
			mg_printf(conn, "Location: %sget_shot.php?image=%d.jpg\r\n\r\n", sUrlBase.c_str(), m_pViewerArray[nViewer_id]->GetViewerPort());
			

			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
*/
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_get_image_request");
			web_show_xml_cmd_response(conn, "get_image", "0", "Errore in <get_image>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "get_image", "0", "none parameter found");
	return;
}

void CQuadManager::web_manage_start_desktop_sender_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sHbtMsg;
	string sOutputVideoAddr;
	int nOutputVideoPort=-1;
	string sStatic;
/*
	if(request_info->query_string)
	{
*/
		try
		{
			sStatic = web_get_param(request_info, "static");
			sOutputVideoAddr = web_get_param(request_info, "videoaddr");
//			sStatic = web_get_param(request_info, "static");

			sHbtMsg = g_config.GenerateUuid();
			
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);


			if ((m_pDesktopSender == NULL)&&(AllocaDesktopSender() == false)){
				Log(ENG_LOG_WARNING, "Impossibile accettare una richiesta di start_desktop_sender: oggetto non istanziato");
				web_show_xml_cmd_response(conn, "start_desktop_sender", "0", "Desktop sender non disponibile");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}


			std::string ipv4 = g_config.m_sQuadAddress;
//			sOutputVideoAddr = "";
			if(sOutputVideoAddr.empty()){
				try{
					////////////////////////////////
					std::vector<std::string> octects = CStringUtil::split(ipv4, ".");
					for(int i=0; i< octects.size(); i++){
						if(i==0)
							sOutputVideoAddr = std::string("239");
						else
							sOutputVideoAddr += std::string(".") + octects[i];
					}
		
					////////////////////////////////
				}catch(...){}
			}

			nOutputVideoPort = g_config.m_nDesktopSenderDestVideoPort;

			if (!(m_pDesktopSender->StartDesktopSender((sStatic == "1"), sOutputVideoAddr, nOutputVideoPort, sHbtMsg))){
				Log(ENG_LOG_WARNING, "errore nell'avvio del desktop_sender");
				web_show_xml_cmd_response(conn, "start_desktop_sender", "0", "errore durante l'avvio del desktop_sender");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			mg_printf(conn, "HTTP/1.1 200 OK\r\n");
			mg_printf(conn, "Content-Type: text/xml\r\n");
			mg_printf(conn, "Cache: no-cache\r\n\r\n");
			mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
			mg_printf(conn, "<unit>");
			mg_printf(conn, "<command>start_desktop_sender</command>");
			mg_printf(conn, "<cmd_result>1</cmd_result>");
			mg_printf(conn, "<result>1</result>");
			mg_printf(conn, "<static>%d</static>", (sStatic == "1") ? 1 : 0);
			mg_printf(conn, "<videoaddr>%s</videoaddr>", sOutputVideoAddr.c_str());
			mg_printf(conn, "<videoport>%d</videoport>", nOutputVideoPort);
			mg_printf(conn, "<hbt_msg>%s</hbt_msg>", sHbtMsg.c_str());
			ostringstream os1;
			std::string sUrlBase;
//			os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/desktop_sender/heartbeat?msg=" << sHbtMsg;
			os1 << g_config.m_sWebBase << "/desktop_sender/heartbeat?msg=" << sHbtMsg;
			sUrlBase = os1.str();
			mg_printf(conn, "<hbt_url>%s</hbt_url>", url_encode(sUrlBase).c_str());
			mg_printf(conn, "<error></error>");
			std::string xml = GetUnitinfoModule();
			mg_write(conn, xml.c_str(), xml.size());
			mg_printf(conn, "</unit>");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_desktop_sender_request");
			web_show_xml_cmd_response(conn, "start_desktop_sender", "0", "Errore in <start_desktop_sender>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
/*
	}
	else
		web_show_xml_cmd_response(conn, "start_desktop_sender", "0", "none parameter found");
*/
	return;
}
void CQuadManager::web_manage_desktop_sender_heartbeat_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sHbtMsg;
	string status="", error="";
	int result=0;
	if(request_info->query_string)
	{
		sHbtMsg = web_get_param(request_info, "msg");
		if ( sHbtMsg.empty() ) {
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di desktop_sender_heartbeat senza il parametro 'msg'");
			error = "Specificare msg";
			status = "error";
		}else{
			try{		
				//si bloccano gli altri thread
				pthread_mutex_lock(&m_mutex);


				if (m_pDesktopSender == NULL){
					Log(ENG_LOG_INFO, "Ricevuta una richiesta di desktop_sender_heartbeat per 'heartbeat' non trovato: %s", sHbtMsg.c_str());
					error = "desktop_sender non istanziato";
					status = "inactive";
				}else if (m_pDesktopSender->IsIdle()){
					Log(ENG_LOG_INFO, "Ricevuta una richiesta di desktop_sender_heartbeat per 'heartbeat' non attivo: %s", sHbtMsg.c_str());
					error = "desktop_sender non attivo";
					status = "inactive";
				}if(m_pDesktopSender->Heartbeat(sHbtMsg)){
					error = "";
					status = "active";
					result = 1;
				}else {
					Log(ENG_LOG_INFO, "Ricevuta una richiesta di desktop_sender_heartbeat con 'heartbeat' non corretto: %s", sHbtMsg.c_str());
					error = "heartbeat non corretto";
					status = "inactive";
				}
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
			}catch(...)
			{
				Log(ENG_LOG_WARNING, "Eccezione in web_manage_desktop_sender_heartbeat_request");
				error = "Errore in <desktop_sender_heartbeat>";
				status = "error";
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
			}
		}



		mg_printf(conn, "HTTP/1.1 200 OK\r\n");
		mg_printf(conn, "Content-Type: text/xml\r\n");
		mg_printf(conn, "Cache: no-cache\r\n\r\n");
		mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
		mg_printf(conn, "<unit>");
		mg_printf(conn, "<command>desktop_sender_heartbeat</command>");
		mg_printf(conn, "<cmd_result>%d</cmd_result>", result);
		mg_printf(conn, "<result>%d</result>", result);
		mg_printf(conn, "<status>%s</status>", status.c_str());
		mg_printf(conn, "<error>%s</error>", error.c_str());
		std::string xml = GetUnitinfoModule();
		mg_write(conn, xml.c_str(), xml.size());
		mg_printf(conn, "</unit>");


	}
	else
		web_show_xml_cmd_response(conn, "desktop_sender_heartbeat", "0", "none parameter found");
	return;
}







void CQuadManager::web_manage_stop_desktop_sender_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	try{		
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);
		
		m_pDesktopSender->StopDesktopSender();

		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		web_show_xml_cmd_response(conn, "stop_desktop_sender", "1", "");
		return;
	}catch(...)
	{
		Log(ENG_LOG_WARNING, "Eccezione in web_manage_stop_desktop_sender_request");
		web_show_xml_cmd_response(conn, "stop_desktop_sender", "0", "Errore in <stop_desktop_sender>");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}
}


void CQuadManager::web_manage_start_notify_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	int iNotifierType=POST_NOTIFIER;
	string sServiceName, sAddress, sUrl, sPostdata;
	string sLoopSeconds= "";
	int nLoopSeconds=DEFAULT_NOTIFY_LOOP;
	string sStatic;
	string sId;
	int nId;
	string sMethod;
	string sOutput;
	int iOutputType=XML_OUTPUT;
	string sImageUploaderUrl;

	if(request_info->query_string)
	{
		try{
			sId = web_get_param(request_info, "id");
			sAddress = web_get_param(request_info, "address");
			sServiceName = web_get_param(request_info, "service");
			sUrl = web_get_param(request_info, "url", 256);
			sPostdata = web_get_param(request_info, "postdata", 256);
			sLoopSeconds = web_get_param(request_info, "seconds");
			sStatic = web_get_param(request_info, "static");
			sMethod = web_get_param(request_info, "method");
			sOutput = web_get_param(request_info, "output");
			sImageUploaderUrl = web_get_param(request_info, "imageUrl", 256);
			Log(ENG_LOG_INFO, "Ricevuta una richiesta di start_notify con [static = %s][method = %s][output = %s][address = %s][service = %s][url = %s][postdata = %s][loop seconds = %s][imageUrl = %s]", sStatic.c_str(), sMethod.c_str(), sOutput.c_str(), sAddress.c_str(), sServiceName.c_str(), sUrl.c_str(), sPostdata.c_str(), sLoopSeconds.c_str(),sImageUploaderUrl.c_str());
			if ((sMethod=="put")||(sMethod=="PUT")){
				iNotifierType=PUT_NOTIFIER;
			}else {
				iNotifierType=POST_NOTIFIER;
			}
			if ((sOutput=="json")||(sOutput=="JSON")){
				iOutputType=JSON_OUTPUT;
			}else {
				iOutputType=XML_OUTPUT;
			}
			if(sAddress.empty())
				iNotifierType=NONE_REPEAT;
			if(sServiceName.empty())
				iNotifierType=NONE_REPEAT;
			if(sUrl.empty())
				iNotifierType=NONE_REPEAT;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_notify_request");
			web_show_xml_cmd_response(conn, "start_notify", "0", "Errore in <start_notify>");
			return;
		}
		try
		{
			if (iNotifierType==NONE_REPEAT){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_notify senza i parametri necessari ");
				web_show_xml_cmd_response(conn, "start_notify", "0", "start notify fallito");
				return;
			}
			
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			CUnitinfoNotifier* pNotifier = NULL;
			if ( (!sId.empty()) && (CStringUtil::is_number(sId))) {
				nId = atoi(sId.c_str());
				pNotifier = GetNotifierById(nId);
			}
			if (pNotifier == NULL){
				pNotifier = GetNotifierByService(sServiceName);
				if (pNotifier != NULL){
					pNotifier->Heartbeat(HTTPSTATUS_OK);
					//si sbloccano i thread
					pthread_mutex_unlock(&m_mutex);

					mg_printf(conn, "HTTP/1.1 200 OK\r\n");
					mg_printf(conn, "Content-Type: text/xml\r\n");
					mg_printf(conn, "Cache: no-cache\r\n\r\n");
					mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
					mg_printf(conn, "<unit>");
					mg_printf(conn, "<command>start_notify</command>");
					mg_printf(conn, "<cmd_result>1</cmd_result>");
					mg_printf(conn, "<result>1</result>");
					mg_printf(conn, "<error></error>");
					mg_printf(conn, "</unit>");
					return;
				}
			}
			if (pNotifier == NULL){
				pNotifier = GetFreeNotifier();
			}
			if (pNotifier == NULL){
				pNotifier = GetSleepingNotifier();
			}

			if (pNotifier == NULL){
				Log(ENG_LOG_WARNING, "Impossibile accettare una richiesta di start_notify: nessuno libero");
				web_show_xml_cmd_response(conn, "start_notify", "0", "Nessun notifier libero");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			nId = pNotifier->GetId();

			if(sAddress.empty())
				sAddress = g_config.m_sQuadAddress;

			if ( (!sLoopSeconds.empty()) && (CStringUtil::is_number(sLoopSeconds))) {
				nLoopSeconds = atoi(sLoopSeconds.c_str());
				if(nLoopSeconds <= 0)
					nLoopSeconds = DEFAULT_NOTIFY_LOOP;
			}



			if (!(pNotifier->StartUnitinfoNotifier(iNotifierType, (sStatic == "1"), nLoopSeconds, sServiceName, iOutputType, 
								sAddress, g_config.m_nWebPort,
								 sUrl, sPostdata,
								 sImageUploaderUrl))){
				Log(ENG_LOG_WARNING, "errore nell'avvio del notifier %d", pNotifier->GetId());
				web_show_xml_cmd_response(conn, "start_notify", "0", "errore durante l'avvio del notifier");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			web_show_xml_cmd_response(conn, "start_notify", "1", "");
/*
			mg_printf(conn, "HTTP/1.1 200 OK\r\n");
			mg_printf(conn, "Content-Type: text/xml\r\n");
			mg_printf(conn, "Cache: no-cache\r\n\r\n");
			mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
			mg_printf(conn, "<unit>");
			mg_printf(conn, "<command>start_notify</command>");
			mg_printf(conn, "<cmd_result>1</cmd_result>");
			mg_printf(conn, "<result>1</result>");
			mg_printf(conn, "<error></error>");
			mg_printf(conn, "</unit>");
*/
			Log(ENG_LOG_INFO, "Avviato UnitinfoNotifier");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_notify_request");
			web_show_xml_cmd_response(conn, "start_notify", "0", "Errore in <start_notify>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "start_notify", "0", "none parameter found");
	return;
}


void CQuadManager::web_manage_stop_notify_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string s_id;
	int n_id;
	if(request_info->query_string)
	{
		try{
			s_id = web_get_param(request_info, "id");
			if (( !s_id.empty() ) && (CStringUtil::is_number(s_id))) {
				n_id = atoi(s_id.c_str());
				try{		
					//si bloccano gli altri thread
					pthread_mutex_lock(&m_mutex);

					if (n_id >= MAX_NUM_REPEATERS){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di stop_notify per 'id' inesistente: %d", n_id);
						web_show_xml_cmd_response(conn, "stop_notify", "0", "id inesistente");
						//si sbloccano i thread
						pthread_mutex_unlock(&m_mutex);
						return;
					}
					
					m_pUnitinfoNotifierArray[n_id]->StopUnitinfoNotifier();

					//si sbloccano i thread
					pthread_mutex_unlock(&m_mutex);
					web_show_xml_cmd_response(conn, "stop_notify", "1", "");
					return;
				}catch(...)
				{
					Log(ENG_LOG_WARNING, "Eccezione in web_manage_stop_notify_request");
					web_show_xml_cmd_response(conn, "stop_notify", "0", "Errore in <stop_notify>");
					//si sbloccano i thread
					pthread_mutex_unlock(&m_mutex);
					return;
				}




				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di stop_notify senza il parametro 'id'");
				web_show_xml_cmd_response(conn, "stop_notify", "0", "Specificare id");
				return;
			}
		}catch(...)
		{
				Log(ENG_LOG_WARNING, "Eccezione in web_manage_stop_notify_request");
				web_show_xml_cmd_response(conn, "stop_notify", "0", "Errore in <stop_notify>");
				return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "stop_notify", "0", "none parameter found");
	return;
}


void CQuadManager::web_manage_start_repeater_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	int iRepeatType=NONE_REPEAT;
	string sVideoAddr, sVideoPort;
	string sUrl, sGeneric_url, sRtsp_url, sSrtUrl;
	int nVideoPort=-1;
	string sInputHbtUrl, sHbtUrl, sHbtMsg;
	string sOutputVideoAddr= "", sOutputVideoPort= "";
	int nOutputVideoPort=-1;
	string sStatic;
	string sDirect;
	bool bDirect = false;
	string sId;
	int nId;

	if(request_info->query_string)
	{
		try{
			sId = web_get_param(request_info, "id");
			sRtsp_url = web_get_param(request_info, "rtsp_url");
			sGeneric_url = web_get_param(request_info, "generic_url");
			sSrtUrl = web_get_param(request_info, "srt_url");
			sVideoAddr = web_get_param(request_info, "videoaddr");
			sVideoPort = web_get_param(request_info, "videoport");
			sOutputVideoAddr = web_get_param(request_info, "output_videoaddr");
			sOutputVideoPort = web_get_param(request_info, "output_videoport");
			sInputHbtUrl = web_get_param(request_info, "hbt_url");
			sHbtMsg = web_get_param(request_info, "hbt_msg");
			url_decode(sInputHbtUrl);
			sStatic = web_get_param(request_info, "static");
			sDirect = web_get_param(request_info, "direct");
			bDirect = (sDirect == "1");
			Log(ENG_LOG_INFO, "Ricevuta una richiesta di start_repeater con [static = %s][direct = %s][videoaddr = %s  e videoport = %s][rtsp_url = %s][generic_url = %s][hbt_url = %s][output videoaddr = %s  e videoport = %s]", sStatic.c_str(), sDirect.c_str(), sVideoAddr.c_str(), sVideoPort.c_str(), sRtsp_url.c_str(), sGeneric_url.c_str(), sInputHbtUrl.c_str(), sOutputVideoAddr.c_str(), sOutputVideoPort.c_str());
			if (!sRtsp_url.empty()){
				sUrl = sRtsp_url;
				url_decode(sUrl);
				iRepeatType=RTSP2UDP_REPEAT;
				Log(ENG_LOG_INFO, "Ricevuta una richiesta di start_repeater con rtsp --> udp");
			}else if (!sGeneric_url.empty()){
				sUrl = sGeneric_url;
				url_decode(sUrl);
				iRepeatType=GENERIC2UDP_REPEAT;
				Log(ENG_LOG_INFO, "Ricevuta una richiesta di start_repeater con generic --> udp");
			}else if (!sSrtUrl.empty()){
				sUrl = sSrtUrl;
				url_decode(sUrl);
				iRepeatType=SRT2UDP_REPEAT;
				Log(ENG_LOG_INFO, "Ricevuta una richiesta di start_repeater con srt --> udp");
			}else {
				iRepeatType=UDP2UDP_REPEAT;
			}

		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_repeater_request");
			web_show_xml_cmd_response(conn, "start_repeater", "0", "Errore in <start_repeater>");
			return;
		}
		try
		{
			if (iRepeatType==NONE_REPEAT){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_repeater senza i parametri necessari ");
				web_show_xml_cmd_response(conn, "start_repeater", "0", "start repeater fallito");
				return;
			}
			if(sHbtMsg.empty())
				sHbtMsg = g_config.GenerateUuid();
			
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			CUdpStreamRepeater* pRepeater = NULL;
			if ( (!sId.empty()) && (CStringUtil::is_number(sId))) {
				nId = atoi(sId.c_str());
				pRepeater = GetRepeaterById(nId);
			}else{
				pRepeater = GetFreeRepeater();
			}


			if (pRepeater == NULL){
				Log(ENG_LOG_WARNING, "Impossibile accettare una richiesta di start_repeater: nessuno libero");
				web_show_xml_cmd_response(conn, "start_repeater", "0", "Nessun repeater libero");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			nId = pRepeater->GetId();


			if(sOutputVideoAddr.empty()){
				std::string ipv4 = g_config.m_sQuadAddress;			
				try{
					////////////////////////////////
					std::vector<std::string> octects = CStringUtil::split(ipv4, ".");
					for(int i=0; i< octects.size(); i++){
						if(i==0)
							sOutputVideoAddr = std::string("224");
						else
							sOutputVideoAddr += std::string(".") + octects[i];
					}
		
					////////////////////////////////
				}catch(...){}
			}

			if ( (!sOutputVideoPort.empty()) && (CStringUtil::is_number(sOutputVideoPort))) {
				nOutputVideoPort = atoi(sOutputVideoPort.c_str());
			}else{
				nOutputVideoPort = g_config.m_nStartRepeaterOutputPort + (nId * 2);
			}

			if(iRepeatType==UDP2UDP_REPEAT){
				if(sVideoAddr.empty()){
					sVideoAddr = g_config.m_sQuadAddress;
					Log(ENG_LOG_INFO, "uso l'ip del quad per lo start_repeater: %s", g_config.m_sQuadAddress.c_str());
				}
				if ( (!sVideoPort.empty()) && (CStringUtil::is_number(sVideoPort))) {
					nVideoPort = atoi(sVideoPort.c_str());
				}else{
					nVideoPort = g_config.m_nStartRepeaterInputPort + (nId * 2);
				}
				Log(ENG_LOG_INFO, "Ricevuta una richiesta di start_repeater point to point con videoaddr = %s  e videoport = %d", sVideoAddr.c_str(), nVideoPort);

				if(bDirect){
					//se il sender punta solo questo quad
					//allora l'ingresso e' uguare all'uscita ed il repeater mandera' solo le heartbeat
					sOutputVideoAddr = sVideoAddr;
					nOutputVideoPort = nVideoPort;
				}
			}
			




			if (!(pRepeater->StartStreamRepeater(iRepeatType, (sStatic == "1"), bDirect, sUrl, 
								 sVideoAddr, nVideoPort,
								 sOutputVideoAddr, nOutputVideoPort,
								 sInputHbtUrl, sHbtMsg))){
				Log(ENG_LOG_WARNING, "errore nell'avvio del repeater %d", pRepeater->GetId());
				web_show_xml_cmd_response(conn, "start_repeater", "0", "errore durante l'avvio del repeater");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			mg_printf(conn, "HTTP/1.1 200 OK\r\n");
			mg_printf(conn, "Content-Type: text/xml\r\n");
			mg_printf(conn, "Cache: no-cache\r\n\r\n");
			mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
			mg_printf(conn, "<unit>");
			mg_printf(conn, "<command>start_repeater</command>");
			mg_printf(conn, "<cmd_result>1</cmd_result>");
			mg_printf(conn, "<result>1</result>");
			mg_printf(conn, "<id>%d</id>", nId);
			mg_printf(conn, "<static>%d</static>", (sStatic == "1") ? 1 : 0);
			mg_printf(conn, "<input_videoaddr>%s</input_videoaddr>", sVideoAddr.c_str());
			mg_printf(conn, "<input_videoport>%d</input_videoport>", nVideoPort);
			mg_printf(conn, "<output_videoaddr>%s</output_videoaddr>", sOutputVideoAddr.c_str());
			mg_printf(conn, "<output_videoport>%d</output_videoport>", nOutputVideoPort);
			mg_printf(conn, "<hbt_msg>%s</hbt_msg>", sHbtMsg.c_str());
			ostringstream os1;
			std::string sUrlBase;
//			os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << "/repeater/heartbeat?msg=" << sHbtMsg;
			os1 << g_config.m_sWebBase << "/repeater/heartbeat?msg=" << sHbtMsg;
			sUrlBase = os1.str();
			mg_printf(conn, "<hbt_url>%s</hbt_url>", url_encode(sUrlBase).c_str());
			mg_printf(conn, "<error></error>");
			std::string xml = GetUnitinfoModule();
			mg_write(conn, xml.c_str(), xml.size());
			mg_printf(conn, "</unit>");
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_repeater_request");
			web_show_xml_cmd_response(conn, "start_repeater", "0", "Errore in <start_repeater>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "start_repeater", "0", "none parameter found");
	return;
}


void CQuadManager::web_manage_stop_repeater_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string s_id;
	int n_id;
	string sHbtMsg;
	CUdpStreamRepeater* pRepeater = NULL;
	if(request_info->query_string)
	{
		try{
			s_id = web_get_param(request_info, "id");
			if (( !s_id.empty() ) && (CStringUtil::is_number(s_id))) {
				n_id = atoi(s_id.c_str());
				try{		
					//si bloccano gli altri thread
					pthread_mutex_lock(&m_mutex);

					if (n_id >= MAX_NUM_REPEATERS){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di stop_repeater per 'id' inesistente: %d", n_id);
						web_show_xml_cmd_response(conn, "stop_repeater", "0", "id inesistente");
						//si sbloccano i thread
						pthread_mutex_unlock(&m_mutex);
						return;
					}
					
					m_pUdpStreamRepeaterArray[n_id]->StopStreamRepeater();

					//si sbloccano i thread
					pthread_mutex_unlock(&m_mutex);
					web_show_xml_cmd_response(conn, "stop_repeater", "1", "");
					return;
				}catch(...)
				{
					Log(ENG_LOG_WARNING, "Eccezione in web_manage_stop_repeater_request");
					web_show_xml_cmd_response(conn, "stop_repeater", "0", "Errore in <stop_repeater>");
					//si sbloccano i thread
					pthread_mutex_unlock(&m_mutex);
					return;
				}




				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di stop_repeater senza il parametro 'id'");
				web_show_xml_cmd_response(conn, "stop_repeater", "0", "Specificare id");
				return;
			}
			else{
				sHbtMsg = web_get_param(request_info, "heartbeat");
				if ( sHbtMsg.empty() ) {
					Log(ENG_LOG_WARNING, "Ricevuta una richiesta di stop_repeater senza il parametro 'heartbeat'");
					web_show_xml_cmd_response(conn, "stop_repeater", "0", "Specificare heartbeat");
					return;
				}

				try{		
					//si bloccano gli altri thread
					pthread_mutex_lock(&m_mutex);

					pRepeater = GetRepeaterByHeartbeat(sHbtMsg);

					if (pRepeater == NULL){
						Log(ENG_LOG_WARNING, "Ricevuta una richiesta di stop_repeater per 'heartbeat' non trovato: %s", sHbtMsg.c_str());
						web_show_xml_cmd_response(conn, "stop_repeater", "0", "repeater non trovato");
						//si sbloccano i thread
						pthread_mutex_unlock(&m_mutex);
						return;
					}
					
					pRepeater->StopStreamRepeater();

					//si sbloccano i thread
					pthread_mutex_unlock(&m_mutex);
					web_show_xml_cmd_response(conn, "stop_repeater", "1", "");
					return;
				}catch(...)
				{
					Log(ENG_LOG_WARNING, "Eccezione in web_manage_stop_repeater_request");
					web_show_xml_cmd_response(conn, "stop_repeater", "0", "Errore in <stop_repeater>");
					//si sbloccano i thread
					pthread_mutex_unlock(&m_mutex);
					return;
				}

			}
		}catch(...)
		{
				Log(ENG_LOG_WARNING, "Eccezione in web_manage_stop_repeater_request");
				web_show_xml_cmd_response(conn, "stop_repeater", "0", "Errore in <stop_repeater>");
				return;
		}

	}
	else
		web_show_xml_cmd_response(conn, "stop_repeater", "0", "none parameter found");
	return;
}



void CQuadManager::web_manage_repeater_heartbeat_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sHbtMsg;
	string status="", error="";
	int result=0;
	CUdpStreamRepeater* pRepeater = NULL;
	if(request_info->query_string)
	{
		sHbtMsg = web_get_param(request_info, "msg");
		if ( sHbtMsg.empty() ) {
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di repeater_heartbeat senza il parametro 'msg'");
			error = "Specificare msg";
			status = "error";
		}else{
			try{		
				//si bloccano gli altri thread
				pthread_mutex_lock(&m_mutex);

				pRepeater = GetRepeaterByHeartbeat(sHbtMsg);

				if (pRepeater == NULL){
					Log(ENG_LOG_INFO, "Ricevuta una richiesta di repeater_heartbeat per 'heartbeat' non trovato: %s", sHbtMsg.c_str());
					error = "repeater non trovato";
					status = "inactive";
				}else{
					pRepeater->Heartbeat();
					error = "";
					status = "active";
					result = 1;
				}
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
			}catch(...)
			{
				Log(ENG_LOG_WARNING, "Eccezione in web_manage_repeater_heartbeat_request");
				error = "Errore in <repeater_heartbeat>";
				status = "error";
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
			}
		}



		mg_printf(conn, "HTTP/1.1 200 OK\r\n");
		mg_printf(conn, "Content-Type: text/xml\r\n");
		mg_printf(conn, "Cache: no-cache\r\n\r\n");
		mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
		mg_printf(conn, "<unit>");
		mg_printf(conn, "<command>repeater_heartbeat</command>");
		mg_printf(conn, "<cmd_result>%d</cmd_result>", result);
		mg_printf(conn, "<result>%d</result>", result);
		mg_printf(conn, "<status>%s</status>", status.c_str());
		mg_printf(conn, "<error>%s</error>", error.c_str());
		std::string xml = GetUnitinfoModule();
		mg_write(conn, xml.c_str(), xml.size());
		mg_printf(conn, "</unit>");


	}
	else
		web_show_xml_cmd_response(conn, "repeater_heartbeat", "0", "none parameter found");
	return;
}





void CQuadManager::web_manage_licensed_requests(struct mg_connection *conn, const struct mg_request_info *request_info)
{
#ifdef PBLICENSE_LIB
	if(g_config.m_bLicenseValid && g_config.m_bLicenseVerified && IsEnabled()){
		g_logger.Log(ENG_LOG_VERBOSE, "request permission granted");
	}else{
		g_logger.Log(ENG_LOG_ERR, "request permission from %s not granted - %s", ip_to_string(request_info->remote_ip).c_str(), request_info->uri);
		mg_printf(conn, "%s", "HTTP/1.1 403 Forbidden\r\n");
		mg_printf(conn, "%s", "Content-Type: text/plain\r\n\r\n");
		mg_printf(conn, "%s", "Error 403: Forbidden ");
		mg_printf(conn, "%s", "You don't have permission to access %s on this server", request_info->uri);
		return;
	}
#endif //PBLICENSE_LIB
	if(!strcmp( request_info->uri, "/anywall/start_vw" ))
	{
		web_manage_start_vw_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/anywall/start_fs" ))
	{
		g_manager.web_manage_start_fs_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/desktop_sender/start" ))
	{
		g_manager.web_manage_start_desktop_sender_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/desktop_sender/stop" ))
	{
		g_manager.web_manage_stop_desktop_sender_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/desktop_sender/heartbeat" ))
	{
		g_manager.web_manage_desktop_sender_heartbeat_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/repeater/start" ))
	{
		g_manager.web_manage_start_repeater_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/repeater/stop" ))
	{
		g_manager.web_manage_stop_repeater_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/repeater/heartbeat" ))
	{
		g_manager.web_manage_repeater_heartbeat_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/start_vw" ))
	{
		g_manager.web_manage_start_vw_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/start_fs" ))
	{
		g_manager.web_manage_start_fs_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/notify/start" ))
	{
		g_manager.web_manage_start_notify_request(conn, request_info);
	}
	else if(!strcmp( request_info->uri, "/notify/stop" ))
	{
		g_manager.web_manage_stop_notify_request(conn, request_info);
	}
}
void CQuadManager::web_manage_config_put_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sConfig;

	std::string method(request_info->request_method);
	std::string postdata="";

	char content_length[1025];
	memset(content_length, 0x00, sizeof(content_length));
	const char *content_length_header;

	if ((content_length_header = mg_get_header(conn, "Content-Length")) == NULL || sscanf(content_length_header, "%1024[^:]", content_length) == 0) {
		g_logger.Log(ENG_LOG_DEBUG, "web_manager_callback impossibile ricavare Content-Length dalla chiamata");
	}else{
		g_logger.Log(ENG_LOG_DEBUG, "Content-Length = %s", content_length);
	}
	int buffer_length = 1000;
	if((content_length)&&(strlen(content_length) > 0)){
		try{
			buffer_length = atoi(content_length) + 1;
		}catch(...){}
	}


	if (method != "POST") {
		web_show_xml_cmd_response(conn, "config_put", "0", "Nessuna configurazione da salvare", false);
		return;
	}

	if(request_info->query_string == NULL)
	{
		web_show_xml_cmd_response(conn, "config_put", "0", "none parameter found", false);
		return;
	}

	sConfig = web_get_param(request_info, "configname");
	if(sConfig.empty()){
		web_show_xml_cmd_response(conn, "config_put", "0", "Nessuna configurazione da salvare", false);
		return;
	}

	//reading the post data that comes in
	int bytes = 0;
	long tot_bytes=0;
	char buffer[513];
	std::string inst = "";
	if(g_config.m_nInstance > 0)
		inst = string("_") + CStringUtil::to_string(g_config.m_nInstance);

	std::string dirpath = g_config.m_sHomeDir + std::string(ARCHIVE_SUBDIR) + std::string(STATUS_SUBDIR) + sConfig + inst;
	std::string zippath = g_config.m_sHomeDir + std::string(ARCHIVE_SUBDIR) + std::string(STATUS_SUBDIR) + sConfig + inst + std::string(".zip");

	std::ofstream outfile(zippath.c_str(), std::ofstream::binary);

	memset(buffer, 0x00, sizeof(buffer));
	while ((bytes = mg_read(conn, buffer, sizeof (buffer)-1)) > 0) {
		outfile.write(buffer, bytes);
		memset(buffer, 0x00, sizeof(buffer));
		tot_bytes += bytes;
		if(bytes < 512)
			break;
	}
	outfile.close();
	g_logger.Log(ENG_LOG_DEBUG, "Written %ld bytes", tot_bytes);

	char sZipExe[1000];
	sprintf(sZipExe, "%s%szip_folder.bat", g_config.m_sHomeDir.c_str(), BIN_SUBDIR);
	char sZipParams[1000];
	sprintf(sZipParams, " unzip \"%s\" \"%s%s%s\"", zippath.c_str(), g_config.m_sHomeDir.c_str(), ARCHIVE_SUBDIR, STATUS_SUBDIR);
	g_logger.Log(ENG_LOG_DEBUG, "Executing %s %s", sZipExe, sZipParams);

	time_t t0 = time(NULL);

	SHELLEXECUTEINFO ShExecInfo = {0};
	ShExecInfo.cbSize = sizeof(SHELLEXECUTEINFO);
	ShExecInfo.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
	ShExecInfo.hwnd = NULL;
	ShExecInfo.lpVerb = NULL;
	ShExecInfo.lpFile = sZipExe;		
	ShExecInfo.lpParameters = sZipParams;	
	ShExecInfo.lpDirectory = NULL;
	ShExecInfo.nShow = SW_HIDE;
	ShExecInfo.hInstApp = NULL;	
	int ret = ShellExecuteEx(&ShExecInfo);
//	WaitForSingleObject(ShExecInfo.hProcess,INFINITE);
	if(ret==0)
	{
		std::string error_msg = "codice di errore " +  CStringUtil::to_string(GetLastError());
		Log(ENG_LOG_WARNING, "Ricevuta una richiesta di config_put: %s", error_msg.c_str() );
		web_show_xml_cmd_response(conn, "config_put", "0", "config_put fallita", false);
		return;
	}
	if(ShExecInfo.hProcess){
		DWORD rc;
		int i=0;
		int MAX_CYCLES = 100; //si aspetta al massimo 10 secondi
		while(i < MAX_CYCLES){
			if(g_want_stop){
				Log(ENG_LOG_TRACE, "web_manage_config_put_request exit: application want stop");
				return;
			}
			i++;
			rc = WaitForSingleObject(ShExecInfo.hProcess, 100);
			if(GetExitCodeProcess(ShExecInfo.hProcess, &rc)){
				if(	rc!=STILL_ACTIVE ){
					time_t t1 = time(NULL);
					Log(ENG_LOG_TRACE, "web_manage_config_put_request script eseguito in [%d cycles of 100ms]  [%d] sec", i, (int(t1-t0)));
					break;
				}
			}
		}
		if(i >= MAX_CYCLES){
			time_t t1 = time(NULL);
			Log(ENG_LOG_TRACE, "web_manage_config_put_request script non terminato dopo [%d] sec", t1-t0);
		}
	}
	CloseHandle(ShExecInfo.hProcess);

	g_logger.Log(ENG_LOG_DEBUG, "Batch executed");
	_unlink(zippath.c_str());
	struct stat filestatus;
	if ( stat(dirpath.c_str(), &filestatus) != 0) {
		Log(ENG_LOG_ERR, "Impossibile trovare la directory %s", dirpath.c_str());
		web_show_xml_cmd_response(conn, "config_put", "0", "Configurazione non trovata", false);
		return;
	}

	std::string cfg = sConfig+inst;
//	if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "archive_config", sConfig.c_str())){
	if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "archive_config", cfg.c_str())){
		Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [archive_config=%s] in %s", cfg.c_str(), g_config.m_sConfigFile.c_str());
		web_show_xml_cmd_response(conn, "config_put", "0", "fallito il caricamento della configurazione", false);
		return;
	}
	web_show_xml_cmd_response(conn, "config_put", "1", "", false);
	SetNeedRestart();
	return;
}
void CQuadManager::web_manage_config_xml_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	WIN32_FIND_DATA		findData;
	char				searchPath[MAX_PATH];
	sprintf_s(searchPath, "%s%s%s*", g_config.m_sHomeDir.c_str(), ARCHIVE_SUBDIR, STATUS_SUBDIR);

	HANDLE h = FindFirstFile(searchPath, &findData);
	bool found = false;

    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "Content-Type: text/xml\r\n");
	mg_printf(conn, "Cache: no-cache\r\n");
	mg_printf(conn, "Connection: close\r\n\r\n");
    mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n");
//	std::string xml = utf8_encode(g_config.GetConfigXml());
	std::string xml = g_config.GetConfigXml();
	mg_write(conn, xml.c_str(), xml.size());
	return;
}





void CQuadManager::web_manage_config_get_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sConfig;
	if(request_info->query_string)
	{
		sConfig = web_get_param(request_info, "configname");
		if(sConfig.empty()){
			web_show_xml_cmd_response(conn, "config_get", "0", "Nessuna configurazione da salvare", false);
			return;
		}
			
		try
		{

			std::string inst = "";
			if(g_config.m_nInstance > 0)
				inst = string("_") + CStringUtil::to_string(g_config.m_nInstance);
			char sZipExe[1000];
			sprintf(sZipExe, "%s%szip_folder.bat", g_config.m_sHomeDir.c_str(), BIN_SUBDIR);

			char sStatusPath[1000];
			sprintf(sStatusPath, "%s%s", g_config.m_sHomeDir.c_str(), STATUS_SUBDIR);
			char sZipPath[1000];
			sprintf(sZipPath, "%s%s%s%s%s", g_config.m_sHomeDir.c_str(), ARCHIVE_SUBDIR, STATUS_SUBDIR, sConfig.c_str(), inst.c_str());

			char sZipParams[1000];
//			sprintf(sZipParams, " zip \"%s%s\" \"%s%s%s%s%s\"", g_config.m_sHomeDir.c_str(), STATUS_SUBDIR, g_config.m_sHomeDir.c_str(), ARCHIVE_SUBDIR, STATUS_SUBDIR, sConfig.c_str(), inst.c_str());
			sprintf(sZipParams, " zip \"%s\" \"%s\"", sStatusPath, sZipPath);




			struct stat filestatus;

			char sTempDir[1024];
			sprintf(sTempDir, "%s/", sZipPath);
			if ( stat(sTempDir, &filestatus) != 0) {
				Log(ENG_LOG_DEBUG, "richiesta di config_get: creo la directory %s", sTempDir );
				my_mkdir(sTempDir);
			}

			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);


			std::string fileStatus = string(sTempDir) + string("quad_manager") + inst + string(".status");
			Log(ENG_LOG_DEBUG, "richiesta di config_get: salvo lo stato del manager %s", fileStatus.c_str() );
			SaveStatus(fileStatus);


			if(m_pUdpStreamRepeaterArray){
				for (int i=0; i<MAX_NUM_REPEATERS ; i++){
					if (m_pUdpStreamRepeaterArray[i] == NULL){
						continue;
					}
					if ( !m_pUdpStreamRepeaterArray[i]->IsFree() ){
						fileStatus = string(sTempDir) + string("repeater") + inst + string("_") + CStringUtil::to_string(i) + string(".status");
						Log(ENG_LOG_DEBUG, "richiesta di config_get: salvo lo stato del repeater %d in %s", i, fileStatus.c_str() );
						m_pUdpStreamRepeaterArray[i]->SaveStatus(fileStatus);
					}
				}
			}
			if(m_pDesktopSender){
				if (!m_pDesktopSender->IsIdle()){
					fileStatus = string(sTempDir) + string("desktop_sender") + inst + string(".status");
					Log(ENG_LOG_DEBUG, "richiesta di config_get: salvo lo stato del desktop sender in %s", fileStatus.c_str() );
					m_pDesktopSender->SaveStatus(fileStatus);
				}
			}
			if (m_pViewerArray != NULL)
			{	
				for (int i=0 ; i<m_nNumViewers; i++){
					if (m_pViewerArray[i] != NULL){
						switch(m_nCurrentMode)
						{
							case MODE_DESKTOP:
								Log(ENG_LOG_DEBUG, "richiesta di config_get: NON salvo lo stato del desktop %d", i );
								break;
							case MODE_BROWSER:
								fileStatus = string(sTempDir) + string("browser") + inst + string("_") + CStringUtil::to_string(i) + string(".status");
								Log(ENG_LOG_DEBUG, "richiesta di config_get: salvo lo stato del browser %d in %s", i, fileStatus.c_str() );
								m_pViewerArray[i]->SaveConfig(fileStatus);
								break;
							case MODE_VIDEOWALL:
								fileStatus = string(sTempDir) + string("videowall") + inst + string("_") + CStringUtil::to_string(i) + string(".status");
								Log(ENG_LOG_DEBUG, "richiesta di config_get: salvo lo stato del viewer videowall %d in %s", i, fileStatus.c_str() );
								m_pViewerArray[i]->SaveConfig(fileStatus);
								break;
							case MODE_FREESTANDING:
								fileStatus = string(sTempDir) + string("fs") + inst + string("_") + CStringUtil::to_string(i) + string(".status");
								Log(ENG_LOG_DEBUG, "richiesta di config_get: salvo lo stato del viewer freestandig %d in %s", i, fileStatus.c_str() );
								m_pViewerArray[i]->SaveConfig(fileStatus);
								break;
							case MODE_QUAD:
							default:
								fileStatus = string(sTempDir) + string("viewer") + inst + string("_") + CStringUtil::to_string(i) + string(".status");
								Log(ENG_LOG_DEBUG, "richiesta di config_get: salvo lo stato del viewer %d in %s", i, fileStatus.c_str() );
								m_pViewerArray[i]->SaveConfig(fileStatus);
								if(!m_pViewerArray[i]->GetRollingUrl().empty()){
									fileStatus = string(sTempDir) + string("rolling") + inst + string("_") + CStringUtil::to_string(i) + string(".xml");
									Log(ENG_LOG_DEBUG, "richiesta di config_get: salvo il rolling %d in %s", i, fileStatus.c_str() );
									copy_file(m_pViewerArray[i]->GetRollingUrl(), fileStatus);
								}
								break;
						}
					}
				}
			}

			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			time_t t0 = time(NULL);

			std::string zippath = g_config.m_sHomeDir + std::string(ARCHIVE_SUBDIR) + std::string(STATUS_SUBDIR) + sConfig + inst + std::string(".zip");
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di get_config: %s", sZipExe );
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di get_config: %s", sZipParams );
			SHELLEXECUTEINFO ShExecInfo = {0};
			ShExecInfo.cbSize = sizeof(SHELLEXECUTEINFO);
			ShExecInfo.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
			ShExecInfo.hwnd = NULL;
			ShExecInfo.lpVerb = NULL;
			ShExecInfo.lpFile = sZipExe;		
			ShExecInfo.lpParameters = sZipParams;	
			ShExecInfo.lpDirectory = NULL;
			ShExecInfo.nShow = SW_HIDE;
			ShExecInfo.hInstApp = NULL;	
			int ret = ShellExecuteEx(&ShExecInfo);
//			WaitForSingleObject(ShExecInfo.hProcess,INFINITE);
			if(ret==0)
			{
				std::string error_msg = "codice di errore " +  CStringUtil::to_string(GetLastError());
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di config_get: %s", error_msg.c_str() );
				web_show_xml_cmd_response(conn, "config_get", "0", "config_get fallita", false);
				return;
			}
			if(ShExecInfo.hProcess){
				DWORD rc;
				int i=0;
				int MAX_CYCLES = 100; //si aspetta al massimo 10 secondi
				while(i < MAX_CYCLES){
					if(g_want_stop){
						Log(ENG_LOG_TRACE, "web_manage_config_get_request exit: application want stop");
						return;;
					}
					i++;
					rc = WaitForSingleObject(ShExecInfo.hProcess, 100);
					if(GetExitCodeProcess(ShExecInfo.hProcess, &rc)){
						if(	rc!=STILL_ACTIVE ){
							time_t t1 = time(NULL);
							Log(ENG_LOG_TRACE, "web_manage_config_get_request script eseguito in [%d cycles of 100ms]  [%d] sec", i, (int(t1-t0)));
							break;
						}
					}
				}
				if(i >= MAX_CYCLES){
					time_t t1 = time(NULL);
					Log(ENG_LOG_TRACE, "web_manage_config_get_request script non terminato dopo [%d] sec", t1-t0);
				}
			}
			CloseHandle(ShExecInfo.hProcess);

			if( _access( zippath.c_str(), 0 ) == 0 ){
				mg_send_file(conn, zippath.c_str());
			}else
				web_show_xml_cmd_response(conn, "config_get", "0", "config_get fallita", false);

			_unlink(zippath.c_str());
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_config_get_request");
			web_show_xml_cmd_response(conn, "config_get", "0", "Errore in <config_get>", false);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "config_get", "0", "none parameter found", false);
	return;
}

void CQuadManager::web_manage_config_save_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sConfig;
	if(request_info->query_string)
	{
		sConfig = web_get_param(request_info, "configname");
		if(sConfig.empty()){
			web_show_xml_cmd_response(conn, "save_config", "0", "Nessuna configurazione da salvare");
			return;
		}
			
		try
		{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);

			char sDestDir[MAX_PATH];
			sprintf(sDestDir, "%s%s%s%s\0\0", g_config.m_sHomeDir.c_str(), ARCHIVE_SUBDIR, STATUS_SUBDIR, sConfig.c_str());
			std::string dest = string(sDestDir);
			std::replace(dest.begin(), dest.end(), '/', '\\');

			char sSrcDir[MAX_PATH];
			sprintf(sSrcDir, "%s%s*\0\0", g_config.m_sHomeDir.c_str(), STATUS_SUBDIR);

			SHFILEOPSTRUCT s = { 0 };
//			s.hwnd = NULL;
			s.wFunc = FO_COPY;
			s.pTo = dest.c_str();
			s.pFrom = sSrcDir;
			s.fFlags = FOF_SILENT | FOF_NOCONFIRMMKDIR | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_NO_UI;
			int ret = SHFileOperation( &s );


			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			if( ret == 0){
				Log(ENG_LOG_NOTICE, "copiato  %s  -->  %s", sSrcDir, dest.c_str());
				web_show_xml_cmd_response(conn, "save_config", "1", "");
			}else{
				Log(ENG_LOG_WARNING, "%s non copiato in  %s  (ret=%02X)", sSrcDir, dest.c_str(), ret);
				web_show_xml_cmd_response(conn, "save_config", "0", "save_config fallita");
			}
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_config_save_request");
			web_show_xml_cmd_response(conn, "save_config", "0", "Errore in <save_config>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "save_config", "0", "none parameter found");
	return;
}
void CQuadManager::web_manage_config_load_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sConfig;
	if(request_info->query_string)
	{
		sConfig = web_get_param(request_info, "configname");
		if(sConfig.empty()){
			web_show_xml_cmd_response(conn, "load_config", "0", "Nessuna configurazione da caricare");
			return;
		}

		std::string path = g_config.m_sHomeDir + string(ARCHIVE_SUBDIR) + string(STATUS_SUBDIR) + sConfig;
		std::replace(path.begin(), path.end(), '/', '\\');

		struct stat filestatus;
		if ( stat(path.c_str(), &filestatus) != 0) {
			Log(ENG_LOG_ERR, "Impossibile trovare la directory %s", path.c_str());
			web_show_xml_cmd_response(conn, "load_config", "0", "Configurazione non trovata");
			return;
		}

		if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "archive_config", sConfig.c_str())){
			Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [archive_config=%s] in %s", sConfig.c_str(), g_config.m_sConfigFile.c_str());
			web_show_xml_cmd_response(conn, "load_config", "0", "fallito il caricamento della configurazione");
			return;
		}
		web_show_xml_cmd_response(conn, "load_config", "1", "");
		SetNeedRestart();
		return;

			
		try
		{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
/*
			sprintf(sDestDir, "%s%s%s%s\0\0", g_config.m_sHomeDir.c_str(), ARCHIVE_SUBDIR, STATUS_SUBDIR, sConfig.c_str());
			std::string dest = string(sDestDir);
			std::replace(dest.begin(), dest.end(), '/', '\\');

			char sSrcDir[MAX_PATH];
			sprintf(sSrcDir, "%s%s*\0\0", g_config.m_sHomeDir.c_str(), STATUS_SUBDIR);
*/

/*
			char currentDirectory[MAX_PATH];
			memset(currentDirectory, 0x00, sizeof(currentDirectory));
			GetCurrentDirectory(MAX_PATH,currentDirectory);
			Log(ENG_LOG_NOTICE, "currentDirectory: %s", currentDirectory);
*/

			std::string src = g_config.m_sHomeDir + string(ARCHIVE_SUBDIR) + string(STATUS_SUBDIR) + sConfig;
			std::replace(src.begin(), src.end(), '/', '\\');
//			std::replace(src.begin(), src.end(), '\\', '/');

/*
			char shortname[MAX_PATH];
			memset(shortname, 0x00, sizeof(shortname));
			long     length = 0;
			TCHAR*   buffer = NULL;
			length = GetShortPathName(src.c_str(), NULL, 0);
			length = GetShortPathName(src.c_str(), shortname, length);

			Log(ENG_LOG_NOTICE, "long name = %s shortname = %s", src.c_str(), shortname);
*/

//			sprintf(sSrcDir, "%s%s%s%s\0\0", g_config.m_sHomeDir.c_str(), ARCHIVE_SUBDIR, STATUS_SUBDIR, sConfig.c_str());
			char sSrcDir[MAX_PATH];
			sprintf(sSrcDir, "%s\\*.*\0\0", src.c_str());

			std::string statusdir = std::string(STATUS_SUBDIR);
			statusdir.erase(statusdir.find_last_not_of("/")+1);
			std::string dest = g_config.m_sHomeDir + statusdir;
			std::replace(dest.begin(), dest.end(), '/', '\\');
//			std::replace(dest.begin(), dest.end(), '\\', '/');
			char sDestDir[MAX_PATH];
//			sprintf(sDestDir, "%s%s\0\0", g_config.m_sHomeDir.c_str(), STATUS_SUBDIR);
			sprintf(sDestDir, "%s\0\0", dest.c_str());



//			SHFILEOPSTRUCT s = { 0 };
			SHFILEOPSTRUCT s;
			ZeroMemory(&s, sizeof(SHFILEOPSTRUCT));
//			s.hwnd = NULL;
			s.wFunc = FO_COPY;
			s.pFrom = sSrcDir;
			s.pTo = sDestDir;
			s.fFlags = FOF_NO_UI | FOF_FILESONLY;
//			s.fFlags = FOF_FILESONLY | FOF_SIMPLEPROGRESS | FOF_NORECURSION;
//			s.fFlags = FOF_SILENT | FOF_NOCONFIRMMKDIR | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_NO_UI | FOF_FILESONLY | FOF_NORECURSION;
//			s.fFlags = FOF_NO_UI ;
			int ret = SHFileOperation( &s );


			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
/*
			memset(currentDirectory, 0x00, sizeof(currentDirectory));
			GetCurrentDirectory(MAX_PATH,currentDirectory);
			Log(ENG_LOG_NOTICE, "currentDirectory: %s", currentDirectory);

*/

			if( ret == 0){
				Log(ENG_LOG_NOTICE, "copiato  %s  -->  %s", sSrcDir, sDestDir);
				web_show_xml_cmd_response(conn, "load_config", "1", "");
				SetNeedRestart();
			}else{
				Log(ENG_LOG_WARNING, "%s non copiato in  %s  (ret=%02X)", sSrcDir, sDestDir, ret);
				web_show_xml_cmd_response(conn, "load_config", "0", "load_config fallita");
			}
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_config_load_request");
			web_show_xml_cmd_response(conn, "load_config", "0", "Errore in <load_config>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "load_config", "0", "none parameter found");
	return;
}
void CQuadManager::web_manage_config_list_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	WIN32_FIND_DATA		findData;
	char				searchPath[MAX_PATH];
	sprintf_s(searchPath, "%s%s%s*", g_config.m_sHomeDir.c_str(), ARCHIVE_SUBDIR, STATUS_SUBDIR);

	HANDLE h = FindFirstFile(searchPath, &findData);
	bool found = false;

    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
	mg_printf(conn, "Connection: close\r\n");
    mg_printf(conn, "Content-Type: text/xml\r\n");
	mg_printf(conn, "Cache: no-cache\r\n\r\n");
    mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
	mg_printf(conn, "<config_list>\r\n");

	if (h != INVALID_HANDLE_VALUE)
	{
		do
		{
			if ((findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (findData.cFileName[0] != '.'))
			{
				std::string name = utf8_encode(std::string(findData.cFileName));

				mg_printf(conn, "<config>%s</config>\r\n", name.c_str());
				found=true;

			}
		}
		while (FindNextFile(h, &findData));
	}
	FindClose(h);
	if(!found)
		mg_printf(conn, "<error>None cofiguration found</error>\r\n");

	mg_printf(conn, "</config_list>\r\n");
	return;
}




void CQuadManager::web_manage_config_delete_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sConfig;
	if(request_info->query_string)
	{
		sConfig = web_get_param(request_info, "configname");
		if(sConfig.empty()){
			web_show_xml_cmd_response(conn, "config_delete", "0", "Nessuna configurazione da eliminare");
			return;
		}
			
		try
		{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);


			char sSrcDir[MAX_PATH];
			sprintf(sSrcDir, "%s%s%s%s\0\0", g_config.m_sHomeDir.c_str(), ARCHIVE_SUBDIR, STATUS_SUBDIR, sConfig.c_str());
//			sprintf(sSrcDir, "%s%s*\0\0", g_config.m_sHomeDir.c_str(), STATUS_SUBDIR);
//			sprintf(sSrcDir, "c:\\prd\\quad2\\status\\*\0\0");

			SHFILEOPSTRUCT s = { 0 };
//			s.hwnd = NULL;
			s.wFunc = FO_DELETE;
//			s.pTo = dest.c_str();
			s.pFrom = sSrcDir;
			s.fFlags = FOF_SILENT | FOF_NOCONFIRMMKDIR | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_NO_UI;
			int ret = SHFileOperation( &s );


			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);

			if( ret == 0){
				Log(ENG_LOG_NOTICE, "eliminata  %s  ", sSrcDir);
				web_show_xml_cmd_response(conn, "config_delete", "1", "configurazione eliminata");
			}else{
				Log(ENG_LOG_WARNING, "%s non eliminata  (ret=%02X)", sSrcDir, ret);
				web_show_xml_cmd_response(conn, "config_delete", "0", "configurazione non eliminata");
			}
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_config_delete_request");
			web_show_xml_cmd_response(conn, "config_delete", "0", "Errore in <config_delete>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else
		web_show_xml_cmd_response(conn, "config_delete", "0", "none parameter found");
	return;
}



void CQuadManager::web_manage_echo_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	string sMsg;
	if(request_info->query_string)
	{
		sMsg = web_get_param(request_info, "msg");
		if(sMsg.empty()){
			web_show_xml_cmd_response(conn, "echo", "0", "Nessun messaggio da ritornare");
			return;
		}

		mg_printf(conn, "HTTP/1.1 200 OK\r\n");
		mg_printf(conn, "Content-Type: text/xml\r\n");
		mg_printf(conn, "Cache: no-cache\r\n");
		mg_printf(conn, "Connection: close\r\n\r\n");
		mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n");
		mg_printf(conn, "<unit>\r\n");
		mg_printf(conn, "<command>echo</command>\r\n");
		mg_printf(conn, "<cmd_result>1</cmd_result>\r\n");
		mg_printf(conn, "<result>1</result>\r\n");
		mg_printf(conn, "<msg>%s</msg>\r\n", sMsg.c_str());
		mg_printf(conn, "</unit>\r\n");
			
	}
	else
		web_show_xml_cmd_response(conn, "echo", "0", "none parameter found");
	return;
}

void CQuadManager::web_manage_start_playlist_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	std::string sValue = "";
	std::string sType = "xml";
	string sC_tel = "";
	string sViewer_id;
	int nViewer_id;
	string sLabel, sExtraInfo;
	string sBorderColor, sBorderSize;
	string sZoomRows, sZoomCols, sZoomRow, sZoomCol;
	int nZoomRows, nZoomCols, nZoomRow, nZoomCol;

	std::string method(request_info->request_method);
	std::string postdata="";
	if (method == "POST") {
		try{
			//reading the post data that comes in
			int bytes = 0;
			char buffer[1000];
			while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
				postdata = postdata.append(buffer, bytes);
				if(postdata.length()>999){
					postdata = std::string("");
				}
			}
			if ( !postdata.empty()) {
				//trim trailing spaces
				postdata.erase(postdata.find_last_not_of("\n\r\t")+1);
			}
		}catch(...)
		{
			postdata = std::string("");
		}
	}else{
//		web_show_xml_cmd_response(conn, "start_playlist", "0", "Wrong http method: need POST");
//		return;
	}


	try{
		sValue = web_get_param_post(request_info, postdata.c_str(), "type");
		if ( !sValue.empty() ){
			sType = sValue;
		}
		sViewer_id = web_get_param_post(request_info, postdata.c_str(), "viewer_id");
		if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_playlist senza il parametro 'viewer_id'");
			web_show_xml_cmd_response(conn, "start_playlist", "0", "Specificare viewer_id");
			return;
		}
		nViewer_id = atoi(sViewer_id.c_str());
		
		sLabel = web_get_param_post(request_info, postdata.c_str(), "label");
		if (sLabel.empty()){
			Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di start_playlist con 'label' vuoto");
		}

		sExtraInfo = web_get_param_post(request_info, postdata.c_str(), "extra_info");
		if (!sExtraInfo.empty()){
			Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di start_playlist con 'extra_info' = %s", sExtraInfo.c_str());
		}

		
		sBorderColor = web_get_param_post(request_info, postdata.c_str(), "border_color");
		if (sBorderColor.empty()){
			
			Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di start_playlist con 'border_color' vuoto");
		}
		
		sBorderSize = web_get_param_post(request_info, postdata.c_str(), "border_size");
		if (sBorderSize.empty()){
			
			Log(ENG_LOG_DEBUG, "Ricevuta una richiesta di start_playlist con 'border_size' vuoto");
		}

		nZoomRows=1;
		sZoomRows = web_get_param_post(request_info, postdata.c_str(), "rows");
		if (( !sZoomRows.empty()) && (CStringUtil::is_number(sZoomRows))) {
			try{nZoomRows = atoi(sZoomRows.c_str());}catch(...){nZoomRows=1;}
			if(nZoomRows < 1)
				nZoomRows=1;
		}
		nZoomCols=1;
		sZoomCols = web_get_param_post(request_info, postdata.c_str(), "cols");
		if (( !sZoomCols.empty()) && (CStringUtil::is_number(sZoomCols))) {
			try{nZoomCols = atoi(sZoomCols.c_str());}catch(...){nZoomCols=1;}
			if(nZoomCols < 1)
				nZoomCols=1;
		}
		nZoomRow=0;
		sZoomRow = web_get_param_post(request_info, postdata.c_str(), "row");
		if (( !sZoomRow.empty()) && (CStringUtil::is_number(sZoomRow))) {
			try{nZoomRow = atoi(sZoomRow.c_str());}catch(...){nZoomRows=0;}
			if(nZoomRow < 0)
				nZoomRow=0;
		}
		nZoomCol=0;
		sZoomCol = web_get_param_post(request_info, postdata.c_str(), "col");
		if (( !sZoomCol.empty()) && (CStringUtil::is_number(sZoomCol))) {
			try{nZoomCol = atoi(sZoomCol.c_str());}catch(...){nZoomCol=0;}
			if(nZoomCol < 0)
				nZoomCol=0;
		}

		if (nZoomRow > nZoomRows-1){
			nZoomRow = nZoomRows-1;
		}
		if (nZoomCol > nZoomCols-1){
			nZoomCol = nZoomCols-1;
		}
	}catch(...)
	{
		Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_playlist_request");
		web_show_xml_cmd_response(conn, "start_playlist", "0", "Errore in <start_playlist>");
		return;
	}

	std::string inst = "";
	if(g_config.m_nInstance > 0)
		inst =  CStringUtil::to_string(g_config.m_nInstance) + string("_");
	std::string playlistpath = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("playlist_") + inst + sViewer_id + string(".xspf");

	if(sType == "json"){ //json
	}else{ //xml
		try{
			sValue = web_get_param_post(request_info, postdata.c_str(), "xml", 10000);
			if ( sValue.empty() ){
				g_logger.Log(ENG_LOG_NOTICE, "comandata una start_playlist senza xml");
				web_show_xml_cmd_response(conn, "start_playlist", "0", "None xml found");
				return;
			}
			Log(ENG_LOG_VERBOSE, "start_playlist -->  %s", sValue.c_str());

			char* xml;
			xml = (char *)malloc(sValue.length()+2);
			memset(xml, 0x00, sValue.length()+2);
			sprintf(xml, "%s", sValue.c_str());




			FILE* f1;
			f1=fopen(playlistpath.c_str(), "w");
			if(f1==NULL)
			{
				g_logger.Log(ENG_LOG_ERR, "start_playlist: Failed to save playlist into %s", playlistpath );
				web_show_xml_cmd_response(conn, "start_playlist", "0", "Failed to save playlist");
				return;
			}

			fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n", f1);
			fputs("<playlist version=\"1\" xmlns=\"http://xspf.org/ns/0/\" xmlns:vlc=\"http://www.videolan.org/vlc/playlist/ns/0/\">\n", f1);
			if(!sLabel.empty())
				fprintf(f1, "<title>%s</title>\n", utf8_encode(sLabel).c_str());
			fputs("<trackList>\n", f1);

			rapidxml::xml_document<> doc;
			rapidxml::xml_node<> * root_node;

			// Parse the xml into doc 
			doc.parse<0>(xml);

			// Find our root node
			root_node = doc.first_node("TLCLIST");
			if(root_node)
			{
				// Iterate over the <TLC> nodes
				rapidxml::xml_node<> * tlc_node = root_node->first_node("TLC");
				for ( ; tlc_node; tlc_node = tlc_node->next_sibling())
	//			for (rapidxml::xml_node<> * tlc_node = root_node->first_node("TLC"); tlc_node; tlc_node = tlc_node->next_sibling())
				{
					rapidxml::xml_attribute<> * url = tlc_node->first_attribute("url");
					if(url == NULL){
						continue;
					}
					std::string t_url = std::string(url->value());
					Log(ENG_LOG_VERBOSE, "start_playlist t_url -->  %s", t_url.c_str());

					rapidxml::xml_attribute<> * c_tel = tlc_node->first_attribute("c_tel");
					std::string t_c_tel = "";
					if(c_tel != NULL){
						t_c_tel = std::string(c_tel->value());
					}
					
					rapidxml::xml_attribute<> * t_des = tlc_node->first_attribute("t_des");
					std::string t_t_des = "";
					if(t_des != NULL){
						t_t_des = std::string(t_des->value());
					}
					
					rapidxml::xml_attribute<> * duration = tlc_node->first_attribute("duration");
					std::string t_duration = std::string("60");
					if(duration != NULL){
						t_duration = std::string(duration->value());
					}
					g_logger.Log(ENG_LOG_DEBUG, "<TLC c_tel='%s' url='%s' duration='%s' t_des='%s'>", t_c_tel.c_str(), t_url.c_str(), t_duration.c_str(), t_t_des.c_str());
					fputs("<track>\n", f1);

	//				continue;

					fprintf(f1, "<location>%s</location>\n", utf8_encode(t_url).c_str());

					if(!t_t_des.empty())
						fprintf(f1, "<annotation>%s</annotation>\n", utf8_encode(t_t_des).c_str());
					if((!t_duration.empty())||(!t_c_tel.empty())){
						fputs("<extension application=\"http://www.videolan.org/vlc/playlist/0\">\n", f1);
						if(!t_c_tel.empty()){
							fprintf(f1, "<vlc:option>meta-url=%s</vlc:option>\n", utf8_encode(t_c_tel).c_str());
							if(!sC_tel.empty())
								sC_tel = sC_tel + std::string(",") + t_c_tel;
							else
								sC_tel = t_c_tel;
						}						
						if(!t_duration.empty()){
							fprintf(f1, "<vlc:option>run-time=%s</vlc:option>\n", t_duration.c_str());
						}
						fputs("</extension>\n", f1);
					}
					fputs("</track>\n", f1);

				}
			}
			fputs("</trackList>\n", f1);
			fputs("</playlist>\n", f1);
			fclose(f1);		
			doc.clear();
			free(xml);
		}catch(...){
			g_logger.Log(ENG_LOG_ERR, "start_playlist - error on parse xml");
			web_show_xml_cmd_response(conn, "start_playlist", "0", "error on parse xml");
			return;
		}

	}
//web_show_xml_cmd_response(conn, "start_playlist", "1", "ok");
//return;

	try
	{
		std::string sCodec = std::string(CODEC_H264);
		std::string sPlaylist_url = std::string("file:///") + playlistpath;
		
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);
		if (nViewer_id >= m_nNumViewers){
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_playlist per 'viewer_id' inesistente: %d", nViewer_id);
			web_show_xml_cmd_response(conn, "start_playlist", "0", "Viewer_id inesistente");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}

		if (!(m_pViewerArray[nViewer_id]->StartPlaylistViewer(sPlaylist_url, sLabel, sC_tel, 
			sBorderColor, sBorderSize,
			nZoomRows, nZoomCols, nZoomRow, nZoomCol,
			sExtraInfo))){
			Log(ENG_LOG_WARNING, "errore nell'avvio del viewer %d", nViewer_id);
			web_show_xml_cmd_response(conn, "start_playlist", "0", "errore durante l'avvio del viewer");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);

		web_show_xml_cmd_response(conn, "start_playlist", "1", "");
		return;
	}catch(...)
	{
		Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_playlist_request");
		web_show_xml_cmd_response(conn, "start_playlist", "0", "Errore in <start_playlist>");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}

	web_show_xml_cmd_response(conn, "start_playlist", "0", "Playlist not started");
	return;
}





void CQuadManager::web_manage_start_rolling_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	std::string sValue = "";
	std::string sType = "xml";
	string sC_tel = "";
	string sViewer_id;
	int nViewer_id;
	string sLabel, sLabel2, sExtraInfo;
	string sBorderColor, sBorderSize;
	string sZoomRows, sZoomCols, sZoomRow, sZoomCol;
	int nZoomRows, nZoomCols, nZoomRow, nZoomCol;

	std::string method(request_info->request_method);
	std::string postdata="";

	char content_length[1025];
	memset(content_length, 0x00, sizeof(content_length));
	const char *content_length_header;

	if ((content_length_header = mg_get_header(conn, "Content-Length")) == NULL || sscanf(content_length_header, "%1024[^:]", content_length) == 0) {
		g_logger.Log(ENG_LOG_DEBUG, "web_manager_callback impossibile ricavare Content-Length dalla chiamata");
	}else{
//		g_logger.Log(ENG_LOG_DEBUG, "%s", content_length_header);
		g_logger.Log(ENG_LOG_DEBUG, "Content-Length = %s", content_length);
	}
	int buffer_length = 1000;
	if((content_length)&&(strlen(content_length) > 0)){
		try{
			buffer_length = atoi(content_length) + 1;
		}catch(...){}
	}


	if (method == "POST") {
		try{
			//reading the post data that comes in
			int bytes = 0;
			char buffer[513];
			std::ostringstream os;
			memset(buffer, 0x00, sizeof(buffer));
			while ((bytes = mg_read(conn, buffer, sizeof (buffer)-1)) > 0) {
//				g_logger.Log(ENG_LOG_DEBUG, "mg_read = %d bytes", bytes);
				g_logger.Log(ENG_LOG_DEBUG, "mg_read = %s", buffer);

				os << buffer;
//				postdata = postdata.append(buffer, bytes);
//				postdata = postdata + std::string(buffer, bytes);
//				if(postdata.length()>999){
//					postdata = std::string("");
//				}
				memset(buffer, 0x00, sizeof(buffer));
				if(bytes < 512)
					break;
			}
			postdata = os.str();
			g_logger.Log(ENG_LOG_DEBUG, "postdata = %d bytes", postdata.size());
/*
			if ( !postdata.empty()) {
				//trim trailing spaces
				postdata.erase(postdata.find_last_not_of("\n\r\t")+1);
			}
*/
		}catch(...)
		{
			postdata = std::string("");
		}
	}else{
		web_show_xml_cmd_response(conn, "start_rolling", "0", "Wrong http method: need POST");
		return;
	}

	try{
		sValue = web_get_param_post(request_info, postdata.c_str(), "type");
		if ( !sValue.empty() ){
			sType = sValue;
			g_logger.Log(ENG_LOG_DEBUG, "type = %s", sValue.c_str());
		}
		sViewer_id = web_get_param_post(request_info, postdata.c_str(), "viewer_id");
		if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_rolling senza il parametro 'viewer_id'");
			web_show_xml_cmd_response(conn, "start_rolling", "0", "Specificare viewer_id");
			return;
		}
		nViewer_id = atoi(sViewer_id.c_str());
		g_logger.Log(ENG_LOG_DEBUG, "viewer_id = %s", sViewer_id.c_str());
		
		sLabel = web_get_param_post(request_info, postdata.c_str(), "label");
		if (!sLabel.empty()){
			g_logger.Log(ENG_LOG_DEBUG, "label = %s", sLabel.c_str());
		}
		sLabel2 = web_get_param(request_info, "label2");
		if (!sLabel2.empty()){
			g_logger.Log(ENG_LOG_DEBUG, "label2 = %s", sLabel2.c_str());
		}
		sExtraInfo = web_get_param_post(request_info, postdata.c_str(), "extra_info", postdata.size());
		if (!sExtraInfo.empty()){
			g_logger.Log(ENG_LOG_DEBUG, "extra_info = %s", sExtraInfo.c_str());
		}
		
		sBorderColor = web_get_param_post(request_info, postdata.c_str(), "border_color");
		if (!sBorderColor.empty()){
			Log(ENG_LOG_DEBUG, "border_color = %s", sBorderColor.c_str());
		}
		
		sBorderSize = web_get_param_post(request_info, postdata.c_str(), "border_size");
		if (!sBorderSize.empty()){
			Log(ENG_LOG_DEBUG, "border_size = %s", sBorderSize.c_str());
		}

		nZoomRows=1;
		sZoomRows = web_get_param_post(request_info, postdata.c_str(), "rows");
		if (( !sZoomRows.empty()) && (CStringUtil::is_number(sZoomRows))) {
			try{nZoomRows = atoi(sZoomRows.c_str());}catch(...){nZoomRows=1;}
			if(nZoomRows < 1)
				nZoomRows=1;
		}
		nZoomCols=1;
		sZoomCols = web_get_param_post(request_info, postdata.c_str(), "cols");
		if (( !sZoomCols.empty()) && (CStringUtil::is_number(sZoomCols))) {
			try{nZoomCols = atoi(sZoomCols.c_str());}catch(...){nZoomCols=1;}
			if(nZoomCols < 1)
				nZoomCols=1;
		}
		nZoomRow=0;
		sZoomRow = web_get_param_post(request_info, postdata.c_str(), "row");
		if (( !sZoomRow.empty()) && (CStringUtil::is_number(sZoomRow))) {
			try{nZoomRow = atoi(sZoomRow.c_str());}catch(...){nZoomRows=0;}
			if(nZoomRow < 0)
				nZoomRow=0;
		}
		nZoomCol=0;
		sZoomCol = web_get_param_post(request_info, postdata.c_str(), "col");
		if (( !sZoomCol.empty()) && (CStringUtil::is_number(sZoomCol))) {
			try{nZoomCol = atoi(sZoomCol.c_str());}catch(...){nZoomCol=0;}
			if(nZoomCol < 0)
				nZoomCol=0;
		}

		if (nZoomRow > nZoomRows-1){
			nZoomRow = nZoomRows-1;
		}
		if (nZoomCol > nZoomCols-1){
			nZoomCol = nZoomCols-1;
		}
	}catch(...)
	{
		Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_rolling_request");
		web_show_xml_cmd_response(conn, "start_rolling", "0", "Errore in <start_rolling>");
		return;
	}
	g_logger.Log(ENG_LOG_DEBUG, "row = %d, col = %d, cols = %d, cols = %d", nZoomRow, nZoomCol, nZoomRows, nZoomCols);

	std::string inst = "";
	if(g_config.m_nInstance > 0)
		inst =  CStringUtil::to_string(g_config.m_nInstance) + string("_");
	std::string playlistpath = g_config.m_sHomeDir + string(STATUS_SUBDIR) + string("rolling_") + inst + sViewer_id + string(".xml");
	bool bUseSameDecoder=true;

	if(sType == "json"){ //json
		//il parse del json non e' ancora implementato
	}else{ //xml
		try{
			sValue = web_get_param_post(request_info, postdata.c_str(), "xml", postdata.size());
			if ( sValue.empty() ){
				g_logger.Log(ENG_LOG_NOTICE, "comandata una start_rolling senza xml");
				web_show_xml_cmd_response(conn, "start_rolling", "0", "None xml found");
				return;
			}
			g_logger.Log(ENG_LOG_DEBUG, "xml size = %d", sValue.size());
			char* xml;
/*
			std::string sXml = utf8_encode(sValue);
			xml = (char *)malloc(sXml.length()+2);
			memset(xml, 0x00, sXml.length()+2);
			memcpy(xml, sXml.c_str(), sXml.size());
*/
			xml = (char *)malloc(sValue.length()+2);
			memset(xml, 0x00, sValue.length()+2);
			memcpy(xml, sValue.c_str(), sValue.size());

//			sprintf(xml, "%s", sValue.c_str());
//			g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "%s", xml);  //non stampare l'xml: potrebbe essere troppo lungo e schiantare



			rapidxml::xml_document<> doc;
			rapidxml::xml_node<> * root_node=NULL;
/*
			// xml declaration
			xml_node<>* decl = doc.allocate_node(node_declaration);
			decl->append_attribute(doc.allocate_attribute("version", "1.0"));
			decl->append_attribute(doc.allocate_attribute("encoding", "utf-8"));
			doc.append_node(decl);
*/
			// Parse the xml into doc 
			g_logger.Log(ENG_LOG_DEBUG_PARANOIC, "parsing xml of size %d", strlen(xml));
//			doc.parse<0>(xml);
			doc.parse<0x20>(xml);//parse_declaration_node
 


			std::ofstream outfile(playlistpath.c_str());
//			rapidxml::print(outfile, doc, 0);
			outfile << doc;
			outfile.close();
			doc.clear();
			free(xml);

/*
			FILE* f1;
			f1=fopen(playlistpath.c_str(), "w");
			if(f1==NULL)
			{
				g_logger.Log(ENG_LOG_ERR, "start_rolling: Failed to save rolling into %s", playlistpath.c_str() );
				web_show_xml_cmd_response(conn, "start_rolling", "0", "Failed to save rolling");
				return;
			}
			fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n", f1);

			// Find our root node
			root_node = doc.first_node("TLCLIST");
			if(root_node)
			{
				// Iterate over the <TLC> nodes
				rapidxml::xml_node<> * tlc_node = root_node->first_node("TLC");
				for ( ; tlc_node; tlc_node = tlc_node->next_sibling())
				{
					rapidxml::xml_attribute<> * codec = tlc_node->first_attribute("codec");
					std::string t_codec = "";
					if(codec != NULL){
						t_codec = std::string(codec->value());
						if((t_codec == CODEC_MP1)||(t_codec == CODEC_MP4CS)||(t_codec == CODEC_JPG)){
							bUseSameDecoder=false;
						}
					}
				}



				g_logger.Log(ENG_LOG_DEBUG, "<TLCLIST ");
				fputs("<TLCLIST", f1);
				fprintf(f1, " samedecoder=\"%d\"", bUseSameDecoder);
				g_logger.Log(ENG_LOG_DEBUG, " samedecoder=\"%d\"", bUseSameDecoder);

				for (rapidxml::xml_attribute<> *attr = root_node->first_attribute();
					 attr; attr = attr->next_attribute())
				{
//					if(strstr(attr->name(), "rollname") != NULL)
						fprintf(f1, " %s=\"%s\"", attr->name(), url_encode(std::string(attr->value())).c_str());
//						fprintf(f1, " %s=\"%s\"", attr->name(), utf8_encode(std::string(attr->value())).c_str());
//					else
//						fprintf(f1, " %s=\"%s\"", attr->name(), attr->value());
					g_logger.Log(ENG_LOG_DEBUG, " %s=\"%s\"", attr->name(), attr->value());
//					g_logger.Log(ENG_LOG_DEBUG, " %s=\"%s\"", attr->name(), utf8_encode(std::string(attr->value())).c_str());
//					if(t_attr == "tlclist")
//						sC_tel = std::string(attr->value());
				}
				fputs(" >\n", f1);

				// Iterate over the <TLC> nodes
//				rapidxml::xml_node<> * tlc_node = root_node->first_node("TLC");
				tlc_node = root_node->first_node("TLC");
				for ( ; tlc_node; tlc_node = tlc_node->next_sibling())
				{
					rapidxml::xml_attribute<> * url = tlc_node->first_attribute("url");
					if(url == NULL){
						continue;
					}
					std::string t_url = std::string(url->value());

					rapidxml::xml_attribute<> * c_tel = tlc_node->first_attribute("c_tel");
					std::string t_c_tel = "";
					if(c_tel != NULL){
						t_c_tel = std::string(c_tel->value());
					}

					rapidxml::xml_attribute<> * codec = tlc_node->first_attribute("codec");
					std::string t_codec = "";
					if(codec != NULL){
						t_codec = std::string(codec->value());
						if((t_codec == CODEC_MP1)||(t_codec == CODEC_MP4CS)||(t_codec == CODEC_JPG)){
							bUseSameDecoder=false;
						}
					}else{
						t_codec = std::string(CODEC_H264);
					}
					
					rapidxml::xml_attribute<> * t_des = tlc_node->first_attribute("t_des");
					std::string t_t_des = "";
					if(t_des != NULL){
						t_t_des = std::string(t_des->value());
//						url_decode(t_t_des);
					}
					
					rapidxml::xml_attribute<> * duration = tlc_node->first_attribute("duration");
					std::string t_duration = std::string("60");
					if(duration != NULL){
						t_duration = std::string(duration->value());
					}
					
					rapidxml::xml_attribute<> * t_tunnel_url = tlc_node->first_attribute("tunnel_url");
					std::string t_t_tunnel_url = "";
					if(t_tunnel_url != NULL){
						t_t_tunnel_url = std::string(t_tunnel_url->value());
					}

					fprintf(f1, "<TLC url=\"%s\" codec=\"%s\" c_tel=\"%s\" duration=\"%s\" t_des=\"%s\" tunnel_url=\"%s\"></TLC>\n", utf8_encode(t_url).c_str(), t_codec.c_str(), t_c_tel.c_str(), t_duration.c_str(), url_encode(t_t_des).c_str(), utf8_encode(t_t_tunnel_url).c_str());
//					fprintf(f1, "<TLC url=\"%s\" codec=\"%s\" c_tel=\"%s\" duration=\"%s\" t_des=\"%s\" tunnel_url=\"%s\"></TLC>\n", utf8_encode(t_url).c_str(), t_codec.c_str(), t_c_tel.c_str(), t_duration.c_str(), utf8_encode(t_t_des).c_str(), utf8_encode(t_t_tunnel_url).c_str());
//					fprintf(f1, "<TLC url=\"%s\" codec=\"%s\" c_tel=\"%s\" duration=\"%s\" t_des=\"%s\" tunnel_url=\"%s\"></TLC>\n", utf8_encode(t_url).c_str(), t_codec.c_str(), t_c_tel.c_str(), t_duration.c_str(), t_t_des.c_str(), utf8_encode(t_t_tunnel_url).c_str());
					g_logger.Log(ENG_LOG_DEBUG, "<TLC c_tel='%s' url='%s' codec='%s' duration='%s' t_des='%s' tunnel_url='%s'/>", t_c_tel.c_str(), t_url.c_str(), t_codec.c_str(), t_duration.c_str(), t_t_des.c_str(), t_t_tunnel_url.c_str());
					g_logger.Log(ENG_LOG_DEBUG, "<url_encode t_des='%s'/>", url_encode(t_t_des).c_str());
//					url_decode(t_t_des);

//					if(!t_c_tel.empty()){
//						if(!sC_tel.empty())
//							sC_tel = sC_tel + std::string(",") + t_c_tel;
//						else
//							sC_tel = t_c_tel;
//					}

				}
			}else{
				fputs("<TLCLIST>\n", f1);
			}
			fputs("</TLCLIST>\n", f1);
			fclose(f1);		
			doc.clear();
			free(xml);
*/

		}catch(...){
			g_logger.Log(ENG_LOG_ERR, "start_rolling - error on parse xml");
			g_logger.Log(ENG_LOG_ERR, "%s", sValue.c_str());

			web_show_xml_cmd_response(conn, "start_rolling", "0", "error on parse xml");
			return;
		}

	}

	try
	{
		std::string sCodec = std::string(CODEC_H264);
		std::string sPlaylist_url = playlistpath;
		
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);
		if (nViewer_id >= m_nNumViewers){
			Log(ENG_LOG_WARNING, "Ricevuta una richiesta di start_rolling per 'viewer_id' inesistente: %d", nViewer_id);
			web_show_xml_cmd_response(conn, "start_rolling", "0", "Viewer_id inesistente");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
			
		if(!sLabel2.empty()) m_pViewerArray[nViewer_id]->SetLabel2(sLabel2);

		if (!(m_pViewerArray[nViewer_id]->StartRollingViewer(sPlaylist_url, sLabel, sC_tel, 
			sBorderColor, sBorderSize,
			nZoomRows, nZoomCols, nZoomRow, nZoomCol,
			sExtraInfo))){
			Log(ENG_LOG_WARNING, "errore nell'avvio del viewer %d", nViewer_id);
			web_show_xml_cmd_response(conn, "start_rolling", "0", "errore durante l'avvio del viewer");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);

		web_show_xml_cmd_response(conn, "start_rolling", "1", "");
		return;
	}catch(...)
	{
		Log(ENG_LOG_WARNING, "Eccezione in web_manage_start_rolling_request");
		web_show_xml_cmd_response(conn, "start_rolling", "0", "Errore in <start_rolling>");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}

	web_show_xml_cmd_response(conn, "start_rolling", "0", "Rolling not started");
	return;
}





std::string CQuadManager::FindHostname(void)
{
#ifdef WIN32
	// Get the local hostname
	char szHostName[255];
	if(gethostname(szHostName, 255) == 0){
		g_logger.Log(ENG_LOG_TRACE, "gethostname returns %s", szHostName);

/*
		struct addrinfo hints, *ai, *addrInfo;
		struct in_addr addr;
		int err;
		std::string ip = std::string( "" );
		memset(&hints, 0, sizeof(hints));
		hints.ai_socktype = SOCK_STREAM;
		hints.ai_family = AF_INET;
		if ((err = getaddrinfo(szHostName, NULL, &hints, &addrInfo)) != 0) {
			g_logger.Log(ENG_LOG_WARNING, "getaddrinfo failed [%d]", err);
			return std::string("");
		}
		ai = addrInfo;
		while(ai != NULL){      
			addr.S_un = ((struct sockaddr_in *)(ai->ai_addr))->sin_addr.S_un;
			if(std::string( inet_ntoa (addr) ) == std::string("127.0.0.1")){
				g_logger.Log(ENG_LOG_TRACE, "getaddrinfo found loopback %s", "127.0.0.1");
			}else{
				ip = std::string( inet_ntoa (addr) );
				g_logger.Log(ENG_LOG_TRACE, "getaddrinfo returns %s", ip.c_str());
			}
			ai = ai->ai_next;
		}
		freeaddrinfo(addrInfo);
*/
		return std::string(szHostName);
	}else{
		g_logger.Log(ENG_LOG_WARNING, "gethostname failed [%d]", WSAGetLastError());
	}
#endif 
	return std::string("");
}


std::string CQuadManager::FindWebAddress(void)
{
#ifdef WIN32
	// Get the local hostname
	char szHostName[255];
	if(gethostname(szHostName, 255) == 0){
		g_logger.Log(ENG_LOG_TRACE, "gethostname returns %s", szHostName);


		struct hostent *host_entry;
		host_entry=gethostbyname(szHostName);
		std::string ip = std::string( inet_ntoa (*(struct in_addr *)*host_entry->h_addr_list) );
		g_logger.Log(ENG_LOG_TRACE, "gethostbyname returns %s", ip.c_str());

		return ip;
	}else{
		g_logger.Log(ENG_LOG_WARNING, "gethostname failed [%d]", WSAGetLastError());
	}
#endif 
	return std::string("");
}

std::string CQuadManager::web_get_postdata(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	std::string method(request_info->request_method);
	std::string postdata="";
	char content_length[1025];
	memset(content_length, 0x00, sizeof(content_length));
	const char *content_length_header;

	if ((content_length_header = mg_get_header(conn, "Content-Length")) == NULL || sscanf(content_length_header, "%1024[^:]", content_length) == 0) {
//		g_logger.Log(ENG_LOG_DEBUG, "web_get_postdata impossibile ricavare Content-Length dalla chiamata");
	}else{
//		g_logger.Log(ENG_LOG_DEBUG, "Content-Length = %s", content_length);
	}

	int buffer_length = 15000;
	if((content_length)&&(strlen(content_length) > 0)){
		try{
			buffer_length = atoi(content_length) + 1;
		}catch(...){}
	}
	if (method == "POST") {
		try{
			//reading the post data that comes in
			int bytes = 0;
			char buffer[513];
			std::ostringstream os;
			memset(buffer, 0x00, sizeof(buffer));
			while ((bytes = mg_read(conn, buffer, sizeof (buffer)-1)) > 0) {
				os << buffer;
				memset(buffer, 0x00, sizeof(buffer));
				if(bytes < 512)
					break;
			}
			postdata = os.str();
			//trail header termination (\r\n\r\n)
			while (!postdata.empty() && ((postdata[postdata.size() - 1] == '\r')||(postdata[postdata.size() - 1] == '\n')))
				postdata.erase(postdata.size() - 1);
		}catch(...)
		{
			postdata = std::string("");
		}
	}
	return postdata;
}

std::string CQuadManager::web_get_param_post(const struct mg_request_info *request_info, const char *post_data, const char *paramName, const int paramLenght)
{
	if((paramName==NULL)||(strlen(paramName)<=0))
		return std::string("");
	char* sParamValue;
	sParamValue = (char *)malloc(paramLenght+1);
	memset(sParamValue, 0x00, paramLenght+1);
	//prima si cerca nella query_string
	std::ostringstream os;
	std::string ret = "";
	if(request_info->query_string)
	{
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), paramName, sParamValue, paramLenght) != -1){
//			ret = std::string(sParamValue);
			os << sParamValue;
		}
//		free(sParamValue);
	}
	//poi nei dati di POST, se ci sono
//	if(strlen(ret.c_str()) <= 0)
	if(strlen(sParamValue) <= 0)
	{
		if((post_data!=NULL)&&(strlen(post_data)>0))
		{
//			sParamValue = (char *)malloc(paramLenght+1);
			memset(sParamValue, 0x00, paramLenght+1);
			if(mg_get_var(post_data, strlen(post_data), paramName, sParamValue, paramLenght) != -1){
//				ret = std::string(sParamValue);
				os << sParamValue;
			}
		}
	}
	free(sParamValue);
	return os.str();
//	return ret;
}

std::string CQuadManager::web_get_param(const struct mg_request_info *request_info, const char *paramName, const int paramLenght, const char *post_data)
{
	if(post_data!=NULL)
		return web_get_param_post(request_info, post_data, paramName, paramLenght);

	if((paramName==NULL)||(strlen(paramName)<=0))
		return std::string("");
	char* sParamValue;
	std::string ret = "";
	//si cerca solo nella query_string
	if((request_info->query_string)&&(strlen(request_info->query_string)>0))
	{
//		int length = paramLenght;
		int length = strlen(request_info->query_string);
//		sParamValue = (char *)malloc(paramLenght+1);
		sParamValue = (char *)malloc(length+1);
		memset(sParamValue, 0x00, length+1);
		if(mg_get_var(request_info->query_string, length, paramName, sParamValue, length) != -1){
			ret = std::string(sParamValue);
		}
		free(sParamValue);
	}
	return ret;
}

void CQuadManager::PrintInfoModuleViewer(struct mg_connection *conn, int id, CViewerManager* pViewer, std::string spaces, std::string sUrlBase){
	mg_printf(conn, "<module ");
	mg_printf(conn, "type=\"decoder\" ");

	if((m_nCurrentMode == MODE_QUAD)||(m_nCurrentMode == MODE_VIDEOWALL))
	{
		if((pViewer->GetViewerType() == STREAM_MVIEWER2)||
		   (pViewer->GetViewerType() == STREAM_XVIEWER)||
		   (pViewer->GetViewerType() == STREAM_XVIEWER2)||
		   (pViewer->GetViewerType() == STREAM_FFVIEWER)||
		   (pViewer->GetViewerType() == IEBROWSER_VIEWER))
		{
			if(pViewer->GetViewerType() == STREAM_MVIEWER2)
				mg_printf(conn, "agent=\"mviewer2\" ");
			else if((pViewer->GetViewerType() == STREAM_XVIEWER)||(pViewer->GetViewerType() == STREAM_XVIEWER2))
				mg_printf(conn, "agent=\"xviewer\" ");
			else if(pViewer->GetViewerType() == STREAM_FFVIEWER)
				mg_printf(conn, "agent=\"ffviewer\" ");
			else if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
				mg_printf(conn, "agent=\"iebrowser\" ");
			mg_printf(conn, "version=\"%s\" ", pViewer->GetViewerVersion().c_str());
			mg_printf(conn, "protocol=\"%s\" ", PROTOCOL);
			mg_printf(conn, "id=\"%d\" ", id);
			mg_printf(conn, "uptime=\"%ld\" ", pViewer->GetUptime());
			mg_printf(conn, "viewer_port=\"%d\" ", pViewer->GetViewerPort());

//			if(m_nCurrentMode == MODE_QUAD)
			if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
				mg_printf(conn, "get_shot=\"%sget_shot.php?image=%d.jpg&amp;type=browser\" ", sUrlBase.c_str(), pViewer->GetViewerPort());
			else
				mg_printf(conn, "get_shot=\"%sget_shot.php?image=%d.jpg\" ", sUrlBase.c_str(), pViewer->GetViewerPort());
			mg_printf(conn, "status=\"%s\" ", pViewer->GetStatus().c_str());
			
			mg_printf(conn, "c_tel=\"%s\" ", pViewer->GetCTel().c_str());
			mg_printf(conn, "label=\"%s\" ", pViewer->PrintLabel().c_str());
			mg_printf(conn, "extra_info=\"%s\" ", pViewer->PrintExtraInfo().c_str());

			if(!pViewer->GetPlaylistUrl().empty())
				mg_printf(conn, "playlist=\"1\" ");
			if(!pViewer->GetRollingUrl().empty())
				mg_printf(conn, "rolling=\"1\" ");

			mg_printf(conn, "codec=\"%s\" ", pViewer->GetCodec().c_str());
			if(m_nCurrentMode == MODE_VIDEOWALL)
				mg_printf(conn, "videowall_id=\"%s\" ", pViewer->GetVideowallId().c_str());
		}
	}
	else if(m_nCurrentMode == MODE_BROWSER)
	{
		if(pViewer->GetViewerType() == BROWSER_VIEWER)
		{
			mg_printf(conn, "agent=\"iebrowser\" ");
			mg_printf(conn, "version=\"%s\" ", pViewer->GetViewerVersion().c_str());
			mg_printf(conn, "protocol=\"%s\" ", PROTOCOL);
			mg_printf(conn, "id=\"%d\" ", id);
//			mg_printf(conn, "get_shot=\"%s%s\" ", sUrlBase.c_str(), "browser_shot.php");
			mg_printf(conn, "get_shot=\"%sget_shot.php?image=%d.jpg&amp;type=browser\" ", sUrlBase.c_str(), pViewer->GetViewerPort());
//			mg_printf(conn, "pos_x=\"%d\" ", pViewer->GetActualPosX());
//			mg_printf(conn, "pos_y=\"%d\" ", pViewer->GetActualPosY());
			mg_printf(conn, "viewer_port=\"%d\" ", pViewer->GetViewerPort());

			mg_printf(conn, "status=\"%s\" ", pViewer->GetStatus().c_str());
		}
	}
	else if((m_nCurrentMode == MODE_ALARM)||(m_nCurrentMode == MODE_FREESTANDING))
	{
		if(pViewer->IsFree() == false)
		{
			if((pViewer->GetViewerType() == STREAM_MVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_FFVIEWER)||
			   (pViewer->GetViewerType() == IEBROWSER_VIEWER))
			{
				if(pViewer->GetViewerType() == STREAM_MVIEWER2)
					mg_printf(conn, "agent=\"mviewer2\" ");
				else if((pViewer->GetViewerType() == STREAM_XVIEWER)||(pViewer->GetViewerType() == STREAM_XVIEWER2))
					mg_printf(conn, "agent=\"xviewer\" ");
				else if(pViewer->GetViewerType() == STREAM_FFVIEWER)
					mg_printf(conn, "agent=\"ffviewer\" ");
				else if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					mg_printf(conn, "agent=\"iebrowser\" ");
				mg_printf(conn, "version=\"%s\" ", pViewer->GetViewerVersion().c_str());
				mg_printf(conn, "protocol=\"%s\" ", PROTOCOL);
				mg_printf(conn, "id=\"%d\" ", id);
				mg_printf(conn, "uptime=\"%ld\" ", pViewer->GetUptime());
				mg_printf(conn, "viewer_port=\"%d\" ", pViewer->GetViewerPort());
				if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					mg_printf(conn, "get_shot=\"%sget_shot.php?image=%d.jpg&amp;type=browser\" ", sUrlBase.c_str(), pViewer->GetViewerPort());
				else
					mg_printf(conn, "get_shot=\"%sget_shot.php?image=%d.jpg\" ", sUrlBase.c_str(), pViewer->GetViewerPort());
				mg_printf(conn, "status=\"%s\" ", pViewer->GetStatus().c_str());
				
				mg_printf(conn, "c_tel=\"%s\" ", pViewer->GetCTel().c_str());
				mg_printf(conn, "label=\"%s\" ", pViewer->PrintLabel().c_str());
				mg_printf(conn, "extra_info=\"%s\" ", pViewer->PrintExtraInfo().c_str());

				if(!pViewer->GetPlaylistUrl().empty())
					mg_printf(conn, "playlist=\"1\" ");
				if(!pViewer->GetRollingUrl().empty())
					mg_printf(conn, "rolling=\"1\" ");

				mg_printf(conn, "codec=\"%s\" ", pViewer->GetCodec().c_str());
				if(m_nCurrentMode == MODE_ALARM)
					mg_printf(conn, "event_id=\"%s\" ", pViewer->GetVideowallId().c_str());
				else if(m_nCurrentMode == MODE_FREESTANDING)
					mg_printf(conn, "videowall_id=\"%s\" ", pViewer->GetVideowallId().c_str());
			}
		}
	}

	mg_printf(conn, "col=\"%d\" ", pViewer->GetActualPosX());
	mg_printf(conn, "row=\"%d\" ", pViewer->GetActualPosY());

	int zoom_factor = pViewer->GetZoomFactor();
	mg_printf(conn, "colspan=\"%d\" ", zoom_factor);
	mg_printf(conn, "rowspan=\"%d\" ", zoom_factor);


	mg_printf(conn, "/>\r\n");
}

void CQuadManager::PrintUnitinfoModuleViewer(struct mg_connection *conn, int id, CViewerManager* pViewer, std::string spaces, std::string sUrlBase, bool extrainfo){
	switch(m_nCurrentMode)
	{
		case MODE_QUAD:
		case MODE_VIDEOWALL:
		{
			mg_printf(conn, "<module>\r\n");
			mg_printf(conn, "<type>decoder</type>\r\n");
			if((pViewer->GetViewerType() == STREAM_MVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_FFVIEWER)||
			   (pViewer->GetViewerType() == IEBROWSER_VIEWER))
			{
				if(pViewer->GetViewerType() == STREAM_MVIEWER2)
					mg_printf(conn, "<agent>mviewer2</agent>\r\n");
				else if((pViewer->GetViewerType() == STREAM_XVIEWER)||(pViewer->GetViewerType() == STREAM_XVIEWER2))
					mg_printf(conn, "<agent>xviewer</agent>\r\n");
				else if(pViewer->GetViewerType() == STREAM_FFVIEWER)
					mg_printf(conn, "<agent>ffviewer</agent>\r\n");
				else if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					mg_printf(conn, "<agent>iebrowser</agent>\r\n");
				mg_printf(conn, "<version>%s</version>\r\n", pViewer->GetViewerVersion().c_str());
				mg_printf(conn, "<protocol>%s</protocol>\r\n", PROTOCOL);
				mg_printf(conn, "<id>%d</id>\r\n", id);
				mg_printf(conn, "<validation_time>%s</validation_time>\r\n", pViewer->GetValidationTime().c_str());
				mg_printf(conn, "<uptime>%ld</uptime>\r\n", pViewer->GetUptime());
				mg_printf(conn, "<viewer_address>%s</viewer_address>\r\n", pViewer->GetViewerAddress().c_str());
				mg_printf(conn, "<viewer_port>%d</viewer_port>\r\n", pViewer->GetViewerPort());

				mg_printf(conn, "<top>%d</top>\r\n", pViewer->GetTop());
				mg_printf(conn, "<left>%d</left>\r\n", pViewer->GetLeft());
				mg_printf(conn, "<width>%d</width>\r\n", pViewer->GetWidth());
				mg_printf(conn, "<height>%d</height>\r\n", pViewer->GetHeight());

				mg_printf(conn, "<pos_x>%d</pos_x>\r\n", pViewer->GetActualPosX());
				mg_printf(conn, "<pos_y>%d</pos_y>\r\n", pViewer->GetActualPosY());
				mg_printf(conn, "<col>%d</col>\r\n", pViewer->GetActualPosX());
				mg_printf(conn, "<row>%d</row>\r\n", pViewer->GetActualPosY());

				int zoom_factor = pViewer->GetZoomFactor();
				mg_printf(conn, "<zoom_factor>%d</zoom_factor>\r\n", zoom_factor);
				mg_printf(conn, "<colspan>%d</colspan>\r\n", zoom_factor);
				mg_printf(conn, "<rowspan>%d</rowspan>\r\n", zoom_factor);
				if (zoom_factor > 1){
					mg_printf(conn, "<original_pos_x>%d</original_pos_x>\r\n", pViewer->GetOriginalPosX());
					mg_printf(conn, "<original_pos_y>%d</original_pos_y>\r\n", pViewer->GetOriginalPosY());
				}else{
					mg_printf(conn, "<original_pos_x></original_pos_x>\r\n");
					mg_printf(conn, "<original_pos_y></original_pos_y>\r\n");
				}

				if((pViewer->GetMagnifyRows()>1)||(pViewer->GetMagnifyCols()>1)){
					mg_printf(conn, "<magnify_cols>%d</magnify_cols>\r\n", pViewer->GetMagnifyCols());
					mg_printf(conn, "<magnify_rows>%d</magnify_rows>\r\n", pViewer->GetMagnifyRows());
					mg_printf(conn, "<magnify_col>%d</magnify_col>\r\n", pViewer->GetMagnifyCol());
					mg_printf(conn, "<magnify_row>%d</magnify_row>\r\n", pViewer->GetMagnifyRow());
				}

				if(pViewer->GetViewerType() == IEBROWSER_VIEWER){
					mg_printf(conn, "<get_shot>%sget_shot.php?image=%d.jpg&amp;type=browser</get_shot>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
					mg_printf(conn, "<get_thumb>%sget_shot.php?image=thumb_%d.jpg&amp;type=browser</get_thumb>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
				}else{
					mg_printf(conn, "<get_shot>%sget_shot.php?image=%d.jpg</get_shot>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
					mg_printf(conn, "<get_thumb>%sget_shot.php?image=thumb_%d.jpg</get_thumb>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
				}
				mg_printf(conn, "<status>%s</status>\r\n", pViewer->GetStatus().c_str());
				
				mg_printf(conn, "<c_tel>%s</c_tel>\r\n", pViewer->GetCTel().c_str());
				mg_printf(conn, "<label>%s</label>\r\n", pViewer->PrintLabel().c_str());
				mg_printf(conn, "<extra_info>%s</extra_info>\r\n", pViewer->PrintExtraInfo().c_str());

				if(!pViewer->GetPlaylistUrl().empty())
					mg_printf(conn, "<playlist>1</playlist>\r\n");
				if(!pViewer->GetRollingUrl().empty()){
					mg_printf(conn, "<rolling>1</rolling>\r\n");
					if(extrainfo)
						PrintViewerRollingInfo(conn, pViewer);
				}


				mg_printf(conn, "<codec>%s</codec>\r\n", pViewer->GetCodec().c_str());
				mg_printf(conn, "<rtsp_url>%s</rtsp_url>\r\n", pViewer->PrintRtspUrl().c_str());
				mg_printf(conn, "<videoaddr>%s</videoaddr>\r\n", pViewer->GetVideoAddr().c_str());

				std::string sVideoPort = CStringUtil::to_string(pViewer->GetVideoPort());
				if (sVideoPort == "-1") sVideoPort.clear();
				mg_printf(conn, "<videoport>%s</videoport>\r\n", sVideoPort.c_str());
				mg_printf(conn, "<jpg_url>%s</jpg_url>\r\n", pViewer->PrintJpgUrl().c_str());
				mg_printf(conn, "<media>%s</media>\r\n", pViewer->GetMediaType().c_str());
				mg_printf(conn, "<tunnel_url>%s</tunnel_url>\r\n", pViewer->PrintTunnelUrl().c_str());
				if(pViewer->GetCodec() == CODEC_WEB_URL)
					mg_printf(conn, "<web_url>%s</web_url>\r\n", pViewer->PrintBrowserUrl().c_str());
				if(pViewer->GetCodec() == CODEC_WEB_IMG)
					mg_printf(conn, "<web_img>%s</web_img>\r\n", pViewer->PrintBrowserUrl().c_str());
				if(m_nCurrentMode == MODE_VIDEOWALL)
					mg_printf(conn, "<videowall_id>%s</videowall_id>\r\n", pViewer->GetVideowallId().c_str());
			}
			mg_printf(conn, "</module>\r\n");
			break;
		}
		case MODE_BROWSER:
		{
			mg_printf(conn, "<module>\r\n");
			mg_printf(conn, "<type>decoder</type>\r\n");
			if(pViewer->GetViewerType() == BROWSER_VIEWER)
			{
				mg_printf(conn, "<agent>mbrowser</agent>\r\n");
				mg_printf(conn, "<version>%s</version>\r\n", pViewer->GetViewerVersion().c_str());
				mg_printf(conn, "<protocol>%s</protocol>\r\n", PROTOCOL);
				mg_printf(conn, "<id>%d</id>\r\n", id);
				mg_printf(conn, "<actual_url>%s</actual_url>\r\n", pViewer->PrintBrowserUrl().c_str());
				mg_printf(conn, "<actual_postdata>%s</actual_postdata>\r\n", pViewer->GetBrowserPostdata().c_str());
				mg_printf(conn, "<actual_refresh>%d</actual_refresh>\r\n", pViewer->GetBrowserRefreshrate());
				mg_printf(conn, "<get_shot>%sget_shot.php?image=%d.jpg&amp;type=browser</get_shot>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
				mg_printf(conn, "<get_thumb>%sget_shot.php?image=thumb_%d.jpg&amp;type=browser</get_thumb>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());

				mg_printf(conn, "<browser_shot>%s%s</browser_shot>\r\n", sUrlBase.c_str(), "browser_shot.php");

				mg_printf(conn, "<status>%s</status>\r\n", pViewer->GetStatus().c_str());
			}
			mg_printf(conn, "</module>\r\n");
			break;
		}
		case MODE_ALARM:
		{
			if(pViewer->IsFree())
				break;
			mg_printf(conn, "<module>\r\n");
			mg_printf(conn, "<type>decoder</type>\r\n");
			if((pViewer->GetViewerType() == STREAM_MVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_FFVIEWER)||
			   (pViewer->GetViewerType() == IEBROWSER_VIEWER))
			{
				if(pViewer->GetViewerType() == STREAM_MVIEWER2)
					mg_printf(conn, "<agent>mviewer2</agent>\r\n");
				else if((pViewer->GetViewerType() == STREAM_XVIEWER)||(pViewer->GetViewerType() == STREAM_XVIEWER2))
					mg_printf(conn, "<agent>xviewer</agent>\r\n");
				else if(pViewer->GetViewerType() == STREAM_FFVIEWER)
					mg_printf(conn, "<agent>ffviewer</agent>\r\n");
				else if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					mg_printf(conn, "<agent>iebrowser</agent>\r\n");
				mg_printf(conn, "<version>%s</version>\r\n", pViewer->GetViewerVersion().c_str());
				mg_printf(conn, "<protocol>%s</protocol>\r\n", PROTOCOL);
				mg_printf(conn, "<id>%d</id>\r\n", id);
				mg_printf(conn, "<validation_time>%s</validation_time>\r\n", pViewer->GetValidationTime().c_str());
				mg_printf(conn, "<uptime>%ld</uptime>\r\n", pViewer->GetUptime());
				mg_printf(conn, "<viewer_address>%s</viewer_address>\r\n", pViewer->GetViewerAddress().c_str());
				mg_printf(conn, "<viewer_port>%d</viewer_port>\r\n", pViewer->GetViewerPort());

				mg_printf(conn, "<rel_x>%.2f</rel_x>\r\n", pViewer->GetFreestandingX());
				mg_printf(conn, "<rel_y>%.2f</rel_y>\r\n", pViewer->GetFreestandingY());
				mg_printf(conn, "<rel_w>%.2f</rel_w>\r\n", pViewer->GetFreestandingW());
				mg_printf(conn, "<rel_h>%.2f</rel_h>\r\n", pViewer->GetFreestandingH());

				mg_printf(conn, "<col>%d</col>\r\n", pViewer->GetActualPosX());
				mg_printf(conn, "<row>%d</row>\r\n", pViewer->GetActualPosY());

				int zoom_factor = pViewer->GetZoomFactor();
				mg_printf(conn, "<colspan>%d</colspan>\r\n", zoom_factor);
				mg_printf(conn, "<rowspan>%d</rowspan>\r\n", zoom_factor);

				if(pViewer->GetViewerType() == IEBROWSER_VIEWER){
					mg_printf(conn, "<get_shot>%sget_shot.php?image=%d.jpg&amp;type=browser</get_shot>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
					mg_printf(conn, "<get_thumb>%sget_shot.php?image=thumb_%d.jpg&amp;type=browser</get_thumb>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
				}else{
					mg_printf(conn, "<get_shot>%sget_shot.php?image=%d.jpg</get_shot>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
					mg_printf(conn, "<get_thumb>%sget_shot.php?image=thumb_%d.jpg</get_thumb>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
				}

				mg_printf(conn, "<status>%s</status>\r\n", pViewer->GetStatus().c_str());
				
				mg_printf(conn, "<c_tel>%s</c_tel>\r\n", pViewer->GetCTel().c_str());
				mg_printf(conn, "<label>%s</label>\r\n", pViewer->PrintLabel().c_str());
				mg_printf(conn, "<extra_info>%s</extra_info>\r\n", pViewer->PrintExtraInfo().c_str());

				mg_printf(conn, "<codec>%s</codec>\r\n", pViewer->GetCodec().c_str());
				mg_printf(conn, "<rtsp_url>%s</rtsp_url>\r\n", pViewer->PrintRtspUrl().c_str());
				mg_printf(conn, "<videoaddr>%s</videoaddr>\r\n", pViewer->GetVideoAddr().c_str());
				if(!pViewer->GetPlaylistUrl().empty())
					mg_printf(conn, "<playlist>1</playlist>\r\n");
				if(!pViewer->GetRollingUrl().empty()){
					mg_printf(conn, "<rolling>1</rolling>\r\n");
					if(extrainfo)
						PrintViewerRollingInfo(conn, pViewer);
				}

				std::string sVideoPort = CStringUtil::to_string(pViewer->GetVideoPort());
				if (sVideoPort == "-1") sVideoPort.clear();
				mg_printf(conn, "<videoport>%s</videoport>\r\n", sVideoPort.c_str());
				mg_printf(conn, "<jpg_url>%s</jpg_url>\r\n", pViewer->PrintJpgUrl().c_str());
				mg_printf(conn, "<media>%s</media>\r\n", pViewer->GetMediaType().c_str());
				mg_printf(conn, "<tunnel_url>%s</tunnel_url>\r\n", pViewer->PrintTunnelUrl().c_str());
				if(pViewer->GetCodec() == CODEC_WEB_URL)
					mg_printf(conn, "<web_url>%s</web_url>\r\n", pViewer->PrintBrowserUrl().c_str());
				if(pViewer->GetCodec() == CODEC_WEB_IMG)
					mg_printf(conn, "<web_img>%s</web_img>\r\n", pViewer->PrintBrowserUrl().c_str());
				if(m_nCurrentMode == MODE_ALARM)
					mg_printf(conn, "<event_id>%s</event_id>\r\n", pViewer->GetVideowallId().c_str());
				else if(m_nCurrentMode == MODE_FREESTANDING)
					mg_printf(conn, "<videowall_id>%s</videowall_id>\r\n", pViewer->GetVideowallId().c_str());
			}
			mg_printf(conn, "</module>\r\n");
			break;
		}
		case MODE_FREESTANDING:
		{
			if(pViewer->IsFree())
				break;
			mg_printf(conn, "<module>\r\n");
			mg_printf(conn, "<type>decoder</type>\r\n");
			if((pViewer->GetViewerType() == STREAM_MVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_FFVIEWER)||
			   (pViewer->GetViewerType() == IEBROWSER_VIEWER))
			{
				if(pViewer->GetViewerType() == STREAM_MVIEWER2)
					mg_printf(conn, "<agent>mviewer2</agent>\r\n");
				else if((pViewer->GetViewerType() == STREAM_XVIEWER)||(pViewer->GetViewerType() == STREAM_XVIEWER2))
					mg_printf(conn, "<agent>xviewer</agent>\r\n");
				else if(pViewer->GetViewerType() == STREAM_FFVIEWER)
					mg_printf(conn, "<agent>ffviewer</agent>\r\n");
				else if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					mg_printf(conn, "<agent>iebrowser</agent>\r\n");
				mg_printf(conn, "<version>%s</version>\r\n", pViewer->GetViewerVersion().c_str());
				mg_printf(conn, "<protocol>%s</protocol>\r\n", PROTOCOL);
				mg_printf(conn, "<id>%d</id>\r\n", id);
				mg_printf(conn, "<validation_time>%s</validation_time>\r\n", pViewer->GetValidationTime().c_str());
				mg_printf(conn, "<uptime>%ld</uptime>\r\n", pViewer->GetUptime());
				mg_printf(conn, "<viewer_address>%s</viewer_address>\r\n", pViewer->GetViewerAddress().c_str());
				mg_printf(conn, "<viewer_port>%d</viewer_port>\r\n", pViewer->GetViewerPort());

				mg_printf(conn, "<rel_x>%.2f</rel_x>\r\n", pViewer->GetFreestandingX());
				mg_printf(conn, "<rel_y>%.2f</rel_y>\r\n", pViewer->GetFreestandingY());
				mg_printf(conn, "<rel_w>%.2f</rel_w>\r\n", pViewer->GetFreestandingW());
				mg_printf(conn, "<rel_h>%.2f</rel_h>\r\n", pViewer->GetFreestandingH());


				if(pViewer->GetViewerType() == IEBROWSER_VIEWER){
					mg_printf(conn, "<get_shot>%sget_shot.php?image=%d.jpg&amp;type=browser</get_shot>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
					mg_printf(conn, "<get_thumb>%sget_shot.php?image=thumb_%d.jpg&amp;type=browser</get_thumb>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
				}else{
					mg_printf(conn, "<get_shot>%sget_shot.php?image=%d.jpg</get_shot>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
					mg_printf(conn, "<get_thumb>%sget_shot.php?image=thumb_%d.jpg</get_thumb>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
				}

				mg_printf(conn, "<status>%s</status>\r\n", pViewer->GetStatus().c_str());
				
				mg_printf(conn, "<c_tel>%s</c_tel>\r\n", pViewer->GetCTel().c_str());
				mg_printf(conn, "<label>%s</label>\r\n", pViewer->PrintLabel().c_str());
				mg_printf(conn, "<extra_info>%s</extra_info>\r\n", pViewer->PrintExtraInfo().c_str());

				mg_printf(conn, "<codec>%s</codec>\r\n", pViewer->GetCodec().c_str());
				mg_printf(conn, "<rtsp_url>%s</rtsp_url>\r\n", pViewer->PrintRtspUrl().c_str());
				mg_printf(conn, "<videoaddr>%s</videoaddr>\r\n", pViewer->GetVideoAddr().c_str());
				if(!pViewer->GetPlaylistUrl().empty())
					mg_printf(conn, "<playlist>1</playlist>\r\n");
				if(!pViewer->GetRollingUrl().empty()){
					mg_printf(conn, "<rolling>1</rolling>\r\n");
					if(extrainfo)
						PrintViewerRollingInfo(conn, pViewer);
				}

				std::string sVideoPort = CStringUtil::to_string(pViewer->GetVideoPort());
				if (sVideoPort == "-1") sVideoPort.clear();
				mg_printf(conn, "<videoport>%s</videoport>\r\n", sVideoPort.c_str());
				mg_printf(conn, "<jpg_url>%s</jpg_url>\r\n", pViewer->PrintJpgUrl().c_str());
				mg_printf(conn, "<media>%s</media>\r\n", pViewer->GetMediaType().c_str());
				mg_printf(conn, "<tunnel_url>%s</tunnel_url>\r\n", pViewer->PrintTunnelUrl().c_str());
				if(pViewer->GetCodec() == CODEC_WEB_URL)
					mg_printf(conn, "<web_url>%s</web_url>\r\n", pViewer->PrintBrowserUrl().c_str());
				if(pViewer->GetCodec() == CODEC_WEB_IMG)
					mg_printf(conn, "<web_img>%s</web_img>\r\n", pViewer->PrintBrowserUrl().c_str());
				if(m_nCurrentMode == MODE_ALARM)
					mg_printf(conn, "<event_id>%s</event_id>\r\n", pViewer->GetVideowallId().c_str());
				else if(m_nCurrentMode == MODE_FREESTANDING)
					mg_printf(conn, "<videowall_id>%s</videowall_id>\r\n", pViewer->GetVideowallId().c_str());
			}
			mg_printf(conn, "</module>\r\n");
			break;
		}
		case MODE_DESKTOP:
		{
			mg_printf(conn, "<module>\r\n");
			mg_printf(conn, "<type>decoder</type>\r\n");
			mg_printf(conn, "<agent>desktop</agent>\r\n");
			mg_printf(conn, "<version>%s</version>\r\n", pViewer->GetViewerVersion().c_str());
			mg_printf(conn, "<protocol>%s</protocol>\r\n", PROTOCOL);
			mg_printf(conn, "<id>%d</id>\r\n", id);
			mg_printf(conn, "<get_shot>%sget_shot.php?image=%d.jpg&amp;type=desktop</get_shot>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
			mg_printf(conn, "<get_thumb>%sget_shot.php?image=thumb_%d.jpg&amp;type=desktop</get_thumb>\r\n", sUrlBase.c_str(), pViewer->GetViewerPort());
			mg_printf(conn, "<status>%s</status>\r\n", pViewer->GetStatus().c_str());
			mg_printf(conn, "</module>\r\n");
			break;
		}
	}
}



void CQuadManager::PrintBrowserRedirectPage(struct mg_connection *conn, CViewerManager* pViewer, std::string sUrlBase){
    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
	mg_printf(conn, "Connection: close\r\n");
    mg_printf(conn, "Content-Type: text/html\r\n");
	mg_printf(conn, "Cache: no-cache\r\n\r\n");

	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n<title>\nRedirect to page</title>\n");
	mg_printf(conn, "<STYLE>\n");
	mg_printf(conn, ".thebody {\n");
	mg_printf(conn, "font-family: Verdana, Arial, Helvetica, sans-serif, Trebuchet MS; font-size: 100%%; color: #005890;\n");
	mg_printf(conn, "		margin:0px 0px 0px 0px;\n");
	mg_printf(conn, "		padding:0px 0px 0px 0px;\n");
	mg_printf(conn, "		background-color:#808080;\n");
	mg_printf(conn, "		opacity:70%%;\n");
	mg_printf(conn, "		vertical-align: middle; \n");
	mg_printf(conn, "		zoom:100%%;\n");
	mg_printf(conn, "		TEXT-DECORATION: none;\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</STYLE>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='../favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='../favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<script type='text/javascript'>\n");
	mg_printf(conn, "function redirecttopage() {\n");
	mg_printf(conn, "  document.getElementById('theform').submit();\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<body class='thebody' onload='redirecttopage();' >\n");
	mg_printf(conn, "	<table border='0' width='100%%'>\n");
	mg_printf(conn, "		<tr style='height:50%%'><td align='center'>&nbsp;</td></tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center'>\n");
	mg_printf(conn, "				<img src='%s%sprogress.gif' valign='middle' widthzz='100%%' heightzz='100%%' >\r\n", sUrlBase.c_str(), IMG_SUBDIR);
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center'>\n");
	mg_printf(conn, "				<H1>Attendere..</H1>\r\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr style='height:50%%'><td align='center'>&nbsp;</td></tr>\n");
	mg_printf(conn, "	</table>\n");


//	std::string url = pViewer->PrintBrowserUrl();
	std::string url = pViewer->GetBrowserUrl();
	if ((strncmp(url.c_str(), "http://", 7))&&(strncmp(url.c_str(), "https://", 8))&&(strncmp(url.c_str(), "ftp://", 6))&&(strncmp(url.c_str(), "file://", 7))&&(strncmp(url.c_str(), "c:/", 3))&&(strncmp(url.c_str(), "d:/", 3))) {
		Log(ENG_LOG_DEBUG, "aggiungo http:// all'url %s", url.c_str());
		url = string("http://") + pViewer->GetBrowserUrl();
	}
	std::istringstream iss(url);
	// store query key/value pairs in a map
	std::map<std::string, std::string> params;
	if(std::getline(iss, url, '?')) // remove the URL part
	{
		std::string keyval, key, val;
		while(std::getline(iss, keyval, '&')) // split each term
		{
			std::istringstream iss(keyval);
			if(std::getline(std::getline(iss, key, '='), val))
				params[key] = val;
		}
	}
	std::string method = "GET";
/*
	size_t pos = url.find_first_of("?");
	if(pos != std::string::npos){
		method = "POST";
	}
*/
	if(pViewer->GetBrowserPostdata()=="present")
		method = "POST";
	Log(ENG_LOG_DEBUG, "redirigo la pagina in %s a: %s", method.c_str(), url.c_str());
	mg_printf(conn, "	<div style='display:none;background-color:#808080;border:none;' >\r\n");
	mg_printf(conn, "		<form id=\"theform\" method=\"%s\" action=\"%s\">\n", method.c_str(), url.c_str());

	std::map<std::string, std::string>::iterator it;
	for(it = params.begin(); it != params.end(); ++it)
	{
		Log(ENG_LOG_DEBUG_PARANOIC, "aggiungo il parametro: %s=%s", it->first.c_str(), it->second.c_str());
		mg_printf(conn, "			<input type=\"hidden\" name=\"%s\" value=\"%s\"/>\n", it->first.c_str(), it->second.c_str());
	}

	if(pViewer->GetBrowserPostdata()=="present"){
		std::istringstream iss(pViewer->GetBrowserPostdataRaw());
		std::string keyval, key, val;
		while(std::getline(iss, keyval, '&')) // split each term
		{
			std::istringstream iss(keyval);
			if(std::getline(std::getline(iss, key, '='), val))
				Log(ENG_LOG_DEBUG_PARANOIC, "aggiungo il parametro: %s=%s", key.c_str(), val.c_str());
				mg_printf(conn, "			<input type=\"hidden\" name=\"%s\" value=\"%s\"/>\n", key.c_str(), val.c_str());
		}
	}
	mg_printf(conn, "			<input type=\"submit\" id=\"submitButton\" />\n");
	mg_printf(conn, "		</form>\n");
	mg_printf(conn, "	</div>\r\n");



	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

}

void CQuadManager::PrintBrowserZoomRedirectPage(struct mg_connection *conn, CViewerManager* pViewer, std::string sUrlBase){
	if(!pViewer)
		return;
	int cols = pViewer->GetMagnifyCols();
	int col = pViewer->GetMagnifyCol();
	int rows = pViewer->GetMagnifyRows();
	int row = pViewer->GetMagnifyRow();
	int width = 100 * cols;
	int height = 100 * rows;
	int x = -100 * col;
	int y = -100 * row; 
    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
	mg_printf(conn, "Connection: close\r\n");
    mg_printf(conn, "Content-Type: text/html\r\n");
	mg_printf(conn, "Cache: no-cache\r\n\r\n");

	mg_printf(conn, "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.01 Transitional//EN\"> \n");
	mg_printf(conn, "<html> \n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "  <style type='text/css' media='screen'>\n");
	mg_printf(conn, "    body { background:#808080; margin:0; padding:0; overflow:hidden  }\n");
	mg_printf(conn, "    iframe {\n");
	mg_printf(conn, "      display:block; border:none; \n");
	mg_printf(conn, "      top:0%%; left:0%%; width:100%%; height:100%%; \n");
	mg_printf(conn, "    }\n");
	mg_printf(conn, "  </style>  \n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body>	\n");
	mg_printf(conn, "	<div style='position:absolute;left:%d%%;top:%d%%;width:%d%%;height:%d%%;overflow-y:hidden;overflow-x:hidden;display:block;background-color:transparent;border:none;' >\n", x, y, width, height);
	mg_printf(conn, "		<iframe  width='100%%' height='100%%' SCROLLING='no' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='%sbrowser/index' style='background-color:#808080;' ></iframe>\n", sUrlBase.c_str());
	mg_printf(conn, "	</div>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

}

/*
 * Parses the session cookie and returns a pointer to the session struct
 * or NULL if not found.
 */

struct session* CQuadManager::web_get_session(struct mg_connection *conn, const struct mg_request_info *request_info) 
{
	g_logger.Log(ENG_LOG_VERBOSE, "web_get_session");
	char sexid[1000];
	std::string sid;
	bool hasCookie = false;
	int ret = mg_get_cookie(conn, SESSION_COOKIE_NAME, sexid, sizeof(sexid));

	if(ret <= 0){
		g_logger.Log(ENG_LOG_TRACE, "%s not found into cookies (ret=%d)", SESSION_COOKIE_NAME, ret);



		//si cerca il cookie nella query_string
		if(request_info->query_string)
		{
			memset(sexid, 0x00, sizeof(sexid));
			if(mg_get_var(request_info->query_string, strlen(request_info->query_string), SESSION_COOKIE_NAME, sexid, sizeof(sexid)) <= 0){
				return web_create_session(ip_to_string(request_info->remote_ip));
			}
			g_logger.Log(ENG_LOG_TRACE, "cookie [%s=%s] found into request", SESSION_COOKIE_NAME, sexid);
		}else{
			g_logger.Log(ENG_LOG_TRACE, "cookie not found into request");
			return web_create_session(ip_to_string(request_info->remote_ip));
		}
	}else
		hasCookie = true;
	g_logger.Log(ENG_LOG_TRACE, "%s=%s found into cookies ", SESSION_COOKIE_NAME, sexid);
	sid = std::string(sexid);

  
	for (int i = 0; i < NUM_SESSIONS; i++) {
		if (g_config.m_sessions[i].id == sid) {
			g_config.m_sessions[i].last_used = time(NULL);
			g_config.m_sessions[i].hasCookie = hasCookie;
			g_logger.Log(ENG_LOG_TRACE, "session found!!! with sid = %s", sid.c_str());

			if((g_config.m_sessions[i].isAuthenticated == false)&&(request_info->query_string)){
				//se non e' autenticato, si prova a vedere se c'e' la chiave giusta
				char key[1000];
				memset(key, 0x00, sizeof(key));
				if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "userkey", key, sizeof(key)) > 0){
					if( std::string(key) == (std::string("00") + g_config.m_sessions[i].b_key) ){
						g_logger.Log(ENG_LOG_INFO, "session is now authenticated as administrator");
						g_config.m_sessions[i].isAuthenticated = true;
					}else if( std::string(key) == (std::string("01") + g_config.m_sessions[i].b_key) ){
						g_logger.Log(ENG_LOG_INFO, "session is now authenticated as poweruser");
						g_config.m_sessions[i].isAuthenticated = true;
					}else if( std::string(key) == (std::string("10") + g_config.m_sessions[i].b_key) ){
						g_logger.Log(ENG_LOG_INFO, "session is now authenticated as operator");
						g_config.m_sessions[i].isAuthenticated = true;
					}else if( std::string(key) == (std::string("11") + g_config.m_sessions[i].b_key) ){
						g_logger.Log(ENG_LOG_INFO, "session is now authenticated as user");
						g_config.m_sessions[i].isAuthenticated = true;
					} 
				}
			}
			return &g_config.m_sessions[i];
		}
	}
	g_logger.Log(ENG_LOG_TRACE, "none session found with sid = %s", sid.c_str());

	return web_create_session(ip_to_string(request_info->remote_ip), sid.c_str(), hasCookie);
}

/*
 * Destroys the session state.
 */
void CQuadManager::web_destroy_session(struct session *s) 
{
	g_logger.Log(ENG_LOG_VERBOSE, "web_destroy_session");
	if(s){
		s->id = "";
		s->address = "";
		s->user = "";
		s->isAuthenticated = false;
//		memset(s, 0, sizeof(*s));
	}
}


/*
 * Creates a new session for the user.
 */
struct session* CQuadManager::web_create_session(std::string address, const char *id, bool hasCookie) 
{
	g_logger.Log(ENG_LOG_VERBOSE, "web_create_session");
	/* Find first available slot or use the oldest one. */
	struct session *s = NULL;
	struct session *oldest_s = g_config.m_sessions;
	int i = 0;

	for (i = 0; i < NUM_SESSIONS; i++) {
		if (g_config.m_sessions[i].id == "") {
			s = &g_config.m_sessions[i];
			break;
		}
		if (g_config.m_sessions[i].last_used < oldest_s->last_used) {
			oldest_s = &g_config.m_sessions[i];
		}
	}
	if (s == NULL) {
		web_destroy_session(oldest_s);
		g_logger.Log(ENG_LOG_DEBUG, "Removed %s / %s", oldest_s->id.c_str(), oldest_s->address.c_str());
		s = oldest_s;
	}
	/* Initialize new session. */
	s->created = s->last_used = time(NULL);
	s->address = address;
	s->isAuthenticated = false;
	s->hasCookie = hasCookie;
	s->user = "";



	memset(s->a_key, 0x00, sizeof(s->a_key));
	memset(s->b_key, 0x00, sizeof(s->b_key));
	memset(s->x_key, 0x00, sizeof(s->x_key));
	int x[9] = {1,2,3,4,5,6,7,8,9};
	srand(time(0));
	std::random_shuffle(&x[0], &x[9]);
	char key1[4];
	sprintf_s (key1, "%03d", rand() % 1000); //in the range 0 to 999
	char key2[4];
	sprintf_s (key2, "%03d", rand() % 1000); //in the range 0 to 999
	char key3[4];
	sprintf_s (key3, "%03d", rand() % 1000); //in the range 0 to 999
	char key4[4];
	sprintf_s (key4, "%03d", rand() % 1000); //in the range 0 to 999
	char key5[4];
	sprintf_s (key5, "%03d", rand() % 1000); //in the range 0 to 999
	char key6[4];
	sprintf_s (key6, "%03d", rand() % 1000); //in the range 0 to 999
	char key7[4];
	sprintf_s (key7, "%03d", rand() % 1000); //in the range 0 to 999
	char key8[4];
	sprintf_s (key8, "%03d", rand() % 1000); //in the range 0 to 999
	char key9[4];
	sprintf_s (key9, "%03d", rand() % 1000); //in the range 0 to 999

	std::string key = "";
	for (int i=0; i<9; i++){
		switch (x[i]){
			case 1: key = key + std::string(key1); break;
			case 2: key = key + std::string(key2); break;
			case 3: key = key + std::string(key3); break;
			case 4: key = key + std::string(key4); break;
			case 5: key = key + std::string(key5); break;
			case 6: key = key + std::string(key6); break;
			case 7: key = key + std::string(key7); break;
			case 8: key = key + std::string(key8); break;
			case 9: key = key + std::string(key9); break;
		}	
	}
	sprintf_s(s->x_key, "%d%d%d%d%d%d%d%d%d", x[0], x[1], x[2], x[3], x[4], x[5], x[6], x[7], x[8]);
	sprintf_s(s->a_key, "%s%s%s%s%s%s%s%s%s", key1, key2, key3, key4, key5, key6, key7, key8, key9);
	sprintf_s(s->b_key, "%s", key.c_str());

	if(id == NULL){
		/* Create an ID by putting various volatiles into a pot and stirring. */
		char buf[33];
		mg_md5(buf, s->b_key, NULL);
		s->id = std::string(buf);
	}else{
		s->id = std::string(id);
	}

//	g_logger.Log(ENG_LOG_DEBUG, "new session created [sid = %s][a_key = %s][b_key = %s][x_key = %s]", s->id.c_str(), s->a_key, s->b_key, s->x_key);
	g_logger.Log(ENG_LOG_DEBUG, "new session created [sid = %s]", s->id.c_str());
  return s;
}

void CQuadManager::web_redirect_to(struct mg_connection *conn, std::string location, const char* extraHeader) 
{
	g_logger.Log(ENG_LOG_DEBUG, "redirected to %s", location.c_str());
	mg_printf(conn, "HTTP/1.1 %d %s\r\n", 302, "Found");
//	mg_printf(conn, "HTTP/1.0 %d %s\r\n", 302, "Moved Temporarily");
	char body[300];
	sprintf(body, "<p>Moved <a href='%s'>here</a>.\r\n", location.c_str());

//	mg_printf(conn, "Location: %s\r\n", location.c_str());
	mg_printf(conn, "Location: %.*s\r\n", strlen(location.c_str()), location.c_str());
	mg_printf(conn, "Content-Type: text/html\r\n");
	mg_printf(conn, "Content-Length: %d\r\n", strlen(body));
	mg_printf(conn, "Cache-Control: no-cache\r\n");
	if((extraHeader)&&(strlen(extraHeader))){
		mg_printf(conn, "%s\r\n", extraHeader);
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "%s", body);


}
void CQuadManager::web_manage_internal_login(struct mg_connection *conn, const struct mg_request_info *info, struct session *s)
{
	string sUser = "";
	string sPwd = "";
	string sMsg = "";
	string sDestination = "";
	if(info->uri)
		sDestination = std::string(info->uri);
	g_logger.Log(ENG_LOG_DEBUG, "web_manage_internal_login - destination: %s", sDestination.c_str());

	std::string method(info->request_method);
	std::string postdata="";
	if (method == "POST") {
		try{
			//reading the post data that comes in
			int bytes = 0;
			char buffer[1000];
			while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
				postdata = postdata.append(buffer, bytes);
				if(postdata.length()>999){
					postdata = std::string("");
				}
			}
			if ( !postdata.empty()) {
				//trim trailing spaces
				postdata.erase(postdata.find_last_not_of("\n\r\t")+1);
			}

			sUser = web_get_param_post(info, postdata.c_str(), "user");
			sPwd = web_get_param_post(info, postdata.c_str(), "pwd");
			if(sDestination.empty())
				sDestination = web_get_param_post(info, postdata.c_str(), "next");
			if(sDestination.empty()){
				g_logger.Log(ENG_LOG_ERR, "login not authorized - missing destination");
				web_show_404(conn, info, NULL);
				return;
			}
			g_logger.Log(ENG_LOG_INFO, "authorizing %s - pwd: %s", sUser.c_str(), sPwd.c_str());
			if ( (sUser == "admin")&&(sPwd == "admin") ){
//				web_redirect_to(conn, sDestination, NULL);
				s->isAuthenticated = true;
				g_logger.Log(ENG_LOG_INFO, "login authorized - redirected to %s", sDestination.c_str());
				web_manage_authorized_requests(conn, info, s);
				return;
			}else if ( (sUser == "")||(sPwd == "") ){
				sMsg = "Immettere le credenziali";
			}else{
				sMsg = "Utente e/o password errati";
			}

		}catch(...)
		{
		}
	}

    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "%s", "\r\n");

	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<title>Autenticazione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<STYLE>\n");
	mg_printf(conn, ".thebody {\n");
	mg_printf(conn, "font-family: Verdana, Arial, Helvetica, sans-serif, Trebuchet MS; font-size: 100%%; color: #005890;\n");
	mg_printf(conn, "        scrollbar-arrow-color: #003366;\n");
	mg_printf(conn, "        scrollbar-3dlight-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-highlight-color: #D6E7FB;\n");
	mg_printf(conn, "        scrollbar-face-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-shadow-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-darkshadow-color: #696600;\n");
	mg_printf(conn, "        scrollbar-track-color:  #C3DAF9;\n");
	mg_printf(conn, "		margin:0px 0px 0px 0px;\n");
	mg_printf(conn, "		padding:0px 0px 0px 0px;\n");
	mg_printf(conn, "		background-color:#B8CEE6;\n");
	mg_printf(conn, "		opacity:70%%;\n");
	mg_printf(conn, "		vertical-align: middle; \n");
	mg_printf(conn, "		zoom:100%%;\n");
	mg_printf(conn, "		TEXT-DECORATION: none;\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</STYLE>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='0'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center'><h3>Per accedere ad una risorsa protetta &egrave; necessario fornire delle credenziali</h3></td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center'>\n");
	mg_printf(conn, "				<form action='%s' method='post' >\n", sDestination.c_str());
	mg_printf(conn, "					<table border='0' cellpadding='2' cellspacing='2'>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>Username:</td>\n");
	mg_printf(conn, "							<td><input type=\"text\" name=\"user\" value=\"%s\" /></td>\n", sUser.c_str());
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>Password:</td>\n");
	mg_printf(conn, "							<td><input type=\"password\" name=\"pwd\" value=\"%s\" /></td>\n", sPwd.c_str());
	mg_printf(conn, "							<td><input type='submit' value='Login'></td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");

	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center' style='color: #CC0000;'>%s</td>\n", sMsg.c_str());
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");
	return;
}


void CQuadManager::web_manage_external_login(struct mg_connection *conn, const struct mg_request_info *info, struct session *s)
{
	string sUser = "";
	string sPwd = "";
	string sMsg = "";
	string sDestination = "";
	if(info->uri)
		sDestination = std::string(info->uri);
	g_logger.Log(ENG_LOG_DEBUG, "web_manage_external_login - destination: %s", sDestination.c_str());

	std::string method(info->request_method);
	std::string postdata="";
	if (method == "POST") {
		try{
			//reading the post data that comes in
			int bytes = 0;
			char buffer[1000];
			while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
				postdata = postdata.append(buffer, bytes);
				if(postdata.length()>999){
					postdata = std::string("");
				}
			}
			if ( !postdata.empty()) {
				//trim trailing spaces
				postdata.erase(postdata.find_last_not_of("\n\r\t")+1);
			}

			sUser = web_get_param_post(info, postdata.c_str(), "user");
			sPwd = web_get_param_post(info, postdata.c_str(), "pwd");
			if(sDestination.empty())
				sDestination = web_get_param_post(info, postdata.c_str(), "next");
			if(sDestination.empty()){
				g_logger.Log(ENG_LOG_ERR, "login not authorized - missing destination");
				web_show_404(conn, info, NULL);
				return;
			}
			g_logger.Log(ENG_LOG_INFO, "authorizing %s - pwd: %s", sUser.c_str(), sPwd.c_str());

			std::string postdata = g_config.m_sCtrlAuthRemoteLogonParams;
			search_and_replace(postdata, string("$USER$"), sUser);
			search_and_replace(postdata, string("$PASSWORD$"), sPwd);

			std::string sXMLrisposta = OpenUrlPost(g_config.m_sCtrlAuthRemoteLogon, postdata, &g_logger, 300, 3000);
			if (!sXMLrisposta.empty()){
				std::string error = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("error"));
				std::string msg = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("msg"));
				std::string isAuthenticated = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("isAuthenticated"));
				std::string isAuthorized = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("isAuthorized"));
//				std::string role = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("role"));
				if((error=="0")&&(isAuthenticated=="1")&&(isAuthorized=="1")){
					s->isAuthenticated = true;
					g_logger.Log(ENG_LOG_INFO, "remote login authorized - redirected to %s", sDestination.c_str());
					web_manage_authorized_requests(conn, info, s);
					return;
				}
				if(msg.empty())
					sMsg = "Utente non abilitato";
				else
					sMsg = msg;
			}else{
				sMsg = "Impossibile effettuare l'autenticazione";
			}

		}catch(...)
		{
		}
	}

    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "%s", "\r\n");

	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<title>Autenticazione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<STYLE>\n");
	mg_printf(conn, ".thebody {\n");
	mg_printf(conn, "font-family: Verdana, Arial, Helvetica, sans-serif, Trebuchet MS; font-size: 100%%; color: #005890;\n");
	mg_printf(conn, "        scrollbar-arrow-color: #003366;\n");
	mg_printf(conn, "        scrollbar-3dlight-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-highlight-color: #D6E7FB;\n");
	mg_printf(conn, "        scrollbar-face-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-shadow-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-darkshadow-color: #696600;\n");
	mg_printf(conn, "        scrollbar-track-color:  #C3DAF9;\n");
	mg_printf(conn, "		margin:0px 0px 0px 0px;\n");
	mg_printf(conn, "		padding:0px 0px 0px 0px;\n");
	mg_printf(conn, "		background-color:#B8CEE6;\n");
	mg_printf(conn, "		opacity:70%%;\n");
	mg_printf(conn, "		vertical-align: middle; \n");
	mg_printf(conn, "		zoom:100%%;\n");
	mg_printf(conn, "		TEXT-DECORATION: none;\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</STYLE>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='0'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center'><h3>Per accedere ad una risorsa protetta &egrave; necessario fornire delle credenziali</h3></td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center'>\n");
	mg_printf(conn, "				<form action='%s' method='post' >\n", sDestination.c_str());
	mg_printf(conn, "					<table border='0' cellpadding='2' cellspacing='2'>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>Username:</td>\n");
	mg_printf(conn, "							<td><input type=\"text\" name=\"user\" value=\"%s\" /></td>\n", sUser.c_str());
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>Password:</td>\n");
	mg_printf(conn, "							<td><input type=\"password\" name=\"pwd\" value=\"%s\" /></td>\n", sPwd.c_str());
	mg_printf(conn, "							<td><input type='submit' value='Login'></td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");

	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center' style='color: #CC0000;'>%s</td>\n", sMsg.c_str());
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");
	return;
}

void CQuadManager::web_manage_login_request(struct mg_connection *conn, const struct mg_request_info *info, struct session *s)
{
	if((conn == NULL)||(info == NULL)||(s == NULL)){
		web_show_404(conn, info, NULL);
		return;
	}
	g_logger.Log(ENG_LOG_DEBUG, "web_manage_login_request - destination: %s", info->uri);

	string sUser = "";
	string sPwd = "";
	string sMsg = "";
	string sDestination = "";
	if(info->uri)
		sDestination = std::string(info->uri);

	std::string method(info->request_method);
	std::string postdata="";
	if (method == "POST") {
		try{
			//reading the post data that comes in
			int bytes = 0;
			char buffer[1000];
			while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
				postdata = postdata.append(buffer, bytes);
				if(postdata.length()>999){
					postdata = std::string("");
				}
			}
			if ( !postdata.empty()) {
				//trim trailing spaces
				postdata.erase(postdata.find_last_not_of("\n\r\t")+1);
			}

			sUser = web_get_param_post(info, postdata.c_str(), "user");
			sPwd = web_get_param_post(info, postdata.c_str(), "pwd");
			if(sDestination.empty())
				sDestination = web_get_param_post(info, postdata.c_str(), "next");
			if(sDestination.empty()){
				g_logger.Log(ENG_LOG_ERR, "login not authorized - missing destination");
				web_show_404(conn, info, NULL);
				return;
			}
			g_logger.Log(ENG_LOG_TRACE, "authorizing %s", sUser.c_str());


			s->user = sUser;

			if((g_config.m_iCtrlAuthType == CTRL_AUTH_TYPE_LOCAL)&&(!g_config.m_sCtrlAuthLocalUser.empty())){
/*
				char pwd[33];
				memset(pwd, 0x00, sizeof(pwd));
				if(!sPwd.empty())
					mg_md5(pwd, sPwd.c_str(), NULL);
*/

//				g_logger.Log(ENG_LOG_INFO, "sPwd [%s=%s]", sPwd.c_str(), g_config.m_sCtrlAuthLocalPwd.c_str());
				if ( (sUser == g_config.m_sCtrlAuthLocalUser)&&(sPwd == g_config.m_sCtrlAuthLocalPwd) ){
	//				web_redirect_to(conn, sDestination, NULL);
					s->isAuthenticated = true;
					g_logger.Log(ENG_LOG_DEBUG, "login authorized - redirected to %s", sDestination.c_str());
					web_manage_authorized_requests(conn, info, s);
					return;
				}else if ( (sUser.empty())||(sPwd.empty()) ){
					sMsg = "Immettere le credenziali";
				}else{
					sMsg = "Utente e/o password errati";
				}
			}else if((g_config.m_iCtrlAuthType == CTRL_AUTH_TYPE_REMOTE)&&(!g_config.m_sCtrlAuthRemoteLogon.empty())){
				std::string postdata1 = g_config.m_sCtrlAuthRemoteLogonParams;
				search_and_replace(postdata1, string("$USER$"), sUser);
				search_and_replace(postdata1, string("$PASSWORD$"), sPwd);

				std::string sXMLrisposta = OpenUrlPost(g_config.m_sCtrlAuthRemoteLogon, postdata1, &g_logger, 300, 3000);
				if (!sXMLrisposta.empty()){
					std::string error = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("error"));
					std::string msg = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("msg"));
					std::string isAuthenticated = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("isAuthenticated"));
					std::string isAuthorized = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("isAuthorized"));
	//				std::string role = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("role"));
					if((error=="0")&&(isAuthenticated=="1")&&(isAuthorized=="1")){
						s->isAuthenticated = true;
						g_logger.Log(ENG_LOG_DEBUG, "remote login authorized - redirected to %s", sDestination.c_str());
						web_manage_authorized_requests(conn, info, s);
						return;
					}
					if(msg.empty())
						sMsg = "Utente non abilitato";
					else
						sMsg = msg;
				}else{
					sMsg = "Impossibile effettuare l'autenticazione";
				}
			}else{
				sMsg = "Impossibile effettuare l'autenticazione: errata configurazione";
			}


		}catch(...)
		{
		}
	}

    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "%s", "\r\n");

	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>Autenticazione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<script type=\"text/javascript\">\n");
	mg_printf(conn, "function FocusOnInput(){\n");
	mg_printf(conn, "	document.getElementById(\"user\").focus();\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody' onload='FocusOnInput();'>\n");
	mg_printf(conn, "	<table border='0'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center'><h1>Autenticazione Display Node</h1></td>\n");
	mg_printf(conn, "			<td align='right'>ver. %s</td>\n", m_sAgentVersion.c_str());
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center'>\n");
	mg_printf(conn, "				<form action='%s' method='post' >\n", sDestination.c_str());
	mg_printf(conn, "					<table border='0' cellpadding='2' cellspacing='2'>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>Username:</td>\n");
	mg_printf(conn, "							<td><input type=\"text\" id=\"user\" name=\"user\" value=\"%s\" /></td>\n", sUser.c_str());
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>Password:</td>\n");
	mg_printf(conn, "							<td><input type=\"password\" name=\"pwd\" value=\"%s\" /></td>\n", sPwd.c_str());
	mg_printf(conn, "							<td><button type='submit' value='Login'>Login</button></td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");

	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center' style='color: #CC0000;'>%s</td>\n", sMsg.c_str());
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='center'><h3>Per accedere ad una risorsa protetta &egrave; necessario fornire delle credenziali</h3></td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");
	return;














	if(g_config.m_sCtrlAuthRemoteLogon.empty()){
		g_logger.Log(ENG_LOG_INFO, "web_manage_login_request - redirected to web_manage_internal_login");
		web_manage_internal_login(conn, info, s);
	}else{
		g_logger.Log(ENG_LOG_INFO, "web_manage_login_request - redirected to web_manage_external_login");
		web_manage_external_login(conn, info, s);
		return;
		
		ostringstream os1; 
//		os1 << "http://" << g_config.m_sQuadAddress << ":" << g_config.m_nWebPort << info->uri; 
		os1 << g_config.m_sWebBase << info->uri; 
//		os1 << info->uri << "/" << destination; 
		std::string dest = utf8_encode(os1.str());
		std::string location = g_config.m_sCtrlAuthRemoteLogon + std::string("key=")+std::string(s->x_key)+std::string(s->a_key)+"&"+SESSION_COOKIE_NAME"="+s->id.c_str()+"&next="+dest;
		g_logger.Log(ENG_LOG_INFO, "web_manage_login_request - location %s", location.c_str());
		if (s->hasCookie) {
			web_redirect_to(conn, location, NULL);
			g_logger.Log(ENG_LOG_INFO, "web_manage_login_request - redirected to %s , sid %s, cookie present", g_config.m_sCtrlAuthRemoteLogon.c_str(), s->id.c_str());
		}else{
			char cookie[100];
			sprintf_s(cookie, sizeof(cookie), "Set-Cookie: %s=%s; path=/", SESSION_COOKIE_NAME, s->id.c_str());
//			sprintf_s(cookie, sizeof(cookie), "Set-Cookie: %s=%s", SESSION_COOKIE_NAME, s->id.c_str());
			web_redirect_to(conn, location, cookie);
			g_logger.Log(ENG_LOG_INFO, "web_manage_login_request - redirected to %s , sid %s, cookie added", g_config.m_sCtrlAuthRemoteLogon.c_str(), s->id.c_str());
		}
	}
}

void CQuadManager::web_manage_logout_request(struct mg_connection *conn, const struct mg_request_info *info, struct session *s)
{
	if((conn == NULL)||(info == NULL)||(s == NULL)){
		web_show_404(conn, info, NULL);
		return;
	}

	web_destroy_session(s);

	string sDestination = "";
	sDestination = web_get_param(info, "next");
	if(sDestination.empty()){
		sDestination = "/";
	}
	g_logger.Log(ENG_LOG_DEBUG, "web_manage_logout_request - destination: %s", sDestination.c_str());
	web_redirect_to(conn, sDestination, NULL);
}

void CQuadManager::web_manage_authorized_requests(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
	if(g_config.m_iCtrlAuthType != CTRL_AUTH_TYPE_NONE){
		if(s == NULL){
			s = web_get_session(conn, request_info);
			if(s == NULL){
				web_show_404(conn, request_info, NULL);
				return;
			}
		}
		if(!strcmp( request_info->uri, "/logout" ))
		{
			web_manage_logout_request(conn, request_info, s);
			return;
		}
		if(!s->isAuthenticated){
			g_logger.Log(ENG_LOG_DEBUG, "web_manage_authorized_requests - not authorized - redirected to web_manage_login_request");
			web_manage_login_request(conn, request_info, s);
			return;
		}
	}

	g_logger.Log(ENG_LOG_DEBUG, "web_manage_authorized_requests - authorized - go on %s", request_info->uri);

	///////////////////////////////////////////////////////////////////////////////////////////////////
	////AZIONI GENERICHE DA FARE IN QUALSIASI MODALITA'
	///////////////////////////////////////////////////////////////////////////////////////////////////

	if(!strcmp( request_info->uri, "/admin" ))
	{
		web_manage_admin_page(conn, request_info, s);
	}
	else if(!strcmp( request_info->uri, "/logout" ))
	{
		web_manage_logout_request(conn, request_info, s);
	}
	else if(!strcmp( request_info->uri, "/repeater_main" ))
	{
		web_manage_repeater_page(conn, request_info, s);
	}
	else if(!strcmp( request_info->uri, "/repeater_config" ))
	{
		web_manage_repeater_config_page(conn, request_info, s);
	}
	else if(!strcmp( request_info->uri, "/desktop_sender_main" ))
	{
		web_manage_desktop_sender_page(conn, request_info, s);
	}
	else if(!strcmp( request_info->uri, "/notifier_main" ))
	{
		web_manage_notifier_page(conn, request_info, s);
	}
	else if(!strcmp( request_info->uri, "/notifier_config" ))
	{
		web_manage_notifier_config_page(conn, request_info, s);
	}

#ifdef PBLICENSE_LIB
	else if(!strcmp( request_info->uri, "/license" )&&IsEnabled())
	{
		g_manager.web_manage_license_request(conn, request_info, s);
	}
#endif //PBLICENSE_LIB

	///////////////////////////////////////////////////////////////////////////////////////////////////
	////AZIONI DA FARE IN MODALITA' QUAD
	///////////////////////////////////////////////////////////////////////////////////////////////////
	else if(GetCurrentMode() == MODE_QUAD)
	{
		if(!strcmp( request_info->uri, "/viewer" ))
		{
			web_manage_viewer_page(conn, request_info, s);
		}
		else if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
		{
			web_manage_quad_page(conn, request_info, s);
		}
		else
		{
			web_show_404(conn, request_info, NULL);
		}
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////
	////AZIONI DA FARE IN MODALITA' BROWSER
	///////////////////////////////////////////////////////////////////////////////////////////////////
	else if(GetCurrentMode() == MODE_BROWSER)
	{
		if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
		{
			web_manage_browser_page(conn, request_info, s);
		}
		else
		{
			web_show_404(conn, request_info, NULL);
		}
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////
	////AZIONI DA FARE IN MODALITA' VIDEOWALL
	///////////////////////////////////////////////////////////////////////////////////////////////////
	else if(GetCurrentMode() == MODE_VIDEOWALL)
	{
		if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
		{
			web_manage_videowall_page(conn, request_info, s);
		}
		else
		{
			web_show_404(conn, request_info, NULL);
		}
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////
	////AZIONI DA FARE IN MODALITA' FREESTANDING
	///////////////////////////////////////////////////////////////////////////////////////////////////
	else if(GetCurrentMode() == MODE_FREESTANDING)
	{
		if(!strcmp( request_info->uri, "/new_viewer_fs" ))
		{
			web_manage_new_viewer_fs_page(conn, request_info, s);
		}
		else if(!strcmp( request_info->uri, "/viewer_fs" ))
		{
			web_manage_viewer_fs_page(conn, request_info, s);
		}
		else if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
		{
			web_manage_fs_page(conn, request_info, s);
		}
		else
		{
			web_show_404(conn, request_info, NULL);
		}
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////
	////AZIONI DA FARE IN MODALITA' DESKTOP
	///////////////////////////////////////////////////////////////////////////////////////////////////
	else if(GetCurrentMode() == MODE_DESKTOP)
	{
		if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
		{
			web_manage_desktop_page(conn, request_info, s);
		}
		else
		{
			web_show_404(conn, request_info, NULL);
		}
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////
	////AZIONI DA FARE IN MODALITA' ALARM
	///////////////////////////////////////////////////////////////////////////////////////////////////
	else if(GetCurrentMode() == MODE_ALARM)
	{
		if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
		{
			web_manage_alarm_page(conn, request_info, s);
		}
		else
		{
			web_show_404(conn, request_info, NULL);
		}
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////
	////AZIONI DA FARE IN MODALITA' DESKTOP EXTENDER
	///////////////////////////////////////////////////////////////////////////////////////////////////
	else if(GetCurrentMode() == MODE_DESKEXTEND)
	{
		if ( (!strcmp( request_info->uri, "" )) || (!strcmp( request_info->uri, "/" )) || (!strcmp( request_info->uri, "/index.html" )) || (!strcmp( request_info->uri, "/index.htm" )) ) 
		{
			web_manage_desktop_extender_page(conn, request_info, s);
		}
		else
		{
			web_show_404(conn, request_info, NULL);
		}
	}
	else
	{
		web_show_404(conn, request_info, NULL);
	}

}

void CQuadManager::web_manage_admin_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	std::string sUrlBase = GetUrlBase();
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>Amministrazione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<script type='text/javascript'>\n");
	mg_printf(conn, "function goTo(link) {\n");
	mg_printf(conn, "  document.location = link;\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='1'  cellpadding='0' cellspacing='0'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
//	mg_printf(conn, "						<td>Amministrazione <a href='/config.php?conf=%s' style='text-decoration:none;'>Display Node</a> (ver. %s)</td>\n", g_config.m_sConfigFile.c_str(), m_sAgentVersion.c_str());
	mg_printf(conn, "						<td width='100%%' nowrap>Amministrazione Display Node (ver. %s)</td>\n", m_sAgentVersion.c_str());
	if(s){
		mg_printf(conn, "						<td align'center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
		mg_printf(conn, "						<td align='right'>\n");
		mg_printf(conn, "							<form action='/logout' method='get'>\n");
		mg_printf(conn, "								<input type='hidden' name='next' value='/'>\n");
		mg_printf(conn, "								<button type='submit' value='Logout'>Logout</button>\n");
		mg_printf(conn, "							</form>\n");
		mg_printf(conn, "						</td>\n");
	}
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "				<div style='position:absolute;left:0px;top:0px;display:block;background-color:transparent;border:none;' ><a href='/config.php?conf=%s' style='text-decoration:none;'>&nbsp;&nbsp;&nbsp;</a></div>\n", g_config.m_sConfigFile.c_str());
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='left'>\n");
	mg_printf(conn, "				<form action='/' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='HomePage'>HomePage</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "			<td>&nbsp;</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> CHIUDI IL DISPLAY NODE: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/exit' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<input type='hidden' name='value' value='%d'>\n", (int)(time(NULL)));
	mg_printf(conn, "					<button type='submit' value='Exit: chiude tutti i viewer ad esce dal Display Node'>Exit: chiude tutti i viewer ad esce dal Display Node</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> RESTART DEL DISPLAY NODE: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/restart' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Restart del Display Node'>Restart del Display Node</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> CONTROLLA AGGIORNAMENTI: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/check_update' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<input type='hidden' name='value' value='%d'>\n", (int)(time(NULL)));
	mg_printf(conn, "					<button type='submit' value='Check update: controlla se esiste una versione aggiornata del software'>Check update: controlla se esiste una versione aggiornata del software</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> REBOOT DELLA MACCHINA: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/reboot' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Reboot della macchina'>Reboot della macchina</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> CONFIGURAZIONE: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Interfaccia web  indirizzo:<input type='text' size='15' name='webAddress' value='%s'> (attuale %s)\n", g_config.m_sQuadBindAddress.c_str(), g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "					porta:<input type='text' size='5' name='webPort' value='%d'>\n", g_config.m_nWebPort);
	mg_printf(conn, "					protocollo:<select name='webSSL' id='webSSL'>\n");
	mg_printf(conn, "							<option value='0' %s>http (default)</option>\n", (g_config.m_bWebSSL?"":"selected"));
	mg_printf(conn, "							<option value='1' %s>https</option>\n", (g_config.m_bWebSSL?"selected":""));
	mg_printf(conn, "					</select>\n");
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td align='left' valign='middle' >\n");
	mg_printf(conn, "							Viewers in localhost:<select name='viewerLocalhost' id='viewerLocalhost'>\n");
	mg_printf(conn, "							<option value='1' %s>S&igrave; (default)</option>\n", (g_config.m_bViewerLocalhost?"selected":""));
	mg_printf(conn, "							<option value='0' %s>No</option>\n", (g_config.m_bViewerLocalhost?"":"selected"));
	mg_printf(conn, "							</select>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td align='left' valign='middle' >\n");
	mg_printf(conn, "							N. max errori ammessi:<input type='text' size='5' name='maxMalfunctions' value='%d'>\n", g_config.m_nMaxMalfunctions);
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td align='left' valign='middle' >\n");
	mg_printf(conn, "							Timeout reset contatore errori:<input type='text' size='6' name='malfunctionResetTimeout' value='%d'>\n", g_config.m_nMalfunctionResetTimeout);
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");

	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Audio attivo:<select name='audio' id='audio'>\n");
	mg_printf(conn, "					<option value='0' %s>No (default)</option>\n", (g_config.m_bNoAudio?"selected":""));
	mg_printf(conn, "					<option value='1' %s>S&igrave;</option>\n", (g_config.m_bNoAudio?"":"selected"));
	mg_printf(conn, "					</select>\n");
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Protocollo di trasporto:<select name='transportProtocol' id='transportProtocol'>\n");
	mg_printf(conn, "					<option value='auto' %s>Auto</option>\n", (g_config.m_sTransportProtocol == "auto" ?"selected":""));
	mg_printf(conn, "					<option value='udp' %s>Udp (default)</option>\n", (g_config.m_sTransportProtocol == "udp" ?"selected":""));
	mg_printf(conn, "					<option value='tcp' %s>Tcp</option>\n", (g_config.m_sTransportProtocol == "tcp" ?"selected":""));
	mg_printf(conn, "					</select>\n");
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Bassa latenza del flusso:<select name='lowLatency' id='lowLatency'>\n");
	mg_printf(conn, "					<option value='0' %s>No (default)</option>\n", (g_config.bLowLatency?"":"selected"));
	mg_printf(conn, "					<option value='1' %s>S&igrave;</option>\n", (g_config.bLowLatency?"selected":""));
	mg_printf(conn, "					</select>\n");
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Nascondi la label in VIDEOWALL mode:<select name='hideLabelOnVideowall' id='hideLabelOnVideowall'>\n");
	mg_printf(conn, "					<option value='1' %s>S&igrave;</option>\n", (g_config.m_bHideLabelOnVideowall?"selected":""));
	mg_printf(conn, "					<option value='0' %s>No (default)</option>\n", (g_config.m_bHideLabelOnVideowall?"":"selected"));
	mg_printf(conn, "					</select>\n");
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td align='left' valign='middle' >\n");
	mg_printf(conn, "							Accelerazione hardware:<select name='hwAcceleration' id='hwAcceleration'>\n");
	mg_printf(conn, "							<option value='0' %s>No</option>\n", (g_config.m_iHwAcceleration==0?"":"selected"));
	mg_printf(conn, "							<option value='1' %s>S&igrave;</option>\n", (g_config.m_iHwAcceleration==1?"selected":""));
	mg_printf(conn, "							<option value='2' %s>Bilanciato</option>\n", (g_config.m_iHwAcceleration==2?"selected":""));
	mg_printf(conn, "							</select>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td align='left' valign='middle' >\n");
	mg_printf(conn, "								Decoder:<select name='hwaccel' id='hwaccel'>\n");
	mg_printf(conn, "								<option value='%s' %s>Nessuna</option>\n", HWACCEL_NONE, ((g_config.m_sHwAccel==HWACCEL_NONE)?"selected":""));
	mg_printf(conn, "								<option value='%s' %s>Automatica (default)</option>\n", HWACCEL_AUTO, ((g_config.m_sHwAccel==HWACCEL_AUTO)?"selected":""));
	mg_printf(conn, "								<option value='%s' %s>Nvidia Cuda</option>\n", HWACCEL_CUDA, ((g_config.m_sHwAccel==HWACCEL_CUDA)?"selected":""));
	mg_printf(conn, "								<option value='%s' %s>Intel Quick Sync</option>\n", HWACCEL_QSV, ((g_config.m_sHwAccel==HWACCEL_QSV)?"selected":""));
	mg_printf(conn, "								<option value='%s' %s>DirectX9</option>\n", HWACCEL_DXVA2, ((g_config.m_sHwAccel==HWACCEL_DXVA2)?"selected":""));
	mg_printf(conn, "								<option value='%s' %s>Direct3D11</option>\n", HWACCEL_D3D11, ((g_config.m_sHwAccel==HWACCEL_D3D11)?"selected":""));
	mg_printf(conn, "								<option value='%s' %s>priorit&agrave; a DirectX9</option>\n", HWACCEL_PREF_DXVA2, ((g_config.m_sHwAccel==HWACCEL_PREF_DXVA2)?"selected":""));
	mg_printf(conn, "								<option value='%s' %s>priorit&agrave; a Direct3D11</option>\n", HWACCEL_PREF_D3D11, ((g_config.m_sHwAccel==HWACCEL_PREF_D3D11)?"selected":""));
	mg_printf(conn, "								<option value='%s' %s>priorit&agrave; a Intel Quick Sync</option>\n", HWACCEL_PREF_QSV, ((g_config.m_sHwAccel==HWACCEL_PREF_QSV)?"selected":""));
	mg_printf(conn, "								</select>\n");
	mg_printf(conn, "						</td>\n");

	mg_printf(conn, "						<td align='left' valign='middle' >\n");
	mg_printf(conn, "								Renderer:<select name='cgRenderer' id='hwaccel'>\n");
	mg_printf(conn, "								<option value='%s' %s>SDL (default)</option>\n", CG_RENDERER_SDL, ((g_config.m_sCGRenderer==CG_RENDERER_SDL)?"selected":""));
	mg_printf(conn, "								<option value='%s' %s>OpenGL</option>\n", CG_RENDERER_OPENGL, ((g_config.m_sCGRenderer==CG_RENDERER_OPENGL)?"selected":""));
	mg_printf(conn, "								<option value='%s' %s>Automatica</option>\n", CG_RENDERER_AUTO, ((g_config.m_sCGRenderer==CG_RENDERER_AUTO)?"selected":""));
	mg_printf(conn, "								</select>\n");
	mg_printf(conn, "						</td>\n");

	mg_printf(conn, "						<td align='left' valign='middle' >\n");
	mg_printf(conn, "								Usa FFViewer:<select name='preferFFViewer' id='preferFFViewer'>\n");
	mg_printf(conn, "								<option value='1' %s>S&igrave;</option>\n", (g_config.m_bPreferFFViewer?"selected":""));
	mg_printf(conn, "								<option value='0' %s>No (default)</option>\n", (g_config.m_bPreferFFViewer?"":"selected"));
	mg_printf(conn, "								</select>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td align='left' valign='middle' >\n");
	mg_printf(conn, "							<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "								Livello di log:<select name='logLevel' id='logLevel'>\n");
	mg_printf(conn, "								<option value='%d' %s>Emergenza</option>\n", ENG_LOG_EMERG, ((g_config.m_nLogLevel<=ENG_LOG_EMERG)?"selected":""));
	mg_printf(conn, "								<option value='%d' %s>Alert</option>\n", ENG_LOG_ALERT, ((g_config.m_nLogLevel==ENG_LOG_ALERT)?"selected":""));
	mg_printf(conn, "								<option value='%d' %s>Critical</option>\n", ENG_LOG_CRIT, ((g_config.m_nLogLevel==ENG_LOG_CRIT)?"selected":""));
	mg_printf(conn, "								<option value='%d' %s>Error</option>\n", ENG_LOG_ERR, ((g_config.m_nLogLevel==ENG_LOG_ERR)?"selected":""));
	mg_printf(conn, "								<option value='%d' %s>Warning</option>\n", ENG_LOG_WARNING, ((g_config.m_nLogLevel==ENG_LOG_WARNING)?"selected":""));
	mg_printf(conn, "								<option value='%d' %s>Notice</option>\n", ENG_LOG_NOTICE, ((g_config.m_nLogLevel==ENG_LOG_NOTICE)?"selected":""));
	mg_printf(conn, "								<option value='%d' %s>Info</option>\n", ENG_LOG_INFO, ((g_config.m_nLogLevel==ENG_LOG_INFO)?"selected":""));
	mg_printf(conn, "								<option value='%d' %s>Debug</option>\n", ENG_LOG_DEBUG, ((g_config.m_nLogLevel==ENG_LOG_DEBUG)?"selected":""));
	mg_printf(conn, "								<option value='%d' %s>Trace</option>\n", ENG_LOG_TRACE, ((g_config.m_nLogLevel>=ENG_LOG_TRACE)?"selected":""));
	mg_printf(conn, "								<option value='%d' %s>Verbose</option>\n", ENG_LOG_VERBOSE, ((g_config.m_nLogLevel>=ENG_LOG_VERBOSE)?"selected":""));
	mg_printf(conn, "								<option value='%d' %s>Paranoic</option>\n", ENG_LOG_DEBUG_PARANOIC, ((g_config.m_nLogLevel>=ENG_LOG_DEBUG_PARANOIC)?"selected":""));
	mg_printf(conn, "								</select>\n");
	mg_printf(conn, "								<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td align='left' valign='middle' >\n");
	mg_printf(conn, "							<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "								<input type='hidden' name='logLevel' value='%d'>\n", ENG_LOG_INFO);
	mg_printf(conn, "								<button type='submit' value='Default (info)'>Default (info)</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td align='center' valign='middle' width='0%%'>\n");
	mg_printf(conn, "							<form action='/log.php' method='get'>\n");
	mg_printf(conn, "								<button type='submit' value='Log..'>Log..</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Kill browsers on start:<select name='killBrowser' id='killBrowser'>\n");
	mg_printf(conn, "					<option value='1' %s>S&igrave;</option>\n", (g_config.m_bKillBrowser?"selected":""));
	mg_printf(conn, "					<option value='0' %s>No (default)</option>\n", (g_config.m_bKillBrowser?"":"selected"));
	mg_printf(conn, "					</select>\n");
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Nascondi barra applicazioni:<select name='hideTaskBar' id='hideTaskBar'>\n");
	mg_printf(conn, "					<option value='1' %s>S&igrave;</option>\n", (g_config.m_bHideTaskBar?"selected":""));
	mg_printf(conn, "					<option value='0' %s>No (default)</option>\n", (g_config.m_bHideTaskBar?"":"selected"));
	mg_printf(conn, "					</select>\n");
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Mostra sfondo grigio:<select name='showBackground' id='showBackground'>\n");
	mg_printf(conn, "					<option value='1' %s>S&igrave; (default)</option>\n", (g_config.m_bShowBackground?"selected":""));
	mg_printf(conn, "					<option value='0' %s>No</option>\n", (g_config.m_bShowBackground?"":"selected"));
	mg_printf(conn, "					</select>\n");
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Control Manager:<select name='ctrlManagerEnabled' id='ctrlManagerEnabled'>\n");
	mg_printf(conn, "					<option value='1' %s>Attivo</option>\n", (g_config.m_bCtrlManagerEnabled?"selected":""));
	mg_printf(conn, "					<option value='0' %s>Non attivo (default)</option>\n", (g_config.m_bCtrlManagerEnabled?"":"selected"));
	mg_printf(conn, "					</select>\n");
	mg_printf(conn, "					porta:<input type='text' size='5' name='ctrlManagerPort' value='%d'>\n", g_config.m_nCtrlManagerPort);
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Aggiornamento anteprima in secondi:<input type='text' size='4' name='screenshotFreq' value='%d'>\n", g_config.m_nScreenshotFreq);
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>LAYOUT</td>\n");
	mg_printf(conn, "							<td>width:<input type='text' size='4' name='quadSizeW' value='%d'></td>\n", g_config.m_nQuadWidth_orig);
	mg_printf(conn, "							<td>height:<input type='text' size='4' name='quadSizeH' value='%d'></td>\n", g_config.m_nQuadHeight_orig);
	mg_printf(conn, "							<td>offset X:<input type='text' size='4' name='offsetX' value='%d'></td>\n", g_config.m_nOffsetX_orig);
	mg_printf(conn, "							<td>offset Y:<input type='text' size='4' name='offsetY' value='%d'></td>\n", g_config.m_nOffsetY_orig);
	mg_printf(conn, "							<td><button type='submit' value='Cambia'>Cambia</button></td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td> </td>\n");
	mg_printf(conn, "							<td>n. bit:<input type='text' size='4' name='quadColorDepthBit' value='%d'></td>\n", g_config.m_nQuadColordept);
	mg_printf(conn, "							<td>Hz:<input type='text' size='4' name='quadRefreshRate' value='%d'></td>\n", g_config.m_nQuadRefreshrate);
	mg_printf(conn, "							<td colspan='3'>Cambio Risoluzione Schermo:<select name='changeResolution' id='changeResolution'>\n");
	mg_printf(conn, "								<option value='1' %s>S&igrave;</option>\n", (g_config.m_bChangeResolution?"selected":""));
	mg_printf(conn, "								<option value='0' %s>No (default)</option>\n", (g_config.m_bChangeResolution?"":"selected"));
	mg_printf(conn, "							</select></td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>REAL</td>\n");
	mg_printf(conn, "							<td align='left' colspan='1'>width: %d</td>\n", g_config.m_nQuadWidth);
	mg_printf(conn, "							<td align='left' colspan='1'>height: %d</td>\n", g_config.m_nQuadHeight);
	mg_printf(conn, "							<td align='left' colspan='1'>offset X: %d</td>\n", g_config.m_nOffsetX);
	mg_printf(conn, "							<td align='left' colspan='1'>offset Y: %d</td>\n", g_config.m_nOffsetY);
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td> </td>\n");
	mg_printf(conn, "							<td>n. bit: %d</td>\n", g_config.m_monitor_info.bitPerPixel);
	mg_printf(conn, "							<td>Hz: %d</td>\n", g_config.m_monitor_info.screenFrequency);
	mg_printf(conn, "							<td>orientation: %s</td>\n", g_config.m_monitor_info.aspect.c_str());
	mg_printf(conn, "							<td>monitor: %s</td>\n", g_config.m_monitor_info.deviceName.c_str());
	mg_printf(conn, "						</tr>\n");

	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table border='0' cellpadding='2' cellspacing='2'>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>LABEL</td>\n");
	mg_printf(conn, "							<td>font:<select name='labelFont' id='labelFont'>\n");
	mg_printf(conn, "									<option value='0' %s>Molto Piccolo</option>\n", ((g_config.m_iLabelFont==0)?"selected":""));
	mg_printf(conn, "									<option value='1' %s>Piccolo</option>\n", ((g_config.m_iLabelFont==1)?"selected":""));
	mg_printf(conn, "									<option value='2' %s>Medio</option>\n", ((g_config.m_iLabelFont==2)?"selected":""));
	mg_printf(conn, "									<option value='3' %s>Grande</option>\n", ((g_config.m_iLabelFont==3)?"selected":""));
	mg_printf(conn, "									<option value='4' %s>Molto Grande</option>\n", ((g_config.m_iLabelFont==4)?"selected":""));
	mg_printf(conn, "									</select></td>\n");
	mg_printf(conn, "							<td>tipo:<select name='labelPolicy' id='labelPolicy'>\n");
	mg_printf(conn, "									<option value='0' %s>Nessuna label</option>\n", ((g_config.m_iLabelPolicy==0)?"selected":""));
	mg_printf(conn, "									<option value='1' %s>In basso, 1 riga, in trasparenza</option>\n", ((g_config.m_iLabelPolicy==1)?"selected":""));
	mg_printf(conn, "									<option value='2' %s>In basso, 2 righe, in trasparenza</option>\n", ((g_config.m_iLabelPolicy==2)?"selected":""));
	mg_printf(conn, "									<option value='3' %s>In basso, 1 riga, con bandella flottante a tutta larghezza (default)</option>\n", ((g_config.m_iLabelPolicy==3)?"selected":""));
	mg_printf(conn, "									<option value='4' %s>In basso, 1 riga, con sfondo</option>\n", ((g_config.m_iLabelPolicy==4)?"selected":""));
	mg_printf(conn, "									<option value='5' %s>In basso, 2 righe, con sfondo</option>\n", ((g_config.m_iLabelPolicy==5)?"selected":""));
	mg_printf(conn, "									<option value='6' %s>In basso, 1 riga, con bandella ancorata in basso</option>\n", ((g_config.m_iLabelPolicy==6)?"selected":""));
	mg_printf(conn, "									</select></td>\n");
	mg_printf(conn, "							<td><button type='submit' value='Cambia'>Cambia</button></td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "					<table border='0' cellpadding='2' cellspacing='2'>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>COLORI (RGBA)</td>\n");
	mg_printf(conn, "							<td>testo:<input type='text' size='14' name='labelRgb' value='%s'></td>\n", g_config.m_sLabelRgb.c_str());
	mg_printf(conn, "							<td>ombra:<input type='text' size='14' name='labelRgbShadow' value='%s'></td>\n", g_config.m_sLabelRgbShadow.c_str());
	mg_printf(conn, "							<td>sfondo:<input type='text' size='14' name='labelRgbBg' value='%s'></td>\n", g_config.m_sLabelRgbBg.c_str());
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>&nbsp;</td>\n");
	mg_printf(conn, "							<td>bordo:<input type='text' size='11' name='borderRgb' value='%s'></td>\n", g_config.m_sBorderRgb.c_str());
	mg_printf(conn, "							<td>&nbsp;</td>\n");
	mg_printf(conn, "							<td>font:<select name='labelFontpath' id='labelFontpath'>\n");
	mg_printf(conn, "									<option value='%s' %s>Calibri</option>\n", FONT_CALIBRI, ((g_config.m_sLabelFontpath==FONT_CALIBRI)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>Verdana</option>\n", FONT_VERDANA, ((g_config.m_sLabelFontpath==FONT_VERDANA)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>Arial Narrow</option>\n", FONT_ARIAL_NARROW, ((g_config.m_sLabelFontpath==FONT_ARIAL_NARROW)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>Arial Narrow Bold</option>\n", FONT_ARIAL_NARROW_BOLD, ((g_config.m_sLabelFontpath==FONT_ARIAL_NARROW_BOLD)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>Tahoma</option>\n", FONT_TAHOMA, ((g_config.m_sLabelFontpath==FONT_TAHOMA)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>Franklin Gothic Medium</option>\n", FONT_FRANKLIN_GOTHIC_MEDIUM, ((g_config.m_sLabelFontpath==FONT_FRANKLIN_GOTHIC_MEDIUM)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>Franklin Gothic Book</option>\n", FONT_FRANKLIN_GOTHIC_BOOK, ((g_config.m_sLabelFontpath==FONT_FRANKLIN_GOTHIC_BOOK)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>GothamHTF Medium</option>\n", FONT_GOTHAM_HTF_MED, ((g_config.m_sLabelFontpath==FONT_GOTHAM_HTF_MED)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>GothamHTF Medium Condensed</option>\n", FONT_GOTHAM_HTF_MED_COND, ((g_config.m_sLabelFontpath==FONT_GOTHAM_HTF_MED_COND)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>GothamHTF Book Condensed</option>\n", FONT_GOTHAM_HTF_BOOK_COND, ((g_config.m_sLabelFontpath==FONT_GOTHAM_HTF_BOOK_COND)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>GothamHTF Bold Condensed</option>\n", FONT_GOTHAM_HTF_BOLD_COND, ((g_config.m_sLabelFontpath==FONT_GOTHAM_HTF_BOLD_COND)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>Trade Gothic Lite</option>\n", FONT_TRADE_GOTHIC_LITE, ((g_config.m_sLabelFontpath==FONT_TRADE_GOTHIC_LITE)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>Blue Highway</option>\n", FONT_BLUE_HIGHWAY, ((g_config.m_sLabelFontpath==FONT_BLUE_HIGHWAY)?"selected":""));
	mg_printf(conn, "									<option value='%s' %s>Calisto</option>\n", FONT_CALISTO, ((g_config.m_sLabelFontpath==FONT_CALISTO)?"selected":""));
	mg_printf(conn, "								</select></td>\n");

	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Logo:<input type='text' name='logo' value='%s'>\n", g_config.m_sLogoImgName.c_str());
	mg_printf(conn, "					Posizione:<select name='logoPosition' id='logoPosition'>\n");
	mg_printf(conn, "					<option value='%d' %s>Top-Left</option>\n", 0, (g_config.m_iLogoPosition==0?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Top-Right</option>\n", 1, (g_config.m_iLogoPosition==1?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Bottom-Left</option>\n", 2, (g_config.m_iLogoPosition==2?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Bottom-Right</option>\n", 3, (g_config.m_iLogoPosition==3?"selected":""));
	mg_printf(conn, "					</select>\n");
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Mask:<input type='text' name='mask' value='%s'>\n", g_config.m_sMaskImgName.c_str());
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Autenticazione server:<select name='ctrlAuthType' id='ctrlAuthType'>\n");
	mg_printf(conn, "					<option value='%d' %s>Nessuna</option>\n", CTRL_AUTH_TYPE_NONE, (g_config.m_iCtrlAuthType==CTRL_AUTH_TYPE_NONE?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Locale</option>\n", CTRL_AUTH_TYPE_LOCAL, (g_config.m_iCtrlAuthType==CTRL_AUTH_TYPE_LOCAL?"selected":""));
	mg_printf(conn, "					<option value='%d' %s>Remota</option>\n", CTRL_AUTH_TYPE_REMOTE, (g_config.m_iCtrlAuthType==CTRL_AUTH_TYPE_REMOTE?"selected":""));
	mg_printf(conn, "					</select>\n");
	mg_printf(conn, "					User:<input type='text' name='ctrlAuthLocalUser' value='%s'>\n", g_config.m_sCtrlAuthLocalUser.c_str());
	mg_printf(conn, "					Password:<input type='password' name='ctrlAuthLocalPwd' value='%s'>\n", g_config.m_sCtrlAuthLocalPwd.c_str());
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td align='left' valign='middle' >\n");
	mg_printf(conn, "							<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "								Action Scheduler:<select name='actionSchedulerEnabled' id='actionSchedulerEnabled'>\n");
	mg_printf(conn, "								<option value='1' %s>Attivo</option>\n", (g_config.m_bActionSchedulerEnabled?"selected":""));
	mg_printf(conn, "								<option value='0' %s>Non attivo (default)</option>\n", (g_config.m_bActionSchedulerEnabled?"":"selected"));
	mg_printf(conn, "								</select>\n");
	mg_printf(conn, "								<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td align='left' valign='middle' >\n");
	mg_printf(conn, "							<form action='/config.php' method='get'>\n");
	mg_printf(conn, "								<input type='hidden' name='conf' value='%s'>\n", "../dat/scheduler.conf");
	mg_printf(conn, "								<button type='submit' value='Configure'>Configure</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");


	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/license' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Attivazione Anywall'>Attivazione Anywall</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> &nbsp; </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<table width='0%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td>Desktop Recorder:</td>");
	if(g_config.m_bDesktopRecorderEnabled){
		mg_printf(conn, "					<td>Attivo</td>");
		mg_printf(conn, "					<td align='center'>\n");
		mg_printf(conn, "						<img src='%s%srec.png' valign='middle' width='32px' height='32px' />\n", sUrlBase.c_str(), IMG_SUBDIR);
		mg_printf(conn, "					</td>\n");
		mg_printf(conn, "					<td align='right'>\n");
		mg_printf(conn, "						<form action='/setparam' method='get' target='frame_risultato'>\n");
		mg_printf(conn, "						<input type='hidden' name='desktopRecorderEnabled' value='0'>\n");
		mg_printf(conn, "						<button type='submit' value='Stop'>Stop</button>\n");
		mg_printf(conn, "						</form>\n");
		mg_printf(conn, "					</td>\n");
		mg_printf(conn, "					<td align='right'>\n");
		mg_printf(conn, "						<form action='/record' method='get'>\n");
		mg_printf(conn, "						<button type='submit' value='Manage'>Manage</button>\n");
		mg_printf(conn, "						</form>\n");
		mg_printf(conn, "					</td>\n");
	}else{
		mg_printf(conn, "					<td>Non Attivo</td>");
		mg_printf(conn, "					<td align='right'>\n");
		mg_printf(conn, "						<img src='%s%sno-rec.png' valign='middle' width='32px' height='32px' />\n", sUrlBase.c_str(), IMG_SUBDIR);
		mg_printf(conn, "					</td>\n");
		mg_printf(conn, "					<td align='right'>\n");
		mg_printf(conn, "						<form action='/setparam' method='get' target='frame_risultato'>\n");
		mg_printf(conn, "						<input type='hidden' name='desktopRecorderEnabled' value='1'>\n");
		mg_printf(conn, "						<button type='submit' value='Start'>Start</button>\n");
		mg_printf(conn, "						</form>\n");
		mg_printf(conn, "					</td>\n");
		mg_printf(conn, "					<td align='right'>\n");
		mg_printf(conn, "						<form action='/record' method='get'>\n");
		mg_printf(conn, "						<button type='submit' value='Manage'>Manage</button>\n");
		mg_printf(conn, "						</form>\n");
		mg_printf(conn, "					</td>\n");
	}
	mg_printf(conn, "					</tr>\n");

	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td> Secondi di registrazione per file:</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<input type='text' name='desktopRecorderFileSecs' value='%d'>\n", g_config.m_nDesktopRecorderFileSecs);
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td> Ore mantenimento files:</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<input type='text' name='desktopRecorderMaintainHours' value='%d'>\n", g_config.m_nDesktopRecorderMaintainHours);
	mg_printf(conn, "							<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</form>\n");


	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "	</table>\n");


	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

void CQuadManager::web_manage_quad_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	std::string sUrlBase = GetUrlBase();
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nGestione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<script language='JavaScript'>\n");
	mg_printf(conn, "	function GoTo(page) {\n");
	mg_printf(conn, "		try{\n");
	mg_printf(conn, "			window.location.href=page;\n");
	mg_printf(conn, "		}catch(e){alert(e);}\n");
	mg_printf(conn, "	}\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='1'>\n");
//	mg_printf(conn, "		<tr><td colspan=2>MODALITA' QUAD (ver. %s)</td></tr>\n", m_sAgentVersion.c_str());
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td width='100%%' nowrap>MODALITA' QUAD (ver. %s)</td>\n", m_sAgentVersion.c_str());
	if(s){
		mg_printf(conn, "						<td align'center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
		mg_printf(conn, "						<td align='right'>\n");
		mg_printf(conn, "							<form action='/logout' method='get'>\n");
		mg_printf(conn, "								<input type='hidden' name='next' value='/'>\n");
		mg_printf(conn, "								<button type='submit' value='Logout'>Logout</button>\n");
		mg_printf(conn, "							</form>\n");
		mg_printf(conn, "						</td>\n");
	}
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> ASPETTO: </td>\n");
	mg_printf(conn, "			<td>\n");


	mg_printf(conn, "					<form action='/configure' method='get' target='frame_risultato'>");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<th>ROWS</th>\n");
	mg_printf(conn, "							<th> </th>\n");
	mg_printf(conn, "							<th>COLS</th>\n");
	mg_printf(conn, "							<th> </th>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "									<input type='radio' name='row' value='1' %s>1\n", m_nRow==1?"checked='checked'":"");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "							<td rowspan='4'>X</td>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "									<input type='radio' name='col' value='1' %s>1\n", m_nCol==1?"checked='checked'":"");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "							<td rowspan='4'>\n");
	mg_printf(conn, "									<button type='submit' value='  Configure  '>  Configure  </button>\n");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "									<input type='radio' name='row' value='2' %s>2\n", m_nRow==2?"checked='checked'":"");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "									<input type='radio' name='col' value='2' %s>2\n", m_nCol==2?"checked='checked'":"");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "									<input type='radio' name='row' value='3' %s>3\n", m_nRow==3?"checked='checked'":"");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "									<input type='radio' name='col' value='3' %s>3\n", m_nCol==3?"checked='checked'":"");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "									<input type='radio' name='row' value='4' %s>4\n", m_nRow==4?"checked='checked'":"");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "									<input type='radio' name='col' value='4' %s>4\n", m_nCol==4?"checked='checked'":"");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "					</form>\n");
/*
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "								<form action='/configure' method='get' target='frame_risultato'>");
	mg_printf(conn, "									<input type='hidden' name='row' value='1'>\n");
	mg_printf(conn, "									<input type='hidden' name='col' value='1'>\n");
	mg_printf(conn, "									<button type='submit' value='  1x1  '>  1x1  </button>\n");
	mg_printf(conn, "								</form>\n");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "								<form action='/configure' method='get' target='frame_risultato'>");
	mg_printf(conn, "									<input type='hidden' name='row' value='2'>\n");
	mg_printf(conn, "									<input type='hidden' name='col' value='2'>\n");
	mg_printf(conn, "									<button type='submit' value='  2x2  '>  2x2  </button>\n");
	mg_printf(conn, "								</form>\n");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "								<form action='/configure' method='get' target='frame_risultato'>");
	mg_printf(conn, "									<input type='hidden' name='row' value='3'>\n");
	mg_printf(conn, "									<input type='hidden' name='col' value='3'>\n");
	mg_printf(conn, "									<button type='submit' value='  3x3  '>  3x3  </button>\n");
	mg_printf(conn, "								</form>\n");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "								<form action='/configure' method='get' target='frame_risultato'>");
	mg_printf(conn, "									<input type='hidden' name='row' value='4'>\n");
	mg_printf(conn, "									<input type='hidden' name='col' value='4'>\n");
	mg_printf(conn, "									<button type='submit' value='  4x4  '>  4x4  </button>\n");
	mg_printf(conn, "								</form>\n");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
*/
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>CONFIGURAZIONE VIEWER: </td>\n");
	mg_printf(conn, "			<td>\n");

	mg_printf(conn, "	<div style='position:relative;width:400px;height:200px;overflow-y:hidden;overflow-x:hidden;display:block;background-color:transparent;border:none;' >\r\n");

	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
	if (m_pViewerArray != NULL){
		
		for (int i=0 ; i<m_nNumViewers ; i++) {
			
			if (m_pViewerArray[i] != NULL){
				int col = m_pViewerArray[i]->GetActualPosX();
				int row = m_pViewerArray[i]->GetActualPosY();
				int colspan = m_pViewerArray[i]->GetZoomFactor();
				int rowspan = m_pViewerArray[i]->GetZoomFactor();
				if((col<0)||(row<0)||(colspan<=0)||(rowspan<=0))
					continue;
				float top = (100.0 / m_nRow) * row;
				float left = (100.0 / m_nCol) * col;
				float height = (100.0 / m_nRow) * rowspan;
				float width = (100.0 / m_nCol) * colspan;
				mg_printf(conn, "	<div style='position:absolute;left:%.2f%%;top:%.2f%%;width:%.2f%%;height:%.2f%%;overflow-y:hidden;overflow-x:hidden;display:block;background-color:transparent;border:none;' >\r\n", left, top, width, height);
				mg_printf(conn, "				<form action='viewer' method='get'>\n");
				mg_printf(conn, "					<input type='hidden' name='viewer_id' value='%d'>\n", i);
				mg_printf(conn, "					<button type='submit' value='Viewer %d'>Viewer %d</button>\n", i, i);
				mg_printf(conn, "				</form>\n");
				mg_printf(conn, "	</div>\r\n");


			}
		}
	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);
	mg_printf(conn, "	</div>\r\n");

/*
	mg_printf(conn, "					<table cellpadding='5' border='0' cellspacing='5'>\n");


	for(int i=0; i<m_nRow; i++){
		mg_printf(conn,	"		<tr>\n");
		for (int j=0; j<m_nCol; j++){
			mg_printf(conn, "			<td>\n");

			mg_printf(conn, "				<form action='viewer' method='get'>\n");
			mg_printf(conn, "					<input type='hidden' name='viewer_id' value='%d'>\n", m_nIdMatrix[j][i]);
			mg_printf(conn, "					<button type='submit' value='Viewer %d'>Viewer %d</button>\n", m_nIdMatrix[j][i], m_nIdMatrix[j][i]);
			mg_printf(conn, "				</form>\n");
			mg_printf(conn, "			</td>\n");
		}
		mg_printf(conn, "		</tr>\n");
	}
	mg_printf(conn, "					</table>\n");
*/

	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");


	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> RESET DEL QUAD: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/safetyconf' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Safety Conf: resetta il quad ai valori di default'>Safety Conf: resetta il quad ai valori di default</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>AVVIA LA MODALITA' BROWSER </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_browser' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>url:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='25' name='url' value=''></td>\n");
	mg_printf(conn, "							<td>refresh interval:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='3' name='refresh' value=''></td>\n");
	mg_printf(conn, "							<td>postdata:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='25' name='postdata' value=''></td>\n");
	mg_printf(conn, "							<td>app:</td>\n");
	mg_printf(conn, "							<td><select name='type' id='type'>\n");
	mg_printf(conn, "								<option value='' >auto</option>\n");
	if(!g_config.m_sBrowserChrome.empty())
		mg_printf(conn, "								<option value='%s'>Chrome</option>\n", BROWSER_TYPE_CHROME);
	if(!g_config.m_sBrowserIE.empty())
		mg_printf(conn, "								<option value='%s'>Internet Explorer</option>\n", BROWSER_TYPE_IE);
	if(!g_config.m_sBrowserFirefox.empty())
		mg_printf(conn, "								<option value='%s'>Mozilla Firefox</option>\n", BROWSER_TYPE_FIREFOX);
	if(!g_config.m_sBrowserQT.empty())
		mg_printf(conn, "								<option value='%s'>QTweb</option>\n", BROWSER_TYPE_QT);
	mg_printf(conn, "							</select></td>\n");
	mg_printf(conn, "						</tr><tr>\n");
	mg_printf(conn, "							<td>Rows:<input type='text' size='4' name='rows' value='1'></td>\n");
	mg_printf(conn, "							<td>Cols:<input type='text' size='4' name='cols' value='1'></td>\n");
	mg_printf(conn, "							<td>Row:<input type='text' size='4' name='row' value='0'></td>\n");
	mg_printf(conn, "							<td>Col:<input type='text' size='4' name='col' value='0'></td>\n");
	mg_printf(conn, "							<td><button type='submit' value='Start Browser'>Start Browser</button></td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "				<form action='/restore_browser' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Ripristina Browser'>Ripristina Browser</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>AVVIA LA MODALITA' FREESTANDING </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/anywall/start_fs' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Start Freestanding'>Start Freestanding</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>AVVIA LA MODALITA' DESKTOP </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_desktop' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Start Desktop'>Start Desktop</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> INFO: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<table>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Unitinfo'>Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/commandinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Moduleinfo'>Commands</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/info' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Info'>Info</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<input type='hidden' name='result' value='json'>\n");
	mg_printf(conn, "							<button type='submit' value='JSON Unitinfo'>JSON Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> REPEATERS: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/repeater_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Repeaters'>Gestione Repeaters</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> UNITINFO NOTIFIERS: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/notifier_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Unitinfo Notifiers'>Gestione Unitinfo Notifiers</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> DESKTOP SENDER: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/desktop_sender_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Desktop Sender'>Gestione Desktop Sender</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> PREVIEW: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/preview' method='get' target='_blank'>\n");
	mg_printf(conn, "					<button type='submit' value='Preview'>Preview</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> AMMINISTRAZIONE: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/admin' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Admin'>Admin</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> CONFIGURAZIONI: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<iframe name='frame_config' id='frame_config' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='configMgr.php' style='background-color:#transparent' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

#ifdef PBLICENSE_LIB
void CQuadManager::ShowLicenseAlert()
{
	if(!g_config.m_bShowLicenseAlert)
		return;
	if((g_config.m_iLicenseStatus==LICENSE_STATUS_PRE_EXPIRE)||(g_config.m_iLicenseStatus==LICENSE_STATUS_EXPIRED)){
		std::string sXviewerEXE = g_config.m_sHomeDir + string(BIN_SUBDIR) + string(EXE_XVIEWER);	
		std::string sCommandLine, sParams;

		//img 600x70
//		sXviewerEXE += std::string(" -nohash -sta -n -b -e -time 15"); 
		sParams = std::string("-sta -n -b -e -time 15"); 
		int w = m_nScreenWidth / 3.2; //1920 / 600 = 3.2
		int h = (w * 70) / 600.0; 
		int x = g_config.m_nOffsetX + m_nScreenWidth - w - 20;
		int y = g_config.m_nOffsetY + m_nScreenHeight - h - 20;
		sParams += std::string(" -w ") + CStringUtil::to_string(w);   
		sParams += std::string(" -h ") + CStringUtil::to_string(h);   
		sParams += std::string(" -x ") + CStringUtil::to_string(x);   
		sParams += std::string(" -y ") + CStringUtil::to_string(y); 
		if(g_config.m_iLicenseStatus==LICENSE_STATUS_PRE_EXPIRE)
			sParams += std::string(" -s ") + g_config.m_sHomeDir + string(IMG_DIR) + string("expiring_license.bmp");   
		else
			sParams += std::string(" -s ") + g_config.m_sHomeDir + string(IMG_DIR) + string("expired_license.bmp");   
//		sXviewerEXE += std::string(" >nul 2>&1");   

		CMDLINE_INIT(g_config.m_iCmdLineType);
		char enc[2048];
		memset(enc, 0x00, sizeof(enc));
		CMDLINE_HASH(sParams.c_str(), enc);

		sCommandLine = sXviewerEXE + string(" ") + string(enc);
		g_logger.Log(ENG_LOG_DEBUG, "ShowLicenseAlert: %s", sCommandLine.c_str());

		PROCESS_INFORMATION ProcInfo;
		STARTUPINFO StartUpInfo;
		memset(&StartUpInfo,0,sizeof(StartUpInfo));
		memset(&ProcInfo,0,sizeof(ProcInfo));
		StartUpInfo.cb = sizeof(STARTUPINFO);
		StartUpInfo.dwFlags = NORMAL_PRIORITY_CLASS;
		BOOL okprocess=CreateProcess(NULL, 
			(LPTSTR)LPCTSTR(sCommandLine.c_str()), 
			NULL, 
			NULL, 
			FALSE, 
			DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP, 
			NULL, 
			NULL, 
			&(StartUpInfo), 
			&(ProcInfo));
		if (!okprocess)
		{
			Log(ENG_LOG_WARNING, "Esecuzione di [%s] fallita", sXviewerEXE.c_str());
		}else{
			Log(ENG_LOG_VERBOSE, "Esecuzione di [%s] ok", sXviewerEXE.c_str());
		}
	}
}
void CQuadManager::VerifyLicense()
{
	int ver=-1;
	if(LICENSE_GET_VERSION(&ver))
		g_config.m_iLicenseVersion = ver;
	bool verified = false;
	if(ver == 1)
		verified = LICENSE_IS_VERIFIED(APPLICATION_CODE);
	else if(ver == 2)
		verified = LICENSE_IS_VERIFIED_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str());
	g_logger.Log(ENG_LOG_DEBUG, "License %sverified (version %d)",verified?"":"NOT ", ver);
	if(verified)
	{
		g_config.m_bLicenseVerified=true;
		char date[256];
		memset(date, 0x00, sizeof(date));
		LICENSE_GET_EXPIRATION_DATE(date);
		g_config.m_sLicenseExpireDate = std::string(date);
		g_config.m_iLicenseStatus=LICENSE_STATUS_VALID;
		if( LICENSE_HAS_EXPIRATION_DATE() ){
			std::tm tm1 = {0};
			sscanf_s(g_config.m_sLicenseExpireDate.c_str(), "%2d/%2d/%4d", &tm1.tm_mday, &tm1.tm_mon, &tm1.tm_year);
			tm1.tm_year -= 1900; // Year since 1900
			tm1.tm_mon -= 1;     // 0-11

			time_t expire_time = mktime(&tm1);
			time_t pre_exire_time = expire_time - LICENSE_PRE_EXPIRE_LIMIT; 
			time_t now = time(NULL);
			if(now > pre_exire_time){
				g_logger.Log(ENG_LOG_NOTICE, "La licenza sta per scadere [data_scadenza=%s] ", g_config.m_sLicenseExpireDate.c_str());
				g_config.m_sLicenseStatusMsg = std::string("Sta per terminare il periodo di valutazione. Data scadenza: ")+g_config.m_sLicenseExpireDate;
				g_config.m_iLicenseStatus=LICENSE_STATUS_PRE_EXPIRE;
			}else{
				g_config.m_sLicenseStatusMsg = std::string("Prodotto registrato con periodo di valutazione. Data scadenza: ")+g_config.m_sLicenseExpireDate;
			}
		}else
			g_config.m_sLicenseStatusMsg = std::string("Prodotto registrato correttamente. Data scadenza: ")+g_config.m_sLicenseExpireDate;
	}
	else
	{
		g_config.m_bLicenseVerified=false;
		if(LICENSE_IS_VALID() == false){
			g_config.m_sLicenseStatusMsg = std::string("Codice attivazione non valido.");
			g_config.m_iLicenseStatus=LICENSE_STATUS_VOID;
		}
		else if(LICENSE_VERIFY_APPLICATION(APPLICATION_CODE) == false){
			g_config.m_sLicenseStatusMsg = std::string("Codice attivazione non valido. Rilasciato per altra applicazione");
			g_config.m_iLicenseStatus=LICENSE_STATUS_VOID;
		}
		else if(LICENSE_VERIFY_HARDWARE() == false){
			g_config.m_sLicenseStatusMsg = std::string("Codice attivazione non valido. Rilasciato per altro PC");
			g_config.m_iLicenseStatus=LICENSE_STATUS_VOID;
		}
		else if((ver == 2)&&(LICENSE_VERIFY_SOFTWARE(g_config.m_sLicensePrivateData.c_str()) == false)){
			g_config.m_sLicenseStatusMsg = std::string("Codice attivazione non valido. Rilasciato per altra istanza");
			g_config.m_iLicenseStatus=LICENSE_STATUS_VOID;
		}
		else if(LICENSE_VERIFY_EXPIRATION_DATE() == false){
			char date[256];
			memset(date, 0x00, sizeof(date));
			LICENSE_GET_EXPIRATION_DATE(date);
			g_config.m_sLicenseExpireDate = std::string(date);
			g_config.m_sLicenseStatusMsg = std::string("Periodo di valutazione terminato. Data scadenza: ")+g_config.m_sLicenseExpireDate;
			g_config.m_iLicenseStatus=LICENSE_STATUS_EXPIRED;
		}else{
			g_config.m_sLicenseStatusMsg = std::string("Codice attivazione non valido.");
			g_config.m_iLicenseStatus=LICENSE_STATUS_VOID;
		}
	}
}

void CQuadManager::web_manage_update_license_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	bool bSaveParams=false;
	std::string sValue = "";
	string sDataScadenza;
	string sPwd;

	std::string method(request_info->request_method);
	std::string postdata="";
	if (method == "POST") {
		try{
			//reading the post data that comes in
			int bytes = 0;
			char buffer[1000];
			while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
				postdata = postdata.append(buffer, bytes);
				if(postdata.length()>999){
					postdata = std::string("");
				}
			}
			if ( !postdata.empty()) {
				//trim trailing spaces
				postdata.erase(postdata.find_last_not_of("\n\r\t")+1);
			}
		}catch(...)
		{
			postdata = std::string("");
		}
	}

	sValue = web_get_param_post(request_info, postdata.c_str(), "license");
	if ( !sValue.empty() ){
		bool loaded=LICENSE_LOAD_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), sValue.c_str());
		if(loaded){
			g_logger.Log(ENG_LOG_TRACE, "codice attivazione letto correttamente");
			g_config.m_bLicenseValid=true;
			VerifyLicense();
			g_logger.Log(ENG_LOG_TRACE, "%s", g_config.m_sLicenseStatusMsg.c_str());
			if(!g_config.SetConfigString(CFG_LICENSE, sValue.c_str(), true)){
				g_logger.Log(ENG_LOG_NOTICE, "fallito il salvataggio del parametro [activationCode=%s] ", sValue.c_str());
				web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [activationCode]");
				return;
			}
			g_config.m_sLicense=sValue;
			web_show_xml_cmd_response(conn, "update_license", "1", "Codice attivazione aggiornato");
			return;
		}
		else
		{
			g_logger.Log(ENG_LOG_TRACE, "Lettura codice attivazione FALLITO: non valido");
			//ripristino la licenza attuale
			if(g_config.m_iLicenseVersion == 2)
				LICENSE_LOAD_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), g_config.m_sLicense.c_str());
			else
				LICENSE_LOAD(APPLICATION_CODE, g_config.m_sLicense.c_str());
			web_show_xml_cmd_response(conn, "update_license", "0", "Aggiornamento codice attivazione FALLITO");
			return;
		}
	}


	sValue = web_get_param_post(request_info, postdata.c_str(), "data_scadenza");
	if ( sValue.empty() ){
		g_logger.Log(ENG_LOG_NOTICE, "Necessario inserire una data di scadenza");
		web_show_xml_cmd_response(conn, "update_license", "0", "Necessario inserire una data di scadenza");
		return;
	}
	std::tm tm1 = {0};
	sscanf_s(sValue.c_str(), "%2d/%2d/%4d", &tm1.tm_mday, &tm1.tm_mon, &tm1.tm_year);
	tm1.tm_year -= 1900; // Year since 1900
	tm1.tm_mon -= 1;     // 0-11

	time_t expire_time = mktime(&tm1);
	if(expire_time <= 0){
		g_logger.Log(ENG_LOG_NOTICE, "Data di scadenza non valida [data_scadenza=%s] ", sValue.c_str());
		web_show_xml_cmd_response(conn, "update_license", "0", "Data di scadenza non valida");
		return;
	}
	sDataScadenza = sValue;

	sValue = web_get_param_post(request_info, postdata.c_str(), "pwd");
	if ( sValue.empty() ){
		g_logger.Log(ENG_LOG_NOTICE, "Necessario inserire una password");
		web_show_xml_cmd_response(conn, "update_license", "0", "Necessario inserire una password");
		return;
	}
	sPwd = sValue;

	char lic[256];
	memset(lic, 0x00, sizeof(lic));
	bool created=LICENSE_CREATE_CUSTOM_LICENSE_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), sDataScadenza.c_str(), sPwd.c_str(), lic);
	if(created){
		g_logger.Log(ENG_LOG_NOTICE, "Codice attivazione creato correttamente");
		g_config.m_bLicenseValid = true;
	}
	else
	{
		g_logger.Log(ENG_LOG_NOTICE, "Creazione codice attivazione FALLITO");
		//ripristino la licenza attuale
		if(g_config.m_iLicenseVersion == 2)
			LICENSE_LOAD_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), g_config.m_sLicense.c_str());
		else
			LICENSE_LOAD(APPLICATION_CODE, g_config.m_sLicense.c_str());
		web_show_xml_cmd_response(conn, "update_license", "0", "Creazione codice attivazione FALLITO");
		return;
	}

	VerifyLicense();

	g_logger.Log(ENG_LOG_NOTICE, "%s", g_config.m_sLicenseStatusMsg.c_str());
	if(!g_config.SetConfigString(CFG_LICENSE, lic, true)){
		g_logger.Log(ENG_LOG_NOTICE, "fallito il salvataggio del parametro [activationCode=%s] ", lic);
		web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [activationCode]");
		return;
	}
	g_config.m_sLicense=std::string(lic);

	web_show_xml_cmd_response(conn, "update_license", "1", "Codice attivazione aggiornato");
	return;
}

void CQuadManager::web_manage_license_request(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>Aggiornamento registrazione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='0'>\n");
	mg_printf(conn, "		<tr><td colspan=2>Amministrazione registrazione prodotto (ver. %s)</td></tr>\n", m_sAgentVersion.c_str());
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='left'>\n");
	mg_printf(conn, "				<form action='/' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='HomePage'>HomePage</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "			<td>&nbsp;</td>\n");
	mg_printf(conn, "		</tr>\n");
	if(g_config.m_bLicenseValid){
		if(g_config.m_bLicenseVerified){
			mg_printf(conn, "		<tr>\n");
			mg_printf(conn, "			<td colspan=2> %s </td>\n", g_config.m_sLicenseStatusMsg.c_str());
			mg_printf(conn, "		</tr>\n");
		}else{
			mg_printf(conn, "		<tr>\n");
			mg_printf(conn, "			<td colspan=2> %s </td>\n", g_config.m_sLicenseStatusMsg.c_str());
			mg_printf(conn, "		</tr>\n");
		}
	}else{
		mg_printf(conn, "		<tr>\n");
		mg_printf(conn, "			<td> PRODOTTO NON ATTIVO </td>\n");
		mg_printf(conn, "			<td>&nbsp;</td>\n");
		mg_printf(conn, "		</tr>\n");
	}

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2' align='left' valign='middle' >\n");
	mg_printf(conn, "				<form action='/setparam' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					Avvisa quando sta per scadere:<select name='showLicenseAlerts' id='showLicenseAlerts'>\n");
	mg_printf(conn, "						<option value='1' %s>S&igrave;</option>\n", (g_config.m_bShowLicenseAlert?"selected":""));
	mg_printf(conn, "						<option value='0' %s>No</option>\n", (g_config.m_bShowLicenseAlert?"":"selected"));
	mg_printf(conn, "					</select>\n");
	mg_printf(conn, "					<button type='submit' value='Cambia'>Cambia</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr><td colspan=2>AGGIORNAMENTO ATTIVAZIONE</td></tr>\n");
	mg_printf(conn, "		<form action='/update_license' method='post' target='frame_risultato'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> versione:</td>\n");
	mg_printf(conn, "			<td>%d</td>\n", g_config.m_iLicenseVersion);
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> product key:</td>\n");
	mg_printf(conn, "			<td>%s</td>\n", g_config.m_sProductKey.c_str());
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> codice attivazione:</td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<INPUT type=text size=60 name=license value=''>\n" );
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<button type='submit' value='Aggiorna'>Aggiorna</button>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		</form>\n");



	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");


	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

void CQuadManager::web_manage_license_create_request(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");

	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>Aggiornamento registrazione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");

	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='0'>\n");
	mg_printf(conn, "		<tr><td colspan=2>Amministrazione registrazione prodotto (ver. %s)</td></tr>\n", m_sAgentVersion.c_str());
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='left'>\n");
	mg_printf(conn, "				<form action='/' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='HomePage'>HomePage</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "			<td>&nbsp;</td>\n");
	mg_printf(conn, "		</tr>\n");
	if(g_config.m_bLicenseValid){
		if(g_config.m_bLicenseVerified){
			mg_printf(conn, "		<tr>\n");
			mg_printf(conn, "			<td colspan=2> %s </td>\n", g_config.m_sLicenseStatusMsg.c_str());
			mg_printf(conn, "		</tr>\n");
		}else{
			mg_printf(conn, "		<tr>\n");
			mg_printf(conn, "			<td colspan=2> %s </td>\n", g_config.m_sLicenseStatusMsg.c_str());
			mg_printf(conn, "		</tr>\n");
		}
	}else{
		mg_printf(conn, "		<tr>\n");
		mg_printf(conn, "			<td> PRODOTTO NON ATTIVO </td>\n");
		mg_printf(conn, "			<td>&nbsp;</td>\n");
		mg_printf(conn, "		</tr>\n");
	}


	mg_printf(conn, "		<tr><td colspan=2>AGGIORNAMENTO ATTIVAZIONE</td></tr>\n");
	mg_printf(conn, "		<form action='/update_license' method='post' target='frame_risultato'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> product key:</td>\n");
	mg_printf(conn, "			<td>%s</td>\n", g_config.m_sProductKey.c_str());
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> codice attivazione:</td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<INPUT type=text size=60 name=license value=''>\n" );
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<button type='submit' value='Aggiorna'>Aggiorna</button>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		</form>\n");


	mg_printf(conn, "		<tr><td colspan=2>CREAZIONE CODICE ATTIVAZIONE</td></tr>\n");
	mg_printf(conn, "		<form action='/update_license' method='post' target='frame_risultato'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> data scadenza (DD/MM/YYYY):</td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<INPUT type=text name=data_scadenza value=''>\n" );
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> password:</td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<INPUT type=password name=pwd value=''>\n" );
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<button type='submit' value='Crea'>Crea</button>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		</form>\n");

	mg_printf(conn, "		<form action='/delete_license' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>ELIMINA LICENZA</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>\n");
	mg_printf(conn, "				<button type='submit' value='Elimina Licenza'>Elimina Licenza</button>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		</form>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");


	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

void CQuadManager::web_manage_delete_license_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	g_config.m_sLicense=std::string("");
	LICENSE_LOAD_VER2(APPLICATION_CODE, g_config.m_sLicensePrivateData.c_str(), g_config.m_sLicense.c_str());

	VerifyLicense();

	g_logger.Log(ENG_LOG_NOTICE, "%s", g_config.m_sLicenseStatusMsg.c_str());
	if(!g_config.SetConfigString(CFG_LICENSE, g_config.m_sLicense.c_str(), true)){
		g_logger.Log(ENG_LOG_NOTICE, "fallito il salvataggio del parametro [activationCode=%s] ", g_config.m_sLicense.c_str());
		web_show_xml_cmd_response(conn, "setparam", "0", "fallito il salvataggio del parametro [activationCode]");
		return;
	}

	web_show_xml_cmd_response(conn, "delete_license", "1", "Codice attivazione eliminato");
	return;
}

#endif //PBLICENSE_LIB

void CQuadManager::web_manage_viewer_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
	string sViewer_id;
	int nViewerId;
	if(request_info->query_string)
	{
		try{
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di viewer senza il parametro 'viewer_id'");
				web_redirect_to(conn, "/", NULL);
//				web_show_xml_cmd_response(conn, "viewer", "0", "Specificare viewer_id");
				return;
			}
			nViewerId = atoi(sViewer_id.c_str());
			
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_viewer_request");
			web_redirect_to(conn, "/", NULL);
//			web_show_xml_cmd_response(conn, "viewer", "0", "Errore in <viewer>");
			return;
		}
		try
		{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
			if (nViewerId >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di viewer per 'viewer_id' inesistente: %d", nViewerId);
				web_redirect_to(conn, "/", NULL);
//				web_show_xml_cmd_response(conn, "viewer", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
			mg_printf(conn, "%s", "Content-Type: text/html\r\n");
			mg_printf(conn, "%s", "Cache: no-cache\r\n");
			if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
				mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
			}
			mg_printf(conn, "\r\n");
			mg_printf(conn, "<!doctype html>\n");
			mg_printf(conn, "<html>\n");
			mg_printf(conn, "<head>\n");
			mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
			mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
			mg_printf(conn, "<title>\nGestione Viewer %d del Display Node %s</title>\n", nViewerId, g_config.m_sQuadAddress.c_str());
			mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
			mg_printf(conn, "</head>\n");
			mg_printf(conn, "<body class='thebody'>\n");

			mg_printf(conn, "<table width='100%%'>\n");		
//			mg_printf(conn, "<table border='0' width='100%%' cellpadding='5' cellspacing='5'>\n");
			mg_printf(conn, "	<tr>\n");
			mg_printf(conn, "		<td colspan='1' align='left'>\n");
			mg_printf(conn, "			<form action='/' method='get'>\n");
			mg_printf(conn, "				<button type='submit' value='HomePage'>HomePage</button>\n");
			mg_printf(conn, "			</form>\n");
			mg_printf(conn, "		</td>\n");
			mg_printf(conn, "		<td colspan='1' width='100%%' nowrap>Viewer %d (ver. %s)</td>\n", nViewerId, m_sAgentVersion.c_str());
			if(s){
				mg_printf(conn, "		<td colspan='1' align='right' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
				mg_printf(conn, "		<td colspan='1' align='center'>\n");
				mg_printf(conn, "			<form action='/logout' method='get'>\n");
				mg_printf(conn, "				<input type='hidden' name='next' value='/'>\n");
				mg_printf(conn, "				<button type='submit' value='Logout'>Logout</button>\n");
				mg_printf(conn, "			</form>\n");
				mg_printf(conn, "		</td>\n");
			}
			mg_printf(conn, "	</tr>\n");
			mg_printf(conn, "</table>\n");

			mg_printf(conn, "<table>\n");		
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "	<th>codec</th>\n");
			mg_printf(conn, "	<th>c_tel</th>\n");
			mg_printf(conn, "	<th colspan='3'>&nbsp;</th>\n");
			mg_printf(conn, "	<th>label</th>\n");
			mg_printf(conn, "	<th>&nbsp;</th>\n");
			mg_printf(conn, "</tr>\n");

			if (m_pViewerArray[nViewerId]->IsRolling()){
				mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<form action='/disconnect' method='get' target='frame_risultato'>\n");
				mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
				mg_printf(conn, "<td><b>Rolling</b></td>\n");
				mg_printf(conn, "<td colspan='3'>%s</td>\n", m_pViewerArray[nViewerId]->GetRollingUrl().c_str());
				mg_printf(conn, "<td colspan='7'>%s</td>\n", m_pViewerArray[nViewerId]->PrintExtraInfo().c_str());
				mg_printf(conn, "<td align'center'><button type='submit' value='Ferma'>Ferma</button></td>\n");
				mg_printf(conn, "</form>");
				mg_printf(conn, "</tr>\n");
			}

			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_MP4);
			mg_printf(conn, "<td ><select name='codec' id='codec'>\n");
			mg_printf(conn, "	<option value='%s' %s>%s</option>\n", CODEC_MP4, ((m_pViewerArray[nViewerId]->GetCodec()==CODEC_MP4)?"selected":""), CODEC_MP4);
			mg_printf(conn, "	<option value='%s' %s>%s</option>\n", CODEC_H264, ((m_pViewerArray[nViewerId]->GetCodec()==CODEC_H264)?"selected":""), CODEC_H264);
			mg_printf(conn, "	<option value='%s' %s>%s</option>\n", CODEC_H265, ((m_pViewerArray[nViewerId]->GetCodec()==CODEC_H265)?"selected":""), CODEC_H265);
			mg_printf(conn, "	<option value='%s' %s>%s</option>\n", CODEC_MJPEG_RTSP, ((m_pViewerArray[nViewerId]->GetCodec()==CODEC_MJPEG_RTSP)?"selected":""), CODEC_MJPEG_RTSP);
			mg_printf(conn, "</select></td>\n");
			if ((m_pViewerArray[nViewerId]->GetCodec() == CODEC_MP4)||
				(m_pViewerArray[nViewerId]->GetCodec() == CODEC_H264)||
				(m_pViewerArray[nViewerId]->GetCodec() == CODEC_H265)||
				(m_pViewerArray[nViewerId]->GetCodec() == CODEC_MJPEG_RTSP)){
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
				mg_printf(conn, "<td colspan='3'>rtsp_url:<input type='text' size='70' name='rtsp_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetRtspUrl().c_str());
				mg_printf(conn, "<td><input type='text' size='40' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->PrintLabel().c_str());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value=''></td>\n");
				mg_printf(conn, "<td colspan='3'>rtsp_url:<input type='text' size='70' name='rtsp_url' value=''></td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value=''></td>\n");
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</form>");
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "	<td>&nbsp;</td>");
			mg_printf(conn, "	<td><b>tip:</b></td>");
			mg_printf(conn, "	<td colspan='5'><b>local files need a syntax  \"file:///&lt;file_path&gt;\"</b></td>");
			mg_printf(conn, "</tr>\n");







/*

			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_MP4);
			mg_printf(conn, "<td><b>%s</b></td>", CODEC_MP4);
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_MP4){
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
				mg_printf(conn, "<td colspan='3'>rtsp_url:<input type='text' size='70' name='rtsp_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetRtspUrl().c_str());
				mg_printf(conn, "<td><input type='text' size='40' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='4' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='4' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='4' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='4' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value=''></td>\n");
				mg_printf(conn, "<td colspan='3'>rtsp_url:<input type='text' size='70' name='rtsp_url' value=''></td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value=''></td>\n");
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='4' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='4' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='4' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='4' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</form>");
			mg_printf(conn, "</tr>\n");
				
				
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_H264);
			mg_printf(conn, "<td><b>%s</b></td>", CODEC_H264);
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_H264){
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
				mg_printf(conn, "<td colspan='3'>rtsp_url:<input type='text' size='70' name='rtsp_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetRtspUrl().c_str());
				mg_printf(conn, "<td><input type='text' size='40' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='4' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='4' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='4' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='4' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value=''></td>\n");
				mg_printf(conn, "<td colspan='3'>rtsp_url:<input type='text' size='70' name='rtsp_url' value=''></td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value=''></td>\n");
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='4' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='4' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='4' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='4' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</form>");
			mg_printf(conn, "</tr>\n");
				
				
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_H265);
			mg_printf(conn, "<td><b>%s</b></td>", CODEC_H265);
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_H265){
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
				mg_printf(conn, "<td colspan='3'>rtsp_url:<input type='text' size='70' name='rtsp_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetRtspUrl().c_str());
				mg_printf(conn, "<td><input type='text' size='40' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='4' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='4' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='4' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='4' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value=''></td>\n");
				mg_printf(conn, "<td colspan='3'>rtsp_url:<input type='text' size='70' name='rtsp_url' value=''></td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value=''></td>\n");
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='4' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='4' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='4' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='4' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</form>");
			mg_printf(conn, "</tr>\n");
				
				
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_MJPEG_RTSP);
			mg_printf(conn, "<td><b>%s</b></td>",CODEC_MJPEG_RTSP);
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_MJPEG_RTSP){
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
				mg_printf(conn, "<td colspan='3'>rtsp_url:<input type='text' size='70' name='rtsp_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetRtspUrl().c_str());
				mg_printf(conn, "<td><input type='text' size='40' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='4' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='4' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='4' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='4' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value=''></td>\n");
				mg_printf(conn, "<td colspan='3'>rtsp_url:<input type='text' size='70' name='rtsp_url' value=''></td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value=''></td>\n");
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='4' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='4' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='4' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='4' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");

*/
							
			mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>");
				mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
				mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_UDP_MULTICAST);
				mg_printf(conn, "<td><b>flusso UDP multicast </b></td>");
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_UDP_MULTICAST){
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
				mg_printf(conn, "<td>videoaddr:<input type='text' size='20' name='videoaddr' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetVideoAddr().c_str());
				mg_printf(conn, "<td>videoport:<input type='text' size='8' name='videoport' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetVideoPort());
				mg_printf(conn, "<td>&nbsp;</td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value=''></td>\n");
				mg_printf(conn, "<td>videoaddr:<input type='text' size='20' name='videoaddr' value=''></td>\n");
				mg_printf(conn, "<td>videoport:<input type='text' size='8' name='videoport' value=''></td>\n");
				mg_printf(conn, "<td>&nbsp;</td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value=''></td>\n");
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");


			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_RTP_URL);
			mg_printf(conn, "<td ><select name='media' id='media'>\n");
			mg_printf(conn, "	<option value='unicast' %s>%s unicast</option>\n", ((m_pViewerArray[nViewerId]->GetMediaType()=="unicast")?"selected":""), CODEC_RTP_URL);
			mg_printf(conn, "	<option value='multicast' %s>%s multicast</option>\n", ((m_pViewerArray[nViewerId]->GetMediaType()=="multicast")?"selected":""), CODEC_RTP_URL);
			mg_printf(conn, "</select></td>\n");
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_RTP_URL){
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
				mg_printf(conn, "<td colspan='2'>live_url:<input type='text' size='70' name='live_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetRtspUrl().c_str());
				mg_printf(conn, "<td>&nbsp;</td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value=''></td>\n");
				mg_printf(conn, "<td colspan='2'>live_url:<input type='text' size='70' name='live_url' value=''></td>\n");
				mg_printf(conn, "<td>&nbsp;</td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value=''></td>\n");
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</form>");
			mg_printf(conn, "</tr>\n");

			mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='c_tel' value='-1'>\n");
			mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_WEB_URL);
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td><b>%s</b></td>", CODEC_WEB_URL);
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_WEB_URL){
				mg_printf(conn, "<td colspan='4'>url:<input type='text' size='70' name='url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetBrowserUrl().c_str());
				mg_printf(conn, "<td>refresh :<input type='text' size='1' style='width:10px;' name='refresh' value='%d'> sec.</td>\n", m_pViewerArray[nViewerId]->GetBrowserRefreshrate());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td colspan='4'>url:<input type='text' size='70' name='url' value=''></td>\n");
				mg_printf(conn, "<td>refresh :<input type='text' size='1' style='width:10px;' name='refresh' value=''> sec.</td>\n");
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td>&nbsp;</td>");
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_WEB_URL){
				mg_printf(conn, "<td colspan='5'>postdata:<input type='text' size='120' name='postdata' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetBrowserPostdataRaw().c_str());
			}else{
				mg_printf(conn, "<td colspan='5'>postdata:<input type='text' size='120' name='postdata' value=''></td>\n");
			}
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "</form>\n");


			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='c_tel' value='-1'>\n");
			mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_WEB_IMG);
			mg_printf(conn, "<td><b>%s</b></td>", CODEC_WEB_IMG);
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_WEB_IMG){
				mg_printf(conn, "<td colspan='4'>url:<input type='text' size='70' name='url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetBrowserUrl().c_str());
				mg_printf(conn, "<td>refresh :<input type='text' size='1' style='width:10px;' name='refresh' value='%d'> sec.</td>\n", m_pViewerArray[nViewerId]->GetBrowserRefreshrate());
			}else{
				mg_printf(conn, "<td colspan='4'>url:<input type='text' size='70' name='url' value=''></td>\n");
				mg_printf(conn, "<td>refresh :<input type='text' size='1' style='width:10px;' name='refresh' value=''> sec.</td>\n");
			}
			mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");

			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "	<td>Legacy streams</th>\n");
			mg_printf(conn, "</tr>\n");


			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_JPG);
			mg_printf(conn, "<td><b>%s</b></td>", CODEC_JPG);
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_JPG){
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
				mg_printf(conn, "<td colspan='3'>jpg_url:<input type='text' size='70' name='jpg_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetJpgUrl().c_str());
				mg_printf(conn, "<td><input type='text' size='40' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value=''></td>\n");
				mg_printf(conn, "<td colspan='3'>jpg_url:<input type='text' size='70' name='jpg_url' value=''></td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value=''></td>\n");	
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");
				
				
			mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>");
				mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
				mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_MP1);
				mg_printf(conn, "<td><b>%s multicast </b></td>", CODEC_MP1);
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_MP1){
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
				mg_printf(conn, "<td>videoaddr:<input type='text' size='20' name='videoaddr' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetVideoAddr().c_str());
				mg_printf(conn, "<td>videoport:<input type='text' size='8' name='videoport' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetVideoPort());
				mg_printf(conn, "<td>&nbsp;</td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value=''></td>\n");
				mg_printf(conn, "<td>videoaddr:<input type='text' size='20' name='videoaddr' value=''></td>\n");
				mg_printf(conn, "<td>videoport:<input type='text' size='8' name='videoport' value=''></td>\n");
				mg_printf(conn, "<td>&nbsp;</td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value=''></td>\n");
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");
				
				
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_MP1);
			mg_printf(conn, "<input type='hidden' name='media' value='unicast'>\n");
			mg_printf(conn, "<td><b>%s unicast </b></td>\n", CODEC_MP1);
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_MP1){
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
				mg_printf(conn, "<td colspan='3'>tunnel_url:<input type='text' size='70' name='tunnel_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetTunnelUrl().c_str());
				mg_printf(conn, "<td><input type='text' size='40' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value=''></td>\n");
				mg_printf(conn, "<td colspan='3'>tunnel_url:<input type='text' size='70' name='tunnel_url' value=''></td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value=''></td>\n");
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");

				
				
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_MP4CS);
			mg_printf(conn, "<td><b>%s multicast </b></td>", CODEC_MP4CS);
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_MP4CS){
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
				mg_printf(conn, "<td>videoaddr:<input type='text' size='20' name='videoaddr' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetVideoAddr().c_str());
				mg_printf(conn, "<td>videoport:<input type='text' size='8' name='videoport' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetVideoPort());
				mg_printf(conn, "<td>&nbsp;</td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value=''></td>\n");
				mg_printf(conn, "<td>videoaddr:<input type='text' size='20' name='videoaddr' value=''></td>\n");
				mg_printf(conn, "<td>videoport:<input type='text' size='8' name='videoport' value=''></td>\n");
				mg_printf(conn, "<td>&nbsp;</td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value=''></td>\n");
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");
				
				
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/connect' method='get' target='frame_risultato'>");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='codec' value='%s'>\n", CODEC_MP4CS);
			mg_printf(conn, "<input type='hidden' name='media' value='unicast'>\n");
			mg_printf(conn, "<td><b>%s unicast </b></td>\n", CODEC_MP4CS);
			if (m_pViewerArray[nViewerId]->GetCodec() == CODEC_MP4CS){
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
				mg_printf(conn, "<td colspan='3'>tunnel_url:<input type='text' size='70' name='tunnel_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetTunnelUrl().c_str());
				mg_printf(conn, "<td><input type='text' size='40' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			}else{
				mg_printf(conn, "<td><input type='text' size='6' name='c_tel' value=''></td>\n");
				mg_printf(conn, "<td colspan='3'>tunnel_url:<input type='text' size='70' name='tunnel_url' value=''></td>\n");
				mg_printf(conn, "<td><input type='text' size='40' name='label' value=''></td>\n");
				mg_printf(conn, "<td><button type='submit' value='Avvia'>Avvia</button><td>\n");
				mg_printf(conn, "<td>Rows:<input type='text' size='1' style='width:10px;' name='rows' value='1'></td>\n");
				mg_printf(conn, "<td>Cols:<input type='text' size='1' style='width:10px;' name='cols' value='1'></td>\n");
				mg_printf(conn, "<td>Row:<input type='text' size='1' style='width:10px;' name='row' value='0'></td>\n");
				mg_printf(conn, "<td>Col:<input type='text' size='1' style='width:10px;' name='col' value='0'></td>\n");
			}
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");




			mg_printf(conn, "</table>\n");

			mg_printf(conn, "<br><hr><br>\n");

			mg_printf(conn, "<table>\n");
			
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/start_clock' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<td>Avvia Orologio</td><td colspan='2' align'center'><button type='submit' value='Ferma'>Avvia</button></td>\n");
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");			

			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/disconnect' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<td>Ferma il flusso video</td><td colspan='2' align'center'><button type='submit' value='Ferma'>Ferma</button></td>\n");
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");
				
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/zoom' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<td>Fattore di zoom:</td>\n");
//			mg_printf(conn, "<td><input type='text' size='2' name='factor' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetZoomFactor());

			mg_printf(conn, "<td ><select name='factor' id='factor'>\n");
			mg_printf(conn, "	<option value='1' %s>1x</option>\n", ((m_pViewerArray[nViewerId]->GetZoomFactor()<=1)?"selected":""));
			mg_printf(conn, "	<option value='2' %s>2x</option>\n", ((m_pViewerArray[nViewerId]->GetZoomFactor()==2)?"selected":""));
			mg_printf(conn, "	<option value='3' %s>3x</option>\n", ((m_pViewerArray[nViewerId]->GetZoomFactor()==3)?"selected":""));
			mg_printf(conn, "	<option value='4' %s>4x</option>\n", ((m_pViewerArray[nViewerId]->GetZoomFactor()==4)?"selected":""));
			mg_printf(conn, "</select></td>\n");
			mg_printf(conn, "<td><button type='submit' value='Zoom'>Zoom</button></td>\n");
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");

			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/magnify' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<td>Image magnification:</td>\n");
			mg_printf(conn, "<td  colspan='1'>Grid Rows:<input type='text' size='4' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
			mg_printf(conn, "<td  colspan='1'>Grid Cols:<input type='text' size='4' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
			mg_printf(conn, "<td  colspan='1'>Row:<input type='text' size='4' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
			mg_printf(conn, "<td  colspan='1'>Col:<input type='text' size='4' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			mg_printf(conn, "<td><button type='submit' value='Magnify'>Magnify</button></td>\n");
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");

		
		
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/setlabel' method='get' target='frame_risultato' enctype='application/x-www-form-urlencoded'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<td>Nuova label:</td><td  colspan='2'><input type='text' size='70' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->PrintLabel().c_str());
			mg_printf(conn, "<td  colspan='2'>label2:<input type='text' size='70' name='label2' value='%s'></td>\n", m_pViewerArray[nViewerId]->PrintLabel2().c_str());
			mg_printf(conn, "<td><button type='submit' value='SetLabel'>SetLabel</button></td>\n");
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");

			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "	<td>\n");
			mg_printf(conn, "		<form action='/viewerinfo' method='get' target='_blank'>\n");
			mg_printf(conn, "			<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "			<button type='submit' value='Viewerinfo'>Viewerinfo</button>\n");
			mg_printf(conn, "		</form>\n");
			mg_printf(conn, "	</td>\n");
			mg_printf(conn, "</tr>\n");

			mg_printf(conn, "		<tr>\n");
			mg_printf(conn, "			<td>\n");
			mg_printf(conn, "				<table width='100%%' border='0'>\n");
			mg_printf(conn, "					<tr>\n");
			mg_printf(conn, "						<td align='left' valign='middle' >\n");
			mg_printf(conn, "							<form action='/setviewerloglevel' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "								<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "								Livello di log:<select name='level' id='level'>\n");
			mg_printf(conn, "								<option value='%d' %s>Emergenza</option>\n", ENG_LOG_EMERG, ((g_config.m_nLogLevel<=ENG_LOG_EMERG)?"selected":""));
			mg_printf(conn, "								<option value='%d' %s>Alert</option>\n", ENG_LOG_ALERT, ((g_config.m_nLogLevel==ENG_LOG_ALERT)?"selected":""));
			mg_printf(conn, "								<option value='%d' %s>Critical</option>\n", ENG_LOG_CRIT, ((g_config.m_nLogLevel==ENG_LOG_CRIT)?"selected":""));
			mg_printf(conn, "								<option value='%d' %s>Error</option>\n", ENG_LOG_ERR, ((g_config.m_nLogLevel==ENG_LOG_ERR)?"selected":""));
			mg_printf(conn, "								<option value='%d' %s>Warning</option>\n", ENG_LOG_WARNING, ((g_config.m_nLogLevel==ENG_LOG_WARNING)?"selected":""));
			mg_printf(conn, "								<option value='%d' %s>Notice</option>\n", ENG_LOG_NOTICE, ((g_config.m_nLogLevel==ENG_LOG_NOTICE)?"selected":""));
			mg_printf(conn, "								<option value='%d' %s>Info</option>\n", ENG_LOG_INFO, ((g_config.m_nLogLevel==ENG_LOG_INFO)?"selected":""));
			mg_printf(conn, "								<option value='%d' %s>Debug</option>\n", ENG_LOG_DEBUG, ((g_config.m_nLogLevel==ENG_LOG_DEBUG)?"selected":""));
			mg_printf(conn, "								<option value='%d' %s>Trace</option>\n", ENG_LOG_TRACE, ((g_config.m_nLogLevel>=ENG_LOG_TRACE)?"selected":""));
			mg_printf(conn, "								<option value='%d' %s>Verbose</option>\n", ENG_LOG_VERBOSE, ((g_config.m_nLogLevel>=ENG_LOG_VERBOSE)?"selected":""));
			mg_printf(conn, "								<option value='%d' %s>Paranoic</option>\n", ENG_LOG_DEBUG_PARANOIC, ((g_config.m_nLogLevel>=ENG_LOG_DEBUG_PARANOIC)?"selected":""));
			mg_printf(conn, "								</select>\n");
			mg_printf(conn, "								<button type='submit' value='Cambia'>Cambia</button>\n");
			mg_printf(conn, "							</form>\n");
			mg_printf(conn, "						</td>\n");
			mg_printf(conn, "						<td align='left' valign='middle' >\n");
			mg_printf(conn, "							<form action='/setviewerloglevel' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "								<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "								<input type='hidden' name='level' value='%d'>\n", ENG_LOG_INFO);
			mg_printf(conn, "								<button type='submit' value='Default (info)'>Default (info)</button>\n");
			mg_printf(conn, "							</form>\n");
			mg_printf(conn, "						</td>\n");
			mg_printf(conn, "						<td align='center' valign='middle' width='0%%'>\n");
			mg_printf(conn, "							<form action='/log.php' method='get'>\n");
			mg_printf(conn, "								<button type='submit' value='Log..'>Log..</button>\n");
			mg_printf(conn, "							</form>\n");
			mg_printf(conn, "						</td>\n");
			mg_printf(conn, "					</tr>\n");
			mg_printf(conn, "				</table>\n");
			mg_printf(conn, "			</td>\n");
			mg_printf(conn, "		</tr>\n");

			mg_printf(conn, "		<tr>\n");
			mg_printf(conn, "			<td> Risposta comando: </td>\n");
			mg_printf(conn, "			<td colspan='3'>\n");
			mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
			mg_printf(conn, "			</td>\n");
			mg_printf(conn, "		</tr>\n");

			mg_printf(conn, "</table>\n");
				
			mg_printf(conn, "<br><hr>");
			mg_printf(conn, "<form action='/' method='get'>\n");
			mg_printf(conn, "	<button type='submit' value='HomePage'>HomePage</button>\n");
			mg_printf(conn, "</form>\n");
				
			mg_printf(conn, "</body>\n");
			mg_printf(conn, "</html>\n");

			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			
			
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_viewer_request");
			web_redirect_to(conn, "/", NULL);
//			web_show_xml_cmd_response(conn, "viewer", "0", "Errore in <viewer>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else{
		web_redirect_to(conn, "/", NULL);
//		web_show_xml_cmd_response(conn, "viewer", "0", "none parameter found");
	}
	return;
}

void CQuadManager::web_manage_browser_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nGestione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
/*
	mg_printf(conn, "<STYLE>\n");
	mg_printf(conn, ".thebody {\n");
	mg_printf(conn, "font-family: Verdana, Arial, Helvetica, sans-serif, Trebuchet MS; font-size: 100%%; color: #005890;\n");
	mg_printf(conn, "        scrollbar-arrow-color: #003366;\n");
	mg_printf(conn, "        scrollbar-3dlight-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-highlight-color: #D6E7FB;\n");
	mg_printf(conn, "        scrollbar-face-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-shadow-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-darkshadow-color: #696600;\n");
	mg_printf(conn, "        scrollbar-track-color:  #C3DAF9;\n");
	mg_printf(conn, "		margin:0px 0px 0px 0px;\n");
	mg_printf(conn, "		padding:0px 0px 0px 0px;\n");
	mg_printf(conn, "		background-color:#B8CEE6;\n");
	mg_printf(conn, "		opacity:70%%;\n");
	mg_printf(conn, "		vertical-align: middle; \n");
	mg_printf(conn, "		zoom:100%%;\n");
	mg_printf(conn, "		TEXT-DECORATION: none;\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</STYLE>\n");
*/
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='1'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td width='100%%' nowrap>MODALITA' BROWSER (ver. %s)</td>\n", m_sAgentVersion.c_str());
	if(s){
		mg_printf(conn, "						<td align'center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
		mg_printf(conn, "						<td align='right'>\n");
		mg_printf(conn, "							<form action='/logout' method='get'>\n");
		mg_printf(conn, "								<input type='hidden' name='next' value='/'>\n");
		mg_printf(conn, "								<button type='submit' value='Logout'>Logout</button>\n");
		mg_printf(conn, "							</form>\n");
		mg_printf(conn, "						</td>\n");
	}
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>AGGIORNA URL: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_browser' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>url:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='25' name='url' value='%s'></td>\n", m_pViewerArray[0]->GetBrowserUrl().c_str());
	mg_printf(conn, "							<td>refresh interval:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='3' name='refresh' value='%d'></td>\n", m_pViewerArray[0]->GetBrowserRefreshrate());
	mg_printf(conn, "							<td>postdata:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='25' name='postdata' value='%s'></td>\n", m_pViewerArray[0]->GetBrowserPostdata().c_str());
	mg_printf(conn, "							<td>app:</td>\n");
	mg_printf(conn, "							<td><select name='type' id='type'>\n");
	mg_printf(conn, "								<option value='' >auto</option>\n");
	if(!g_config.m_sBrowserChrome.empty())
		mg_printf(conn, "								<option value='%s'>Chrome</option>\n", BROWSER_TYPE_CHROME);
	if(!g_config.m_sBrowserIE.empty())
		mg_printf(conn, "								<option value='%s'>Internet Explorer</option>\n", BROWSER_TYPE_IE);
	if(!g_config.m_sBrowserFirefox.empty())
		mg_printf(conn, "								<option value='%s'>Mozilla Firefox</option>\n", BROWSER_TYPE_FIREFOX);
	if(!g_config.m_sBrowserQT.empty())
		mg_printf(conn, "								<option value='%s'>QTweb</option>\n", BROWSER_TYPE_QT);
	mg_printf(conn, "							</select></td>\n");
	mg_printf(conn, "						</tr><tr>\n");
	mg_printf(conn, "							<td>Rows:<input type='text' size='4' name='rows' value='%d'></td>\n", m_pViewerArray[0]->GetMagnifyRows());
	mg_printf(conn, "							<td>Cols:<input type='text' size='4' name='cols' value='%d'></td>\n", m_pViewerArray[0]->GetMagnifyCols());
	mg_printf(conn, "							<td>Row:<input type='text' size='4' name='row' value='%d'></td>\n", m_pViewerArray[0]->GetMagnifyRow());
	mg_printf(conn, "							<td>Col:<input type='text' size='4' name='col' value='%d'></td>\n", m_pViewerArray[0]->GetMagnifyCol());
	mg_printf(conn, "							<td><button type='submit' value='Start Browser'>Start Browser</button></td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> TORNA IN MODALITA' QUAD: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/stop_browser' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "								<button type='submit' value='Stop Browser'>Stop Browser</button>\n");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>AVVIA LA MODALITA' FREESTANDING </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/anywall/start_fs' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Start Freestanding'>Start Freestanding</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>AVVIA LA MODALITA' DESKTOP </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_desktop' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Start Desktop'>Start Desktop</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> REPEATERS: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/repeater_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Repeaters'>Gestione Repeaters</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> UNITINFO NOTIFIERS: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/notifier_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Unitinfo Notifiers'>Gestione Unitinfo Notifiers</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> DESKTOP SENDER: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/desktop_sender_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Desktop Sender'>Gestione Desktop Sender</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> RESET DEL QUAD: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/safetyconf' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Safety Conf: resetta il quad ai valori di default'>Safety Conf: resetta il quad ai valori di default</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> INFO: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<table>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Unitinfo'>Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/commandinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Moduleinfo'>Commands</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/info' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Info'>Info</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo?result=json' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='JSON Unitinfo'>JSON Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> PREVIEW: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/preview' method='get' target='_blank'>\n");
	mg_printf(conn, "					<button type='submit' value='Preview'>Preview</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> AMMINISTRAZIONE: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/admin' method='get' >\n");
	mg_printf(conn, "					<button type='submit' value='Admin'>Admin</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> CONFIGURAZIONI: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<iframe name='frame_config' id='frame_config' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='configMgr.php' style='background-color:#transparent' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);
	return;
}

void CQuadManager::web_manage_videowall_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nGestione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
/*	
	mg_printf(conn, "<STYLE>\n");
	mg_printf(conn, ".thebody {\n");
	mg_printf(conn, "font-family: Verdana, Arial, Helvetica, sans-serif, Trebuchet MS; font-size: 100%%; color: #005890;\n");
	mg_printf(conn, "        scrollbar-arrow-color: #003366;\n");
	mg_printf(conn, "        scrollbar-3dlight-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-highlight-color: #D6E7FB;\n");
	mg_printf(conn, "        scrollbar-face-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-shadow-color: #6B94CB;\n");
	mg_printf(conn, "        scrollbar-darkshadow-color: #696600;\n");
	mg_printf(conn, "        scrollbar-track-color:  #C3DAF9;\n");
	mg_printf(conn, "		margin:0px 0px 0px 0px;\n");
	mg_printf(conn, "		padding:0px 0px 0px 0px;\n");
	mg_printf(conn, "		background-color:#B8CEE6;\n");
	mg_printf(conn, "		opacity:70%%;\n");
	mg_printf(conn, "		vertical-align: middle; \n");
	mg_printf(conn, "		zoom:100%%;\n");
	mg_printf(conn, "		TEXT-DECORATION: none;\n");
	mg_printf(conn, "}\n");
	mg_printf(conn, "</STYLE>\n");
*/
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='1'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td width='100%%' nowrap>MODALITA' VIDEOWALL (ver. %s)</td>\n", m_sAgentVersion.c_str());
	if(s){
		mg_printf(conn, "						<td align'center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
		mg_printf(conn, "						<td align='right'>\n");
		mg_printf(conn, "							<form action='/logout' method='get'>\n");
		mg_printf(conn, "								<input type='hidden' name='next' value='/'>\n");
		mg_printf(conn, "								<button type='submit' value='Logout'>Logout</button>\n");
		mg_printf(conn, "							</form>\n");
		mg_printf(conn, "						</td>\n");
	}
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> TORNA IN MODALITA' QUAD: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/stop_vw' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "								<button type='submit' value='Stop Videowall'>Stop Videowall</button>\n");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>AVVIA LA MODALITA' BROWSER </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_browser' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>url:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='25' name='url' value=''></td>\n");
	mg_printf(conn, "							<td>refresh interval:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='3' name='refresh' value=''></td>\n");
	mg_printf(conn, "							<td>postdata:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='25' name='postdata' value=''></td>\n");
	mg_printf(conn, "							<td>app:</td>\n");
	mg_printf(conn, "							<td><select name='type' id='type'>\n");
	mg_printf(conn, "								<option value='' >auto</option>\n");
	if(!g_config.m_sBrowserChrome.empty())
		mg_printf(conn, "								<option value='%s'>Chrome</option>\n", BROWSER_TYPE_CHROME);
	if(!g_config.m_sBrowserIE.empty())
		mg_printf(conn, "								<option value='%s'>Internet Explorer</option>\n", BROWSER_TYPE_IE);
	if(!g_config.m_sBrowserFirefox.empty())
		mg_printf(conn, "								<option value='%s'>Mozilla Firefox</option>\n", BROWSER_TYPE_FIREFOX);
	if(!g_config.m_sBrowserQT.empty())
		mg_printf(conn, "								<option value='%s'>QTweb</option>\n", BROWSER_TYPE_QT);
	mg_printf(conn, "							</select></td>\n");
	mg_printf(conn, "							<td><button type='submit' value='Start Browser'>Start Browser</button></td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "				<form action='/restore_browser' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Ripristina Browser'>Ripristina Browser</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>AVVIA LA MODALITA' FREESTANDING </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_fs' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Start Freestanding'>Start Freestanding</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>AVVIA LA MODALITA' DESKTOP </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_desktop' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Start Desktop'>Start Desktop</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> RESET DEL QUAD: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/safetyconf' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Safety Conf: resetta il quad ai valori di default'>Safety Conf: resetta il quad ai valori di default</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> INFO: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<table>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Unitinfo'>Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/commandinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Moduleinfo'>Commands</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/info' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Info'>Info</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo?result=json' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='JSON Unitinfo'>JSON Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> REPEATERS: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/repeater_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Repeaters'>Gestione Repeaters</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> UNITINFO NOTIFIERS: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/notifier_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Unitinfo Notifiers'>Gestione Unitinfo Notifiers</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> PREVIEW: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/preview' method='get' target='_blank'>\n");
	mg_printf(conn, "					<button type='submit' value='Preview'>Preview</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> AMMINISTRAZIONE: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/admin' method='get' >\n");
	mg_printf(conn, "					<button type='submit' value='Admin'>Admin</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

void CQuadManager::web_manage_fs_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
	std::string sUrlBase = GetUrlBase();
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nGestione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<script language='JavaScript'>\n");
	mg_printf(conn, "	function GoTo(page) {\n");
	mg_printf(conn, "		try{\n");
	mg_printf(conn, "			window.location.href=page;\n");
	mg_printf(conn, "		}catch(e){alert(e);}\n");
	mg_printf(conn, "	}\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='1'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td width='100%%' nowrap>MODALITA' FREESTANDING (ver. %s)</td>\n", m_sAgentVersion.c_str());
	if(s){
		mg_printf(conn, "						<td align'center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
		mg_printf(conn, "						<td align='right'>\n");
		mg_printf(conn, "							<form action='/logout' method='get'>\n");
		mg_printf(conn, "								<input type='hidden' name='next' value='/'>\n");
		mg_printf(conn, "								<button type='submit' value='Logout'>Logout</button>\n");
		mg_printf(conn, "							</form>\n");
		mg_printf(conn, "						</td>\n");
	}
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if (m_pViewerArray != NULL){
		mg_printf(conn, "		<tr>\n");
		mg_printf(conn, "			<td>MODIFICA VIEWER: </td>\n");
		mg_printf(conn, "			<td>\n");
		mg_printf(conn, "					<table cellpadding='5' border='0' cellspacing='5'>\n");
		int k=0;
		for (int i=0; i<m_nNumViewers;i++){
			if((m_pViewerArray[i] != NULL)&&(m_pViewerArray[i]->IsFree() == false)){
				if(k%4 == 0)
					mg_printf(conn, "		<tr>\n");
				mg_printf(conn, "			<td>\n");
				mg_printf(conn, "				<form action='viewer_fs' method='get'>\n");
				mg_printf(conn, "					<input type='hidden' name='viewer_id' value='%d'>\n", i);
				mg_printf(conn, "					<button type='submit' value='viewer %d'>viewer %d</button>\n", i, i);
				mg_printf(conn, "				</form>\n");
				mg_printf(conn, "			</td>\n");
				k++;
				if((k%4 == 0)||(i==(m_nNumViewers-1)))
					mg_printf(conn, "		</tr>\n");
			}
		}
		mg_printf(conn, "					</table>\n");
		mg_printf(conn, "			</td>\n");
		mg_printf(conn, "		</tr>\n");
	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> NUOVO VIEWER: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/new_viewer_fs' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Nuovo Viewer'>Nuovo Viewer</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> REPEATERS: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/repeater_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Repeaters'>Gestione Repeaters</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> UNITINFO NOTIFIERS: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/notifier_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Unitinfo Notifiers'>Gestione Unitinfo Notifiers</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> RESET DEI VIEWER: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/reset_fs' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Reset: elimina tutti i viewer'>Reset: elimina tutti i viewer</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> TORNA IN MODALITA' QUAD: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/stop_fs' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "								<button type='submit' value='Stop Freestanding'>Stop Freestanding</button>\n");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> DESKTOP SENDER: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/desktop_sender_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Desktop Sender'>Gestione Desktop Sender</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> RESET DEL QUAD: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/safetyconf' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Safety Conf: resetta il quad ai valori di default'>Safety Conf: resetta il quad ai valori di default</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> INFO: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<table>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Unitinfo'>Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/commandinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Moduleinfo'>Commands</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/info' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Info'>Info</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo?result=json' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='JSON Unitinfo'>JSON Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> PREVIEW: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/preview' method='get' target='_blank'>\n");
	mg_printf(conn, "					<button type='submit' value='Preview'>Preview</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> AMMINISTRAZIONE: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/admin' method='get' >\n");
	mg_printf(conn, "					<button type='submit' value='Admin'>Admin</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> CONFIGURAZIONI: </td>\n");
	mg_printf(conn, "			<td width='900px'>\n");
	mg_printf(conn, "				<iframe name='frame_config' id='frame_config' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='configMgr.php' style='background-color:#transparent' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

void CQuadManager::web_manage_new_viewer_fs_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nNuovo Viewer Freestanding del Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
	mg_printf(conn, "  <script language='javascript' type='text/javascript'>\n");
	mg_printf(conn, "	function hideAll() {\n");
	mg_printf(conn, "		document.getElementById('rtsp_url').style.visibility='hidden';\n");
	mg_printf(conn, "		document.getElementById('jpg_url').style.visibility='hidden';\n");
	mg_printf(conn, "		document.getElementById('videoaddr').style.visibility='hidden';\n");
	mg_printf(conn, "		document.getElementById('videoport').style.visibility='hidden';\n");
	mg_printf(conn, "		document.getElementById('tunnel_url').style.visibility='hidden';\n");
	mg_printf(conn, "		document.getElementById('live_url').style.visibility='hidden';\n");
	mg_printf(conn, "		document.getElementById('url').style.visibility='hidden';\n");
	mg_printf(conn, "		document.getElementById('refresh').style.visibility='hidden';\n");
	mg_printf(conn, "		document.getElementById('postdata').style.visibility='hidden';\n");
	mg_printf(conn, "	}\n");
	mg_printf(conn, "	function onChangeCodec(obj) {\n");
	mg_printf(conn, "		try{\n");
	mg_printf(conn, "			hideAll();\n");
	mg_printf(conn, "			if((obj.value == '%s')||(obj.value == '%s')||(obj.value == '%s')){\n", CODEC_MP4, CODEC_H264, CODEC_MJPEG_RTSP);
	mg_printf(conn, "				document.getElementById('media').value='unicast';\n");
	mg_printf(conn, "				document.getElementById('rtsp_url').style.visibility='visible';\n");
	mg_printf(conn, "				document.getElementById('tunnel_url').style.visibility='visible';\n");
	mg_printf(conn, "			}\n");
	mg_printf(conn, "			else if(obj.value == '%s'){\n", CODEC_JPG);
	mg_printf(conn, "				document.getElementById('media').value='unicast';\n");
	mg_printf(conn, "				document.getElementById('jpg_url').style.visibility='visible';\n");
	mg_printf(conn, "			}\n");
	mg_printf(conn, "			else if((obj.value == '%s')||(obj.value == '%s')){\n", CODEC_MP1, CODEC_MP4CS);
	mg_printf(conn, "				document.getElementById('media').value='multicast';\n");
	mg_printf(conn, "				document.getElementById('videoaddr').style.visibility='visible';\n");
	mg_printf(conn, "				document.getElementById('videoport').style.visibility='visible';\n");
	mg_printf(conn, "				document.getElementById('tunnel_url').style.visibility='visible';\n");
	mg_printf(conn, "			}\n");
	mg_printf(conn, "			else if(obj.value == '%s'){\n", CODEC_UDP_MULTICAST);
	mg_printf(conn, "				document.getElementById('media').value='multicast';\n");
	mg_printf(conn, "				document.getElementById('videoaddr').style.visibility='visible';\n");
	mg_printf(conn, "				document.getElementById('videoport').style.visibility='visible';\n");
	mg_printf(conn, "			}\n");
	mg_printf(conn, "			else if(obj.value == '%s'){\n", CODEC_RTP_URL);
	mg_printf(conn, "				document.getElementById('media').value='multicast';\n");
	mg_printf(conn, "				document.getElementById('live_url').style.visibility='visible';\n");
	mg_printf(conn, "			}\n");
	mg_printf(conn, "			else if(obj.value == '%s'){\n", CODEC_WEB_URL);
	mg_printf(conn, "				document.getElementById('c_tel').setAttribute('value', '-1');\n");
	mg_printf(conn, "				document.getElementById('media').value='unicast';\n");
	mg_printf(conn, "				document.getElementById('url').style.visibility='visible';\n");
	mg_printf(conn, "				document.getElementById('refresh').style.visibility='visible';\n");
	mg_printf(conn, "				document.getElementById('postdata').style.visibility='visible';\n");
	mg_printf(conn, "			}\n");
	mg_printf(conn, "			else if(obj.value == '%s'){\n", CODEC_WEB_IMG);
	mg_printf(conn, "				document.getElementById('c_tel').setAttribute('value', '-1');\n");
	mg_printf(conn, "				document.getElementById('media').value='unicast';\n");
	mg_printf(conn, "				document.getElementById('url').style.visibility='visible';\n");
	mg_printf(conn, "				document.getElementById('refresh').style.visibility='visible';\n");
	mg_printf(conn, "			}\n");
	mg_printf(conn, "		}catch(e){alert(e);}\n");
	mg_printf(conn, "	}	\n");
	mg_printf(conn, "  </script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody' onload='hideAll();'>\n");
	mg_printf(conn, "<table border='0'>\n");
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "	<td width='100%%'>Nuovo Viewer Freestanding (ver. %s)</td>\n", m_sAgentVersion.c_str());
	mg_printf(conn, "	<td>\n");
	mg_printf(conn, "		<form action='/' method='get'>\n");
	mg_printf(conn, "			<button type='submit' value='HomePage'>HomePage</button>\n");
	mg_printf(conn, "		</form>\n");
	mg_printf(conn, "	</td>\n");
	mg_printf(conn, "</tr>\n");
	mg_printf(conn, "</table>\n");
	mg_printf(conn, "<form action='/connect_fs' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "<table border='0'>\n");		
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td align='right'>Codec:</td>\n");
	mg_printf(conn, "<td ><select id='codec' name='codec' onchange='onChangeCodec(this);'>\n");
	mg_printf(conn, "	<option value='' selected>Selezionare..</option>\n");
	mg_printf(conn, "	<option value='%s'>%s unicast</option>\n", CODEC_MP4, CODEC_MP4);
	mg_printf(conn, "	<option value='%s'>%s unicast</option>\n", CODEC_H264, CODEC_H264);
	mg_printf(conn, "	<option value='%s'>%s unicast</option>\n", CODEC_H265, CODEC_H265);
	mg_printf(conn, "	<option value='%s'>%s unicast</option>\n", CODEC_MJPEG_RTSP, CODEC_MJPEG_RTSP);
	mg_printf(conn, "	<option value='%s'>%s unicast</option>\n", CODEC_JPG, CODEC_JPG);
	mg_printf(conn, "	<option value='%s'>%s multicast/unicast</option>\n", CODEC_MP1, CODEC_MP1);
	mg_printf(conn, "	<option value='%s'>%s multicast/unicast</option>\n", CODEC_MP4CS, CODEC_MP4CS);
	mg_printf(conn, "	<option value='%s'>%s multicast</option>\n", CODEC_UDP_MULTICAST, CODEC_UDP_MULTICAST);
	mg_printf(conn, "	<option value='%s'>%s multicast/unicast</option>\n", CODEC_RTP_URL, CODEC_RTP_URL);
	mg_printf(conn, "	<option value='%s'>%s</option>\n", CODEC_WEB_URL, CODEC_WEB_URL);
	mg_printf(conn, "	<option value='%s'>%s</option>\n", CODEC_WEB_IMG, CODEC_WEB_IMG);
	mg_printf(conn, "</select></td>\n");
	mg_printf(conn, "<td align='right'>media:</td>\n");
	mg_printf(conn, "<td ><select id='media' name='media'>\n");
	mg_printf(conn, "	<option value='unicast'>unicast</option>\n");
	mg_printf(conn, "	<option value='multicast'>multicast</option>\n");
	mg_printf(conn, "</select></td>\n");
	mg_printf(conn, "<td align='right'>c_tel:</td><td><input type='text' size='6' id='c_tel' name='c_tel' value=''></td>\n");
	mg_printf(conn, "</tr>\n");
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td align='right'>rtsp_url:</td><td colspan='3'><input type='text' size='70' id='rtsp_url' name='rtsp_url' value=''></td>\n");
	mg_printf(conn, "</tr>\n");
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td align='right'>jpg_url:</td><td colspan='3'><input type='text' size='70' id='jpg_url' name='jpg_url' value=''></td>\n");
	mg_printf(conn, "</tr>\n");
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td align='right'>videoaddr:</td><td><input type='text' size='20' id='videoaddr' name='videoaddr' value=''></td>\n");
	mg_printf(conn, "<td align='right'>videoport:</td><td><input type='text' size='8' id='videoport' name='videoport' value=''></td>\n");
	mg_printf(conn, "</tr>\n");
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td align='right'>tunnel_url:</td><td colspan='3'><input type='text' size='70' id='tunnel_url' name='tunnel_url' value=''></td>\n");
	mg_printf(conn, "</tr>\n");
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td align='right'>live_url:</td><td colspan='3'><input type='text' size='70' id='live_url' name='live_url' value=''></td>\n");
	mg_printf(conn, "</tr>\n");
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td align='right'>web url:</td><td colspan='3'><input type='text' size='70' id='url' name='url' value=''></td>\n");
	mg_printf(conn, "<td align='right'>refresh interval:</td><td><input type='text' size='3' id='refresh' name='refresh' value=''></td>\n");
	mg_printf(conn, "<td align='right'>postdata:</td><td><input type='text' size='40' id='postdata' name='postdata' value=''></td>\n");
	mg_printf(conn, "</tr>\n");
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td align='right'>label:</td><td colspan='3'><input type='text' size='40' id='label' name='label' value=''></td>\n");
	mg_printf(conn, "</tr>\n");
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td>Image position:</td>\n");
	mg_printf(conn, "<td colspan='5'>\n");
	mg_printf(conn, "<table width='100%%'>\n");		
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td  colspan='1'>X:<input type='text' size='4' name='x' value='0'>%%</td>\n");
	mg_printf(conn, "<td  colspan='1'>Y:<input type='text' size='4' name='y' value='0'>%%</td>\n");
	mg_printf(conn, "<td  colspan='1'>Width:<input type='text' size='4' name='w' value='20'>%%</td>\n");
	mg_printf(conn, "<td  colspan='1'>Height:<input type='text' size='4' name='h' value='20'>%%</td>\n");
	mg_printf(conn, "</tr>\n");
	mg_printf(conn, "</table>\n");		
	mg_printf(conn, "</td>\n");
	mg_printf(conn, "</tr>\n");

	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td>Image magnification:</td>\n");
	mg_printf(conn, "<td colspan='5'>\n");
	mg_printf(conn, "<table width='100%%'>\n");		
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td  colspan='1'>X:<input type='text' size='4' name='zoom_x' value='0.00'>%%</td>\n");
	mg_printf(conn, "<td  colspan='1'>Y:<input type='text' size='4' name='zoom_y' value='0.00'>%%</td>\n");
	mg_printf(conn, "<td  colspan='1'>Width:<input type='text' size='4' name='zoom_w' value='100.00'>%%</td>\n");
	mg_printf(conn, "<td  colspan='1'>Height:<input type='text' size='4' name='zoom_h' value='100.00'>%%</td>\n");
	mg_printf(conn, "</tr>\n");
	mg_printf(conn, "</table>\n");	
/*
	mg_printf(conn, "<table width='100%%'>\n");		
	mg_printf(conn, "<tr>\n");
	mg_printf(conn, "<td  colspan='1'>Grid Rows:<input type='text' size='4' name='rows' value='1'></td>\n");
	mg_printf(conn, "<td  colspan='1'>Grid Cols:<input type='text' size='4' name='cols' value='1'></td>\n");
	mg_printf(conn, "<td  colspan='1'>Row:<input type='text' size='4' name='row' value='0'></td>\n");
	mg_printf(conn, "<td  colspan='1'>Col:<input type='text' size='4' name='col' value='0'></td>\n");
	mg_printf(conn, "</tr>\n");
	mg_printf(conn, "</table>\n");
*/
	mg_printf(conn, "</td>\n");
	mg_printf(conn, "<td colspan='1'><button type='submit' value='Avvia il viewer'>Avvia il viewer</button><td>\n");
	mg_printf(conn, "</tr>\n");

	mg_printf(conn, "<tr>\n");
//	mg_printf(conn, "<td>&nbsp;<td>\n");
	mg_printf(conn, "<td><input type='hidden' name='videowall_id' value='viewer_fs_%d'><td>\n", time(NULL));
	mg_printf(conn, "</tr>\n");

	mg_printf(conn, "</table>\n");
	mg_printf(conn, "</form>\n");

	mg_printf(conn, "<br><hr><br>\n");

	mg_printf(conn, "<table>\n");


	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td  width='800px'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "</table>\n");
		
	mg_printf(conn, "<br><hr>");
	mg_printf(conn, "<form action='/' method='get'>\n");
	mg_printf(conn, "	<button type='submit' value='HomePage'>HomePage</button>\n");
	mg_printf(conn, "</form>\n");
		
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

void CQuadManager::web_manage_viewer_fs_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
	string sViewer_id;
	int nViewerId;
	if(request_info->query_string)
	{
		try{
			sViewer_id = web_get_param(request_info, "viewer_id");
			if ( sViewer_id.empty() || (!CStringUtil::is_number(sViewer_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di viewer_fs senza il parametro 'viewer_id'");
				web_redirect_to(conn, "/", NULL);
//				web_show_xml_cmd_response(conn, "viewer_fs", "0", "Specificare viewer_id");
				return;
			}
			nViewerId = atoi(sViewer_id.c_str());
			
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_viewer_fs_request");
			web_redirect_to(conn, "/", NULL);
//			web_show_xml_cmd_response(conn, "viewer_fs", "0", "Errore in <viewer_fs>");
			return;
		}
		try
		{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
			if (nViewerId >= m_nNumViewers){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di viewer_fs per 'viewer_id' inesistente: %d", nViewerId);
				web_redirect_to(conn, "/", NULL);
//				web_show_xml_cmd_response(conn, "viewer_fs", "0", "Viewer_id inesistente");
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
			mg_printf(conn, "%s", "Content-Type: text/html\r\n");
			mg_printf(conn, "%s", "Cache: no-cache\r\n");
			if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
				mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
			}
			mg_printf(conn, "\r\n");
			mg_printf(conn, "<!doctype html>\n");
			mg_printf(conn, "<html>\n");
			mg_printf(conn, "<head>\n");
			mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
			mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
			mg_printf(conn, "<title>\nGestione Viewer Freestanding %d del Display Node %s</title>\n", nViewerId, g_config.m_sQuadAddress.c_str());
			mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");

			mg_printf(conn, "  <script language='javascript' type='text/javascript'>\n");
			mg_printf(conn, "	function init() {\n");
			mg_printf(conn, "		hideAll();\n");
			if((m_pViewerArray[nViewerId]->GetCodec()==CODEC_MP4)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_H264)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_H265)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_MJPEG_RTSP))
				mg_printf(conn, "		document.getElementById('rtsp_url').style.visibility='visible';\n");
			if((m_pViewerArray[nViewerId]->GetCodec()==CODEC_JPG))
				mg_printf(conn, "		document.getElementById('jpg_url').style.visibility='visible';\n");
			if((m_pViewerArray[nViewerId]->GetCodec()==CODEC_MP1)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_MP4CS)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_UDP_MULTICAST))
				mg_printf(conn, "		document.getElementById('videoaddr').style.visibility='visible';\n");
			if((m_pViewerArray[nViewerId]->GetCodec()==CODEC_MP1)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_MP4CS)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_UDP_MULTICAST))
				mg_printf(conn, "		document.getElementById('videoport').style.visibility='visible';\n");
			if((m_pViewerArray[nViewerId]->GetCodec()==CODEC_MP4)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_H264)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_H265)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_MJPEG_RTSP)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_MP1)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_MP4CS))
				mg_printf(conn, "		document.getElementById('tunnel_url').style.visibility='visible';\n");
			if((m_pViewerArray[nViewerId]->GetCodec()==CODEC_RTP_URL))
				mg_printf(conn, "		document.getElementById('live_url').style.visibility='visible';\n");
			if((m_pViewerArray[nViewerId]->GetCodec()==CODEC_WEB_URL)||
				(m_pViewerArray[nViewerId]->GetCodec()==CODEC_WEB_IMG)){
				mg_printf(conn, "		document.getElementById('url').style.visibility='visible';\n");
				mg_printf(conn, "		document.getElementById('refresh').style.visibility='visible';\n");
			}
			if((m_pViewerArray[nViewerId]->GetCodec()==CODEC_WEB_URL))
				mg_printf(conn, "		document.getElementById('postdata').style.visibility='visible';\n");
			mg_printf(conn, "	}\n");
			mg_printf(conn, "	function hideAll() {\n");
			mg_printf(conn, "		document.getElementById('rtsp_url').style.visibility='hidden';\n");
			mg_printf(conn, "		document.getElementById('jpg_url').style.visibility='hidden';\n");
			mg_printf(conn, "		document.getElementById('videoaddr').style.visibility='hidden';\n");
			mg_printf(conn, "		document.getElementById('videoport').style.visibility='hidden';\n");
			mg_printf(conn, "		document.getElementById('tunnel_url').style.visibility='hidden';\n");
			mg_printf(conn, "		document.getElementById('live_url').style.visibility='hidden';\n");
			mg_printf(conn, "		document.getElementById('url').style.visibility='hidden';\n");
			mg_printf(conn, "		document.getElementById('refresh').style.visibility='hidden';\n");
			mg_printf(conn, "		document.getElementById('postdata').style.visibility='hidden';\n");
			mg_printf(conn, "	}\n");
			mg_printf(conn, "	function onChangeCodec(obj) {\n");
			mg_printf(conn, "		try{\n");
			mg_printf(conn, "			hideAll();\n");
			mg_printf(conn, "			if((obj.value == '%s')||(obj.value == '%s')||(obj.value == '%s')||(obj.value == '%s')){\n", CODEC_MP4, CODEC_H264, CODEC_H265, CODEC_MJPEG_RTSP);
			mg_printf(conn, "				document.getElementById('media').value='unicast';\n");
			mg_printf(conn, "				document.getElementById('rtsp_url').style.visibility='visible';\n");
			mg_printf(conn, "				document.getElementById('tunnel_url').style.visibility='visible';\n");
			mg_printf(conn, "			}\n");
			mg_printf(conn, "			else if(obj.value == '%s'){\n", CODEC_JPG);
			mg_printf(conn, "				document.getElementById('media').value='unicast';\n");
			mg_printf(conn, "				document.getElementById('jpg_url').style.visibility='visible';\n");
			mg_printf(conn, "			}\n");
			mg_printf(conn, "			else if((obj.value == '%s')||(obj.value == '%s')){\n", CODEC_MP1, CODEC_MP4CS);
			mg_printf(conn, "				document.getElementById('media').value='multicast';\n");
			mg_printf(conn, "				document.getElementById('videoaddr').style.visibility='visible';\n");
			mg_printf(conn, "				document.getElementById('videoport').style.visibility='visible';\n");
			mg_printf(conn, "				document.getElementById('tunnel_url').style.visibility='visible';\n");
			mg_printf(conn, "			}\n");
			mg_printf(conn, "			else if(obj.value == '%s'){\n", CODEC_UDP_MULTICAST);
			mg_printf(conn, "				document.getElementById('media').value='multicast';\n");
			mg_printf(conn, "				document.getElementById('videoaddr').style.visibility='visible';\n");
			mg_printf(conn, "				document.getElementById('videoport').style.visibility='visible';\n");
			mg_printf(conn, "			}\n");
			mg_printf(conn, "			else if(obj.value == '%s'){\n", CODEC_RTP_URL);
			mg_printf(conn, "				document.getElementById('media').value='multicast';\n");
			mg_printf(conn, "				document.getElementById('live_url').style.visibility='visible';\n");
			mg_printf(conn, "			}\n");
			mg_printf(conn, "			else if(obj.value == '%s'){\n", CODEC_WEB_URL);
			mg_printf(conn, "				document.getElementById('c_tel').setAttribute('value', '-1');\n");
			mg_printf(conn, "				document.getElementById('media').value='unicast';\n");
			mg_printf(conn, "				document.getElementById('url').style.visibility='visible';\n");
			mg_printf(conn, "				document.getElementById('refresh').style.visibility='visible';\n");
			mg_printf(conn, "				document.getElementById('postdata').style.visibility='visible';\n");
			mg_printf(conn, "			}\n");
			mg_printf(conn, "			else if(obj.value == '%s'){\n", CODEC_WEB_IMG);
			mg_printf(conn, "				document.getElementById('c_tel').setAttribute('value', '-1');\n");
			mg_printf(conn, "				document.getElementById('media').value='unicast';\n");
			mg_printf(conn, "				document.getElementById('url').style.visibility='visible';\n");
			mg_printf(conn, "				document.getElementById('refresh').style.visibility='visible';\n");
			mg_printf(conn, "			}\n");
			mg_printf(conn, "		}catch(e){alert(e);}\n");
			mg_printf(conn, "	}	\n");
			mg_printf(conn, "  </script>\n");
			mg_printf(conn, "</head>\n");
			mg_printf(conn, "<body class='thebody' onload='init();'>\n");
			mg_printf(conn, "<table>\n");
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "	<td width='100%%'>Viewer freestanding %d (ver. %s)</td>\n", nViewerId, m_sAgentVersion.c_str());
			mg_printf(conn, "	<td>\n");
			mg_printf(conn, "		<form action='/' method='get'>\n");
			mg_printf(conn, "			<button type='submit' value='HomePage'>HomePage</button>\n");
			mg_printf(conn, "		</form>\n");
			mg_printf(conn, "	</td>\n");
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "</table>\n");

			mg_printf(conn, "<form action='/modify_fs' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='videowall_id' value='%s'>\n", m_pViewerArray[nViewerId]->GetVideowallId().c_str());
			mg_printf(conn, "<table border='0'>\n");		
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td align='right'>Codec:</td>\n");
			mg_printf(conn, "<td ><select id='codec' name='codec' onchange='onChangeCodec(this);'>\n");
			mg_printf(conn, "	<option value='' >Selezionare..</option>\n");
			mg_printf(conn, "	<option value='%s' %s>%s unicast</option>\n", CODEC_MP4, (m_pViewerArray[nViewerId]->GetCodec() == CODEC_MP4)?"selected":"", CODEC_MP4);
			mg_printf(conn, "	<option value='%s' %s>%s unicast</option>\n", CODEC_H264, (m_pViewerArray[nViewerId]->GetCodec() == CODEC_H264)?"selected":"", CODEC_H264);
			mg_printf(conn, "	<option value='%s' %s>%s unicast</option>\n", CODEC_H265, (m_pViewerArray[nViewerId]->GetCodec() == CODEC_H265)?"selected":"", CODEC_H265);
			mg_printf(conn, "	<option value='%s' %s>%s unicast</option>\n", CODEC_MJPEG_RTSP, (m_pViewerArray[nViewerId]->GetCodec() == CODEC_MJPEG_RTSP)?"selected":"", CODEC_MJPEG_RTSP);
			mg_printf(conn, "	<option value='%s' %s>%s unicast</option>\n", CODEC_JPG, (m_pViewerArray[nViewerId]->GetCodec() == CODEC_JPG)?"selected":"", CODEC_JPG);
			mg_printf(conn, "	<option value='%s' %s>%s multicast/unicast</option>\n", CODEC_MP1, (m_pViewerArray[nViewerId]->GetCodec() == CODEC_MP1)?"selected":"", CODEC_MP1);
			mg_printf(conn, "	<option value='%s' %s>%s multicast/unicast</option>\n", CODEC_MP4CS, (m_pViewerArray[nViewerId]->GetCodec() == CODEC_MP4CS)?"selected":"", CODEC_MP4CS);
			mg_printf(conn, "	<option value='%s' %s>%s multicast</option>\n", CODEC_UDP_MULTICAST, (m_pViewerArray[nViewerId]->GetCodec() == CODEC_UDP_MULTICAST)?"selected":"", CODEC_UDP_MULTICAST);
			mg_printf(conn, "	<option value='%s' %s>%s multicast/unicast</option>\n", CODEC_RTP_URL, (m_pViewerArray[nViewerId]->GetCodec() == CODEC_RTP_URL)?"selected":"", CODEC_RTP_URL);
			mg_printf(conn, "	<option value='%s' %s>%s</option>\n", CODEC_WEB_URL, (m_pViewerArray[nViewerId]->GetCodec() == CODEC_WEB_URL)?"selected":"", CODEC_WEB_URL);
			mg_printf(conn, "	<option value='%s' %s>%s</option>\n", CODEC_WEB_IMG, (m_pViewerArray[nViewerId]->GetCodec() == CODEC_WEB_IMG)?"selected":"", CODEC_WEB_IMG);
			mg_printf(conn, "</select></td>\n");
			mg_printf(conn, "<td align='right'>media:</td>\n");
			mg_printf(conn, "<td ><select id='media' name='media'>\n");
			mg_printf(conn, "	<option value='unicast' %s>unicast</option>\n", ((m_pViewerArray[nViewerId]->GetMediaType()=="unicast")?"selected":""));
			mg_printf(conn, "	<option value='multicast' %s>multicast</option>\n", ((m_pViewerArray[nViewerId]->GetMediaType()=="multicast")?"selected":""));
			mg_printf(conn, "</select></td>\n");
			mg_printf(conn, "<td align='right'>c_tel:</td><td><input type='text' size='6' id='c_tel' name='c_tel' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetCTel().c_str());
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td align='right'>rtsp_url:</td><td colspan='3'><input type='text' size='70' id='rtsp_url' name='rtsp_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetRtspUrl().c_str());
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td align='right'>jpg_url:</td><td colspan='3'><input type='text' size='70' id='jpg_url' name='jpg_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetJpgUrl().c_str());
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td align='right'>videoaddr:</td><td><input type='text' size='20' id='videoaddr' name='videoaddr' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetVideoAddr().c_str());
			mg_printf(conn, "<td align='right'>videoport:</td><td><input type='text' size='8' id='videoport' name='videoport' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetVideoPort());
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td align='right'>tunnel_url:</td><td colspan='3'><input type='text' size='70' id='tunnel_url' name='tunnel_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetTunnelUrl().c_str());
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td align='right'>live_url:</td><td colspan='3'><input type='text' size='70' id='live_url' name='live_url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetRtspUrl().c_str());
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td align='right'>web url:</td><td colspan='3'><input type='text' size='70' id='url' name='url' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetBrowserUrl().c_str());
			mg_printf(conn, "<td align='right'>refresh interval:</td><td><input type='text' size='3' id='refresh' name='refresh' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetBrowserRefreshrate());
			mg_printf(conn, "<td align='right'>postdata:</td><td><input type='text' size='40' id='postdata' name='postdata' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetBrowserPostdata().c_str());
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td align='right'>label:</td><td colspan='3'><input type='text' size='40' id='label' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td>Image position:</td>\n");
			mg_printf(conn, "<td colspan='5'>\n");
			mg_printf(conn, "<table width='100%%'>\n");		
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td  colspan='1'>X:<input type='text' size='4' name='x' value='%.2f'>%%</td>\n", m_pViewerArray[nViewerId]->GetFreestandingX());
			mg_printf(conn, "<td  colspan='1'>Y:<input type='text' size='4' name='y' value='%.2f'>%%</td>\n", m_pViewerArray[nViewerId]->GetFreestandingY());
			mg_printf(conn, "<td  colspan='1'>Width:<input type='text' size='4' name='w' value='%.2f'>%%</td>\n", m_pViewerArray[nViewerId]->GetFreestandingW());
			mg_printf(conn, "<td  colspan='1'>Height:<input type='text' size='4' name='h' value='%.2f'>%%</td>\n", m_pViewerArray[nViewerId]->GetFreestandingH());
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "</table>\n");		
			mg_printf(conn, "</td>\n");
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td>Image magnification:</td>\n");
			mg_printf(conn, "<td colspan='5'>\n");
			mg_printf(conn, "<table width='100%%'>\n");		
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td  colspan='1'>X:<input type='text' size='4' name='zoom_x' value='%.2f'>%%</td>\n", m_pViewerArray[nViewerId]->GetFreestandingMagnifyX());
			mg_printf(conn, "<td  colspan='1'>Y:<input type='text' size='4' name='zoom_y' value='%.2f'>%%</td>\n", m_pViewerArray[nViewerId]->GetFreestandingMagnifyY());
			mg_printf(conn, "<td  colspan='1'>Width:<input type='text' size='4' name='zoom_w' value='%.2f'>%%</td>\n", m_pViewerArray[nViewerId]->GetFreestandingMagnifyW());
			mg_printf(conn, "<td  colspan='1'>Height:<input type='text' size='4' name='zoom_h' value='%.2f'>%%</td>\n", m_pViewerArray[nViewerId]->GetFreestandingMagnifyH());
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "</table>\n");	
/*
			mg_printf(conn, "<table width='100%%'>\n");		
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td  colspan='1'>Grid Rows:<input type='text' size='4' name='rows' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRows());
			mg_printf(conn, "<td  colspan='1'>Grid Cols:<input type='text' size='4' name='cols' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCols());
			mg_printf(conn, "<td  colspan='1'>Row:<input type='text' size='4' name='row' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyRow());
			mg_printf(conn, "<td  colspan='1'>Col:<input type='text' size='4' name='col' value='%d'></td>\n", m_pViewerArray[nViewerId]->GetMagnifyCol());
			mg_printf(conn, "</tr>\n");
			mg_printf(conn, "</table>\n");
*/
			mg_printf(conn, "</td>\n");
			mg_printf(conn, "<td colspan='1'><button type='submit' value='Modifica'>Modifica</button><td>\n");
			mg_printf(conn, "</tr>\n");

			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<td>&nbsp;<td>\n");
			mg_printf(conn, "</tr>\n");

			mg_printf(conn, "</table>\n");
			mg_printf(conn, "</form>\n");



			mg_printf(conn, "<br><hr><br>\n");

			mg_printf(conn, "<table>\n");
			
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/disconnect_fs' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<input type='hidden' name='videowall_id' value='%s'>\n", m_pViewerArray[nViewerId]->GetVideowallId().c_str());
			mg_printf(conn, "<td>Ferma il flusso video</td><td colspan='2' align'center'><button type='submit' value='Ferma'>Ferma</button></td>\n");
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");
				
				
				

		
		
			mg_printf(conn, "<tr>\n");
			mg_printf(conn, "<form action='/setlabel' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "<input type='hidden' name='viewer_id' value='%d'>\n", nViewerId);
			mg_printf(conn, "<td>Nuova label:</td><td  colspan='2'><input type='text' size='70' name='label' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel().c_str());
			mg_printf(conn, "<td  colspan='2'>label2:<input type='text' size='70' name='label2' value='%s'></td>\n", m_pViewerArray[nViewerId]->GetLabel2().c_str());
			mg_printf(conn, "<td><button type='submit' value='SetLabel'>SetLabel</button></td>\n");
			mg_printf(conn, "</form>\n");
			mg_printf(conn, "</tr>\n");

			mg_printf(conn, "		<tr>\n");
			mg_printf(conn, "			<td> Risposta comando: </td>\n");
			mg_printf(conn, "			<td colspan='3'  width='800px'>\n");
			mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
			mg_printf(conn, "			</td>\n");
			mg_printf(conn, "		</tr>\n");

			mg_printf(conn, "</table>\n");
				
			mg_printf(conn, "<br><hr>");
			mg_printf(conn, "<form action='/' method='get'>\n");
			mg_printf(conn, "	<button type='submit' value='HomePage'>HomePage</button>\n");
			mg_printf(conn, "</form>\n");
				
			mg_printf(conn, "</body>\n");
			mg_printf(conn, "</html>\n");

			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			
			
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_viewer_request");
			web_redirect_to(conn, "/", NULL);
//			web_show_xml_cmd_response(conn, "viewer", "0", "Errore in <viewer>");
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else{
		web_redirect_to(conn, "/", NULL);
//		web_show_xml_cmd_response(conn, "viewer", "0", "none parameter found");
	}
	return;
}

void CQuadManager::web_manage_alarm_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nGestione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<script language='JavaScript'>\n");
	mg_printf(conn, "	function GoTo(page) {\n");
	mg_printf(conn, "		try{\n");
	mg_printf(conn, "			window.location.href=page;\n");
	mg_printf(conn, "		}catch(e){alert(e);}\n");
	mg_printf(conn, "	}\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='1'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td width='100%%' nowrap>MODALITA' ALARM (ver. %s)</td>\n", m_sAgentVersion.c_str());
	if(s){
		mg_printf(conn, "						<td align'center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
		mg_printf(conn, "						<td align='right'>\n");
		mg_printf(conn, "							<form action='/logout' method='get'>\n");
		mg_printf(conn, "								<input type='hidden' name='next' value='/'>\n");
		mg_printf(conn, "								<button type='submit' value='Logout'>Logout</button>\n");
		mg_printf(conn, "							</form>\n");
		mg_printf(conn, "						</td>\n");
	}
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> CHIUDI LA MODALITA' ALLARMI: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/alarm/clear' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "								<button type='submit' value='Stop Alarms'>Stop Alarms</button>\n");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if (m_pViewerArray != NULL){
		mg_printf(conn, "		<tr>\n");
		mg_printf(conn, "			<td>ALLARMI: </td>\n");
		mg_printf(conn, "			<td>\n");
		mg_printf(conn, "					<table cellpadding='5' border='0' cellspacing='5'>\n");
		int k=0;
		for (int i=0; i<m_nNumViewers;i++){
			if((m_pViewerArray[i] != NULL)&&(m_pViewerArray[i]->IsFree() == false)){
				if(k%4 == 0)
					mg_printf(conn, "		<tr>\n");
				mg_printf(conn, "			<td>\n");
				mg_printf(conn, "				<form action='/alarm/stop' method='get' target='frame_risultato'>\n");
				mg_printf(conn, "					<input type='hidden' name='event_id' value=\"%s\">\n", m_pViewerArray[i]->GetVideowallId().c_str());
				mg_printf(conn, "					<button type=\"submit\" value=\"stop allarme [%s]\">stop allarme [%s]</button>\n", m_pViewerArray[i]->GetVideowallId().c_str(), m_pViewerArray[i]->GetVideowallId().c_str());
				mg_printf(conn, "				</form>\n");
				mg_printf(conn, "			</td>\n");
				k++;
				if((k%4 == 0)||(i==(m_nNumViewers-1)))
					mg_printf(conn, "		</tr>\n");
			}
		}
		mg_printf(conn, "					</table>\n");
		mg_printf(conn, "			</td>\n");
		mg_printf(conn, "		</tr>\n");
	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> RESET DEL QUAD: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/safetyconf' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Safety Conf: resetta il quad ai valori di default'>Safety Conf: resetta il quad ai valori di default</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> INFO: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<table>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Unitinfo'>Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/commandinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Moduleinfo'>Commands</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/info' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Info'>Info</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo?result=json' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='JSON Unitinfo'>JSON Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> PREVIEW: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/preview' method='get' target='_blank'>\n");
	mg_printf(conn, "					<button type='submit' value='Preview'>Preview</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> AMMINISTRAZIONE: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/admin' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Admin'>Admin</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> CONFIGURAZIONI: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<iframe name='frame_config' id='frame_config' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='configMgr.php' style='background-color:#transparent' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);
	return;
}

void CQuadManager::web_manage_desktop_extender_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nGestione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<script language='JavaScript'>\n");
	mg_printf(conn, "	function GoTo(page) {\n");
	mg_printf(conn, "		try{\n");
	mg_printf(conn, "			window.location.href=page;\n");
	mg_printf(conn, "		}catch(e){alert(e);}\n");
	mg_printf(conn, "	}\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='1'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td width='100%%' nowrap>MODALITA' DESKTOP EXTENDER (ver. %s)</td>\n", m_sAgentVersion.c_str());
	if(s){
		mg_printf(conn, "						<td align'center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
		mg_printf(conn, "						<td align='right'>\n");
		mg_printf(conn, "							<form action='/logout' method='get'>\n");
		mg_printf(conn, "								<input type='hidden' name='next' value='/'>\n");
		mg_printf(conn, "								<button type='submit' value='Logout'>Logout</button>\n");
		mg_printf(conn, "							</form>\n");
		mg_printf(conn, "						</td>\n");
	}
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/stop_desktop_extender' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");

	if (m_pViewerArray != NULL){
		int k=0;
		if ((m_nNumViewers>0)&&(m_pViewerArray[0] != NULL)){
			mg_printf(conn, "			<td align'center' nowrap>Host: %s</td>\n", m_pViewerArray[0]->GetVideoAddr().c_str());
			if(m_pViewerArray[0]->GetVideoPort()<=0)
				mg_printf(conn, "			<td align'center' nowrap>Port: auto</td>\n" );
			else
				mg_printf(conn, "			<td align'center' nowrap>Port: %d</td>\n", m_pViewerArray[0]->GetVideoPort());
			mg_printf(conn, "			<td align'center' nowrap>Password: %s</td>\n", m_pViewerArray[0]->GetExtraInfo().empty() ? "" : "**********");
		}
	}

	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "								<button type='submit' value='Stop Desktop Extender'>Stop Desktop Extender</button>\n");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>TORNA IN MODALITA' BROWSER: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_browser' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>url:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='25' name='url' value=''></td>\n");
	mg_printf(conn, "							<td>refresh interval:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='3' name='refresh' value=''></td>\n");
	mg_printf(conn, "							<td>postdata:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='25' name='postdata' value=''></td>\n");
	mg_printf(conn, "							<td>app:</td>\n");
	mg_printf(conn, "							<td><select name='type' id='type'>\n");
	mg_printf(conn, "								<option value='' >auto</option>\n");
	if(!g_config.m_sBrowserChrome.empty())
		mg_printf(conn, "								<option value='%s'>Chrome</option>\n", BROWSER_TYPE_CHROME);
	if(!g_config.m_sBrowserIE.empty())
		mg_printf(conn, "								<option value='%s'>Internet Explorer</option>\n", BROWSER_TYPE_IE);
	if(!g_config.m_sBrowserFirefox.empty())
		mg_printf(conn, "								<option value='%s'>Mozilla Firefox</option>\n", BROWSER_TYPE_FIREFOX);
	if(!g_config.m_sBrowserQT.empty())
		mg_printf(conn, "								<option value='%s'>QTweb</option>\n", BROWSER_TYPE_QT);
	mg_printf(conn, "							</select></td>\n");
	mg_printf(conn, "							<td><button type='submit' value='Start Browser'>Start Browser</button></td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "				<form action='/restore_browser' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Ripristina Browser'>Ripristina Browser</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> TORNA IN MODALITA' QUAD: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_quad' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "								<button type='submit' value='Start Quad'>Start Quad</button>\n");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>AVVIA LA MODALITA' DESKTOP </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_desktop' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Start Desktop'>Start Desktop</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>AVVIA LA MODALITA' FREESTANDING </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_fs' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Start Freestanding'>Start Freestanding</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> REPEATERS: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/repeater_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Repeaters'>Gestione Repeaters</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> UNITINFO NOTIFIERS: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/notifier_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Unitinfo Notifiers'>Gestione Unitinfo Notifiers</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> DESKTOP SENDER: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/desktop_sender_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Desktop Sender'>Gestione Desktop Sender</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> RESET DEL QUAD: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/safetyconf' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Safety Conf: resetta il quad ai valori di default'>Safety Conf: resetta il quad ai valori di default</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> INFO: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<table>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Unitinfo'>Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/commandinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Moduleinfo'>Commands</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/info' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Info'>Info</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo?result=json' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='JSON Unitinfo'>JSON Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> PREVIEW: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/preview' method='get' target='_blank'>\n");
	mg_printf(conn, "					<button type='submit' value='Preview'>Preview</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> AMMINISTRAZIONE: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/admin' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Admin'>Admin</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> CONFIGURAZIONI: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<iframe name='frame_config' id='frame_config' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='configMgr.php' style='background-color:#transparent' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);
	return;
}



void CQuadManager::web_manage_desktop_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nGestione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<script language='JavaScript'>\n");
	mg_printf(conn, "	function GoTo(page) {\n");
	mg_printf(conn, "		try{\n");
	mg_printf(conn, "			window.location.href=page;\n");
	mg_printf(conn, "		}catch(e){alert(e);}\n");
	mg_printf(conn, "	}\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='1'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td width='100%%' nowrap>MODALITA' DESKTOP (ver. %s)</td>\n", m_sAgentVersion.c_str());
	if(s){
		mg_printf(conn, "						<td align'center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
		mg_printf(conn, "						<td align='right'>\n");
		mg_printf(conn, "							<form action='/logout' method='get'>\n");
		mg_printf(conn, "								<input type='hidden' name='next' value='/'>\n");
		mg_printf(conn, "								<button type='submit' value='Logout'>Logout</button>\n");
		mg_printf(conn, "							</form>\n");
		mg_printf(conn, "						</td>\n");
	}
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>TORNA IN MODALITA' BROWSER: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_browser' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>url:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='25' name='url' value=''></td>\n");
	mg_printf(conn, "							<td>refresh interval:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='3' name='refresh' value=''></td>\n");
	mg_printf(conn, "							<td>postdata:</td>\n");
	mg_printf(conn, "							<td><input type='text' size='25' name='postdata' value=''></td>\n");
	mg_printf(conn, "							<td>app:</td>\n");
	mg_printf(conn, "							<td><select name='type' id='type'>\n");
	mg_printf(conn, "								<option value='' >auto</option>\n");
	if(!g_config.m_sBrowserChrome.empty())
		mg_printf(conn, "								<option value='%s'>Chrome</option>\n", BROWSER_TYPE_CHROME);
	if(!g_config.m_sBrowserIE.empty())
		mg_printf(conn, "								<option value='%s'>Internet Explorer</option>\n", BROWSER_TYPE_IE);
	if(!g_config.m_sBrowserFirefox.empty())
		mg_printf(conn, "								<option value='%s'>Mozilla Firefox</option>\n", BROWSER_TYPE_FIREFOX);
	if(!g_config.m_sBrowserQT.empty())
		mg_printf(conn, "								<option value='%s'>QTweb</option>\n", BROWSER_TYPE_QT);
	mg_printf(conn, "							</select></td>\n");
	mg_printf(conn, "							<td><button type='submit' value='Start Browser'>Start Browser</button></td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "				<form action='/restore_browser' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Ripristina Browser'>Ripristina Browser</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> TORNA IN MODALITA' QUAD: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/stop_desktop' method='get'  target='frame_risultato'>\n");
	mg_printf(conn, "					<table>\n");
	mg_printf(conn, "						<tr>\n");
	mg_printf(conn, "							<td>\n");
	mg_printf(conn, "								<button type='submit' value='Stop Desktop'>Stop Desktop</button>\n");
	mg_printf(conn, "							</td>\n");
	mg_printf(conn, "						</tr>\n");
	mg_printf(conn, "					</table>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td>AVVIA LA MODALITA' FREESTANDING </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<form action='/start_fs' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Start Freestanding'>Start Freestanding</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> REPEATERS: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/repeater_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Repeaters'>Gestione Repeaters</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> UNITINFO NOTIFIERS: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/notifier_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Unitinfo Notifiers'>Gestione Unitinfo Notifiers</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> DESKTOP SENDER: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/desktop_sender_main' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Gestione Desktop Sender'>Gestione Desktop Sender</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> RESET DEL QUAD: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/safetyconf' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Safety Conf: resetta il quad ai valori di default'>Safety Conf: resetta il quad ai valori di default</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> INFO: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<table>\n");
	mg_printf(conn, "					<tr>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Unitinfo'>Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/commandinfo' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Moduleinfo'>Commands</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/info' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='Info'>Info</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "						<td>\n");
	mg_printf(conn, "							<form action='/unitinfo?result=json' method='get' target='_blank'>\n");
	mg_printf(conn, "							<button type='submit' value='JSON Unitinfo'>JSON Unitinfo</button>\n");
	mg_printf(conn, "							</form>\n");
	mg_printf(conn, "						</td>\n");
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> PREVIEW: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/preview' method='get' target='_blank'>\n");
	mg_printf(conn, "					<button type='submit' value='Preview'>Preview</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> AMMINISTRAZIONE: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/admin' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='Admin'>Admin</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> CONFIGURAZIONI: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "				<iframe name='frame_config' id='frame_config' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='configMgr.php' style='background-color:#transparent' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	//si sbloccano gli altri thread
	pthread_mutex_unlock(&m_mutex);
	return;
}

void CQuadManager::PrintJsoninfo(struct mg_connection *conn)
{
    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "Content-Type: application/json\r\n");
	mg_printf(conn, "Cache: no-cache\r\n");
	mg_printf(conn, "Connection: close\r\n\r\n");
	mg_printf(conn, "{\r\n");
	mg_printf(conn, "\"modulelist\":");
	mg_printf(conn, " [ \r\n");
	mg_printf(conn, " { ");
	mg_printf(conn, "\"type\": \"quad\", ");
	mg_printf(conn, "\"agent\": \"%s\", ", APPLICATION_NAME);
	mg_printf(conn, "\"version\": \"%s\", ", m_sAgentVersion.c_str());
	mg_printf(conn, "\"protocol\": \"%s\", ", PROTOCOL);
	mg_printf(conn, "\"uptime\": %d, ", GetUptime());

	char host[1025];
	const char *host_header;
	if ((host_header = mg_get_header(conn, "Host")) == NULL || sscanf(host_header, "%1024[^:]", host) == 0) {
		mg_printf(conn, "\"address\": \"%s\", ", g_config.m_sQuadAddress.c_str());
	}else{
		mg_printf(conn, "\"address\": \"%s\", ", host);
	}
//	mg_printf(conn, "\"address\": \"%s\", ", g_config.m_sQuadAddress.c_str());

	mg_printf(conn, "\"port\": %d, ", g_config.m_nWebPort);

	if(m_nCurrentMode == MODE_QUAD)
	{
		mg_printf(conn, "\"mode\": \"quad\", ");
	}
	else if(m_nCurrentMode == MODE_BROWSER)
	{
		mg_printf(conn, "\"mode\": \"browser\", ");
	}
	else if(m_nCurrentMode == MODE_VIDEOWALL)
	{
		mg_printf(conn, "\"mode\": \"videowall\", ");
	}
	else if(m_nCurrentMode == MODE_FREESTANDING)
	{
		mg_printf(conn, "\"mode\": \"freestanding\", ");
	}
	else if(m_nCurrentMode == MODE_DESKTOP)
	{
		mg_printf(conn, "\"mode\": \"desktop\", ");
	}
	else if(m_nCurrentMode == MODE_ALARM)
	{
		mg_printf(conn, "\"mode\": \"alarm\", ");
	}
	if(g_config.m_monitor_info.valid){
		mg_printf(conn, "\"physical_screen_width\": %d, ", g_config.m_monitor_info.physicalWidth);
		mg_printf(conn, "\"physical_screen_height\": %d, ", g_config.m_monitor_info.physicalHeight);
		mg_printf(conn, "\"screen_width\": %d, ", g_config.m_monitor_info.logicalWidth);
		mg_printf(conn, "\"screen_height\": %d, ", g_config.m_monitor_info.logicalHeight);
		mg_printf(conn, "\"screen_colordepth\": %d, ", g_config.m_monitor_info.bitPerPixel);
		mg_printf(conn, "\"screen_refreshrate\": %d, ", g_config.m_monitor_info.screenFrequency);
		mg_printf(conn, "\"screen_orientation\": \"%s\", ", g_config.m_monitor_info.aspect.c_str());
		mg_printf(conn, "\"screen_scaling\": %d, ", g_config.m_monitor_info.zoomScaling);
	}else{
		mg_printf(conn, "\"screen_width\": %d, ", m_nScreenWidth);
		mg_printf(conn, "\"screen_height\": %d, ", m_nScreenHeight);
		mg_printf(conn, "\"screen_colordepth\": %d, ", m_nScreenColordept);
		mg_printf(conn, "\"screen_refreshrate\": %d, ", m_nScreenRefreshrate);
	}
	mg_printf(conn, "\"row\": %d, ", m_nRow);
	mg_printf(conn, "\"col\": %d", m_nCol);

	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
	
	if (m_pViewerArray != NULL){
		std::string tlclist = "";
		for (int i=0 ; i<m_nNumViewers ; i++) {
			if ((m_pViewerArray[i] != NULL)&&( !m_pViewerArray[i]->GetCTel().empty() )&&( m_pViewerArray[i]->GetStatus() != "paused" )){
				if(!tlclist.empty())
					tlclist += std::string(",");
				tlclist += m_pViewerArray[i]->GetCTel();
			}
		}
		mg_printf(conn, ", \"tlclist\": \"%s\"", tlclist.c_str());
		mg_printf(conn, " }");

		
		for (int i=0 ; i<m_nNumViewers ; i++) {
			if (m_pViewerArray[i] != NULL){
				mg_printf(conn, ",\r\n ");
				PrintJsoninfoModuleViewer(conn, i, m_pViewerArray[i], GetUrlBase());
			}
		}

	}else{
		mg_printf(conn, " }");
	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);
	mg_printf(conn, "\r\n ] \r\n");
	mg_printf(conn, "}\r\n");


}


void CQuadManager::PrintJsoninfoModuleViewer(struct mg_connection *conn, int id, CViewerManager* pViewer, std::string sUrlBase){
	switch(m_nCurrentMode)
	{
		case MODE_QUAD:
		case MODE_VIDEOWALL:
		{
			mg_printf(conn, "{ ");
			mg_printf(conn, "\"type\": \"decoder\", ");
			if((pViewer->GetViewerType() == STREAM_MVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_FFVIEWER)||
			   (pViewer->GetViewerType() == IEBROWSER_VIEWER))
			{
				if(pViewer->GetViewerType() == STREAM_MVIEWER2)
					mg_printf(conn, "\"agent\": \"mviewer2\", ");
				else if((pViewer->GetViewerType() == STREAM_XVIEWER)||(pViewer->GetViewerType() == STREAM_XVIEWER2))
					mg_printf(conn, "\"agent\": \"xviewer\", ");
				else if(pViewer->GetViewerType() == STREAM_FFVIEWER)
					mg_printf(conn, "\"agent\": \"ffviewer\", ");
				else if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					mg_printf(conn, "\"agent\": \"iebrowser\", ");
				mg_printf(conn, "\"version\": \"%s\", ", pViewer->GetViewerVersion().c_str());
				mg_printf(conn, "\"protocol\": \"%s\", ", PROTOCOL);
				mg_printf(conn, "\"id\": %d, ", id);
				mg_printf(conn, "\"uptime\": %ld, ", pViewer->GetUptime());
				mg_printf(conn, "\"viewer_address\": \"%s\", ", pViewer->GetViewerAddress().c_str());
				mg_printf(conn, "\"viewer_port\": %d, ", pViewer->GetViewerPort());

				mg_printf(conn, "\"pos_x\": %d, ", pViewer->GetActualPosX());
				mg_printf(conn, "\"pos_y\": %d, ", pViewer->GetActualPosY());

				int zoom_factor = pViewer->GetZoomFactor();
				mg_printf(conn, "\"zoom_factor\": %d, ", zoom_factor);
				if (zoom_factor > 1){
					mg_printf(conn, "\"original_pos_x\": %d, ", pViewer->GetOriginalPosX());
					mg_printf(conn, "\"original_pos_y\": %d, ", pViewer->GetOriginalPosY());
				}/*else{
					mg_printf(conn, "\"original_pos_x\": null, ");
					mg_printf(conn, "\"original_pos_y\": null, ");
				}*/
				if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					mg_printf(conn, "\"get_shot\": \"%sget_shot.php?image=%d.jpg&amp;type=browser\", ", sUrlBase.c_str(), pViewer->GetViewerPort());
				else
					mg_printf(conn, "\"get_shot\": \"%sget_shot.php?image=%d.jpg\", ", sUrlBase.c_str(), pViewer->GetViewerPort());
				mg_printf(conn, "\"status\": \"%s\", ", pViewer->GetStatus().c_str());
				
				mg_printf(conn, "\"c_tel\": \"%s\", ", pViewer->GetCTel().c_str());
				mg_printf(conn, "\"label\": \"%s\", ", pViewer->PrintLabel().c_str());
				mg_printf(conn, "\"extra_info\": \"%s\", ", pViewer->PrintExtraInfo().c_str());

				if(!pViewer->GetPlaylistUrl().empty())
					mg_printf(conn, "\"playlist\": 1, ");
				if(!pViewer->GetRollingUrl().empty())
					mg_printf(conn, "\"rolling\": 1, ");

				mg_printf(conn, "\"codec\": \"%s\", ", pViewer->GetCodec().c_str());
				mg_printf(conn, "\"rtsp_url\": \"%s\", ", pViewer->PrintRtspUrl().c_str());
				mg_printf(conn, "\"videoaddr\": \"%s\", ", pViewer->GetVideoAddr().c_str());

				std::string sVideoPort = CStringUtil::to_string(pViewer->GetVideoPort());
				if (sVideoPort == "-1") sVideoPort.clear();
				mg_printf(conn, "\"videoport\": \"%s\", ", sVideoPort.c_str());
				mg_printf(conn, "\"jpg_url\": \"%s\", ", pViewer->PrintJpgUrl().c_str());
				mg_printf(conn, "\"media\": \"%s\", ", pViewer->GetMediaType().c_str());
				mg_printf(conn, "\"tunnel_url\": \"%s\"", pViewer->PrintTunnelUrl().c_str());
				if(pViewer->GetCodec() == CODEC_WEB_URL)
					mg_printf(conn, ", \"web_url\": \"%s\"", pViewer->PrintBrowserUrl().c_str());
				if(pViewer->GetCodec() == CODEC_WEB_IMG)
					mg_printf(conn, ", \"web_img\": \"%s\"", pViewer->PrintBrowserUrl().c_str());
				if(m_nCurrentMode == MODE_VIDEOWALL)
					mg_printf(conn, ", \"videowall_id\": \"%s\"", pViewer->GetVideowallId().c_str());
				if(!pViewer->GetPlaylistUrl().empty())
					mg_printf(conn, ", \"playlist\": \"1\"");
			}
			mg_printf(conn, " }");
			break;
		}
		case MODE_BROWSER:
		{
			mg_printf(conn, "{ ");
			mg_printf(conn, "\"type\": \"decoder\", ");
			if(pViewer->GetViewerType() == BROWSER_VIEWER)
			{
				if(pViewer->GetBrowserType() == BROWSER_TYPE_CHROME)
					mg_printf(conn, "\"agent\": \"chrome\", ");
				else if(pViewer->GetBrowserType() == BROWSER_TYPE_IE)
					mg_printf(conn, "\"agent\": \"iebrowser\", ");
				else if(pViewer->GetBrowserType() == BROWSER_TYPE_FIREFOX)
					mg_printf(conn, "\"agent\": \"firefox\", ");
				else if(pViewer->GetBrowserType() == BROWSER_TYPE_QT)
					mg_printf(conn, "\"agent\": \"qtweb\", ");
				else if((pViewer->GetBrowserType() == BROWSER_TYPE_GENERIC)||(g_config.m_bBrowserExternal))
					mg_printf(conn, "\"agent\": \"mbrowser\", ");
				else
					mg_printf(conn, "\"agent\": \"iebrowser\", ");
	
				mg_printf(conn, "\"version\": \"%s\", ", pViewer->GetViewerVersion().c_str());
				mg_printf(conn, "\"protocol\": \"%s\", ", PROTOCOL);
				mg_printf(conn, "\"id\": %d, ", id);
				mg_printf(conn, "\"uptime\": %ld, ", pViewer->GetUptime());
				mg_printf(conn, "\"actual_url\": \"%s\", ", pViewer->PrintBrowserUrl().c_str());
				mg_printf(conn, "\"actual_postdata\": \"%s\", ", pViewer->GetBrowserPostdata().c_str());
				mg_printf(conn, "\"actual_refresh\": %d, ", pViewer->GetBrowserRefreshrate());
//				mg_printf(conn, "\"get_shot\": \"%sbrowser_shot.php\", ", sUrlBase.c_str());
				mg_printf(conn, "\"get_shot\": \"%sget_shot.php?image=%d.jpg&amp;type=browser\", ", sUrlBase.c_str(), pViewer->GetViewerPort());
				mg_printf(conn, "\"status\": \"%s\"", pViewer->GetStatus().c_str());
			}
			mg_printf(conn, " }");
			break;
		}
		case MODE_ALARM:
		case MODE_FREESTANDING:
		{
			if(pViewer->IsFree())
				break;
			mg_printf(conn, "{ ");
			mg_printf(conn, "\"type\": \"decoder\", ");
			if((pViewer->GetViewerType() == STREAM_MVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_FFVIEWER)||
			   (pViewer->GetViewerType() == IEBROWSER_VIEWER))
			{
				if(pViewer->GetViewerType() == STREAM_MVIEWER2)
					mg_printf(conn, "\"agent\": \"mviewer2\", ");
				else if((pViewer->GetViewerType() == STREAM_XVIEWER)||(pViewer->GetViewerType() == STREAM_XVIEWER2))
					mg_printf(conn, "\"agent\": \"xviewer\", ");
				else if(pViewer->GetViewerType() == STREAM_FFVIEWER)
					mg_printf(conn, "\"agent\": \"ffviewer\", ");
				else if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					mg_printf(conn, "\"agent\": \"iebrowser\", ");

				mg_printf(conn, "\"version\": \"%s\", ", pViewer->GetViewerVersion().c_str());
				mg_printf(conn, "\"protocol\": \"%s\", ", PROTOCOL);
				mg_printf(conn, "\"id\": %d, ", id);
				mg_printf(conn, "\"uptime\": %ld, ", pViewer->GetUptime());


				mg_printf(conn, "\"viewer_address\": \"%s\", ", pViewer->GetViewerAddress().c_str());
				mg_printf(conn, "\"viewer_port\": %d, ", pViewer->GetViewerPort());

				mg_printf(conn, "\"rel_x\": %.2f, ", pViewer->GetFreestandingX());
				mg_printf(conn, "\"rel_y\": %.2f, ", pViewer->GetFreestandingY());
				mg_printf(conn, "\"rel_w\": %.2f, ", pViewer->GetFreestandingW());
				mg_printf(conn, "\"rel_h\": %.2f, ", pViewer->GetFreestandingH());


				if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					mg_printf(conn, "\"get_shot\": \"%sget_shot.php?image=%d.jpg&amp;type=browser\", ", sUrlBase.c_str(), pViewer->GetViewerPort());
				else
					mg_printf(conn, "\"get_shot\": \"%sget_shot.php?image=%d.jpg\", ", sUrlBase.c_str(), pViewer->GetViewerPort());
				mg_printf(conn, "\"status\": \"%s\", ", pViewer->GetStatus().c_str());
				
				mg_printf(conn, "\"c_tel\": \"%s\", ", pViewer->GetCTel().c_str());
				mg_printf(conn, "\"label\": \"%s\", ", pViewer->PrintLabel().c_str());
				mg_printf(conn, "\"extra_info\": \"%s\", ", pViewer->PrintExtraInfo().c_str());

				if(!pViewer->GetPlaylistUrl().empty())
					mg_printf(conn, "\"playlist\": 1, ");
				if(!pViewer->GetRollingUrl().empty())
					mg_printf(conn, "\"rolling\": 1, ");

				mg_printf(conn, "\"codec\": \"%s\", ", pViewer->GetCodec().c_str());
				mg_printf(conn, "\"rtsp_url\": \"%s\", ", pViewer->PrintRtspUrl().c_str());
				mg_printf(conn, "\"videoaddr\": \"%s\", ", pViewer->GetVideoAddr().c_str());

				std::string sVideoPort = CStringUtil::to_string(pViewer->GetVideoPort());
				if (sVideoPort == "-1") sVideoPort.clear();
				mg_printf(conn, "\"videoport\": \"%s\", ", sVideoPort.c_str());
				mg_printf(conn, "\"jpg_url\": \"%s\", ", pViewer->PrintJpgUrl().c_str());
				mg_printf(conn, "\"media\": \"%s\", ", pViewer->GetMediaType().c_str());
				mg_printf(conn, "\"tunnel_url\": \"%s\", ", pViewer->PrintTunnelUrl().c_str());
				if(pViewer->GetCodec() == CODEC_WEB_URL)
					mg_printf(conn, "\"web_url\": \"%s\", ", pViewer->PrintBrowserUrl().c_str());
				if(pViewer->GetCodec() == CODEC_WEB_IMG)
					mg_printf(conn, "\"web_img\": \"%s\", ", pViewer->PrintBrowserUrl().c_str());
				if(m_nCurrentMode == MODE_ALARM)
					mg_printf(conn, "\"event_id\": \"%s\"", pViewer->GetVideowallId().c_str());
				else if(m_nCurrentMode == MODE_FREESTANDING)
					mg_printf(conn, "\"videowall_id\": \"%s\"", pViewer->GetVideowallId().c_str());
			}
			mg_printf(conn, " }");
			break;
		}
		case MODE_DESKTOP:
		{
			mg_printf(conn, "{ ");
			mg_printf(conn, "\"type\": \"decoder\", ");
			mg_printf(conn, "\"agent\": \"desktop\", ");
			mg_printf(conn, "\"version\": \"%s\", ", pViewer->GetViewerVersion().c_str());
			mg_printf(conn, "\"protocol\": \"%s\", ", PROTOCOL);
			mg_printf(conn, "\"id\": %d, ", id);
			mg_printf(conn, "\"get_shot\": \"%sget_shot.php?image=%d.jpg&amp;type=desktop\", ", sUrlBase.c_str(), pViewer->GetViewerPort());
			mg_printf(conn, "\"status\": \"%s\"", pViewer->GetStatus().c_str());
			mg_printf(conn, " }");
			break;
		}
	}
}



void CQuadManager::VerifyWebServer(){
	if(g_config.m_sQuadAddress.empty()){
		Log(ENG_LOG_DEBUG, "VerifyWebServer skip: QuadAddress empty");
		return;
	}
	if(g_config.m_sQuadAddress == std::string ( "127.0.0.1" ) ){
		Log(ENG_LOG_DEBUG, "VerifyWebServer skip: QuadAddress localhost");
		return;
	}
	char url_to_open[512];
	std::string msg = CStringUtil::to_string((int)(time(NULL)));
//	sprintf(url_to_open, "http://%s:%d/echo?msg=%s", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort, msg.c_str());
	sprintf(url_to_open, "%s/echo?msg=%s", g_config.m_sWebBase.c_str(), msg.c_str());
	
	Log(ENG_LOG_DEBUG, "VerifyWebServer: calling %s", url_to_open);
	std::string sXMLrisposta = OpenUrlGet(string(url_to_open), NULL, 200, 1000);
//	std::string sXMLrisposta = OpenUrlPost(string(url_to_open), string(""), NULL, 200, 1000);
	if (sXMLrisposta.empty()){
		Log(ENG_LOG_DEBUG, "VerifyWebServer: failed to call %s", url_to_open);
		return;
	}

	std::string  echo_msg = CStringUtil::getElementTextFromXml(sXMLrisposta, std::string("msg"));
	if((!echo_msg.empty())&&(echo_msg == msg)){
		g_config.m_bWebServerVerified = true;
		Log(ENG_LOG_DEBUG, "WebServer verified");
	}
}

#define NAME_SIZE 128

const GUID GUID_CLASS_MONITOR = {0x4d36e96e, 0xe325, 0x11ce, 0xbf, 0xc1, 0x08, 0x00, 0x2b, 0xe1, 0x03, 0x18};

// Assumes hDevRegKey is valid
bool GetMonitorSizeFromEDID(const HKEY hDevRegKey, short& WidthMm, short& HeightMm)
{
    DWORD dwType, AcutalValueNameLength = NAME_SIZE;
    TCHAR valueName[NAME_SIZE];

    BYTE EDIDdata[1024];
    DWORD edidsize=sizeof(EDIDdata);

    for (LONG i = 0, retValue = ERROR_SUCCESS; retValue != ERROR_NO_MORE_ITEMS; ++i)
    {
        retValue = RegEnumValue ( hDevRegKey, i, &valueName[0],
            &AcutalValueNameLength, NULL, &dwType,
            EDIDdata, // buffer
            &edidsize); // buffer size

        if (retValue != ERROR_SUCCESS || 0 != _tcscmp(valueName,_T("EDID")))
            continue;

        WidthMm  = ((EDIDdata[68] & 0xF0) << 4) + EDIDdata[66];
        HeightMm = ((EDIDdata[68] & 0x0F) << 8) + EDIDdata[67];
		return true; // valid EDID found
	}   
	return false; // EDID not found 
} 
bool GetSizeForDevID(const CString& TargetDevID, short& WidthMm, short& HeightMm) {   
	HDEVINFO devInfo = SetupDiGetClassDevsEx(       
		&GUID_CLASS_MONITOR, //class GUID       
		NULL, //enumerator      
		NULL, //HWND        
		DIGCF_PRESENT, // Flags //DIGCF_ALLCLASSES|         
		NULL, // device info, create a new one.         
		NULL, // machine name, local machine        
		NULL);// reserved   
	if (NULL == devInfo)        
		return false;   
	bool bRes = false;  
	for (ULONG i=0; ERROR_NO_MORE_ITEMS != GetLastError(); ++i)     
	{       
		SP_DEVINFO_DATA devInfoData;        
		memset(&devInfoData,0,sizeof(devInfoData));         
		devInfoData.cbSize = sizeof(devInfoData);       
		if (SetupDiEnumDeviceInfo(devInfo,i,&devInfoData))      
		{           
			HKEY hDevRegKey = SetupDiOpenDevRegKey(devInfo, &devInfoData, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_READ);          
			if(!hDevRegKey || (hDevRegKey == INVALID_HANDLE_VALUE))                 
				continue;           
			bRes = GetMonitorSizeFromEDID(hDevRegKey, WidthMm, HeightMm);           
			RegCloseKey(hDevRegKey);        
		}   
	}   
	SetupDiDestroyDeviceInfoList(devInfo);  
	return bRes; 
} 
/*
void GetDisplayDevices() 
{   
	short WidthMm, HeightMm;    
	DISPLAY_DEVICE dd;  
	dd.cb = sizeof(dd);     
	DWORD dev = 0; // device index  int id = 1; // monitor number, as used by Display Properties > Settings

    CString DeviceID;
    bool bFoundDevice = false;
    while (EnumDisplayDevices(0, dev, &dd, 0) && !bFoundDevice)
    {
        DISPLAY_DEVICE ddMon;
        ZeroMemory(&ddMon, sizeof(ddMon));
        ddMon.cb = sizeof(ddMon);
        DWORD devMon = 0;

        while (EnumDisplayDevices(dd.DeviceName, devMon, &ddMon, 0) && !bFoundDevice)
        {
            if (ddMon.StateFlags & DISPLAY_DEVICE_ACTIVE &&
                !(ddMon.StateFlags & DISPLAY_DEVICE_MIRRORING_DRIVER))
            {
                DeviceID.Format (L"%s", ddMon.DeviceID);
                DeviceID = DeviceID.Mid (8, DeviceID.Find (L"\\", 9) - 8);

                bFoundDevice = GetSizeForDevID(DeviceID, WidthMm, HeightMm);
            }
            devMon++;

            ZeroMemory(&ddMon, sizeof(ddMon));
            ddMon.cb = sizeof(ddMon);
        }

        ZeroMemory(&dd, sizeof(dd));
        dd.cb = sizeof(dd);
        dev++;
    }

    return;
}
*/


void GetDisplayDevices() 
{   
	DISPLAY_DEVICE dd;  
	dd.cb = sizeof(dd);     
	DWORD dev = 0; // device index  int id = 1; // monitor number, as used by Display Properties > Settings

    CString DeviceID;
    bool bFoundDevice = false;
    while (EnumDisplayDevices(0, dev, &dd, 0) && !bFoundDevice)
    {
		// After the first call to EnumDisplayDevices,  
		// dd.DeviceString is the adapter name 
		Log(ENG_LOG_DEBUG, "EnumDisplayDevices: adapter[%d] [DeviceID=%s][DeviceName=%s][DeviceString=%s][DeviceKey=%s]", dev, dd.DeviceID, dd.DeviceName, dd.DeviceString, dd.DeviceKey);
        DISPLAY_DEVICE ddMon;
        ZeroMemory(&ddMon, sizeof(ddMon));
        ddMon.cb = sizeof(ddMon);
        DWORD devMon = 0;

        while (EnumDisplayDevices(dd.DeviceName, devMon, &ddMon, 0) && !bFoundDevice)
        {
			// After second call, ddMon.DeviceString is the  
			// monitor name for that device  
			Log(ENG_LOG_DEBUG, "EnumDisplayDevices: monitor[%d] [DeviceID=%s][DeviceName=%s][DeviceString=%s][DeviceKey=%s]", devMon, ddMon.DeviceID, ddMon.DeviceName, ddMon.DeviceString, ddMon.DeviceKey);

            devMon++;

            ZeroMemory(&ddMon, sizeof(ddMon));
            ddMon.cb = sizeof(ddMon);
        }
		devMon = 0;
        while (EnumDisplayDevices(dd.DeviceName, devMon, &ddMon, EDD_GET_DEVICE_INTERFACE_NAME) && !bFoundDevice)
        {
			// at this point ddMon.DeviceID contains a unique identifier for the monitor
			Log(ENG_LOG_DEBUG, "EDD_GET_DEVICE_INTERFACE_NAME: monitor[%d] [DeviceID=%s][DeviceName=%s][DeviceString=%s][DeviceKey=%s]", devMon, ddMon.DeviceID, ddMon.DeviceName, ddMon.DeviceString, ddMon.DeviceKey);

            devMon++;

            ZeroMemory(&ddMon, sizeof(ddMon));
            ddMon.cb = sizeof(ddMon);
        }

        ZeroMemory(&dd, sizeof(dd));
        dd.cb = sizeof(dd);
        dev++;
    }

    return;
}


BOOL CALLBACK MonitorEnumProc(HMONITOR hMonitor, HDC hdcMonitor, LPRECT lprcMonitor, LPARAM dwData)
{
    int *Count = (int*)dwData;
    (*Count)++;

	Log(ENG_LOG_DEBUG, "found monitor[%d] (%d, %d) --> (%d, %d)", *Count, lprcMonitor->left, lprcMonitor->top, lprcMonitor->right, lprcMonitor->bottom);

	if((g_config.m_nOffsetX >= lprcMonitor->left)&&(g_config.m_nOffsetX <= lprcMonitor->right)&&
		(g_config.m_nOffsetY >= lprcMonitor->top)&&(g_config.m_nOffsetY <= lprcMonitor->bottom)){
		//trovato il monitor giusto
		g_config.m_monitor_info.positionTop = lprcMonitor->top;
		g_config.m_monitor_info.positionLeft = lprcMonitor->left;

		MONITORINFOEX mm;
		mm.cbSize = sizeof(mm);
		if(GetMonitorInfo(hMonitor, &mm)){
			Log(ENG_LOG_DEBUG, "monitor[%d] =  - GetMonitorInfo [(%d, %d) --> (%d, %d), %s]", *Count, mm.rcMonitor.left, mm.rcMonitor.top, mm.rcMonitor.right, mm.rcMonitor.bottom, mm.szDevice);
			g_config.m_monitor_info.logicalWidth = mm.rcMonitor.right - mm.rcMonitor.left;
			g_config.m_monitor_info.logicalHeight = mm.rcMonitor.bottom - mm.rcMonitor.top;
			g_config.m_monitor_info.physicalWidth = g_config.m_monitor_info.logicalWidth;
			g_config.m_monitor_info.physicalHeight = g_config.m_monitor_info.logicalHeight;
			g_config.m_monitor_info.deviceName = std::string(mm.szDevice);
			g_config.m_monitor_info.id = *Count;
			g_config.m_monitor_info.valid=true;

			DEVMODE devm;
			ZeroMemory(&devm, sizeof(DEVMODE));
			devm.dmSize = sizeof(DEVMODE);
			if(EnumDisplaySettingsEx(mm.szDevice, ENUM_CURRENT_SETTINGS, &devm, EDS_ROTATEDMODE)){
				g_config.m_monitor_info.bitPerPixel = devm.dmBitsPerPel;
				g_config.m_monitor_info.screenFrequency = devm.dmDisplayFrequency;
				g_config.m_monitor_info.displayOrientation = devm.dmDisplayOrientation;
				g_config.m_monitor_info.isVertical = (devm.dmDisplayOrientation == DMDO_90) || (devm.dmDisplayOrientation == DMDO_270);
				g_config.m_monitor_info.aspect = g_config.m_monitor_info.isVertical?"PORTRAIT":"LANDSCAPE";
				Log(ENG_LOG_DEBUG, "monitor[%d] =  - EnumDisplaySettingsEx [%d bit, %d hz, orientation %s (%x)]", *Count, devm.dmBitsPerPel, devm.dmDisplayFrequency, g_config.m_monitor_info.aspect.c_str(), devm.dmDisplayOrientation);
			}

			HDC source_hdc = CreateDC(NULL, mm.szDevice, NULL, NULL);
			if (source_hdc) {
				g_config.m_monitor_info.logicalWidth = GetDeviceCaps(source_hdc, HORZRES);
				g_config.m_monitor_info.logicalHeight = GetDeviceCaps(source_hdc, VERTRES);
				Log(ENG_LOG_DEBUG, "GetDeviceCaps: [RES %d x %d]", g_config.m_monitor_info.logicalWidth, g_config.m_monitor_info.logicalHeight);
				g_config.m_monitor_info.physicalWidth = GetDeviceCaps(source_hdc, DESKTOPHORZRES);
				g_config.m_monitor_info.physicalHeight = GetDeviceCaps(source_hdc, DESKTOPVERTRES);
				Log(ENG_LOG_DEBUG, "GetDeviceCaps: [DESKTOP %d x %d]", g_config.m_monitor_info.physicalWidth, g_config.m_monitor_info.physicalHeight);
				if(g_config.m_monitor_info.logicalHeight != 0){
					float ScreenScalingFactor = (float)g_config.m_monitor_info.physicalHeight / (float)g_config.m_monitor_info.logicalHeight;
					g_config.m_monitor_info.zoomScaling = (int)(ScreenScalingFactor*100);
				}
				DeleteDC(source_hdc);
			}
		}
	}else{
		//prendo solo dei dati
		MONITORINFOEX mm;
		mm.cbSize = sizeof(mm);
		if(GetMonitorInfo(hMonitor, &mm)){
			Log(ENG_LOG_DEBUG, "monitor[%d] =  - GetMonitorInfo [(%d, %d) --> (%d, %d), %s]", *Count, mm.rcMonitor.left, mm.rcMonitor.top, mm.rcMonitor.right, mm.rcMonitor.bottom, mm.szDevice);

			DEVMODE devm;
			ZeroMemory(&devm, sizeof(DEVMODE));
			devm.dmSize = sizeof(DEVMODE);
			if(EnumDisplaySettingsEx(mm.szDevice, ENUM_CURRENT_SETTINGS, &devm, EDS_ROTATEDMODE)){
				Log(ENG_LOG_DEBUG, "monitor[%d] =  - EnumDisplaySettingsEx [%d bit, %d hz, orientation %s (%x)]", *Count, devm.dmBitsPerPel, devm.dmDisplayFrequency, ((devm.dmDisplayOrientation == DMDO_90) || (devm.dmDisplayOrientation == DMDO_270))?"PORTRAIT":"LANDSCAPE", devm.dmDisplayOrientation);
			}

			HDC source_hdc = CreateDC(NULL, mm.szDevice, NULL, NULL);
			if (source_hdc) {
				int logicalWidth = GetDeviceCaps(source_hdc, HORZRES);
				int logicalHeight = GetDeviceCaps(source_hdc, VERTRES);
				Log(ENG_LOG_DEBUG, "GetDeviceCaps: [RES %d x %d]", logicalWidth, logicalHeight);
				int physicalWidth = GetDeviceCaps(source_hdc, DESKTOPHORZRES);
				int physicalHeight = GetDeviceCaps(source_hdc, DESKTOPVERTRES);
				Log(ENG_LOG_DEBUG, "GetDeviceCaps: [DESKTOP %d x %d]", physicalWidth, physicalHeight);
				DeleteDC(source_hdc);
			}
		}
	}

    return TRUE;
}

void CQuadManager::FindMonitorInfo()
{
    int Count = 0;
	Log(ENG_LOG_DEBUG, "Quad size = [X=%d  Y=%d  W=%d  H=%d]", g_config.m_nOffsetX, g_config.m_nOffsetY, g_config.m_nQuadWidth, g_config.m_nQuadHeight);

	if (EnumDisplayMonitors(NULL, NULL, MonitorEnumProc, (LPARAM)&Count)){
		Log(ENG_LOG_DEBUG, "number of monitors = %d", Count);


		//per prendere l'indice corretto del monitor (quello identificato dalle Impostazioni schermo di Windows)
		//bisogna far ricorso all'SDL
		if( SDL_Init( SDL_INIT_VIDEO ) < 0 )
		{
			Log(ENG_LOG_DEBUG, "Unable to init SDL: %s", SDL_GetError());
			return;
		}
		int n_mon = SDL_GetNumVideoDisplays();
		Log(ENG_LOG_DEBUG,"SDL_GetNumVideoDisplays %d ", n_mon);

		SDL_Rect r;
		for(int k=0; k<n_mon; k++){
			if (SDL_GetDisplayBounds(k, &r) != 0) {
				Log(ENG_LOG_DEBUG,"SDL_GetDisplayBounds failed: %s", SDL_GetError());
				break;
			}
			Log(ENG_LOG_DEBUG,"SDL monitor info %d - [%d,%d - %dx%d]", k, r.x, r.y, r.w, r.h);
			if((g_config.m_monitor_info.positionLeft==r.x)&&
				(g_config.m_monitor_info.positionTop==r.y)&&
				(g_config.m_monitor_info.logicalWidth==r.w)&&
				(g_config.m_monitor_info.logicalHeight==r.h)){
					g_config.m_monitor_info.id = k+1;
			}
		}
		SDL_Quit();

		GetDisplayDevices();

        return;
	}



	Log(ENG_LOG_ERR,"EnumDisplayMonitors failed");
}
void CQuadManager::FindPrimaryDesktopInfo()
{
    HDC source_hdc = GetDC(NULL);
    if (source_hdc) {

		int horzres = GetDeviceCaps(source_hdc, HORZRES);
		int vertres = GetDeviceCaps(source_hdc, VERTRES);
		Log(ENG_LOG_DEBUG, "GetDeviceCaps: [RES %d x %d]", horzres, vertres);
		int desktophorzres = GetDeviceCaps(source_hdc, DESKTOPHORZRES);
		int desktopvertres = GetDeviceCaps(source_hdc, DESKTOPVERTRES);
		Log(ENG_LOG_DEBUG, "GetDeviceCaps: [DESKTOP %d x %d]", desktophorzres, desktopvertres);

		/* desktop -- get the right height and width for scaling DPI */
		RECT virtual_rect;		
		virtual_rect.left = GetSystemMetrics(SM_XVIRTUALSCREEN);
		virtual_rect.top = GetSystemMetrics(SM_YVIRTUALSCREEN);
		virtual_rect.right = (virtual_rect.left + GetSystemMetrics(SM_CXVIRTUALSCREEN)) * desktophorzres / horzres;
		virtual_rect.bottom = (virtual_rect.top + GetSystemMetrics(SM_CYVIRTUALSCREEN)) * desktopvertres / vertres;

		if(g_config.m_nQuadWidth < 0){
			g_config.m_nQuadWidth = virtual_rect.right - virtual_rect.left;
			g_config.m_nOffsetX = virtual_rect.left;
		}
		if(g_config.m_nQuadHeight < 0){ 
			g_config.m_nQuadHeight = virtual_rect.bottom - virtual_rect.top;
			g_config.m_nOffsetY = virtual_rect.top;
		}

		Log(ENG_LOG_DEBUG, "GetDeviceCaps: virtual_rect - [VIRTUAL X=%d  Y=%d  W=%d  H=%d]", virtual_rect.left, virtual_rect.top, virtual_rect.right-virtual_rect.left, virtual_rect.bottom-virtual_rect.top);
	}else{
		Log(ENG_LOG_ERR, "FindPrimaryDesktopInfo GetDC(NULL) failed: we try with EnumDisplayMonitors");
		FindMonitorInfo();
	}
}

void CQuadManager::SaveLastConfig()
{
	std::string inst = "";
	if(g_config.m_nInstance > 0)
		inst = std::string("_") + CStringUtil::to_string(g_config.m_nInstance);
	string sConfig = std::string("_last") + inst;

	try
	{
		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);

		char sDestDir[MAX_PATH];
		sprintf(sDestDir, "%s%s%s%s\0\0", g_config.m_sHomeDir.c_str(), ARCHIVE_SUBDIR, STATUS_SUBDIR, sConfig.c_str());
		std::string dest = string(sDestDir);
		std::replace(dest.begin(), dest.end(), '/', '\\');

		char sSrcDir[MAX_PATH];
		sprintf(sSrcDir, "%s%s*\0\0", g_config.m_sHomeDir.c_str(), STATUS_SUBDIR);

		SHFILEOPSTRUCT s = { 0 };
//			s.hwnd = NULL;
		s.wFunc = FO_COPY;
		s.pTo = dest.c_str();
		s.pFrom = sSrcDir;
		s.fFlags = FOF_SILENT | FOF_NOCONFIRMMKDIR | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_NO_UI;
		int ret = SHFileOperation( &s );


		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);

		if( ret == 0){
			Log(ENG_LOG_NOTICE, "copiato  %s  -->  %s", sSrcDir, dest.c_str());
		}else{
			Log(ENG_LOG_WARNING, "%s non copiato in  %s  (ret=%02X)", sSrcDir, dest.c_str(), ret);
		}
		return;
	}catch(...)
	{
		Log(ENG_LOG_WARNING, "Eccezione in SaveLastConfig");
		//si sbloccano i thread
		pthread_mutex_unlock(&m_mutex);
		return;
	}

	return;
}
void CQuadManager::RestoreLastConfig()
{
	std::string inst = "";
	if(g_config.m_nInstance > 0)
		inst = std::string("_") + CStringUtil::to_string(g_config.m_nInstance);
	string sConfig = std::string("_last") + inst;

	std::string path = g_config.m_sHomeDir + string(ARCHIVE_SUBDIR) + string(STATUS_SUBDIR) + sConfig;
	std::replace(path.begin(), path.end(), '/', '\\');

	struct stat filestatus;
	if ( stat(path.c_str(), &filestatus) != 0) {
		Log(ENG_LOG_ERR, "Impossibile trovare la directory %s", path.c_str());
		return;
	}

	if(!CTlabConfig::FileSetParam(g_config.m_sConfigFile.c_str(), "archive_config", sConfig.c_str())){
		Log(ENG_LOG_EMERG, "fallito il salvataggio del parametro [archive_config=%s] in %s", sConfig.c_str(), g_config.m_sConfigFile.c_str());
		return;
	}
	Log(ENG_LOG_NOTICE, "comandato un ripristino di configurazione da  %s", sConfig.c_str());
	SetNeedRestart();
	return;
}

void CQuadManager::PrintViewerRollingInfo(struct mg_connection *conn, CViewerManager* pViewer){
	if((pViewer==NULL)||(pViewer->GetRollingUrl().empty()))
		return;

 	Log(ENG_LOG_DEBUG, "PrintViewerRollingInfo [%s]", pViewer->GetRollingUrl().c_str());
	rapidxml::xml_document<> doc;

    try
    {
		// Parse the xml into doc 
		rapidxml::file<> xmlFile(pViewer->GetRollingUrl().c_str()); // Default template is char
//		doc.parse<0x10>(xmlFile.data()); //parse_no_utf8
		doc.parse<0>(xmlFile.data()); 
		Log(ENG_LOG_DEBUG, "loading rolling from %s [size: %d]", pViewer->GetRollingUrl().c_str(), xmlFile.size());

		rapidxml::xml_node<> * root_node;

		// Find our root node
		root_node = doc.first_node("TLCLIST");
		if(root_node)
		{
			mg_printf(conn, "<rolling_info");
			for (rapidxml::xml_attribute<> *attr = root_node->first_attribute();
				 attr; attr = attr->next_attribute())
			{
//				mg_printf(conn, " %s=\"%s\"", attr->name(), attr->value());
				mg_printf(conn, " %s=\"%s\"", attr->name(), utf8_encode(std::string(attr->value())).c_str());
			}
			mg_printf(conn, " >\r\n");


			// Iterate over the <TLC> nodes
			rapidxml::xml_node<> * tlc_node = root_node->first_node("TLC");
			for ( ; tlc_node; tlc_node = tlc_node->next_sibling())
			{
				rapidxml::xml_attribute<> * url = tlc_node->first_attribute("url");
				if(url == NULL){
					continue;
				}
				std::string t_url = utf8_encode(std::string(url->value()));

				mg_printf(conn, "<tlc url=\"%s\" ", t_url.c_str());



				rapidxml::xml_attribute<> * c_tel = tlc_node->first_attribute("c_tel");
				std::string t_c_tel = "";
				if(c_tel != NULL){
					t_c_tel = std::string(c_tel->value());
				}
				mg_printf(conn, "c_tel=\"%s\" ", t_c_tel.c_str());
				
				rapidxml::xml_attribute<> * t_des = tlc_node->first_attribute("t_des");
				std::string t_t_des = "";
				if(t_des != NULL){
					t_t_des = utf8_encode(std::string(t_des->value()));
				}
				mg_printf(conn, "t_des=\"%s\" ", t_t_des.c_str());

				rapidxml::xml_attribute<> * tunnel_url = tlc_node->first_attribute("tunnel_url");
				if(tunnel_url != NULL){
					std::string t_tunnel_url = utf8_encode(std::string(tunnel_url->value()));
					mg_printf(conn, "tunnel_url=\"%s\" ", t_tunnel_url.c_str());
				}
				
				rapidxml::xml_attribute<> * duration = tlc_node->first_attribute("duration");
				if(duration != NULL){
					mg_printf(conn, "duration=\"%s\" ", duration->value());
				}else{
					mg_printf(conn, "duration=\"60\" ");
				}
				Log(ENG_LOG_DEBUG, "<TLC c_tel='%s' url='%s' t_des='%s'>", t_c_tel.c_str(), t_url.c_str(), t_t_des.c_str());

				mg_printf(conn, "/>\r\n");
			}
		}else{
			mg_printf(conn, "<rolling_info>\r\n");
		}
		mg_printf(conn, "</rolling_info>\r\n");
		doc.clear();
    }
    catch (const std::runtime_error& e)
    {
 		Log(ENG_LOG_ERR, "PrintViewerRollingInfo [%s]. Runtime error: %s", pViewer->GetRollingUrl().c_str(), e.what());
		return;
    }
    catch (const rapidxml::parse_error& e)
    {
 		Log(ENG_LOG_ERR, "PrintViewerRollingInfo [%s]. Parse error: %s", pViewer->GetRollingUrl().c_str(), e.what());
		return;
    }
    catch (const std::exception& e)
    {
 		Log(ENG_LOG_ERR, "PrintViewerRollingInfo [%s]. Error: %s", pViewer->GetRollingUrl().c_str(), e.what());
		return;
    }
    catch (...)
    {
 		Log(ENG_LOG_ERR, "PrintViewerRollingInfo [%s]. An unknown error occurred", pViewer->GetRollingUrl().c_str());
		return;
    }



}

void CQuadManager::web_manage_desktop_sender_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
	std::string sUrlBase = GetUrlBase();
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nGestione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<script language='JavaScript'>\n");
	mg_printf(conn, "	function GoTo(page) {\n");
	mg_printf(conn, "		try{\n");
	mg_printf(conn, "			window.location.href=page;\n");
	mg_printf(conn, "		}catch(e){alert(e);}\n");
	mg_printf(conn, "	}\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='1'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	if(s){
		mg_printf(conn, "						<td align'center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
		mg_printf(conn, "						<td align='right'>\n");
		mg_printf(conn, "							<form action='/logout' method='get'>\n");
		mg_printf(conn, "								<input type='hidden' name='next' value='/'>\n");
		mg_printf(conn, "								<button type='submit' value='Logout'>Logout</button>\n");
		mg_printf(conn, "							</form>\n");
		mg_printf(conn, "						</td>\n");
	}
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='left'>\n");
	mg_printf(conn, "				<form action='/' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='HomePage'>HomePage</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "			<td>&nbsp;</td>\n");
	mg_printf(conn, "		</tr>\n");
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if (m_pDesktopSender != NULL){
		mg_printf(conn, "		<tr>\n");
		mg_printf(conn, "			<td>CONFIGURAZIONE DESKTOP SENDER: </td>\n");
		mg_printf(conn, "			<td>\n");
		if (m_pDesktopSender->IsIdle()){
			mg_printf(conn, "				<form action='/desktop_sender/start' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "					<table cellpadding='5' border='0' cellspacing='5'>\n");
			mg_printf(conn, "						<tr>\n");
			mg_printf(conn, "							<td>Status: Idle\n");
			mg_printf(conn, "							</td>\n");
			mg_printf(conn, "						</tr>\n");
			mg_printf(conn, "						<tr>\n");
			mg_printf(conn, "							<td>\n");
			mg_printf(conn, "								<input type='radio' name='static' value='1' checked='checked'>Static session\n");
			mg_printf(conn, "							</td>\n");
			mg_printf(conn, "						</tr>\n");
			mg_printf(conn, "						<tr>\n");
			mg_printf(conn, "							<td>\n");
			mg_printf(conn, "								<input type='radio' name='static' value='0'>Dynamic session\n");
			mg_printf(conn, "							</td>\n");
			mg_printf(conn, "						</tr>\n");
			mg_printf(conn, "						<tr>\n");
			mg_printf(conn, "							<td>\n");
			mg_printf(conn, "								Videoaddr:<input type='text' size='10' name='videoaddr' value=''>\n");
			mg_printf(conn, "							</td>\n");
			mg_printf(conn, "						</tr>\n");
			mg_printf(conn, "						<tr>\n");
			mg_printf(conn, "							<td>\n");
			mg_printf(conn, "								Port:<input type='text' size='10' name='videoport' value='%d'>\n", g_config.m_nDesktopSenderDestVideoPort);
			mg_printf(conn, "							</td>\n");
			mg_printf(conn, "						</tr>\n");
			mg_printf(conn, "						<tr>\n");
			mg_printf(conn, "							<td>\n");
			mg_printf(conn, "								<button type='submit' value='Start'>Start</button>\n");
			mg_printf(conn, "							</td>\n");
			mg_printf(conn, "						</tr>\n");
			mg_printf(conn, "					</table>\n");
			mg_printf(conn, "				</form>\n");

		}else{
			mg_printf(conn, "				<form action='/desktop_sender/stop' method='get' target='frame_risultato'>\n");
			mg_printf(conn, "					<table cellpadding='5' border='0' cellspacing='5'>\n");
			mg_printf(conn, "						<tr>\n");
			mg_printf(conn, "							<td style=\"background-color:#2e2\">Status: Active\n");
			mg_printf(conn, "							</td>\n");
			mg_printf(conn, "						</tr>\n");
			mg_printf(conn, "						<tr>\n");
			mg_printf(conn, "							<td>\n");
			mg_printf(conn, "								Session: %s\n", m_pDesktopSender->IsStatic()?"static":"dynamic");
			mg_printf(conn, "							</td>\n");
			mg_printf(conn, "						</tr>\n");
			mg_printf(conn, "						<tr>\n");
			mg_printf(conn, "							<td>\n");
			mg_printf(conn, "								Address: %s  -  Port: %d\n", m_pDesktopSender->GetVideoAddr().c_str(), m_pDesktopSender->GetVideoPort());
			mg_printf(conn, "							</td>\n");
			mg_printf(conn, "						</tr>\n");
			if(!m_pDesktopSender->IsStatic()){
				mg_printf(conn, "						<tr>\n");
				mg_printf(conn, "							<td>\n");
				mg_printf(conn, "								Heartbeat: %s\n", m_pDesktopSender->GetHbtMsg().c_str());
				mg_printf(conn, "							</td>\n");
				mg_printf(conn, "						</tr>\n");
			}
			mg_printf(conn, "						<tr>\n");
			mg_printf(conn, "							<td>\n");
			mg_printf(conn, "								<button type='submit' value='Stop'>Stop</button>\n");
			mg_printf(conn, "							</td>\n");
			mg_printf(conn, "						</tr>\n");
			mg_printf(conn, "					</table>\n");
			mg_printf(conn, "				</form>\n");

		}
		mg_printf(conn, "			</td>\n");
		mg_printf(conn, "		</tr>\n");
	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

void CQuadManager::web_manage_repeater_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
	std::string sUrlBase = GetUrlBase();
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nGestione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<script language='JavaScript'>\n");
	mg_printf(conn, "	function GoTo(page) {\n");
	mg_printf(conn, "		try{\n");
	mg_printf(conn, "			window.location.href=page;\n");
	mg_printf(conn, "		}catch(e){alert(e);}\n");
	mg_printf(conn, "	}\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='1'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	if(s){
		mg_printf(conn, "						<td align'center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
		mg_printf(conn, "						<td align='right'>\n");
		mg_printf(conn, "							<form action='/logout' method='get'>\n");
		mg_printf(conn, "								<input type='hidden' name='next' value='/'>\n");
		mg_printf(conn, "								<button type='submit' value='Logout'>Logout</button>\n");
		mg_printf(conn, "							</form>\n");
		mg_printf(conn, "						</td>\n");
	}
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='left'>\n");
	mg_printf(conn, "				<form action='/' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='HomePage'>HomePage</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "			<td>&nbsp;</td>\n");
	mg_printf(conn, "		</tr>\n");
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if (m_pUdpStreamRepeaterArray != NULL){
		mg_printf(conn, "		<tr>\n");
		mg_printf(conn, "			<td>CONFIGURAZIONE REPEATER: </td>\n");
		mg_printf(conn, "			<td>\n");
		mg_printf(conn, "					<table cellpadding='5' border='0' cellspacing='5'>\n");
		int k=0;
		for (int i=0; i<MAX_NUM_REPEATERS;i++){
			if(m_pUdpStreamRepeaterArray[i] != NULL){
				if(k%4 == 0)
					mg_printf(conn, "		<tr>\n");
				if(m_pUdpStreamRepeaterArray[i]->IsFree())
					mg_printf(conn, "			<td style=\"background-color:#2e2\">\n");
				else
					mg_printf(conn, "			<td style=\"background-color:#e22\">\n");
				mg_printf(conn, "				<form action='repeater_config' method='get'>\n");
				mg_printf(conn, "					<input type='hidden' name='repeater_id' value='%d'>\n", i);
				mg_printf(conn, "					<button type='submit' value='repeater %d'>repeater %d</button>\n", i, i);
				mg_printf(conn, "				</form>\n");
				mg_printf(conn, "			</td>\n");
				k++;
				if((k%4 == 0)||(i==(MAX_NUM_REPEATERS-1)))
					mg_printf(conn, "		</tr>\n");
			}
		}
		mg_printf(conn, "					</table>\n");
		mg_printf(conn, "			</td>\n");
		mg_printf(conn, "		</tr>\n");
	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> RESET DEI REPEATER: </td>\n");
	mg_printf(conn, "			<td>\n");
	mg_printf(conn, "					<form action='/repeater/reset' method='get' target='frame_risultato'>\n");
	mg_printf(conn, "					<button type='submit' value='Reset: libera tutti i repeater'>Reset: libera tutti i repeater</button>\n");
	mg_printf(conn, "					</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

void CQuadManager::web_manage_repeater_config_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
	string sRepeater_id;
	int nRepeaterId;
	if((request_info->query_string)&&(m_pUdpStreamRepeaterArray!=NULL))
	{
		try{
			sRepeater_id = web_get_param(request_info, "repeater_id");
			if ( sRepeater_id.empty() || (!CStringUtil::is_number(sRepeater_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di repeater senza il parametro 'repeater_id'");
				web_redirect_to(conn, "/", NULL);
				return;
			}
			nRepeaterId = atoi(sRepeater_id.c_str());
			
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_repeater_config_page");
			web_redirect_to(conn, "/", NULL);
			return;
		}
		try
		{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
			if (nRepeaterId >= MAX_NUM_REPEATERS){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di repeater per 'repeater_id' inesistente: %d", nRepeaterId);
				web_redirect_to(conn, "/", NULL);
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
			mg_printf(conn, "%s", "Content-Type: text/html\r\n");
			mg_printf(conn, "%s", "Cache: no-cache\r\n");
			if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
				mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
			}
			mg_printf(conn, "\r\n");
			mg_printf(conn, "<!doctype html>\n");
			mg_printf(conn, "<html>\n");
			mg_printf(conn, "<head>\n");
			mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
			mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
			mg_printf(conn, "<title>\nGestione Repeater %d del Display Node %s</title>\n", nRepeaterId, g_config.m_sQuadAddress.c_str());
			mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
			mg_printf(conn, "</head>\n");
			mg_printf(conn, "<body class='thebody'>\n");

			mg_printf(conn, "<table>\n");		
//			mg_printf(conn, "<table border='0' width='100%%' cellpadding='5' cellspacing='5'>\n");
			mg_printf(conn, "	<tr>\n");
			mg_printf(conn, "		<td colspan='2' width='100%%' nowrap>Repeater %d (ver. %s)</td>\n", nRepeaterId, m_sAgentVersion.c_str());
			if(s){
				mg_printf(conn, "		<td colspan='5' align='center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
				mg_printf(conn, "		<td colspan='1' align='right'>\n");
				mg_printf(conn, "			<form action='/logout' method='get'>\n");
				mg_printf(conn, "				<input type='hidden' name='next' value='/'>\n");
				mg_printf(conn, "				<button type='submit' value='Logout'>Logout</button>\n");
				mg_printf(conn, "			</form>\n");
				mg_printf(conn, "		</td>\n");
			}
			mg_printf(conn, "	</tr>\n");
			mg_printf(conn, "</table>\n");
			if (m_pUdpStreamRepeaterArray[nRepeaterId]!=NULL){


				std::string ipv4 = g_config.m_sQuadAddress;
				std::string sOutputVideoAddr = "";
				try{
					std::vector<std::string> octects = CStringUtil::split(ipv4, ".");
					for(int i=0; i< octects.size(); i++){
						if(i==0)
							sOutputVideoAddr = std::string("224");
						else
							sOutputVideoAddr += std::string(".") + octects[i];
					}
				}catch(...){}
				int nOutputVideoPort = g_config.m_nStartRepeaterOutputPort + (nRepeaterId * 2);
				int nInputVideoPort = g_config.m_nStartRepeaterInputPort + (nRepeaterId * 2);
				std::string sHbtMsg = g_config.GenerateUuid();

				if (m_pUdpStreamRepeaterArray[nRepeaterId]->IsFree()){
					mg_printf(conn, "<form action='/repeater/start' method='get' target='frame_risultato'>\n");
					mg_printf(conn, "<input type='hidden' name='id' value='%d'>\n", nRepeaterId);
					mg_printf(conn, "<input type='hidden' name='direct' value='0'>\n");
					mg_printf(conn, "<table border='0' width='100%%' cellpadding='5' cellspacing='5'>\n");
					mg_printf(conn, "<tr>\n");
					mg_printf(conn, "	<th>&nbsp;</th>\n");
					mg_printf(conn, "	<th colspan='2'>Source</th>\n");
					mg_printf(conn, "	<th colspan='2'>Output</th>\n");
					mg_printf(conn, "</tr>\n");
					mg_printf(conn, "<tr>\n");
					mg_printf(conn, "<td >Type UDP to UDP</td>\n");
					mg_printf(conn, "<td>videoaddr:<input type='text' size='20' name='videoaddr' value='%s'></td>\n", g_config.m_sQuadAddress.c_str());
					mg_printf(conn, "<td>videoport:<input type='text' size='8' name='videoport' value='%d'></td>\n", nInputVideoPort);
					mg_printf(conn, "<td>videoaddr:<input type='text' size='20' name='output_videoaddr' value='%s'></td>\n", sOutputVideoAddr.c_str());
					mg_printf(conn, "<td>videoport:<input type='text' size='8' name='output_videoport' value='%d'></td>\n", nOutputVideoPort);
					mg_printf(conn, "</tr>\n");
					mg_printf(conn, "<tr>\n");
					mg_printf(conn, "<td >Type RTSP to UDP</td>\n");
					mg_printf(conn, "<td colspan='2'>url:<input type='text' size='70' name='rtsp_url' value=''></td>\n");
					mg_printf(conn, "<td >Persitance <select name='static' id='static'>\n");
					mg_printf(conn, "	<option value='0'>Dynamic</option>\n");
					mg_printf(conn, "	<option value='1' selected>Static</option>\n");
					mg_printf(conn, "</select></td>\n");
					mg_printf(conn, "<td colspan='1'>heartbeat msg:<input type='text' size='70' name='hbt_msg' value='%s'></td>\n", sHbtMsg.c_str());
					mg_printf(conn, "</tr>\n");
					mg_printf(conn, "<tr>\n");
					mg_printf(conn, "<td >Type Generic source to UDP</td>\n");
					mg_printf(conn, "<td colspan='2'>url:<input type='text' size='70' name='generic_url' value=''></td>\n");
					mg_printf(conn, "</tr>\n");
					mg_printf(conn, "<tr>\n");
					mg_printf(conn, "<td >Type SRT source to UDP</td>\n");
					mg_printf(conn, "<td colspan='2'>url:<input type='text' size='70' name='srt_url' value=''></td>\n");
					mg_printf(conn, "</tr>\n");
					mg_printf(conn, "<tr>\n");
					mg_printf(conn, "<td >Source Heartbeat</td>\n");
					mg_printf(conn, "<td colspan='2'>url:<input type='text' size='70' name='hbt_url' value=''></td>\n");
					mg_printf(conn, "<td colspan='2' align='right'><button type='submit' value='Avvia'>Avvia</button></td>\n");
					mg_printf(conn, "</tr>\n");
					mg_printf(conn, "</table>\n");

					mg_printf(conn, "</form>");
				}else{
					mg_printf(conn, "<form action='/repeater/stop' method='get' target='frame_risultato'>\n");
					mg_printf(conn, "<input type='hidden' name='id' value='%d'>\n", nRepeaterId);
					mg_printf(conn, "<table border='0' width='90%%' cellpadding='5' cellspacing='5'>\n");
					mg_printf(conn, "<tr>\n");
					mg_printf(conn, "	<th>&nbsp;</th>\n");
					mg_printf(conn, "	<th colspan='1' align='left'>Source</th>\n");
					mg_printf(conn, "	<th colspan='1' align='left'>Output</th>\n");
					mg_printf(conn, "</tr>\n");
					mg_printf(conn, "<tr>\n");
					if(m_pUdpStreamRepeaterArray[nRepeaterId]->GetRepeatType()==UDP2UDP_REPEAT){
						mg_printf(conn, "<td >Type UDP to UDP</td>\n");
						mg_printf(conn, "<td>videoaddr: %s</td>\n", m_pUdpStreamRepeaterArray[nRepeaterId]->GetVideoAddr().c_str());
					}else if(m_pUdpStreamRepeaterArray[nRepeaterId]->GetRepeatType()==RTSP2UDP_REPEAT){
						mg_printf(conn, "<td >Type RTSP to UDP</td>\n");
						mg_printf(conn, "<td colspan='1'>url: %s</td>\n", m_pUdpStreamRepeaterArray[nRepeaterId]->GetUrl().c_str());
					}else if(m_pUdpStreamRepeaterArray[nRepeaterId]->GetRepeatType()==GENERIC2UDP_REPEAT){
						mg_printf(conn, "<td >Type Generic source to UDP</td>\n");
						mg_printf(conn, "<td colspan='1'>url: %s</td>\n", m_pUdpStreamRepeaterArray[nRepeaterId]->GetUrl().c_str());
					}else if(m_pUdpStreamRepeaterArray[nRepeaterId]->GetRepeatType()==SRT2UDP_REPEAT){
						mg_printf(conn, "<td >Type SRT source to UDP</td>\n");
						mg_printf(conn, "<td colspan='1'>url: %s</td>\n", m_pUdpStreamRepeaterArray[nRepeaterId]->GetUrl().c_str());
					}
					mg_printf(conn, "<td>videoaddr: %s</td>\n", m_pUdpStreamRepeaterArray[nRepeaterId]->GetOutputVideoAddr().c_str());
					mg_printf(conn, "</tr>\n");
					mg_printf(conn, "<tr>\n");
					if(m_pUdpStreamRepeaterArray[nRepeaterId]->GetRepeatType()==UDP2UDP_REPEAT){
						mg_printf(conn, "<td >&nbsp;</td>\n");
						mg_printf(conn, "<td>videoport: %d</td>\n", m_pUdpStreamRepeaterArray[nRepeaterId]->GetVideoPort());
					}else if(m_pUdpStreamRepeaterArray[nRepeaterId]->GetRepeatType()==RTSP2UDP_REPEAT){
						mg_printf(conn, "<td colspan='2'>&nbsp;</td>\n");
					}else if(m_pUdpStreamRepeaterArray[nRepeaterId]->GetRepeatType()==GENERIC2UDP_REPEAT){
						mg_printf(conn, "<td colspan='2'>&nbsp;</td>\n");
					}
					mg_printf(conn, "<td>videoport: %d</td>\n", m_pUdpStreamRepeaterArray[nRepeaterId]->GetOutputVideoPort());
					mg_printf(conn, "</tr>\n");
					if(!m_pUdpStreamRepeaterArray[nRepeaterId]->GetHbtUrl().empty()){
						mg_printf(conn, "<tr>\n");
						mg_printf(conn, "<td >Source Heartbeat</td>\n");
						mg_printf(conn, "<td colspan='2'>url: %s</td>\n", m_pUdpStreamRepeaterArray[nRepeaterId]->GetHbtUrl().c_str());
						mg_printf(conn, "</tr>\n");
					}

					mg_printf(conn, "<tr>\n");
					if(m_pUdpStreamRepeaterArray[nRepeaterId]->IsStatic()){
						mg_printf(conn, "<td >Static Persistance</td>\n");
						mg_printf(conn, "<td >&nbsp;</td>\n");
					}else{
						mg_printf(conn, "<td >Dynamic Persistance</td>\n");
						mg_printf(conn, "<td colspan='1'>heartbeat msg: %s</td>\n", m_pUdpStreamRepeaterArray[nRepeaterId]->GetHbtMsg().c_str());
					}
					mg_printf(conn, "</tr>\n");
					mg_printf(conn, "<tr>\n");
					if(m_pUdpStreamRepeaterArray[nRepeaterId]->IsDirect())
						mg_printf(conn, "<td >Direct connection </td>\n");
					else
						mg_printf(conn, "<td >&nbsp;</td>\n");


					mg_printf(conn, "<td><button type='submit' value='Stop'>Stop</button></td>\n");

					mg_printf(conn, "</tr>\n");
					mg_printf(conn, "</table>\n");
					mg_printf(conn, "</form>");
				}

			}
			mg_printf(conn, "<table>\n");

			mg_printf(conn, "		<tr>\n");
			mg_printf(conn, "			<td> Risposta comando: </td>\n");
			mg_printf(conn, "			<td colspan='3'>\n");
			mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
			mg_printf(conn, "			</td>\n");
			mg_printf(conn, "		</tr>\n");

			mg_printf(conn, "</table>\n");
				
			mg_printf(conn, "<br><hr>");
			mg_printf(conn, "<form action='/' method='get'>\n");
			mg_printf(conn, "	<button type='submit' value='HomePage'>HomePage</button>\n");
			mg_printf(conn, "</form>\n");
				
			mg_printf(conn, "</body>\n");
			mg_printf(conn, "</html>\n");

			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			
			
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_viewer_request");
			web_redirect_to(conn, "/", NULL);
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else{
		web_redirect_to(conn, "/", NULL);
	}
	return;
}
void CQuadManager::web_manage_notifier_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
	std::string sUrlBase = GetUrlBase();
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>\nGestione Display Node %s</title>\n", g_config.m_sQuadAddress.c_str());
	mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<script language='JavaScript'>\n");
	mg_printf(conn, "	function GoTo(page) {\n");
	mg_printf(conn, "		try{\n");
	mg_printf(conn, "			window.location.href=page;\n");
	mg_printf(conn, "		}catch(e){alert(e);}\n");
	mg_printf(conn, "	}\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "	<table border='1'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td colspan='2'>\n");
	mg_printf(conn, "				<table width='100%%' border='0'>\n");
	mg_printf(conn, "					<tr>\n");
	if(s){
		mg_printf(conn, "						<td align'center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
		mg_printf(conn, "						<td align='right'>\n");
		mg_printf(conn, "							<form action='/logout' method='get'>\n");
		mg_printf(conn, "								<input type='hidden' name='next' value='/'>\n");
		mg_printf(conn, "								<button type='submit' value='Logout'>Logout</button>\n");
		mg_printf(conn, "							</form>\n");
		mg_printf(conn, "						</td>\n");
	}
	mg_printf(conn, "					</tr>\n");
	mg_printf(conn, "				</table>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='left'>\n");
	mg_printf(conn, "				<form action='/' method='get'>\n");
	mg_printf(conn, "					<button type='submit' value='HomePage'>HomePage</button>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "			<td>&nbsp;</td>\n");
	mg_printf(conn, "		</tr>\n");
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	if (m_pUnitinfoNotifierArray != NULL){
		mg_printf(conn, "		<tr>\n");
		mg_printf(conn, "			<td>CONFIGURAZIONE UNITINFO NOTIFIER: </td>\n");
		mg_printf(conn, "			<td>\n");
		mg_printf(conn, "					<table cellpadding='5' border='0' cellspacing='5'>\n");
		int k=0;
		for (int i=0; i<MAX_NUM_NOTIFIERS;i++){
			if(m_pUnitinfoNotifierArray[i] != NULL){
				if(k%4 == 0)
					mg_printf(conn, "		<tr>\n");
				if(m_pUnitinfoNotifierArray[i]->IsFree())
					mg_printf(conn, "			<td style=\"background-color:#2e2\">\n");
				else if(m_pUnitinfoNotifierArray[i]->IsSleeping())
					mg_printf(conn, "			<td style=\"background-color:#ffb000\">\n");
				else
					mg_printf(conn, "			<td style=\"background-color:#e22\">\n");
				mg_printf(conn, "				<form action='notifier_config' method='get'>\n");
				mg_printf(conn, "					<input type='hidden' name='notifier_id' value='%d'>\n", i);
				mg_printf(conn, "					<button type='submit' value='notifier %d'>notifier %d</button>\n", i, i);
				mg_printf(conn, "				</form>\n");
				mg_printf(conn, "			</td>\n");
				k++;
				if((k%4 == 0)||(i==(MAX_NUM_NOTIFIERS-1)))
					mg_printf(conn, "		</tr>\n");
			}
		}
		mg_printf(conn, "					</table>\n");
		mg_printf(conn, "			</td>\n");
		mg_printf(conn, "		</tr>\n");
	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);

	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> Risposta comando: </td>\n");
	mg_printf(conn, "			<td colspan='1'>\n");
	mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "		</tr>\n");

	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

void CQuadManager::web_manage_notifier_config_page(struct mg_connection *conn, const struct mg_request_info *request_info, struct session *s)
{
	string sNotifier_id;
	int nNotifierId;
	if((request_info->query_string)&&(m_pUnitinfoNotifierArray!=NULL))
	{
		try{
			sNotifier_id = web_get_param(request_info, "notifier_id");
			if ( sNotifier_id.empty() || (!CStringUtil::is_number(sNotifier_id))) {
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di notifier senza il parametro 'notifier_id'");
				web_redirect_to(conn, "/", NULL);
				return;
			}
			nNotifierId = atoi(sNotifier_id.c_str());
			
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_notifier_config_page");
			web_redirect_to(conn, "/", NULL);
			return;
		}
		try
		{
			//si bloccano gli altri thread
			pthread_mutex_lock(&m_mutex);
			if (nNotifierId >= MAX_NUM_NOTIFIERS){
				Log(ENG_LOG_WARNING, "Ricevuta una richiesta di notifier per 'notifier_id' inesistente: %d", nNotifierId);
				web_redirect_to(conn, "/", NULL);
				//si sbloccano i thread
				pthread_mutex_unlock(&m_mutex);
				return;
			}

			mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
			mg_printf(conn, "%s", "Content-Type: text/html\r\n");
			mg_printf(conn, "%s", "Cache: no-cache\r\n");
			if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
				mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
			}
			mg_printf(conn, "\r\n");
			mg_printf(conn, "<!doctype html>\n");
			mg_printf(conn, "<html>\n");
			mg_printf(conn, "<head>\n");
			mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
			mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
			mg_printf(conn, "<title>\nGestione Unitinfo Notifier %d del Display Node %s</title>\n", nNotifierId, g_config.m_sQuadAddress.c_str());
			mg_printf(conn, "<link rel='stylesheet' type='text/css' href='style.css'>\n");
			mg_printf(conn, "</head>\n");
			mg_printf(conn, "<body class='thebody'>\n");

			mg_printf(conn, "<table>\n");		
			mg_printf(conn, "	<tr>\n");
			mg_printf(conn, "		<td width='100%%' nowrap>Notifier %d (ver. %s)</td>\n", nNotifierId, m_sAgentVersion.c_str());
			if(s){
				mg_printf(conn, "		<td align='center' nowrap>utente: %s</td>\n", s->user.empty() ? "Guest" : s->user.c_str());
				mg_printf(conn, "		<td align='right'>\n");
				mg_printf(conn, "			<form action='/logout' method='get'>\n");
				mg_printf(conn, "				<input type='hidden' name='next' value='/'>\n");
				mg_printf(conn, "				<button type='submit' value='Logout'>Logout</button>\n");
				mg_printf(conn, "			</form>\n");
				mg_printf(conn, "		</td>\n");
			}
			mg_printf(conn, "	</tr>\n");
			mg_printf(conn, "</table>\n");
			if (m_pUnitinfoNotifierArray[nNotifierId]!=NULL){


				std::string ipv4 = g_config.m_sQuadAddress;

				if (m_pUnitinfoNotifierArray[nNotifierId]->IsFree())
					mg_printf(conn, "<form action='/notify/start' method='get' target='frame_risultato'>\n");
				else
					mg_printf(conn, "<form action='/notify/stop' method='get' target='frame_risultato'>\n");
				mg_printf(conn, "<input type='hidden' name='id' value='%d'>\n", nNotifierId);
				mg_printf(conn, "<table border='0' width='100%%' cellpadding='5' cellspacing='5'>\n");
				mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<td >Service name</td>\n");
				mg_printf(conn, "<td ><input type='text' size='15' name='service' value='%s'></td>\n", m_pUnitinfoNotifierArray[nNotifierId]->GetServiceName().c_str());
				mg_printf(conn, "</tr>\n");
				mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<td >Service URL</td>\n");
				mg_printf(conn, "<td ><input type='text' size='70' name='url' value='%s'></td>\n", m_pUnitinfoNotifierArray[nNotifierId]->GetUrl().empty() ? "http://someurl/$ADDRESS/$PORT/notify" : m_pUnitinfoNotifierArray[nNotifierId]->GetUrl().c_str());
				mg_printf(conn, "</tr>\n");
				mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<td >Method</td>\n");
				mg_printf(conn, "<td ><select name='method' id='method'>\n");
				mg_printf(conn, "	<option value='POST' %s>POST</option>\n", m_pUnitinfoNotifierArray[nNotifierId]->IsPostNotifier() ? "selected" : "");
				mg_printf(conn, "	<option value='PUT' %s>PUT</option>\n", m_pUnitinfoNotifierArray[nNotifierId]->IsPutNotifier() ? "selected" : "");
				mg_printf(conn, "</select></td>\n");					
				mg_printf(conn, "</tr>\n");
				mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<td >Output</td>\n");
				mg_printf(conn, "<td ><select name='output' id='output'>\n");
				mg_printf(conn, "	<option value='XML' %s>XML</option>\n", m_pUnitinfoNotifierArray[nNotifierId]->IsXml() ? "selected" : "");
				mg_printf(conn, "	<option value='JSON' %s>JSON</option>\n", m_pUnitinfoNotifierArray[nNotifierId]->IsJson() ? "selected" : "");
				mg_printf(conn, "</select></td>\n");					
				mg_printf(conn, "</tr>\n");
				mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<td >POST data</td>\n");
				mg_printf(conn, "<td ><input type='text' size='70' name='postdata' value='%s'></td>\n", m_pUnitinfoNotifierArray[nNotifierId]->GetPostdata().empty() ? "$UNITINFO" : m_pUnitinfoNotifierArray[nNotifierId]->GetPostdata().c_str());
				mg_printf(conn, "</tr>\n");
				mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<td >Presentation address</td>\n");
				mg_printf(conn, "<td><input type='text' size='20' name='address' value='%s'></td>\n",  m_pUnitinfoNotifierArray[nNotifierId]->GetOutputAddr().empty() ? g_config.m_sQuadAddress.c_str() : m_pUnitinfoNotifierArray[nNotifierId]->GetOutputAddr().c_str());
				mg_printf(conn, "</tr>\n");
				mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<td >Notify loop seconds</td>\n");
				mg_printf(conn, "<td><input type='text' size='8' name='seconds' value='%d'></td>\n", m_pUnitinfoNotifierArray[nNotifierId]->GetNotifyLoopSeconds());
				mg_printf(conn, "</tr>\n");
				mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<td >Images Upload URL</td>\n");
				mg_printf(conn, "<td ><input type='text' size='70' name='imageUrl' value='%s'></td>\n", m_pUnitinfoNotifierArray[nNotifierId]->GetImageUploaderUrl().c_str());
				mg_printf(conn, "</tr>\n");
				mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<td >Persitance <select name='static' id='static'>\n");
				mg_printf(conn, "	<option value='0' %s>Dynamic</option>\n", m_pUnitinfoNotifierArray[nNotifierId]->IsStatic() ? "" : "selected");
				mg_printf(conn, "	<option value='1' %s>Static</option>\n", m_pUnitinfoNotifierArray[nNotifierId]->IsStatic() ? "selected" : "");
				mg_printf(conn, "</select></td>\n");

				if (m_pUnitinfoNotifierArray[nNotifierId]->IsFree())
					mg_printf(conn, "<td ><button type='submit' value='Avvia'>Avvia</button></td>\n");
				else
					mg_printf(conn, "<td><button type='submit' value='Stop'>Stop</button></td>\n");
				mg_printf(conn, "</tr>\n");


				mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<td >Status</td>\n");

				mg_printf(conn, "<td >\n");
				mg_printf(conn, "<table>\n");
				mg_printf(conn, "<tr>\n");
				if(m_pUnitinfoNotifierArray[nNotifierId]->IsFree())
					mg_printf(conn, "<td style=\"background-color:#2e2\">Free</td>\n");
				else if(m_pUnitinfoNotifierArray[nNotifierId]->IsSleeping())
					mg_printf(conn, "<td style=\"background-color:#ffb000\">Sleeping</td>\n");
				else
					mg_printf(conn, "<td style=\"background-color:#e22\">Active</td>\n");
				mg_printf(conn, "<td width=\"100%%\">&nbsp;</td>\n");
				mg_printf(conn, "</tr>\n");
				mg_printf(conn, "</table>\n");
				mg_printf(conn, "</td>\n");
				mg_printf(conn, "</tr>\n");


				mg_printf(conn, "<tr>\n");
				mg_printf(conn, "<td >Admitted variables</td>\n");
				mg_printf(conn, "<td>$SERVICE - $ADDRESS - $PORT - $UNITINFO</td>\n");
				mg_printf(conn, "</tr>\n");
				mg_printf(conn, "</table>\n");

				mg_printf(conn, "</form>");
			}
			mg_printf(conn, "<table>\n");

			mg_printf(conn, "		<tr>\n");
			mg_printf(conn, "			<td> Risposta comando: </td>\n");
			mg_printf(conn, "			<td colspan='3'>\n");
			mg_printf(conn, "				<iframe name='frame_risultato' id='frame_risultato' width='100%%' height='100%%' SCROLLING='yes' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='about:blank' style_zz='background-color:#B8CEE6;' ></iframe>\n");
			mg_printf(conn, "			</td>\n");
			mg_printf(conn, "		</tr>\n");

			mg_printf(conn, "</table>\n");
				
			mg_printf(conn, "<br><hr>");
			mg_printf(conn, "<form action='/' method='get'>\n");
			mg_printf(conn, "	<button type='submit' value='HomePage'>HomePage</button>\n");
			mg_printf(conn, "</form>\n");
				
			mg_printf(conn, "</body>\n");
			mg_printf(conn, "</html>\n");

			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			
			
			return;
		}catch(...)
		{
			Log(ENG_LOG_WARNING, "Eccezione in web_manage_notifier_request");
			web_redirect_to(conn, "/", NULL);
			//si sbloccano i thread
			pthread_mutex_unlock(&m_mutex);
			return;
		}
	}
	else{
		web_redirect_to(conn, "/", NULL);
	}
	return;
}


int CQuadManager::GetPosX(int id)
{
	if(m_nRow == m_nCol)
		return m_nPosX_array[id];
	if(m_nPosX_array[id] >= m_nCol)
	m_nPosX_array[0] = 0;
	m_nPosX_array[1] = 1;
	m_nPosX_array[2] = 0;
	m_nPosX_array[3] = 1;
	m_nPosX_array[4] = 2;
	m_nPosX_array[5] = 2;
	m_nPosX_array[6] = 0;
	m_nPosX_array[7] = 1;
	m_nPosX_array[8] = 2;
	m_nPosX_array[9] = 3;
	m_nPosX_array[10] = 3;
	m_nPosX_array[11] = 3;
	m_nPosX_array[12] = 0;
	m_nPosX_array[13] = 1;
	m_nPosX_array[14] = 2;
	m_nPosX_array[15] = 3;
	return m_nPosX_array[id];
}

	
	
int CQuadManager::GetPosY(int id)
{
	if(m_nRow == m_nCol)
		return m_nPosY_array[id];
	m_nPosY_array[0] = 0;
	m_nPosY_array[1] = 0;
	m_nPosY_array[2] = 1;
	m_nPosY_array[3] = 1;
	m_nPosY_array[4] = 0;
	m_nPosY_array[5] = 1;
	m_nPosY_array[6] = 2;
	m_nPosY_array[7] = 2;
	m_nPosY_array[8] = 2;
	m_nPosY_array[9] = 0;
	m_nPosY_array[10] = 1;
	m_nPosY_array[11] = 2;
	m_nPosY_array[12] = 3;
	m_nPosY_array[13] = 3;
	m_nPosY_array[14] = 3;
	m_nPosY_array[15] = 3;
	return m_nPosY_array[id];
}

std::string CQuadManager::LoadUnitinfo(std::string sUrlBase){
	ostringstream xml;
	ostringstream json;
	time_t now = time(NULL);
//    xml <<  "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n";
//	xml << "<unit>\r\n";
	json <<  "[";
//	json <<  "{ \"module_list\": [";
	xml <<  "<module>\r\n";
	json <<  " { ";
	xml <<  "<type>quad</type>\r\n";
	json <<  "\"type\": \"quad\", ";
	xml <<  "<agent>" << APPLICATION_NAME << "</agent>\r\n";
	json <<  "\"agent\": \"" << APPLICATION_NAME << "\", ";
	xml <<  "<protocol>" << PROTOCOL << "</protocol>\r\n";
	json <<  "\"protocol\": \"" << PROTOCOL << "\", ";
	xml <<  "<version>" << m_sAgentVersion.c_str() << "</version>\r\n";
	json <<  "\"version\": \"" << m_sAgentVersion.c_str() << "\", ";
	xml <<  "<status>active</status>\r\n";
	json <<  "\"status\": \"active\", ";
	if(g_config.m_fFreeDiskSpace >= 0){
		xml <<  "<freediskspace>" << g_config.m_fFreeDiskSpace << "</freediskspace>\r\n";
		json <<  "\"freediskspace\": " << g_config.m_fFreeDiskSpace << ", ";
	}
	if(g_config.m_fMemoryUsage >= 0){
		xml <<  "<memory_usage>" << g_config.m_fMemoryUsage << "</memory_usage>\r\n";
		json <<  "\"memory_usage\": " << g_config.m_fMemoryUsage << ", ";
	}
	if(g_config.m_fCpuUsage >= 0){
		xml <<  "<cpu_usage>" << g_config.m_fCpuUsage << "</cpu_usage>\r\n";
		json <<  "\"cpu_usage\": " << g_config.m_fCpuUsage << ", ";
	}

	xml <<  "<currentime>" << ((long)now) << "</currentime>\r\n";
	json <<  "\"currentime\": " << ((long)now) << ", ";
	xml <<  "<uptime>" << GetUptime() << "</uptime>\r\n";
	json <<  "\"uptime\": " << GetUptime() << ", ";
	xml <<  "<address>" << g_config.m_sQuadAddress.c_str() << "</address>\r\n";
	json <<  "\"address\": \"" << g_config.m_sQuadAddress.c_str() << "\", ";
	xml <<  "<port>" << g_config.m_nWebPort << "</port>\r\n";
	json <<  "\"port\": " << g_config.m_nWebPort << ", ";
	if(m_nCurrentMode == MODE_QUAD)
	{
		xml <<  "<mode>quad</mode>\r\n";
		json <<  "\"mode\": \"quad\", ";
	}
	else if(m_nCurrentMode == MODE_BROWSER)
	{
		xml <<  "<mode>browser</mode>\r\n";
		json <<  "\"mode\": \"browser\", ";
	}
	else if(m_nCurrentMode == MODE_VIDEOWALL)
	{
		xml <<  "<mode>videowall</mode>\r\n";
		json <<  "\"mode\": \"videowall\", ";
	}
	else if(m_nCurrentMode == MODE_FREESTANDING)
	{
		xml <<  "<mode>freestanding</mode>\r\n";
		json <<  "\"mode\": \"freestanding\", ";
	}
	else if(m_nCurrentMode == MODE_DESKTOP)
	{
		xml <<  "<mode>desktop</mode>\r\n";
		json <<  "\"mode\": \"desktop\", ";
	}
	else if(m_nCurrentMode == MODE_ALARM)
	{
		xml <<  "<mode>alarm</mode>\r\n";
		json <<  "\"mode\": \"alarm\", ";
	}
	else if(m_nCurrentMode == MODE_DESKEXTEND)
	{
		xml <<  "<mode>desktop_extender</mode>\r\n";
		json <<  "\"mode\": \"alarm\", ";
	}
	if(g_config.m_monitor_info.valid){
		xml <<  "<physical_screen_width>" << g_config.m_monitor_info.physicalWidth << "</physical_screen_width>\r\n";
		json <<  "\"physical_screen_width\": " << g_config.m_monitor_info.physicalWidth << ", ";
		xml <<  "<physical_screen_height>" << g_config.m_monitor_info.physicalHeight << "</physical_screen_height>\r\n";
		json <<  "\"physical_screen_height\": " << g_config.m_monitor_info.physicalHeight << ", ";
		xml <<  "<screen_width>" << g_config.m_monitor_info.logicalWidth << "</screen_width>\r\n";
		json <<  "\"screen_width\": " << g_config.m_monitor_info.logicalWidth << ", ";
		xml <<  "<screen_height>" << g_config.m_monitor_info.logicalHeight << "</screen_height>\r\n";
		json <<  "\"screen_height\": " << g_config.m_monitor_info.logicalHeight << ", ";
		xml <<  "<screen_colordepth>" << g_config.m_monitor_info.bitPerPixel << "</screen_colordepth>\r\n";
		json <<  "\"screen_colordepth\": " << g_config.m_monitor_info.bitPerPixel << ", ";
		xml <<  "<screen_refreshrate>" << g_config.m_monitor_info.screenFrequency << "</screen_refreshrate>\r\n";
		json <<  "\"screen_refreshrate\": " << g_config.m_monitor_info.screenFrequency << ", ";
		xml <<  "<screen_orientation>" << g_config.m_monitor_info.aspect.c_str() << "</screen_orientation>\r\n";
		json <<  "\"screen_orientation\": \"" << g_config.m_monitor_info.aspect.c_str() << "\", ";
		xml <<  "<screen_scaling>" << g_config.m_monitor_info.zoomScaling << "</screen_scaling>\r\n";
		json <<  "\"screen_scaling\": " << g_config.m_monitor_info.zoomScaling << ", ";

	}else{
		xml <<  "<screen_width>" << m_nScreenWidth << "</screen_width>\r\n";
		json <<  "\"screen_width\": " << m_nScreenWidth << ", ";
		xml <<  "<screen_height>" << m_nScreenHeight << "</screen_height>\r\n";
		json <<  "\"screen_height\": " << m_nScreenHeight << ", ";
		xml <<  "<screen_colordepth>" << m_nScreenColordept << "</screen_colordepth>\r\n";
		json <<  "\"screen_colordepth\": " << m_nScreenColordept << ", ";
		xml <<  "<screen_refreshrate>" << m_nScreenRefreshrate << "</screen_refreshrate>\r\n";
		json <<  "\"screen_refreshrate\": " << m_nScreenRefreshrate << ", ";
	}
	xml <<  "<row>" << m_nRow << "</row>\r\n";
	json <<  "\"row\": " << m_nRow << ", ";
	xml <<  "<col>" << m_nCol << "</col>\r\n";
	json <<  "\"col\": " << m_nCol << ", ";

#ifdef PBLICENSE_LIB
	switch(g_config.m_iLicenseStatus)
	{
		case LICENSE_STATUS_VALID:
		case LICENSE_STATUS_PRE_EXPIRE:
		{
			xml <<  "<auth_valid>1</auth_valid>\r\n";
			json <<  "\"auth_valid\": 1, ";
			xml <<  "<auth_date>" << g_config.m_sLicenseExpireDate.c_str() << "</auth_date>\r\n";
			json <<  "\"auth_date\": \"" << g_config.m_sLicenseExpireDate.c_str() << "\", ";
			xml <<  "<auth_code>" << g_config.m_sProductKey.c_str() << "</auth_code>\r\n";
			json <<  "\"auth_code\": \"" << g_config.m_sProductKey.c_str() << "\", ";
			break;
		}
		case LICENSE_STATUS_EXPIRED:
		{
			xml <<  "<auth_valid>0</auth_valid>\r\n";
			json <<  "\"auth_valid\": 0, ";
			xml <<  "<auth_date>" << g_config.m_sLicenseExpireDate.c_str() << "</auth_date>\r\n";
			json <<  "\"auth_date\": \"" << g_config.m_sLicenseExpireDate.c_str() << "\", ";
			xml <<  "<auth_code>" << g_config.m_sProductKey.c_str() << "</auth_code>\r\n";
			json <<  "\"auth_code\": \"" << g_config.m_sProductKey.c_str() << "\", ";
			break;
		}
		case LICENSE_STATUS_VOID:
		default:
		{
			xml <<  "<auth_valid>0</auth_valid>\r\n";
			json <<  "\"auth_valid\": 0, ";
			xml <<  "<auth_date></auth_date>\r\n";
			xml <<  "<auth_code>" << g_config.m_sProductKey.c_str() << "</auth_code>\r\n";
			json <<  "\"auth_code\": \"" << g_config.m_sProductKey.c_str() << "\", ";
		}
	}

#endif //PBLICENSE_LIB


	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
	
	if (m_pViewerArray != NULL){
		std::string tlclist = "";

		for (int i=0 ; i<m_nNumViewers ; i++) {
			if(m_pViewerArray[i] != NULL){
				if((m_nCurrentMode == MODE_FREESTANDING)||(m_nCurrentMode == MODE_ALARM)){
					if (( !m_pViewerArray[i]->IsFree() )&&( !m_pViewerArray[i]->GetCTel().empty() )){
						if(!tlclist.empty())
							tlclist += std::string(",");
						tlclist += m_pViewerArray[i]->GetCTel();
					}			
				}else{
					if (( !m_pViewerArray[i]->GetCTel().empty() )&&( m_pViewerArray[i]->GetStatus() != "paused" )){
						if(!tlclist.empty())
							tlclist += std::string(",");
						tlclist += m_pViewerArray[i]->GetCTel();
					}
				}
			}
		}
		xml <<  "<tlclist>" << tlclist.c_str() << "</tlclist>\r\n";
		json <<  "\"tlclist\": \"" << tlclist.c_str() << "\" ";
		xml <<  "</module>\r\n";
		json <<  " }";
		
		for (int i=0 ; i<m_nNumViewers ; i++) {	
			if ((m_pViewerArray[i] != NULL)&&(!m_pViewerArray[i]->IsPaused())){
				xml <<  GetUnitinfoModuleViewer(i, m_pViewerArray[i], sUrlBase).c_str();
				json <<  ",";
				json <<  GetJsoninfoModuleViewer(i, m_pViewerArray[i], sUrlBase).c_str();
			}
		}

	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);
//	json <<  "]}";
	json <<  "]";

//	xml << "</unit>\r\n";
	g_config.m_sUnitinfoModule = xml.str();
	//all'avvio si invia una notifica
	if(g_config.m_sJsoninfoModule.empty())
		SendNotifyToVideomanager();
	g_config.m_sJsoninfoModule = json.str();
	g_config.m_timeLastUnitinfoModule = time(NULL);
	return g_config.m_sUnitinfoModule;
}

std::string CQuadManager::GetUnitinfoModuleViewer(int id, CViewerManager* pViewer, std::string sUrlBase, bool extrainfo){
	ostringstream xml;
	switch(m_nCurrentMode)
	{
		case MODE_QUAD:
		case MODE_VIDEOWALL:
		{
			xml <<  "<module>\r\n";
			xml <<  "<type>decoder</type>\r\n";
			if((pViewer->GetViewerType() == STREAM_MVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_FFVIEWER)||
			   (pViewer->GetViewerType() == IEBROWSER_VIEWER))
			{
				if(pViewer->GetViewerType() == STREAM_MVIEWER2)
					xml <<  "<agent>mviewer2</agent>\r\n";
				else if((pViewer->GetViewerType() == STREAM_XVIEWER)||(pViewer->GetViewerType() == STREAM_XVIEWER2))
					xml <<  "<agent>xviewer</agent>\r\n";
				else if(pViewer->GetViewerType() == STREAM_FFVIEWER)
					xml <<  "<agent>ffviewer</agent>\r\n";
				else if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					xml <<  "<agent>iebrowser</agent>\r\n";
				xml <<  "<version>" << pViewer->GetViewerVersion().c_str() << "</version>\r\n";
				xml <<  "<protocol>" << PROTOCOL << "</protocol>\r\n";
				xml <<  "<id>" << id << "</id>\r\n";
				xml <<  "<validation_time>" << pViewer->GetValidationTime().c_str() << "</validation_time>\r\n";
				xml <<  "<uptime>" << pViewer->GetUptime() << "</uptime>\r\n";
				xml <<  "<viewer_address>" << pViewer->GetViewerAddress().c_str() << "</viewer_address>\r\n";
				xml <<  "<viewer_port>" << pViewer->GetViewerPort() << "</viewer_port>\r\n";

				xml <<  "<top>" << pViewer->GetTop() << "</top>\r\n";
				xml <<  "<left>" << pViewer->GetLeft() << "</left>\r\n";
				xml <<  "<width>" << pViewer->GetWidth() << "</width>\r\n";
				xml <<  "<height>" << pViewer->GetHeight() << "</height>\r\n";
				xml <<  "<pos_x>" << pViewer->GetActualPosX() << "</pos_x>\r\n";
				xml <<  "<pos_y>" << pViewer->GetActualPosY() << "</pos_y>\r\n";
				xml <<  "<col>" << pViewer->GetActualPosX() << "</col>\r\n";
				xml <<  "<row>" << pViewer->GetActualPosY() << "</row>\r\n";

				int zoom_factor = pViewer->GetZoomFactor();
				xml <<  "<zoom_factor>" << zoom_factor << "</zoom_factor>\r\n";
				xml <<  "<colspan>" << zoom_factor << "</colspan>\r\n";
				xml <<  "<rowspan>" << zoom_factor << "</rowspan>\r\n";
				if (zoom_factor > 1){
					xml <<  "<original_pos_x>" << pViewer->GetOriginalPosX() << "</original_pos_x>\r\n";
					xml <<  "<original_pos_y>" << pViewer->GetOriginalPosY() << "</original_pos_y>\r\n";
				}else{
					xml <<  "<original_pos_x></original_pos_x>\r\n";
					xml <<  "<original_pos_y></original_pos_y>\r\n";
				}

				if((pViewer->GetMagnifyRows()>1)||(pViewer->GetMagnifyCols()>1)){
					xml <<  "<magnify_rows>" << pViewer->GetMagnifyRows() << "</magnify_rows>\r\n";
					xml <<  "<magnify_cols>" << pViewer->GetMagnifyCols() << "</magnify_cols>\r\n";
					xml <<  "<magnify_row>" << pViewer->GetMagnifyRow() << "</magnify_row>\r\n";
					xml <<  "<magnify_col>" << pViewer->GetMagnifyCol() << "</magnify_col>\r\n";
				}

				if(pViewer->GetViewerType() == IEBROWSER_VIEWER){
					xml <<  "<get_shot>" << sUrlBase.c_str() << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg&amp;type=browser</get_shot>\r\n";
					xml <<  "<get_thumb>" << sUrlBase.c_str() << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg&amp;type=browser</get_thumb>\r\n";
				}else{
					xml <<  "<get_shot>" << sUrlBase.c_str() << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg</get_shot>\r\n";
					xml <<  "<get_thumb>" << sUrlBase.c_str() << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg</get_thumb>\r\n";
				}
				xml <<  "<status>" << pViewer->GetStatus().c_str() << "</status>\r\n";
				
				xml <<  "<c_tel>" << pViewer->GetCTel().c_str() << "</c_tel>\r\n";
				xml <<  "<label>" << pViewer->PrintLabel().c_str() << "</label>\r\n";
				xml <<  "<extra_info>" << pViewer->PrintExtraInfo().c_str() << "</extra_info>\r\n";

				if(!pViewer->GetPlaylistUrl().empty())
					xml <<  "<playlist>1</playlist>\r\n";
				if(!pViewer->GetRollingUrl().empty()){
					xml <<  "<rolling>1</rolling>\r\n";
					if(extrainfo)
						xml <<  GetViewerRollingInfo(pViewer).c_str();
				}


				xml <<  "<codec>" << pViewer->GetCodec().c_str() << "</codec>\r\n";
				xml <<  "<rtsp_url>" << pViewer->PrintRtspUrl().c_str() << "</rtsp_url>\r\n";
				xml <<  "<videoaddr>" << pViewer->GetVideoAddr().c_str() << "</videoaddr>\r\n";

				std::string sVideoPort = CStringUtil::to_string(pViewer->GetVideoPort());
				if (sVideoPort == "-1") sVideoPort.clear();
				xml <<  "<videoport>" << sVideoPort.c_str() << "</videoport>\r\n";
				xml <<  "<jpg_url>" << pViewer->PrintJpgUrl().c_str() << "</jpg_url>\r\n";
				xml <<  "<media>" << pViewer->GetMediaType().c_str() << "</media>\r\n";
				xml <<  "<tunnel_url>" << pViewer->PrintTunnelUrl().c_str() << "</tunnel_url>\r\n";
				if(pViewer->GetCodec() == CODEC_WEB_URL)
					xml <<  "<web_url>" << pViewer->PrintBrowserUrl().c_str() << "</web_url>\r\n";
				if(pViewer->GetCodec() == CODEC_WEB_IMG)
					xml <<  "<web_img>" << pViewer->PrintBrowserUrl().c_str() << "</web_img>\r\n";
				if(m_nCurrentMode == MODE_VIDEOWALL)
					xml <<  "<videowall_id>" << pViewer->GetVideowallId().c_str() << "</videowall_id>\r\n";
			}
			xml <<  "</module>\r\n";
			break;
		}
		case MODE_BROWSER:
		{
			xml <<  "<module>\r\n";
			xml <<  "<type>decoder</type>\r\n";
			if(pViewer->GetViewerType() == BROWSER_VIEWER)
			{
				xml <<  "<agent>mbrowser</agent>\r\n";
				xml <<  "<version>" << pViewer->GetViewerVersion().c_str() << "</version>\r\n";
				xml <<  "<protocol>" << PROTOCOL << "</protocol>\r\n";
				xml <<  "<id>" << id << "</id>\r\n";
				xml <<  "<top>" << pViewer->GetTop() << "</top>\r\n";
				xml <<  "<left>" << pViewer->GetLeft() << "</left>\r\n";
				xml <<  "<width>" << pViewer->GetWidth() << "</width>\r\n";
				xml <<  "<height>" << pViewer->GetHeight() << "</height>\r\n";
				xml <<  "<pos_x>" << pViewer->GetActualPosX() << "</pos_x>\r\n";
				xml <<  "<pos_y>" << pViewer->GetActualPosY() << "</pos_y>\r\n";

				xml <<  "<actual_url>" << pViewer->PrintBrowserUrl().c_str() << "</actual_url>\r\n";
				xml <<  "<actual_postdata>" << pViewer->GetBrowserPostdata().c_str() << "</actual_postdata>\r\n";
				xml <<  "<actual_refresh>" << pViewer->GetBrowserRefreshrate() << "</actual_refresh>\r\n";
				xml <<  "<get_shot>" << sUrlBase.c_str() << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg&amp;type=browser</get_shot>\r\n";
				xml <<  "<get_thumb>" << sUrlBase.c_str() << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg&amp;type=browser</get_thumb>\r\n";
				xml <<  "<browser_shot>" << sUrlBase.c_str() << "browser_shot.php</browser_shot>\r\n";

				xml <<  "<status>" << pViewer->GetStatus().c_str() << "</status>\r\n";
			}
			xml <<  "</module>\r\n";
			break;
		}
		case MODE_ALARM:
		{
			if(pViewer->IsFree())
				break;
			xml <<  "<module>\r\n";
			xml <<  "<type>decoder</type>\r\n";
			if((pViewer->GetViewerType() == STREAM_MVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_FFVIEWER)||
			   (pViewer->GetViewerType() == IEBROWSER_VIEWER))
			{
				if(pViewer->GetViewerType() == STREAM_MVIEWER2)
					xml <<  "<agent>mviewer2</agent>\r\n";
				else if((pViewer->GetViewerType() == STREAM_XVIEWER)||(pViewer->GetViewerType() == STREAM_XVIEWER2))
					xml <<  "<agent>xviewer</agent>\r\n";
				else if(pViewer->GetViewerType() == STREAM_FFVIEWER)
					xml <<  "<agent>ffviewer</agent>\r\n";
				else if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					xml <<  "<agent>iebrowser</agent>\r\n";
				xml <<  "<version>" << pViewer->GetViewerVersion().c_str() << "</version>\r\n";
				xml <<  "<protocol>" << PROTOCOL << "</protocol>\r\n";
				xml <<  "<id>" << id << "</id>\r\n";
				xml <<  "<validation_time>" << pViewer->GetValidationTime().c_str() << "</validation_time>\r\n";
				xml <<  "<uptime>" << pViewer->GetUptime() << "</uptime>\r\n";
				xml <<  "<viewer_address>" << pViewer->GetViewerAddress().c_str() << "</viewer_address>\r\n";
				xml <<  "<viewer_port>" << pViewer->GetViewerPort() << "</viewer_port>\r\n";

				char dim[10];
				sprintf(dim, "%.2f\0", pViewer->GetFreestandingX());
				xml <<  "<rel_x>" << dim << "</rel_x>\r\n";
				sprintf(dim, "%.2f\0", pViewer->GetFreestandingY());
				xml <<  "<rel_y>" << dim << "</rel_y>\r\n";
				sprintf(dim, "%.2f\0", pViewer->GetFreestandingW());
				xml <<  "<rel_w>" << dim << "</rel_w>\r\n";
				sprintf(dim, "%.2f\0", pViewer->GetFreestandingH());
				xml <<  "<rel_h>" << dim << "</rel_h>\r\n";

				xml <<  "<col>" << pViewer->GetActualPosX() << "</col>\r\n";
				xml <<  "<row>" << pViewer->GetActualPosY() << "</row>\r\n";

				int zoom_factor = pViewer->GetZoomFactor();
				xml <<  "<colspan>" << zoom_factor << "</colspan>\r\n";
				xml <<  "<rowspan>" << zoom_factor << "</rowspan>\r\n";

				if(pViewer->GetViewerType() == IEBROWSER_VIEWER){
					xml <<  "<get_shot>" << sUrlBase.c_str() << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg&amp;type=browser</get_shot>\r\n";
					xml <<  "<get_thumb>" << sUrlBase.c_str() << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg&amp;type=browser</get_thumb>\r\n";
				}else{
					xml <<  "<get_shot>" << sUrlBase.c_str() << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg</get_shot>\r\n";
					xml <<  "<get_thumb>" << sUrlBase.c_str() << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg</get_thumb>\r\n";
				}

				xml <<  "<status>" << pViewer->GetStatus().c_str() << "</status>\r\n";
				
				xml <<  "<c_tel>" <<  pViewer->GetCTel().c_str()<< "</c_tel>\r\n";
				xml <<  "<label>" << pViewer->PrintLabel().c_str() << "</label>\r\n";
				xml <<  "<extra_info>" << pViewer->PrintExtraInfo().c_str() << "</extra_info>\r\n";

				xml <<  "<codec>" << pViewer->GetCodec().c_str() << "</codec>\r\n";
				xml <<  "<rtsp_url>" << pViewer->PrintRtspUrl().c_str() << "</rtsp_url>\r\n";
				xml <<  "<videoaddr>" << pViewer->GetVideoAddr().c_str() << "</videoaddr>\r\n";
				if(!pViewer->GetPlaylistUrl().empty())
					xml <<  "<playlist>1</playlist>\r\n";
				if(!pViewer->GetRollingUrl().empty()){
					xml <<  "<rolling>1</rolling>\r\n";
					if(extrainfo)
						xml <<  GetViewerRollingInfo(pViewer).c_str();
				}

				std::string sVideoPort = CStringUtil::to_string(pViewer->GetVideoPort());
				if (sVideoPort == "-1") sVideoPort.clear();
				xml <<  "<videoport>" << sVideoPort.c_str() << "</videoport>\r\n";
				xml <<  "<jpg_url>" << pViewer->PrintJpgUrl().c_str() << "</jpg_url>\r\n";
				xml <<  "<media>" << pViewer->GetMediaType().c_str() << "</media>\r\n";
				xml <<  "<tunnel_url>" << pViewer->PrintTunnelUrl().c_str() << "</tunnel_url>\r\n";
				if(pViewer->GetCodec() == CODEC_WEB_URL)
					xml <<  "<web_url>" << pViewer->PrintBrowserUrl().c_str() << "</web_url>\r\n";
				if(pViewer->GetCodec() == CODEC_WEB_IMG)
					xml <<  "<web_img>" << pViewer->PrintBrowserUrl().c_str() << "</web_img>\r\n";
				if(m_nCurrentMode == MODE_ALARM)
					xml <<  "<event_id>" << pViewer->GetVideowallId().c_str() << "</event_id>\r\n";
				else if(m_nCurrentMode == MODE_FREESTANDING)
					xml <<  "<videowall_id>" << pViewer->GetVideowallId().c_str() << "</videowall_id>\r\n";
			}
			xml <<  "</module>\r\n";
			break;
		}
		case MODE_FREESTANDING:
		{
			if(pViewer->IsFree())
				break;
			xml <<  "<module>\r\n";
			xml <<  "<type>decoder</type>\r\n";
			if((pViewer->GetViewerType() == STREAM_MVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_FFVIEWER)||
			   (pViewer->GetViewerType() == IEBROWSER_VIEWER))
			{
				if(pViewer->GetViewerType() == STREAM_MVIEWER2)
					xml <<  "<agent>mviewer2</agent>\r\n";
				else if((pViewer->GetViewerType() == STREAM_XVIEWER)||(pViewer->GetViewerType() == STREAM_XVIEWER2))
					xml <<  "<agent>xviewer</agent>\r\n";
				else if(pViewer->GetViewerType() == STREAM_FFVIEWER)
					xml <<  "<agent>ffviewer</agent>\r\n";
				else if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					xml <<  "<agent>iebrowser</agent>\r\n";
				xml <<  "<version>" << pViewer->GetViewerVersion().c_str() << "</version>\r\n";
				xml <<  "<protocol>" << PROTOCOL << "</protocol>\r\n";
				xml <<  "<id>" << id << "</id>\r\n";
				xml <<  "<validation_time>" << pViewer->GetValidationTime().c_str() << "</validation_time>\r\n";
				xml <<  "<uptime>" << pViewer->GetUptime() << "</uptime>\r\n";
				xml <<  "<viewer_address>" << pViewer->GetViewerAddress().c_str() << "</viewer_address>\r\n";
				xml <<  "<viewer_port>" << pViewer->GetViewerPort() << "</viewer_port>\r\n";

				char dim[10];
				sprintf(dim, "%.2f\0", pViewer->GetFreestandingX());
				xml <<  "<rel_x>" << dim << "</rel_x>\r\n";
				sprintf(dim, "%.2f\0", pViewer->GetFreestandingY());
				xml <<  "<rel_y>" << dim << "</rel_y>\r\n";
				sprintf(dim, "%.2f\0", pViewer->GetFreestandingW());
				xml <<  "<rel_w>" << dim << "</rel_w>\r\n";
				sprintf(dim, "%.2f\0", pViewer->GetFreestandingH());
				xml <<  "<rel_h>" << dim << "</rel_h>\r\n";


				if(pViewer->GetViewerType() == IEBROWSER_VIEWER){
					xml <<  "<get_shot>" << sUrlBase.c_str() << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg&amp;type=browser</get_shot>\r\n";
					xml <<  "<get_thumb>" << sUrlBase.c_str() << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg&amp;type=browser</get_thumb>\r\n";
				}else{
					xml <<  "<get_shot>" << sUrlBase.c_str() << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg</get_shot>\r\n";
					xml <<  "<get_thumb>" << sUrlBase.c_str() << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg</get_thumb>\r\n";
				}

				xml <<  "<status>" << pViewer->GetStatus().c_str() << "</status>\r\n";
				
				xml <<  "<c_tel>" <<  pViewer->GetCTel().c_str()<< "</c_tel>\r\n";
				xml <<  "<label>" << pViewer->PrintLabel().c_str() << "</label>\r\n";
				xml <<  "<extra_info>" << pViewer->PrintExtraInfo().c_str() << "</extra_info>\r\n";

				xml <<  "<codec>" << pViewer->GetCodec().c_str() << "</codec>\r\n";
				xml <<  "<rtsp_url>" << pViewer->PrintRtspUrl().c_str() << "</rtsp_url>\r\n";
				xml <<  "<videoaddr>" << pViewer->GetVideoAddr().c_str() << "</videoaddr>\r\n";
				if(!pViewer->GetPlaylistUrl().empty())
					xml <<  "<playlist>1</playlist>\r\n";
				if(!pViewer->GetRollingUrl().empty()){
					xml <<  "<rolling>1</rolling>\r\n";
					if(extrainfo)
						xml <<  GetViewerRollingInfo(pViewer).c_str();
				}

				std::string sVideoPort = CStringUtil::to_string(pViewer->GetVideoPort());
				if (sVideoPort == "-1") sVideoPort.clear();
				xml <<  "<videoport>" << sVideoPort.c_str() << "</videoport>\r\n";
				xml <<  "<jpg_url>" << pViewer->PrintJpgUrl().c_str() << "</jpg_url>\r\n";
				xml <<  "<media>" << pViewer->GetMediaType().c_str() << "</media>\r\n";
				xml <<  "<tunnel_url>" << pViewer->PrintTunnelUrl().c_str() << "</tunnel_url>\r\n";
				if(pViewer->GetCodec() == CODEC_WEB_URL)
					xml <<  "<web_url>" << pViewer->PrintBrowserUrl().c_str() << "</web_url>\r\n";
				if(pViewer->GetCodec() == CODEC_WEB_IMG)
					xml <<  "<web_img>" << pViewer->PrintBrowserUrl().c_str() << "</web_img>\r\n";
				if(m_nCurrentMode == MODE_ALARM)
					xml <<  "<event_id>" << pViewer->GetVideowallId().c_str() << "</event_id>\r\n";
				else if(m_nCurrentMode == MODE_FREESTANDING)
					xml <<  "<videowall_id>" << pViewer->GetVideowallId().c_str() << "</videowall_id>\r\n";
			}
			xml <<  "</module>\r\n";
			break;
		}
		case MODE_DESKTOP:
		{
			xml <<  "<module>\r\n";
			xml <<  "<type>decoder</type>\r\n";
			xml <<  "<agent>desktop</agent>\r\n";
			xml <<  "<version>" << pViewer->GetViewerVersion().c_str() << "</version>\r\n";
			xml <<  "<protocol>" << PROTOCOL << "</protocol>\r\n";
			xml <<  "<id>" << id << "</id>\r\n";
			xml <<  "<get_shot>" << sUrlBase.c_str() << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg&amp;type=desktop</get_shot>\r\n";
			xml <<  "<get_thumb>" << sUrlBase.c_str() << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg&amp;type=desktop</get_thumb>\r\n";
			xml <<  "<pos_x>" << pViewer->GetActualPosX() << "</pos_x>\r\n";
			xml <<  "<pos_y>" << pViewer->GetActualPosY() << "</pos_y>\r\n";

			xml <<  "<status>" << pViewer->GetStatus().c_str() << "</status>\r\n";
			xml <<  "</module>\r\n";
			break;
		}
		case MODE_DESKEXTEND:
		{
			xml <<  "<module>\r\n";
			xml <<  "<type>decoder</type>\r\n";
			xml <<  "<agent>desktop_extender</agent>\r\n";
			xml <<  "<version>" << pViewer->GetViewerVersion().c_str() << "</version>\r\n";
			xml <<  "<protocol>" << PROTOCOL << "</protocol>\r\n";
			xml <<  "<id>" << id << "</id>\r\n";
			xml <<  "<host>" << pViewer->GetVideoAddr().c_str() << "</host>\r\n";
			xml <<  "<port>" << pViewer->GetVideoPort() << "</port>\r\n";
			xml <<  "<password>" << (pViewer->GetExtraInfo().empty() ? "" : "************") << "</password>\r\n";
			xml <<  "<get_shot>" << sUrlBase.c_str() << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg&amp;type=desktop</get_shot>\r\n";
			xml <<  "<get_thumb>" << sUrlBase.c_str() << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg&amp;type=desktop</get_thumb>\r\n";
			xml <<  "<pos_x>" << pViewer->GetActualPosX() << "</pos_x>\r\n";
			xml <<  "<pos_y>" << pViewer->GetActualPosY() << "</pos_y>\r\n";

			xml <<  "<status>" << pViewer->GetStatus().c_str() << "</status>\r\n";
			xml <<  "</module>\r\n";
			break;
		}
	}
	return xml.str();
}
std::string CQuadManager::GetJsoninfoModuleViewer(int id, CViewerManager* pViewer, std::string sUrlBase, bool extrainfo){
	ostringstream json;
	json <<  " { ";
	switch(m_nCurrentMode)
	{
		case MODE_QUAD:
		case MODE_VIDEOWALL:
		{
			json <<  "\"type\": \"decoder\", ";
			if((pViewer->GetViewerType() == STREAM_MVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_FFVIEWER)||
			   (pViewer->GetViewerType() == IEBROWSER_VIEWER))
			{
				if(pViewer->GetViewerType() == STREAM_MVIEWER2)
					json <<  "\"agent\": \"mviewer2\", ";
				else if((pViewer->GetViewerType() == STREAM_XVIEWER)||(pViewer->GetViewerType() == STREAM_XVIEWER2))
					json <<  "\"agent\": \"xviewer\", ";
				else if(pViewer->GetViewerType() == STREAM_FFVIEWER)
					json <<  "\"agent\": \"ffviewer\", ";
				else if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					json <<  "\"agent\": \"iebrowser\", ";
				json <<  "\"version\": \"" << pViewer->GetViewerVersion().c_str() << "\", ";
				json <<  "\"protocol\": \"" << PROTOCOL << "\", ";
				json <<  "\"id\": " << id << ", ";
				json <<  "\"validation_time\": \"" << pViewer->GetValidationTime().c_str() << "\", ";
				json <<  "\"uptime\": " << pViewer->GetUptime() << ", ";
				json <<  "\"viewer_address\": \"" << pViewer->GetViewerAddress().c_str() << "\", ";
				json <<  "\"viewer_port\": " << pViewer->GetViewerPort() << ", ";

				json <<  "\"top\": " << pViewer->GetTop() << ", ";
				json <<  "\"left\": " << pViewer->GetLeft() << ", ";
				json <<  "\"width\": " << pViewer->GetWidth() << ", ";
				json <<  "\"height\": " << pViewer->GetHeight() << ", ";
				json <<  "\"pos_x\": " << pViewer->GetActualPosX() << ", ";
				json <<  "\"pos_y\": " << pViewer->GetActualPosY() << ", ";

				int zoom_factor = pViewer->GetZoomFactor();
				json <<  "\"zoom_factor\": " << zoom_factor << ", ";
				if (zoom_factor > 1){
					json <<  "\"original_pos_x\": " << pViewer->GetOriginalPosX() << ", ";
					json <<  "\"original_pos_y\": " << pViewer->GetOriginalPosY() << ", ";
				}else{
//					json <<  "\"original_pos_x\": null, ";
//					json <<  "\"original_pos_y\": null, ";
				}
				if(pViewer->GetViewerType() == IEBROWSER_VIEWER){
					json <<  "\"get_shot\": \"" << sUrlBase << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg&amp;type=browser\", ";
					json <<  "\"get_thumb\": \"" << sUrlBase << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg&amp;type=browser\", ";
				}else{
					json <<  "\"get_shot\": \"" << sUrlBase << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg\", ";
					json <<  "\"get_thumb\": \"" << sUrlBase << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg\", ";
				}
				json <<  "\"status\": \"" << pViewer->GetStatus().c_str() << "\", ";
				
				json <<  "\"c_tel\": \"" << pViewer->GetCTel().c_str() << "\", ";
				json <<  "\"label\": \"" << pViewer->PrintLabel().c_str() << "\", ";
				if(!pViewer->PrintExtraInfo().empty())
					json <<  "\"extra_info\": " << pViewer->PrintExtraInfo().c_str() << ", ";

				if(!pViewer->GetPlaylistUrl().empty())
					json <<  "\"playlist\": 1, ";
				if(!pViewer->GetRollingUrl().empty()){
					json <<  "\"rolling\": 1, ";
					if(extrainfo)
						json <<  GetViewerRollingJsoninfo(pViewer).c_str();
				}

				json <<  "\"codec\": \"" << pViewer->GetCodec().c_str() << "\", ";
				json <<  "\"rtsp_url\": \"" << pViewer->PrintRtspUrl().c_str() << "\", ";
				json <<  "\"videoaddr\": \"" << pViewer->GetVideoAddr().c_str() << "\", ";

				std::string sVideoPort = CStringUtil::to_string(pViewer->GetVideoPort());
				if (sVideoPort == "-1") sVideoPort.clear();
				json <<  "\"videoport\": " << sVideoPort.c_str() << ", ";
				json <<  "\"jpg_url\": \"" << pViewer->PrintJpgUrl().c_str() << "\", ";
				json <<  "\"media\": \"" << pViewer->GetMediaType().c_str() << "\", ";
				if(pViewer->GetCodec() == CODEC_WEB_URL)
					json <<  "\"web_url\": \"" << pViewer->PrintBrowserUrl().c_str() << "\", ";
				if(pViewer->GetCodec() == CODEC_WEB_IMG)
					json <<  "\"web_img\": \"" << pViewer->PrintBrowserUrl().c_str() << "\", ";
				if(m_nCurrentMode == MODE_VIDEOWALL)
					json <<  "\"videowall_id\": \"" << pViewer->GetVideowallId().c_str() << "\", ";
				json <<  "\"tunnel_url\": \"" << pViewer->PrintTunnelUrl().c_str() << "\" ";
			}
			break;
		}
		case MODE_BROWSER:
		{
			json <<  "\"type\": \"decoder\", ";
			if(pViewer->GetViewerType() == BROWSER_VIEWER)
			{
				json <<  "\"agent\": \"mbrowser\", ";
				json <<  "\"version\": \"" << pViewer->GetViewerVersion().c_str() << "\", ";
				json <<  "\"protocol\": \"" << PROTOCOL << "\", ";
				json <<  "\"id\": " << id << ", ";				
				json <<  "\"top\": " << pViewer->GetTop() << ", ";
				json <<  "\"left\": " << pViewer->GetLeft() << ", ";
				json <<  "\"width\": " << pViewer->GetWidth() << ", ";
				json <<  "\"height\": " << pViewer->GetHeight() << ", ";
				json <<  "\"pos_x\": " << pViewer->GetActualPosX() << ", ";
				json <<  "\"pos_y\": " << pViewer->GetActualPosY() << ", ";

				json <<  "\"actual_url\": \"" << pViewer->PrintBrowserUrl().c_str() << "\", ";
				json <<  "\"actual_postdata\": \"" << pViewer->GetBrowserPostdata().c_str() << "\", ";
				json <<  "\"actual_refresh\": " << pViewer->GetBrowserRefreshrate() << ", ";
				json <<  "\"get_shot\": \"" << sUrlBase.c_str() << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg&amp;type=browser\", ";
				json <<  "\"get_thumb\": \"" << sUrlBase.c_str() << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg&amp;type=browser\", ";
				json <<  "\"browser_shot\": \"" << sUrlBase.c_str() << "browser_shot.php\", ";

				json <<  "\"status\": \"" << pViewer->GetStatus().c_str() << "\" ";
			}
			break;
		}
		case MODE_ALARM:
		case MODE_FREESTANDING:
		{
			if(pViewer->IsFree())
				break;
			json <<  "\"type\": \"decoder\", ";
			if((pViewer->GetViewerType() == STREAM_MVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER)||
			   (pViewer->GetViewerType() == STREAM_XVIEWER2)||
			   (pViewer->GetViewerType() == STREAM_FFVIEWER)||
			   (pViewer->GetViewerType() == IEBROWSER_VIEWER))
			{
				if(pViewer->GetViewerType() == STREAM_MVIEWER2)
					json <<  "\"agent\": \"mviewer2\", ";
				else if((pViewer->GetViewerType() == STREAM_XVIEWER)||(pViewer->GetViewerType() == STREAM_XVIEWER2))
					json <<  "\"agent\": \"xviewer\", ";
				else if(pViewer->GetViewerType() == STREAM_FFVIEWER)
					json <<  "\"agent\": \"ffviewer\", ";
				else if(pViewer->GetViewerType() == IEBROWSER_VIEWER)
					json <<  "\"agent\": \"iebrowser\", ";
				json <<  "\"version\": \"" << pViewer->GetViewerVersion().c_str() << "\", ";
				json <<  "\"protocol\": \"" << PROTOCOL << "\", ";
				json <<  "\"id\": " << id << ", ";
				json <<  "\"uptime\": " << pViewer->GetUptime() << ", ";
				json <<  "\"viewer_address\": \"" << pViewer->GetViewerAddress().c_str() << "\", ";
				json <<  "\"viewer_port\": " << pViewer->GetViewerPort() << ", ";

				char dim[10];
				sprintf(dim, "%.2f\0", pViewer->GetFreestandingX());
				json <<  "\"rel_x\": " << dim << ", ";
				sprintf(dim, "%.2f\0", pViewer->GetFreestandingY());
				json <<  "\"rel_y\": " << dim << ", ";
				sprintf(dim, "%.2f\0", pViewer->GetFreestandingW());
				json <<  "\"rel_w\": " << dim << ", ";
				sprintf(dim, "%.2f\0", pViewer->GetFreestandingH());
				json <<  "\"rel_h\": " << dim << ", ";

				if(pViewer->GetViewerType() == IEBROWSER_VIEWER){
					json <<  "\"get_shot\": \"" << sUrlBase << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg&amp;type=browser\", ";
					json <<  "\"get_thumb\": \"" << sUrlBase << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg&amp;type=browser\", ";
				}else{
					json <<  "\"get_shot\": \"" << sUrlBase << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg\", ";
					json <<  "\"get_thumb\": \"" << sUrlBase << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg\", ";
				}
				json <<  "\"status\": \"" << pViewer->GetStatus().c_str() << "\", ";
				
				json <<  "\"c_tel\": \"" << pViewer->GetCTel().c_str() << "\", ";
				json <<  "\"label\": \"" << pViewer->PrintLabel().c_str() << "\", ";
				if(!pViewer->PrintExtraInfo().empty())
					json <<  "\"extra_info\": " << pViewer->PrintExtraInfo().c_str() << ", ";

				if(!pViewer->GetPlaylistUrl().empty())
					json <<  "\"playlist\": 1, ";
				if(!pViewer->GetRollingUrl().empty()){
					json <<  "\"rolling\": 1, ";
					if(extrainfo)
						json <<  GetViewerRollingJsoninfo(pViewer).c_str();
				}
				json <<  "\"codec\": \"" << pViewer->GetCodec().c_str() << "\", ";
				json <<  "\"rtsp_url\": \"" << pViewer->PrintRtspUrl().c_str() << "\", ";
				json <<  "\"videoaddr\": \"" << pViewer->GetVideoAddr().c_str() << "\", ";
				std::string sVideoPort = CStringUtil::to_string(pViewer->GetVideoPort());
				if (sVideoPort == "-1") sVideoPort.clear();
				json <<  "\"videoport\": " << sVideoPort.c_str() << ", ";
				json <<  "\"jpg_url\": \"" << pViewer->PrintJpgUrl().c_str() << "\", ";
				json <<  "\"media\": \"" << pViewer->GetMediaType().c_str() << "\", ";
				if(pViewer->GetCodec() == CODEC_WEB_URL)
					json <<  "\"web_url\": \"" << pViewer->PrintBrowserUrl().c_str() << "\", ";
				if(pViewer->GetCodec() == CODEC_WEB_IMG)
					json <<  "\"web_img\": \"" << pViewer->PrintBrowserUrl().c_str() << "\", ";
				if(m_nCurrentMode == MODE_ALARM)
					json <<  "\"event_id\": \"" << pViewer->GetVideowallId().c_str() << "\", ";
				else if(m_nCurrentMode == MODE_FREESTANDING)
					json <<  "\"videowall_id\": \"" << pViewer->GetVideowallId().c_str() << "\", ";
				json <<  "\"tunnel_url\": \"" << pViewer->PrintTunnelUrl().c_str() << "\" ";
			}
			break;
		}
		case MODE_DESKTOP:
		{
			json <<  "\"type\": \"decoder\", ";
			json <<  "\"agent\": \"desktop\", ";
			json <<  "\"version\": \"" << pViewer->GetViewerVersion().c_str() << "\", ";
			json <<  "\"protocol\": \"" << PROTOCOL << "\", ";
			json <<  "\"id\": " << id << ", ";			
			json <<  "\"pos_x\": " << pViewer->GetActualPosX() << ", ";
			json <<  "\"pos_y\": " << pViewer->GetActualPosY() << ", ";

			json <<  "\"get_shot\": \"" << sUrlBase << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg&amp;type=desktop\", ";
			json <<  "\"get_thumb\": \"" << sUrlBase << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg&amp;type=desktop\", ";

			json <<  "\"status\": \"" << pViewer->GetStatus().c_str() << "\" ";
			break;
		}
		case MODE_DESKEXTEND:
		{
			json <<  "\"type\": \"decoder\", ";
			json <<  "\"agent\": \"desktop_extender\", ";
			json <<  "\"version\": \"" << pViewer->GetViewerVersion().c_str() << "\", ";
			json <<  "\"protocol\": \"" << PROTOCOL << "\", ";
			json <<  "\"id\": " << id << ", ";			
			json <<  "\"pos_x\": " << pViewer->GetActualPosX() << ", ";
			json <<  "\"pos_y\": " << pViewer->GetActualPosY() << ", ";

			json <<  "\"get_shot\": \"" << sUrlBase << "get_shot.php?image=" << pViewer->GetViewerPort() << ".jpg&amp;type=desktop\", ";
			json <<  "\"get_thumb\": \"" << sUrlBase << "get_shot.php?image=thumb_" << pViewer->GetViewerPort() << ".jpg&amp;type=desktop\", ";

			json <<  "\"status\": \"" << pViewer->GetStatus().c_str() << "\" ";
			break;
		}
	}
	json <<  " }";
	return json.str();
}

std::string CQuadManager::GetViewerRollingInfo(CViewerManager* pViewer){
	if((pViewer==NULL)||(pViewer->GetRollingUrl().empty()))
		return std::string("");

	ostringstream xml;
 	Log(ENG_LOG_VERBOSE, "GetViewerRollingInfo [%s]", pViewer->GetRollingUrl().c_str());
	rapidxml::xml_document<> doc;

    try
    {
		// Parse the xml into doc 
		rapidxml::file<> xmlFile(pViewer->GetRollingUrl().c_str()); // Default template is char
		doc.parse<0>(xmlFile.data()); 
//		doc.parse<0x10>(xmlFile.data()); //parse_no_utf8

		rapidxml::xml_node<> * root_node;

		// Find our root node
		root_node = doc.first_node("TLCLIST");
		if(root_node)
		{
			xml <<  "<rolling_info";
			for (rapidxml::xml_attribute<> *attr = root_node->first_attribute();
				 attr; attr = attr->next_attribute())
			{
				xml <<  " " << attr->name() << "=\"" << utf8_encode(std::string(attr->value())).c_str() << "\"";
			}
			xml <<  " >\r\n";


			// Iterate over the <TLC> nodes
			rapidxml::xml_node<> * tlc_node = root_node->first_node("TLC");
			for ( ; tlc_node; tlc_node = tlc_node->next_sibling())
			{
				rapidxml::xml_attribute<> * url = tlc_node->first_attribute("url");
				if(url == NULL){
					continue;
				}
				std::string t_url = utf8_encode(std::string(url->value()));

				xml <<  "<tlc url=\"" << t_url.c_str() << "\" ";



				rapidxml::xml_attribute<> * c_tel = tlc_node->first_attribute("c_tel");
				std::string t_c_tel = "";
				if(c_tel != NULL){
					t_c_tel = std::string(c_tel->value());
				}
				xml <<  "c_tel=\"" << t_c_tel.c_str() << "\" ";
				
				rapidxml::xml_attribute<> * t_des = tlc_node->first_attribute("t_des");
				std::string t_t_des = "";
				if(t_des != NULL){
					t_t_des = utf8_encode(std::string(t_des->value()));
				}
				xml <<  "t_des=\"" << t_t_des.c_str() << "\" ";

				rapidxml::xml_attribute<> * tunnel_url = tlc_node->first_attribute("tunnel_url");
				if(tunnel_url != NULL){
					std::string t_tunnel_url = utf8_encode(std::string(tunnel_url->value()));
					xml <<  "tunnel_url=\"" << t_tunnel_url.c_str() << "\" ";
				}
				
				rapidxml::xml_attribute<> * duration = tlc_node->first_attribute("duration");
				if(duration != NULL){
					xml <<  "duration=\"" << duration->value() << "\" ";
				}else{
					xml <<  "duration=\"60\" ";
				}

				xml <<  "/>\r\n";
			}
		}else{
			xml <<  "<rolling_info>\r\n";
		}
		xml <<  "</rolling_info>\r\n";
		doc.clear();
    }
    catch (const std::runtime_error& e)
    {
 		Log(ENG_LOG_ERR, "GetViewerRollingInfo [%s]. Runtime error: %s", pViewer->GetRollingUrl().c_str(), e.what());
		return std::string("");
    }
    catch (const rapidxml::parse_error& e)
    {
 		Log(ENG_LOG_ERR, "GetViewerRollingInfo [%s]. Parse error: %s", pViewer->GetRollingUrl().c_str(), e.what());
		return std::string("");
    }
    catch (const std::exception& e)
    {
 		Log(ENG_LOG_ERR, "GetViewerRollingInfo [%s]. Error: %s", pViewer->GetRollingUrl().c_str(), e.what());
		return std::string("");
    }
    catch (...)
    {
 		Log(ENG_LOG_ERR, "GetViewerRollingInfo [%s]. An unknown error occurred", pViewer->GetRollingUrl().c_str());
		return std::string("");
    }
	return xml.str();
}


std::string CQuadManager::GetViewerRollingJsoninfo(CViewerManager* pViewer){
	if((pViewer==NULL)||(pViewer->GetRollingUrl().empty()))
		return std::string("");

	ostringstream json;
	rapidxml::xml_document<> doc;

    try
    {
		// Parse the xml into doc 
		rapidxml::file<> xmlFile(pViewer->GetRollingUrl().c_str()); // Default template is char
		doc.parse<0>(xmlFile.data()); 
//		doc.parse<0x10>(xmlFile.data()); //parse_no_utf8

		rapidxml::xml_node<> * root_node;

		// Find our root node
		root_node = doc.first_node("TLCLIST");
		if(root_node)
		{
			json <<  "\"rolling_info\": {";
			for (rapidxml::xml_attribute<> *attr = root_node->first_attribute();
				 attr; attr = attr->next_attribute())
			{
				json <<  " \"" << attr->name() << "\": \"" << utf8_encode(std::string(attr->value())).c_str() << "\", ";
			}

			json <<  "\"tlclist\": [";

			// Iterate over the <TLC> nodes
			rapidxml::xml_node<> * tlc_node = root_node->first_node("TLC");
			for ( ; tlc_node; tlc_node = tlc_node->next_sibling())
			{
				rapidxml::xml_attribute<> * url = tlc_node->first_attribute("url");
				if(url == NULL){
					continue;
				}
				std::string t_url = utf8_encode(std::string(url->value()));

				json <<  "{";
				json <<  "\"url\": \"" << t_url.c_str() << "\", ";



				rapidxml::xml_attribute<> * c_tel = tlc_node->first_attribute("c_tel");
				std::string t_c_tel = "";
				if(c_tel != NULL){
					t_c_tel = std::string(c_tel->value());
				}
				json <<  "\"c_tel\": \"" << t_c_tel.c_str() << "\", ";
				
				rapidxml::xml_attribute<> * t_des = tlc_node->first_attribute("t_des");
				std::string t_t_des = "";
				if(t_des != NULL){
					t_t_des = utf8_encode(std::string(t_des->value()));
				}
				json <<  "\"t_des\": \"" << t_t_des.c_str() << "\", ";

				rapidxml::xml_attribute<> * tunnel_url = tlc_node->first_attribute("tunnel_url");
				if(tunnel_url != NULL){
					std::string t_tunnel_url = utf8_encode(std::string(tunnel_url->value()));
					json <<  "\"tunnel_url\": \"" << t_tunnel_url.c_str() << "\", ";
				}
				
				rapidxml::xml_attribute<> * duration = tlc_node->first_attribute("duration");
				if(duration != NULL){
					json <<  "\"duration\": \"" << duration->value() << "\" ";
				}else{
					json <<  "\"duration\": \"60\" ";
				}

				json <<  "}";
			}
			json <<  "]";
			json <<  "}, ";
		}/*else{
			json <<  "\"rolling_info\": {}, ";
		}*/
		doc.clear();
    }
    catch (const std::runtime_error& e)
    {
 		Log(ENG_LOG_ERR, "GetViewerRollingJsoninfo [%s]. Runtime error: %s", pViewer->GetRollingUrl().c_str(), e.what());
		return std::string("");
    }
    catch (const rapidxml::parse_error& e)
    {
 		Log(ENG_LOG_ERR, "GetViewerRollingJsoninfo [%s]. Parse error: %s", pViewer->GetRollingUrl().c_str(), e.what());
		return std::string("");
    }
    catch (const std::exception& e)
    {
 		Log(ENG_LOG_ERR, "GetViewerRollingJsoninfo [%s]. Error: %s", pViewer->GetRollingUrl().c_str(), e.what());
		return std::string("");
    }
    catch (...)
    {
 		Log(ENG_LOG_ERR, "GetViewerRollingJsoninfo [%s]. An unknown error occurred", pViewer->GetRollingUrl().c_str());
		return std::string("");
    }
	return json.str();
}

void CQuadManager::web_show_error_page(struct mg_connection *conn, std::string msg, std::string nextPage, struct session *s)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>Display Node %s:%d [istanza %d]</title>\n", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort, g_config.m_nInstance);
	mg_printf(conn, "<link type='text/css' rel='stylesheet' href='style.css' />\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<SCRIPT language=javascript>\n");
	mg_printf(conn, "function goToNextPage() {\n");
	if(!nextPage.empty()){
		mg_printf(conn, "	try{window.location.href = '%s';}catch(e){}\n", nextPage.c_str());
	}
	mg_printf(conn, "}\n");
	mg_printf(conn, "</SCRIPT>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "<script>\n");
	mg_printf(conn, "<!--\n");
	mg_printf(conn, "   setTimeout(\"goToNextPage();\", 5000);\n");
	mg_printf(conn, "-->\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "	<table border='0'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='left'>\n");
	mg_printf(conn, "				<form action='/' method='get'>\n");
	mg_printf(conn, "					<input type='submit' value='HomePage'>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "			<td>&nbsp;</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> ERRORE: </td>\n");
	mg_printf(conn, "			<td>%s</td>\n", msg.c_str());
	mg_printf(conn, "		</tr>\n");
	if(!nextPage.empty()){
		mg_printf(conn, "		<tr><td colspan=2 align=center><BR></td></tr>\n");
		mg_printf(conn, "		<tr><td colspan=2 align=center>Se la pagina non e' rediretta entro 5 sec. premere 'Indietro'.</td></tr>\n");
		mg_printf(conn, "		<tr><td colspan=2 align=center><BR></td></tr>\n");
		mg_printf(conn, "		<tr>\n");
		mg_printf(conn, "			<td colspan=2 align=center>\n");
		mg_printf(conn, "				<form action='%s' method='get'>\n", nextPage.c_str());
		mg_printf(conn, "					<input type='submit' value='Indietro'>\n");
		mg_printf(conn, "				</form>\n");
		mg_printf(conn, "			</td>\n");
		mg_printf(conn, "		</tr>\n");
	}
	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

void CQuadManager::web_show_response_page(struct mg_connection *conn, std::string title, std::string msg, std::string nextPage, struct session *s)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/html\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n");
	if ((s)&&(!s->hasCookie)){ //se non ha il cookie, lo appendo
		mg_printf(conn,  "Set-Cookie: %s=%s; path=/\r\n", SESSION_COOKIE_NAME, s->id.c_str());
	}
	mg_printf(conn, "\r\n");
	mg_printf(conn, "<!doctype html>\n");
	mg_printf(conn, "<html>\n");
	mg_printf(conn, "<head>\n");
	mg_printf(conn, "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\" />\n");
	mg_printf(conn, "<meta name=\"google\" content=\"notranslate\">\n");
	mg_printf(conn, "<title>Display Node %s:%d [istanza %d]</title>\n", g_config.m_sQuadAddress.c_str(), g_config.m_nWebPort, g_config.m_nInstance);
	mg_printf(conn, "<link type='text/css' rel='stylesheet' href='style.css' />\n");
	mg_printf(conn, "<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>\n");
	mg_printf(conn, "<link rel='icon' href='./favicon.ico' type='image/ico'/>\n");
	mg_printf(conn, "<SCRIPT language=javascript>\n");
	mg_printf(conn, "function goToNextPage() {\n");
	if(!nextPage.empty()){
		mg_printf(conn, "	try{window.location.href = '%s';}catch(e){}\n", nextPage.c_str());
	}
	mg_printf(conn, "}\n");
	mg_printf(conn, "</SCRIPT>\n");
	mg_printf(conn, "</head>\n");
	mg_printf(conn, "<body class='thebody'>\n");
	mg_printf(conn, "<script>\n");
	mg_printf(conn, "<!--\n");
	mg_printf(conn, "   setTimeout(\"goToNextPage();\", 5000);\n");
	mg_printf(conn, "-->\n");
	mg_printf(conn, "</script>\n");
	mg_printf(conn, "	<table border='0'>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td align='left'>\n");
	mg_printf(conn, "				<form action='/' method='get'>\n");
	mg_printf(conn, "					<input type='submit' value='HomePage'>\n");
	mg_printf(conn, "				</form>\n");
	mg_printf(conn, "			</td>\n");
	mg_printf(conn, "			<td>&nbsp;</td>\n");
	mg_printf(conn, "		</tr>\n");
	mg_printf(conn, "		<tr>\n");
	mg_printf(conn, "			<td> %s </td>\n", title.c_str());
	mg_printf(conn, "			<td>%s</td>\n", msg.c_str());
	mg_printf(conn, "		</tr>\n");
	if(!nextPage.empty()){
		mg_printf(conn, "		<tr><td colspan=2 align=center><BR></td></tr>\n");
		mg_printf(conn, "		<tr><td colspan=2 align=center>Se la pagina non e' rediretta entro 6 sec. premere 'Indietro'.</td></tr>\n");
		mg_printf(conn, "		<tr><td colspan=2 align=center><BR></td></tr>\n");
		mg_printf(conn, "		<tr>\n");
		mg_printf(conn, "			<td colspan=2 align=center>\n");
		mg_printf(conn, "				<form action='%s' method='get'>\n", nextPage.c_str());
		mg_printf(conn, "					<input type='submit' value='Indietro'>\n");
		mg_printf(conn, "				</form>\n");
		mg_printf(conn, "			</td>\n");
		mg_printf(conn, "		</tr>\n");
	}
	mg_printf(conn, "	</table>\n");
	mg_printf(conn, "</body>\n");
	mg_printf(conn, "</html>\n");

	return;
}

#ifdef _WIN32
DWORD WINAPI CQuadManager::Thread_GetUnitinfoCallback(void* data)
{
	CQuadManager *pMgr = static_cast < CQuadManager * >(data);
	return pMgr->Thread_GetUnitinfo();
}
#else
void* CQuadManager::Thread_GetUnitinfoCallback(void* data)
{
	
	CQuadManager *pMgr = static_cast < CQuadManager * >(data);
	rc = pMgr->Thread_GetUnitinfo();
	return (void*)(&rc);
}
#endif

int CQuadManager::Thread_GetUnitinfo()
{
	int startDelay = 5;
	int loopSecs = 10;
	int rc = 0;
	int i=0;
	int max = startDelay * 10;

	if(startDelay > 0){
		while (i < max) {
			msleep(100);
			i++;
			if(g_want_stop){
				Log(ENG_LOG_DEBUG, "Thread_GetUnitinfo exit: application want stop");
				return rc;
			}
		}
	}


	Log(ENG_LOG_DEBUG, "Thread_GetUnitinfo: Inizio del loop Unitinfo");
	i=0;
	max = loopSecs * 10;

	while ( !g_want_stop ) {
		if ( i < max ) {
			msleep(100);
			i++;
			continue;
		}
		time_t now = time(NULL); 
		if(now < (g_config.m_timeLastUnitinfoModule + MAX_UNITINFO_DELAY)){
			i = (g_config.m_timeLastUnitinfoModule + MAX_UNITINFO_DELAY - now) * 10;
			continue;
		}
		//si fa la unitinfo
		i = 0;
		Log(ENG_LOG_DEBUG, "Si aggiorna la unitinfo");
		LoadUnitinfo(GetUrlBase());
	}
	
	Log(ENG_LOG_DEBUG, "Si esce dal thread Unitinfo");
	return (rc);
}
std::string CQuadManager::GetUnitinfoModule(bool bForceReload)
{
	time_t now = time(NULL); 
	if((bForceReload == false)&&(now < (g_config.m_timeLastUnitinfoModule + MAX_UNITINFO_DELAY)))
		return g_config.m_sUnitinfoModule; 
	return LoadUnitinfo(GetUrlBase());
}
bool CQuadManager::StartGetUnitinfoThread(void)
{
	DWORD thread_pid = 0;
	int err = 0;
#ifdef _WIN32
	m_hThread_GetUnitinfo = CreateThread(NULL, 0, Thread_GetUnitinfoCallback, (void *)this, NULL, &thread_pid);
	if (m_hThread_GetUnitinfo == NULL) {
		err = -1;
		Log(ENG_LOG_ERR, "Impossibile creare un thread: %s", strerror(errno));
	}
#else
	err = pthread_create(&m_hThread_GetUnitinfo, NULL, Thread_GetUnitinfoCallback, this);
	if (err == 0) {
		
		int die_wait = 0;
		while ( (thread_pid == 0) && (die_wait++ < 30) ) {
			usleep(100);
		}
	}
#endif
	if (err != 0) {
		Log(ENG_LOG_ERR, "Impossibile creare il thread GetUnitinfo: %s", strerror(errno));
		return false;
	}
	Log(ENG_LOG_DEBUG, "Thread GetUnitinfo (%d) creato con successo", thread_pid);
	return true;
}

void CQuadManager::StopGetUnitinfoThread(void)
{
#ifdef _WIN32
	if (m_hThread_GetUnitinfo != NULL) {
		Log(ENG_LOG_DEBUG_PARANOIC, "Stopping GetUnitinfo thread..");

		DWORD rc = WaitForSingleObject(m_hThread_GetUnitinfo, 4000);  
		if ( rc !=  WAIT_OBJECT_0) {
			Log(ENG_LOG_DEBUG_PARANOIC, "Thread GetUnitinfo NOT ended [code=%d]", rc);
		} 
		GetExitCodeProcess(m_hThread_GetUnitinfo, &rc);
		Log(ENG_LOG_DEBUG_PARANOIC, "Thread GetUnitinfo ended [exit code=%d], now closing handle", rc);
		rc = CloseHandle(m_hThread_GetUnitinfo);
		Log(ENG_LOG_DEBUG_PARANOIC, "Closing GetUnitinfo handle closed [%d]", rc);


		m_hThread_GetUnitinfo = NULL;
	}
#else
	int die_wait = 0;

	if (m_bThreadDone) {
		if (m_hThread_GetUnitinfo != 0) {
			was_active = true;
			pthread_join(m_hThread_GetUnitinfo, NULL);
			m_pthread = 0;
		}
		return;
	}
	if (m_hThread_GetUnitinfo != 0) {
		was_active = true;
		m_bThreadRunning = false;
		while ((!m_bThreadDone) && (die_wait++ < 300)) {
			usleep(10000);
		}
		if (die_wait >= 300) {
			if (pthread_cancel(m_hThread_GetUnitinfo)) {
				m_hThread_GetUnitinfo = 0;
				ThreadLog(THREAD_LOG_WARNING, "Impossibile eliminare un Thread");
				return;
			}
		}
		pthread_join(m_hThread_GetUnitinfo, NULL);
	}
	m_hThread_GetUnitinfo = 0;
#endif
}

bool CQuadManager::StartDailyOperationsThread(void)
{
	DWORD thread_pid = 0;
	int err = 0;
#ifdef _WIN32
	m_hThread_DailyOperations = CreateThread(NULL, 0, Thread_DailyOperationsCallback, (void *)this, NULL, &thread_pid);
	if (m_hThread_DailyOperations == NULL) {
		err = -1;
		Log(ENG_LOG_ERR, "Impossibile creare un thread: %s", strerror(errno));
	}
#else
	err = pthread_create(&m_hThread_DailyOperations, NULL, Thread_DailyOperationsCallback, this);
	if (err == 0) {
		
		int die_wait = 0;
		while ( (thread_pid == 0) && (die_wait++ < 30) ) {
			usleep(100);
		}
	}
#endif
	if (err != 0) {
		Log(ENG_LOG_ERR, "Impossibile creare il thread DailyOperations: %s", strerror(errno));
		return false;
	}
	Log(ENG_LOG_DEBUG, "Thread DailyOperations (%d) creato con successo", thread_pid);
	return true;
}

void CQuadManager::StopDailyOperationsThread(void)
{
#ifdef _WIN32
	if (m_hThread_DailyOperations != NULL) {
		Log(ENG_LOG_DEBUG_PARANOIC, "Stopping DailyOperations thread..");

		DWORD rc = WaitForSingleObject(m_hThread_DailyOperations, 4000);  
		if ( rc !=  WAIT_OBJECT_0) {
			Log(ENG_LOG_DEBUG_PARANOIC, "Thread DailyOperations NOT ended [code=%d]", rc);
		} 
		GetExitCodeProcess(m_hThread_DailyOperations, &rc);
		Log(ENG_LOG_DEBUG_PARANOIC, "Thread DailyOperations ended [exit code=%d], now closing handle", rc);
		rc = CloseHandle(m_hThread_DailyOperations);
		Log(ENG_LOG_DEBUG_PARANOIC, "Closing DailyOperations handle closed [%d]", rc);


		m_hThread_DailyOperations = NULL;
	}
#else
	int die_wait = 0;

	if (m_bThreadDone) {
		if (m_hThread_DailyOperations != 0) {
			was_active = true;
			pthread_join(m_pThread_DailyOperations, NULL);
			m_pthread = 0;
		}
		return;
	}
	if (m_hThread_DailyOperations != 0) {
		was_active = true;
		m_bThreadRunning = false;
		while ((!m_bThreadDone) && (die_wait++ < 300)) {
			usleep(10000);
		}
		if (die_wait >= 300) {
			if (pthread_cancel(m_pThread_DailyOperations)) {
				m_pThread_DailyOperations = 0;
				ThreadLog(THREAD_LOG_WARNING, "Impossibile eliminare un Thread");
				return;
			}
		}
		pthread_join(m_pThread_DailyOperations, NULL);
	}
	m_pThread_DailyOperations = 0;
#endif
}



#ifdef _WIN32
DWORD WINAPI CQuadManager::Thread_DailyOperationsCallback(void* data)
{
	CQuadManager *pMgr = static_cast < CQuadManager * >(data);
	return pMgr->Thread_DailyOperations();
}
#else
void* CQuadManager::Thread_DailyOperationsCallback(void* data)
{
	
	CQuadManager *pMgr = static_cast < CQuadManager * >(data);
	rc = pMgr->Thread_DailyOperations();
	return (void*)(&rc);
}
#endif

int CQuadManager::Thread_DailyOperations()
{
	int startDelay = 7;
	int loopSecs = 10;
	int rc = 0;
	int i=0;
	int max = startDelay * 10;

	if(startDelay > 0){
		while (i < max) {
			msleep(100);
			i++;
			if(g_want_stop){
				Log(ENG_LOG_DEBUG, "Thread_DailyOperations exit: application want stop");
				return rc;
			}
		}
	}


	Log(ENG_LOG_DEBUG, "Thread_DailyOperations: Inizio del loop Daily");
	i=0;
	max = loopSecs * 10;

	time_t now = time(NULL);
	std::tm tm_now;
	localtime_s(&tm_now, &now);
	time_t ret = 0;
	std::tm tm_comp;
	tm_comp.tm_year = tm_now.tm_year;
	tm_comp.tm_mon = tm_now.tm_mon;
	tm_comp.tm_mday = tm_now.tm_mday + 1;
	tm_comp.tm_hour = 0;
	tm_comp.tm_min = 30;
//	tm_comp.tm_sec = 0;
	srand(now);
	tm_comp.tm_sec = rand() % 1000; //in the range 0 to 999
	tm_comp.tm_isdst = -1;
	time_t comp = mktime(&tm_comp);
	localtime_s(&tm_comp, &comp);
	Log(ENG_LOG_CRIT, "Thread_DailyOperations: next operation on %02d/%02d/%d %02d:%02d:%02d", tm_comp.tm_mday, tm_comp.tm_mon+1, tm_comp.tm_year+1900, tm_comp.tm_hour, tm_comp.tm_min, tm_comp.tm_sec);

	while ( !g_want_stop ) {
		if ( i < max ) {
			msleep(100);
			i++;
			continue;
		}
		i = 0;
		now = time(NULL);
		if(now < comp){
//			Log(ENG_LOG_DEBUG, "Thread_DailyOperations: non e' ancora il momento");
			continue;
		}
//		Log(ENG_LOG_CRIT, "Thread_DailyOperations: e' ora di agire");

		//si invia una notifica al server
		SendNotifyToVideomanager();



		//si aggiorna il tempo di confronto al giorno successivo
		localtime_s(&tm_now, &now);
		tm_comp.tm_year = tm_now.tm_year;
		tm_comp.tm_mon = tm_now.tm_mon;
		tm_comp.tm_mday = tm_now.tm_mday + 1;
		tm_comp.tm_hour = 0;
		tm_comp.tm_min = 30;
//		tm_comp.tm_sec = 0;
		srand(now);
		tm_comp.tm_sec = rand() % 1000; //in the range 0 to 999
		tm_comp.tm_isdst = -1;
		comp = mktime(&tm_comp);
		localtime_s(&tm_comp, &comp);
		Log(ENG_LOG_CRIT, "Thread_DailyOperations: next operation on %02d/%02d/%d %02d:%02d:%02d", tm_comp.tm_mday, tm_comp.tm_mon+1, tm_comp.tm_year+1900, tm_comp.tm_hour, tm_comp.tm_min, tm_comp.tm_sec);


	}
	
	Log(ENG_LOG_DEBUG, "Si esce dal thread DailyOperations");
	return (rc);
}

bool CQuadManager::StartGetSnapshotThread(void)
{
	DWORD thread_pid = 0;
	int err = 0;
#ifdef _WIN32
	m_hThread_GetSnapshot = CreateThread(NULL, 0, Thread_GetSnapshotCallback, (void *)this, NULL, &thread_pid);
	if (m_hThread_GetSnapshot == NULL) {
		err = -1;
		Log(ENG_LOG_ERR, "Impossibile creare il thread GetSnapshot: %s", strerror(errno));
	}
#else
	err = pthread_create(&m_hThread_GetSnapshot, NULL, Thread_GetSnapshotCallback, this);
	if (err == 0) {
		
		int die_wait = 0;
		while ( (thread_pid == 0) && (die_wait++ < 30) ) {
			usleep(100);
		}
	}
#endif
	if (err != 0) {
		Log(ENG_LOG_ERR, "Impossibile creare il thread GetSnapshot: %s", strerror(errno));
		return false;
	}
	Log(ENG_LOG_DEBUG, "Thread GetSnapshot (%d) creato con successo", thread_pid);
	return true;
}

void CQuadManager::StopGetSnapshotThread(void)
{
#ifdef _WIN32
	if (m_hThread_GetSnapshot != NULL) {
		Log(ENG_LOG_DEBUG_PARANOIC, "Stopping GetSnapshot thread..");

		DWORD rc = WaitForSingleObject(m_hThread_GetSnapshot, 4000);  
		if ( rc !=  WAIT_OBJECT_0) {
			Log(ENG_LOG_DEBUG_PARANOIC, "Thread GetSnapshot NOT ended [code=%d]", rc);
		} 
		GetExitCodeProcess(m_hThread_GetSnapshot, &rc);
		Log(ENG_LOG_DEBUG_PARANOIC, "Thread GetSnapshot ended [exit code=%d], now closing handle", rc);
		rc = CloseHandle(m_hThread_GetSnapshot);
		Log(ENG_LOG_DEBUG_PARANOIC, "Closing GetSnapshot handle closed [%d]", rc);


		m_hThread_GetSnapshot = NULL;
	}
#else
	int die_wait = 0;

	if (m_bThreadDone) {
		if (m_hThread_GetSnapshot != 0) {
			was_active = true;
			pthread_join(m_hThread_GetSnapshot, NULL);
			m_pthread = 0;
		}
		return;
	}
	if (m_hThread_GetSnapshot != 0) {
		was_active = true;
		m_bThreadRunning = false;
		while ((!m_bThreadDone) && (die_wait++ < 300)) {
			usleep(10000);
		}
		if (die_wait >= 300) {
			if (pthread_cancel(m_hThread_GetSnapshot)) {
				m_pThread_DailyOperations = 0;
				ThreadLog(THREAD_LOG_WARNING, "Impossibile eliminare il GetSnapshot Thread");
				return;
			}
		}
		pthread_join(m_hThread_GetSnapshot, NULL);
	}
	m_hThread_GetSnapshot = 0;
#endif
}


#ifdef _WIN32
DWORD WINAPI CQuadManager::Thread_GetSnapshotCallback(void* data)
{
	CQuadManager *pMgr = static_cast < CQuadManager * >(data);
	return pMgr->Thread_GetSnapshot();
}
#else
void* CQuadManager::Thread_DailyOperationsCallback(void* data)
{
	
	CQuadManager *pMgr = static_cast < CQuadManager * >(data);
	rc = pMgr->Thread_DailyOperations();
	return (void*)(&rc);
}
#endif

int CQuadManager::Thread_GetSnapshot()
{
	Log(ENG_LOG_DEBUG, "Thread_GetSnapshot entry");
	int startDelay = 7; //si aspetta 7 sec.
	int loopSecs = 10;
	int rc = 0;
	int i=0;
	int max = startDelay * 10;

	if(startDelay > 0){
		while (i < max) {
			msleep(100);
			i++;
			if(g_want_stop){
				Log(ENG_LOG_DEBUG, "Thread_GetSnapshot exit: application want stop");
				return rc;
			}
		}
	}

	Log(ENG_LOG_DEBUG, "Thread_GetSnapshot: Inizio del loop");
	i=0;

	time_t now = time(NULL);

	while ( !g_want_stop ) {
		if ( i < 5 ) {
			msleep(100);
			i++;
			continue;
		}
		//ogni 500 ms controllo il tempo
		i = 0;
		now = time(NULL);

		if((m_timeLastSnapshot>0)&&(now < (m_timeLastSnapshot + g_config.m_nScreenshotFreq)))
			continue;
		if( (m_nCurrentMode != MODE_BROWSER)&&
			(m_nCurrentMode != MODE_DESKTOP)&&
			(m_nCurrentMode != MODE_DESKEXTEND))
			continue;
		m_timeLastSnapshot = time(NULL);

		//si bloccano gli altri thread
		pthread_mutex_lock(&m_mutex);

		for (int i=0; i<m_nNumViewers; i++){
			if (m_pViewerArray[i] != NULL){
				if (!(m_pViewerArray[i]->RequestSnapshot())){
					Log(ENG_LOG_WARNING, "Impossibile fare RequestSnapshot del viewer %d", i);
				}
			}
		}

		pthread_mutex_unlock(&m_mutex);
	}
	
	Log(ENG_LOG_DEBUG, "Thread_GetSnapshot exit");
	return (rc);
}

bool CQuadManager::StartCheckStatusThread(void)
{
	DWORD thread_pid = 0;
	int err = 0;
#ifdef _WIN32
	m_hThread_CheckStatus = CreateThread(NULL, 0, Thread_CheckStatusCallback, (void *)this, NULL, &thread_pid);
	if (m_hThread_GetSnapshot == NULL) {
		err = -1;
		Log(ENG_LOG_ERR, "Impossibile creare il thread CheckStatus: %s", strerror(errno));
	}
#else
	err = pthread_create(&m_hThread_CheckStatus, NULL, Thread_CheckStatusCallback, this);
	if (err == 0) {
		
		int die_wait = 0;
		while ( (thread_pid == 0) && (die_wait++ < 30) ) {
			usleep(100);
		}
	}
#endif
	if (err != 0) {
		Log(ENG_LOG_ERR, "Impossibile creare il thread CheckStatus: %s", strerror(errno));
		return false;
	}
	Log(ENG_LOG_DEBUG, "Thread CheckStatus (%d) creato con successo", thread_pid);
	return true;
}

void CQuadManager::StopCheckStatusThread(void)
{
#ifdef _WIN32
	if (m_hThread_CheckStatus != NULL) {
		Log(ENG_LOG_DEBUG_PARANOIC, "Stopping CheckStatus thread..");

		DWORD rc = WaitForSingleObject(m_hThread_CheckStatus, 4000);  
		if ( rc !=  WAIT_OBJECT_0) {
			Log(ENG_LOG_DEBUG_PARANOIC, "Thread CheckStatus NOT ended [code=%d]", rc);
		} 
		GetExitCodeProcess(m_hThread_CheckStatus, &rc);
		Log(ENG_LOG_DEBUG_PARANOIC, "Thread CheckStatus ended [exit code=%d], now closing handle", rc);
		rc = CloseHandle(m_hThread_CheckStatus);
		Log(ENG_LOG_DEBUG_PARANOIC, "Closing CheckStatus handle closed [%d]", rc);


		m_hThread_CheckStatus = NULL;
	}
#else
	int die_wait = 0;

	if (m_bThreadDone) {
		if (m_hThread_CheckStatus != 0) {
			was_active = true;
			pthread_join(m_hThread_CheckStatus, NULL);
			m_pthread = 0;
		}
		return;
	}
	if (m_hThread_CheckStatus != 0) {
		was_active = true;
		m_bThreadRunning = false;
		while ((!m_bThreadDone) && (die_wait++ < 300)) {
			usleep(10000);
		}
		if (die_wait >= 300) {
			if (pthread_cancel(m_hThread_CheckStatus)) {
				m_hThread_CheckStatus = 0;
				ThreadLog(THREAD_LOG_WARNING, "Impossibile eliminare il CheckStatus Thread");
				return;
			}
		}
		pthread_join(m_hThread_CheckStatus, NULL);
	}
	m_hThread_CheckStatus = 0;
#endif
}




#ifdef _WIN32
DWORD WINAPI CQuadManager::Thread_CheckStatusCallback(void* data)
{
	CQuadManager *pMgr = static_cast < CQuadManager * >(data);
	return pMgr->Thread_CheckStatus();
}
#else
void* CQuadManager::Thread_CheckStatusCallback(void* data)
{
	
	CQuadManager *pMgr = static_cast < CQuadManager * >(data);
	rc = pMgr->Thread_CheckStatus();
	return (void*)(&rc);
}
#endif

int CQuadManager::Thread_CheckStatus()
{
	Log(ENG_LOG_DEBUG, "Thread_CheckStatus entry");
	int startDelay = 7; //si aspetta 7 sec.
	int loopSecs = 10;
	int rc = 0;
	int i=0;
	int max = startDelay * 10;
	int iCheckDiskSpace=3000;
	int iCheckMemoryUsage=3000;


	if(startDelay > 0){
		while (i < max) {
			msleep(100);
			i++;
			if(g_want_stop){
				Log(ENG_LOG_DEBUG, "Thread_CheckStatus exit: application want stop");
				return rc;
			}
		}
	}


	Log(ENG_LOG_DEBUG, "Thread_CheckStatus: Inizio del loop");
	i=0;

	while ( !g_want_stop ) {
		if ( i < 15 ) {
			msleep(100);
			i++;
			continue;
		}
		//ogni 1500 ms faccio il check dello stato
		i = 0;

		CheckViewersStatus();
		if(g_want_stop)
			break;
		CheckRepeatersStatus();
		if(g_want_stop)
			break;
		CheckUnitinfoNotifiersStatus();
		if(g_want_stop)
			break;
		CheckDesktopSenderStatus();
		if(g_want_stop)
			break;
		CheckDesktopRecorderStatus();

		iCheckDiskSpace++;
		if ( iCheckDiskSpace > 2700 ) {//controlla lo spazio ogni mezz'ora
			iCheckDiskSpace=0;
			CheckDiskSpace();
		}
		iCheckMemoryUsage++;
		if ( iCheckMemoryUsage > 20 ) {//controlla la memoria e la cpu ogni 30 secondi
			iCheckMemoryUsage=0;
			CheckMemoryUsage();
			CheckCpuUsage();
		}
	}
	
	Log(ENG_LOG_DEBUG, "Thread_CheckStatus exit");
	return (rc);
}




bool CQuadManager::SendNotifyToVideomanager(){
	if(g_config.m_sUnitinfoNotifyUrl.empty()){
		Log(ENG_LOG_CRIT, "SendNotifyToVideomanager skipped: empty url");
		return false;
	}
	std::string sUrl;
	sUrl = g_config.m_sUnitinfoNotifyUrl;

	std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n";
	xml += "<unit>\r\n";
	xml += g_config.m_sUnitinfoModule;
	xml += "</unit>\r\n";

	std::list <std::string> headers;
	headers.push_back("Content-Type: application/xml");
	std::string length = CStringUtil::string_format("Content-Length: %d", xml.length());
	headers.push_back(length);
//	headers.push_back("Expect: 100-continue");
	headers.push_back("Connection: close");

	Log(ENG_LOG_CRIT, "si invia una notifica al server: %s", sUrl.c_str());

	long http_response_code = -1;
	std::string sXMLrisposta = OpenUrlPost(sUrl, xml, &g_logger, 200, 2000, &http_response_code, &headers);
	//bisognerebbe guardare la risposta (codice + dati)
	return true;
}

/*
*	non blocca i thread
*/
bool CQuadManager::ExitFromDesktopExtenderMode(void)
{
	if(m_nCurrentMode != MODE_DESKEXTEND){
		g_logger.Log(ENG_LOG_INFO, "not in DESKTOP EXTENDER mode");
		return true;
	}

	//si esce dalla modalita' allarmi
	int previousMode = GetPreviousMode();
	if(previousMode == MODE_UNKNOWN)
		previousMode = MODE_QUAD;

	if(previousMode == MODE_BROWSER){
		KillBrowsers();

		SetPreviousMode(MODE_UNKNOWN);
		SetCurrentMode(MODE_BROWSER);

		//si ammazza il background
		StopBackground();

		m_nRow = 1;
		m_nCol = 1;
		if (!(AllocaBrowserViewer())){
			Log(ENG_LOG_ERR, "Impossibile avviare il browser");
			return false;
		}

		if (!(m_pViewerArray[0]->StartBrowser())){
			Log(ENG_LOG_WARNING, "errore nell'avvio del browser");
			return false;
		}

		//si salva lo stato del manager
		//in modo da poter riprendere il tutto se riavvia
		SaveStatus();

	}else if(previousMode == MODE_QUAD){
		if (!LoadStatus(MODE_QUAD)){	
			Log(ENG_LOG_ERR, "Impossibile ripristinare i viewers");
			return false;
		}
		//si avvia il background
		StartBackground();

		if (!(AllocaStreamViewers(m_nRow * m_nCol))){
			Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
			return false;
		}
		SaveStatus();

	}else if(previousMode == MODE_DESKTOP){
		//si mostra la barra di windows
		ShowTaskbar();

		if (!LoadStatus(MODE_DESKTOP)){	
			Log(ENG_LOG_ERR, "Impossibile ripristinare la modalita' desktop");
			return false;
		}

		//si ammazza il background
		StopBackground();

		m_nRow = 1;
		m_nCol = 1;
		if (!(AllocaDesktopMode())){
			Log(ENG_LOG_ERR, "Impossibile avviare il client desktop");
			return false;
		}
		SaveStatus();

	}else if(previousMode == MODE_FREESTANDING){
		if (!LoadStatus(MODE_FREESTANDING)){	
			Log(ENG_LOG_ERR, "Impossibile ripristinare la modalita' freestanding");
			return false;
		}
		//si avvia il background
		StartBackground();

		if (!(AllocaFreestandingViewers())){
			Log(ENG_LOG_ERR, "Impossibile avviare %d viewers", m_nNumViewers);
			return false;
		}
		SaveStatus();

	}
	return true;
}

