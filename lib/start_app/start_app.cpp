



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

#define VERSION "1.0.1"


#include <locale.h>




using namespace std;




#define SAFE_DELETE(p) { if( p != 0 ) { delete p; p = 0; } }
#ifdef _WIN32
#define msleep(a) Sleep(a)
#else
#define msleep(a) usleep(a * 1000)
#endif




#define PROGRAM_NAME "start_app"

#define WD_ID 1
#define WD_TIMEOUT 10000


#ifdef _DEBUG
#define DEBUG
#endif


struct handle_data {
    unsigned long process_id;
    HWND window_handle;
};

BOOL is_main_window(HWND handle)
{   
    return GetWindow(handle, GW_OWNER) == (HWND)0 && IsWindowVisible(handle);
}
BOOL GetThisWindowText(HWND hWnd, unsigned long process_id)
{
    char buf[1000];
	memset(buf, 0x00, sizeof(buf));
    int buffsize=100;
    int size = GetWindowTextLength(hWnd);
    if (size > 0)
    {
        GetWindowText(hWnd, buf, size);
        printf("Process [%d] - [wnd 0x%08X] - %s\n", process_id, hWnd, buf);
		return TRUE;
    }
    return FALSE;
}
BOOL CALLBACK enum_windows_callback(HWND handle, LPARAM lParam)
{
    handle_data& data = *(handle_data*)lParam;
    unsigned long process_id = 0;
    GetWindowThreadProcessId(handle, &process_id);

//	if (data.process_id != process_id || !is_main_window(handle)){
//	if (data.process_id != process_id ){
	if (data.process_id != process_id || !IsWindowVisible(handle) || !GetThisWindowText(handle, process_id)){
        return TRUE;
	}
    data.window_handle = handle;
    printf("****************  Process [%d] - [wnd 0x%08X] - TROVATO!\n", process_id, handle);
    return TRUE;   
}

HWND find_main_window(unsigned long process_id)
{
    handle_data data;
    data.process_id = process_id;
    data.window_handle = 0;
    EnumWindows(enum_windows_callback, (LPARAM)&data);
    return data.window_handle;
}

void CheckWindowStyles(HWND hWnd)
{
    LONG currentstyle = GetWindowLongW(hWnd, GWL_STYLE);
	printf("[0x%08X][wnd 0x%08X]: CURRENT STYLE		\n", currentstyle, hWnd);
	printf("[0x%08X]: WS_OVERLAPPEDWINDOW	%s \n", WS_OVERLAPPEDWINDOW, (currentstyle == (currentstyle | WS_OVERLAPPEDWINDOW)) ? "present" : "not present");
	printf("[0x%08X]: WS_POPUPWINDOW		%s \n", WS_POPUPWINDOW, (currentstyle == (currentstyle | WS_POPUPWINDOW)) ? "present" : "not present");
	printf("[0x%08X]: WS_CHILDWINDOW		%s \n\n", WS_CHILDWINDOW, (currentstyle == (currentstyle | WS_CHILDWINDOW)) ? "present" : "not present");
	printf("[0x%08X]: WS_OVERLAPPED		%s \n", WS_OVERLAPPED, (currentstyle == (currentstyle | WS_OVERLAPPED)) ? "present" : "not present");
	printf("[0x%08X]: WS_POPUP			%s \n", WS_POPUP, (currentstyle == (currentstyle | WS_POPUP)) ? "present" : "not present");
	printf("[0x%08X]: WS_CHILD			%s \n", WS_CHILD, (currentstyle == (currentstyle | WS_CHILD)) ? "present" : "not present");
	printf("[0x%08X]: WS_MINIMIZE		%s \n", WS_MINIMIZE, (currentstyle == (currentstyle | WS_MINIMIZE)) ? "present" : "not present");
	printf("[0x%08X]: WS_VISIBLE		%s \n", WS_VISIBLE, (currentstyle == (currentstyle | WS_VISIBLE)) ? "present" : "not present");
	printf("[0x%08X]: WS_DISABLED		%s \n", WS_DISABLED, (currentstyle == (currentstyle | WS_DISABLED)) ? "present" : "not present");
	printf("[0x%08X]: WS_CLIPSIBLINGS		%s \n", WS_CLIPSIBLINGS, (currentstyle == (currentstyle | WS_CLIPSIBLINGS)) ? "present" : "not present");
	printf("[0x%08X]: WS_CLIPCHILDREN		%s \n", WS_CLIPCHILDREN, (currentstyle == (currentstyle | WS_CLIPCHILDREN)) ? "present" : "not present");
	printf("[0x%08X]: WS_MAXIMIZE		%s \n", WS_MAXIMIZE, (currentstyle == (currentstyle | WS_MAXIMIZE)) ? "present" : "not present");
	printf("[0x%08X]: WS_CAPTION		%s \n", WS_CAPTION, (currentstyle == (currentstyle | WS_CAPTION)) ? "present" : "not present");
	printf("[0x%08X]: WS_BORDER			%s \n", WS_BORDER, (currentstyle == (currentstyle | WS_BORDER)) ? "present" : "not present");
	printf("[0x%08X]: WS_DLGFRAME		%s \n", WS_DLGFRAME, (currentstyle == (currentstyle | WS_DLGFRAME)) ? "present" : "not present");
	printf("[0x%08X]: WS_SYSMENU		%s \n", WS_SYSMENU, (currentstyle == (currentstyle | WS_SYSMENU)) ? "present" : "not present");
	printf("[0x%08X]: WS_THICKFRAME		%s \n", WS_THICKFRAME, (currentstyle == (currentstyle | WS_THICKFRAME)) ? "present" : "not present");
	printf("[0x%08X]: WS_GROUP			%s \n", WS_GROUP, (currentstyle == (currentstyle | WS_GROUP)) ? "present" : "not present");
	printf("[0x%08X]: WS_TABSTOP		%s \n", WS_TABSTOP, (currentstyle == (currentstyle | WS_TABSTOP)) ? "present" : "not present");
	printf("[0x%08X]: WS_MINIMIZEBOX		%s \n", WS_MINIMIZEBOX, (currentstyle == (currentstyle | WS_MINIMIZEBOX)) ? "present" : "not present");
	printf("[0x%08X]: WS_MAXIMIZEBOX		%s \n", WS_MAXIMIZEBOX, (currentstyle == (currentstyle | WS_MAXIMIZEBOX)) ? "present" : "not present");
}
void ChangeWindowStyle(HWND hWnd, LONG addstyle = 0, LONG removestyle = 0)
{
    LONG currentstyle = GetWindowLong(hWnd, GWL_STYLE);
	bool addpresent = (currentstyle == (currentstyle | addstyle));
	bool removepresent = (currentstyle == (currentstyle | removestyle));
    LONG oldstyle=SetWindowLong(hWnd, GWL_STYLE, ((currentstyle & ~removestyle) | addstyle));
	if(SetWindowPos(hWnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED))
	    printf("ChangeWindowStyle ok [add 0x%X - present %d] [remove 0x%X - present %d] [before 0x%X] --> [after 0x%X]\n", addstyle, addpresent, removestyle, removepresent, currentstyle, oldstyle);
	else
	    printf("ChangeWindowStyle failed [add 0x%X - present %d] [remove 0x%X - present %d] [before 0x%X] --> [after 0x%X] [error 0x00%x]\n", addstyle, addpresent, removestyle, removepresent, currentstyle, oldstyle, GetLastError());
}

void AddWindowStyle(HWND hWnd, LONG newstyle)
{
    LONG currentstyle = GetWindowLongW(hWnd, GWL_STYLE);
	bool present = (currentstyle == (currentstyle | newstyle));
    LONG oldstyle=SetWindowLong(hWnd, GWL_STYLE, currentstyle | newstyle);
//    printf("AddWindowStyle [new %ld] [present %d] [before %ld] [after %ld]\n", newstyle, present, currentstyle, oldstyle);
	if(SetWindowPos(hWnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED))
	    printf("AddWindowStyle ok [new %ld] [present %d] [before %ld] [after %ld]\n", newstyle, present, currentstyle, oldstyle);
	else
	    printf("AddWindowStyle failed [new %ld] [present %d] [before %ld] [after %ld] [error 0x00%x]\n", newstyle, present, currentstyle, oldstyle, GetLastError());
}

void RemoveWindowStyle(HWND hWnd, LONG style)
{
    LONG currentstyle = GetWindowLongW(hWnd, GWL_STYLE);
	bool present = (currentstyle == (currentstyle | style));
    LONG oldstyle=SetWindowLong(hWnd, GWL_STYLE, currentstyle & ~style);
//    printf("RemoveWindowStyle [remove %ld] [present %d] [before %ld] [after %ld]\n", style, present, currentstyle, oldstyle);
	if(SetWindowPos(hWnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED))
	    printf("RemoveWindowStyle ok [remove %ld] [present %d] [before %ld] [after %ld]\n", style, present, currentstyle, oldstyle);
	else
	    printf("RemoveWindowStyle failed [remove %ld] [present %d] [before %ld] [after %ld] [error 0x00%x]\n", style, present, currentstyle, oldstyle, GetLastError());
}

static void print_version()
{
	printf("%s versione %s\n", PROGRAM_NAME, VERSION);
}

static void usage(char* argv0)
{
	print_version();
	printf("%s: start_app\n", argv0);
	printf("USO:       %s -p \"application_path\" [opzioni]\n", argv0);
	printf("OPZIONI:\n");
	printf("-w <n_secs>: aspetta n_secs secondi prima di lanciare l'applicazione\n");
	printf("-a: lancia l'applicazione in modalita' asincrona\n");
	printf("-h: stampa l'help ed esce\n");
	printf("-v: stampa la versione ed esce\n");
}



static std::string to_string(int n)
{
	char tmp[1024];
	sprintf(tmp, "%d", n);
	return string(tmp);
}

int main(int argc, char** argv)
{
	int nRc = 1;
	bool async = false;
	bool desktop = false;
	bool nocaption = false; //hide system title bar
	std::string sApplicationPath;
	std::string sApplicationParams="";
	std::string sProgramName = PROGRAM_NAME;
	int wait_sec=0;
	
	char *argv0 = argv[0];
	for (int i =  1; i < argc; i++) {
		if ( strcmp(argv[i], "-p") == 0) {
			i++;
			if (i < argc) {
				sApplicationPath = argv[i];
			} else {
				printf("Specificare il path dell'applicazione da lanciare\n");
				usage(argv0);
				return 1;
			}
		}
		else if ( strcmp(argv[i], "-pp") == 0) {
			i++;
			if (i < argc) {
				sApplicationParams = argv[i];
			}
		}
		else if ( strcmp(argv[i], "-w") == 0) {
			i++;
			if (i < argc) {
				wait_sec = atoi(argv[i]);
			} else {
				printf("Specificare il numero di secondi da aspettare\n");
				usage(argv0);
				return 1;
			}
		}
		else if (strcmp(argv[i], "-a") == 0) {
			async = true;
		}else if (strcmp(argv[i], "-d") == 0) {
			desktop = true;
		}else if (strcmp(argv[i], "-nocaption") == 0) {
			nocaption = true;
		} else if (strcmp(argv[i], "-v") == 0) {
			print_version();
			exit (0);
		} else if (strcmp(argv[i], "-h") == 0) {
			usage(argv0);
			exit (0);
		} else {
			printf("Opzione sconosciuta %s\n", argv[i]);
			usage(argv0);
			exit (1);
		}
	}
	
	if(wait_sec > 0){
		msleep(wait_sec * 1000);
	}

	if(desktop){
		std::string ExePath;
		ExePath=sApplicationPath;
		string key ("\\");
		size_t ind;
		ind=sApplicationPath.rfind(key);
		if (ind!=string::npos)
			ExePath = sApplicationPath.substr(0, ind);

		std::string CmdLine = sApplicationPath; 
		if(!sApplicationParams.empty()){
			CmdLine += " ";
			CmdLine += sApplicationParams.c_str();
		}
		PROCESS_INFORMATION ProcInfo;
		STARTUPINFO StartUpInfo;
		memset(&StartUpInfo,0,sizeof(StartUpInfo));
		memset(&ProcInfo,0,sizeof(ProcInfo));
/*
		BOOL okprocess=CreateProcess(sApplicationPath.c_str(), 
//			(LPTSTR)LPCTSTR(sApplicationPath+ " "  + AppParameter),//per ora niente parametri 
			(LPTSTR)LPCTSTR(sApplicationPath.c_str()), 
			NULL, 
			NULL, 
			FALSE, 
			CREATE_DEFAULT_ERROR_MODE | NORMAL_PRIORITY_CLASS, 
			NULL, 
			ExePath.c_str(), 
			&(StartUpInfo), 
			&(ProcInfo));
*/
/*
		BOOL okprocess=CreateProcess(NULL, 
			(LPTSTR)LPCTSTR(CmdLine.c_str()), 
			NULL, 
			NULL, 
			FALSE, 
			CREATE_DEFAULT_ERROR_MODE | NORMAL_PRIORITY_CLASS, 
			NULL, 
			ExePath.c_str(), 
			&(StartUpInfo), 
			&(ProcInfo));
*/
		StartUpInfo.cb = sizeof(STARTUPINFO);
//		StartUpInfo.lpDesktop = NULL;
//		StartUpInfo.dwFlags = STARTF_USESHOWWINDOW | NORMAL_PRIORITY_CLASS;
		StartUpInfo.dwFlags = NORMAL_PRIORITY_CLASS;
//		StartUpInfo.wShowWindow = SW_HIDE;
		BOOL okprocess=CreateProcess(NULL, 
			(LPTSTR)LPCTSTR(CmdLine.c_str()), 
			NULL, 
			NULL, 
			FALSE, 
			DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP, 
			NULL, 
			NULL, 
			&(StartUpInfo), 
			&(ProcInfo));
		if (!okprocess)
		{
			printf("Esecuzione di [%s] fallita\n", CmdLine.c_str());
			return 1;
		}

		if(nocaption){
			Sleep(3000);
			printf("Cerco di togliere la system bar da [%d]..\n", ProcInfo.dwProcessId);
			HWND wnd = find_main_window(ProcInfo.dwProcessId);
			if(wnd){
				printf("Finestra trovata\n");
				CheckWindowStyles(wnd);
/*
				RemoveWindowStyle(wnd, WS_BORDER);
				RemoveWindowStyle(wnd, WS_DLGFRAME);
				RemoveWindowStyle(wnd, WS_SYSMENU);
				AddWindowStyle(wnd, WS_BORDER);
				AddWindowStyle(wnd, WS_DLGFRAME);
				AddWindowStyle(wnd, WS_SYSMENU);
				AddWindowStyle(wnd, WS_BORDER | WS_DLGFRAME | WS_SYSMENU);
*/
//				AddWindowStyle(wnd, WS_OVERLAPPEDWINDOW );
//				ChangeWindowStyle(wnd, WS_CHILD, WS_POPUP | WS_OVERLAPPED | WS_CLIPSIBLINGS | WS_CLIPCHILDREN);
//				ChangeWindowStyle(wnd, WS_THICKFRAME, 0);
//				ChangeWindowStyle(wnd, WS_OVERLAPPED | WS_THICKFRAME, WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN);
//				ChangeWindowStyle(wnd, WS_CHILDWINDOW, WS_OVERLAPPEDWINDOW);
				ChangeWindowStyle(wnd, WS_POPUPWINDOW, WS_OVERLAPPEDWINDOW);
//				ChangeWindowStyle(wnd, 0, WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_BORDER | WS_DLGFRAME | WS_SYSMENU);

				WINDOWPLACEMENT wp;
				::GetWindowPlacement(wnd, &wp);
				printf("window position: %d, %d, %d, %d\n", wp.rcNormalPosition.top, wp.rcNormalPosition.left, wp.rcNormalPosition.bottom, wp.rcNormalPosition.right);
				wp.rcNormalPosition.top = 0;
				wp.rcNormalPosition.left = 200;
				::SetWindowPlacement(wnd, &wp);

				if(SetWindowPos(wnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED)){
					printf("ok, window updated\n");
					CheckWindowStyles(wnd);
				}else
					printf("SetWindowPos failed [0x00%x]\n", GetLastError());
			}else{
				printf("Finestra non trovata\n");
			}
		}
		if(!async){
			WaitForSingleObject(ProcInfo.hProcess, INFINITE);
		}

	}
	else{
		if(!async){
			int retcode = system(sApplicationPath.c_str());
			if (retcode != 0){
				printf("Esecuzione di [%s] fallita: codice di errore %d\n", sApplicationPath.c_str(), retcode);
				return retcode;
			}
		}else{
			HINSTANCE hInstance = ShellExecute( NULL, "open", sApplicationPath.c_str(), (sApplicationParams.empty()?NULL:sApplicationParams.c_str()), NULL, SW_SHOWNORMAL /*SW_SHOWMINIMIZED*/);
			if((int)hInstance < 32 ){
				printf("Esecuzione di [%s] fallita: codice di errore %d\n", sApplicationPath.c_str(), (int)hInstance);
				return (int)hInstance;
			}
		}
	}
	printf("Applicazione [%s] eseguita\n", sApplicationPath.c_str());
	return 0;
}
