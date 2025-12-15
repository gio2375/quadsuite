// ffviewer.cpp : definisce il punto di ingresso dell'applicazione console.

#pragma once
#include "stdafx.h"





// SDL
#include <SDL.h>
#include <SDL_syswm.h>
#include <SDL_thread.h>

#include "ximage.h"

#include "viewer_config.h"
#include "stringutil.h"
#include "sdl_utils.h"
#include "glsl_utils.h"
#include "webserver.3.7.h"
#include "viewer_common.h"
#include "xml/rapidxml.hpp"
#include "xml/rapidxml_utils.hpp"



static void sigterm_handler(int sig)
{
	LOG_INFO("sigterm_handler [%d]", sig);
	exit(123);
}

void GetApplicationDir()
{
	char* dir;
	dir =new char[1000];
	GetModuleFileName(NULL, dir, 1000);

	if(dir != NULL){
		std::string exepath = dir;
		std::size_t found = exepath.find_last_of("/\\");

		if(found != string::npos){
			g_config.applicationDir = exepath.substr(0, found+1);
		}else{
			g_config.applicationDir = std::string("./");
		}
	}else{
		g_config.applicationDir = std::string("./");
	}
	delete dir;
	dir=NULL;
}
/*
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
//			GL_ChangeTextOverlay(label);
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
    mg_printf(conn, "<version>%s</version>", FFVIEWER_VERSION);
	mg_printf(conn, "<address>%s</address>", g_config.sWebAddress.c_str());
	mg_printf(conn, "<port>%d</port>", g_config.nWebPort);
	mg_printf(conn, "<info>http://%s:%d/info</info>", g_config.sWebAddress.c_str(), g_config.nWebPort);
    mg_printf(conn, "<exit>http://%s:%d/exit</exit>", g_config.sWebAddress.c_str(), g_config.nWebPort);
    mg_printf(conn, "<setlabel>http://%s:%d/setlabel?label=NEWLABEL</setlabel>", g_config.sWebAddress.c_str(), g_config.nWebPort);
	mg_printf(conn, "<codec>%s</codec>", g_config.codec.c_str());
    mg_printf(conn, "<status>%s</status>", g_ffstatus);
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



//Mongoose ver. 3.7
//static void * web_manager_callback( enum mg_event event, struct mg_connection *conn, const struct mg_request_info *request_info )
static void * web_manager_callback( enum mg_event event, struct mg_connection *conn )
{
	struct mg_request_info *request_info = mg_get_request_info(conn);//Mongoose ver. 3.7

	std::string method(request_info->request_method);
    if( event == MG_NEW_REQUEST ) 
    {
//		LOG_INFO( "received call: %s %s", request_info->uri, request_info->query_string );

		if (method == "POST") {
			//reading the post data that comes in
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
*/




static int is_realtime(AVFormatContext *s)
{
	if(   !strcmp(s->iformat->name, "rtp")
		|| !strcmp(s->iformat->name, "rtsp")
		|| !strcmp(s->iformat->name, "sdp"))
		return 1;

	if(s->pb && (   !strncmp(s->filename, "rtp:", 4)
	|| !strncmp(s->filename, "udp:", 4)))
		return 1;
	return 0;
}

BOOL CtrlHandler( DWORD fdwCtrlType ) 
{ 
	switch( fdwCtrlType ) 
	{ 
		// Handle the CTRL-C signal. 
		case CTRL_C_EVENT: 
		LOG_INFO( "Ctrl-C event" );
		return( TRUE );

		// CTRL-CLOSE: confirm that the user wants to exit. 
		case CTRL_CLOSE_EVENT: 
		LOG_INFO( "Ctrl-Close event" );
		return( TRUE ); 

		// Pass other signals to the next handler. 
		case CTRL_BREAK_EVENT: 
		LOG_INFO( "Ctrl-Break event" );
		return FALSE; 

		case CTRL_LOGOFF_EVENT: 
		LOG_INFO( "Ctrl-Logoff event" );
		return FALSE; 

		case CTRL_SHUTDOWN_EVENT: 
		LOG_INFO( "Ctrl-Shutdown event" );
		return FALSE; 

		default: 
		return FALSE; 
	} 
} 

void LoadRolling(){
 	LOG_INFO( "LoadRolling");
	if(g_config.filename.empty()){
		LOG_INFO( "LoadRolling no");
		return;
	}
    
    try
    {
		// Parse the xml into doc 
		rapidxml::file<> xmlFile(g_config.filename.c_str()); // Default template is char
		rapidxml::xml_document<> doc;
		doc.parse<0>(xmlFile.data()); 

		g_ctx.rollinglist.clear();
				
		rapidxml::xml_node<> * root_node;

		// Find our root node
		root_node = doc.first_node("TLCLIST");
		if(root_node)
		{
			bool b_addindex = false;
			rapidxml::xml_attribute<> * addindex = root_node->first_attribute("addindex");
			if(addindex != NULL){
				b_addindex = (std::string(addindex->value()) == std::string("1"));
			}

			// Iterate over the <TLC> nodes
			rapidxml::xml_node<> * tlc_node = root_node->first_node("TLC");
			for ( ; tlc_node; tlc_node = tlc_node->next_sibling())
			{
				ROLLINGITEMSTRUCT roll;
				rapidxml::xml_attribute<> * url = tlc_node->first_attribute("url");
				if(url == NULL){
					continue;
				}
				std::string t_url = std::string(url->value());
				roll.url = t_url;
				url_decode(roll.url);

				rapidxml::xml_attribute<> * c_tel = tlc_node->first_attribute("c_tel");
				std::string t_c_tel = "";
				if(c_tel != NULL){
					t_c_tel = std::string(c_tel->value());
				}
				roll.c_tel = t_c_tel;
				
				rapidxml::xml_attribute<> * t_des = tlc_node->first_attribute("t_des");
				std::string t_t_des = "";
				if(t_des != NULL){
					t_t_des = std::string(t_des->value());
				}
				roll.label = t_t_des;
//				url_decode(roll.label);

				rapidxml::xml_attribute<> * tunnel_url = tlc_node->first_attribute("tunnel_url");
				std::string t_tunnel_url;
				if(tunnel_url != NULL){
					t_tunnel_url = std::string(tunnel_url->value());
					roll.tunnel_url = t_tunnel_url;
				}

				
				rapidxml::xml_attribute<> * duration = tlc_node->first_attribute("duration");
				std::string t_duration = std::string("60");
				if(duration != NULL){
					t_duration = std::string(duration->value());
				}
				try{
					roll.duration = atoi(t_duration.c_str());
				}catch(...){
					roll.duration = 60;
				}

				roll.addindex = b_addindex;

				LOG_DEBUG( "<TLC c_tel='%s' url='%s' duration='%s' t_des='%s' tunnel_url='%s' addindex='%d'>", t_c_tel.c_str(), t_url.c_str(), t_duration.c_str(), t_t_des.c_str(), t_tunnel_url.c_str(), b_addindex);

				g_ctx.rollinglist.push_back(roll);

			}
		}	
		doc.clear();
    }
    catch (const std::runtime_error& e)
    {
 		LOG_ERROR("LoadRolling [%s]. Runtime error: %s", g_config.filename.c_str(), e.what());
		return;
    }
    catch (const rapidxml::parse_error& e)
    {
 		LOG_ERROR("LoadRolling [%s]. Parse error: %s", g_config.filename.c_str(), e.what());
		return;
    }
    catch (const std::exception& e)
    {
 		LOG_ERROR("LoadRolling [%s]. Error: %s", g_config.filename.c_str(), e.what());
		return;
    }
    catch (...)
    {
 		LOG_ERROR("LoadRolling [%s]. An unknown error occurred", g_config.filename.c_str());
		return;
    }
}


static int rolling_thread(void *arg)
{
	LOG_DEBUG("rolling_thread init");
	LoadRolling();

	if(g_ctx.rollinglist.size() <= 0){
		g_pCurrentPlayer = g_playerList[0];
		LOG_DEBUG("rolling_thread skip: none stream to start ");
		g_rolling_thread = NULL;
		return 0;
	}

	if(g_ctx.mutex)
		SDL_LockMutex(g_ctx.mutex);
	g_playerList[0] = new AVVideoPlayer();
	g_playerList[1] = new AVVideoPlayer();


	int rollIndex = 0;
	int n_tlc = g_ctx.rollinglist.size();
	int frontPlayerIndex = 0;
	AVVideoPlayer* frontPlayer = g_playerList[frontPlayerIndex];
	frontPlayer->SetId(0);
	frontPlayer->SetUrl(g_ctx.rollinglist[rollIndex].url);
	frontPlayer->SetLabel(g_ctx.rollinglist[rollIndex].label);
	frontPlayer->SetTunnelUrl(g_ctx.rollinglist[rollIndex].tunnel_url);
	frontPlayer->SetCTel(g_ctx.rollinglist[rollIndex].c_tel);
	frontPlayer->SetRolling(true);
	
	if (!frontPlayer->playMedia(g_ctx.rollinglist[rollIndex].url, g_config.useTcp, g_ctx.sHWaccel, true)) {
		// se fallisce l'avvio del thread di lettura non resta che uscire
		g_config.bIsSplash = true;
		strcpy(g_ffstatus, FF_STATUS_MALFUNCTION);
		g_bExit = true;
		if(g_ctx.mutex)
			SDL_UnlockMutex(g_ctx.mutex);
		g_rolling_thread = NULL;
		return 0;
	}
	if(!g_ctx.rollinglist[rollIndex].label.empty()){
		if(g_ctx.rollinglist[rollIndex].addindex)
			g_config.label1 = CStringUtil::string_format("%d/%d - %s", (rollIndex+1), n_tlc, g_ctx.rollinglist[rollIndex].label.c_str());
		else
			g_config.label1 = g_ctx.rollinglist[rollIndex].label;
	}else
		g_config.label1 = "";
	g_ctx.label_changed = true;
	LOG_INFO("rolling_thread: si avvia il player [%d]: [%d][%s][secs: %d][%s]", frontPlayerIndex, rollIndex, g_ctx.rollinglist[rollIndex].label.c_str(), g_ctx.rollinglist[rollIndex].duration, g_ctx.rollinglist[rollIndex].url.c_str());

	g_pCurrentPlayer = g_playerList[frontPlayerIndex];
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
	AVVideoPlayer* backPlayer = g_playerList[backPlayerIndex];
	int nextRollIndex = rollIndex + 1;
	if(nextRollIndex >= g_ctx.rollinglist.size())
		nextRollIndex = 0;
	backPlayer->SetId(1);
	backPlayer->SetUrl(g_ctx.rollinglist[nextRollIndex].url);
	backPlayer->SetLabel(g_ctx.rollinglist[nextRollIndex].label);
	backPlayer->SetCTel(g_ctx.rollinglist[nextRollIndex].c_tel);
	backPlayer->SetTunnelUrl(g_ctx.rollinglist[nextRollIndex].tunnel_url);
	backPlayer->SetRolling(true);
	LOG_INFO("rolling_thread: si prepara il player [%d]: [%d][%s][secs: %d][%s]", backPlayerIndex, nextRollIndex, g_ctx.rollinglist[nextRollIndex].label.c_str(), g_ctx.rollinglist[nextRollIndex].duration, g_ctx.rollinglist[nextRollIndex].url.c_str());

	time_t now = time(NULL);
	time_t nextChange = now + g_ctx.rollinglist[rollIndex].duration;
	time_t nextStart = nextChange - 5;
    while(!g_bExit)
    {
		if(now > nextStart){
			if((backPlayer)&&(!backPlayer->bIsStarted)){
				LOG_INFO("rolling_thread: si avvia il prossimo player [%d]", backPlayerIndex);
//Sleep(200);
				if (!backPlayer->playMedia(g_ctx.rollinglist[nextRollIndex].url, g_config.useTcp, g_ctx.sHWaccel, true)) {
					// se fallisce l'avvio del thread di lettura non resta che uscire
					strcpy(g_ffstatus, FF_STATUS_MALFUNCTION);
					LOG_ERROR("fallito l'avvio del player [%d] con %s", backPlayerIndex, g_ctx.rollinglist[nextRollIndex].url.c_str());
					g_bExit = true;
					break;
				}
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
//Sleep(200);

			if(g_ctx.mutex)
				SDL_LockMutex(g_ctx.mutex);
			if(!g_ctx.rollinglist[rollIndex].label.empty()){
				if(g_ctx.rollinglist[rollIndex].addindex)
					g_config.label1 = CStringUtil::string_format("%d/%d - %s", (rollIndex+1), n_tlc, g_ctx.rollinglist[rollIndex].label.c_str());
				else
					g_config.label1 = g_ctx.rollinglist[rollIndex].label;
			}else
				g_config.label1 = "";
			g_ctx.label_changed = true;

			g_pCurrentPlayer = g_playerList[frontPlayerIndex];
			if(g_ctx.mutex)
				SDL_UnlockMutex(g_ctx.mutex);

			frontPlayer = g_playerList[frontPlayerIndex];

			backPlayer = g_playerList[backPlayerIndex];


			if((backPlayer->GetUrl() == g_ctx.rollinglist[nextRollIndex].url)&&
			   (backPlayer->GetLabel() == g_ctx.rollinglist[nextRollIndex].label)&&
			   (backPlayer->GetCTel() == g_ctx.rollinglist[nextRollIndex].c_tel)&&
			   (backPlayer->GetTunnelUrl() == g_ctx.rollinglist[nextRollIndex].tunnel_url)){
				   LOG_INFO("rolling_thread: non c'e' bisogno di fermare il player [%d]: stesso flusso", backPlayerIndex);
			}else
			{
				LOG_INFO("rolling_thread: fermo il player [%d]", backPlayerIndex);
				backPlayer->stopMedia();
/*
				Sleep(500);

				delete backPlayer;
				backPlayer = NULL;

				g_playerList[backPlayerIndex] = new AVVideoPlayer();
				backPlayer = g_playerList[backPlayerIndex];
*/

				LOG_INFO("rolling_thread: cambio stream del player [%d]: [%d][%s][secs: %d][%s]", backPlayerIndex, nextRollIndex, g_ctx.rollinglist[nextRollIndex].label.c_str(), g_ctx.rollinglist[nextRollIndex].duration, g_ctx.rollinglist[nextRollIndex].url.c_str());
	//Sleep(200);
//				backPlayer->SetId(backPlayerIndex);
				backPlayer->SetUrl(g_ctx.rollinglist[nextRollIndex].url);
				backPlayer->SetLabel(g_ctx.rollinglist[nextRollIndex].label);
				backPlayer->SetCTel(g_ctx.rollinglist[nextRollIndex].c_tel);
				backPlayer->SetTunnelUrl(g_ctx.rollinglist[nextRollIndex].tunnel_url);
				backPlayer->SetRolling(true);
			}

			nextChange = now + g_ctx.rollinglist[rollIndex].duration;
			nextStart = nextChange - 5;
		}

		SDL_Delay(50);
		now = time(NULL);
	}
	LOG_DEBUG("rolling_thread exit");
	g_rolling_thread = NULL;
	return 0;
}


int GL_main(){
	g_timeLastInfoCall = time(NULL);
	g_ctx.displayRect.x = 0;
	g_ctx.displayRect.y = 0;
	g_ctx.displayRect.w = g_config.width;
	g_ctx.displayRect.h = g_config.height;

	g_ctx.input_url = std::string("");

	if(!g_config.filename.empty()){
		g_ctx.input_url = g_config.filename;
	}else if( (g_config.codec == CODEC_MPEG4_RTSP) ||
		(g_config.codec == CODEC_H264_RTSP) ||
		(g_config.codec == CODEC_H265_RTSP) ||
		(g_config.codec == CODEC_GENERIC_RTSP)){
		g_ctx.input_url = g_config.sRtspUrl;
	}else if(g_config.codec == CODEC_JPEG_URL){
		g_ctx.input_url = g_config.sJpgUrl;
	}else if(g_config.codec == CODEC_MJPEG_RTSP){
		g_ctx.input_url = g_config.sRtspUrl;
	}else if(g_config.codec == CODEC_UDP_MULTICAST){
//		g_ctx.input_url = string("udp://@") + g_config.videoaddress + string(":") + CStringUtil::to_string(g_config.videoport);
		g_ctx.input_url = string("udp://@") + g_config.videoaddress + string(":") + CStringUtil::to_string(g_config.videoport) + string("?pkt_size=1316");
	}else if(g_config.codec == CODEC_RTP_MULTICAST){
		g_ctx.input_url = g_config.sRtspUrl;
	}

	if((!g_config.bIsSplash)&&(g_ctx.input_url.empty())){
		LOG_ERROR( "None input to open");
		usage("None input to open");
        return EXIT_FAILURE;
    }	

	if(GL_Configure(g_config.pos_x, g_config.pos_y, g_config.width, g_config.height) == false)
    {
        return -1;
    }

	if(GL_ShaderAvailable()==false)
		return -1;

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



	if(g_config.bIsRolling){
		g_rolling_thread = SDL_CreateThread(rolling_thread, NULL, NULL);
		if(g_rolling_thread == NULL){
			LOG_ERROR("Unable to create a rolling thread");
		}
	}else if(g_config.bIsSplash){
		strcpy(g_ffstatus, FF_STATUS_IDLE);
	}else{
		g_playerList[0] = new AVVideoPlayer();
		g_pCurrentPlayer = g_playerList[0];
		//start playing the video
		if (!g_pCurrentPlayer->playMedia(g_ctx.input_url, g_config.useTcp, g_ctx.sHWaccel)) {
			// se fallisce l'avvio del thread di lettura non resta che uscire
			g_config.bIsSplash = true;
			strcpy(g_ffstatus, FF_STATUS_MALFUNCTION);
			g_bExit = true;
		}else
			strcpy(g_ffstatus, FF_STATUS_ACTIVE);
	}



	SDL_Event event;
	int action = 0, pause = 0, n = 0;
	time_t now;
	g_timeRenderLastFrame = time(NULL);
	time_t last_topmost = time(NULL);
	g_startTime = time(NULL);
	Uint32 delay = (1000.0/g_ctx.frame_rate  - 0.0);
	SYSTEMTIME T0, T1, T2, T3;
	Uint32 current_delay;
//	delay = (1000.0/g_ctx.frame_rate  - 10.0);
//	delay = (1000.0/g_ctx.frame_rate  - 20.0);
//	delay=5;
	//Wait for user exit
	GetSystemTime(&T0);
	int time_to_wait = -1;
    while(!g_bExit)
	{
		GetSystemTime(&T1);
        action = 0;

        /* Keys: enter (fullscreen), space (pause), escape (quit) */
//		LOG_INFO( "wait SDL event..");
        while( SDL_PollEvent( &event ) ) 
        { 
            switch(event.type)
            {
            case SDL_QUIT:
				LOG_ERROR("Ricevuto SDL_QUIT: esco");
                g_bExit=true;
                break;
            case SDL_KEYDOWN:
                action = event.key.keysym.sym;
				switch(action)
				{
					case SDLK_ESCAPE:
						LOG_INFO("Ricevuto escape: esco");
						g_bExit=true;
						break;
					case ' ':
						pause = !pause;
						break;
				}                
				break;
            }
        }
		if(g_bExit)
			break;

//GL_ShowSplash(); SDL_Delay( 300 ); continue;

		if((g_config.bIsSplash)||(!g_pCurrentPlayer))
		{
			//bisogna mostrare solo lo splash
			GL_ShowSplash();
			SDL_Delay( 1000 );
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
		if (g_config.nDuration > 0)
		{
			if (now - g_startTime > g_config.nDuration){
				//se ha superato la durata impostata
				LOG_DEBUG("game over");
				g_bExit=true;
				break;
			}
		}
		if((g_config.topmost)&&(now - last_topmost > 60)){
			HWND hWnd   = GetSDLWindow();
			//always on top
			LOG_DEBUG("always on top");
			SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE);
			last_topmost = now;
		}

/*
		if((g_iDisplayedFrames == g_iDecodedFrames)&&(now - g_timeDecodedLastFrame > 5)){
			strcpy(g_ffstatus, FF_STATUS_MALFUNCTION);

			GL_ShowSplash();
			SDL_Delay(delay);
			continue;
		}
*/
		mainIndex++;


//SDL_GL_SwapBuffers(); SDL_Delay( 100 ); continue;
//SDL_Delay( 20 ); continue;
#ifdef LOG_ALL
//	LOG_PARANOIC(  "Main loop %ld", mainIndex);
#endif

//		glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
//		glClear(GL_COLOR_BUFFER_BIT);


		if(g_ctx.mutex)
			SDL_LockMutex(g_ctx.mutex);


       // Get the current video texture and bind it
		time_to_wait = g_pCurrentPlayer->drawOnOpenglTexture();
//		time_to_wait = g_pCurrentPlayer->drawOnSDLTexture();
//		time_to_wait = 40;

		GetSystemTime(&T2);

		if(g_ctx.mutex)
			SDL_UnlockMutex(g_ctx.mutex);

		if(time_to_wait <= 0){
			now = time(NULL);
			if (now - g_timeRenderLastFrame > MAX_INACTIVITY_BEFORE_SPLASH){
#ifdef LOG_ALL
				LOG_PARANOIC( "GL_ShowSplash per render bloccato %d", now - g_timeRenderLastFrame);
#endif
				strcpy(g_ffstatus, FF_STATUS_MALFUNCTION);
				GL_ShowSplash();

			}
			SDL_Delay( SDL_DELAY_MILLIS ); 
/*
			// Clear the screen
			glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT);
			SDL_GL_SwapWindow(g_pWindow);
*/
			continue;
		}

		g_timeRenderLastFrame = time(NULL);
		strcpy(g_ffstatus, FF_STATUS_ACTIVE);

		GL_ShowMask();

		GL_ShowLabel();

		GL_ShowLogo();

		GL_ShowBorder();

//		GL_ShowAnimation();

		GL_SaveShot();

		//Update screen
		if(g_pWindow)
			SDL_GL_SwapWindow(g_pWindow);
/*
		if(g_pRenderer)
			SDL_RenderPresent(g_pRenderer);
*/

		GetSystemTime(&T3);
//		current_delay =  systime_diff(T0, T3) - systime_diff(T1, T2);
		current_delay =  systime_diff(T0, T3);

		time_to_wait -= current_delay;
//		time_to_wait -= (current_delay<=0)?1:current_delay;

		if(time_to_wait > 1000 ){
#ifdef LOG_ALL
		LOG_PARANOIC(  "Now wait %d millis.. [time_to_wait: %d  troppo alto]", 100, time_to_wait);
#endif
			SDL_Delay( 100 );
		}else if(time_to_wait > 0 ){
#ifdef LOG_ALL
		LOG_PARANOIC(  "Now wait %d millis.. [time_to_wait: %d][total delay: %d][blit delay: %d]", time_to_wait, time_to_wait+current_delay, current_delay, systime_diff(T1, T2));
#endif
			SDL_Delay( time_to_wait);
//			usleep(2000);
		}
		GetSystemTime(&T0);

	}//while(!g_bExit)


	if(g_playerList[0])
		g_playerList[0]->stopMedia();
	if(g_playerList[1])
		g_playerList[1]->stopMedia();

	SDL_Delay( 100 );


    /*
     * Close window and clean up libSDL
     */
	if(g_ctx.screenshot_surf){
		LOG_DEBUG(  "SDL_FreeSurface of screenshot..");
		SDL_FreeSurface(g_ctx.screenshot_surf);
	}

	FreeVideoTexture(&g_ctx.label);
	FreeVideoTexture(&g_ctx.mask);
	FreeVideoTexture(&g_ctx.logo);
	FreeVideoTexture(&g_ctx.splash);

	if(g_ctx.y_texture){
		LOG_DEBUG("deleting y texture [%d]..", g_ctx.y_texture);
		glDeleteTextures(1, &g_ctx.y_texture);
		g_ctx.y_texture=0;
	}
	if(g_ctx.u_texture){
		LOG_DEBUG("deleting u texture [%d]..", g_ctx.u_texture);
		glDeleteTextures(1, &g_ctx.u_texture);
		g_ctx.u_texture=0;
	}
	if(g_ctx.v_texture){
		LOG_DEBUG("deleting v texture [%d]..", g_ctx.v_texture);
		glDeleteTextures(1, &g_ctx.v_texture);
		g_ctx.v_texture=0;
	}
	if(g_ctx.uv_texture){
		LOG_DEBUG("deleting uv texture [%d]..", g_ctx.uv_texture);
		glDeleteTextures(1, &g_ctx.uv_texture);
		g_ctx.uv_texture=0;
	}
	if(g_ctx.mutex){
		LOG_DEBUG( "SDL_DestroyMutex..");
		SDL_DestroyMutex(g_ctx.mutex);
	}


	LOG_DEBUG(  "SDL_Quit..");
    SDL_Quit();
//    SDL_QuitSubSystem(SDL_INIT_VIDEO); 
	LOG_DEBUG(  "TTF_Quit..");
	TTF_Quit();


	LOG_VERBOSE(  "loop count: (main= %ld; per sec= %.2f)(callback= %ld)", mainIndex, ((mainIndex * 1.0)/(time(NULL)-g_startTime)), callbackIndex);
	

	return 0;
}

int SDL_main()
{
	g_ctx.input_url = std::string("");

	if(!g_config.filename.empty()){
		g_ctx.input_url = g_config.filename;
	}else if( (g_config.codec == CODEC_MPEG4_RTSP) ||
		(g_config.codec == CODEC_H264_RTSP) ||
		(g_config.codec == CODEC_H265_RTSP) ||
		(g_config.codec == CODEC_GENERIC_RTSP)){
		g_ctx.input_url = g_config.sRtspUrl;
	}else if(g_config.codec == CODEC_JPEG_URL){
		g_ctx.input_url = g_config.sJpgUrl;
	}else if(g_config.codec == CODEC_MJPEG_RTSP){
		g_ctx.input_url = g_config.sRtspUrl;
	}else if(g_config.codec == CODEC_UDP_MULTICAST){
//		g_ctx.input_url = string("udp://@") + g_config.videoaddress + string(":") + CStringUtil::to_string(g_config.videoport);
		g_ctx.input_url = string("udp://@") + g_config.videoaddress + string(":") + CStringUtil::to_string(g_config.videoport) + string("?pkt_size=1316");
	}else if(g_config.codec == CODEC_RTP_MULTICAST){
		g_ctx.input_url = g_config.sRtspUrl;
	}
	if((!g_config.bIsSplash)&&(g_ctx.input_url.empty())){
		LOG_ERROR( "None input to open");
		usage("None input to open");
        return EXIT_FAILURE;
    }
	
	g_timeLastInfoCall = time(NULL);
	g_ctx.displayRect.x = 0;
	g_ctx.displayRect.y = 0;
	g_ctx.displayRect.w = g_config.width;
	g_ctx.displayRect.h = g_config.height;


	SDL_Configure(g_config.pos_x, g_config.pos_y, g_config.width, g_config.height);

	SDL_InitSplash();
	SDL_InitTextOverlay();
	SDL_InitLogoTexture();
	SDL_InitMaskTexture();

	SDL_ShowSplash();




	if(g_config.bIsRolling){
		g_rolling_thread = SDL_CreateThread(rolling_thread, NULL, NULL);
		if(g_rolling_thread == NULL){
			LOG_ERROR("Unable to create a rolling thread");
		}
	}else if(g_config.bIsSplash){
		strcpy(g_ffstatus, FF_STATUS_IDLE);
	}else{
		g_playerList[0] = new AVVideoPlayer();
		g_pCurrentPlayer = g_playerList[0];
		//start playing the video
/*
//		input_url = "D:\\NotiziariTV\\Video\\A04 km. 126,0 Fiorenza itinere ovest.mov";
//		input_url = "D:\\NotiziariTV\\Video\\notiziario 2015-07-07 ore 17.12.Canale5.avi";
//		input_url = "D:\\NotiziariTV\\Video\\notiziario 2015-07-24 ore 12.26.La7.mxf";
//		input_url = "rtsp://100.43.37.76/t28010205.sdp";
		input_url = "rtsp://SS2901001/T29010583.sdp";
		input_url = "rtsp://SS2901002/T29010700.sdp";
		input_url = "rtsp://SS0603001/cd06031000.sdp";

		input_url = "rtsp://SS2901002/T29010723.sdp";
		input_url = "rtsp://SS0604600/cd06046002.sdp";
		input_url = "rtsp://SS2901002/T29010702.sdp";
		input_url = "rtsp://SS2901002/T30010011a.sdp";
		input_url = "rtsp://SS2901001/T29010733.sdp";
		input_url = "rtsp://SS2901002/T29010713.sdp";
		input_url = "rtsp://SS2901002/T29010720.sdp";
		input_url = "rtsp://SS5201001/t28010211.sdp";
		input_url = "rtsp://SS2901002/T29010130.sdp";
		input_url = "rtsp://SS2901002/T29010310.sdp";
//		input_url = "rtsp://SS2901001/T29010321.sdp";
		input_url = "rtsp://SS2901002/T29010622.sdp"; //manca il size nel flusso
		input_url = "rtsp://ss0604009/t0604109.sdp";
		input_url = "rtsp://SS0604042/t06042120.sdp";
		input_url = "rtsp://10.196.17.12/stream2_v";
		input_url = "rtsp://SS0603002/cd060314529.sdp";
		input_url = "rtsp://SS0605DG02/cd06054610.sdp";
		input_url = "rtsp://SS0605DG02/cd06054610.sdp";
		input_url = "rtsp://SS0604DG04/cd06040219.sdp";
*/

		if (!g_pCurrentPlayer->playMedia(g_ctx.input_url, g_config.useTcp, g_ctx.sHWaccel)) {
			// se fallisce l'avvio del thread di lettura non resta che uscire
			g_config.bIsSplash = true;
			strcpy(g_ffstatus, FF_STATUS_MALFUNCTION);
			g_bExit = true;
		}else
			strcpy(g_ffstatus, FF_STATUS_ACTIVE);
	}


	int action = 0, pause = 0, n = 0;
	SDL_Event event;
	Uint32 delay = (1000.0/g_ctx.frame_rate  - 0.0);
	SYSTEMTIME T0, T1, T2, T3;
	Uint32 current_delay;
//	delay = (1000.0/g_ctx.frame_rate  - 10.0);
//	delay = (1000.0/g_ctx.frame_rate  - 20.0);
//	delay=5;
	//Wait for user exit
	int time_to_wait = -1;

	g_startTime = time(NULL);
	GetSystemTime(&T0);
	time_t last_topmost = time(NULL);
    while(!g_bExit)
    {
		GetSystemTime(&T1);
        action = 0;
        /* Keys: enter (fullscreen), space (pause), escape (quit) */
        while( SDL_PollEvent( &event ) ) 
        { 
            switch(event.type)
            {
            case SDL_QUIT:
                g_bExit=true;
                break;
            case SDL_KEYDOWN:
                action = event.key.keysym.sym;
				switch(action)
				{
					case SDLK_ESCAPE:
						LOG_INFO("Ricevuto escape: esco");
						g_bExit=true;
						break;
					case ' ':
						pause = !pause;
						break;
				}                
				break;
            }
        }
		if(g_bExit){
			LOG_DEBUG("need exit");
			break;
		}
//SDL_Delay( 300 ); continue;

		time_t now = time(NULL);

		if (!g_config.bStandAlone)
		{
			if (now - g_timeLastInfoCall > 60){
				//se non e' standalone e non viene chiamato da + di 1 min...
				LOG_DEBUG("game over");
				g_bExit=true;
				break;
			}
		}
		if (g_config.nDuration > 0)
		{
			if (now - g_startTime > g_config.nDuration){
				//se ha superato la durata impostata
				LOG_DEBUG("game over");
				g_bExit=true;
				break;
			}
		}
		if((g_config.topmost)&&(now - last_topmost > 60)){
			HWND hWnd   = GetSDLWindow();
			//always on top
			LOG_DEBUG("always on top");
			SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE);
			last_topmost = now;
		}


		if((g_config.bIsSplash)||(!g_pCurrentPlayer))
		{
			//bisogna mostrare lo splash
			SDL_ShowSplash();
			SDL_Delay(200);
			continue;
		}

		if(g_ctx.mutex)
			SDL_LockMutex(g_ctx.mutex);

		if(g_pCurrentPlayer){
			time_to_wait = g_pCurrentPlayer->drawOnSDL();
//			time_to_wait = g_pCurrentPlayer->drawOnSDLTexture();
		}
		GetSystemTime(&T2);

		if(g_ctx.mutex)
			SDL_UnlockMutex(g_ctx.mutex);

		if(time_to_wait <= 0){
			now = time(NULL);
			if (now - g_timeRenderLastFrame > MAX_INACTIVITY_BEFORE_SPLASH){
#ifdef LOG_ALL
				LOG_PARANOIC( "SDL_ShowSplash per render bloccato %d", now - g_timeRenderLastFrame);
#endif
				strcpy(g_ffstatus, FF_STATUS_MALFUNCTION);
				SDL_ShowSplash();

			}
			SDL_Delay( SDL_DELAY_MILLIS ); 
			continue;
		}


		g_timeRenderLastFrame = time(NULL);
		strcpy(g_ffstatus, FF_STATUS_ACTIVE);

		SDL_ShowMask();

		SDL_ShowLabel();

		SDL_ShowLogo();

		SDL_ShowBorder();

		SDL_SaveShot();

//		SDL_UpdateWindowSurface(g_pWindow);
		if(g_pRenderer)
			SDL_RenderPresent(g_pRenderer);

		GetSystemTime(&T3);

		current_delay =  systime_diff(T0, T3);

		time_to_wait -= current_delay;

		if(time_to_wait > 1000 ){
#ifdef LOG_ALL
		LOG_PARANOIC(  "Now wait %d millis.. [time_to_wait: %d  troppo alto]", 100, time_to_wait);
#endif
			SDL_Delay( 100 );
		}else if(time_to_wait > 0 ){
#ifdef LOG_ALL
		LOG_PARANOIC(  "Now wait %d millis.. [time_to_wait: %d][total delay: %d][blit delay: %d]", time_to_wait, time_to_wait+current_delay, current_delay, systime_diff(T1, T2));
#endif
			SDL_Delay( time_to_wait);
//			usleep(2000);
		}
		GetSystemTime(&T0);
	}
	
	if(g_playerList[0])
		g_playerList[0]->stopMedia();
	if(g_playerList[1])
		g_playerList[1]->stopMedia();

	//attesa dell'altro thread
	SDL_Delay(200);

	SDL_Release();


    return 0;
}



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

	InitVideoContext(&g_ctx);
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
	g_config.bIsSplash = CMDLINE_HAS_SWITCH("-e");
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

	CMDLINE_GET_STRING("-hwaccel", "auto", value);
	if(g_config.bHWaccel)
		g_ctx.sHWaccel = value;
	else
		g_ctx.sHWaccel = "none";

	CMDLINE_GET_STRING("-render", "sdl", value);
	g_ctx.sRender = value;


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
//			usage("wrong transport protocol parameter");
//			exit(-1);
		}
	}
	CMDLINE_GET_STRING("-u", "", value);
	g_config.sRtspUrl = value;
	CMDLINE_GET_STRING("-v", "", value);
	g_config.filename = value;
	url_decode(g_config.filename);

	CMDLINE_GET_STRING("-splashdir", g_config.splashImgDir.c_str(), value);
	g_config.splashImgDir = value;


	CMDLINE_GET_STRING("-cdc", CODEC_UNKNOWN, value);
	g_config.codec = value;

	if(g_config.codec == CODEC_UNKNOWN){
		//se il codec non viene specificato si prova a dedurlo dai parametri passati
		if(!g_config.sRtspUrl.empty())
			g_config.codec = CODEC_GENERIC_RTSP;
		else if(!g_config.sJpgUrl.empty())
			g_config.codec = CODEC_JPEG_URL;
	}

	CMDLINE_GET_STRING("-s", "", value);
	g_config.playinfo = value;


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
//	parseRGB(rgb, g_config.text_color.R, g_config.text_color.G, g_config.text_color.B);
	parseRGBA(rgb, g_config.text_color.R, g_config.text_color.G, g_config.text_color.B, g_config.text_color.A);

	//shadow color
	CMDLINE_GET_STRING("-lbl_shdw", "", value);
	rgb = value;
//	parseRGB(rgb, g_config.shadow_color.R, g_config.shadow_color.G, g_config.shadow_color.B);
	parseRGBA(rgb, g_config.shadow_color.R, g_config.shadow_color.G, g_config.shadow_color.B, g_config.shadow_color.A);

	//background color
	CMDLINE_GET_STRING("-lbl_bg", "", value);
	rgb = value;
//	parseRGB(rgb, g_config.background_color.R, g_config.background_color.G, g_config.background_color.B);
	parseRGBA(rgb, g_config.background_color.R, g_config.background_color.G, g_config.background_color.B, g_config.background_color.A);

	//border color
	CMDLINE_GET_STRING("-b_clr", "0,0,0", value);
	rgb = value;
//	parseRGB(rgb, g_config.border_color.R, g_config.border_color.G, g_config.border_color.B);
	parseRGBA(rgb, g_config.border_color.R, g_config.border_color.G, g_config.border_color.B, g_config.border_color.A);

	//border size
	g_config.border_size = CMDLINE_GET_INT("-b_sz", "1");

	g_config.label_policy = CMDLINE_GET_INT("-lbl_pol", "3");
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

	g_config.bIsRolling = CMDLINE_HAS_SWITCH("-rolling");

	CMDLINE_GET_STRING("-logo", g_config.logoImgPath.c_str(), value);
	g_config.logoImgPath = value;
	g_config.logoPosition = CMDLINE_GET_INT("-logo_pos", "1");
	g_config.bLogoBlink = CMDLINE_HAS_SWITCH("-logo_blink");

	CMDLINE_GET_STRING("-mask", g_config.maskImgPath.c_str(), value);
	g_config.maskImgPath = value;

	g_config.bIsDebug = CMDLINE_HAS_SWITCH("-debug");

	if(CMDLINE_HAS_SWITCH("-enable_err") == false){
		//SEM_FAILCRITICALERRORS: The system does not display the critical-error-handler message box
		//SEM_NOGPFAULTERRORBOX: The system does not display the Windows Error Reporting dialog
		SetErrorMode(GetErrorMode() | SEM_NOGPFAULTERRORBOX | SEM_FAILCRITICALERRORS);
	}

	if(CMDLINE_HAS_SWITCH("-?")){
		usage("Usage Information");
		exit(0);
	}

	if(((int)g_config.sLogFile.size()) > 0)
	{
		std::vector<const char*> logargs;  

		logargs.push_back("--rotating_log=1");
		logargs.push_back("--appname=ffviewer");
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
	LOG_NOTICE( "*********************************** start %s ver. %s *********************************** (built on %s %s) ", VIEWER_AGENT, FFVIEWER_VERSION, __DATE__, __TIME__);
	LOG_TRACE( "%s", cmdline.c_str());

	LOG_DEBUG( "pos_x: %d", g_config.pos_x);
	LOG_DEBUG( "pos_y: %d", g_config.pos_y);
	LOG_DEBUG( "width: %d", g_config.width);
	LOG_DEBUG( "height: %d", g_config.height);
	LOG_DEBUG( "magnify_rows: %d", g_config.magnify_rows);
	LOG_DEBUG( "magnify_cols: %d", g_config.magnify_cols);
	LOG_DEBUG( "magnify_row: %d", g_config.magnify_row);
	LOG_DEBUG( "magnify_col: %d", g_config.magnify_col);
	LOG_DEBUG( "zoom_x: %.2f", g_config.zoom_x);
	LOG_DEBUG( "zoom_y: %.2f", g_config.zoom_y);
	LOG_DEBUG( "zoom_w: %.2f", g_config.zoom_w);
	LOG_DEBUG( "zoom_h: %.2f", g_config.zoom_h);
	LOG_DEBUG( "borderLess: %d", g_config.borderLess);
	LOG_DEBUG( "NoAudio: %d", g_config.bNoAudio);
	LOG_DEBUG( "IsSplash: %d", g_config.bIsSplash);
	LOG_DEBUG( "fullscreen: %d", g_config.fullscreen);
	LOG_DEBUG( "label1: %s", g_config.label1.c_str());
	LOG_DEBUG( "label_policy: %d", g_config.label_policy);
	LOG_DEBUG( "font: %s (size %d)", g_config.fontpath.c_str(), g_config.font);
	
	LOG_DEBUG( "text_color: %d,%d,%d,%d", g_config.text_color.R, g_config.text_color.G, g_config.text_color.B, g_config.text_color.A);
	LOG_DEBUG( "shadow_color: %d,%d,%d,%d", g_config.shadow_color.R, g_config.shadow_color.G, g_config.shadow_color.B, g_config.shadow_color.A);
	LOG_DEBUG( "background_color: %d,%d,%d,%d", g_config.background_color.R, g_config.background_color.G, g_config.background_color.B, g_config.background_color.A);
	LOG_DEBUG( "border_color: %d,%d,%d,%d", g_config.border_color.R, g_config.border_color.G, g_config.border_color.B, g_config.border_color.A);
	LOG_DEBUG( "border_size: %d", g_config.border_size);

	LOG_DEBUG( "IsRolling: %d", g_config.bIsRolling);
	LOG_DEBUG( "codec: %s", g_config.codec.c_str());
	LOG_DEBUG( "HbAddr: %s", g_config.sHbAddr.c_str());
	LOG_DEBUG( "HbPort: %d", g_config.nHbPort);
	LOG_DEBUG( "HbMsg: %s", g_config.sHbMsg.c_str());
	LOG_DEBUG( "useTcp: %d", g_config.useTcp);
	LOG_DEBUG( "tcpServerPort: %d", g_config.tcpServerPort);
	LOG_DEBUG( "JpgUrl: %s", g_config.sJpgUrl.c_str());
	LOG_DEBUG( "HWaccel: %d", g_config.bHWaccel);
	LOG_DEBUG( "HWaccel method: %s", g_ctx.sHWaccel.c_str());	
	LOG_DEBUG( "render: %s", g_ctx.sRender.c_str());	
	LOG_DEBUG( "host: %s", g_config.videoaddress.c_str());
	LOG_DEBUG( "port: %d", g_config.videoport);
	LOG_DEBUG( "RtspUrl: %s", g_config.sRtspUrl.c_str());
	LOG_DEBUG( "filename: %s", g_config.filename.c_str());
	LOG_DEBUG( "screenshot: %s", g_config.screenshot.c_str());
	LOG_DEBUG( "thumb: %s", g_config.thumb.c_str());
	LOG_DEBUG( "screenshot freq: %d sec", g_config.screenshotFreq);
	LOG_DEBUG( "logo: %s", g_config.logoImgPath.c_str());
	LOG_DEBUG( "logo_pos: %d", g_config.logoPosition);
	LOG_DEBUG( "logo_blink: %d", g_config.bLogoBlink);
	LOG_DEBUG( "mask: %s", g_config.maskImgPath.c_str());

	LOG_DEBUG( "WebAddress: %s",g_config.sWebAddress.c_str());
	LOG_DEBUG( "WebPort: %d", g_config.nWebPort);

	LOG_DEBUG( "LogFile: %s", g_config.sLogFile.c_str());
	LOG_DEBUG( "LogLevel: %d", g_config.nLogLevel);

/*
//	if(SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE))
	if(SetProcessDPIAware()){
		LOG_DEBUG( "SetProcessDPIAware ok");
	}else{
		LOG_ERROR( "SetProcessDPIAware failed");
	}
*/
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


	g_ctx.displayRect.x = 0;
	g_ctx.displayRect.y = 0;
	g_ctx.displayRect.w = g_config.width;
	g_ctx.displayRect.h = g_config.height;
/*
	struct sigaction sigIntHandler;
	sigIntHandler.sa_handler = sigterm_handler;
	sigemptyset(&sigIntHandler.sa_mask);
	sigIntHandler.sa_flags = 0;
	sigaction(SIGINT, &sigIntHandler, NULL);


	if( ! SetConsoleCtrlHandler( (PHANDLER_ROUTINE) CtrlHandler, TRUE ))
		LOG_INFO("SetConsoleCtrlHandler failed");

*/
	signal(SIGINT , sigterm_handler); // Interrupt (ANSI).    
	signal(SIGTERM, sigterm_handler); // Termination (ANSI).  

	// Initialize HTTP layer 
	static struct mg_context *web_ctx = web_InitContext();
/*
	if(g_ctx.web_ctx == NULL){
		LOG_ERROR("I can't serve the stream: exit");
        return -1;
    }
*/
	if(g_ctx.sRender == "auto"){
		g_ctx.sRender = (g_config.bHWaccel)?"gl":"sdl";
	}

	int ret=0;
	if(g_ctx.sRender == "gl"){
//	if(g_config.bHWaccel){
		ret = GL_main();
		if(ret<0)
			ret = SDL_main();
	}else
		ret = SDL_main();

	if(web_ctx)
	{
		LOG_DEBUG( "mg_stop..");
		mg_stop(web_ctx);
	}

	Sleep(200);
	LOG_INFO( "exit with code %d..", ret);
	LOG_STOP();

	return ret;
}






