#ifndef COMMON_UTILS_H
#define COMMON_UTILS_H

#include "VlcPlayer.h"

SDL_Surface *g_pScreen = NULL;

libvlc_instance_t * g_pLibvlc = NULL;

CVlcPlayer* g_pCurrentPlayer = NULL;
//CVlcPlayer g_player1;
//CVlcPlayer g_player2;
CVlcPlayer g_playerList[2];

//l'unica e globale configurazione del viewer
CViewerConfig g_config;

SDL_Thread      *g_rolling_thread = NULL;

long mainIndex=0;
//long callbackIndex=0;
//bool g_bRestartVlc = false;
bool g_bExit = false;
//bool g_bUseVlcStats = false;
//long g_iDecodedFrames=0;
//time_t g_timeLastDecodedFrame;
//time_t g_timeCheckVlcStatistics;
//int g_nCountMalfunctions = 0;
//int g_nMaxMalfunctions = 10;
//time_t g_timeLastMalfunction = 0;

//time_t g_timeRestartVlc;
//bool g_bCheckVlcState = true;
//int g_iVlcPlayerState=libvlc_NothingSpecial;
//time_t g_timeCheckVlcState;
VIDEO_CONTEXT g_ctx;

time_t g_startTime;

time_t g_timeRenderLastFrame;
time_t g_timeSaveScreenshot;

time_t g_timeLastInfoCall = 0;

void InitVideoContext(VIDEO_CONTEXT* pCtx)
{
	pCtx->mutex = NULL;
	pCtx->rgb_texture=0;
	pCtx->y_texture=0;
	pCtx->u_texture=0;
	pCtx->v_texture=0;
	pCtx->cbcr_texture=0;
	pCtx->splash_texture=0;
	pCtx->splash_surf=NULL;
	pCtx->splash_width=0;
	pCtx->splash_height=0;
	pCtx->label_texture=0;
	pCtx->label_changed=false;
	pCtx->label_surf = NULL;
	pCtx->label_x=0;
	pCtx->label_y=0;
	pCtx->label_width=0;
	pCtx->label_height=0;
	pCtx->glsl_FSHandle=NULL;
	pCtx->glsl_PHandle=NULL;
	pCtx->useFragmentShader=false;
	pCtx->screenshot_surf=NULL;

	pCtx->logo_texture=0;
	pCtx->logo_surf=NULL;
	pCtx->logo_width=0;
	pCtx->logo_height=0;

	/* SDL interprets each pixel as a 32-bit number, so our masks must depend
	on the endianness (byte order) of the machine */
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
	LOG_DEBUG( "SDL_BYTEORDER == SDL_BIG_ENDIAN");
	pCtx->rmask = 0xff000000;
	pCtx->gmask = 0x00ff0000;
	pCtx->bmask = 0x0000ff00;
	pCtx->amask = 0x000000ff;
#else
	LOG_DEBUG( "SDL_BYTEORDER == SDL_LITTLE_ENDIAN");
	pCtx->rmask = 0x000000ff;
	pCtx->gmask = 0x0000ff00;
	pCtx->bmask = 0x00ff0000;
	pCtx->amask = 0xff000000;
#endif
	LOG_DEBUG("InitCTX: context ini");
}


void usage(const std::string& msg) 
{
	std::cout << msg << std::endl;
	std::cout << "xviewer [-?] [-f] [-b] [-w width] [-h height] [-x position] [-y position]" << std::endl;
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

std::vector<std::string> split(const std::string& str, const char* delim){ 
    std::vector<std::string> vs;     
    char* token; 
    token = strtok((char*)str.c_str(), delim); 
    while (token != NULL){ 
        vs.push_back(std::string(token));         
        token = strtok(NULL, delim); 
    } 
    return vs; 
}

void parseRGBA(string str, BYTE &r, BYTE &g, BYTE &b, BYTE &a){
	if(str.size()==0)
		return;

	BYTE t_r, t_g, t_b, t_a;
	try{
		////////////////////////////////
		std::vector<std::string> clrs = split(str, ",");
		if(clrs.size()<3)
			return;
		t_r = atoi(clrs[0].c_str());
		t_g = atoi(clrs[1].c_str());
		t_b = atoi(clrs[2].c_str());
		if(clrs.size()==4)
			t_a = atoi(clrs[3].c_str());
		else
			t_a = 255;
		////////////////////////////////
	}catch(...){return;}
	r=t_r;
	g=t_g;
	b=t_b;
	a=t_a;
}

static void substitute(const string & var, string & orig, 
					   const string & val)
{
	string::size_type idx = 0;

	while (idx < orig.size() && (idx = orig.find(var, idx)) != string::npos) {
		orig.replace(idx, var.size(), val);
		idx += val.size();
	}
}

std::string url_encode(std::string str)
{
	std::ostringstream os;
	unsigned int i;

	try
	{
	for (i = 0; i < str.length(); i++) {
		char ch = str.at(i);
		if ( ((ch >= '0') && (ch <= '9')) ||
			 ((ch >= 'a') && (ch <= 'z')) ||
			 ((ch >= 'A') && (ch <= 'Z')) ||
			 (ch == ':') || 
			 (ch == '/') || 
			 (ch == '.') || 
			 (ch == '?') || 
			 (ch == '-') || 
			 (ch == '_') || 
			 (ch == '=') ){
			 
			 os << ch;
		} 
		else if(ch == ' '){
			os << "+";
		}
		else if(ch == '"'){
			os << "&quot;";
		}
		else if(ch == '&'){
			os << "&amp;";
		}
		else if(ch == '>'){
			os << "&gt;";
		}
		else if(ch == '<'){
			os << "&lt;";
		}
		else {
			char tmp[10];
			sprintf(tmp, "%%%X", ch&0x0FF);
			os << tmp;
		}
	}
	}catch(...)
	{
		return std::string("exception on url_encode");
	}
	return os.str();
}



void url_decode(std::string& URL)
{
	string::size_type idx=0;
	char val, val2, ch;

	substitute("+", URL, " ");
	substitute("&quot;", URL, "\"");
	substitute("&amp;", URL, "&");
	substitute("&gt;", URL, ">");
	substitute("&lt;", URL, "<");
	while ((idx = URL.find("%", idx)) != string::npos) {
		val = URL[idx+1];

		if (val > 'Z') val-=0x20;
		val = val - '0';
		if (val < 0) val=0; 
		if (val > 9) val-=7;
		if (val > 15) val=15;

		val2 = URL[idx+2];
		if (val2 > 'Z') val2-=0x20;
		val2 = val2 - '0';
		if (val2 < 0) val2=0; 
		if (val2 > 9) val2-=7;
		if (val2 > 15) val2=15;

		ch = val*16+val2;
		URL.replace(idx, 3, 1, ch);
		idx += 1;
	}
}

std::string to_lowercase(const std::string& s)
{
	std::string t;
	for (std::string::const_iterator i = s.begin(); i != s.end(); ++i)
		t += tolower(*i);
	return t;
}

std::string to_uppercase(const std::string& s)
{
	std::string t;
	for (std::string::const_iterator i = s.begin(); i != s.end(); ++i)
		t += toupper(*i);
	return t;
}

void ltrim (std::string &str){
	//trim left
	str.erase(0, str.find_first_not_of(" \t\n\r"));
}

void rtrim (std::string &str){
	//trim right
	str.erase(str.find_last_not_of(" \t\n\r") + 1);
}

unsigned int getColor4b(float alpha, float red, float green,float blue)
{
    unsigned int color = 0;
    color |= (unsigned int)(255*red) << 24;
    color |= (unsigned int)(255*green) << 16;
    color |= (unsigned int)(255*blue) << 8;
    color |= (unsigned int)(255*alpha);
    return color;
}



#endif // COMMON_UTILS_H
