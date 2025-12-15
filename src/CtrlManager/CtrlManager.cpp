// CtrlManager.cpp : Defines the entry point for the console application.
//
#pragma once
#include "stdafx.h"
#include <signal.h>
#include <shellapi.h>

#include <locale.h>
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <assert.h>
#include <time.h>

#include "Mongoose.h"

#include "CtrlSettings.h"
CCtrlSettings g_ctrlSettings;

#include "stringutil.h"


#define MAX_WEB_OPTIONS 40
#define CONTENT_TYPE_XML "text/xml"

using namespace std;



bool g_want_stop = false;
int return_value=0;
time_t g_startTime;

void stop_program(int num)
{
	LOG_WARNING( "Received stop program signal, exit..");
	return_value=1;
	g_want_stop = true;
}

int is_number(string s)
{
	if(s.size() <= 0)
		return false;
	int i;
	char tmp[1024];
	strcpy(tmp, s.c_str());
	int index=0;
	if ( (tmp[0] == '-') ) {
		index=1; //per considerare anche i numeri negativi
	}
	for (i = index; i < strlen(tmp); i++) {
		if ( (tmp[i] < '0') || (tmp[i] > '9') ) {
			return false;
		}
	}
	return true;
}

int is_number(const char* str)
{
	if((str==NULL)||(strlen(str)<=0))
		return false;
	int index=0;
	if ( (str[0] == '-') ) {
		index=1; //per considerare anche i numeri negativi
	}

	for (int i = index; i < strlen(str); i++) {
		if ( (str[i] < '0') || (str[i] > '9') ) {
			return false;
		}
	}
	return true;
}

std::string ip_to_string(long ip)
{
	try{
		char str[20];
		sprintf(str, "%hu.%hu.%hu.%hu", (ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
		return std::string(str);
	}catch(...){return std::string("");}
}



void RebootServer(  ) 
{
	LOG_WARNING(  "Received reboot command, starting reboot..");

	
//	system("shutdown -r -t 10 -f -c \"Reboot comandato da esterno.\nIl server riavviera' tra qualche secondo.\"");

	HANDLE hToken; // handle to process token 
	TOKEN_PRIVILEGES tkp; // pointer to token structure
	OpenProcessToken(GetCurrentProcess(),TOKEN_ADJUST_PRIVILEGES | 
	TOKEN_QUERY, &hToken); // Get the LUID for shutdown privilege.              
	LookupPrivilegeValue(NULL, SE_SHUTDOWN_NAME, &tkp.Privileges[0].Luid); 
	tkp.PrivilegeCount = 1; // one privilege to set
	tkp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;   
	// Get shutdown privilege for this process. 
	AdjustTokenPrivileges(hToken, FALSE, &tkp, 0, (PTOKEN_PRIVILEGES) NULL, 0);
	// Cannot test the return value of AdjustTokenPrivileges.  
	if (GetLastError() != ERROR_SUCCESS)
	{
		LOG_ERROR( "CCtrlManager.RebootServer: AdjustTokenPrivileges enable failed" );
	}
	//now close the handle
	CloseHandle (hToken);

	if (ExitWindowsEx(EWX_REBOOT | EWX_FORCE, SHTDN_REASON_MAJOR_APPLICATION) == 0)
	{
		LOG_ERROR("ExitWindowsEx failed. reason=%d", GetLastError());
	}
	else
		LOG_WARNING(  "ExitWindowsEx ok: requested a reboot to the system" );

//	stop_program (0);
	return;
}

void ShutdownServer( ) 
{
	LOG_WARNING(  "Received shutdown command, starting shutdown..");

	
//	system("shutdown -r -t 10 -f -c \"Reboot comandato da esterno.\nIl server riavviera' tra qualche secondo.\"");

	HANDLE hToken; // handle to process token 
	TOKEN_PRIVILEGES tkp; // pointer to token structure
	OpenProcessToken(GetCurrentProcess(),TOKEN_ADJUST_PRIVILEGES | 
	TOKEN_QUERY, &hToken); // Get the LUID for shutdown privilege.              
	LookupPrivilegeValue(NULL, SE_SHUTDOWN_NAME, &tkp.Privileges[0].Luid); 
	tkp.PrivilegeCount = 1; // one privilege to set
	tkp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;   
	// Get shutdown privilege for this process. 
	AdjustTokenPrivileges(hToken, FALSE, &tkp, 0, (PTOKEN_PRIVILEGES) NULL, 0);
	// Cannot test the return value of AdjustTokenPrivileges.  
	if (GetLastError() != ERROR_SUCCESS)
	{
		LOG_ERROR( "AdjustTokenPrivileges enable failed" );
	}
	//now close the handle
	CloseHandle (hToken);

	if (ExitWindowsEx(EWX_SHUTDOWN | EWX_FORCE, SHTDN_REASON_MAJOR_APPLICATION) == 0)
	{
		LOG_ERROR("ExitWindowsEx failed. reason=%d", GetLastError());
	}
	else
		LOG_TRACE( "ExitWindowsEx ok: requested a shutdown to the system" );

//	stop_program (0);
	return;
}

bool RunCommandSilent(char* strCommand)
{
	STARTUPINFO StartupInfo;
	PROCESS_INFORMATION ProcessInfo;
	char Args[4096];
	char *pEnvCMD = NULL;
	char *pDefaultCMD = "CMD.EXE";
	ULONG rc;
	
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
		LOG_TRACE( "RunCommandSilent fallito: %d", GetLastError());
		return false;		
	}
	if(ProcessInfo.hProcess){
		DWORD rc;
		int i=0;
		int MAX_CYCLES = 100; //si aspetta al massimo 10 secondi
		while(i < MAX_CYCLES){
			if(g_want_stop){
				LOG_TRACE( "RunCommandSilent exit: application want stop");
				return true;
			}
			i++;
			rc = WaitForSingleObject(ProcessInfo.hProcess, 100);
			if(GetExitCodeProcess(ProcessInfo.hProcess, &rc)){
				if(	rc!=STILL_ACTIVE ){
					time_t t1 = time(NULL);
					LOG_TRACE( "RunCommandSilent comando eseguito in [%d cycles of 100ms]  [%d] sec", i, (int(t1-t0)));
					break;
				}
			}
		}
		if(i >= MAX_CYCLES){
			time_t t1 = time(NULL);
			LOG_TRACE( "RunCommandSilent non terminato dopo [%d] sec", t1-t0);
		}
	}
	CloseHandle(ProcessInfo.hThread);
	CloseHandle(ProcessInfo.hProcess);

	return true;
	
}

bool RunCommandScript(std::string cmd)
{
	if(cmd.empty())
		return false;

	time_t t1 = time(NULL);
	char scriptTemp[1024];
	sprintf(scriptTemp, "%stmp%ld.bat", g_ctrlSettings.DirectoryTemporanea.c_str(), t1);
	
	char prog[1024];
	sprintf(prog, "\"%s\"", scriptTemp);

	
	FILE* f2;
	f2=fopen(scriptTemp, "w");
	if(f2==NULL)
	{
		LOG_ERROR( "fallita scrittura dello script <%s>", scriptTemp );
		return false;
	}
	fputs(cmd.c_str(), f2);
	fclose(f2);

	LOG_TRACE("inizio dello script [%s]..", scriptTemp);

	SHELLEXECUTEINFO ShExecInfo = {0};
	ShExecInfo.cbSize = sizeof(SHELLEXECUTEINFO);
	ShExecInfo.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
	ShExecInfo.hwnd = NULL;
	ShExecInfo.lpVerb = NULL;
	ShExecInfo.lpFile = prog;		
	ShExecInfo.lpParameters = NULL;	
	ShExecInfo.lpDirectory = NULL;
	ShExecInfo.nShow =   SW_HIDE;  //SW_HIDE or SW_SHOW
	ShExecInfo.hInstApp = NULL;	
	int ret = ShellExecuteEx(&ShExecInfo);
	WaitForSingleObject(ShExecInfo.hProcess,10000);
	if(ret==0)
	{
		LOG_ERROR("script fallito [%s][%d]", scriptTemp, GetLastError());
		return false;
	}
	else
	{
		time_t t2 = time(NULL);
		LOG_TRACE("script eseguito [%s][%d sec]", scriptTemp, t2-t1);
	}
	_unlink(scriptTemp);
	return true;

}

std::string web_get_param(const struct mg_request_info *request_info, const char *paramName, const int paramLenght=128)
{
	if((paramName==NULL)||(strlen(paramName)<=0))
		return std::string("");
	char* sParamValue;
	std::string ret = "";
	if(request_info->query_string)
	{
		sParamValue = (char *)malloc(paramLenght+1);
		memset(sParamValue, 0x00, paramLenght+1);
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), paramName, sParamValue, paramLenght) != -1){
			ret = std::string(sParamValue);
		}
		free(sParamValue);
	}
	return ret;
}

std::string web_get_param(const char *query_string, const char *post_data, const char *paramName)
{
	if((paramName==NULL)||(strlen(paramName)<=0))
		return std::string("");
	char* sParamValue = NULL;
	std::string ret = "";
	//prima si cerca nella query_string
	if((query_string!=NULL)&&(strlen(query_string)>0))
	{
		sParamValue = (char *)malloc(strlen(query_string)+1);
		memset(sParamValue, 0x00, strlen(query_string)+1);
		if(mg_get_var(query_string, strlen(query_string), paramName, sParamValue, strlen(query_string)) != -1){
			ret = std::string(sParamValue);
		}
		free(sParamValue);
	}
	//poi nei dati di POST, se ci sono
	if(strlen(ret.c_str()) <= 0)
	{
		if((post_data!=NULL)&&(strlen(post_data)>0))
		{
			sParamValue = (char *)malloc(strlen(post_data)+1);
			memset(sParamValue, 0x00, strlen(post_data)+1);
			if(mg_get_var(post_data, strlen(post_data), paramName, sParamValue, strlen(post_data)) != -1){
				ret = std::string(sParamValue);
			}
			free(sParamValue);
		}
	}
	return ret;
}


std::string web_get_postdata(struct mg_connection *conn, int maxBytes = 150000)
{
	try{
		std::string postdata="";
		//reading the post data that comes in
		int bytes = 0;
		char buffer[1000];
		while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
			postdata = postdata.append(buffer, bytes);
			if(postdata.length()>maxBytes){
				LOG_WARNING( "Ricevuta una richiesta con troppi bytes in POST");
				return std::string("");
			}
		}
		if ( !postdata.empty()) {
			//trim trailing spaces
			postdata.erase(postdata.find_last_not_of("\n\r\t")+1);
			if ( !postdata.empty())
				LOG_VERBOSE( "POST <%s> ", postdata.c_str());
		}

		return postdata;
	}catch(...)
	{
		LOG_ERROR( "Eccezione in web_get_postdata");
		return std::string("");
	}
}

void web_set_response_header(struct mg_connection *conn, const char *content_type)
{
    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "Content-Type: %s\r\n", content_type);
//	mg_printf(conn, "Cache: no-cache\r\n\r\n");
    mg_printf(conn, "Pragma: no-cache\r\n"); //HTTP 1.0
    mg_printf(conn, "Cache-Control: no-cache\r\n"); //HTTP 1.1
    mg_printf(conn, "Cache-Control: private\r\n"); // HTTP 1.1
    mg_printf(conn, "Cache-Control: no-store\r\n"); // HTTP 1.1
    mg_printf(conn, "Cache-Control: max-stale=0\r\n"); // HTTP 1.1
    mg_printf(conn, "Expires: 0\r\n"); //prevents caching at the proxy server
	mg_printf(conn, "Connection: close\r\n\r\n"); 
	return;
}

void web_show_xml_cmd_response(struct mg_connection *conn, std::string command, std::string result, std::string error)
{
	web_set_response_header(conn, CONTENT_TYPE_XML);
    mg_printf(conn, "%s", "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n");
	mg_printf(conn, "%s", "<cmd_result>\r\n");
	mg_printf(conn, "<command>%s</command>\r\n", command.c_str());
	mg_printf(conn, "<result>%s</result>\r\n", result.c_str());
	mg_printf(conn, "<error>%s</error>\r\n", error.c_str());
	mg_printf(conn, "%s", "</cmd_result>");
	return;
}


void web_show_404(struct mg_connection *conn, const struct mg_request_info *request_info, void *user_data)
{
	LOG_DEBUG(  "show_404: received call" );
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/plain\r\n\r\n");
    mg_printf(conn, "%s", "Oops. File not found! ");
    mg_printf(conn, "%s", "This is a custom error handler.");
	return;
}


void web_manage_exit_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	LOG_WARNING(  "exit: received call" );

	int nTimeExit;
	char value[128];
	string sAction;
	try{
		string sValue = web_get_param(request_info, "value");
		if ( sValue.empty() || (!is_number(sValue))) {
			LOG_WARNING( "Ricevuta una richiesta exit senza il parametro 'value'");
			web_show_xml_cmd_response(conn, "exit", "0", "Specificare value");
			return;
		}
		try
		{
			nTimeExit = atoi(sValue.c_str());
			if (nTimeExit == -1) {
				//il valore -1 forza l'azione
			}else{
				int nTimeNow  = (int) (time(NULL));
				if (nTimeExit + (5*60) < nTimeNow){
					//se il comando e' piu' vecchio di 5 minuti
					LOG_WARNING( "comando di exit scaduto");
					web_show_xml_cmd_response(conn, "exit", "0", "comando di exit scaduto");
					return;
				}
			}
			LOG_CRIT( "Comandata una exit dell'applicazione richiesta da <%s>", ip_to_string(request_info->remote_ip).c_str());		
			web_show_xml_cmd_response(conn, "exit", "1", "");
			return_value=1;
			g_want_stop=true;
			return;
		}
		catch(...)
		{
			LOG_ERROR( "Eccezione in atoi(%s)", value );
			web_show_xml_cmd_response(conn, "exit", "0", "exception on value atoi");
		}
	}catch(...)
	{
		LOG_ERROR( "Eccezione in web_manage_exit_request");
		web_show_xml_cmd_response(conn, "exit", "0", "Errore in <exit>");
		return;
	}
	return;
}

void web_manage_restart_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	LOG_WARNING(  "restart: received call" );

	int nTimeExit;
	char value[128];
	string sAction;
	try{
		string sValue = web_get_param(request_info, "value");
		if ( sValue.empty() || (!is_number(sValue))) {
			LOG_WARNING( "Ricevuta una richiesta restart senza il parametro 'value'");
			web_show_xml_cmd_response(conn, "restart", "0", "Specificare value");
			return;
		}
		try
		{
			nTimeExit = atoi(sValue.c_str());
			if (nTimeExit == -1) {
				//il valore -1 forza l'azione
			}else{
				int nTimeNow  = (int) (time(NULL));
				if (nTimeExit + (5*60) < nTimeNow){
					//se il comando e' piu' vecchio di 5 minuti
					LOG_WARNING( "comando di restart scaduto");
					web_show_xml_cmd_response(conn, "restart", "0", "comando di restart scaduto");
					return;
				}
			}
			LOG_CRIT( "Comandata una restart dell'applicazione richiesta da <%s>", ip_to_string(request_info->remote_ip).c_str());		
			web_show_xml_cmd_response(conn, "restart", "1", "");
			return_value=0;
			g_want_stop=true;
			return;
		}
		catch(...)
		{
			LOG_ERROR( "Eccezione in atoi(%s)", value );
			web_show_xml_cmd_response(conn, "restart", "0", "exception on value atoi");
		}
	}catch(...)
	{
		LOG_ERROR( "Eccezione in web_manage_restart_request");
		web_show_xml_cmd_response(conn, "restart", "0", "Errore in <restart>");
		return;
	}
	return;
}

void web_manage_command_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	LOG_WARNING(  "command: received call" );

	std::string method(request_info->request_method);
	std::string postdata="";
	if (method == "POST") {
		postdata = web_get_postdata(conn);
	}

	string cmd = web_get_param(request_info->query_string, postdata.c_str(), "cmd");
	if ( cmd.empty() ){
		LOG_WARNING( "Ricevuta una richiesta <command> senza il parametro 'cmd'");
		web_show_xml_cmd_response(conn, "command", "0", "Specificare cmd");
		return;
	}

	if(!RunCommandScript(cmd.c_str())){
		string msg = string("comando fallito");
		web_show_xml_cmd_response(conn, "command", "0", msg);
		return;
	}
	web_show_xml_cmd_response(conn, "command", "1", "");

	return;
}


void web_manage_reboot_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	LOG_WARNING(  "reboot: received call" );

	
	int nTimeExit;
	char value[128];
	string sAction;
	try{
		string sValue = web_get_param(request_info, "value");
		if ( sValue.empty() || (!is_number(sValue))) {
			LOG_WARNING( "Ricevuta una richiesta reboot senza il parametro 'value'");
			web_show_xml_cmd_response(conn, "reboot", "0", "Specificare value");
			return;
		}
		try
		{
			nTimeExit = atoi(sValue.c_str());
			if (nTimeExit == -1) {
				//il valore -1 forza l'azione
			}else{
				int nTimeNow  = (int) (time(NULL));
				if (nTimeExit + (5*60) < nTimeNow){
					//se il comando e' piu' vecchio di 5 minuti
					LOG_WARNING( "comando di reboot scaduto");
					web_show_xml_cmd_response(conn, "reboot", "0", "comando di reboot scaduto");
					return;
				}
			}
			LOG_CRIT( "Comandato un reboot del server richiesto da <%s>", ip_to_string(request_info->remote_ip).c_str());		
			web_show_xml_cmd_response(conn, "reboot", "1", "");
			RebootServer();
			return;
		}
		catch(...)
		{
			LOG_ERROR( "Eccezione in atoi(%s)", value );
			web_show_xml_cmd_response(conn, "reboot", "0", "exception on value atoi");
		}
	}catch(...)
	{
		LOG_ERROR( "Eccezione in web_manage_reboot_request");
		web_show_xml_cmd_response(conn, "reboot", "0", "Errore in <shutdownserver>");
		return;
	}
	return;
}

void web_manage_shutdown_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	LOG_WARNING(  "shutdown: received call" );

	int nTimeExit;
	char value[128];
	string sAction;
	try{
		string sValue = web_get_param(request_info, "value");
		if ( sValue.empty() || (!is_number(sValue))) {
			LOG_WARNING( "Ricevuta una richiesta shutdown senza il parametro 'value'");
			web_show_xml_cmd_response(conn, "shutdown", "0", "Specificare value");
			return;
		}
		try
		{
			nTimeExit = atoi(sValue.c_str());
			if (nTimeExit == -1) {
				//il valore -1 forza l'azione
			}else{
				int nTimeNow  = (int) (time(NULL));
				if (nTimeExit + (5*60) < nTimeNow){
					//se il comando e' piu' vecchio di 5 minuti
					LOG_WARNING( "comando di shutdown scaduto");
					web_show_xml_cmd_response(conn, "shutdown", "0", "comando di shutdown scaduto");
					return;
				}
			}
			LOG_CRIT( "Comandato uno shutdown del server richiesto da <%s>", ip_to_string(request_info->remote_ip).c_str());		
			web_show_xml_cmd_response(conn, "shutdown", "1", "");
			ShutdownServer();
			return;
		}
		catch(...)
		{
			LOG_ERROR( "Eccezione in atoi(%s)", value );
			web_show_xml_cmd_response(conn, "shutdown", "0", "exception on value atoi");
		}
	}catch(...)
	{
		LOG_ERROR( "Eccezione in web_manage_shutdown_request");
		web_show_xml_cmd_response(conn, "shutdown", "0", "Errore in <shutdown>");
		return;
	}
	return;
}

void web_manage_unitinfo_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
    mg_printf(conn, "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "Content-Type: text/xml; charset=UTF-8\r\n");
	mg_printf(conn, "Cache: no-cache\r\n\r\n");
    mg_printf(conn, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
	mg_printf(conn, "<unit>");
	mg_printf(conn, "<module>");
    mg_printf(conn, "<type>controller</type>");
    mg_printf(conn, "<agent>%s</agent>", APP_AGENT);
    mg_printf(conn, "<version>%s</version>", APP_VERSION);
	mg_printf(conn, "<address>%s</address>", g_ctrlSettings.HttpServerAddress.c_str());
	mg_printf(conn, "<port>%d</port>", g_ctrlSettings.HttpServerPort);
    mg_printf(conn, "<exit>http://%s:%d/exit?value=%ld</exit>", g_ctrlSettings.HttpServerAddress.c_str(), g_ctrlSettings.HttpServerPort, time(NULL));
	mg_printf(conn, "<restart>http://%s:%d/restart?value=%ld</restart>", g_ctrlSettings.HttpServerAddress.c_str(), g_ctrlSettings.HttpServerPort, time(NULL));
    mg_printf(conn, "<reboot>http://%s:%d/reboot?value=%ld</reboot>", g_ctrlSettings.HttpServerAddress.c_str(), g_ctrlSettings.HttpServerPort, time(NULL));
    mg_printf(conn, "<shutdown>http://%s:%d/shutdown?value=%ld</shutdown>", g_ctrlSettings.HttpServerAddress.c_str(), g_ctrlSettings.HttpServerPort, time(NULL));
	mg_printf(conn, "<uptime>%ld</uptime>", time(NULL)-g_startTime);
	mg_printf(conn, "</module>");
	mg_printf(conn, "</unit>");
	return;
}

//static void * web_manager_callback( enum mg_event event, struct mg_connection *conn, const struct mg_request_info *request_info ) //Mongoose ver. 3.1
static void * web_manager_callback( enum mg_event event, struct mg_connection *conn ) //Mongoose ver. 3.7
{
	struct mg_request_info *request_info = mg_get_request_info(conn);//Mongoose ver. 3.7
	std::string method(request_info->request_method);
    if( event == MG_NEW_REQUEST ) 
    {
		if (method == "POST") {
			/*reading the post data that comes in*/
			int max_request=150000;
			int bytes = 0;
			char buffer[1000];
			std::string data;
			while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
				data = data.append(buffer, bytes);
				if(data.length()>max_request){
					web_show_404(conn, request_info, NULL);
				}
			}
			LOG_DEBUG(  "received POST data: %s",  data.c_str() );

		}

		if(!strcmp( request_info->uri, "/exit" ))
		{
			web_manage_exit_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/restart" ))
		{
			web_manage_restart_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/reboot" ))
		{
			web_manage_reboot_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/shutdown" ))
		{
			web_manage_shutdown_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/unitinfo" ))
		{
			web_manage_unitinfo_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/command" ))
		{
			web_manage_command_request(conn, request_info);
		}
		else
		{
			return 0; // Let mongoose do its default handling
		}
		return "ok"; // We're done, tell mongoose

    }
 
    return 0; // Let mongoose do its default handling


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

  exit(EXIT_FAILURE);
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
      break;
    }
  }

  if (i == MAX_WEB_OPTIONS - 3) {
    die("%s", "Too many options specified");
  }
}

std::string findIpAddressFromHost(void)
{
#ifdef WIN32
	// Get the local hostname
	char szHostName[255];
	gethostname(szHostName, 255);
	if((gethostname(szHostName, 255) != 0)||(szHostName==NULL)||(strlen(szHostName) == 0)){
		LOG_ERROR_CODE( WSAGetLastError(), "findIpAddressFromHost - none value from gethostname");
		return std::string("0.0.0.0");
	}
	else
		LOG_TRACE( "gethostname returns <%s>", szHostName);
	struct hostent *host_entry;
	host_entry=gethostbyname(szHostName);

	if(host_entry == NULL)
	{
		LOG_WARNING( "findIpAddressFromHost - none value from gethostbyname(%s)", szHostName);
		return std::string("0.0.0.0");
	}
	LOG_TRACE( "gethostbyname ok - %s - %d", host_entry->h_name, host_entry->h_length);

	return std::string( inet_ntoa (*(struct in_addr *)*host_entry->h_addr_list) );
#endif 
	return std::string("");
}

std::string findHostFromRequest(const struct mg_request_info *request_info)
{
	std::string name, value, host;
	for (int i = 0; i < request_info->num_headers; i++) {
		name = request_info->http_headers[i].name;
		value = request_info->http_headers[i].value;
		if((name.compare(std::string("Host")) == 0)||(name.compare(std::string("host")) == 0))
		{
			//bisogna tirar via la porta, se c'e'
			size_t pos;
			pos = value.find(":");
			host = (pos==std::string::npos) ? value : value.substr(0, pos);
			if((host.compare("localhost")==0)||(host.compare("127.0.0.1")==0))
			{
				LOG_TRACE( "findHostFromRequest %s; skip..", host.c_str());
				return std::string("");
			}
			return std::string(host);
		}
	}

	return std::string("");
}

struct mg_context * web_InitContext()
{
	if (g_ctrlSettings.HttpServerPort <= 0) {
		LOG_ERROR( "Start_WebServer: Inizializzazione WebContext saltata");
		return NULL;
	}
	LOG_INFO( "Start_WebServer - avvio..");



	char *options[MAX_WEB_OPTIONS];
	options[0] = NULL;
	char bindparam[50];
	memset(bindparam, 0x00, sizeof(bindparam));
	if (g_ctrlSettings.HttpServerAddress.empty()) {
//		g_ctrlSettings.HttpServerAddress = "0.0.0.0";
		sprintf(bindparam, "%d", g_ctrlSettings.HttpServerPort);
		LOG_INFO( "web_InitContext: Inizializzazione WebContext su tutti gli ip disponibili");
	}else if ( g_ctrlSettings.HttpServerAddress.compare( std::string ( "localhost" ) ) == 0 ){
		sprintf(bindparam, "127.0.0.1:%d", g_ctrlSettings.HttpServerPort);
		g_ctrlSettings.HttpServerAddress = "127.0.0.1";
	}else
		sprintf(bindparam, "%s:%d", g_ctrlSettings.HttpServerAddress.c_str(), g_ctrlSettings.HttpServerPort);

	if(!g_ctrlSettings.PhpPath.empty())
	{
		LOG_INFO( "Start_WebServer - cgi_interpreter %s", g_ctrlSettings.PhpPath.c_str());
		set_option(options, "cgi_interpreter", g_ctrlSettings.PhpPath.c_str());
//			set_option(options, "cgi_extensions", ".php,.htm");//nella versione 3.7 non c'e' +
		set_option(options, "cgi_pattern", "**.cgi$|**.htm$|**.php$");//Mongoose ver. 3.7 (permette di limitare l'interprete a specifiche directory; es. "/cgi-bin/**.cgi")
	}
	if(!g_ctrlSettings.WebRoot.empty())
	{
		LOG_INFO( "Start_WebServer - document_root %s", g_ctrlSettings.WebRoot.c_str());
		set_option(options, "document_root", g_ctrlSettings.WebRoot.c_str());
	}
 		
#ifdef _DEBUG
		set_option(options, "enable_directory_listing", "yes");
#endif


//	set_option(ctx, "listening_ports", "localhost:8081"); //NOT OK
//	set_option(ctx, "listening_ports", "127.0.0.1:8081"); //OK
	set_option(options, "listening_ports", bindparam);
	set_option(options, "num_threads", "3");

    struct mg_context *ctx;
//	ctx = mg_start(web_manager_callback, NULL, (const char **) options); //Mongoose ver. 3.1
	ctx = mg_start(&web_manager_callback, NULL, (const char **) options); //Mongoose ver. 3.7
	for (int i = 0; options[i] != NULL; i++) {
		free(options[i]);
	}
	if(ctx == NULL) {
		LOG_ERROR(  "ERRORE: WebContext non inizializzato");
		return NULL;
	}
	

	LOG_INFO(  "mg_version:%s", mg_version());
	LOG_INFO(  "WebContext inizializzato su %s", bindparam);
	return ctx;
}


void TerminateChilds(int parentpid){
	if(parentpid > 0){
		char sCommandLine[1024];
		sprintf(sCommandLine, "wmic process where 'parentprocessid=\"%d\" and name!=\"%s.exe\"' call terminate", parentpid, APP_NAME);
		LOG_INFO( "Eseguo %s", sCommandLine);
		if(!RunCommandSilent(sCommandLine))
//		if(!RunCommandScript(std::string(sCommandLine)))
			LOG_WARNING( "Comando <%s> fallito.", sCommandLine);
/*
		int retcode = system(sCommandLine);
		if (retcode != 0)
			LOG_WARNING( "Eseguito comando <%s>. Ricevuta risposta %d", sCommandLine, retcode);
*/
	}
}

int main(int argc, char* argv[])
{
	g_startTime = time(NULL);
	char username[256+1];
	DWORD username_len = 256+1;
	GetUserName(username, &username_len);
	g_ctrlSettings.WinUser = username;

	if(argc < 2)
	{
		return 4;//EXIT_FAILURE;
	}

//////////////////////////////////////////////////////
//// gestione dei parametri
//////////////////////////////////////////////////////
	string cmdline = std::string(::GetCommandLine());
	CMDLINE_INIT(999);
	int ret = CMDLINE_PARSE_ARGS(argc, argv);

	// our cmd line parser object

	int num = CMDLINE_GET_NUM_PARAMS();
	string value;

	CMDLINE_GET_STRING("-l", "", value);
	g_ctrlSettings.LogFile = value.c_str();
	g_ctrlSettings.LogName = "CtrlManager";
	g_ctrlSettings.LogLevel = CMDLINE_GET_INT("-z", "6");
	g_ctrlSettings.LogMaxFileBytesSize = 5 * 1024 * 1024;
	g_ctrlSettings.LogMaxNumFiles = 5;
	g_ctrlSettings.ConfigureLogger();

	CMDLINE_GET_STRING("-t", "", value);
	if(!value.empty())
		g_ctrlSettings.DirectoryTemporanea = value.c_str();

	CMDLINE_GET_STRING("-c", "", value);
	g_ctrlSettings.HttpServerAddress = value.c_str();
	g_ctrlSettings.HttpServerPort = CMDLINE_GET_INT("-d", "8088");

	g_ctrlSettings.CtrlPid = CMDLINE_GET_INT("-p", "-1");
	CMDLINE_GET_STRING("-u", "", value);
	g_ctrlSettings.CtrlUrl = value;

	LOG_DEBUG("CtrlPid=%d", g_ctrlSettings.CtrlPid);
	LOG_DEBUG("CtrlUrl=%s", g_ctrlSettings.CtrlUrl.c_str());
	LOG_DEBUG("DirectoryTemporanea=%s", g_ctrlSettings.DirectoryTemporanea.c_str());

	bool chekpid = (g_ctrlSettings.CtrlPid > 0);
	bool checkurl = (!g_ctrlSettings.CtrlUrl.empty());
	if((chekpid == false) &&(checkurl == false))
	{
		LOG_WARNING(  "None control parameter: need exit..");
		LOG_STOP();
		return return_value;
	}

	signal(SIGINT, stop_program);
	signal(SIGTERM, stop_program);
	signal(SIGBREAK, stop_program);

    // Initialize HTTP layer 
    static struct mg_context *web_ctx = web_InitContext();

	if(g_ctrlSettings.OpenCtrlProcess() == false)
	{
		g_want_stop=true;
		LOG_WARNING(  "OpenCtrlProcess failed: need exit..");
	}

	int i=0;
	int nFailed=0;
	int pid2monitor=g_ctrlSettings.CtrlPid;
	while (!g_want_stop) {
		Sleep(500);

		i++;
		
		if (i > 240) {//ogni 2 minuti
			i = 0;
			int ret = g_ctrlSettings.CheckProcess();
			switch(ret) 
			{
				case K_APPSTATUS_LIVING:
				case K_APPSTATUS_NOAPP:
				{
					if(g_ctrlSettings.CheckUrl() == false)
					{
						nFailed++;
						i = 50;
						if(nFailed >= 5)
						{
							LOG_WARNING(  "CheckUrl failed: need reboot..");
							RebootServer();
						}
					}
					else
					{
						nFailed=0;
					}
					break;
				}
				case K_APPSTATUS_DEATH:
				{
					if(checkurl == false)
					{
						//se si chiede di monitorare solo il pid (senza url), allora e' il momento del reboot
						LOG_WARNING(  "Application death: need reboot..");
						RebootServer();
					}
					else{
						LOG_WARNING(  "Application death: need exit..");
						TerminateChilds(pid2monitor);
						g_want_stop=true;
					}
					break;
				}
			}
		}
	}
	if(web_ctx)
	{
		LOG_DEBUG(  "mg_stop..");
		mg_stop(web_ctx);
	}

	LOG_STOP();
	return return_value;
}

