
#include <iostream>
#include <stdlib.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <signal.h>

#include <sstream>
#include <iostream>
#include <iterator>







#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define stat _stat
#define mkdir _mkdir
#else
#include <unistd.h>
#endif

#ifdef _WIN32
#include <sys/timeb.h>
#else
#include <sys/time.h>
#endif

#define CURL_STATICLIB


extern "C" {
#include "curl/curl.h"
//#include "curl/types.h"
#include "curl/easy.h"
}

#include "eng_log.h"
#include "eng_buffer.h"



#include "quad_manager_defines.h"
#include "Mp4ProxyUtils.h"


using namespace std;




/*
#define SAFE_DELETE(p) { if( p != 0 ) { delete p; p = 0; } }
#define SAFE_DELETE_ARRAY(p) { if( p != 0 ) { delete [] p; p = 0; } }
#ifdef _WIN32
#define msleep(a) Sleep(a)
#else
#define msleep(a) usleep(a * 1000)
#endif
*/


#define MY_ABS(a) (a >= 0) ? (a) : (0-a)




static unsigned int get_current_time_millis() {
	unsigned int millis=0;
#ifdef _WIN32
	struct _timeb temp;
	_ftime(&temp);
	millis = ((unsigned int)temp.time)*1000 + (unsigned int)temp.millitm;
#else 
	struct timeval temp;
	gettimeofday(&temp, NULL);
	millis = temp.tv_sec*1000 + (temp.tv_usec / 1000);
#endif 
	return millis;
}

static std::string to_hex_string(char val) {
	char s[100];
	sprintf(s, "%%%X", val&0x0FF);
	return string(s);
}

static char from_hex_string(const char* aString) {
	unsigned int res = 0;
	sscanf(aString, "%X", &res);
	return static_cast<char>(res);
}

std::string escape(std::string aString) {
	if(aString=="")
		return "";
	string prima = aString;
	string dopo = "";
	for(int i=0; i< prima.length(); i++)
	{
		dopo += to_hex_string(prima.at(i));
	}
	return dopo;
}


//////////////////////////////////////////////////////////////////////////////////////////////////////////////
unsigned char* ASCIItoUNICODE (unsigned char ch)                                                             
{                                                                                                            
	unsigned char Val[2];                                                                                        
	if ((ch < 192)&&(ch != 168)&&(ch != 184))  {Val[0] = 0; Val[1] = ch;    return Val;}                         
	if (ch == 168) {Val[0] = 208;   Val[1] = 129;   return Val;}                                                 
	if (ch == 184) {Val[0] = 209;   Val[1] = 145;   return Val;}                                                 
	if (ch < 240)  {Val[0] = 208;   Val[1] = ch-48; return Val;}                                                 
	if (ch < 249)  {Val[0] = 209;   Val[1] = ch-112;        return Val;}                                         
}
unsigned int* ConvertStringToUnicode (unsigned char *string)                                                          
{                                                                                                            
    unsigned int size=0, *NewString;                                                                         
        unsigned char* Uni;                                                                                  
    while (string[size++]!=0);                                                                               
        NewString = (unsigned int*)malloc(sizeof(unsigned int)*2*size-1);                                    
        NewString[0]=2*size-1;                                                                               
        size=0;                                                                                              
        while (string[size]!=0)                                                                              
        {                                                                                                    
            Uni = ASCIItoUNICODE(string[size]);                                                              
            NewString[2*size+1]=Uni[0];                                                                      
            NewString[2*size+2]=Uni[1];                                                                      
            size++;                                                                                          
        }                                                                                                    
        return NewString;                                                                                    
}                                                                                                            
                                                                                                             
void UnicodePrint(unsigned int* Message)     
{                                                                                                            
        int size, i;                                                                                         
                                                                                                             
        size=Message[0];                                                                                     
        if (Message[1] == 0) i=2;                                                                            
                else i=1;                                                                                    
                                                                                                             
                while (i<size)                                                                               
                {                                                                                            
                printf("%C",Message[i]);                                                                     
                        i++;                                                                                 
                }                                                                                            
}
////////////////////////////////////////////////////////////////////////////////////////////
std::string www_form_urlencode(const std::string &s)
{
    //RFC 3986 section 2.3 Unreserved Characters (January 2005)
    const std::string unreserved = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.~";

    std::string escaped="";
    for(size_t i=0; i<s.length(); i++)
    {
        if (unreserved.find_first_of(s[i]) != std::string::npos)
        {
            escaped.push_back(s[i]);
        }
        else
        {
            escaped.append("%");
            char buf[3];
            sprintf(buf, "%.2X", s[i]);
            escaped.append(buf);
        }
    }
    return escaped;
}


std::string url_encode(std::string str)
{
	std::ostringstream os;
	unsigned int i;

	try
	{
	for (i = 0; i < str.length(); i++) {
		char ch = str.at(i);
		if ( ((ch >= '0') && (ch <= '9')) ||
			 ((ch >= 'a') && (ch <= 'z')) ||
			 ((ch >= 'A') && (ch <= 'Z')) ||
			 (ch == ':') || 
			 (ch == '/') || 
			 (ch == '.') || 
			 (ch == '?') || 
			 (ch == '-') || 
			 (ch == '_') || 
			 (ch == '=') ){
			 
			 os << ch;
		} 
		else if(ch == ' '){
			os << "+";
		}
		else if(ch == '"'){
			os << "&quot;";
		}
		else if(ch == '&'){
			os << "&amp;";
		}
		else if(ch == '>'){
			os << "&gt;";
		}
		else if(ch == '<'){
			os << "&lt;";
		}
		else {
			char tmp[10];
//			sprintf(tmp, "%%%02x", ch);
			sprintf(tmp, "%%%X", ch&0x0FF);
			os << tmp;
		}
	}
	}catch(...)
	{
		return std::string("exception on url_encode");
	}
	return os.str();
}

std::string utf8_encode(std::string str)
{
	std::ostringstream os;
	unsigned int i;

	try
	{
	for (i = 0; i < str.length(); i++) {
		char ch = str.at(i);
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
			 
			 os << ch;
		} 
		else if(ch == '"'){
			os << "&quot;";
		}
		else if(ch == '&'){
			os << "&amp;";
		}
		else if(ch == '>'){
			os << "&gt;";
		}
		else if(ch == '<'){
			os << "&lt;";
		}
		else if(ch == '\''){
			os << "&apos;";
		}
/*
		else if(ch == 'à'){
			os << "&#224;";
		}
		else if(ch == 'è'){
			os << "&#232;";
		}
		else if(ch == 'é'){
			os << "&#233;";
		}
		else if(ch == 'ì'){
			os << "&#236;";
		}
		else if(ch == 'ò'){
			os << "&#242;";
		}
		else if(ch == 'ù'){
			os << "&#249;";
		}
*/
		else {
			char tmp[10];
			sprintf(tmp, "&#%d;", ch&0x0FF);
			os << tmp;
		}
	}
	}catch(...)
	{
		return std::string("exception on utf8_encode");
	}
	return os.str();
}



std::string utf8_encode2(std::string str, CEngLog* pLogger)
{
	std::ostringstream os;
	unsigned int i;

	try
	{
	for (i = 0; i < str.length(); i++) {
		char ch = str.at(i);
		if (pLogger) {
			pLogger->Log(ENG_LOG_INFO, "encode [%d][%c]", i, ch);
		}

		if ( ((ch >= '0') && (ch <= '9')) ||
			 ((ch >= 'a') && (ch <= 'z')) ||
			 ((ch >= 'A') && (ch <= 'Z')) ||
			 (ch == ':') || 
			 (ch == '/') || 
			 (ch == '.') || 
			 (ch == '?') || 
			 (ch == '-') || 
			 (ch == '_') || 
			 (ch == '=') ){
			 
			 os << ch;
		} 
		else if(ch == ' '){
			os << "+";
		}
		else if(ch == '"'){
			os << "&quot;";
		}
		else if(ch == '&'){
			os << "&amp;";
		}
		else if(ch == '>'){
			os << "&gt;";
		}
		else if(ch == '<'){
			os << "&lt;";
		}
/*
		else if(ch == 'à'){
//			os << "%%e1";
			os << "&#224;";
		}
		else if(ch == 'è'){
//			os << "%%e8";
			os << "&#232;";
		}
		else if(ch == 'é'){
//			os << "%%e9";
			os << "&#233;";
		}
		else if(ch == 'ì'){
//			os << "%%ec";
			os << "&#236;";
		}
		else if(ch == 'ò'){
//			os << "%%f2";
			os << "&#242;";
		}
		else if(ch == 'ù'){
//			os << "%%f9";
			os << "&#249;";
		}
*/
		else {
			char tmp[10];
			sprintf(tmp, "&#%d;", ch&0x0FF);
			os << tmp;
			if (pLogger) {
				pLogger->Log(ENG_LOG_DEBUG_PARANOIC, "encode [%c][%d][%X][%d][%s]", ch, ch, ch, tmp);
			}
		}
	}
	}catch(...)
	{
		return std::string("exception on url_encode");
	}
	return os.str();
}


static void substitute(const string & var, string & orig, 
					   const string & val)
{
	string::size_type idx = 0;

	while (idx < orig.size() && (idx = orig.find(var, idx)) != string::npos) {
		orig.replace(idx, var.size(), val);
		idx += val.size();
	}
}

void url_decode(std::string& URL)
{
	if(URL.empty())
		return;
	string::size_type idx=0;
	char val, val2, ch;

	substitute("+", URL, " ");
	substitute("&quot;", URL, "\"");
	substitute("&amp;", URL, "&");
	substitute("&gt;", URL, ">");
	substitute("&lt;", URL, "<");
	while ((idx = URL.find("%", idx)) != string::npos) {
		val = URL[idx+1];

		if (val > 'Z') val-=0x20;
		val = val - '0';
		if (val < 0) val=0; 
		if (val > 9) val-=7;
		if (val > 15) val=15;

		val2 = URL[idx+2];
		if (val2 > 'Z') val2-=0x20;
		val2 = val2 - '0';
		if (val2 < 0) val2=0; 
		if (val2 > 9) val2-=7;
		if (val2 > 15) val2=15;

		ch = val*16+val2;
		URL.replace(idx, 3, 1, ch);
		idx += 1;
	}
}


static size_t onDataReceived
(
    char* ptr,
    size_t size,
    size_t nmemb,
    void* userdata
)
{
    static_cast<std::string*>(userdata)->append(ptr, size * nmemb);
    return size * nmemb;
}


static size_t write_data(void *ptr, size_t size, size_t nmemb, void *stream)
{
	CEngBuffer *buf = (CEngBuffer*) stream;
	buf->AddData( (unsigned char*) ptr, size*nmemb);
	return size*nmemb;
}

struct put_data
{
  char *data;
  size_t len;
};

static size_t read_data(void *ptr, size_t size, size_t nmemb, void *stream)
{
	put_data *userdata = (put_data*) stream;
	size_t curl_size = nmemb * size;
	size_t to_copy = (userdata->len < curl_size) ? userdata->len : curl_size;
	memcpy(ptr, userdata->data, to_copy);
	userdata->len -= to_copy;
	userdata->data += to_copy;
	return to_copy;
}


static void error_printf(char* error, const char*fmt, ...)
{
	if (error == NULL) {
		return;
	}
	va_list ap;

	va_start(ap, fmt);
	vsprintf(error, fmt, ap);
	va_end(ap);
}









void CURL_start(void){
	
	curl_global_init(CURL_GLOBAL_ALL);
}

void CURL_stop(void){
	
	curl_global_cleanup();
}
string OpenUrlGet_old(std::string url, CEngLog* pLogger, int connectTimeout, int readTimeout, std::list <std::string> *headers)
{
	CURL *curl_handle = NULL;
	
	CEngBuffer buffer;

	int result=0;
	unsigned int start = get_current_time_millis();

	curl_handle = curl_easy_init();
	if (curl_handle == NULL) {
		if (pLogger) {
			pLogger->Log(ENG_LOG_ERR, "Errore di memoria nell'allocazione del client http");
		}
		curl_global_cleanup();
		return string();
	}

	struct curl_slist *curl_headers = NULL;
	if(headers!=NULL){
	    list <string> :: iterator it;
		for(it = headers->begin(); it != headers->end(); ++it){
			std::string str = *it;
			curl_headers = curl_slist_append(curl_headers, str.c_str());
		}
		curl_easy_setopt(curl_handle, CURLOPT_HTTPHEADER, curl_headers); 
	}	
	
//	curl_easy_setopt(curl_handle, CURLOPT_FORBID_REUSE , 1);
	
	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT_MS, connectTimeout);
	curl_easy_setopt(curl_handle, CURLOPT_TIMEOUT_MS, readTimeout);
	
	curl_easy_setopt(curl_handle, CURLOPT_AUTOREFERER , 1);
	
	curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYPEER, 0);	
    curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYHOST, 0);

	curl_easy_setopt(curl_handle, CURLOPT_FOLLOWLOCATION  , 1);

	curl_easy_setopt(curl_handle, CURLOPT_MAXCONNECTS , 1);


	curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, write_data);
	curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA , &buffer);

	curl_easy_setopt(curl_handle, CURLOPT_URL, url.c_str());
	result = curl_easy_perform(curl_handle);

	unsigned int end = get_current_time_millis();

	if (result != CURLE_OK) {
		if (pLogger){
			pLogger->Log(ENG_LOG_WARNING, "\tApertura in GET di %s in %d millis: %d - %s", url.c_str(), (end-start),
				result, curl_easy_strerror((CURLcode)result) );
		}
	} else {
		if (pLogger){
			pLogger->Log(ENG_LOG_DEBUG, "\tApertura in GET di %s in %d millis: %d - %s", url.c_str(), (end-start),
				result, curl_easy_strerror((CURLcode)result) );
		}
	}

//	if(result != 28)//timeout
	if(curl_headers)
		curl_slist_free_all(curl_headers);
	curl_easy_cleanup(curl_handle);
	
	if (result != CURLE_OK) {
		return string();
	}

	return string((char*)buffer.GetData());
}



string OpenUrlGet(std::string url, CEngLog* pLogger, int connectTimeout, int readTimeout, long *http_response_code, std::list <std::string> *headers)
{
	CURL *curl_handle = NULL;
	if(url.empty()){
		if(http_response_code) *http_response_code = 500; //500 Internal Server Error
		return string();
	}
	
	std::string buffer;

	unsigned int start = get_current_time_millis();

	curl_handle = curl_easy_init();
	if (curl_handle == NULL) {
		if (pLogger) {
			pLogger->Log(ENG_LOG_ERR, "Errore di memoria nell'allocazione del client curl");
		}
		if(http_response_code) *http_response_code = 500; //500 Internal Server Error
		curl_global_cleanup();
		return string();
	}

	struct curl_slist *curl_headers = NULL;
	if(headers!=NULL){
	    list <string> :: iterator it;
		for(it = headers->begin(); it != headers->end(); ++it){
			std::string str = *it;
			curl_headers = curl_slist_append(curl_headers, str.c_str());
		}
		curl_easy_setopt(curl_handle, CURLOPT_HTTPHEADER, curl_headers); 
	}	
	
	curl_easy_setopt(curl_handle, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, &buffer);
    curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, &onDataReceived);
	
	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT_MS, connectTimeout);
	curl_easy_setopt(curl_handle, CURLOPT_TIMEOUT_MS, readTimeout);
		
	curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYPEER, 0);	
    curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYHOST, 0);

	curl_easy_setopt(curl_handle, CURLOPT_AUTOREFERER , 1);
	curl_easy_setopt(curl_handle, CURLOPT_FOLLOWLOCATION  , 1);
	curl_easy_setopt(curl_handle, CURLOPT_MAXCONNECTS , 1);

	curl_easy_setopt(curl_handle, CURLOPT_USERAGENT, "Anywall Display Node/" QUAD_VERSION);


	CURLcode res = curl_easy_perform(curl_handle);

	unsigned int end = get_current_time_millis();

	// Check for errors  
	if(res != CURLE_OK){
		long response_code;
		if( curl_easy_getinfo(curl_handle, CURLINFO_RESPONSE_CODE, &response_code) == CURLE_OK){
			if(http_response_code) *http_response_code = response_code;
			if((res == CURLE_RECV_ERROR)&&(response_code == 200)){
				if (pLogger)
					pLogger->Log(ENG_LOG_WARNING, "\tGET %s in %d millis con qualche errore: [http %d] [received %d bytes] %d - %s ", url.c_str(), (end-start), response_code, buffer.length(), res, curl_easy_strerror(res) );
			}else{
				if (pLogger)
					pLogger->Log(ENG_LOG_WARNING, "\tFallita apertura in GET di %s in %d millis: (http %d) %d - %s", url.c_str(), (end-start), response_code, res, curl_easy_strerror(res) );
			}
		}else{
			if(http_response_code) *http_response_code = 500; //500 Internal Server Error
			if (pLogger)
				pLogger->Log(ENG_LOG_WARNING, "\tFallita apertura in GET di %s in %d millis: %d - %s", url.c_str(), (end-start), res, curl_easy_strerror(res) );
		}
	}else {
		long response_code;
		curl_easy_getinfo(curl_handle, CURLINFO_RESPONSE_CODE, &response_code);
		if(http_response_code) *http_response_code = response_code; 
		if (pLogger)
			pLogger->Log(ENG_LOG_DEBUG, "\tGET %s in %d millis: [http %d] [received %d bytes] %d - %s ", url.c_str(), (end-start), response_code, buffer.length(), res, curl_easy_strerror(res) );
	}

	if(curl_headers) curl_slist_free_all(curl_headers);
	curl_easy_cleanup(curl_handle);
	if(res != CURLE_OK){
//		return string();
		return buffer;
	}

	return buffer;
}

string OpenUrlPost_old(std::string url, std::string postdata, CEngLog* pLogger, int connectTimeout, int readTimeout, long *http_response_code, std::list <std::string> *headers)
{
	CURL *curl_handle = NULL;
	if(url.empty()){
		if(http_response_code) *http_response_code = 500; //500 Internal Server Error
		return string();
	}

	CEngBuffer buffer;

	unsigned int start = get_current_time_millis();


	curl_handle = curl_easy_init();
	if (curl_handle == NULL) {
		if (pLogger) {
			pLogger->Log(ENG_LOG_ERR, "Errore di memoria nell'allocazione del client http");
		}
		if(http_response_code) *http_response_code = 500; //500 Internal Server Error
		curl_global_cleanup();
		return string();
	}



	curl_version_info_data * vinfo = curl_version_info( CURLVERSION_NOW );
	if( vinfo->features & CURL_VERSION_SSL )
		pLogger->Log(ENG_LOG_DEBUG, "Started libcurl with SSL support enabled"); // SSL support enabled
	else
		pLogger->Log(ENG_LOG_DEBUG, "Started libcurl with SSL support disabled"); // no SSL support enabled
	  /* ask libcurl to use TLS version 1.0 or later */
  curl_easy_setopt(curl_handle, CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1);

	struct curl_slist *curl_headers = NULL;
	if(headers!=NULL){
	    list <string> :: iterator it;
		for(it = headers->begin(); it != headers->end(); ++it){
			std::string str = *it;
			curl_headers = curl_slist_append(curl_headers, str.c_str());
		}
		curl_easy_setopt(curl_handle, CURLOPT_HTTPHEADER, curl_headers); 
	}

	// First set the URL that is about to receive our POST. This URL can
	// just as well be a https:// URL if that is what should receive the
	// data.  
	curl_easy_setopt(curl_handle, CURLOPT_URL, url.c_str());
	// Now specify the POST data  
	char* data = NULL;
	if(!postdata.empty()){
		curl_easy_setopt(curl_handle, CURLOPT_POSTFIELDS, postdata.c_str());
//		data = curl_easy_escape(curl_handle, postdata.c_str(), 0);
//		curl_easy_setopt(curl_handle, CURLOPT_POSTFIELDS, data);
	}
    curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, write_data);
    curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, &buffer);
	
//	curl_easy_setopt(curl_handle, CURLOPT_FORBID_REUSE , 1);

	
	
	// Time-out connect operations after this amount of seconds
//	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT, connectTimeout);
	// Time-out the read operation after this amount of seconds
//	curl_easy_setopt(curl_handle, CURLOPT_TIMEOUT, readTimeout);
	// Time-out connect operations after this amount of milliseconds
	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT_MS, connectTimeout);
	// Time-out the read operation after this amount of milliseconds
	curl_easy_setopt(curl_handle, CURLOPT_TIMEOUT_MS, readTimeout);

	
	curl_easy_setopt(curl_handle, CURLOPT_MAXCONNECTS, 1);

	curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYPEER, 0);
    curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYHOST, 0);

/*
    // set our custom set of headers 
    struct curl_slist *chunk = NULL;
    chunk = curl_slist_append(chunk, "Connection: close");
    curl_easy_setopt(curl_handle, CURLOPT_HTTPHEADER, chunk);
	curl_easy_setopt(curl_handle, CURLOPT_FOLLOWLOCATION, 1 );
*/

  
	// Perform the request, res will get the return code  
	CURLcode res = curl_easy_perform(curl_handle);

	unsigned int end = get_current_time_millis();

	// Check for errors  
	if(res != CURLE_OK){
		if (pLogger)
			pLogger->Log(ENG_LOG_WARNING, "\tFallita apertura in POST di %s in %d millis: %d - %s", url.c_str(), (end-start), res, curl_easy_strerror(res) );
		if(http_response_code) *http_response_code = 500; //500 Internal Server Error
	}else {
		long response_code;
		curl_easy_getinfo(curl_handle, CURLINFO_RESPONSE_CODE, &response_code);
		if(http_response_code) *http_response_code = response_code; 
		if (pLogger)
			pLogger->Log(ENG_LOG_DEBUG, "\tApertura in POST di %s in %d millis: (http %d) %d - %s ", url.c_str(), (end-start), response_code, res, curl_easy_strerror(res) );
	}
	
	if(curl_headers) curl_slist_free_all(curl_headers);
	if(data) curl_free(data);
	curl_easy_cleanup(curl_handle);
	if(res != CURLE_OK){
		return string();
	}

	return string((char*)buffer.GetData());
}




string OpenUrlPost(std::string url, std::string postdata, CEngLog* pLogger, int connectTimeout, int readTimeout, long *http_response_code, std::list <std::string> *headers)
{
	CURL *curl_handle = NULL;
	if(url.empty()){
		if(http_response_code) *http_response_code = 500; //500 Internal Server Error
		return string();
	}

    std::string buffer;

	unsigned int start = get_current_time_millis();
#ifdef TEST
	FILE* logfile;
	logfile = fopen("OpenHttpsUrlPost.txt", "wb");
#endif

	curl_handle = curl_easy_init();
	if (curl_handle == NULL) {
		if (pLogger) {
			pLogger->Log(ENG_LOG_ERR, "Errore di memoria nell'allocazione del client http");
		}
		if(http_response_code) *http_response_code = 500; //500 Internal Server Error
		curl_global_cleanup();
		return string();
	}


/*
	curl_version_info_data * vinfo = curl_version_info( CURLVERSION_NOW );
	if( vinfo->features & CURL_VERSION_SSL )
		pLogger->Log(ENG_LOG_DEBUG, "Started libcurl with SSL support enabled"); // SSL support enabled
	else
		pLogger->Log(ENG_LOG_DEBUG, "Started libcurl with SSL support disabled"); // no SSL support enabled
*/

  

	struct curl_slist *curl_headers = NULL;
	if(headers!=NULL){
	    list <string> :: iterator it;
		for(it = headers->begin(); it != headers->end(); ++it){
			std::string str = *it;
			curl_headers = curl_slist_append(curl_headers, str.c_str());
			pLogger->Log(ENG_LOG_VERBOSE, "adding header in POST: %s ", str.c_str() );
		}
		curl_easy_setopt(curl_handle, CURLOPT_HTTPHEADER, curl_headers); 
	}

	// First set the URL that is about to receive our POST. This URL can
	// just as well be a https:// URL if that is what should receive the
	// data.  
	curl_easy_setopt(curl_handle, CURLOPT_URL, url.c_str());
	// Now specify the POST data  
	char* data = NULL;
	if(!postdata.empty()){
		curl_easy_setopt(curl_handle, CURLOPT_POSTFIELDS, postdata.c_str());
//		data = curl_easy_escape(curl_handle, postdata.c_str(), 0);
//		curl_easy_setopt(curl_handle, CURLOPT_POSTFIELDS, data);
	}
	    
    curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, &buffer);
    curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, &onDataReceived);
	
//	curl_easy_setopt(curl_handle, CURLOPT_FORBID_REUSE , 1);

	
	
	// Time-out connect operations after this amount of seconds
//	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT, connectTimeout);
	// Time-out the read operation after this amount of seconds
//	curl_easy_setopt(curl_handle, CURLOPT_TIMEOUT, readTimeout);
	// Time-out connect operations after this amount of milliseconds
	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT_MS, connectTimeout);
	// Time-out the read operation after this amount of milliseconds
	curl_easy_setopt(curl_handle, CURLOPT_TIMEOUT_MS, readTimeout);

	
	curl_easy_setopt(curl_handle, CURLOPT_MAXCONNECTS, 1);
/*
    curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYSTATUS, false);
    curl_easy_setopt(curl_handle, CURLOPT_SSL_ENABLE_ALPN, false);
    curl_easy_setopt(curl_handle, CURLOPT_SSL_ENABLE_NPN, false);
    curl_easy_setopt(curl_handle, CURLOPT_SSL_FALSESTART, false);
*/
	curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYPEER, 0);
    curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYHOST, 0);

#ifdef TEST
	curl_easy_setopt(curl_handle, CURLOPT_VERBOSE, 1L);
	curl_easy_setopt(curl_handle, CURLOPT_STDERR, logfile);
#endif
	curl_easy_setopt(curl_handle, CURLOPT_USERAGENT, "Anywall Display Node/" QUAD_VERSION);

	
	

	/* ask libcurl to use TLS version 1.0 or later */
//	curl_easy_setopt(curl_handle, CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1);

//	curl_easy_setopt(curl_handle, CURLOPT_FOLLOWLOCATION, 1);




//	curl_easy_setopt(curl_handle, CURLOPT_REFERER, url.c_str());



/*
    // set our custom set of headers 
    struct curl_slist *chunk = NULL;
    chunk = curl_slist_append(chunk, "Connection: close");
    curl_easy_setopt(curl_handle, CURLOPT_HTTPHEADER, chunk);
	curl_easy_setopt(curl_handle, CURLOPT_FOLLOWLOCATION, 1 );
*/

  
	// Perform the request, res will get the return code  
	CURLcode res = curl_easy_perform(curl_handle);

	unsigned int end = get_current_time_millis();

	// Check for errors  
	if(res != CURLE_OK){
		long response_code;
		if( curl_easy_getinfo(curl_handle, CURLINFO_RESPONSE_CODE, &response_code) == CURLE_OK){
			if(http_response_code) *http_response_code = response_code;
			if((res == CURLE_RECV_ERROR)&&(response_code == 200)){
				if (pLogger)
					pLogger->Log(ENG_LOG_WARNING, "\tPOST [sent %d bytes] %s in %d millis con qualche errore: [http %d] [received %d bytes] %d - %s ", postdata.length(), url.c_str(), (end-start), response_code, buffer.length(), res, curl_easy_strerror(res) );
			}else{
				if (pLogger)
					pLogger->Log(ENG_LOG_WARNING, "\tFallita apertura in POST di %s in %d millis: (http %d) %d - %s", url.c_str(), (end-start), response_code, res, curl_easy_strerror(res) );
			}
		}else{
			if(http_response_code) *http_response_code = 500; //500 Internal Server Error
			if (pLogger)
				pLogger->Log(ENG_LOG_WARNING, "\tFallita apertura in POST di %s in %d millis: %d - %s", url.c_str(), (end-start), res, curl_easy_strerror(res) );
		}
	}else {
		long response_code;
		curl_easy_getinfo(curl_handle, CURLINFO_RESPONSE_CODE, &response_code);
		if(http_response_code) *http_response_code = response_code; 
		if (pLogger)
			pLogger->Log(ENG_LOG_DEBUG, "\tPOST [sent %d bytes] %s in %d millis: [http %d] [received %d bytes] %d - %s ", postdata.length(), url.c_str(), (end-start), response_code, buffer.length(), res, curl_easy_strerror(res) );
	}
	
	if(curl_headers) curl_slist_free_all(curl_headers);
	if(data) curl_free(data);
	curl_easy_cleanup(curl_handle);
#ifdef TEST
	fclose(logfile);
#endif
//	if((buffer.length()>0)&&(pLogger))
//		pLogger->Log(ENG_LOG_DEBUG_PARANOIC, buffer.c_str());  ERROR 0xc0000409 exception location
	if(res != CURLE_OK){
//		return string();
		return buffer;
	}

	return buffer;
}


string OpenUrlPut(std::string url, std::string putdata, CEngLog* pLogger, int connectTimeout, int readTimeout, long *http_response_code, std::list <std::string> *headers)
{
	CURL *curl_handle = NULL;
	if(url.empty()){
		if(http_response_code) *http_response_code = 500; //500 Internal Server Error
		return string();
	}

	CEngBuffer rec_buffer;
	struct put_data send_buffer;
	send_buffer.data = (char*)malloc(putdata.size());
	memcpy(send_buffer.data, putdata.c_str(), putdata.size());
	send_buffer.len = putdata.size();

	unsigned int start = get_current_time_millis();


	curl_handle = curl_easy_init();
	if (curl_handle == NULL) {
		if (pLogger) {
			pLogger->Log(ENG_LOG_ERR, "Errore di memoria nell'allocazione del client http");
		}
		if(http_response_code) *http_response_code = 500; //500 Internal Server Error
		curl_global_cleanup();
		return string();
	}
	struct curl_slist *curl_headers = NULL;
	if(headers!=NULL){
	    list <string> :: iterator it;
		for(it = headers->begin(); it != headers->end(); ++it){
			std::string str = *it;
			curl_headers = curl_slist_append(curl_headers, str.c_str());
		}
		curl_easy_setopt(curl_handle, CURLOPT_HTTPHEADER, curl_headers); 
	}
	curl_easy_setopt(curl_handle, CURLOPT_URL, url.c_str());
	curl_easy_setopt(curl_handle, CURLOPT_PUT, 1L);
	curl_easy_setopt(curl_handle, CURLOPT_UPLOAD, 1L);

	//set the sending data function
	curl_easy_setopt(curl_handle, CURLOPT_READFUNCTION, read_data);
	curl_easy_setopt(curl_handle, CURLOPT_READDATA, &send_buffer);
	curl_easy_setopt(curl_handle, CURLOPT_INFILESIZE,(curl_off_t)send_buffer.len);
	//set the receiving data function
    curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, write_data);
    curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, &rec_buffer);

//	curl_easy_setopt(curl_handle, CURLOPT_FORBID_REUSE , 1);

	
	
	// Time-out connect operations after this amount of seconds
//	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT, connectTimeout);
	// Time-out the read operation after this amount of seconds
//	curl_easy_setopt(curl_handle, CURLOPT_TIMEOUT, readTimeout);
	// Time-out connect operations after this amount of milliseconds
	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT_MS, connectTimeout);
	// Time-out the read operation after this amount of milliseconds
	curl_easy_setopt(curl_handle, CURLOPT_TIMEOUT_MS, readTimeout);

	
	curl_easy_setopt(curl_handle, CURLOPT_MAXCONNECTS, 1);

	curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYPEER, 0);
    curl_easy_setopt(curl_handle, CURLOPT_SSL_VERIFYHOST, 0);

/*
    // set our custom set of headers 
    struct curl_slist *chunk = NULL;
    chunk = curl_slist_append(chunk, "Connection: close");
    curl_easy_setopt(curl_handle, CURLOPT_HTTPHEADER, chunk);
	curl_easy_setopt(curl_handle, CURLOPT_FOLLOWLOCATION, 1 );
*/

  
	// Perform the request, res will get the return code  
	CURLcode res = curl_easy_perform(curl_handle);

	unsigned int end = get_current_time_millis();

	// Check for errors  
	if(res != CURLE_OK){
		if (pLogger)
			pLogger->Log(ENG_LOG_WARNING, "\tFallita apertura in PUT di %s in %d millis: %d - %s", url.c_str(), (end-start), res, curl_easy_strerror(res) );
		if(http_response_code) *http_response_code = 500; //500 Internal Server Error
	}else {
		long response_code;
		curl_easy_getinfo(curl_handle, CURLINFO_RESPONSE_CODE, &response_code);
		if(http_response_code) *http_response_code = response_code; 
		if (pLogger)
			pLogger->Log(ENG_LOG_DEBUG, "\tApertura in PUT di %s in %d millis: (http %d) %d - %s ", url.c_str(), (end-start), response_code, res, curl_easy_strerror(res) );
	}
	
	if(curl_headers)
		curl_slist_free_all(curl_headers);
	curl_easy_cleanup(curl_handle);
	delete send_buffer.data;
	if(res != CURLE_OK){
		return string();
	}

	return string((char*)rec_buffer.GetData());
//	return string("PUT sent");
}

bool search_and_replace(std::string &str, const std::string &oldsubstr, const std::string &newsubstr) {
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




