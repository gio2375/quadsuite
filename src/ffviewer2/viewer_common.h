#ifndef VIEWER_COMMON_H
#define VIEWER_COMMON_H

#pragma once

#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <assert.h>
#include <time.h>


#include <gdiplus.h>
using namespace Gdiplus;

#include <regutil.h>
#include <version.h>
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mutex.h>
#include <SDL_syswm.h>
#include <SDL_ttf.h>
#include <GL/glew.h>
#include <sstream>
using namespace std ;


#include "viewer_config.h"
#include "stringutil.h"



#define FF_STATUS_IDLE "inactive"
#define FF_STATUS_MALFUNCTION "malfunction"
#define FF_STATUS_ACTIVE "active"
#define FF_STATUS_PAUSED "paused"




//numero di sec. senza dati prima di mostrare lo splash
#define MAX_INACTIVITY_BEFORE_SPLASH  5
//numero di millisec. nelle SDL_Delay
#define SDL_DELAY_MILLIS	15
//lunghezza coda frames
#define VIDEO_PICTURE_QUEUE_SIZE 50
#define BUFFER_MILLIS 500
#define MAX_THROTTLE	6
#define VIEWER_AGENT "ffviewer"
#define FFVIEWER_VERSION "2.0.0.4"


typedef struct _HEARTBEATSTRUCT{
	char address[_MAX_PATH];
	int port;
	char msg[_MAX_PATH];
	int timeout;
} HEARTBEATSTRUCT;

typedef struct _ROLLINGITEMSTRUCT{
	std::string c_tel;
	std::string url;
	std::string label;
	std::string tunnel_url;
	int duration;
	bool addindex;
} ROLLINGITEMSTRUCT;

typedef struct _GL_RECT{
  GLfloat top;	
  GLfloat left;	
  GLfloat bottom;	
  GLfloat right;	
}GL_RECT;


typedef struct _VIDEO_TEXTURE{
	GLuint gl_texture;	
	GL_RECT gl_rect;	
	SDL_Texture *sdl_texture;	
	SDL_Rect sdl_rect;	
	int width;
	int height;
}VIDEO_TEXTURE;


typedef struct _VIDEO_CONTEXT
{
    SDL_mutex *mutex;
	std::string input_url;
	std::vector<ROLLINGITEMSTRUCT> rollinglist;

	//GLSL Program handle
	GLhandleARB glsl_PHandle;
	bool useFragmentShader;

	double frame_rate;
	SDL_Rect displayRect;

	GLuint y_texture;
	GLuint u_texture;
	GLuint v_texture;
	GLuint uv_texture;


	//My Texture for splash screen.
	VIDEO_TEXTURE splash;

	//My Texture for logo.
	VIDEO_TEXTURE logo;

	//My Texture for mask.
	VIDEO_TEXTURE mask;

	//My Texture for label.
	VIDEO_TEXTURE label;
	bool label_changed;

	//OpenGL Texture for picture in picture.
	VIDEO_TEXTURE pip;
	int pip_x;
	int pip_y;
	int pip_width;
	int pip_height;

    long put_count;
    long get_count;

	//buffer for screenshot
    SDL_Surface *screenshot_surf;
	int nSnapshotWidth, nSnapshotHeight;

	int planes;
	std::string chroma;

	Uint32 rmask, gmask, bmask, amask;

	std::string sRender; //auto, sdl, gl 
	std::string sHWaccel;
	enum AVPixelFormat  AVHw_pix_fmt;

}VIDEO_CONTEXT;





#endif //VIEWER_COMMON_H
