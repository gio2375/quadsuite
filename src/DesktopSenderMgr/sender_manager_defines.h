#ifndef __sender_manager_defines_H__
#define __sender_manager_defines_H__

#define APPLICATION_NAME "SenderManager"
#define PROTOCOL "2"
#define UUIDGEN_PROG_NAME "uuidgen.exe"


#ifdef WIN32
#define DEFAULT_HOME_DIR "c:/prd/sender/"
#else
#define DEFAULT_HOME_DIR "/prd/sender/"
#endif

#define BIN_SUBDIR "bin/"
#define CONF_SUBDIR "dat/"
#define LOG_SUBDIR "log/"
#define STATUS_SUBDIR "status/"
#define HTML_SUBDIR "html/"
#define IMG_SUBDIR "img/"
#define FFMPEG_SUBDIR "ffmpeg/bin/"

#define EXE_KILL "taskkill.exe"
#define EXE_REBOOT "reboot.bat"
#define EXE_RESTART "restart.bat"
#define EXE_PHP "php/php-cgi.exe"
#define EXE_FFMPEG "fffmpeg.exe"
#define EXE_WINDOW_SEARCH "WindowSearch.exe"
#define EXE_UPDATER "desktop_sender_updater.exe"
#define EXE_WINSCP "winscp/WinSCP.com"


#define AGENT_RTP_UNICAST	"RTP Unicast/Sender"
#define AGENT_RTP_MULTICAST	"RTP Multicast/Sender"
#define AGENT_UDP_MULTICAST	"UDP Multicast/Sender"
#define AGENT_SRT			"SRT Sender"


#define CODEC_H264	"H264 video"
#define CODEC_MPEG4	"MPEG-4 video"
#define CODEC_MPEG2	"MPEG-2 video"
#define CODEC_MPEG1	"MPEG-1 video"
#define CODEC_MJPEG	"MJPEG video"

#define TRANSMISSION_RTP_UNICAST	"rtpu"
#define TRANSMISSION_RTP_MULTICAST	"rtpm"
#define TRANSMISSION_UDP_MULTICAST	"udp"
#define TRANSMISSION_SRT			"srt"


#define MAX_WEB_OPTIONS 40


#define NUM_THREAD_UNITINFO 10  


#define TIMES_BEFORE_MALFUNCTION 20


#define EXIT_NO_CONFIG_ARG	 -100
#define EXIT_BAD_ARG		 -101
#define EXIT_NO_LOAD_CONFIG	 -102
#define EXIT_INIT_ERROR		 -103
#define EXIT_ON_ERROR		 -104
#define EXIT_ON_DIE			 -105


#endif 


