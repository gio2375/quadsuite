#ifndef COMMON_UTILS_H
#define COMMON_UTILS_H
//#include "stdafx.h"

#include "AVVideoPlayer.h"

SDL_Window *g_pWindow = NULL;
SDL_Renderer *g_pRenderer = NULL;
SDL_GLContext g_GLContext;

AVVideoPlayer* g_pCurrentPlayer = NULL;
AVVideoPlayer* g_playerList[2];


long mainIndex=0;
long callbackIndex=0;
bool g_bExit = false;
long g_iDecodedFrames=0;
long g_iDisplayedFrames=0;
int g_nCountMalfunctions = 0;
int g_nMaxMalfunctions = 20;
time_t g_timeLastMalfunction = 0;

SDL_Thread      *g_rolling_thread = NULL;

//l'unica e globale configurazione del viewer
CViewerConfig g_config;
VIDEO_CONTEXT g_ctx;

time_t g_startTime;

time_t g_timeRenderSplash;
time_t g_timeRenderLastFrame = 0;
time_t g_timeDecodedLastFrame = 0;
time_t g_timeSaveScreenshot;

time_t g_timeLastInfoCall = 0;
char g_ffstatus[_MAX_PATH] = FF_STATUS_IDLE;

const GLchar *g_ARB_NV12_fragment_source=
	"#version 120\n"
/*
    // ITU-R BT.601 color standard for SDTV 
	"const vec3 BT601_bias = vec3(-0.0625, -0.5, -0.5);\n"
    "const mat3 BT601 = mat3 (1.1640,  0.0000,  1.4022,\n"
    "                         1.1640, -0.3910, -0.8130,\n"
    "                         1.1640,  2.0180,  0.0000);\n"

    "const mat3 NV12 = mat3 (1.0000,  0.0000,  1.13983,"
    "                         1.0000, -0.39465, -0.58060,"
    "                         1.0000,  2.03211,  0.0000);"
*/
    // ITU-R BT.709 color standard for HDTV 
    "const vec3 BT709_bias = vec3 (0.0, -0.5, -0.5);"
    "const mat3 BT709 = mat3 (1.0000,  0.0000,  1.4022,"
    "                         1.0000, -0.3456, -0.7145,"
    "                         1.0000,  1.7710,  0.0000);"


	"const float sBrightnessValue = -0.15;"
	"const float sContrastValue = 1.4;"
    // Convenient constants 
    "const int Y = 0;\n"
    "const int Cb = 1;\n"
    "const int Cr = 2;\n"

	"uniform sampler2DRect Ytex;\n"
	"uniform sampler2DRect UVtex;\n"
	"void main(void) {\n"
	"  float nx,ny;\n"
	"  nx=gl_TexCoord[0].x;\n"
	"  ny=gl_TexCoord[0].y;\n"

	"  vec3 color;\n"
	"  color[Y] = texture2DRect(Ytex,vec2(nx,ny)).r + BT709_bias.x;\n"
	"  color[Cb] = texture2DRect(UVtex,vec2(nx/2.0,ny/2.0)).r + BT709_bias.y;\n"
	"  color[Cr] = texture2DRect(UVtex,vec2(nx/2.0,ny/2.0)).a + BT709_bias.z;\n"
	"  gl_FragColor = vec4(color * BT709, 1.0);\n"
//	"  gl_FragColor.a = 0.0;\n"

    " gl_FragColor.r = gl_FragColor.r * sContrastValue + sBrightnessValue;"
    " gl_FragColor.g = gl_FragColor.g * sContrastValue + sBrightnessValue;"
	" gl_FragColor.b = gl_FragColor.b * sContrastValue + sBrightnessValue;"
	"}\n";

const GLchar *g_ARB_I420_fragment_source=
	"#version 120\n"
    // ITU-R BT.601 color standard for SDTV 
	"const vec3 BT601_bias = vec3(-0.0625, -0.5, -0.5);\n"
    "const mat3 BT601 = mat3 (1.1640,  0.0000,  1.4022,\n"
    "                         1.1640, -0.3910, -0.8130,\n"
    "                         1.1640,  2.0180,  0.0000);\n"

    // ITU-R BT.709 color standard for HDTV 
    "const vec3 BT709_bias = vec3 (0.0, -0.5, -0.5);"
    "const mat3 BT709 = mat3 (1.0000,  0.0000,  1.4022,"
    "                         1.0000, -0.3456, -0.7145,"
    "                         1.0000,  1.7710,  0.0000);"

    // Convenient constants 
    "const int Y = 0;\n"
    "const int Cb = 1;\n"
    "const int Cr = 2;\n"

	"uniform sampler2DRect Ytex;\n"
	"uniform sampler2DRect Utex;\n"
	"uniform sampler2DRect Vtex;\n"
	"void main(void) {\n"
	"  float nx,ny;\n"
	"  nx=gl_TexCoord[0].x;\n"
	"  ny=gl_TexCoord[0].y;\n"

	"  vec3 color;\n"
	"  color[Y] = texture2DRect(Ytex,vec2(nx,ny)).r + BT709_bias.x;\n"
	"  color[Cb] = texture2DRect(Utex,vec2(nx/2.0,ny/2.0)).r + BT709_bias.y;\n"
	"  color[Cr] = texture2DRect(Vtex,vec2(nx/2.0,ny/2.0)).r + BT709_bias.z;\n"
	"  gl_FragColor = vec4(color * BT709, 1.0);\n"
//	"  gl_FragColor.a = 0.0;\n"

	"}\n";

const GLcharARB *g_ARB_I420_fragment_source_BT601=
	"#version 120\n"
    // ITU-R BT.601 color standard for SDTV 
	"const vec3 BT601_bias = vec3(-0.0625, -0.5, -0.5);\n"
    "const mat3 BT601 = mat3 (1.1640,  0.0000,  1.4022,\n"
    "                         1.1640, -0.3910, -0.8130,\n"
    "                         1.1640,  2.0180,  0.0000);\n"
/*
    // ITU-R BT.709 color standard for HDTV 
    "const vec3 BT709_bias = vec3 (0.0, -0.5, -0.5);"
    "const mat3 BT709 = mat3 (1.0000,  0.0000,  1.4022,"
    "                         1.0000, -0.3456, -0.7145,"
    "                         1.0000,  1.7710,  0.0000);"
*/
    // Convenient constants 
    "const int Y = 0;\n"
    "const int Cb = 1;\n"
    "const int Cr = 2;\n"

	"uniform sampler2DRect Ytex;\n"
	"uniform sampler2DRect Utex;\n"
	"uniform sampler2DRect Vtex;\n"
	"void main(void) {\n"
	"  float nx,ny;\n"
	"  nx=gl_TexCoord[0].x;\n"
	"  ny=gl_TexCoord[0].y;\n"

	"  vec3 color;\n"
	"  color[Y] = texture2DRect(Ytex,vec2(nx,ny)).r + BT601_bias.x;\n"
	"  color[Cb] = texture2DRect(Utex,vec2(nx/2.0,ny/2.0)).r + BT601_bias.y;\n"
	"  color[Cr] = texture2DRect(Vtex,vec2(nx/2.0,ny/2.0)).r + BT601_bias.z;\n"
	"  gl_FragColor = vec4(color * BT601, 1.0);\n"
//	"  gl_FragColor.a = 0.0;\n"

	"}\n";

void InitVideoTexture(VIDEO_TEXTURE* pTxt){
	pTxt->gl_texture=0;
	pTxt->sdl_texture = NULL;
	pTxt->gl_rect.top = 0.0;
	pTxt->gl_rect.left = 0.0;
	pTxt->gl_rect.bottom = 0.0;
	pTxt->gl_rect.right = 0.0;
	pTxt->sdl_rect.x = 0;
	pTxt->sdl_rect.y = 0;
	pTxt->sdl_rect.w = 0;
	pTxt->sdl_rect.h = 0;
	pTxt->width = 0;
	pTxt->height = 0;
}
void FreeVideoTexture(VIDEO_TEXTURE* pTxt){
	if(pTxt->sdl_texture){
		SDL_DestroyTexture(pTxt->sdl_texture);
		pTxt->sdl_texture = NULL;
	}
	if(pTxt->gl_texture > 0){
		LOG_DEBUG("deleting texture [%d]..", pTxt->gl_texture);
		glDeleteTextures(1, &pTxt->gl_texture);
		pTxt->gl_texture=0;
	}
	pTxt->gl_rect.top = 0.0;
	pTxt->gl_rect.left = 0.0;
	pTxt->gl_rect.bottom = 0.0;
	pTxt->gl_rect.right = 0.0;
	pTxt->sdl_rect.x = 0;
	pTxt->sdl_rect.y = 0;
	pTxt->sdl_rect.w = 0;
	pTxt->sdl_rect.h = 0;
	pTxt->width = 0;
	pTxt->height = 0;
}
void InitVideoContext(VIDEO_CONTEXT* pCtx)
{
	pCtx->mutex = NULL;
	pCtx->planes=0;
	pCtx->frame_rate=25.0;
	pCtx->glsl_PHandle=NULL;
	pCtx->useFragmentShader=false;
	InitVideoTexture(&pCtx->splash);
	InitVideoTexture(&pCtx->label);
	pCtx->label_changed=false;
	InitVideoTexture(&pCtx->logo);
	InitVideoTexture(&pCtx->mask);
	InitVideoTexture(&pCtx->pip);

	pCtx->y_texture=0;
	pCtx->u_texture=0;
	pCtx->v_texture=0;
	pCtx->uv_texture=0;


	pCtx->get_count=-(VIDEO_PICTURE_QUEUE_SIZE/2);
	pCtx->put_count=0;
	pCtx->screenshot_surf=NULL;
	pCtx->input_url = std::string("");

	pCtx->sRender = std::string("auto");
	pCtx->sHWaccel = std::string("auto");
	pCtx->AVHw_pix_fmt = AV_PIX_FMT_NONE;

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


void parseRGB(string str, BYTE &r, BYTE &g, BYTE &b){
	if(str.size()==0)
		return;

	BYTE t_r, t_g, t_b;
	try{
		////////////////////////////////
		std::vector<std::string> clrs = split(str, ",");
		if(clrs.size()<3)
			return;
		t_r = atoi(clrs[0].c_str());
		t_g = atoi(clrs[1].c_str());
		t_b = atoi(clrs[2].c_str());
		////////////////////////////////
	}catch(...){return;}
	r=t_r;
	g=t_g;
	b=t_b;
}


#endif // COMMON_UTILS_H
