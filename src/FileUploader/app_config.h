#pragma once

using namespace std;


#define MAX_WEB_OPTIONS 40



class CAppConfig
{
public:


	static std::string add_dir_separator(const char* dir)
	{
		char str[1024];
		strcpy(str, dir);
		if ( (str[strlen(str) - 1] != '/') &&
			(str[strlen(str) - 1] != '\\') ) {
			
			strcat(str, "/");
		}
		return std::string(str);
	}

	CAppConfig(void){
		applicationDir = "";
		sSourceDir = "";
		sSourceFilter = "*.*";
		nUploadLoopSeconds=30;

		bFtp = true; 
		bHttp=false;	

		sDestUrl = "";
		sDestUser = "";
		sDestPwd = "";

		nLogLevel=6;
		bIsDebug = false;

	}
	~CAppConfig(void){}

	std::string applicationDir;
	std::string sSourceDir;
	std::string sSourceFilter;
	vector<string> sourcelist;
	int nUploadLoopSeconds;
	bool bFtp; 
	bool bHttp; 
	std::string sDestUrl;
	std::string sDestUser;
	std::string sDestPwd;

	//parametri log
	std::string sLogFile;
	int nLogLevel;
	int nLogMaxFileBytesSize;
	int nLogMaxNumFiles;
	bool bIsDebug;

};

