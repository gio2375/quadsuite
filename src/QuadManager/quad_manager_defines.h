#ifndef __quad_manager_defines_H__
#define __quad_manager_defines_H__

#define APPLICATION_NAME "QuadManager"
#define PROTOCOL "2"

//questa e' la versione del quad
#define QUAD_VERSION "3.7.21" 



#define UUIDGEN_PROG_NAME "uuidgen.exe"

#ifdef WIN32
#define DEFAULT_HOME_DIR "c:/prd/quad2/"
#else
#define DEFAULT_HOME_DIR "/prd/quad2/"
#endif

#define BIN_SUBDIR "bin/"
#define CONF_SUBDIR "dat/"
#define LOG_SUBDIR "log/"
#define STATUS_SUBDIR "status/"
#define HTML_SUBDIR "html/"
#define IMG_SUBDIR "html/img/"
#define FFMPEG_SUBDIR "ffmpeg/bin/"
#define ARCHIVE_SUBDIR "archive/"
#define RECORD_SUBDIR "record/"
#define TEMP_SUBDIR "temp/"
#define IMG_DIR "img/"
#define SRT_SUBDIR "srt/"
#define VNC_SUBDIR "vnc/"


#define EXE_KILL "taskkill.exe"
#define EXE_REBOOT "reboot.bat"
#define EXE_BACKGROUND "background.exe"
#define EXE_SCHEDULER "SchedulerManager.exe"
#define EXE_MVIEWER2 "mviewer2/mviewer.exe"  
#define EXE_XVIEWER "xviewer/xviewer.exe"  
#define EXE_XVIEWER2 "xviewer/xviewer.exe"  
#define EXE_FFVIEWER "ffviewer/ffviewer2.exe"  
#define EXE_CHANGERES "changeres.exe"
#define EXE_IEBROWSER "iebrowser.exe"
#define EXE_SHOWWINDOWTASKBAR "ShowWindowTaskBar.exe"
#define EXE_RESTART "restart.bat"
#define EXE_INTERNET_EXPLORER "iexplore.exe"
#define EXE_FIREFOX "firefox.exe"
#define EXE_CHROME "chrome.exe"
#define EXE_PHP "php/php-cgi.exe"
#define IMG_FULLSCREEN_PAGE "stretch_image.php?width=&WIDTH=&height=&HEIGHT=&rows=&ROWS=&cols=&COLS=&row=&ROW=&col=&COL=&refresh=&REFRESH="
#define EXE_FFMPEG "fffmpeg.exe"
#define EXE_CTRL_MANAGER "CtrlManager.exe"
#define EXE_CTRL_DESKTOP_RECORDER "control_recording.bat"
#define EXE_CLEAN_DESKTOP_RECORDER "clean_recorder.bat"
#define EXE_SRT_REPEATER "srt-live-transmit.exe"  
#define EXE_VNC_VIEWER "vncviewer.exe"  
#define EXE_FILE_UPLOADER "FileUploader.exe"  


#define DEFAULT_BROWSER_PARAMS " -url $URL -post $POST -refresh $REFRESH  -listen -adr $ADR -port $PORT -full -logdir $LOGDIR -logname iebrowser -loglevel 4 -logmaxrecords 10000 -logmaxvolumes 5 "

#define MODE_UNKNOWN		0
#define MODE_QUAD			1
#define MODE_BROWSER		2
#define MODE_VIDEOWALL		3
#define MODE_FREESTANDING	4
#define MODE_DESKTOP		5
#define MODE_ALARM			6
#define MODE_DESKEXTEND		7

#define STREAM_MVIEWER2		1
#define BROWSER_VIEWER		2
#define STREAM_XVIEWER		3
#define IEBROWSER_VIEWER	4
#define STREAM_FFVIEWER		5
#define STREAM_NONE			6
#define STREAM_XVIEWER2		7
#define VNC_VIEWER			8

#define CODEC_IDLE				"idle"
#define CODEC_MP1				"mpeg1"
#define CODEC_MP4				"mpeg4_rtsp"
#define CODEC_MP4CS				"mpeg4_rtpxqt"
#define CODEC_JPG				"jpg_url"
#define CODEC_H264				"h264_rtsp"
#define CODEC_H265				"h265_rtsp"
#define CODEC_MJPEG				"mjpeg"
#define CODEC_MJPEG_RTSP		"mjpeg_rtsp"
#define CODEC_UDP_MULTICAST		"udp_mcast"
#define CODEC_RTP_URL			"rtp_url"
#define CODEC_WEB_URL			"web_url"
#define CODEC_WEB_IMG			"web_img"
#define CODEC_RTP_MULTICAST		"rtp_mcast"
#define CODEC_GENERIC_FILE		"generic"
#define CODEC_SRT				"srt"
#define CODEC_RFB				"rfb"


#define MAX_WEB_OPTIONS 40


#define NUM_THREAD_UNITINFO 10  

#define MAX_NUM_VIEWERS		16
#define MAX_NUM_REPEATERS	4
#define MAX_NUM_NOTIFIERS	4



#define TIMES_BEFORE_MALFUNCTION 20


#define EXIT_NO_CONFIG_ARG	 -100
#define EXIT_BAD_ARG		 -101
#define EXIT_NO_LOAD_CONFIG	 -102
#define EXIT_INIT_ERROR		 -103
#define EXIT_ON_ERROR		 -104
#define EXIT_ON_DIE			 -105


#define BROWSER_TYPE_INTERNAL	"internal"
#define BROWSER_TYPE_GENERIC	"generic"
#define BROWSER_TYPE_CHROME		"chrome"
#define BROWSER_TYPE_IE			"ie"
#define BROWSER_TYPE_FIREFOX	"firefox"
#define BROWSER_TYPE_QT			"qt"


#define FONT_CALIBRI			"Calibri.ttf"
#define FONT_VERDANA			"Verdana.ttf"
#define FONT_ARIAL_NARROW		"Arialn.ttf"
#define FONT_ARIAL_NARROW_BOLD	"Arialnb.ttf"
#define FONT_TAHOMA				"tahoma.ttf"
#define FONT_FRANKLIN_GOTHIC_MEDIUM	"FRAMDCN.ttf"
#define FONT_FRANKLIN_GOTHIC_BOOK	"FRABK.ttf"
#define FONT_GOTHAM_HTF_MED		"GothamHTF-Medium.ttf"
#define FONT_GOTHAM_HTF_MED_COND	"GothamHTF-MediumCondensed.ttf"
#define FONT_GOTHAM_HTF_BOOK_COND	"GothamHTF-BookCondensed.ttf"
#define FONT_GOTHAM_HTF_BOLD_COND	"GothamHTF-BoldCondensed.ttf"
#define FONT_TRADE_GOTHIC_LITE	"lte50543.ttf"
#define FONT_BLUE_HIGHWAY		"BLUEHIGH.ttf"
#define FONT_CALISTO			"CALIST.ttf"

#define HWACCEL_NONE			"none"
#define HWACCEL_AUTO			"auto"
#define HWACCEL_CUDA			"cuda"
#define HWACCEL_QSV				"qsv"
#define HWACCEL_DXVA2			"dxva2"
#define HWACCEL_D3D11			"d3d11va"
#define HWACCEL_PREF_DXVA2		"pref_dxva2"
#define HWACCEL_PREF_D3D11		"pref_d3d11va"
#define HWACCEL_PREF_QSV		"pref_qsv"

#define CG_RENDERER_AUTO		"auto"
#define CG_RENDERER_OPENGL		"gl"
#define CG_RENDERER_SDL			"sdl"

#define MAX_UNITINFO_DELAY		5

#define VIEWER_STATUS_ACTIVE			"active"
#define VIEWER_STATUS_INACTIVE			"inactive"
#define VIEWER_STATUS_PAUSED			"paused"
#define VIEWER_STATUS_MALFUNCTION		"malfunction"

#endif 


