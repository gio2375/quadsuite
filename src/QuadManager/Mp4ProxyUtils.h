
#if !defined(_MP4proxy_UTILS_H_)
#define _MP4proxy_UTILS_H_

#include <string>
#include <list>


#define CONNECT_TIMEOUT 100
#define READ_TIMEOUT 1000

class CEngLog;








void CURL_start(void);
void CURL_stop(void);


std::string OpenUrlGet(std::string url, CEngLog* pLogger = NULL, int connectTimeout = CONNECT_TIMEOUT, int readTimeout = READ_TIMEOUT, long *http_response_code = NULL, std::list <std::string> *headers = NULL);

std::string OpenUrlPost(std::string url, std::string postdata, CEngLog* pLogger = NULL, int connectTimeout = CONNECT_TIMEOUT, int readTimeout = READ_TIMEOUT, long *http_response_code = NULL, std::list <std::string> *headers = NULL);

std::string OpenUrlPut(std::string url, std::string putdata, CEngLog* pLogger = NULL, int connectTimeout = CONNECT_TIMEOUT, int readTimeout = READ_TIMEOUT, long *http_response_code = NULL, std::list <std::string> *headers = NULL);


std::string www_form_urlencode(const std::string &s);
std::string escape(std::string aString);
std::string url_encode(std::string str);
std::string utf8_encode2(std::string str, CEngLog* pLogger);
std::string utf8_encode(std::string str);
void url_decode(std::string &URL);
bool search_and_replace(std::string &str, const std::string &oldsubstr, const std::string &newsubstr);


#endif 



