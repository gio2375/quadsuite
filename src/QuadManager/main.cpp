



#include <iostream>
#include <stdlib.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <signal.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#include <time.h>
#define stat _stat
#define mkdir _mkdir
#else
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <libgen.h> 
#endif

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <watchdog_flag.h>
#include <tlab_config.h>
//#include <eng_log.h>

#include <locale.h>


#include "CQuadManager.h"
#include "quadconfig.h"
#include "quad_manager_utils.h"
using namespace std;



/*
#define SAFE_DELETE(p) { if( p != 0 ) { delete p; p = 0; } }
#ifdef _WIN32
#define msleep(a) Sleep(a)
#else
#define msleep(a) usleep(a * 1000)
#endif
*/

CQuadManager g_manager;
CQuadConfig g_config;

extern CEngLog g_logger;


#define PROGRAM_NAME "quad_manager"

#define WD_ID 1
#define WD_TIMEOUT 10000


#ifdef _DEBUG
#define DEBUG
#endif








static void wd_error_function(int wd_id);
static void stop_program(int num);






static char g_log_file[1024] = "";
bool g_want_stop = false;






#ifdef _WIN32
static char* basename(const char* name)
{
	static char name_tmp[1024];
	
	strcpy(name_tmp, name);
	
	const char* cp = strrchr(name, '\\');
	if (cp != NULL) {
		cp++;
		if ( *cp != 0 ) {
			strcpy(name_tmp, cp);
		}
	}
	return &name_tmp[0];
}
#endif
/*
#ifdef _WIN32
#define msleep(s) Sleep(s)
#define fflush(fp)
#else
#define msleep(s) usleep(s*1000)
#endif
*/
static void my_fprintf(FILE* fp, const char* fmt, ...)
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

static void wd_error_function(int wd_id)
{
	int timeout_sec = WD_TIMEOUT / 1000;
	if (strlen(g_log_file) > 0) {
		FILE* fp = fopen(g_log_file, "a");
		if (fp != NULL) {
			time_t current = time(NULL);
			my_fprintf(fp, "--------------------------------\n");
			my_fprintf(fp, "%.19s: Lo WatchDog %d ha riscontrato un timeout di %d secondi\n", 
				ctime(&current), wd_id, timeout_sec);
#ifdef _WIN32
			my_fprintf(fp, "                   L'applicazione verra' terminata\n");
#else
			if (g_program_pid > 0) {
				my_fprintf(fp, "                   L'applicazione verra' terminata\n");
			}
#endif
			my_fprintf(fp, "--------------------------------\n");
			fflush(fp);
			fclose(fp);
		}
	}
	my_fprintf(stderr, "%s: Timeout di %d secondi sullo watchdog %d\n",
		PROGRAM_NAME, timeout_sec, wd_id);
	fflush(stderr);

#ifdef _WIN32
	DWORD code = EXIT_ON_ERROR;
	ExitProcess(code);
#else
	if (g_program_pid > 0) {
		kill(g_program_pid, SIGKILL);
	}
#endif
}


static void stop_program(int num)
{
	g_logger.Log(ENG_LOG_WARNING, "stop_program: signaled %d", num);
	g_want_stop = true;
}


static void print_version()
{
	printf("%s versione %s\n", PROGRAM_NAME, QUAD_VERSION);
}

static void usage(char* argv0)
{
	print_version();
	printf("%s: quad\n", argv0);
	printf("USO:       %s [opzioni]\n", argv0);
	printf("OPZIONI:\n");
	printf("-f <config file>: legge le opzioni dal file di configurazione (default nessun file di configurazione)\n");
	printf("-h: stampa l'help ed esce\n");
	printf("-v: stampa la versione ed esce\n");
	printf("-debug: abilita la modalita' debug\n");
#ifndef _WIN32
	printf("-daemon: demonifica il processo\n");
#endif
}





int main(int argc, char** argv)
{
	int nRc = 1;
	bool debug = false;
	bool need_daemon = false;
	std::string sConfigFile;
	std::string sProgramName = PROGRAM_NAME;
	int cmdLineType=0;


//	setlocale(LC_CTYPE, "LANG=it_IT.UTF-8");
	printf("Init program.. \n ");

	
	char *argv0 = argv[0];
	bool stop = false;
	for (int i =  1; i < argc; i++) {
		if ( strcmp(argv[i], "-f") == 0) {
			i++;
			if (i < argc) {
				sConfigFile = argv[i];
			} else {
				printf("Specificare un file di configurazione\n");
				my_fprintf(stderr, "Specificare un file di configurazione\n");
				usage(argv0);
				return EXIT_NO_CONFIG_ARG;
			}
		} else if (strcmp(argv[i], "-debug") == 0) {
			debug = true;
		} else if (strcmp(argv[i], "-daemon") == 0) {
			need_daemon = true;
		} else if (strcmp(argv[i], "-cmdline") == 0) {
			i++;
			if (i < argc) {
				cmdLineType = atoi(argv[i]);
			}
		} else if (strcmp(argv[i], "-v") == 0) {
			print_version();
			exit (0);
		} else if (strcmp(argv[i], "-h") == 0) {
			usage(argv0);
			exit (0);
		} else {
			printf("Opzione sconosciuta %s\n", argv[i]);
			usage(argv0);
			exit (EXIT_BAD_ARG);
		}
	}
	
	sProgramName = basename(argv0);

	
	signal(SIGINT, stop_program);
	signal(SIGTERM, stop_program);
	signal(SIGBREAK, stop_program);
#ifndef _WIN32
	signal(SIGQUIT, stop_program);
#endif


	
	
	

//	CQuadManager m_manager;
	char error[1024] = "";
	int counter = 0;
	
	CWatchDog* pWD = NULL;
	CWatchDogClient* pWDClient = NULL;

	
	
	
	printf("Creating WatchDog.. \n ");
	
	pWD = new CWatchDogFlag(WD_ID, WD_TIMEOUT, wd_error_function);
	pWDClient = new CWatchDogFlagClient((CWatchDogFlag*)pWD);
#ifndef DISABLE_WATCHDOG
//	pWD->Start();
#endif

	g_manager.setAgentVersion(QUAD_VERSION);


	g_config.m_iCmdLineType = cmdLineType;
	printf("Loading config.. \n ");
	if ( !g_config.LoadConfig(sConfigFile.c_str(), error) ) {
		printf("Impossibile inizializzare il sistema \n %s", error); 
	
		return EXIT_NO_LOAD_CONFIG;
	}

	printf("Init manager.. \n ");
	if ( !g_manager.InitManager(error) ) {
		printf("Impossibile inizializzare il sistema (%s)\n", error); 
#ifdef _WIN32
		MessageBox(NULL, error, NULL, NULL);
#endif
		SAFE_DELETE(pWDClient);
		SAFE_DELETE(pWD);
		g_manager.Destroy();
		return EXIT_INIT_ERROR;
	}
	g_manager.GetLogFile(g_log_file);


	
	
	int i3 = 0;
	int i4 = 0;
	int iLicenseAlert = 45*60;
	g_manager.SetNeedStop(false);
	g_manager.SetNeedRestart(false);
	while (!g_want_stop) {

		if(pWDClient)
			pWDClient->SendCheck();

		
		Sleep(300);
		
		if (g_manager.WantStop()){
			g_logger.Log(ENG_LOG_INFO, "Quad main: g_manager.WantStop");
			nRc=0;
			g_want_stop=true;
			break;
//			exit(0);
		}
		if (g_manager.WantRestart()){
			g_logger.Log(ENG_LOG_INFO, "Quad main: g_manager.WantRestart");
			nRc=1; 
			g_want_stop=true;
			break;
		}

		if (g_config.m_bShowLicenseAlert){
			iLicenseAlert++;
			if(iLicenseAlert > 50*60) {//300ms * 50 * 60 = 15 min
				g_manager.ShowLicenseAlert();
				iLicenseAlert = 0;
			}
		}
		if (!g_config.m_bWebServerVerified){
			i3++;
			if(i3 > 20) {
				i4++;
				g_manager.VerifyWebServer();
				i3 = 0;
				if(i4 > 4){
					g_logger.Log(ENG_LOG_INFO, "Quad main need restart: web server not verified");
					nRc=1; 
					break;
				}
			}
		}
	}
	
	
	SAFE_DELETE(pWDClient);
	SAFE_DELETE(pWD);
	g_manager.DestroyManager();
	g_logger.Log(ENG_LOG_WARNING, "************** exit Display Node ver. %s **************", QUAD_VERSION);
	return nRc;
}
