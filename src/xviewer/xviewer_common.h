#ifndef XVIEWER_COMMON_H
#define XVIEWER_COMMON_H

#pragma once


#include "stdafx.h"

#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <assert.h>
#include <time.h>

#include <map>
#include <vector>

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

//#include <iostream>
//#include <fstream>
#include <sstream>
using namespace std ;


//#include "CmdLine.h"
#include "viewer_config.h"
#include "stringutil.h"


#define VLC_CODEC_RGB16 "RV16"
#define VLC_CODEC_RGB32 "RV32"
#define VLC_CODEC_I420 "I420"
#define VLC_CODEC_J420 "J420"
#define VLC_CODEC_YV12 "YV12" 
#define VLC_CODEC_YUYV "YUYV" 
#define VLC_CODEC_YUY2 "YUY2" 
#define VLC_CODEC_UYVY "UYVY" 
#define VLC_CODEC_DX11 "DX11" 
#define VLC_CODEC_DXA9 "DXA9" 
#define VLC_CODEC_NV12 "NV12" 

//numero di sec. senza dati prima di mostrare lo splash
#define MAX_INACTIVITY_BEFORE_SPLASH  5
//numero di millisec. nelle SDL_Delay
#define SDL_DELAY_MILLIS	15

#define VIEWER_AGENT "xviewer"

//questa e' la versione dell'applicazione xviewer
#define XVIEWER_VERSION "1.0.6.2" 




typedef struct _PlanarFrameBuffer
{
	int h[3];
	int w[3];
	Uint16 pitch[3];
	Uint16 lines[3];
	Uint8* pixels[3];
} PlanarFrameBuffer;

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

typedef struct _VIDEO_CONTEXT
{
    SDL_mutex *mutex;

	//GLSL Program handle
	GLhandleARB glsl_PHandle;
	//GLSL Fragment Shader handle
	GLhandleARB glsl_FSHandle;
	bool useFragmentShader;

	//OpenGL Texture for RGB (RGBA) frames.
	GLuint rgb_texture;
	//OpenGL Textures for YUV frames (planar or packed).
	GLuint y_texture, u_texture, v_texture, cbcr_texture;
	std::string chroma;


	//OpenGL Texture for splash screen.
	GLuint splash_texture;
    SDL_Surface *splash_surf;
	int splash_width;
	int splash_height;

	//OpenGL Texture for label.
	GLuint label_texture;
    SDL_Surface *label_surf;
	int label_x;
	int label_y;
	int label_width;
	int label_height;
	SDL_Rect label_rect;
	bool label_changed;

	//OpenGL Texture for picture in picture.
	GLuint pip_texture;
	int pip_x;
	int pip_y;
	int pip_width;
	int pip_height;
	SDL_Rect pip_rect;

	//OpenGL Texture for logo.
	GLuint logo_texture;
    SDL_Surface *logo_surf;
	int logo_x;
	int logo_y;
	int logo_width;
	int logo_height;
	GL_RECT logo_rect;

	//OpenGL Texture for mask.
	GLuint mask_texture;
	int mask_width;
	int mask_height;

	//buffer for screenshot
    SDL_Surface *screenshot_surf;
	int nSnapshotWidth, nSnapshotHeight;

	Uint32 rmask, gmask, bmask, amask;

//	std::map<std::string, PLAYLISTITEMSTRUCT> playlist;
	std::vector<ROLLINGITEMSTRUCT> rollinglist;
}VIDEO_CONTEXT;

#endif // XVIEWER_COMMON_H
