#pragma once

#include "regutil.h"
using namespace std;

#define LOGO_TOP_LEFT				0
#define LOGO_TOP_RIGHT				1
#define LOGO_BOTTOM_LEFT			2
#define LOGO_BOTTOM_RIGHT			3


#define LABEL_POLICY_NONE						0
#define LABEL_POLICY_1ROW_TRANSPARENT			1
#define LABEL_POLICY_2ROWS_TRANSPARENT			2
#define LABEL_POLICY_1ROW_WITH_FLOATING_BAND	3
#define LABEL_POLICY_1ROW_WITH_BACK				4
#define LABEL_POLICY_2ROWS_WITH_BACK			5
#define LABEL_POLICY_1ROW_WITH_LOWER_BAND		6


#define FONTSIZE_MOLTO_PICCOLO	12
#define FONTSIZE_PICCOLO		14
#define FONTSIZE_MEDIO			18
#define FONTSIZE_GRANDE			24
#define FONTSIZE_MOLTO_GRANDE	30

#define FONT_MOLTO_PICCOLO	0
#define FONT_PICCOLO		1
#define FONT_MEDIO			2
#define FONT_GRANDE			3
#define FONT_MOLTO_GRANDE	4


#define CODEC_MPEG1				"mpeg1_system"
#define CODEC_MJPEG				"mjpeg"
#define CODEC_MJPEG_RTSP		"mjpeg_rtsp"
#define CODEC_JPEG_URL			"jpg_url"
#define CODEC_MPEG4_RTSP		"mpeg4_rtsp"
#define CODEC_MP4CS				"mpeg4_rtpxqt"
#define CODEC_H264_RTSP			"h264_rtsp"
#define CODEC_GENERIC_RTSP		"generic_rtsp"
#define CODEC_CGI_URL			"cgi_url"
#define CODEC_GENERIC_FILE		"generic"
#define CODEC_UNKNOWN			"unknown"
#define CODEC_MPEG2				"mpeg2"
#define CODEC_UDP_MULTICAST		"udp_mcast"
#define CODEC_RTP_MULTICAST		"rtp_mcast"
#define CODEC_H265_RTSP			"h265_rtsp"

#define MAX_WEB_OPTIONS 40


typedef struct _RGBA_COLOR{
  BYTE R;	// red component of color
  BYTE G;	// green component of color
  BYTE B;	// blue component of color
  BYTE A;	// alpha component of color
}RGBA_COLOR;


class CViewerConfig
{
public:

	static void message_printf(char* message, const char*fmt, ...)
	{
		if (message == NULL) {
			return;
		}
		va_list ap;

		va_start(ap, fmt);
		vsprintf(message, fmt, ap);
		va_end(ap);
	}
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

	CViewerConfig(void){
		applicationDir = "";
		codec = CODEC_MPEG1;   
		videoaddress = std::string(""); 
		videoport = 0;
		fullscreen = false;
		gui = false;
		gui_set = false;  

		bStandAlone = false;
		bLowLatency = false; 
		useTcp = false; 
		tcpServerPort = 554;
	
		pos_y = 40;
		pos_x = 40;
		height = 288;     
		width = 352;

		topmost=true;

		nDuration=-1;//durata Infinita

		magnify_rows = 1;//immagine non zoomata
		magnify_cols = 1;
		magnify_row = 0;
		magnify_col = 0;

		video_height = height;     
		video_width = width;

		label_height = 0;     
		label_width = width;

		desktop_height=600;     
		desktop_width=800;

		sWebAddress = std::string("");
		nWebPort = -1;
		
		bNoAudio = true;

		borderLess = false;
		bHWaccel = false;  
		bIsSplash = true;
		splashImgDir = std::string("./");
		splashImgPath = std::string(""); 
		label1 = std::string(""); 
		label2 = std::string(""); 

		nFps=1;

		nLogLevel=6;
		bIsDebug = false;
		bIsPlaylist = false;
		bIsRolling = false;

		//colori del testo
		//text (default: bianco)
		text_color.R=207;
		text_color.G=214;
		text_color.B=222;

		//ombra (default: blu scura)
		shadow_color.R=10;
		shadow_color.G=36;
		shadow_color.B=53;

		//background (default: blu)
		background_color.R=20;
		background_color.G=70;
		background_color.B=103;

		//bordo
		border_color.R=0;
		border_color.G=0;
		border_color.B=0;
		border_size=1; 


		//font del testo
		//valori da 12 a 24 (default: 14)
		fontsize = FONTSIZE_MEDIO;
		font = FONT_MEDIO;
//		fontpath = "./CALIBRI.TTF";
		fontpath = "Calibri.ttf";  //simboli tagliati
//		fontpath = "Verdana.ttf";	//ok, immenso
//		fontpath = "Arialnb.ttf"; //Arial narrow bold, ok, giusto
//		fontpath = "Arial.ttf";
//		fontpath = "Arialn.ttf"; //Arial narrow, leggero, corto
//		fontpath = "./Times.ttf";
//		fontpath = "GothamHTF-Medium.ttf";
//		fontpath = "MyriadPro-Regular.ttf";
//		fontpath = "SkyNews-Regular.ttf";
//		fontpath = "Sky_Reg.ttf";
//		fontpath = "tahoma.ttf"; //ok, grande
//		fontpath = "swisscl.ttf"; //ok, corto
//		fontpath = "PER_____.ttf"; //perpetua, ok, corto
//		fontpath = "GothamHTF-BookCondensed.ttf"; //ok, corto
//		fontpath = "georgia.ttf"; //bello ma un po' grosso
//		fontpath = "FRAMDCN.ttf"; //franklin Gothic Medium, ok, bello, corto
//		fontpath = "FRABK.ttf"; //franklin Gothic Book, ok, bello
//		fontpath = "CALIST.ttf"; //Calisto, ok, grande
//		fontpath = "BOD_CR.ttf"; //Bodoni Cond, molto corto
//		fontpath = "BOD_CB.ttf"; //Bodoni Cond bold, molto corto
//		fontpath = "BLUEHIGH.ttf"; //blue highway, bello, corto
//		fontpath = "AGENCYB.ttf"; //Agency bold, inzomma, corto
//		fontpath = "lte50543.ttf"; //Trade Gothic Lite, bello, molto corto
//		fontpath = "GothamHTF-MediumCondensed.ttf"; //ok, molto corto
//		fontpath = "GothamHTF-BoldCondensed.ttf"; //ok, molto corto

		//label policy
		label_policy = LABEL_POLICY_1ROW_WITH_FLOATING_BAND;
		label_scale = 1; //si scala la label

		//nome del file di screenshot (default: vuoto, non produce screenshot)
		screenshot="";
		//frequenza di cattura degli screenshot in secondi  (default: 30 secondi)
		screenshotFreq=30;

		bShowClock = false;

		//lOGO
		logoImgPath="";
		logoPosition = LOGO_TOP_RIGHT;
		bLogoBlink = false;

		//MASK
		maskImgPath="";
	}
	~CViewerConfig(void){}

	std::string applicationDir;

//	bool LoadConfig(std::string sConfigFile, char* error);

	std::string filename;
	std::string codec;   
	std::string videoaddress;
	unsigned short videoport;
	std::string sRtspUrl; 
	std::string sJpgUrl;
	int nFps;
	std::string playinfo;

	//parametri heartbeat
	std::string sHbMsg, sHbAddr;
	int nHbPort;

	bool fullscreen;
	bool gui, gui_set;  
		
	//durata live
	int nDuration;
	
	bool bLowLatency;
	bool useTcp; 
	int tcpServerPort;

	//altezza, larghezza e posizione della finestra
	int height;     
	int width;
	int pos_y;
	int pos_x;
	
	//indica se la finestra e' posizionata come HWND_TOPMOST
	bool topmost;

	//righe e colonne della griglia nella quale e' suddivisa l'immagine
	int magnify_rows;
	int magnify_cols;
	//riga e colonna dell'immagine magnificata
	int magnify_row;
	int magnify_col;

	//posizione e dimensioni dell'immagine zoomata (in percentuale)
	double zoom_x;
	double zoom_y;
	double zoom_w;
	double zoom_h;     


	//altezza e larghezza del video
	int video_height;     
	int video_width;

	//altezza e larghezza della label
	int label_height;     
	int label_width;

	//altezza e larghezza del desktop
	int desktop_height;     
	int desktop_width;

	std::string sWebAddress; 
	int nWebPort;
	
	bool bNoAudio;

	bool borderLess;
	bool bHWaccel;  
	bool bIsSplash;
	std::string splashImgDir;
	std::string splashImgPath;

	std::string sLogFile;
	int nLogLevel;
	int nLogMaxFileBytesSize;
	int nLogMaxNumFiles;
	bool bIsDebug;
	bool bIsPlaylist;
	bool bIsRolling;


	//colori del testo
	//text (default: bianco)
	RGBA_COLOR text_color;

	//ombra (default: nero)
	RGBA_COLOR shadow_color;

	//background (default: nero)
	RGBA_COLOR background_color;

	//border (default: nero, 0 px)
	RGBA_COLOR border_color;
	unsigned int border_size;

	//font del testo
	//[Font=0][width=6][Height=9]	piccolo
	//[Font=1][width=8][Height=14]	normale
	//[Font=2][width=9][Height=21]	medio
	//[Font=3][width=12][Height=23]	grande
	//valori da 0 a 3 (default: 1)
	int font;
	int fontsize;
	//path del font
	std::string fontpath; 

	std::string label1; 
	std::string label2;
	//label policy
	int label_policy; //LABEL_POLICY_NORMAL;
	int label_scale; 

	//screenshot
	std::string screenshot;
	std::string thumb;
	int screenshotFreq;

	//standalone
	bool bStandAlone;

	//orologio di sistema a vista
	bool bShowClock;
	int clockX;
	int clockY;
	float clockScale;

	//logo
	std::string logoImgPath;
	int logoPosition;
	bool bLogoBlink;

	//mask
	std::string maskImgPath;


	void FindProportionalFont(){
		//per decidere la grandezza del font ci si basa
		//sul rapporto tra la larghezza del desktop e quella del viewer
		font = FONT_MEDIO;
		fontsize = FONTSIZE_MEDIO;

		if((width<=0)||(desktop_width<=0))
			return;
		double ratio = (width * 1.0) / desktop_width;
		if(ratio > 0.75){
			font=FONT_GRANDE;
			fontsize=FONTSIZE_GRANDE;
		}else if((ratio > 0.5)&&(ratio <= 0.75)){
			font=FONT_MEDIO;
			fontsize=FONTSIZE_MEDIO;
		}else if((ratio > 0.3)&&(ratio <= 0.5)){
			font=FONT_PICCOLO;
			fontsize=FONTSIZE_PICCOLO;
		}else if(ratio <= 0.3){
			font=FONT_MOLTO_PICCOLO;
			fontsize=FONTSIZE_MOLTO_PICCOLO;
		}
	}

};

