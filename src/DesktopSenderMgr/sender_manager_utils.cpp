#include "stdafx.h"




#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#include <sstream>
#include <iostream>
#include <stdlib.h>
#include <stdio.h>
#include <sys/stat.h>
#include <signal.h>
#include <time.h>
#include <sys/types.h>


#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define stat _stat
#define mkdir _mkdir
#else
#include <unistd.h>
#include <dirent.h>
#endif
#include <time.h>

#include "sender_manager_utils.h"
#include "sender_manager_defines.h"

using namespace std;






int my_mkdir(const char* dirname)
{
#ifdef _WIN32
	return _mkdir(dirname);
#else
	
	umask(0000);
	return mkdir(dirname, 0777);
#endif
}



void prepare_dirs(const char* sHomeDir)
{
	char home[1024];
	strcpy(home, sHomeDir);
	if ( (home[strlen(home) - 1] != '/') &&
		(home[strlen(home) - 1] != '\\') ) {
		strcat(home, "/");
	}
	struct stat filestatus;

	char sTempDir[1024];
	strcpy(sTempDir, home);
	strcat(sTempDir, STATUS_SUBDIR);
	if ( stat(sTempDir, &filestatus) != 0) {
		
		my_mkdir(sTempDir);
	}

	char sLogDir[1024];
	strcpy(sLogDir, home);
	strcat(sLogDir, LOG_SUBDIR);
	if ( stat(sLogDir, &filestatus) != 0) {
		
		my_mkdir(sLogDir);
	}
}


void message_printf(char* message, const char*fmt, ...)
{
	if (message == NULL) {
		return;
	}
	va_list ap;

	va_start(ap, fmt);
	vsprintf(message, fmt, ap);
	va_end(ap);
}






/*

std::string BuildXmlResult(std::string command, int result,	std::string error)
{
	std::ostringstream os;
	os << "<?xml version='1.0' encoding='UTF-8' standalone='no'?>\n\n";
	os << "<cmd_result>\n";
	os << "\t<command>" << command << "</command>\n";
	os << "\t<result>" << to_string(result) << "</result>\n";
	os << "\t<error>" << error << "</error>\n";
	os << "</cmd_result>\n";
	return os.str();
}



std::string BuildXmlError(std::string command, std::string uuid, std::string error)
{
	return BuildXmlResult(command, 0,  error);
}
*/
