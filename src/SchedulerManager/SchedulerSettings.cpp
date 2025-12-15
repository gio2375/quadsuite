// SchedulerSettings.cpp: implementation of the CSchedulerSettings class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "SchedulerSettings.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif
#include <io.h>
#include <direct.h>
#include <vector>


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////



CSchedulerSettings::CSchedulerSettings()
{
	HttpServerAddress=""; //fa la bind su INADDR_ANY
	HttpServerPort=8088;
	m_template.FreeTemplate();
}


CSchedulerSettings::~CSchedulerSettings()
{
}


void CSchedulerSettings::ConfigureLogger(){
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

bool CSchedulerSettings::CaricaTemplate()
{
	if(this->PathSchedulerTemplate.empty())
		return false;

	this->m_template.FreeTemplate();

	CFile f;
	char buf[512];
	if( !f.Open( LPCTSTR(PathSchedulerTemplate.c_str()),  CFile::modeRead ) ) 
	{
		LOG_ERROR("Impossibile aprire il file Template <%s>", PathSchedulerTemplate.c_str());
		return false;
	}

	CArchive ar( &f, CArchive::load, 512, buf );
	this->m_template.Load(ar);
	try
	{
		f.Close();
	}
	catch(...){}
	return true;
}

