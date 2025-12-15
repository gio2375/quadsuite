
#pragma once

//#include "stdafx.h"

std::string ip_to_string(long ip)
{
	try{
		char str[20];
		sprintf(str, "%hu.%hu.%hu.%hu", (ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
		return std::string(str);
	}catch(...){return std::string("");}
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
	g_bExit=true;
//	Sleep(300);
	g_bExit=true;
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

//Mongoose ver. 3.7
//static void * web_manager_callback( enum mg_event event, struct mg_connection *conn, const struct mg_request_info *request_info )
static void * web_manager_callback( enum mg_event event, struct mg_connection *conn )
{
	struct mg_request_info *request_info = mg_get_request_info(conn);//Mongoose ver. 3.7

	if((request_info == NULL)||(request_info->request_method == NULL)) return 0;

	std::string method(request_info->request_method);
    if( event == MG_NEW_REQUEST ) 
    {
		LOG_DEBUG( "web_manager_callback [%s] [from %s] - %s - %s", request_info->request_method, ip_to_string(request_info->remote_ip).c_str(), request_info->uri, request_info->query_string);
#ifdef LOG_ALL
		for(int i=0; i<request_info->num_headers; i++){
			if((request_info->http_headers[i].name)&&(request_info->http_headers[i].value))
				LOG_PARANOIC("web_manager_callback header - %s = %s", request_info->http_headers[i].name, request_info->http_headers[i].value);
		}
#endif


		if(!strcmp( request_info->uri, "/exit" ))
		{
			web_manage_exit_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/info" ))
		{
			g_timeLastInfoCall = time(NULL);
			web_manage_info_request(conn, request_info);
		}
		else if(!strcmp( request_info->uri, "/setloglevel" ))
		{
			web_manage_setloglevel_request(conn, request_info);
		}
		else
		{
			return 0; // Let mongoose do its default handling
		}
		return "ok"; // We're done, tell mongoose

	}else{
//		LOG_DEBUG( "web_manager_callback: event [%d]", event);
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
	  LOG_DEBUG( "mongoose option: %s = %s", name, value);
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
/*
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
*/
#endif

//	set_option(ctx, "listening_ports", "localhost:8081"); //NOT OK
//	set_option(ctx, "listening_ports", "127.0.0.1:8081"); //OK
	set_option(options, "enable_directory_listing", "no");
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
	

	LOG_DEBUG( "mg_version:%s", mg_version());
	LOG_INFO( "WebContext inizializzato su %s", bindparam);
	return ctx;
}

