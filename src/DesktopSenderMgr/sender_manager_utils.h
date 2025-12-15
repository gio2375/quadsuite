#ifndef __SENDER_MANAGER_UTILS_H__
#define __SENDER_MANAGER_UTILS_H__



#define SAFE_DELETE(p) { if( p != 0 ) { delete p; p = 0; } }
#define SAFE_DELETE_ARRAY(p) { if( p != 0 ) { delete [] p; p = 0; } }
#ifdef _WIN32
#define msleep(a) Sleep(a)
#else
#define msleep(a) usleep(a * 1000)
#endif


int my_mkdir(const char* dirname);

void prepare_dirs(const char* sHomeDir);

void message_printf(char* message, const char*fmt, ...);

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
};
/*

std::string BuildXmlSetStatus(int result, std::string uuid, std::string error);


std::string BuildXmlResult(std::string command, int result,	std::string error = "");




std::string BuildXmlError(std::string command, std::string uuid, std::string error);

*/
#endif 

