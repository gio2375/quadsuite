// xviewer.cpp : Defines the entry point for the console application.
/*
applicazione con:
VLC 2.0.7 (decodifica in memoria, callback lock, unlock, display, libvlc_video_set_format_callbacks per impostare il formato del video [RGB32, I420, YV12])
SDL 1.2.15
OPENGL (fragment shader per YUV -> RGB)


-debug -cdc udp_mcast -a 224.43.37.10 -p 1666 -w 512 -h 384 -x 0 -y 384 -c 127.0.0.1 -d 19082 -b -b_clr 0,0,0 -b_sz 1 -n -o "A11 km. 4,5 Desktop" -font -1 -lbl_clr 207,214,222 -lbl_shdw 10,36,53 -lbl_bg 20,70,103 -lbl_pol 3 -l c:/prd/quad2/log/19082.log -z 7  -rows 1 -cols 1 -row 0 -col 0 -screenshot c:/prd/quad2/img/19082.jpg
-debug -cdc h264_rtsp -u rtsp://SS0604001/c06040191.sdp -w 1200 -h 900 -x 2 -y 10 -b__ -b_clr 255,0,0 -b_sz 3 -c 127.0.0.1 -d 19082 -n -o "A11 km. 4,5 Desktop" -font -1 -lbl_clr 207,214,222 -lbl_shdw 10,36,53 -lbl_bg 20,70,103 -lbl_pol 3 -l c:/prd/quad2/log/19082.log -z 7  -rows 1 -cols 1 -row 0 -col 0 -screenshot c:/prd/quad2/img/19082.jpg
-debug -w 1200 -h 900 -x 2 -y 10 -b__ -b_clr 255,0,0 -b_sz 3 -cdc h264_rtsp -u rtsp://SS0604001/c06040191.sdp -l c:/prd/quad2/log/19080.log -z 8 -o "A01 km. 402,6 TestPlayer8 - Lama di Setta" -font -1 -lbl_clr 255,255,255 -lbl_shdw 10,36,53 -lbl_bg 20,70,103 -lbl_pol 3 -c 127.0.0.1 -d 19080
-M -M_UdR a,e,s -M_kr b -Y -WFd_CYU cll,ubr,tq3 -NHU UOT_eCNVk -L cni.xd.et.3p -a brky -h ile -S gle -i cses -j esj -cSok b -NSdk b -cSo a -NSd a -N bnl.s.n.s -O bue0t -W C:/hjD/TlOer/aSX/oratf.dOT -k g -LYVaO -dGjWEaVYcu C:/hjD/TlOer/XQX/oratf.bPT

-nohash -debug -cdc generic_rtsp -u http://mpr04001/MPRConsole/open_mp4.php?uuid=147d1b63-b327-492d-b1ce-4034bd77ff70-1 -l c:/prd/quad2/log/19081.log -z 12
*/

#pragma once

#include "stdafx.h"

#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <assert.h>
#include <time.h>

#include <mongoose.h>

#include <gdiplus.h>
using namespace Gdiplus;

#include <vlc/vlc.h>


#include <regutil.h>
#include <version.h>

#include "ximage.h"

#include <SDL.h>
#include <SDL_mutex.h>
#include <SDL_syswm.h>
#include <SDL_ttf.h>


#include <GL/glew.h>



//#include "CmdLine.h"
#include "viewer_config.h"
#include "stringutil.h"
#include "glsl_utils.h"
#include "sdl_utils.h"
#include "vlcmgr.h"
#include "xviewer_common.h"



//funzione per l'always on top
static HWND GetSDLWindow(void)
{
    SDL_SysWMinfo   info;

    SDL_VERSION(&info.version);
    if (SDL_GetWMInfo(&info) == -1)
        return NULL;
    return info.window;
}

void VLC_InitVmem()
{
	if(g_config.bIsSplash)
		return;

	std::vector<const char*> args;  
	args.push_back("--ignore-config");  // Don't use VLC's config files        
	if(g_config.bNoAudio)
		args.push_back("--no-audio");  // skip any audio track        
	args.push_back("--no-video-title-show"); 

	args.push_back("--no-drop-late-frames");         
	args.push_back("--no-skip-frames");         
	args.push_back("--no-keyboard-events");         
	args.push_back("--no-mouse-events");
	args.push_back("--no-spu");
	args.push_back("--no-osd");
	args.push_back("--text-renderer=none");
//	args.push_back("--no-directx-overlay");  VLCVER > 3.0.0
//args.push_back("--loop");

//	args.push_back("--netsync-timeout=5000");
	if(g_config.bIsPlaylist)
	{
//		args.push_back("--one-instance");
//		args.push_back("--started-from-file");
//		args.push_back("--repeat");
		args.push_back("--loop");
		args.push_back("--playlist-enqueue");
	}
/*
	if((g_config.codec == CODEC_GENERIC_FILE) && (!g_config.filename.empty()))
	{
//		args.push_back("--loop");
//		args.push_back("--playlist-enqueue");
	}
*/
	
	if(g_config.bIsDebug)
	{
//		args.push_back("--extraintf=logger");
		args.push_back("--file-logging");
		args.push_back("-vvv");
		args.push_back("--log-verbose=5");
		if(((int)g_config.sLogFile.size()) > 0){
			char opt[MAX_PATH];
			memset(opt, 0x00, sizeof(opt));
			sprintf(opt, "--logfile=%s.vlc.log", g_config.sLogFile.c_str());
			args.push_back(opt);
		}else{
			args.push_back("--logfile=./vlclog.log");
		}
	}

    /*
     *  Initialise libVLC
     */
	g_pLibvlc = libvlc_new(args.size(), &args[0]);
	if(!g_pLibvlc){
		LOG_ERROR( "libvlc_new FAILED");
		return;
	}
	LOG_NOTICE( "Inizialised libVLC: version %s; compiler: %s", libvlc_get_version(), libvlc_get_compiler());
	for(int i=0; i<args.size(); i++){
		LOG_DEBUG(  "libVLC init parameter: %s", args[i]);
	}

	g_playerList[0].InitVmem(g_pLibvlc);
	if(g_config.bIsRolling)
		g_playerList[1].InitVmem(g_pLibvlc);
}



void VLC_InitWnd()
{
	if(g_config.bIsSplash)
		return;

	std::vector<const char*> args;  
	args.push_back("--ignore-config");  // Don't use VLC's config files        
	if(g_config.bNoAudio)
		args.push_back("--no-audio");  // skip any audio track        
	args.push_back("--no-video-title-show"); 

	args.push_back("--no-drop-late-frames");         
	args.push_back("--no-skip-frames");         
	args.push_back("--no-keyboard-events");         
	args.push_back("--no-mouse-events");
	args.push_back("--no-spu");
	args.push_back("--no-osd");
	args.push_back("--text-renderer=none");
	args.push_back("--no-snapshot-preview");
//	args.push_back("--no-directx-overlay");  VLCVER > 3.0.0

	args.push_back("--no-qt-autoload-extensions");
	args.push_back("--no-qt-bgcone");
	args.push_back("--album-art=0");
	args.push_back("--ignore-filetypes=db,txt,log,bat,sys");

/*
	char opt1[MAX_PATH];
	memset(opt1, 0x00, sizeof(opt1));
	sprintf(opt1, "--width=%d", g_config.width);
	args.push_back(opt1);

	char opt2[MAX_PATH];
	memset(opt2, 0x00, sizeof(opt2));
	sprintf(opt2, "--height=%d", g_config.height);
	args.push_back(opt2);
	char opt3[MAX_PATH];
	memset(opt3, 0x00, sizeof(opt3));
	sprintf(opt3, "--aspect-ratio=%d:%d", g_config.width, g_config.height);
	args.push_back(opt3);

	char opt4[MAX_PATH];
	memset(opt4, 0x00, sizeof(opt4));
	sprintf(opt4, "--custom-aspect-ratios=%d:%d", g_config.width, g_config.height);
	args.push_back(opt4);

	args.push_back("--no-autoscale");
*/
/*
	char opt5[MAX_PATH];
	memset(opt5, 0x00, sizeof(opt5));
	sprintf(opt5, "--scale=%.2f", ((g_config.width*1.0)/g_config.height));
	args.push_back(opt5);
*/

/*
*/

/*
	char opt6[MAX_PATH];
	memset(opt6, 0x00, sizeof(opt6));
	sprintf(opt6, "--monitor-par=%d:%d", g_config.width, g_config.height);
	args.push_back(opt6);
*/

//--custom-aspect-ratios=
//--rtp-timeout=5
//--ipv4-timeout=5000
//--rtsp-timeout=5
//	args.push_back("--netsync-timeout=5000");
	if(g_config.bIsPlaylist)
	{
		args.push_back("--loop");
		args.push_back("--playlist-enqueue");
	}
	
	if(g_config.bIsDebug)
	{
//		args.push_back("--extraintf=logger");
		args.push_back("--file-logging");
		args.push_back("-vvv");
		args.push_back("--log-verbose=5");
		if(((int)g_config.sLogFile.size()) > 0){
			char opt[MAX_PATH];
			memset(opt, 0x00, sizeof(opt));
			sprintf(opt, "--logfile=%s.vlc.log", g_config.sLogFile.c_str());
			args.push_back(opt);
		}else{
			args.push_back("--logfile=./vlclog.log");
		}
	}

    /*
     *  Initialise libVLC
     */
	g_pLibvlc = libvlc_new(args.size(), &args[0]);
	if(!g_pLibvlc){
		LOG_ERROR( "libvlc_new FAILED");
		return;
	}
	LOG_NOTICE( "Inizialised libVLC: version %s; compiler: %s", libvlc_get_version(), libvlc_get_compiler());
	for(int i=0; i<args.size(); i++){
		LOG_DEBUG(  "libVLC init parameter: %s", args[i]);
	}

	g_playerList[0].InitWnd(g_pLibvlc, (void *)GetSDLWindow());
	if(g_config.bIsRolling)
		g_playerList[1].InitWnd(g_pLibvlc, (void *)GetSDLWindow());
}



bool SDL_Configure(int x, int y, int w, int h)
{
    g_ctx.mutex = SDL_CreateMutex();

	const SDL_VideoInfo* vinfo = SDL_GetVideoInfo();
	if(vinfo){
		LOG_DEBUG(  "Current video resolution is: %d x %d pixels", vinfo->current_w, vinfo->current_h);
		LOG_DEBUG( "Is it possible to create hardware surfaces ?: %d", vinfo->hw_available);
		LOG_DEBUG(  "Is there a window manager available ?: %d", vinfo->wm_available);
		LOG_DEBUG(  "Are hardware to hardware blits accelerated ?: %d", vinfo->blit_hw);
		LOG_DEBUG(  "Are hardware to hardware colorkey blits accelerated ?: %d", vinfo->blit_hw_CC);
		LOG_DEBUG(  "Are hardware to hardware alpha blits accelerated ?: %d", vinfo->blit_hw_A);
		LOG_DEBUG(  "Are software to hardware blits accelerated ?: %d", vinfo->blit_sw);
		LOG_DEBUG(  "Are software to hardware colorkey blits accelerated ?: %d", vinfo->blit_sw_CC);
		LOG_DEBUG(  "Are software to hardware alpha blits accelerated ?: %d", vinfo->blit_sw_A);
		LOG_DEBUG(  "Are color fills accelerated ?: %d", vinfo->blit_fill);
		if(vinfo->vfmt){
			LOG_DEBUG(  "Best video mode is: [%d BitsPerPixel][%d BytesPerPixel][%d alpha]", vinfo->vfmt->BitsPerPixel, vinfo->vfmt->BytesPerPixel, vinfo->vfmt->alpha);		
		}
	}

	// disattiva il cursore del mouse sopra 
	SDL_ShowCursor(SDL_DISABLE);

	//posizione della finestra sullo schermo
	char position[256];
	sprintf(position, "SDL_VIDEO_WINDOW_POS=%d,%d", x, y);
	SDL_putenv(position);
	int options = SDL_ANYFORMAT | SDL_HWSURFACE | SDL_DOUBLEBUF;

	if(g_config.borderLess)
		options |=   SDL_NOFRAME;
	g_pScreen = SDL_SetVideoMode(w, h, 0, options);
    if(!g_pScreen)
    {
        LOG_INFO( "cannot set video mode");
        return false;
    }

	std::string caption = "AutostradeTech Live XViewer";       
    SDL_WM_SetCaption(caption.c_str(), caption.c_str());

	HWND hWnd   = GetSDLWindow();
	if(g_config.topmost){
		//always on top
		SetWindowPos(hWnd, HWND_NOTOPMOST, x, y, w, h, SWP_NOMOVE|SWP_NOSIZE);
		SetWindowPos(hWnd, HWND_TOPMOST, x, y, w, h, SWP_NOMOVE|SWP_NOSIZE);
	}else{
		LOG_INFO( "Disabilito la finestra TOPMOST");
		SetWindowPos(hWnd, HWND_NOTOPMOST, x, y, w, h, SWP_NOMOVE|SWP_NOSIZE|SWP_NOOWNERZORDER);
	}



	//infine allo screenshot
	if(g_config.screenshot != ""){
		g_ctx.screenshot_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

		g_ctx.nSnapshotWidth = w;
		g_ctx.nSnapshotHeight = h;
		if((h > 0)&&(w > 500)){
			if((w / (h * 1.0)) > 1.5){ //16:9
				g_ctx.nSnapshotWidth = 640;
				g_ctx.nSnapshotHeight = 360;
			}else{ // 4:3
				g_ctx.nSnapshotWidth = 352;
				g_ctx.nSnapshotHeight = 288;
			}
		}
	}
	return true;
}





bool SDL_GL_Configure(int x, int y, int w, int h)
{
    g_ctx.mutex = SDL_CreateMutex();

	const SDL_VideoInfo* vinfo = SDL_GetVideoInfo();
	if(vinfo){
		LOG_INFO(  "Current video resolution is: %d x %d pixels", vinfo->current_w, vinfo->current_h);
		LOG_DEBUG( "Is it possible to create hardware surfaces ?: %d", vinfo->hw_available);
		LOG_DEBUG(  "Is there a window manager available ?: %d", vinfo->wm_available);
		LOG_DEBUG(  "Are hardware to hardware blits accelerated ?: %d", vinfo->blit_hw);
		LOG_DEBUG(  "Are hardware to hardware colorkey blits accelerated ?: %d", vinfo->blit_hw_CC);
		LOG_DEBUG(  "Are hardware to hardware alpha blits accelerated ?: %d", vinfo->blit_hw_A);
		LOG_DEBUG(  "Are software to hardware blits accelerated ?: %d", vinfo->blit_sw);
		LOG_DEBUG(  "Are software to hardware colorkey blits accelerated ?: %d", vinfo->blit_sw_CC);
		LOG_DEBUG(  "Are software to hardware alpha blits accelerated ?: %d", vinfo->blit_sw_A);
		LOG_DEBUG(  "Are color fills accelerated ?: %d", vinfo->blit_fill);
		if(vinfo->vfmt){
			LOG_DEBUG(  "Best video mode is: [%d BitsPerPixel][%d BytesPerPixel][%d alpha]", vinfo->vfmt->BitsPerPixel, vinfo->vfmt->BytesPerPixel, vinfo->vfmt->alpha);		
		}
	}

	// disattiva il cursore del mouse sopra 
	SDL_ShowCursor(SDL_DISABLE);

	//posizione della finestra sullo schermo
	char position[256];
	sprintf(position, "SDL_VIDEO_WINDOW_POS=%d,%d", x, y);
	SDL_putenv(position);
	int options = 0;
	if(g_config.bHWaccel){
		LOG_NOTICE( "Abilito l'accelerazione hardware");
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
		options =   SDL_HWSURFACE | SDL_ANYFORMAT | SDL_DOUBLEBUF | SDL_OPENGL;
//		videoFlags |= SDL_HWACCEL; 
	}else{
		LOG_NOTICE( "Disabilito l'accelerazione hardware");
//		SDL_GL_SetAttribute(SDL_GL_ACCELERATED_VISUAL, 0);
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 0);
		options =   SDL_ANYFORMAT | SDL_DOUBLEBUF | SDL_OPENGL;
	}

	if(g_config.borderLess)
		options |=   SDL_NOFRAME;
	LOG_INFO(  "Setting video mode..");
	g_pScreen = SDL_SetVideoMode(w, h, 0, options);
    if(!g_pScreen)
    {
        LOG_INFO( "cannot set video mode");
        return false;
    }

	std::string caption = "AutostradeTech Live XViewer";       
    SDL_WM_SetCaption(caption.c_str(), caption.c_str());

	LOG_PARANOIC("getting SDL window..");
	HWND hWnd   = GetSDLWindow();


//    ShowWindow(hWnd, SW_SHOWNOACTIVATE);
//	SetForegroundWindow(hwnd);


	if(g_config.topmost){
		//always on top
		LOG_PARANOIC("creating TOPMOST window..");
		SetWindowPos(hWnd, HWND_NOTOPMOST, x, y, w, h, SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
		SetWindowPos(hWnd, HWND_TOPMOST, x, y, w, h, SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
	}else{
		LOG_INFO( "Disabilito la finestra TOPMOST");
//		SetWindowPos(hWnd, HWND_NOTOPMOST, x, y, w, h, SWP_NOMOVE|SWP_NOSIZE|SWP_NOOWNERZORDER);
		SetWindowPos(hWnd, HWND_TOP, x, y, w, h, SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
	}



	//infine allo screenshot
	if(g_config.screenshot != ""){
		LOG_PARANOIC("creating RGB screenshot surface..");
		g_ctx.screenshot_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

		g_ctx.nSnapshotWidth = w;
		g_ctx.nSnapshotHeight = h;
		if((h > 0)&&(w > 500)){
			if((w / (h * 1.0)) > 1.5){ //16:9
				g_ctx.nSnapshotWidth = 640;
				g_ctx.nSnapshotHeight = 360;
			}else{ // 4:3
				g_ctx.nSnapshotWidth = 352;
				g_ctx.nSnapshotHeight = 288;
			}
		}
	}
	LOG_PARANOIC("SDL_GL_Configure exit");
	return true;
}

void web_show_xml_cmd_response(struct mg_connection *conn, std::string command, std::string result, std::string error)
{
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/xml\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n\r\n");
    mg_printf(conn, "%s", "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>\r\n");
	mg_printf(conn, "%s", "<cmd_result>\r\n");
	mg_printf(conn, "<command>%s</command>\r\n", command.c_str());
	mg_printf(conn, "<result>%s</result>\r\n", result.c_str());
	mg_printf(conn, "<error>%s</error>\r\n", error.c_str());
	mg_printf(conn, "%s", "</cmd_result>");
	return;
}


void web_show_404(struct mg_connection *conn, const struct mg_request_info *request_info, void *user_data)
{
	LOG_INFO( "show_404: received call" );
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/plain\r\n\r\n");
    mg_printf(conn, "%s", "Oops. File not found! ");
    mg_printf(conn, "%s", "This is a custom error handler.");
	return;
}


void web_manage_setloglevel_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	LOG_INFO( "setloglevel: received call %s", request_info->query_string );

	bool bSaveParams=false;
	char paramValue[512];
	if(request_info->query_string)
	{
		memset(paramValue, 0x00, sizeof(paramValue));
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "level", paramValue, sizeof(paramValue)) != -1){
			if ( strlen(paramValue)>0 && CStringUtil::is_number(paramValue)) {
				int v = atoi(paramValue);
				LOG_SET_LEVEL(v);
				LOG_EMERG( "cambiato parametro [loglevel=%d]", v);
				bSaveParams=true;
			}
		}
		if(bSaveParams)
			web_show_xml_cmd_response(conn, "setloglevel", "1", "");
		else
			web_show_xml_cmd_response(conn, "setloglevel", "0", "none parameter changed");
	}
	else
		web_show_xml_cmd_response(conn, "setloglevel", "0", "none parameter found");

	return;
}

void web_manage_setlabel_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	LOG_INFO( "setlabel: received call %s", request_info->query_string );

	char label[256];
	if(request_info->query_string)
	{
		if(mg_get_var(request_info->query_string, strlen(request_info->query_string), "label", label, 256) == -1)
			web_show_xml_cmd_response(conn, "setlabel", "0", "label not found");
		else{
			LOG_INFO( "setlabel: %s", label );
			GL_ChangeTextOverlay(label);
			web_show_xml_cmd_response(conn, "setlabel", "1", "");
		}
	}
	else
		web_show_xml_cmd_response(conn, "setlabel", "0", "label not found");

	return;
}


void web_manage_info_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
//	LOG_INFO( "show_info: received call" );
    mg_printf(conn, "%s", "HTTP/1.1 200 OK\r\n");
    mg_printf(conn, "%s", "Content-Type: text/xml\r\n");
	mg_printf(conn, "%s", "Cache: no-cache\r\n\r\n");
    mg_printf(conn, "%s", "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?>");
	mg_printf(conn, "%s", "<unit>");
	mg_printf(conn, "%s", "<module>");
    mg_printf(conn, "%s", "<type>player</type>");
    mg_printf(conn, "<agent>%s</agent>", VIEWER_AGENT);
    mg_printf(conn, "<version>%s</version>", XVIEWER_VERSION);
	mg_printf(conn, "<address>%s</address>", g_config.sWebAddress.c_str());
	mg_printf(conn, "<port>%d</port>", g_config.nWebPort);
	mg_printf(conn, "<info>http://%s:%d/info</info>", g_config.sWebAddress.c_str(), g_config.nWebPort);
    mg_printf(conn, "<exit>http://%s:%d/exit</exit>", g_config.sWebAddress.c_str(), g_config.nWebPort);
    mg_printf(conn, "<setlabel>http://%s:%d/setlabel?label=NEWLABEL</setlabel>", g_config.sWebAddress.c_str(), g_config.nWebPort);
	mg_printf(conn, "<codec>%s</codec>", g_config.codec.c_str());
/*
	if((g_pCurrentPlayer)&&((g_config.bIsRolling)||(g_config.bIsPlaylist))){
		mg_printf(conn, "<isRolling>1</isRolling>");
		mg_printf(conn, "<c_tel>%s</c_tel>", g_pCurrentPlayer->GetCTel().c_str());
		mg_printf(conn, "<label>%s</label>", CStringUtil::utf8_encode(g_pCurrentPlayer->GetLabel()).c_str());
	}
*/
	if((g_config.bIsRolling)||(g_config.bIsPlaylist)){
		if(g_rolling_thread != NULL)
			mg_printf(conn, "<status>active</status>");
		else
			mg_printf(conn, "<status>malfunction</status>");
	}else
		mg_printf(conn, "<status>%s</status>", VLC_GetStatus(g_pCurrentPlayer));
	mg_printf(conn, "<uptime>%ld</uptime>", time(NULL)-g_startTime);
	mg_printf(conn, "%s", "</module>");
	mg_printf(conn, "%s", "</unit>");
	return;
}

void web_manage_exit_request(struct mg_connection *conn, const struct mg_request_info *request_info)
{
	LOG_INFO( "exit: received call" );

	web_show_xml_cmd_response(conn, "exit", "1", "");
//	Sleep(300);
	g_bExit=true;
	return;
}

std::string ip_to_string(long ip)
{
	try{
		char str[20];
		sprintf(str, "%hu.%hu.%hu.%hu", (ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
		return std::string(str);
	}catch(...){return std::string("");}
}

//Mongoose ver. 3.7
//static void * web_manager_callback( enum mg_event event, struct mg_connection *conn, const struct mg_request_info *request_info )
static void * web_manager_callback( enum mg_event event, struct mg_connection *conn )
{
	struct mg_request_info *request_info = mg_get_request_info(conn);//Mongoose ver. 3.7

	std::string method(request_info->request_method);
    if( event == MG_NEW_REQUEST ) 
    {
//		LOG_INFO( "received call: %s %s", request_info->uri, request_info->query_string );
		LOG_DEBUG( "web_manager_callback [%s] [from %s] - %s - %s", request_info->request_method, ip_to_string(request_info->remote_ip).c_str(), request_info->uri, request_info->query_string);

		if (method == "POST") {
			/*reading the post data that comes in*/
			int max_request=150000;
			int bytes = 0;
			char buffer[1000];
			std::string data;
			while ((bytes = mg_read(conn, buffer, sizeof (buffer))) > 0) {
				data = data.append(buffer, bytes);
				if(data.length()>max_request){
					web_show_404(conn, request_info, NULL);
				}
			}
			LOG_INFO( "received POST data: %s",  data.c_str() );

		}

		if(!strcmp( request_info->uri, "/exit" ))
		{
			web_manage_exit_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/setlabel" ))
		{
			web_manage_setlabel_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/setloglevel" ))
		{
			web_manage_setloglevel_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/info" ))
		{
			g_timeLastInfoCall = time(NULL);
			web_manage_info_request(conn, request_info);
		}
		else
		{
			return 0; // Let mongoose do its default handling
		}
		return "ok"; // We're done, tell mongoose

    }
 
    return 0; // Let mongoose do its default handling


}
 
static void die(const char *fmt, ...) {
  va_list ap;
  char msg[200];

  va_start(ap, fmt);
  _vsnprintf(msg, sizeof(msg), fmt, ap);
  va_end(ap);

#if defined(_WIN32)
  MessageBox(NULL, msg, "Error", MB_OK);
#else
  fprintf(stderr, "%s\n", msg);
#endif

  exit(EXIT_FAILURE);
}

static char *sdup(const char *str) {
  char *p;
  if ((p = (char *) malloc(strlen(str) + 1)) != NULL) {
    strcpy(p, str);
  }
  return p;
}

static void set_option(char **options, const char *name, const char *value) {
  int i;

  for (i = 0; i < MAX_WEB_OPTIONS - 3; i++) {
    if (options[i] == NULL) {
      options[i] = sdup(name);
      options[i + 1] = sdup(value);
      options[i + 2] = NULL;
	  LOG_INFO( "mongoose option: %s = %s", name, value);
      break;
    }
  }

  if (i == MAX_WEB_OPTIONS - 3) {
    die("%s", "Too many options specified");
  }
}


static struct mg_context * web_InitContext()
{
	if (g_config.sWebAddress.empty()|| (g_config.nWebPort<=0)) {
		LOG_WARNING( "Inizializzazione WebContext saltata");
		return NULL;
	}
	LOG_DEBUG( "web_InitContext..");
	char *options[MAX_WEB_OPTIONS];
	options[0] = NULL;
	char bindparam[50];
	memset(bindparam, 0x00, sizeof(bindparam));
	if(g_config.sWebAddress.compare("localhost") == 0){
		sprintf(bindparam, "127.0.0.1:%d", g_config.nWebPort);
		g_config.sWebAddress = "127.0.0.1";
	}else
		sprintf(bindparam, "%s:%d", g_config.sWebAddress.c_str(), g_config.nWebPort);

	
#ifdef _DEBUG
	set_option(options, "document_root", "C:\\SviluppoCVS\\QuadSuite\\src\\MBrowser\\html\\www");
//	set_option(options, "document_root", "./html");
	set_option(options, "enable_directory_listing", "yes");

//	set_option(options, "cgi_interpreter", "F:\\software\\multimedia\\PHP\\php-5.2.17-nts\\php-cgi.exe");
	set_option(options, "cgi_interpreter", "C:\\SviluppoCVS\\QuadSuite\\src\\MBrowser\\php5.2.17-nts\\php-cgi.exe");
//	set_option(options, "cgi_interpreter", "./php5.2.17-nts/php-cgi.exe");
//	set_option(options, "cgi_extensions", ".php,.htm");//nella versione 3.7 non c'e' +
	set_option(options, "cgi_pattern", "**.cgi$|**.htm$|**.php$");//Mongoose ver. 3.7 (permette di limitare l'interprete a specifiche directory; es. "/cgi-bin/**.cgi")
//	set_option(options, "cgi_environment", "FOO=BAR,BAZ=POO");
	set_option(options, "access_log_file", "mongoose-access.log");
	set_option(options, "error_log_file", "mongoose-error.log");
#endif

//	set_option(ctx, "listening_ports", "localhost:8081"); //NOT OK
//	set_option(ctx, "listening_ports", "127.0.0.1:8081"); //OK
	set_option(options, "listening_ports", bindparam);
	set_option(options, "num_threads", "5");


    struct mg_context *ctx;
//	ctx = mg_start(web_manager_callback, NULL, (const char **) options);
	ctx = mg_start(&web_manager_callback, NULL, (const char **) options); //Mongoose ver. 3.7
	for (int i = 0; options[i] != NULL; i++) {
		free(options[i]);
	}
	if(ctx == NULL) {
		LOG_ERROR( "ERRORE: WebContext non inizializzato");
		return NULL;
	}
	

	LOG_INFO( "mg_version:%s", mg_version());
	LOG_INFO( "WebContext inizializzato su %s", bindparam);
//	vprintf("");
	return ctx;
}

static int rolling_thread(void *arg)
{
	LOG_DEBUG("rolling_thread init");
	LoadRolling();

	if(g_ctx.rollinglist.size() <= 0){
		g_pCurrentPlayer = &g_playerList[0];
		LOG_DEBUG("rolling_thread skip: none stream to start ");
		g_rolling_thread = NULL;
		return 0;
	}
	if(g_ctx.mutex)
		SDL_LockMutex(g_ctx.mutex);
	int rollIndex = 0;
	int n_tlc = g_ctx.rollinglist.size();
	int frontPlayerIndex = 0;
	CVlcPlayer* frontPlayer = &g_playerList[frontPlayerIndex];
	frontPlayer->SetRolling(true);
	frontPlayer->SetPlaylist(false);
	frontPlayer->SetUseVlcStats(true);
	frontPlayer->SetFile(false);
	frontPlayer->SetUrl(g_ctx.rollinglist[rollIndex].url);
	frontPlayer->SetLabel(g_ctx.rollinglist[rollIndex].label);
	frontPlayer->SetTunnelUrl(g_ctx.rollinglist[rollIndex].tunnel_url);
	frontPlayer->SetCTel(g_ctx.rollinglist[rollIndex].c_tel);
	frontPlayer->StartMedia();
	if(!g_ctx.rollinglist[rollIndex].label.empty()){
		if(g_ctx.rollinglist[rollIndex].addindex)
			g_config.label1 = CStringUtil::string_format("%d/%d - %s", (rollIndex+1), n_tlc, g_ctx.rollinglist[rollIndex].label.c_str());
		else
			g_config.label1 = g_ctx.rollinglist[rollIndex].label;
	}else
		g_config.label1 = "";
	g_ctx.label_changed = true;
	LOG_INFO("rolling_thread: si avvia il player [%d]: [%d][%s][secs: %d][%s]", frontPlayerIndex, rollIndex, g_ctx.rollinglist[rollIndex].label.c_str(), g_ctx.rollinglist[rollIndex].duration, g_ctx.rollinglist[rollIndex].url.c_str());

	g_pCurrentPlayer = &g_playerList[frontPlayerIndex];
	if(g_ctx.mutex)
		SDL_UnlockMutex(g_ctx.mutex);

	if(g_ctx.rollinglist.size() == 1){
		LOG_DEBUG("rolling_thread skip: starting only one stream");
		return 0;
	}
    /*
     *  Main loop
     */
	int backPlayerIndex = 1;
	CVlcPlayer* backPlayer = &g_playerList[backPlayerIndex];
	int nextRollIndex = rollIndex + 1;
	if(nextRollIndex >= g_ctx.rollinglist.size())
		nextRollIndex = 0;
	backPlayer->SetRolling(true);
	backPlayer->SetPlaylist(false);
	backPlayer->SetUseVlcStats(true);
	backPlayer->SetFile(false);
	backPlayer->SetUrl(g_ctx.rollinglist[nextRollIndex].url);
	backPlayer->SetLabel(g_ctx.rollinglist[nextRollIndex].label);
	backPlayer->SetCTel(g_ctx.rollinglist[nextRollIndex].c_tel);
	backPlayer->SetTunnelUrl(g_ctx.rollinglist[nextRollIndex].tunnel_url);
	LOG_INFO("rolling_thread: si prepara il player [%d]: [%d][%s][secs: %d][%s]", backPlayerIndex, nextRollIndex, g_ctx.rollinglist[nextRollIndex].label.c_str(), g_ctx.rollinglist[nextRollIndex].duration, g_ctx.rollinglist[nextRollIndex].url.c_str());

	time_t now = time(NULL);
	time_t nextChange = now + g_ctx.rollinglist[rollIndex].duration;
	time_t nextStart = nextChange - 5;
    while(!g_bExit)
    {
		if(now > nextStart){
			if((backPlayer)&&(!backPlayer->bIsStarted)){
				LOG_INFO("rolling_thread: si avvia il prossimo player [%d]", backPlayerIndex);
				backPlayer->StartMedia();
			}
		}
		if(now > nextChange){
			rollIndex = nextRollIndex;
			nextRollIndex = rollIndex + 1;
			if(nextRollIndex >= g_ctx.rollinglist.size())
				nextRollIndex = 0;

			int idx = frontPlayerIndex;
			frontPlayerIndex = backPlayerIndex;
			backPlayerIndex = idx;
			LOG_INFO("rolling_thread: si cambia player: da [%d] a [%d]", backPlayerIndex, frontPlayerIndex);
/*
			//se lo shader e' gia' partito faccio un confronto fra i formati
			if((g_ctx.glsl_PHandle != NULL) && (!g_playerList[frontPlayerIndex].chroma.empty())){
				bool restartShader = true;
				if(g_playerList[frontPlayerIndex].chroma == g_playerList[backPlayerIndex].chroma){
					LOG_CRIT( "rolling_thread: nessun cambio di formato per chroma %s", g_playerList[frontPlayerIndex].chroma.c_str());
					restartShader = false;
				}else if((g_playerList[frontPlayerIndex].chroma == VLC_CODEC_I420)||(g_playerList[frontPlayerIndex].chroma == VLC_CODEC_J420)||(g_playerList[frontPlayerIndex].chroma == VLC_CODEC_NV12)){
					  if((g_playerList[backPlayerIndex].chroma == VLC_CODEC_I420) ||(g_playerList[backPlayerIndex].chroma == VLC_CODEC_J420) ||(g_playerList[backPlayerIndex].chroma == VLC_CODEC_NV12)){
						restartShader = false;
						LOG_CRIT( "rolling_thread: cambio di formato per chroma da %s a %s nessun riavvio dello shader", g_playerList[backPlayerIndex].chroma.c_str(), g_playerList[frontPlayerIndex].chroma.c_str());
					}
				}else if((g_playerList[frontPlayerIndex].chroma == VLC_CODEC_YUY2)||(g_playerList[frontPlayerIndex].chroma == VLC_CODEC_YUYV)){
					if((g_playerList[backPlayerIndex].chroma == VLC_CODEC_YUY2) || (g_playerList[backPlayerIndex].chroma == VLC_CODEC_YUYV)){
						restartShader = false;
						LOG_CRIT( "rolling_thread: cambio di formato per chroma da %s a %s nessun riavvio dello shader", g_playerList[backPlayerIndex].chroma.c_str(), g_playerList[frontPlayerIndex].chroma.c_str());
					}
				}

				if(restartShader){
					LOG_CRIT( "rolling_thread: cambio di formato per chroma da %s a %s restaring shader", g_playerList[backPlayerIndex].chroma.c_str(), g_playerList[frontPlayerIndex].chroma.c_str());
					if(SDL_LockMutex(g_ctx.mutex) == 0){
						glDetachObjectARB(g_ctx.glsl_PHandle, g_ctx.glsl_FSHandle);
						glDeleteObjectARB(g_ctx.glsl_FSHandle); // Release
						g_ctx.glsl_FSHandle = NULL;
						glDeleteObjectARB(g_ctx.glsl_PHandle);
						g_ctx.glsl_PHandle = NULL;
						SDL_UnlockMutex(g_ctx.mutex);
					}

				}
			}
*/
/*
			if(!g_ctx.rollinglist[rollIndex].label.empty()){
				g_config.label1 = g_ctx.rollinglist[rollIndex].label;
			}else
				g_config.label1 = "";
			g_ctx.label_changed = true;
*/

			if(g_ctx.mutex)
				SDL_LockMutex(g_ctx.mutex);

			if(g_config.label1 != g_ctx.rollinglist[rollIndex].label){
				if(g_ctx.rollinglist[rollIndex].addindex)
					g_config.label1 = CStringUtil::string_format("%d/%d - %s", (rollIndex+1), n_tlc, g_ctx.rollinglist[rollIndex].label.c_str());
				else
					g_config.label1 = g_ctx.rollinglist[rollIndex].label;
				g_ctx.label_changed = true;
			}


			LOG_DEBUG("rolling_thread: swap dei player, da [%d] a [%d]", backPlayerIndex, frontPlayerIndex);
			g_pCurrentPlayer = &g_playerList[frontPlayerIndex];
			if(g_ctx.mutex)
				SDL_UnlockMutex(g_ctx.mutex);

			frontPlayer = &g_playerList[frontPlayerIndex];

			backPlayer = &g_playerList[backPlayerIndex];
			LOG_INFO("rolling_thread: fermo il player [%d]", backPlayerIndex);
			backPlayer->StopMedia();
			LOG_INFO("rolling_thread: cambio stream del player [%d]: [%d][%s][secs: %d][%s]", backPlayerIndex, nextRollIndex, g_ctx.rollinglist[nextRollIndex].label.c_str(), g_ctx.rollinglist[nextRollIndex].duration, g_ctx.rollinglist[nextRollIndex].url.c_str());
			backPlayer->SetUrl(g_ctx.rollinglist[nextRollIndex].url);
			backPlayer->SetLabel(g_ctx.rollinglist[nextRollIndex].label);
			backPlayer->SetCTel(g_ctx.rollinglist[nextRollIndex].c_tel);
			backPlayer->SetTunnelUrl(g_ctx.rollinglist[nextRollIndex].tunnel_url);

			nextChange = now + g_ctx.rollinglist[rollIndex].duration;
			nextStart = nextChange - 10;

		}

		SDL_Delay(50);
		now = time(NULL);
	}
	LOG_DEBUG("rolling_thread exit");
	g_rolling_thread = NULL;
	return 0;
}



static int rolling_thread_WND(void *arg)
{
	LOG_DEBUG("rolling_thread init");
	LoadRolling();

	if(g_ctx.rollinglist.size() <= 0){
		g_pCurrentPlayer = &g_playerList[0];
		LOG_DEBUG("rolling_thread skip: none stream to start ");
		g_rolling_thread = NULL;
		return 0;
	}
	if(g_ctx.mutex)
		SDL_LockMutex(g_ctx.mutex);
	int rollIndex = 0;
	int frontPlayerIndex = 0;
	CVlcPlayer* frontPlayer = &g_playerList[frontPlayerIndex];
	frontPlayer->SetRolling(true);
	frontPlayer->SetPlaylist(false);
	frontPlayer->SetUseVlcStats(true);
	frontPlayer->SetFile(false);
	frontPlayer->SetUrl(g_ctx.rollinglist[rollIndex].url);
	frontPlayer->SetLabel(g_ctx.rollinglist[rollIndex].label);
	frontPlayer->SetTunnelUrl(g_ctx.rollinglist[rollIndex].tunnel_url);
	frontPlayer->SetCTel(g_ctx.rollinglist[rollIndex].c_tel);
	frontPlayer->StartMedia();
	if(!g_ctx.rollinglist[rollIndex].label.empty()){
		g_config.label1 = g_ctx.rollinglist[rollIndex].label;
	}else
		g_config.label1 = "";
	g_ctx.label_changed = true;
	LOG_INFO("rolling_thread: si avvia il player [%d]: [%d][%s][secs: %d][%s]", frontPlayerIndex, rollIndex, g_ctx.rollinglist[rollIndex].label.c_str(), g_ctx.rollinglist[rollIndex].duration, g_ctx.rollinglist[rollIndex].url.c_str());

	g_pCurrentPlayer = &g_playerList[frontPlayerIndex];
	if(g_ctx.mutex)
		SDL_UnlockMutex(g_ctx.mutex);

	if(g_ctx.rollinglist.size() == 1){
		LOG_DEBUG("rolling_thread skip: starting only one stream");
		return 0;
	}
    /*
     *  Main loop
     */
	int backPlayerIndex = 1;
	CVlcPlayer* backPlayer = &g_playerList[backPlayerIndex];
	int nextRollIndex = rollIndex + 1;
	if(nextRollIndex >= g_ctx.rollinglist.size())
		nextRollIndex = 0;
	backPlayer->SetRolling(true);
	backPlayer->SetPlaylist(false);
	backPlayer->SetUseVlcStats(true);
	backPlayer->SetFile(false);
	backPlayer->SetUrl(g_ctx.rollinglist[nextRollIndex].url);
	backPlayer->SetLabel(g_ctx.rollinglist[nextRollIndex].label);
	backPlayer->SetCTel(g_ctx.rollinglist[nextRollIndex].c_tel);
	backPlayer->SetTunnelUrl(g_ctx.rollinglist[nextRollIndex].tunnel_url);
	LOG_INFO("rolling_thread: si prepara il player [%d]: [%d][%s][secs: %d][%s]", backPlayerIndex, nextRollIndex, g_ctx.rollinglist[nextRollIndex].label.c_str(), g_ctx.rollinglist[nextRollIndex].duration, g_ctx.rollinglist[nextRollIndex].url.c_str());

	time_t now = time(NULL);
	time_t nextChange = now + g_ctx.rollinglist[rollIndex].duration;
	time_t nextStart = nextChange - 5;
    while(!g_bExit)
    {
		if(now > nextStart){
			if((backPlayer)&&(!backPlayer->bIsStarted)){
				LOG_INFO("rolling_thread: si avvia il prossimo player [%d]", backPlayerIndex);
				backPlayer->StartMedia();
			}
		}
		if(now > nextChange){
			rollIndex = nextRollIndex;
			nextRollIndex = rollIndex + 1;
			if(nextRollIndex >= g_ctx.rollinglist.size())
				nextRollIndex = 0;

			int idx = frontPlayerIndex;
			frontPlayerIndex = backPlayerIndex;
			backPlayerIndex = idx;
			LOG_INFO("rolling_thread: si cambia player: da [%d] a [%d]", backPlayerIndex, frontPlayerIndex);

/*
			if(!g_ctx.rollinglist[rollIndex].label.empty()){
				g_config.label1 = g_ctx.rollinglist[rollIndex].label;
			}else
				g_config.label1 = "";
			g_ctx.label_changed = true;
*/

			if(g_ctx.mutex)
				SDL_LockMutex(g_ctx.mutex);

			if(g_config.label1 != g_ctx.rollinglist[rollIndex].label){
				g_config.label1 = g_ctx.rollinglist[rollIndex].label;
				g_ctx.label_changed = true;
			}


			LOG_DEBUG("rolling_thread: swap dei player, da [%d] a [%d]", backPlayerIndex, frontPlayerIndex);
			g_pCurrentPlayer = &g_playerList[frontPlayerIndex];
			if(g_ctx.mutex)
				SDL_UnlockMutex(g_ctx.mutex);

			frontPlayer = &g_playerList[frontPlayerIndex];

			backPlayer = &g_playerList[backPlayerIndex];
			LOG_INFO("rolling_thread: fermo il player [%d]", backPlayerIndex);
			backPlayer->StopMedia();
			LOG_INFO("rolling_thread: cambio stream del player [%d]: [%d][%s][secs: %d][%s]", backPlayerIndex, nextRollIndex, g_ctx.rollinglist[nextRollIndex].label.c_str(), g_ctx.rollinglist[nextRollIndex].duration, g_ctx.rollinglist[nextRollIndex].url.c_str());
			backPlayer->SetUrl(g_ctx.rollinglist[nextRollIndex].url);
			backPlayer->SetLabel(g_ctx.rollinglist[nextRollIndex].label);
			backPlayer->SetCTel(g_ctx.rollinglist[nextRollIndex].c_tel);
			backPlayer->SetTunnelUrl(g_ctx.rollinglist[nextRollIndex].tunnel_url);

			nextChange = now + g_ctx.rollinglist[rollIndex].duration;
			nextStart = nextChange - 10;

		}

		SDL_Delay(50);
		now = time(NULL);
	}
	LOG_DEBUG("rolling_thread exit");
	g_rolling_thread = NULL;
	return 0;
}

int WND_main()
{
	g_timeLastInfoCall = time(NULL);


	LOG_INFO( "SDL_Configure..");
	SDL_Configure(g_config.pos_x, g_config.pos_y, g_config.width, g_config.height);

	SDL_InitSplash();

	if(g_config.label_policy != LABEL_POLICY_NONE){
		LOG_INFO( "SDL_InitTextOverlay..");
		SDL_InitTextOverlay();
	}
 
	SDL_ShowSplash();

	LOG_INFO( "VLC_InitWnd..");
	VLC_InitWnd();

	if(g_config.bIsRolling){
		g_rolling_thread = SDL_CreateThread(rolling_thread, NULL);
		if(g_rolling_thread == NULL){
			LOG_ERROR("Unable to create a rolling thread");
		}
	}else{
		g_pCurrentPlayer = &g_playerList[0];
		VLC_StartMedia(g_pCurrentPlayer);
	}

    // Initialize HTTP layer 
    static struct mg_context *web_ctx = web_InitContext();


	g_timeRenderLastFrame = time(NULL);
	g_startTime = time(NULL);
	time_t last_topmost = time(NULL);

	SDL_Event event;
	int action = 0, pause = 0, n = 0;

    /*
     *  Main loop
     */
    while(!g_bExit)
    {
        action = 0;

        /* Keys: enter (fullscreen), space (pause), escape (quit) */
//		LOG_INFO( "wait SDL event..");
        while( SDL_PollEvent( &event ) ) 
        { 
            switch(event.type)
            {
            case SDL_QUIT:
                g_bExit=true;
                break;
            case SDL_KEYDOWN:
                action = event.key.keysym.sym;
                break;
            }
        }
//		LOG_INFO( "got event");
		if(g_bExit)
			break;

        switch(action)
        {
			case SDLK_ESCAPE:
				LOG_INFO( "Ricevuto escape: esco");
				g_bExit=true;
				break;
			case ' ':
				pause = !pause;
				break;
        }

		if(g_bExit)
			break;

		time_t now = time(NULL);
		if (g_config.nDuration > 0)
		{
			if (now - g_startTime > g_config.nDuration){
				//se ha superato la durata impostata
//				LOG_INFO("game over");
				g_bExit=true;
				break;
			}
		}

		if(g_config.bIsSplash)
		{
			//bisogna mostrare lo splash
			SDL_ShowSplash();
			continue;
		}

		now = time(NULL);
		if (!g_config.bStandAlone)
		{
			if (now - g_timeLastInfoCall > 60){
				//se non e' standalone e non viene chiamato da + di 1 min...
				g_bExit=true;
				break;
			}
		}

		if((g_config.topmost)&&(now - last_topmost > 60)){
			HWND hWnd   = GetSDLWindow();
			LOG_DEBUG("always on top");
			WINDOWPLACEMENT lpwndpl;
			::GetWindowPlacement(hWnd, &lpwndpl);
			int x, y, w, h;
			x=lpwndpl.rcNormalPosition.left;
			y=lpwndpl.rcNormalPosition.top;
			w=lpwndpl.rcNormalPosition.right-lpwndpl.rcNormalPosition.left;
			h=lpwndpl.rcNormalPosition.bottom-lpwndpl.rcNormalPosition.top;
			if((x !=g_config.pos_x)||(y != g_config.pos_y)||(w != g_config.width)||(h != g_config.height)){
				LOG_WARNING("window position different from expected [x:%d, y:%d][%d x %d] -- expected [x:%d, y:%d][%d x %d]", x, y, w, h, g_config.pos_x, g_config.pos_y, g_config.width, g_config.height);
				SetWindowPos(hWnd, HWND_TOPMOST, g_config.pos_x, g_config.pos_y, g_config.width, g_config.height, 0);
			}else{
				//always on top
				SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE);
			}
			last_topmost = now;
		}

		if(!g_pCurrentPlayer)
		{
			//player non inizializzato: bisogna mostrare lo splash
			SDL_ShowSplash();
			continue;
		}
		
		SDL_LockMutex(g_ctx.mutex);

		if(g_pCurrentPlayer->IsEOF())
		{
			LOG_DEBUG( "Ricevuto un End of File: riavvio subito");
			//si riavvia subito il play
			g_pCurrentPlayer->RestartMedia();
			if(g_ctx.mutex)
				SDL_UnlockMutex(g_ctx.mutex);
			SDL_Delay( SDL_DELAY_MILLIS );
			continue;
		}
		if (g_pCurrentPlayer->bCheckVlcState)
		{
			if (now - g_pCurrentPlayer->timeCheckVlcState > 1){
				VLC_CheckState(g_pCurrentPlayer);
				if(g_pCurrentPlayer->UseVlcStats())
					VLC_CheckStateByStats(g_pCurrentPlayer);
			}
		}
		if(g_pCurrentPlayer->bRestartVlc)
		{
			if (now - g_pCurrentPlayer->timeRestartVlc > 15){
				//si tenta di riavviare il play
				g_pCurrentPlayer->RestartMedia();
			}
			SDL_UnlockMutex(g_ctx.mutex);
			//bisogna mostrare lo splash
			SDL_ShowSplash();
			continue;
		}

		mainIndex++;

		g_timeRenderLastFrame = time(NULL);
		if((g_pCurrentPlayer)&&(g_pCurrentPlayer->UseVlcStats()) && (now - g_pCurrentPlayer->timeLastDecodedFrame > MAX_INACTIVITY_BEFORE_SPLASH) ){
			LOG_DEBUG( "SDL_ShowSplash per decodifica bloccata %d", now - g_pCurrentPlayer->timeLastDecodedFrame);
			SDL_UnlockMutex(g_ctx.mutex);
			SDL_ShowSplash();
			continue;
		}

		if(g_ctx.label_surf){
			if(SDL_BlitSurface(g_ctx.label_surf, NULL, g_pScreen, &g_ctx.label_rect) < 0){
				LOG_INFO( "SDL_BlitSurface of overlay text failed: %s", SDL_GetError());
			}
		}




		if (g_config.screenshot != "")
		{
			if (now - g_timeSaveScreenshot > g_config.screenshotFreq){
//				SDL_SaveShot();
				g_pCurrentPlayer->TakeSnapshot();
			}
		}

        SDL_UnlockMutex(g_pCurrentPlayer->mutex);

        SDL_Flip(g_pScreen);


		SDL_Delay(SDL_DELAY_MILLIS);
  
    }

    /*
     * Stop stream and clean up libVLC
     */
	LOG_DEBUG( "CVlcPlayer [0] Shutdown..");
	g_playerList[0].Shutdown();
	if(g_config.bIsRolling){
		LOG_DEBUG( "CVlcPlayer [1] Shutdown..");
		g_playerList[1].Shutdown();
	}
	if(g_pLibvlc){
		LOG_INFO( "libvlc_release..");
		libvlc_release(g_pLibvlc);
	}

    /*
     * Close window and clean up libSDL
     */
	if(g_ctx.mutex){
		LOG_INFO( "SDL_DestroyMutex..");
		SDL_DestroyMutex(g_ctx.mutex);
	}
	if(g_ctx.splash_surf){
		LOG_INFO( "SDL_FreeSurface of splash..");
		SDL_FreeSurface(g_ctx.splash_surf);
	}
	if(g_ctx.label_surf){
		LOG_INFO( "SDL_FreeSurface of label..");
		SDL_FreeSurface(g_ctx.label_surf);
	}

	LOG_INFO( "SDL_Quit..");
    SDL_Quit();
//    SDL_QuitSubSystem(SDL_INIT_VIDEO); 
	LOG_INFO( "TTF_Quit..");
	TTF_Quit();

	if(web_ctx)
	{
		LOG_INFO( "mg_stop..");
		mg_stop(web_ctx);
	}
	LOG_INFO( "loop count: (main= %ld)", mainIndex);
	
	LOG_INFO( "return 0..");
	LOG_STOP();
	return 0;


}

int SDL_main()
{
	g_timeLastInfoCall = time(NULL);


	LOG_INFO( "SDL_Configure..");
	SDL_Configure(g_config.pos_x, g_config.pos_y, g_config.width, g_config.height);

	SDL_InitSplash();
	SDL_InitLogo();

	if(g_config.label_policy != LABEL_POLICY_NONE){
		LOG_INFO( "SDL_InitTextOverlay..");
		SDL_InitTextOverlay();
	}
 
	SDL_ShowSplash();

	LOG_INFO( "VLC_Init..");
	VLC_InitVmem();

	if(g_config.bIsRolling){
		g_rolling_thread = SDL_CreateThread(rolling_thread, NULL);
		if(g_rolling_thread == NULL){
			LOG_ERROR("Unable to create a rolling thread");
		}
	}else{
		g_pCurrentPlayer = &g_playerList[0];
		VLC_StartMedia(g_pCurrentPlayer);
	}

    // Initialize HTTP layer 
    static struct mg_context *web_ctx = web_InitContext();


	g_timeRenderLastFrame = time(NULL);
	g_startTime = time(NULL);
	time_t last_topmost = time(NULL);

	SDL_Event event;
	int action = 0, pause = 0, n = 0;

    /*
     *  Main loop
     */
    while(!g_bExit)
    {
        action = 0;

        /* Keys: enter (fullscreen), space (pause), escape (quit) */
//		LOG_INFO( "wait SDL event..");
        while( SDL_PollEvent( &event ) ) 
        { 
            switch(event.type)
            {
            case SDL_QUIT:
                g_bExit=true;
                break;
            case SDL_KEYDOWN:
                action = event.key.keysym.sym;
                break;
            }
        }
//		LOG_INFO( "got event");
		if(g_bExit)
			break;

        switch(action)
        {
			case SDLK_ESCAPE:
				LOG_INFO( "Ricevuto escape: esco");
				g_bExit=true;
				break;
			case ' ':
				pause = !pause;
				break;
        }

		if(g_bExit)
			break;

		time_t now = time(NULL);
		if (g_config.nDuration > 0)
		{
			if (now - g_startTime > g_config.nDuration){
				//se ha superato la durata impostata
//				LOG_INFO("game over");
				g_bExit=true;
				break;
			}
		}
		if(g_config.bIsSplash)
		{
			//bisogna mostrare lo splash
			SDL_ShowSplash();
			continue;
		}


		if (!g_config.bStandAlone)
		{
			if (now - g_timeLastInfoCall > 60){
				//se non e' standalone e non viene chiamato da + di 1 min...
				g_bExit=true;
				break;
			}
		}

		if((g_config.topmost)&&(now - last_topmost > 60)){
			HWND hWnd   = GetSDLWindow();
			LOG_DEBUG("always on top");
			WINDOWPLACEMENT lpwndpl;
			::GetWindowPlacement(hWnd, &lpwndpl);
			int x, y, w, h;
			x=lpwndpl.rcNormalPosition.left;
			y=lpwndpl.rcNormalPosition.top;
			w=lpwndpl.rcNormalPosition.right-lpwndpl.rcNormalPosition.left;
			h=lpwndpl.rcNormalPosition.bottom-lpwndpl.rcNormalPosition.top;
			if((x !=g_config.pos_x)||(y != g_config.pos_y)||(w != g_config.width)||(h != g_config.height)){
				LOG_WARNING("window position different from expected [x:%d, y:%d][%d x %d] -- expected [x:%d, y:%d][%d x %d]", x, y, w, h, g_config.pos_x, g_config.pos_y, g_config.width, g_config.height);
				SetWindowPos(hWnd, HWND_TOPMOST, g_config.pos_x, g_config.pos_y, g_config.width, g_config.height, 0);
			}else{
				//always on top
				SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE);
			}
			last_topmost = now;
		}

		if(!g_pCurrentPlayer)
		{
			//player non inizializzato: bisogna mostrare lo splash
			SDL_ShowSplash();
			continue;
		}

		SDL_LockMutex(g_ctx.mutex);
		
		if (g_pCurrentPlayer->bCheckVlcState)
		{
			if (now - g_pCurrentPlayer->timeCheckVlcState > 1){
				VLC_CheckState(g_pCurrentPlayer);
				if(g_pCurrentPlayer->UseVlcStats())
					VLC_CheckStateByStats(g_pCurrentPlayer);
			}
		}
		if(g_pCurrentPlayer->bRestartVlc)
		{
			if (now - g_pCurrentPlayer->timeRestartVlc > 15){
				//si tenta di riavviare il play
				g_pCurrentPlayer->RestartMedia();
			}
			//bisogna mostrare lo splash
			SDL_UnlockMutex(g_ctx.mutex);
			SDL_ShowSplash();
			continue;
		}

		mainIndex++;

		if((g_pCurrentPlayer)&&(g_pCurrentPlayer->UseVlcStats()) && (now - g_pCurrentPlayer->timeLastDecodedFrame > MAX_INACTIVITY_BEFORE_SPLASH) ){
			LOG_DEBUG( "SDL_ShowSplash per decodifica bloccata %d", now - g_pCurrentPlayer->timeLastDecodedFrame);
			SDL_UnlockMutex(g_ctx.mutex);
			SDL_ShowSplash();
			continue;
		}


		if(SDL_ShowVideoTexture(g_pCurrentPlayer) == false){
			if(g_ctx.mutex)
				SDL_UnlockMutex(g_ctx.mutex);
			now = time(NULL);
			if (now - g_timeRenderLastFrame > MAX_INACTIVITY_BEFORE_SPLASH){
				LOG_PARANOIC( "GL_ShowSplash per render bloccato %d", now - g_timeRenderLastFrame);
				SDL_ShowSplash();
			}
			SDL_Delay( SDL_DELAY_MILLIS ); 
			continue;
		}

/*
        //Blitting the surface does not prevent it from being locked and
        // written to by another thread, so we use this additional mutex. 
        SDL_LockMutex(g_pCurrentPlayer->mutex);

		if((g_pCurrentPlayer->bRestartVlc)&&(g_ctx.splash_surf)){			
			if(SDL_BlitSurface(g_ctx.splash_surf, NULL, g_pScreen, NULL) < 0)
				LOG_INFO( "SDL_BlitSurface of splash failed: %s", SDL_GetError());
		}else if(g_pCurrentPlayer->packed_surf){
			if(SDL_BlitSurface(g_pCurrentPlayer->packed_surf, &g_pCurrentPlayer->frame_rect, g_pScreen, &g_pCurrentPlayer->displayRect) < 0){
				LOG_INFO( "SDL_BlitSurface of video failed: %s", SDL_GetError());
			}
		}else if(g_pCurrentPlayer->overlay){
			SDL_DisplayYUVOverlay(g_pCurrentPlayer->overlay, &g_pCurrentPlayer->displayRect);
		}
        SDL_UnlockMutex(g_pCurrentPlayer->mutex);
*/
		SDL_UnlockMutex(g_ctx.mutex);



		SDL_ShowLabel();
		SDL_ShowBorder();
		SDL_ShowLogo();





		if (g_config.screenshot != "")
		{
			if (now - g_timeSaveScreenshot > g_config.screenshotFreq){
				SDL_SaveShot();
			}
		}

        SDL_Flip(g_pScreen);


		SDL_Delay(SDL_DELAY_MILLIS);
  
    }

    /*
     * Stop stream and clean up libVLC
     */
	LOG_DEBUG( "CVlcPlayer [0] Shutdown..");
	g_playerList[0].Shutdown();
	if(g_config.bIsRolling){
		LOG_DEBUG( "CVlcPlayer [1] Shutdown..");
		g_playerList[1].Shutdown();
	}
	if(g_pLibvlc){
		LOG_INFO( "libvlc_release..");
		libvlc_release(g_pLibvlc);
	}

    /*
     * Close window and clean up libSDL
     */
	if(g_ctx.mutex){
		LOG_INFO( "SDL_DestroyMutex..");
		SDL_DestroyMutex(g_ctx.mutex);
	}
	if(g_ctx.splash_surf){
		LOG_INFO( "SDL_FreeSurface of splash..");
		SDL_FreeSurface(g_ctx.splash_surf);
	}
	if(g_ctx.label_surf){
		LOG_INFO( "SDL_FreeSurface of label..");
		SDL_FreeSurface(g_ctx.label_surf);
	}

	LOG_INFO( "SDL_Quit..");
    SDL_Quit();
//    SDL_QuitSubSystem(SDL_INIT_VIDEO); 
	LOG_INFO( "TTF_Quit..");
	TTF_Quit();

	if(web_ctx)
	{
		LOG_INFO( "mg_stop..");
		mg_stop(web_ctx);
	}
	LOG_INFO( "loop count: (main= %ld)", mainIndex);
	
	LOG_INFO( "return 0..");
	LOG_STOP();
	return 0;


}

int SDL_GL_main(){
	LOG_INFO( "SDL_GL_Configure..");
	g_timeLastInfoCall = time(NULL);
	if(SDL_GL_Configure(g_config.pos_x, g_config.pos_y, g_config.width, g_config.height) == false)
    {
        return EXIT_FAILURE;
    }

	//Initialize OpenGL
	LOG_INFO( "GL_Init..");
    if( GL_Init() == false )
    {
        return EXIT_FAILURE;
    }

	LOG_INFO( "probe if shader is available");
	g_ctx.useFragmentShader = GL_ShaderAvailable();

	LOG_INFO( "init splash texture..");
	GL_InitSplashTexture();

	if(g_config.label_policy != LABEL_POLICY_NONE){
		LOG_INFO( "init text overlay..");
		GL_InitTextOverlay();
	}
	g_timeSaveScreenshot = time(NULL);

	if(!g_config.logoImgPath.empty()){
		LOG_INFO( "init logo overlay..");
		GL_InitLogoTexture();
	}
	if(!g_config.maskImgPath.empty()){
		LOG_INFO( "init mask overlay..");
		GL_InitMaskTexture();
	}

/*
test pip
g_ctx.pip_x=50;
g_ctx.pip_y=50;
g_ctx.pip_width=50;
g_ctx.pip_height=50;
GL_InitPiPTexture();
*/
	GL_ShowSplash();

	//Initialize VLC
	VLC_InitVmem();


	if(g_config.bIsRolling){
		g_rolling_thread = SDL_CreateThread(rolling_thread, NULL);
		if(g_rolling_thread == NULL){
			LOG_ERROR("Unable to create a rolling thread");
		}
	}else{
		g_pCurrentPlayer = &g_playerList[0];
		VLC_StartMedia(g_pCurrentPlayer);
	}

    // Initialize HTTP layer 
    static struct mg_context *web_ctx = web_InitContext();



	SDL_Event event;
	int action = 0, pause = 0, n = 0;
	time_t now;
	g_timeRenderLastFrame = time(NULL);
	g_startTime = time(NULL);
	time_t last_topmost = time(NULL);
	//Wait for user exit
    while(!g_bExit)
	{
        action = 0;

        /* Keys: enter (fullscreen), space (pause), escape (quit) */
//		LOG_INFO( "wait SDL event..");
        while( SDL_PollEvent( &event ) ) 
        { 
            switch(event.type)
            {
            case SDL_QUIT:
                g_bExit=true;
                break;
            case SDL_KEYDOWN:
                action = event.key.keysym.sym;
                break;
            }
        }
//		LOG_INFO( "got event");
		if(g_bExit)
			break;

        switch(action)
        {
			case SDLK_ESCAPE:
				LOG_INFO( "Ricevuto escape: esco");
				g_bExit=true;
				break;
			case ' ':
				pause = !pause;
				break;
        }

		if(g_bExit)
			break;

		now = time(NULL);
		if (g_config.nDuration > 0)
		{
			if (now - g_startTime > g_config.nDuration){
				//se ha superato la durata impostata
//				LOG_INFO("game over");
				g_bExit=true;
				break;
			}
		}
		if(g_config.bIsSplash)
		{
			//bisogna mostrare solo lo splash
			GL_ShowSplash();
			SDL_Delay( 1000 );
			continue;
		}


		if (!g_config.bStandAlone)
		{
			if (now - g_timeLastInfoCall > 60){
				//se non e' standalone e non viene chiamato da + di 1 min...
				g_bExit=true;
				break;
			}
		}

		if((g_config.topmost)&&(now - last_topmost > 60)){
			HWND hWnd   = GetSDLWindow();
			LOG_DEBUG("always on top");
			WINDOWPLACEMENT lpwndpl;
			::GetWindowPlacement(hWnd, &lpwndpl);
			int x, y, w, h;
			x=lpwndpl.rcNormalPosition.left;
			y=lpwndpl.rcNormalPosition.top;
			w=lpwndpl.rcNormalPosition.right-lpwndpl.rcNormalPosition.left;
			h=lpwndpl.rcNormalPosition.bottom-lpwndpl.rcNormalPosition.top;
			if((x !=g_config.pos_x)||(y != g_config.pos_y)||(w != g_config.width)||(h != g_config.height)){
				LOG_WARNING("window position different from expected [x:%d, y:%d][%d x %d] -- expected [x:%d, y:%d][%d x %d]", x, y, w, h, g_config.pos_x, g_config.pos_y, g_config.width, g_config.height);
				SetWindowPos(hWnd, HWND_TOPMOST, g_config.pos_x, g_config.pos_y, g_config.width, g_config.height, 0);
			}else{
				//always on top
				SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE);
			}
			last_topmost = now;
		}

		if(!g_pCurrentPlayer)
		{
			//player non inizializzato: bisogna mostrare lo splash
			GL_ShowSplash();
			continue;
		}

		if(g_ctx.mutex)
			SDL_LockMutex(g_ctx.mutex);

		if(g_pCurrentPlayer->IsEOF())
		{
			LOG_DEBUG( "Ricevuto un End of File: riavvio subito");
			//si riavvia subito il play
			g_pCurrentPlayer->RestartMedia();
			if(g_ctx.mutex)
				SDL_UnlockMutex(g_ctx.mutex);
			SDL_Delay( SDL_DELAY_MILLIS );
			continue;
		}
		if (g_pCurrentPlayer->bCheckVlcState)
		{
			if (now - g_pCurrentPlayer->timeCheckVlcState > 1){
				VLC_CheckState(g_pCurrentPlayer);
				if(g_pCurrentPlayer->UseVlcStats())
					VLC_CheckStateByStats(g_pCurrentPlayer);
			}
		}
		if(g_pCurrentPlayer->bRestartVlc)
		{
			if (now - g_pCurrentPlayer->timeRestartVlc > 15){
				//si tenta di riavviare il play
				g_pCurrentPlayer->RestartMedia();
			}
			if(g_ctx.mutex)
				SDL_UnlockMutex(g_ctx.mutex);
			//bisogna mostrare lo splash
			GL_ShowSplash();
			SDL_Delay( SDL_DELAY_MILLIS );
			continue;
		}

		mainIndex++;


#ifdef LOG_ALL
	LOG_PARANOIC(  "Main loop %ld", mainIndex);
#endif



		if(GL_LoadVideoTexture(g_pCurrentPlayer) == false){
			if(g_ctx.mutex)
				SDL_UnlockMutex(g_ctx.mutex);
			now = time(NULL);
			if (now - g_timeRenderLastFrame > MAX_INACTIVITY_BEFORE_SPLASH){
//					LOG_DEBUG( "GL_ShowSplash per render bloccato %d", now - g_timeRenderLastFrame);
				GL_ShowSplash();
			}
			SDL_Delay( SDL_DELAY_MILLIS ); 
			continue;
		}





		g_timeRenderLastFrame = time(NULL);

		if((g_pCurrentPlayer)&&(g_pCurrentPlayer->UseVlcStats()) && (now - g_pCurrentPlayer->timeLastDecodedFrame > MAX_INACTIVITY_BEFORE_SPLASH) ){
			if(g_ctx.mutex)
				SDL_UnlockMutex(g_ctx.mutex);

#ifdef LOG_ALL
	LOG_PARANOIC( "GL_ShowSplash per decodifica bloccata %d", now - g_pCurrentPlayer->timeLastDecodedFrame);
#endif
			GL_ShowSplash();
		}else{
			//Clear the screen
			glClear( GL_COLOR_BUFFER_BIT );

			GL_ShowVideoTexture(g_pCurrentPlayer);

			if(g_ctx.mutex)
				SDL_UnlockMutex(g_ctx.mutex);

			GL_ShowMask();

			GL_ShowLabel();

			GL_ShowLogo();

			GL_ShowBorder();

			GL_SaveShot();

			glFlush();

#ifdef LOG_ALL
	LOG_PARANOIC(  "Update screen %ld", mainIndex);
#endif
			//Update screen
			SDL_GL_SwapBuffers();		
		}


		SDL_Delay( SDL_DELAY_MILLIS );

	}//while(!g_bExit)



    /*
     * Stop stream and clean up libVLC
     */
	LOG_DEBUG( "CVlcPlayer [0] Shutdown..");
	g_playerList[0].Shutdown();
	if(g_config.bIsRolling){
		LOG_DEBUG( "CVlcPlayer [1] Shutdown..");
		g_playerList[1].Shutdown();
	}
	if(g_pLibvlc){
		LOG_DEBUG(  "libvlc_release..");
		libvlc_release(g_pLibvlc);
	}



    /*
     * Close window and clean up libSDL
     */
	if(g_ctx.mutex){
		SDL_LockMutex(g_ctx.mutex);
	}
	if(g_ctx.screenshot_surf){
		LOG_DEBUG(  "SDL_FreeSurface of screenshot..");
		SDL_FreeSurface(g_ctx.screenshot_surf);
	}
	if(g_ctx.mutex){
		SDL_UnlockMutex(g_ctx.mutex);
	}

	if(g_ctx.mutex){
		LOG_DEBUG(  "SDL_DestroyMutex..");
		SDL_DestroyMutex(g_ctx.mutex);
	}


	LOG_DEBUG(  "SDL_Quit..");
    SDL_Quit();
//    SDL_QuitSubSystem(SDL_INIT_VIDEO); 
	LOG_DEBUG(  "TTF_Quit..");
	TTF_Quit();

	if(web_ctx)
	{
		LOG_DEBUG(  "mg_stop..");
		mg_stop(web_ctx);
	}

	LOG_DEBUG(  "loop count: (main= %ld; per sec= %.2f)", mainIndex, ((mainIndex * 1.0)/(time(NULL)-g_startTime)));
	
	LOG_DEBUG( "return 0..");
	LOG_STOP();


	return 0;

}

string Encrypt(string input, string key) {
    string output = input;
       
	for(int i=0;i<(input.size());i++){
		if (int (input[i] ^ key[i % (key.size() / sizeof(char))]) > 126)
			output[i] = ((int (input[i]) ^ key[i % (key.size() / sizeof(char))]) - 127) + 33;
		else if (int (input[i] ^ key[i % (key.size() / sizeof(char))]) < 33)
			output[i] = ((int (input[i]) ^ key[i % (key.size() / sizeof(char))]) + 127) - 33;
		else
			output[i] = (int (input[i]) ^ key[i % (key.size() / sizeof(char))]);
	}
    return output;
}
string Decrypt(string input, string key) {
	string output = input;
	for(int i=0;i<(input.size());i++){
		if ((int (input[i] + 127 - 33) ^ key[i % (key.size() / sizeof(char))]) < 126)
			output[i] = (int (input[i] + 127 - 33) ^ key[i % (key.size() / sizeof(char))]);
		else if ((int (input[i] - 127 + 33) ^ key[i % (key.size() / sizeof(char))]) > 33)
			output[i] = (int (input[i] - 127 + 33) ^ key[i % (key.size() / sizeof(char))]);
		else
			output[i] = (int (input[i]) ^ key[i % (key.size() / sizeof(char))]);
	}
    return output;
}


int main( int argc, char *argv[] )
{

	LOG_INFO( "entry program");
	g_startTime = time(NULL);

	// Register the application for restart.
    //
//    HRESULT hr = RegisterApplicationRestart (L"/restarted", 0);
	/* lo salto: non supportato su windows xp
    HRESULT hr = RegisterApplicationRestart (NULL, RESTART_NO_CRASH | RESTART_NO_HANG);
    if (FAILED (hr)) {
        wprintf (L"RegisterApplicationRestart failed with 0x%08X\n", hr);
	}
	*/



	int action = 0, pause = 0, n = 0;

	InitVideoContext(&g_ctx);
	if(argc < 2)
	{
		usage("Usage Information");
		return 4;//EXIT_FAILURE;
	}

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

	g_config.pos_x = CMDLINE_GET_INT( "-x", "40");
	g_config.pos_y = CMDLINE_GET_INT("-y", "40");
	g_config.width = CMDLINE_GET_INT("-w", "352");
	g_config.height = CMDLINE_GET_INT("-h", "288");

	g_config.magnify_rows = CMDLINE_GET_INT("-rows", "1");
	if(g_config.magnify_rows < 1)
		g_config.magnify_rows = 1;
	g_config.magnify_cols = CMDLINE_GET_INT("-cols", "1");
	if(g_config.magnify_cols < 1)
		g_config.magnify_cols = 1;
	g_config.magnify_row = CMDLINE_GET_INT("-row", "0");
	if(g_config.magnify_row < 0)
		g_config.magnify_row = 0;
	if(g_config.magnify_row >= g_config.magnify_rows)
		g_config.magnify_row = g_config.magnify_rows -1;
	g_config.magnify_col = CMDLINE_GET_INT("-col", "0");
	if(g_config.magnify_col < 0)
		g_config.magnify_col = 0;
	if(g_config.magnify_col >= g_config.magnify_cols)
		g_config.magnify_col = g_config.magnify_cols -1;

	double d;
	CMDLINE_GET_STRING( "-zoom_x", "0.0", value);
	try{
		d = atof( value.c_str() );
		if( (d < 0.0)||(d >=100.0 ) )
			g_config.zoom_x = 0.0;
		else
			g_config.zoom_x = d;
	}catch(...){
		g_config.zoom_x = 0.0;
	}
	CMDLINE_GET_STRING("-zoom_y", "0.0", value);
	try{
		d = atof( value.c_str() );
		if( (d < 0.0)||(d >=100.0 ) )
			g_config.zoom_y = 0.0;
		else
			g_config.zoom_y = d;
	}catch(...){
		g_config.zoom_y = 0.0;
	}
	CMDLINE_GET_STRING("-zoom_w", "-1.0", value);
	try{
		d = atof( value.c_str() );
		if( (d <= 0.0)||(d >100.0 ) )
			g_config.zoom_w = -1.0;
		else
			g_config.zoom_w = d;
	}catch(...){
		g_config.zoom_w = -2.0;
	}
	CMDLINE_GET_STRING("-zoom_h", "-1.0", value);
	try{
		d = atof( value.c_str() );
		if( (d <= 0.0)||(d >100.0 ) )
			g_config.zoom_h = -1.0;
		else
			g_config.zoom_h = d;
	}catch(...){
		g_config.zoom_h = -2.0;
	}


	g_config.topmost = (!CMDLINE_HAS_SWITCH("-notop"));
	g_config.borderLess = CMDLINE_HAS_SWITCH("-b");
	CMDLINE_GET_STRING("-c", "", value);
	g_config.sWebAddress = value;
	g_config.nWebPort = CMDLINE_GET_INT("-d", "-1");
	if(CMDLINE_HAS_SWITCH("-f")){
		g_config.fullscreen = true;
		if (!g_config.gui_set) g_config.gui = false;
	}
	CMDLINE_GET_STRING("-g", "", value);
	g_config.sHbAddr = value;
	g_config.nHbPort = CMDLINE_GET_INT("-m", "0");
	CMDLINE_GET_STRING("-i", "", value);
	g_config.sHbMsg = value;
	g_config.tcpServerPort = CMDLINE_GET_INT("-j", "554");
	CMDLINE_GET_STRING("-k", "", value);
	g_config.sJpgUrl = value;
	g_config.nFps = CMDLINE_GET_INT("-fps", "1");
	g_config.bHWaccel = CMDLINE_HAS_SWITCH("-n");
	CMDLINE_GET_STRING("-o", "", value);
	g_config.label1 = value;
	url_decode(g_config.label1);

	CMDLINE_GET_STRING("-a", "", value);
	g_config.videoaddress = value;
	g_config.videoport = CMDLINE_GET_INT("-p", "0");

	g_config.nDuration = CMDLINE_GET_INT("-time", "-1");
	g_config.bLowLatency = CMDLINE_HAS_SWITCH("-lowlat");
	g_config.bStandAlone = CMDLINE_HAS_SWITCH("-sta");
	if(CMDLINE_HAS_SWITCH("-t")){
		CMDLINE_GET_STRING("-t", "", value);
		if (value == std::string("udp")){
			g_config.useTcp = false;
		}else if (value == std::string("tcp")){
			g_config.useTcp = true;
		}else{
			g_config.useTcp = false;
		}
	}
	CMDLINE_GET_STRING("-u", "", value);
	g_config.sRtspUrl = value;
	CMDLINE_GET_STRING("-v", "", value);
	g_config.filename = value;
	url_decode(g_config.filename);

	g_config.bIsSplash = CMDLINE_HAS_SWITCH("-e");
	CMDLINE_GET_STRING("-splashdir", g_config.splashImgDir.c_str(), value);
	g_config.splashImgDir = value;
	CMDLINE_GET_STRING("-s", "", value);
	g_config.splashImgPath = value;
	if(!g_config.splashImgPath.empty())
		g_config.bIsSplash=true;


	CMDLINE_GET_STRING("-cdc", CODEC_UNKNOWN, value);
	g_config.codec = value;

	if(g_config.codec == CODEC_UNKNOWN){
		//se il codec non viene specificato si prova a dedurlo dai parametri passati
		if(!g_config.sRtspUrl.empty())
			g_config.codec = CODEC_GENERIC_RTSP;
		else if(!g_config.sJpgUrl.empty())
			g_config.codec = CODEC_JPEG_URL;
	}



	CMDLINE_GET_STRING("-l", "", value);
	g_config.sLogFile = value;
	g_config.nLogLevel = CMDLINE_GET_INT("-z", "6");
	g_config.nLogMaxFileBytesSize = 5 * 1024 * 1024;
	g_config.nLogMaxNumFiles = 5;


	CMDLINE_GET_STRING("-fontpath", "Calibri.ttf", value);
	g_config.fontpath = value;

	g_config.font = CMDLINE_GET_INT("-font", "2");
	if(g_config.font < 0)
//		g_config.FindProportionalFont();
		g_config.font = FONT_MOLTO_PICCOLO;
	else if(g_config.font > FONT_MOLTO_GRANDE)
		g_config.font = FONT_MOLTO_GRANDE;

	//text color
	CMDLINE_GET_STRING("-lbl_clr", "", value);
	string rgb = value;
	parseRGBA(rgb, g_config.text_color.R, g_config.text_color.G, g_config.text_color.B, g_config.text_color.A);

	//shadow color
	CMDLINE_GET_STRING("-lbl_shdw", "", value);
	rgb = value;
	parseRGBA(rgb, g_config.shadow_color.R, g_config.shadow_color.G, g_config.shadow_color.B, g_config.shadow_color.A);

	//background color
	CMDLINE_GET_STRING("-lbl_bg", "", value);
	rgb = value;
	parseRGBA(rgb, g_config.background_color.R, g_config.background_color.G, g_config.background_color.B, g_config.background_color.A);

	//border color
	CMDLINE_GET_STRING("-b_clr", "0,0,0", value);
	rgb = value;
	parseRGBA(rgb, g_config.border_color.R, g_config.border_color.G, g_config.border_color.B, g_config.border_color.A);

	//border size
	g_config.border_size = CMDLINE_GET_INT("-b_sz", "1");

	g_config.label_policy = CMDLINE_GET_INT("-lbl_pol", "1");
	if(g_config.label_policy < 0)
		g_config.label_policy = LABEL_POLICY_NONE;
	else if(g_config.label_policy > 6)
		g_config.label_policy = LABEL_POLICY_NONE;

	CMDLINE_GET_STRING("-o2", "", value);
	g_config.label2 = value;
	url_decode(g_config.label2);
	if(!g_config.label2.empty()){
		switch(g_config.label_policy)
		{
			case LABEL_POLICY_1ROW_TRANSPARENT:
			case LABEL_POLICY_2ROWS_TRANSPARENT:
				g_config.label_policy=LABEL_POLICY_2ROWS_TRANSPARENT;
				break;
			case LABEL_POLICY_1ROW_WITH_FLOATING_BAND:
			case LABEL_POLICY_1ROW_WITH_BACK:
			case LABEL_POLICY_2ROWS_WITH_BACK:
			case LABEL_POLICY_1ROW_WITH_LOWER_BAND:
				g_config.label_policy=LABEL_POLICY_2ROWS_WITH_BACK;
				break;
		}
	}

	g_config.label_scale = CMDLINE_GET_INT("-lbl_scale", "1");

	//nome del file di screenshot (default: vuoto, non produce screenshot)
	CMDLINE_GET_STRING("-screenshot", "", value);
	g_config.screenshot = value;
	//nome del file di thumbnail (default: vuoto, non produce thumbnail)
	CMDLINE_GET_STRING("-thumb", "", value);
	g_config.thumb = value;

	//frequenza di cattura degli screenshot in secondi  (default: 30)
	g_config.screenshotFreq = CMDLINE_GET_INT("-screenshotfreq", "30");

	//abilitazione traccia audio
	if(CMDLINE_HAS_SWITCH("-audio")){
		g_config.bNoAudio = false;
	}

	g_config.bIsDebug = CMDLINE_HAS_SWITCH("-debug");
	g_config.bIsPlaylist = CMDLINE_HAS_SWITCH("-playlist");
	g_config.bIsRolling = CMDLINE_HAS_SWITCH("-rolling");

	g_config.bShowClock = CMDLINE_HAS_SWITCH("-clock");

	CMDLINE_GET_STRING("-logo", g_config.logoImgPath.c_str(), value);
	g_config.logoImgPath = value;
	g_config.logoPosition = CMDLINE_GET_INT("-logo_pos", "1");
	g_config.bLogoBlink = CMDLINE_HAS_SWITCH("-logo_blink");

	CMDLINE_GET_STRING("-mask", g_config.maskImgPath.c_str(), value);
	g_config.maskImgPath = value;

	if(CMDLINE_HAS_SWITCH("-enable_err") == false){
		//SEM_FAILCRITICALERRORS: The system does not display the critical-error-handler message box
		//SEM_NOGPFAULTERRORBOX: The system does not display the Windows Error Reporting dialog
		SetErrorMode(GetErrorMode() | SEM_NOGPFAULTERRORBOX | SEM_FAILCRITICALERRORS);
	}

	if(CMDLINE_HAS_SWITCH("-?")){
		usage("Usage Information");
		exit(0);
	}


//////////////////////////////////////////////////////
//g_config.width = 40;
//g_config.height = 40;
//solo x test
//////////////////////////////////////////////////////

	if(((int)g_config.sLogFile.size()) > 0)
	{
		std::vector<const char*> logargs;  

		logargs.push_back("--rotating_log=1");
		logargs.push_back("--appname=xviewer");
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
	LOG_NOTICE( "****** start %s ver. %s ****** (built on %s %s) ", VIEWER_AGENT, XVIEWER_VERSION, __DATE__, __TIME__);

	LOG_INFO( "pos_x: %d", g_config.pos_x);
	LOG_INFO( "pos_y: %d", g_config.pos_y);
	LOG_INFO( "width: %d", g_config.width);
	LOG_INFO( "height: %d", g_config.height);
	LOG_INFO( "magnify_rows: %d", g_config.magnify_rows);
	LOG_INFO( "magnify_cols: %d", g_config.magnify_cols);
	LOG_INFO( "magnify_row: %d", g_config.magnify_row);
	LOG_INFO( "magnify_col: %d", g_config.magnify_col);
	LOG_INFO( "zoom_x: %.2f", g_config.zoom_x);
	LOG_INFO( "zoom_y: %.2f", g_config.zoom_y);
	LOG_INFO( "zoom_w: %.2f", g_config.zoom_w);
	LOG_INFO( "zoom_h: %.2f", g_config.zoom_h);
	LOG_INFO( "borderLess: %d", g_config.borderLess);
	LOG_INFO( "NoAudio: %d", g_config.bNoAudio);
	LOG_INFO( "IsSplash: %d", g_config.bIsSplash);
	LOG_INFO( "fullscreen: %d", g_config.fullscreen);
	LOG_INFO( "label1: %s", g_config.label1.c_str());
	LOG_INFO( "label2: %s", g_config.label2.c_str());
	LOG_INFO( "label_policy: %d", g_config.label_policy);
	LOG_INFO( "text_color: %d,%d,%d", g_config.text_color.R, g_config.text_color.G, g_config.text_color.B);
	LOG_INFO( "shadow_color: %d,%d,%d", g_config.shadow_color.R, g_config.shadow_color.G, g_config.shadow_color.B);
	LOG_INFO( "background_color: %d,%d,%d", g_config.background_color.R, g_config.background_color.G, g_config.background_color.B);
	LOG_INFO( "border_color: %d,%d,%d", g_config.border_color.R, g_config.border_color.G, g_config.border_color.B);
	LOG_INFO( "border_size: %d", g_config.border_size);

	LOG_INFO( "codec: %s", g_config.codec.c_str());
	LOG_INFO( "HbAddr: %s", g_config.sHbAddr.c_str());
	LOG_INFO( "HbPort: %d", g_config.nHbPort);
	LOG_INFO( "HbMsg: %s", g_config.sHbMsg.c_str());
	LOG_INFO( "useTcp: %d", g_config.useTcp);
	LOG_INFO( "tcpServerPort: %d", g_config.tcpServerPort);
	LOG_INFO( "JpgUrl: %s", g_config.sJpgUrl.c_str());
	LOG_INFO( "HWaccel: %d", g_config.bHWaccel);
	LOG_INFO( "host: %s", g_config.videoaddress.c_str());
	LOG_INFO( "port: %d", g_config.videoport);
	LOG_INFO( "RtspUrl: %s", g_config.sRtspUrl.c_str());
	LOG_INFO( "filename: %s", g_config.filename.c_str());
	LOG_INFO( "IsPlaylist: %d", g_config.bIsPlaylist);
	LOG_INFO( "IsRolling: %d", g_config.bIsRolling);
	LOG_INFO( "ShowClock: %d", g_config.bShowClock);
	LOG_INFO( "logo: %s", g_config.logoImgPath.c_str());
	LOG_INFO( "mask: %s", g_config.maskImgPath.c_str());

	LOG_INFO( "WebAddress: %s",g_config.sWebAddress.c_str());
	LOG_INFO( "WebPort: %d", g_config.nWebPort);

	LOG_INFO( "LogFile: %s", g_config.sLogFile.c_str());
	LOG_INFO( "LogLevel: %d", g_config.nLogLevel);


    //Initialize SDL
    if( SDL_Init( SDL_INIT_EVERYTHING ) < 0 )
    {
		LOG_CRIT( "Unable to init SDL: %s", SDL_GetError());
        return EXIT_FAILURE;
    }
	SDL_PrintVersions();
	if(TTF_Init()<0) {
		LOG_CRIT( "TTF_Init error: %s", TTF_GetError());
		return EXIT_FAILURE;
	}
	SDL_TTF_PrintVersions();


	bool directRenderingOnWnd = false;
//	directRenderingOnWnd = (((g_config.label1.empty() == true)||(g_config.label_policy == LABEL_POLICY_NONE)) &&
	directRenderingOnWnd = ((g_config.label_policy == LABEL_POLICY_NONE) &&
							(g_config.bIsRolling == false) &&
							(g_config.bShowClock == false) &&
							(g_config.logoImgPath.empty() == true) &&
							(g_config.maskImgPath.empty() == true) &&
							((g_config.magnify_rows == 1)&&(g_config.magnify_cols == 1)) &&
							((g_config.zoom_w <= 0)&&(g_config.zoom_h <= 0)));



	if(directRenderingOnWnd)
		return WND_main();

	if(g_config.bHWaccel)
		return SDL_GL_main();
	return SDL_main();
}
