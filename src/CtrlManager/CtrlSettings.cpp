// Settings.cpp: implementation of the CCtrlSettings class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "CtrlSettings.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif
#include <io.h>
#include <direct.h>
#include <vector>

#define CURL_STATICLIB

extern "C" {
#include "curl/curl.h"
//#include "curl/types.h"
#include "curl/easy.h"
}


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

struct http_response_data {
    size_t size;
    char* data;
};
 
static size_t WriteResponseCallback(void *contents, size_t size, size_t nmemb, void *userp)
{
  size_t realsize = size * nmemb;
  struct http_response_data *http_data = (struct http_response_data *)userp;
 
  http_data->data = (char*)realloc(http_data->data, http_data->size + realsize + 1);
  if(http_data->data == NULL) {
    /* out of memory! */ 
    printf("not enough memory (realloc returned NULL)\n");
    return 0;
  }
 
  memcpy(&(http_data->data[http_data->size]), contents, realsize);
  http_data->size += realsize;
  http_data->data[http_data->size] = 0;
 
  return realsize;
}

static size_t onDataReceived(char* ptr, size_t size, size_t nmemb, void* userdata)
{
    static_cast<std::string*>(userdata)->append(ptr, size * nmemb);
    return size * nmemb;
}

CCtrlSettings::CCtrlSettings()
{
	HttpServerAddress=""; //fa la bind su INADDR_ANY
	HttpServerPort=8088;
	CtrlUrl = "http://127.0.0.1/unitinfo";
	CtrlPid = -1;
	QuadHandle = NULL;

}


CCtrlSettings::~CCtrlSettings()
{
	if(	QuadHandle )
		CloseHandle( QuadHandle );
	QuadHandle = NULL;
}


void CCtrlSettings::ConfigureLogger(){
	if(!LogFile.empty())
	{
/*
//		LOG_ADD_OPTION("--daily_log", "1");
		LOG_ADD_OPTION("--rotating_log", "1");
		LOG_ADD_OPTION("--appname", LogName.c_str());
		LOG_ADD_OPTION("--username", WinUser.c_str());
		LOG_ADD_OPTION("--filename", LogFile.c_str());
		char opt1[MAX_PATH];
		memset(opt1, 0x00, sizeof(opt1));
		sprintf(opt1, "%d", LogLevel);
		LOG_ADD_OPTION("--loglevel", opt1);

		char opt2[MAX_PATH];
		memset(opt2, 0x00, sizeof(opt2));
		sprintf(opt2, "%d", LogMaxFileBytesSize);
		LOG_ADD_OPTION("--max_file_size", opt2);

		char opt3[MAX_PATH];
		memset(opt3, 0x00, sizeof(opt3));
		sprintf(opt3, "%d", LogMaxNumFiles);
		LOG_ADD_OPTION("--max_num_files", opt3);
		LOG_ADD_OPTION("--add_debug_trace", "0");

		LOG_START()
*/

		std::vector<const char*> logargs;  

		logargs.push_back("--rotating_log=1");

		char opt1[MAX_PATH];
		memset(opt1, 0x00, sizeof(opt1));
		sprintf(opt1, "--filename=%s", LogFile.c_str());
		logargs.push_back(opt1);

		char opt2[MAX_PATH];
		memset(opt2, 0x00, sizeof(opt2));
		sprintf(opt2, "--loglevel=%d", LogLevel);
		logargs.push_back(opt2);

		char opt3[MAX_PATH];
		memset(opt3, 0x00, sizeof(opt3));
		sprintf(opt3, "--max_num_files=%d", LogMaxNumFiles);
		logargs.push_back(opt3);

		char opt4[MAX_PATH];
		memset(opt4, 0x00, sizeof(opt4));
		sprintf(opt4, "--max_file_size=%d", LogMaxFileBytesSize);
		logargs.push_back(opt4);

		char opt5[MAX_PATH];
		memset(opt5, 0x00, sizeof(opt5));
		sprintf(opt5, "--appname=%s", LogName.c_str());
		logargs.push_back(opt5);

		char opt6[MAX_PATH];
		memset(opt6, 0x00, sizeof(opt6));
		sprintf(opt6, "--username=%s", WinUser.c_str());
		logargs.push_back(opt6);

		logargs.push_back("--add_debug_trace=0");
		LOG_INIT(logargs.size(), &logargs[0])

	}
	LOG_NOTICE( "************************** %s Versione %s ****************************************************", APP_NAME, APP_VERSION );
	LOG_NOTICE("The compilation date and time of the current application is: %s  %s", __DATE__, __TIME__);
}

bool CCtrlSettings::OpenCtrlProcess()
{
	if(CtrlPid <= 0){
		LOG_INFO("OpenProcess skip: none process to open" );
		return true;
	}
	DWORD rc;
	QuadHandle = OpenProcess(PROCESS_QUERY_INFORMATION, TRUE, CtrlPid);
	if(	!QuadHandle)
	{
		rc=GetLastError();
		LOG_ERROR_CODE( rc, "OpenProcess (%d) failed", CtrlPid );
		CtrlPid = -1;
		return false;
	}
	LOG_INFO("OpenProcess (%d) success", CtrlPid );
	return true;
}

int CCtrlSettings::CheckProcess()
{
	DWORD ProcessError;
	if(	!QuadHandle )
	{
		LOG_DEBUG("CheckProcess (%d): NOAPP", CtrlPid);
		return K_APPSTATUS_NOAPP;
	}
	BOOL okprocess = GetExitCodeProcess(QuadHandle, &ProcessError);
	if(	ProcessError==STILL_ACTIVE)
	{
		LOG_DEBUG("CheckProcess (%d): LIVING", CtrlPid);
		return K_APPSTATUS_LIVING;
	}
	QuadHandle = NULL;
	LOG_DEBUG("CheckProcess (%d): DEATH", CtrlPid);
	CtrlPid = -1;
	return K_APPSTATUS_DEATH;
}

bool CCtrlSettings::CheckUrl(void){
	if(CtrlUrl.empty()){
		LOG_DEBUG("CheckUrl skip: none url to open" );
		return true;
	}

	std::string buffer;
	LOG_TRACE( "calling %s", CtrlUrl.c_str());
	bool ret = false;

	CURL *curl;
	CURLcode res;
	// In windows, this will init the winsock stuff  
	curl_global_init(CURL_GLOBAL_ALL);
	// get a curl handle 
	curl = curl_easy_init();
	if(!curl) 
	{
		curl_global_cleanup();
		LOG_ERROR( "curl_easy_init failed" );
		return ret;	
	}

	// First set the URL that is about to receive our POST. This URL can
	// just as well be a https:// URL if that is what should receive the
	// data.  
	curl_easy_setopt(curl, CURLOPT_URL, CtrlUrl.c_str());
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &buffer);
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &onDataReceived);
	// Time-out connect operations after this amount of seconds
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 2);
	// Time-out the read operation after this amount of seconds
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10);
	curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0);	
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0);
	curl_easy_setopt(curl, CURLOPT_MAXCONNECTS , 1);
	// Perform the request, res will get the return code  
	res = curl_easy_perform(curl);
	// Check for errors  
	if(res != CURLE_OK){
		long response_code;
		if( curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code) == CURLE_OK){
			if((res == CURLE_RECV_ERROR)&&(response_code == 200)){
				LOG_DEBUG( "CheckUrl of <%s> ok with warnings: [http %d] [received %d bytes] %d - %s ", CtrlUrl.c_str(), response_code, buffer.length(), res, curl_easy_strerror(res) );
				ret = true;
			}else{
				LOG_ERROR( "CheckUrl of <%s> failed: (http %d) %d - %s", CtrlUrl.c_str(), response_code, res, curl_easy_strerror(res) );
			}
		}else{
			LOG_ERROR( "CheckUrl of <%s> failed: %d - %s", CtrlUrl.c_str(), res, curl_easy_strerror(res) );
		}
	}
	else{
		ret = true;
		LOG_DEBUG("CheckUrl ok");
	}

	/* always cleanup */ 
	curl_easy_cleanup(curl);
	curl_global_cleanup();


	return ret;
}
/*
bool CCtrlSettings::CheckUrl(void){
	if(CtrlUrl.empty()){
		LOG_DEBUG("CheckUrl skip: none url to open" );
		return true;
	}

	struct http_response_data http_data;
    http_data.size = 0;
    http_data.data = (char*)malloc(4096); // reasonable size initial buffer 
    if(NULL == http_data.data) {
		LOG_ERROR( "Failed to allocate memory" );
		return false;	
    }
	LOG_TRACE( "calling %s", CtrlUrl.c_str());
    http_data.data[0] = '\0';
	bool ret = false;

	CURL *curl;
	CURLcode res;
	// In windows, this will init the winsock stuff  
	curl_global_init(CURL_GLOBAL_ALL);
	// get a curl handle 
	curl = curl_easy_init();
	if(!curl) 
	{
		curl_global_cleanup();
		LOG_ERROR( "curl_easy_init failed" );
		return ret;	
	}

	// First set the URL that is about to receive our POST. This URL can
	// just as well be a https:// URL if that is what should receive the
	// data.  
	curl_easy_setopt(curl, CURLOPT_URL, CtrlUrl.c_str());
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteResponseCallback);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &http_data);
	// Time-out connect operations after this amount of seconds
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 2);
	// Time-out the read operation after this amount of seconds
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 45);
	// Perform the request, res will get the return code  
	res = curl_easy_perform(curl);
	// Check for errors  
	if(res != CURLE_OK){
		LOG_ERROR("CheckUrl of <%s> failed: %s", CtrlUrl.c_str(), curl_easy_strerror(res));
	}
	else if(http_data.data){
		ret = true;
		LOG_DEBUG("CheckUrl ok");
	}

	/// always cleanup
	curl_easy_cleanup(curl);
	curl_global_cleanup();

	if(http_data.data)
		free(http_data.data);

	return ret;
}

*/
/*
std::string CCtrlSettings::utf8_encode(CString str)
{
	std::string ret="";
	unsigned int i;

	try
	{
		for (i = 0; i < str.GetLength(); i++) {
			char ch = str.GetAt(i);
			if ( ((ch >= '0') && (ch <= '9')) ||
				 ((ch >= 'a') && (ch <= 'z')) ||
				 ((ch >= 'A') && (ch <= 'Z')) ||
				 (ch == ':') || 
				 (ch == '/') || 
				 (ch == '.') || 
				 (ch == ' ') || 
				 (ch == ',') || 
				 (ch == '?') || 
				 (ch == '-') || 
				 (ch == '_') || 
				 (ch == '(') || 
				 (ch == ')') || 
				 (ch == '[') || 
				 (ch == ']') || 
				 (ch == '{') || 
				 (ch == '}') || 
				 (ch == '#') || 
				 (ch == '+') || 
				 (ch == '*') || 
				 (ch == '^') || 
				 (ch == '%') || 
				 (ch == '!') || 
				 (ch == '|') || 
				 (ch == '=') ){
				 
				 ret += ch;
			} 
			else if(ch == '"'){
				ret += "&quot;";
			}
			else if(ch == '&'){
				ret += "&amp;";
			}
			else if(ch == '>'){
				ret += "&gt;";
			}
			else if(ch == '<'){
				ret += "&lt;";
			}
			else if(ch == '\''){
				ret += "&apos;";
			}
			else if(ch == 'à'){
				ret += "&#224;";
			}
			else if(ch == 'è'){
				ret += "&#232;";
			}
			else if(ch == 'é'){
				ret += "&#233;";
			}
			else if(ch == 'ì'){
				ret += "&#236;";
			}
			else if(ch == 'ò'){
				ret += "&#242;";
			}
			else if(ch == 'ù'){
				ret += "&#249;";
			}
			else if(ch == 'ç'){
				ret += "&#231;";
			}
			else if(ch == '@'){
				ret += "&#64;";
			}
			else if(ch == '\n'){
				ret += "&lt;br&gt;";
			}
			else {
				char tmp[10];
				sprintf(tmp, "&#%d;", ch&0x0FF);
				ret += tmp;
//			LOG_INFO( "carattere: [%c(%d)(%ld)] dopo; [%s]", ch, (int)ch, (unsigned int)ch, tmp);

			}
		}

	}catch(...)
	{
		return CString("exception on utf8_encode");
	}
//	LOG_INFO( "prima: [%s] dopo; [%s]", str, ret);
	return ret;
}




std::string CCtrlSettings::escapeHTML(CString s)
{
   std::string sb="";
   int n = s.GetLength();
   for (int i = 0; i < n; i++) {
      char ch = s.GetAt(i);
		if ( ((ch >= '0') && (ch <= '9')) ||
			 ((ch >= 'a') && (ch <= 'z')) ||
			 ((ch >= 'A') && (ch <= 'Z')) ||
			 (ch == ':') || 
			 (ch == '/') || 
			 (ch == '.') || 
			 (ch == ' ') || 
			 (ch == ',') || 
			 (ch == '?') || 
			 (ch == '-') || 
			 (ch == '_') || 
			 (ch == '(') || 
			 (ch == ')') || 
			 (ch == '[') || 
			 (ch == ']') || 
			 (ch == '{') || 
			 (ch == '}') || 
			 (ch == '#') || 
			 (ch == '+') || 
			 (ch == '*') || 
			 (ch == '^') || 
			 (ch == '%') || 
			 (ch == '!') || 
			 (ch == '|') || 
			 (ch == '=') ){
			 
			 sb += ch;
		}else{
			int ci = (int)ch;
			switch (ci) {
				case (int)'<': sb+=("&lt;"); break;
				case (int)'>': sb+=("&gt;"); break;
				case (int)'&': sb+=("&amp;"); break;
				case (int)'"': sb+=("&quot;"); break;
				case (int)'à': sb+=("&agrave;");break;
				case (int)'À': sb+=("&Agrave;");break;
				case (int)'â': sb+=("&acirc;");break;
				case (int)'Â': sb+=("&Acirc;");break;
				case (int)'ä': sb+=("&auml;");break;
				case (int)'Ä': sb+=("&Auml;");break;
				case (int)'å': sb+=("&aring;");break;
				case (int)'Å': sb+=("&Aring;");break;
				case (int)'æ': sb+=("&aelig;");break;
				case (int)'Æ': sb+=("&AElig;");break;
				case (int)'ç': sb+=("&ccedil;");break;
				case (int)'Ç': sb+=("&Ccedil;");break;
				case (int)'é': sb+=("&eacute;");break;
				case (int)'É': sb+=("&Eacute;");break;
				case (int)'è': sb+=("&egrave;");break;
				case (int)'È': sb+=("&Egrave;");break;
				case (int)'ê': sb+=("&ecirc;");break;
				case (int)'Ê': sb+=("&Ecirc;");break;
				case (int)'ë': sb+=("&euml;");break;
				case (int)'Ë': sb+=("&Euml;");break;
				case (int)'ï': sb+=("&iuml;");break;
				case (int)'Ï': sb+=("&Iuml;");break;
				case (int)'ô': sb+=("&ocirc;");break;
				case (int)'Ô': sb+=("&Ocirc;");break;
				case (int)'ö': sb+=("&ouml;");break;
				case (int)'Ö': sb+=("&Ouml;");break;
				case (int)'ø': sb+=("&oslash;");break;
				case (int)'Ø': sb+=("&Oslash;");break;
				case (int)'ß': sb+=("&szlig;");break;
				case (int)'ù': sb+=("&ugrave;");break;
				case (int)'Ù': sb+=("&Ugrave;");break;         
				case (int)'û': sb+=("&ucirc;");break;         
				case (int)'Û': sb+=("&Ucirc;");break;
				case (int)'ü': sb+=("&uuml;");break;
				case (int)'Ü': sb+=("&Uuml;");break;
				case (int)'®': sb+=("&reg;");break;         
				case (int)'©': sb+=("&copy;");break;   
				case (int)'€': sb+=("&euro;"); break;
				// be carefull with this one (non-breaking whitee space)
				case (int)' ': sb+=("&nbsp;");break;         

				default:  
					{ 
						char tmp[10];
						sprintf(tmp, "&#%d;", ch&0x0FF);
						sb+= tmp;
			LOG_INFO( "carattere: [%c(%d)(%ld)] dopo; [%s]\n", ch, (int)'à', (unsigned int)ch, tmp);
						break;
					}
			}
		}


   }
   return sb;
}
*/