#include "stdafx.h"

#include <iostream>
#include <stdlib.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <signal.h>

#include <sstream>
#include <iostream>








#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define stat _stat
#define mkdir _mkdir
#else
#include <unistd.h>
#endif


#define CURL_STATICLIB


extern "C" {
#include "curl/curl.h"
#include "curl/types.h"
#include "curl/easy.h"
}

#include "eng_buffer.h"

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



std::string utf8_encode2(std::string str)
{
	std::ostringstream os;
	unsigned int i;

	try
	{
	for (i = 0; i < str.length(); i++) {
		char ch = str.at(i);
		LOG_INFO( "encode [%d][%c]", i, ch);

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
			LOG_PARANOIC( "encode [%c][%d][%X][%d][%s]", ch, ch, ch, tmp);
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



static size_t write_data(void *ptr, size_t size, size_t nmemb, void *stream)
{
	CEngBuffer *buf = (CEngBuffer*) stream;
	buf->AddData( (unsigned char*) ptr, size*nmemb);
	return size*nmemb;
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


string OpenUrlGet(std::string url, int timeout)
{
	CURL *curl_handle = NULL;
	
	CEngBuffer buffer;

	int result=0;

	curl_handle = curl_easy_init();
	if (curl_handle == NULL) {
		LOG_ERROR( "Errore di memoria nell'allocazione del client http");
		curl_global_cleanup();
		return string();
	}

	
	
	curl_easy_setopt(curl_handle, CURLOPT_FORBID_REUSE , 1);

	
	
	
	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT, timeout);

	
	
	
	
	curl_easy_setopt(curl_handle, CURLOPT_AUTOREFERER , 1);
	
	
	
	
	
	
	
	
	curl_easy_setopt(curl_handle, CURLOPT_FOLLOWLOCATION  , 1);





	
	curl_easy_setopt(curl_handle, CURLOPT_MAXCONNECTS , 1);


	
	curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, write_data);
	curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA , &buffer);

	curl_easy_setopt(curl_handle, CURLOPT_URL, url.c_str());
	result = curl_easy_perform(curl_handle);

	if (result != 0) {
		LOG_WARNING( "\tApertura di %s: %d - %s", url.c_str(),
				result, curl_easy_strerror((CURLcode)result) );
	} else {
		LOG_DEBUG( "\tApertura di %s: %d - %s", url.c_str(),
				result, curl_easy_strerror((CURLcode)result) );
	}

	
	curl_easy_cleanup(curl_handle);
	
	if (result != 0) {
		return string();
	}

	return string((char*)buffer.GetData());
}

/* NOTE: if you want this example to work on Windows with libcurl as a
   DLL, you MUST also provide a read callback with CURLOPT_READFUNCTION.
   Failing to do so will give you a crash since a DLL may not use the
   variable's memory when passed in to it from an app like this. */ 
static size_t my_curl_read_callback(void *ptr, size_t size, size_t nmemb, void *stream)
{
  /* in real-world cases, this would probably get this data differently
     as this fread() stuff is exactly what the library already would do
     by default internally */ 
  size_t retcode = fread(ptr, size, nmemb, (FILE *) stream);
 
//  fprintf(stderr, "*** We read %d bytes from file\n", retcode);
  return retcode;
}

string GetCurlStatistic(CURL *curl_handle)
{
	char msg[200];
	memset(msg, 0x00, sizeof(msg));
	if(curl_handle)
	{
		double speed_upload, total_time;
		curl_easy_getinfo(curl_handle, CURLINFO_SPEED_UPLOAD, &speed_upload);
		curl_easy_getinfo(curl_handle, CURLINFO_TOTAL_TIME, &total_time);
		if(speed_upload > 1024*1024)
		{
			speed_upload /= (1024*1024);
			sprintf(msg, "[%.3f sec] [%.2f Mbytes/sec]", total_time, speed_upload);
		}
		else if(speed_upload > 1024)
		{
			speed_upload /= (1024);
			sprintf(msg, "[%.3f sec] [%.1f Kbytes/sec]", total_time, speed_upload);
		}else
			sprintf(msg, "[%.3f sec] [%.0f bytes/sec]", total_time, speed_upload);


	}
	return std::string(msg);
}
bool OpenUrlPost(std::string url, 
				   std::string postdata, 
				   int timeout){

	CURL *curl_handle = NULL;
	CEngBuffer buffer;

	int result=0;

	

	curl_handle = curl_easy_init();
	if (curl_handle == NULL) {
		LOG_ERROR( "Errore di memoria nell'allocazione del client http");
		curl_global_cleanup();
		return false;
	}
	
	curl_easy_setopt(curl_handle, CURLOPT_URL, url.c_str());
	
	curl_easy_setopt(curl_handle, CURLOPT_FORBID_REUSE , 1);
	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT, timeout);
	curl_easy_setopt(curl_handle, CURLOPT_MAXCONNECTS , 1);
	curl_easy_setopt(curl_handle, CURLOPT_POSTFIELDS, postdata.c_str());


/*
	struct curl_httppost *post=NULL;
	struct curl_httppost *last=NULL;
	curl_formadd(&post, &last,
			   CURLFORM_COPYNAME, "unitinfo",
			   CURLFORM_COPYCONTENTS, postdata.c_str() , CURLFORM_END);

	curl_easy_setopt(curl_handle, CURLOPT_HTTPPOST, post);
*/
  

	result = curl_easy_perform(curl_handle); 


//	curl_formfree(post);




	if (result != 0) {
		LOG_WARNING( "\tApertura in POST di %s: %d - %s", url.c_str(),
				result, curl_easy_strerror((CURLcode)result) );
	} else {
		LOG_DEBUG( "\tApertura in POST di %s: %d - %s", url.c_str(),
				result, curl_easy_strerror((CURLcode)result) );
	}

	
	curl_easy_cleanup(curl_handle);
	if (result != 0) {
		return false;
	}

	return true;

}

string OpenUrlPost(std::string url, 
				   std::string file_xml, 
				   std::string file_jpg_fronte, 
				   std::string file_jpg_retro, 
				   int timeout)
{



	CURL *curl_handle = NULL;

	
	CEngBuffer buffer;

	int result=0;

	

	curl_handle = curl_easy_init();
	if (curl_handle == NULL) {
		LOG_ERROR( "Errore di memoria nell'allocazione del client http");
		curl_global_cleanup();
		return string();
	}
	
	
	curl_easy_setopt(curl_handle, CURLOPT_FORBID_REUSE , 1);

	
	
	
	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT, timeout);

	
	curl_easy_setopt(curl_handle, CURLOPT_MAXCONNECTS , 1);


	
	curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, write_data);
	curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA , &buffer);



  struct curl_httppost *post=NULL;
  struct curl_httppost *last=NULL;
  curl_formadd(&post, &last,
               CURLFORM_COPYNAME, "xmlTransito",
               CURLFORM_FILECONTENT, file_xml.c_str() , CURLFORM_END);
  curl_formadd(&post, &last,
               CURLFORM_COPYNAME, "imgFront",
			   CURLFORM_FILECONTENT, file_jpg_fronte.c_str(), CURLFORM_END);
  curl_formadd(&post, &last,
               CURLFORM_COPYNAME, "imgRear",
			   CURLFORM_FILECONTENT, file_jpg_retro.c_str() , CURLFORM_END);
  
  curl_easy_setopt(curl_handle, CURLOPT_HTTPPOST, post);

  
	curl_easy_setopt(curl_handle, CURLOPT_URL, url.c_str());

  result = curl_easy_perform(curl_handle); 
  
  
  curl_formfree(post);




	if (result != 0) {
		LOG_WARNING( "\tApertura in POST di %s: %d - %s", url.c_str(),
				result, curl_easy_strerror((CURLcode)result) );
	} else {
		LOG_DEBUG( "\tApertura in POST di %s: %d - %s", url.c_str(),
				result, curl_easy_strerror((CURLcode)result) );
	}

	
	curl_easy_cleanup(curl_handle);
	if (result != 0) {
		return string();
	}

	return string((char*)buffer.GetData());
}



bool FtpUpload(std::string localFilePath,
			   std::string ftpHost,
			   std::string ftpDir,
			   std::string ftpRemoteFileName,
			   std::string ftpUser,
			   std::string ftpPassword)
{
	CURL *curl_handle = NULL;
	CURLcode res;
	FILE *hd_src;
	struct stat file_info;
	curl_off_t fsize;
	bool ret=true;

	struct curl_slist *headerlist=NULL;
	std::string UPLOAD_FILE_AS_command = std::string("RNFR ")+ftpRemoteFileName+std::string(".temp");
	std::string RENAME_FILE_TO_command = std::string("RNTO ")+ftpRemoteFileName;
	std::string REMOTE_URL_command = ftpHost + ftpDir + ftpRemoteFileName + std::string(".temp");
	std::string REMOTE_CREDENTIAL_command = ftpUser + std::string(":") + ftpPassword;

	/* get the file size of the local file */ 
	if(stat(localFilePath.c_str(), &file_info)) {
		LOG_ERROR( "Couldnt open '%s': %s\n", localFilePath.c_str(), strerror(errno));
		return false;
	}
	fsize = (curl_off_t)file_info.st_size;
 
 
	/* get a FILE * of the same file */ 
	hd_src = fopen(localFilePath.c_str(), "rb");

	/* get a curl handle */ 
	curl_handle = curl_easy_init();
	if(curl_handle) 
	{
		try
		{
			/* build a list of commands to pass to libcurl */ 
			headerlist = curl_slist_append(headerlist, UPLOAD_FILE_AS_command.c_str());
			headerlist = curl_slist_append(headerlist, RENAME_FILE_TO_command.c_str());

			/* we want to use our own read function */ 
			curl_easy_setopt(curl_handle, CURLOPT_READFUNCTION, my_curl_read_callback);

			/* enable uploading */ 
			curl_easy_setopt(curl_handle, CURLOPT_UPLOAD, 1L);

			/* specify target */ 
			curl_easy_setopt(curl_handle,CURLOPT_URL, REMOTE_URL_command.c_str());

			/* specify credentials */ 
			curl_easy_setopt(curl_handle,CURLOPT_USERPWD, REMOTE_CREDENTIAL_command.c_str());


			/* specify credentials */ 
//			curl_easy_setopt(curl_handle,CURLOPT_FTP_SSL, CURLFTPSSL_TRY);
//			curl_easy_setopt(curl_handle,CURLOPT_FTP_SSL, CURLFTPSSL_NONE);
			/* authentication type when using password is, weirdly, keyboard */
//			curl_easy_setopt(curl_handle, CURLOPT_SSH_AUTH_TYPES, CURLSSH_AUTH_PASSWORD); 

			/* pass in that last of FTP commands to run after the transfer */ 
			curl_easy_setopt(curl_handle, CURLOPT_POSTQUOTE, headerlist);

			/* now specify which file to upload */ 
			curl_easy_setopt(curl_handle, CURLOPT_READDATA, hd_src);

			/* Set the size of the file to upload (optional).  If you give a *_LARGE
			option you MUST make sure that the type of the passed-in argument is a
			curl_off_t. If you use CURLOPT_INFILESIZE (without _LARGE) you must
			make sure that to pass in a type 'long' argument. */ 
			curl_easy_setopt(curl_handle, CURLOPT_INFILESIZE_LARGE, (curl_off_t)fsize);

			/* Now run off and do what you've been told! */ 
			res = curl_easy_perform(curl_handle);
			if(res == CURLE_OK)
			{
				/* now extract transfer info */
				std::string stat = GetCurlStatistic(curl_handle);

				LOG_DEBUG( "Trasferimento FTP [%s]-->[%s%s%s] completato %s.", localFilePath.c_str(), ftpHost.c_str(), ftpDir.c_str(), ftpRemoteFileName.c_str(), stat.c_str());
			}
			else if(res == CURLE_ABORTED_BY_CALLBACK)
			{
				//non si fa niente, si esce e basta
				LOG_ERROR( "Trasferimento FTP [%s]-->[%s%s%s] interrotto", localFilePath.c_str(), ftpHost.c_str(), ftpDir.c_str(), ftpRemoteFileName.c_str());
				ret=false;
			}
			else
			{
				LOG_ERROR( "Trasferimento FTP [%s]-->[%s%s%s] fallito: [%d][%s].", localFilePath.c_str(), ftpHost.c_str(), ftpDir.c_str(), ftpRemoteFileName.c_str(), res, curl_easy_strerror(res));
				ret=false;
			}
		}catch(...)
		{
			LOG_ERROR( "Eccezione durante il trasferimento FTP [%s]-->[%s%s%s].", localFilePath.c_str(), ftpHost.c_str(), ftpDir.c_str(), ftpRemoteFileName.c_str());
			ret=false;
		}

		/* clean up the FTP commands list */ 
		curl_slist_free_all (headerlist);

		/* always cleanup */ 
		curl_easy_cleanup(curl_handle);
	}else{
		LOG_ERROR( "Errore di memoria nell'allocazione del client ftp");
		curl_global_cleanup();
		return false;
	}
	fclose(hd_src); /* close the local file */ 
	return ret;

}

// esegue una fprintf
void my_fprintf(FILE* fp, const char* fmt, ...)
{
	va_list ap;
	
	va_start(ap, fmt);
#ifdef _WIN32
	if ( (fp == stdout) || (fp == stderr) ){
		vprintf(fmt, ap);
	} else {
		vfprintf(fp, fmt, ap);
	}
#else
	vfprintf(fp, fmt, ap);
#endif
	va_end(ap);
}

/*
void HttpUpload()
{
	CURLcode res;
	FILE *hd_src;
	struct stat file_info;
	curl_off_t fsize;

	CString UPLOAD_FILE_AS_command = m_sLocalFilePath;
	CString REMOTE_URL_command = "http://ftps.ravfav.mediaset.it";
	CString REMOTE_CREDENTIAL_command;
	REMOTE_CREDENTIAL_command.Format("%s:%s", m_sFtpUser, m_sFtpPassword);

	// get the file size of the local file 
	if(stat(m_sLocalFilePath, &file_info)) {
		CString msg;
		msg.Format("Couldnt open '%s': %s\n", m_sLocalFilePath, strerror(errno));
		IB_LOG_ERROR( "CFtpProgressDialog", "HttpUpload", msg, "" );
		AfxMessageBox(msg, MB_ICONWARNING);
		return;
	}
	fsize = (curl_off_t)file_info.st_size;
 
 
	// get a FILE * of the same file  
	hd_src = fopen(m_sLocalFilePath, "rb");

	// In windows, this will init the winsock stuff  
	curl_global_init(CURL_GLOBAL_ALL);

	// get a curl handle  
	curl = curl_easy_init();
	if(curl) 
	{
		CString msg;
		try
		{
			// we want to use our own read function  
			curl_easy_setopt(curl, CURLOPT_READFUNCTION, read_callback);

			// enable uploading  
			curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);

			// HTTP PUT please  
			curl_easy_setopt(curl, CURLOPT_PUT, 1L);

			// specify target  
			curl_easy_setopt(curl,CURLOPT_URL, REMOTE_URL_command);

			// specify credentials  
			curl_easy_setopt(curl,CURLOPT_USERPWD, REMOTE_CREDENTIAL_command);


			// specify credentials  
//			curl_easy_setopt(curl,CURLOPT_FTP_SSL, CURLFTPSSL_TRY);

			// pass in that last of FTP commands to run after the transfer  
//			curl_easy_setopt(curl, CURLOPT_POSTQUOTE, headerlist);

			// now specify which file to upload  
			curl_easy_setopt(curl, CURLOPT_READDATA, hd_src);

			// Set the size of the file to upload (optional).  If you give a *_LARGE
			//option you MUST make sure that the type of the passed-in argument is a
			//curl_off_t. If you use CURLOPT_INFILESIZE (without _LARGE) you must
			//make sure that to pass in a type 'long' argument.  
			curl_easy_setopt(curl, CURLOPT_INFILESIZE_LARGE, (curl_off_t)fsize);


			// Internal CURL progressmeter must be disabled if we provide our own callback
			curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
			// Install the callback function
			curl_easy_setopt(curl, CURLOPT_PROGRESSFUNCTION, progress_callback);
			// Pass a pointer to the callback function
			curl_easy_setopt(curl, CURLOPT_PROGRESSDATA, this);


			// Now run off and do what you've been told!  
			res = curl_easy_perform(curl);
			if(res == CURLE_OK)
			{ 
				m_progressCtrl.SetPos(100);

				// now extract transfer info 
				CString stat = GetStatistic();

				msg.Format("Trasferimento Http [%s]-->[%s%s%s] completato %s.", m_sLocalFilePath, m_sFtpHost, m_sFtpDir, m_sRemoteFileName, stat);
				IB_LOG_TRACE( "CFtpProgressDialog", "HttpUpload", msg, "" );
				msg.Format("Trasferimento Http completato con successo %s.", stat);
//				AfxMessageBox(msg, MB_ICONEXCLAMATION);
			}
			else if(res == CURLE_ABORTED_BY_CALLBACK)
			{ 
				//non si fa niente, si esce e basta
				msg.Format("Trasferimento Http [%s]-->[%s%s%s] interrotto", m_sLocalFilePath, m_sFtpHost, m_sFtpDir, m_sRemoteFileName);
				IB_LOG_ERROR( "CFtpProgressDialog", "HttpUpload", msg, "" );
				AfxMessageBox("Trasferimento Http interrotto.", MB_ICONWARNING);
			}
			else
			{
				msg.Format("Trasferimento Http [%s]-->[%s%s%s] fallito: [%d][%s].", m_sLocalFilePath, m_sFtpHost, m_sFtpDir, m_sRemoteFileName, res, curl_easy_strerror(res));
				IB_LOG_ERROR( "CFtpProgressDialog", "HttpUpload", msg, "" );
				AfxMessageBox("Trasferimento Http fallito.\nSe il problema persiste contattare un amministratore.", MB_ICONWARNING);
			} 

		}catch(...)
		{
			msg.Format("Eccezione durante il trasferimento Http [%s]-->[%s%s%s].", m_sLocalFilePath, m_sFtpHost, m_sFtpDir, m_sRemoteFileName);
			IB_LOG_ERROR( "CFtpProgressDialog", "HttpUpload", msg, "" );
			AfxMessageBox("Trasferimento Http fallito.\nSe il problema persiste contattare un amministratore.", MB_ICONWARNING);
		}

		// always cleanup  
		curl_easy_cleanup(curl);
	}
	fclose(hd_src); // close the local file  

	curl_global_cleanup();

	CDialog::OnOK();
}
*/






