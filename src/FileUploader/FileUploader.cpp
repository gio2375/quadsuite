// FileUploader.cpp : definisce il punto di ingresso dell'applicazione console.

#pragma once
#include "stdafx.h"
#include "UploadManager.h"

extern "C" {
#include "curl/curl.h"
//#include "curl/types.h"
#include "curl/easy.h"
}


#ifndef ETIMEDOUT
#  define ETIMEDOUT 138
#endif

#include "app_config.h"
#include "stringutil.h"
#include "common.h"
#include "common_utils.h"


CUploadManager g_manager;
//l'unica e globale configurazione del uploader
CAppConfig g_config;
bool g_want_stop = false;
int return_code = 0;


void usage(const std::string& msg) 
{
	std::cout << msg << std::endl;
	std::cout << "mviewer [-?] [-f] [-b] [-w width] [-h height] [-x position] [-y position]" << std::endl;
	std::cout << "		  [-a address] [-p port] [-u rtsp_url] [-t udp/tcp] [-j tcpPort]" << std::endl;
	std::cout << "		  [-k jpg_url] [-e]" << std::endl;
	std::cout << "		  [-c address] [-d port]" << std::endl;
	std::cout << "		  [-o label] " << std::endl;
	std::cout << "    -? displays this usage message" << std::endl;
	std::cout << " SETTINGS " << std::endl;
	std::cout << "    -f fullscreen mode" << std::endl;
	std::cout << "    -b border less mode" << std::endl;
	std::cout << "    -e for idle viewer - show a splash image only" << std::endl ;
	
	std::cout << "    -n set hw acceleration (experimental)" << std::endl;
	std::cout << "    -w <n> -h <n> specifies width and height" << std::endl;
	std::cout << "    -x <n> -y <n> specifies the x,y position in the screen" << std::endl;	
	std::cout << " VIDEO PARAMETERS " << std::endl;
	std::cout << "    -a and -p specifies the multicast address and port used" << std::endl << "       for receiving mp1/mp4rtpxqt video" << std::endl;
	std::cout << "  <nothing> indicates mpeg1 codec" << std::endl ;
	std::cout << "    -q specifies mp4rtpxqt codec" << std::endl ;
	std::cout << "    -r specifies mp4rtp codec" << std::endl ;
	std::cout << "    -k indicates http_jpg codec and specifies the http url for using jpg viewer - eg: http://t0604003/grab/0.jpg" << std::endl ;
	std::cout << "  parameters for CODEC mp4rtsp" << std::endl;
	std::cout << "    -u indicates mp4rtsp codec and specifies url address for rtsp video eg. rtsp://x0611003/t06110010.sdp" << std::endl ;
	std::cout << "    -t specifies to transport for rtsp video (tcp/udp) - default: tcp" << std::endl ;
	std::cout << "    -j specifies the port for using TCP for rtsp video - default: 554" << std::endl ;
	std::cout << " OTHERS" << std::endl;
	std::cout << "    -c <web listen_address> -d <listen_port> specifies address and port to listen" << std::endl;
	std::cout << "    -o <label> specifies label on screen for mpeg4rtpxqt between \" \" " << std::endl;

	std::cout << "    -g <hbAddress> -m <hbPort> -i <hbMsg> specifies hb parameter for tunneler" << std::endl;
}





static void sigterm_handler(int sig)
{
	LOG_INFO("sigterm_handler [%d]", sig);
	return_code = sig;
	g_want_stop = true;
}

void GetApplicationDir()
{
	char* dir;
	dir = new char[1000];
	GetModuleFileName(NULL, dir, 1000);

	if(dir != NULL){
		std::string exepath = dir;
		std::size_t found = exepath.find_last_of("/\\");

		if(found != string::npos){
			g_config.applicationDir = exepath.substr(0, found+1);
			LOG_INFO("GetApplicationDir: [%s]", g_config.applicationDir.c_str());
		}else{
			LOG_WARNING("GetApplicationDir problem with find_last_of: get default path [./]");
			g_config.applicationDir = std::string("./");
		}
	}else{
		LOG_WARNING("GetModuleFileName returns NULL: get default path [./]");
		g_config.applicationDir = std::string("./");
	}
	delete dir;
	dir=NULL;
}


//FTP
//-nohash -src C:/prd/quad2/html/img/ -ftp -filter *19080.jpg -file 19080.jpg;19081.jpg;19082.jpg;19083.jpg;19084.jpg;19085.jpg;19086.jpg -url ftp://10.140.7.40/test/ -user root -pwd viabilita -z 8  -l C:/prd//quad2/log/FileUploader.log
//HTTP
//-nohash -src C:/prd/quad2/html/img/ -http -filter *19080.jpg -file 19080.jpg;19081.jpg;19082.jpg;19083.jpg;19084.jpg;19085.jpg;19086.jpg;19087.jpg;19088.jpg;19089.jpg;19090.jpg;19091.jpg;19092.jpg;19093.jpg;19094.jpg;19095.jpg -url http://127.0.0.1:8080/BVW2-display/img/paperini1/80/upload  -z 8  -l C:/prd//quad2/log/FileUploader.log
//-nohash -src C:/prd/quad2/html/img/ -http -filter *19080.jpg -file 19080.jpg;19081.jpg;19082.jpg;19083.jpg;19084.jpg;19085.jpg;19086.jpg;19087.jpg;19088.jpg;19089.jpg;19090.jpg;19091.jpg;19092.jpg;19093.jpg;19094.jpg;19095.jpg -url https://paperini1:8443/BVW2-display/img/paperini1/80/upload  -z 7  -l C:/prd//quad2/log/FileUploader.log
//-QMdW bue0s.WSX;2yaxf.RcO;mns0c.MgU;qjpmu.WXG;f1sir.adh;byezn.RPR;t1avj.XqV;qnrqu.JaK;tjnlz.keG;f0ivr.UTY;bwd0o.YPV;srnrb.NhY;omrx3.JeK;jwijo.bhG;e0oAt.YTX;orauj.bPT -W C:/hjD/TlOer/aSX/2QLP8hdONGVf.aOV -k h -SXlh -fVd HeXhk://gOqTRXRZj:qeph/35Jf-RjhPaEp/QQSaPSqNbGV/$zn255AF/$A2JL/VPXiqaOPH?KbVTPbl=PNSVfjcI -dVU C:/hjD/TlOer/WXdT/QMR/ -processgroup quad -parentprocess 100.43.62.62_80 
int main(int argc, char *argv[])
{
	// Register the application for restart.
    //
//    HRESULT hr = RegisterApplicationRestart (L"/restarted", 0);
	/* lo salto: non supportato su windows xp
    HRESULT hr = RegisterApplicationRestart (NULL, RESTART_NO_CRASH | RESTART_NO_HANG);
    if (FAILED (hr)) {
        wprintf (L"RegisterApplicationRestart failed with 0x%08X\n", hr);
	}
*/
	if(argc < 2)
	{
		usage("Usage Information");
		return 4;//EXIT_FAILURE;
	}

	GetApplicationDir();

//////////////////////////////////////////////////////
//// gestione dei parametri
//////////////////////////////////////////////////////
	string cmdline = std::string(::GetCommandLine());
	if(strstr(argv[1], "-nohash") != NULL){
		CMDLINE_INIT(999);
		int ret = CMDLINE_PARSE_ARGS(argc, argv);
	}else{
		CMDLINE_INIT(0);
		int ret = CMDLINE_PARSE(cmdline.c_str());
	}

	// our cmd line parser object

	int num = CMDLINE_GET_NUM_PARAMS();
	string value;

	CMDLINE_GET_STRING("-src", "", value);
	g_config.sSourceDir = value;
	CMDLINE_GET_STRING("-filter", g_config.sSourceFilter.c_str(), value);
	g_config.sSourceFilter = value;

	CMDLINE_GET_STRING("-file", "", value);
	g_config.sourcelist = split(value, ";");
/*
	istringstream f(value.c_str());
	std::string s;    
    while (getline(f, s, ';')) {
        g_config.sourcelist.push_back(s);
    }
*/

	CMDLINE_GET_STRING("-url", "", value);
	g_config.sDestUrl = value;
	CMDLINE_GET_STRING("-user", "", value);
	g_config.sDestUser = value;
	CMDLINE_GET_STRING("-pwd", "", value);
	g_config.sDestPwd = value;

	g_config.nUploadLoopSeconds = CMDLINE_GET_INT("-ls", "30");


	g_config.bFtp = CMDLINE_HAS_SWITCH("-ftp");
	g_config.bHttp = CMDLINE_HAS_SWITCH("-http");




	CMDLINE_GET_STRING("-l", "", value);
	g_config.sLogFile = value;
	g_config.nLogLevel = CMDLINE_GET_INT("-z", "6");
	g_config.nLogMaxFileBytesSize = 5 * 1024 * 1024;
	g_config.nLogMaxNumFiles = 5;

	g_config.bIsDebug = CMDLINE_HAS_SWITCH("-debug");



	if(CMDLINE_HAS_SWITCH("-?")){
		usage("Usage Information");
		exit(return_code);
	}


	if(((int)g_config.sLogFile.size()) > 0)
	{
		std::vector<const char*> logargs;  

		logargs.push_back("--rotating_log=1");
		logargs.push_back("--appname=FileUploader");
		std::string opt1 = CStringUtil::string_format("--filename=%s", g_config.sLogFile.c_str());
		logargs.push_back(opt1.c_str());
		std::string opt2 = CStringUtil::string_format("--loglevel=%d", g_config.nLogLevel);
		logargs.push_back(opt2.c_str());
		std::string opt3 = CStringUtil::string_format("--add_debug_trace=%d", g_config.bIsDebug);
		logargs.push_back(opt3.c_str());
		std::string opt4 = CStringUtil::string_format("--max_file_size=%d", g_config.nLogMaxFileBytesSize);
		logargs.push_back(opt4.c_str());
		std::string opt5 = CStringUtil::string_format("--max_num_files=%d", g_config.nLogMaxNumFiles);
		logargs.push_back(opt5.c_str());
		LOG_INIT(logargs.size(), &logargs[0])

	}
	LOG_NOTICE( "****************************************************************************");
	LOG_NOTICE( "%s", cmdline.c_str());
	LOG_NOTICE( "****** start %s ver. %s ****** (built on %s %s) ", FILEUPLOADER_AGENT, FILEUPLOADER_VERSION, __DATE__, __TIME__);

	LOG_DEBUG( "applicationDir: %s", g_config.applicationDir.c_str());
	LOG_DEBUG( "SourceDir: %s", g_config.sSourceDir.c_str());
	LOG_DEBUG( "use file list: %d", (!g_config.sourcelist.empty()));
	LOG_DEBUG( "use ftp: %d", g_config.bFtp);
	LOG_DEBUG( "use http: %d", g_config.bHttp);
	LOG_DEBUG( "DestUrl: %s", g_config.sDestUrl.c_str());
	LOG_DEBUG( "DestUser: %s", g_config.sDestUser.c_str());
	LOG_DEBUG( "DestPassword: %s", g_config.sDestPwd.c_str());
	LOG_DEBUG( "loop seconds: %d", g_config.nUploadLoopSeconds);

	LOG_DEBUG( "LogFile: %s", g_config.sLogFile.c_str());
	LOG_DEBUG( "LogLevel: %d", g_config.nLogLevel);


	signal(SIGINT , sigterm_handler); // Interrupt (ANSI).    
	signal(SIGTERM, sigterm_handler); // Termination (ANSI).  
	signal(SIGBREAK, sigterm_handler); // Ctrl-Break sequence.  

	
	int ret=0;

	GetApplicationDir();

	curl_global_init(CURL_GLOBAL_ALL);

	int i1 = 0;

	g_manager.Init();
	while (!g_want_stop) {
		
		Sleep(200);
		i1++;
		
		if (i1 > 5) {//200ms * 5 = 1 sec
			if(g_config.sourcelist.empty())
				g_manager.CheckDirectory();
			else
				g_manager.CheckFilelist();
			i1 = 0;
		}


	}	
	g_manager.DestroyManager();


	curl_global_cleanup();

	
	Sleep(200);
	LOG_DEBUG( "return %d..", ret);
	LOG_STOP();

	return return_code;
}






