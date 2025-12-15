
#if !defined(_MP4proxy_UTILS_H_)
#define _MP4proxy_UTILS_H_

#include <string>


#define TIMEOUT_CONNECTION 5



void CURL_start(void);
void CURL_stop(void);


std::string OpenUrlGet(std::string url, int timeout = TIMEOUT_CONNECTION);

std::string OpenUrlPost(std::string url, 
				   std::string file_xml, 
				   std::string file_jpg_fronte, 
				   std::string file_jpg_retro, 
				   int timeout);

bool OpenUrlPost(std::string url, 
				   std::string postdata, 
				   int timeout = TIMEOUT_CONNECTION);


bool FtpUpload(std::string localFilePath,
			   std::string ftpHost,
			   std::string ftpDir,
			   std::string ftpRemoteFileName,
			   std::string ftpUser,
			   std::string ftpPassword);

void my_fprintf(FILE* fp, const char* fmt, ...);

std::string escape(std::string aString);
std::string url_encode(std::string str);
std::string utf8_encode2(std::string str);
std::string utf8_encode(std::string str);
void url_decode(std::string &URL);



#endif 



