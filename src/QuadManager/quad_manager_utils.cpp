



#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#include <fstream>
#include <sstream>
#include <iostream>
#include <stdlib.h>
#include <stdio.h>
#include <map>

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

#include "quad_manager_utils.h"
#include "quad_manager_defines.h"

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

	char sArchiveDir[1024];
//	sprintf(sArchiveDir, "%s%s%s", home, ARCHIVE_SUBDIR, STATUS_SUBDIR);
	strcpy(sArchiveDir, home);
	strcat(sArchiveDir, ARCHIVE_SUBDIR);
	if ( stat(sArchiveDir, &filestatus) != 0) {
		
		my_mkdir(sArchiveDir);
	}
	strcat(sArchiveDir, STATUS_SUBDIR);
	if ( stat(sArchiveDir, &filestatus) != 0) {
		my_mkdir(sArchiveDir);
	}

	char sRecordDir[1024];
	strcpy(sRecordDir, home);
	strcat(sRecordDir, RECORD_SUBDIR);
	if ( stat(sRecordDir, &filestatus) != 0) {
		my_mkdir(sRecordDir);
	}

	strcpy(sTempDir, home);
	strcat(sTempDir, TEMP_SUBDIR);
	if ( stat(sTempDir, &filestatus) != 0) {
		my_mkdir(sTempDir);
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


void copy_file(std::string src, std::string dst)
{
	std::ifstream  source(src.c_str(), std::ios::binary);
	std::ofstream  destination(dst.c_str(), std::ios::binary);

    destination << source.rdbuf();
}


/*
void copy_folder(char *src, char *dest)
{
	WIN32_FIND_DATA info ;
	HANDLE hwnd ;
	char temp[1000] = "" ;
	char temp_1[1000] = "" ;
	
	char temp_src[1000] ;
	char temp_dest[1000] ;

	int in, out, i, x ;
	void *buffer ;

	strcpy(temp_1, src) ;
	strcat(temp_1, "\\*.*") ;
	
	//SECURITY_ATTRIBUTES s ;
	
	CreateDirectory(dest,NULL) ;

	hwnd = FindFirstFile(temp_1, &info) ;
	do{
		if (!strcmp(info.cFileName , ".")) continue ;
		if (!strcmp(info.cFileName , "..")) continue ;

		strcpy(temp_src, src) ;
		strcat(temp_src, "\\") ;
		strcat(temp_src, info.cFileName) ;
		
		if (info.dwFileAttributes == FILE_ATTRIBUTE_DIRECTORY){
			
			strcpy(temp_dest, dest) ;
			strcat(temp_dest, "\\") ;
			strcat(temp_dest, info.cFileName) ;
			//CreateDirectory(temp_dest, NULL) ;
			copy_folder(temp_src, temp_dest) ;
			
		}else{
			strcpy(temp, dest) ;
			strcat(temp, "\\") ;
			strcat(temp, info.cFileName) ;
			printf("%s\n", temp) ;
			//copy_file(temp_src, temp)

			buffer = malloc(5*1024) ;
			in = (int)open(temp_src, O_RDONLY|O_BINARY) ;
			out = (int)(temp, O_CREAT|O_WRONLY|O_BINARY|O_TRUNC) ;
			printf("%s %s\n", temp_src, temp) ;
			while (i = read(in, buffer, chunk)){
				//printf("%s\n", buffer) ;
				x = write(out, buffer, i) ;
				//printf("%d %d\n", x, i) ;
			}
			close(in) ;
			close(out) ;
			free(buffer) ;
			
		}
			

		
	}while (FindNextFile(hwnd, &info)) ;
	FindClose(hwnd) ;
}
*/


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
