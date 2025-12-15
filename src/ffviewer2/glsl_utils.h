
#pragma once

//#include "stdafx.h"
#include "sdl_utils.h"
//#include "av_utils.h"
//#include "viewer_common.h"
//#include "AVVideoPlayer.h"


// Shader sources
const GLchar* vertexSource =
    "attribute vec4 a_position;    \n"
    "attribute vec2 a_uv;          \n"
    "varying vec2 v_TexCoordinate; \n"
    "void main()                   \n"
    "{                             \n"
    "    v_TexCoordinate = a_uv;   \n"
    "    gl_Position = vec4(a_position.xyz, 1.0);  \n"
    "}                             \n";

const GLchar* fragmentSource =
    "uniform sampler2D u_videotex; \n"
    "varying vec2 v_TexCoordinate; \n"
    "void main()                   \n"
    "{                             \n"
    "    gl_FragColor = texture2D(u_videotex, v_TexCoordinate); \n"
    "}                             \n";


const GLcharARB *g_from_planar_I420_to_RGBA_shader=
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

const GLcharARB *g_from_planar_YV12_to_RGBA_shader=
	"#version 120\n"
    // ITU-R BT.601 color standard for SDTV 
	"const vec3 BT601_bias = vec3(-0.0625, -0.5, -0.5);\n"
    "const mat3 BT601 = mat3 (1.1640,  0.0000,  1.4022,\n"
    "                         1.1640, -0.3910, -0.8130,\n"
    "                         1.1640,  2.0180,  0.0000);\n"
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
	"  color[Cb] = texture2DRect(Vtex,vec2(nx/2.0,ny/2.0)).r + BT601_bias.y;\n"
	"  color[Cr] = texture2DRect(Utex,vec2(nx/2.0,ny/2.0)).r + BT601_bias.z;\n"
	"  gl_FragColor = vec4(color * BT601, 1.0);\n"
	"}\n";


const GLcharARB *g_from_packed_YUY2_to_RGBA_shader=
	"#version 120\n"
    // ITU-R BT.601 color standard for SDTV 
	"const vec3 BT601_bias = vec3(-0.0625, -0.5, -0.5);\n"
    "const mat3 BT601 = mat3 (1.1640,  0.0000,  1.4022,\n"
    "                         1.1640, -0.3910, -0.8130,\n"
    "                         1.1640,  2.0180,  0.0000);\n"
    // Convenient constants 
    "const int Y = 0;\n"
    "const int Cb = 1;\n"
    "const int Cr = 2;\n"

	"uniform sampler2DRect Ytex;\n"
	"uniform sampler2DRect CbCrtex;\n"
	"void main(void) {\n"
	"  float nx,ny;\n"
	"  nx=gl_TexCoord[0].x;\n"
	"  ny=gl_TexCoord[0].y;\n"

	"  vec3 color;\n"
	"  color[Y] = texture2DRect(Ytex,vec2(nx,ny)).r + BT601_bias.x;\n"
	"  color[Cb] = texture2DRect(CbCrtex,vec2(nx/2.0,ny)).g + BT601_bias.y;\n"
	"  color[Cr] = texture2DRect(CbCrtex,vec2(nx/2.0,ny)).a + BT601_bias.z;\n"
	"  gl_FragColor = vec4(color * BT601, 1.0);\n"
	"}\n";

const GLcharARB *g_from_packed_UYVY_to_RGBA_shader=
	"#version 120\n"
    // ITU-R BT.601 color standard for SDTV 
	"const vec3 BT601_bias = vec3(-0.0625, -0.5, -0.5);\n"
    "const mat3 BT601 = mat3 (1.1640,  0.0000,  1.4022,\n"
    "                         1.1640, -0.3910, -0.8130,\n"
    "                         1.1640,  2.0180,  0.0000);\n"
    // Convenient constants 
    "const int Y = 0;\n"
    "const int Cb = 1;\n"
    "const int Cr = 2;\n"

	"uniform sampler2DRect Ytex;\n"
	"uniform sampler2DRect CbCrtex;\n"
	"void main(void) {\n"
	"  float nx,ny;\n"
	"  nx=gl_TexCoord[0].x;\n"
	"  ny=gl_TexCoord[0].y;\n"

	"  vec3 color;\n"
	"  color[Y] = texture2DRect(Ytex,vec2(nx,ny)).g + BT601_bias.x;\n"
	"  color[Cb] = texture2DRect(CbCrtex,vec2(nx/2.0,ny)).r + BT601_bias.y;\n"
	"  color[Cr] = texture2DRect(CbCrtex,vec2(nx/2.0,ny)).b + BT601_bias.z;\n"
	"  gl_FragColor = vec4(color * BT601, 1.0);\n"
	"}\n";



bool GL_Init()
{
	LOG_DEBUG( "init GLEW..");
    GLenum err = glewInit();
    if (GLEW_OK != err)
    {
      // Problem: glewInit failed, something is seriously wrong.
      LOG_ERROR( "glewInit Error: %s", glewGetErrorString(err));
	  return false;
    }
	LOG_TRACE( "glewInit done");
    LOG_NOTICE( "Status: Using GLEW %s", glewGetString(GLEW_VERSION));

	LOG_NOTICE( "init OPENGL [version %s][vendor %s][renderer %s]..", glGetString( GL_VERSION ), glGetString( GL_VENDOR ), glGetString( GL_RENDERER ));

	LOG_NOTICE( "starting GLSL [version %s]..", glGetString( GL_SHADING_LANGUAGE_VERSION ));



	LOG_INFO( "glMatrixMode..");
    glMatrixMode(GL_PROJECTION);
	LOG_INFO( "glLoadIdentity..");
    glLoadIdentity();
	LOG_INFO( "glOrtho..");
	glOrtho(0, g_config.width, g_config.height, 0, -1, 1);
	LOG_INFO( "glViewport..");
	glViewport(0, 0, g_config.width, g_config.height);
//	glScissor(0, 0, g_config.width, g_config.height);


	LOG_INFO( "glClearColor..");
	glClearColor((GLclampf)0.1961, (GLclampf)0.1961, (GLclampf)0.1961, (GLclampf)1.0);
	LOG_INFO( "glClear..");
	glClear(GL_COLOR_BUFFER_BIT);




	if(g_config.border_size > 0){
	LOG_INFO( "glLineWidth..");
		glLineWidth((GLfloat)g_config.border_size);
	}

    //If everything initialized
	LOG_INFO( "GL_Init exit");
//	Sleep(2000);
    return true;
}

bool GL_ShaderAvailable()
{

	if (GL_TRUE != glewGetExtension( "GL_ARB_fragment_program"))
	{
	   LOG_ERROR( "GL_ARB_fragment_program extension is not available!");
	   return false;
	}
	LOG_DEBUG( "GL_ARB_fragment_program extension is available");
	if (GL_TRUE != glewGetExtension( "GL_ARB_fragment_shader"))
	{
	   LOG_ERROR( "GL_ARB_fragment_shader extension is not available!");
	   return false;
	}
	LOG_DEBUG( "GL_ARB_fragment_shader extension is available");

/*
	if (GL_TRUE != glewGetExtension("GL_vertex_shader"))
	{
	   LOG_ERROR( "GL_vertex_shader extension is not available!");
	   return false;
	}

	if (GL_TRUE != glewGetExtension( "GL_shader_objects"))
	{
	   LOG_ERROR( "GL_shader_objects extension is not available!");
	   return false;
	}
*/
	return true;
}


void GL_InitTextTexture(SDL_Surface* surf){
	if(!surf){
		if(g_ctx.label.gl_texture > 0){
			glDeleteTextures(1, &g_ctx.label.gl_texture);
			g_ctx.label.gl_texture=0;
		}
		return;
	}
//	LOG_PARANOIC( "GL_InitTextTexture entry..");


	if(g_ctx.label.gl_texture == 0){
		GLuint t_texture=0;
		//Create the texture.
		glGenTextures(1 , &t_texture);
		LOG_INFO( "generated texture [%d] for text overlay..", t_texture);
		if(t_texture==0){
			LOG_ERROR( "generation texture failed for text overlay.. %s\0", gluErrorString(glGetError()));
			return;
		}else
			g_ctx.label.gl_texture = t_texture;
	}


    //Typical texture generation using data from the bitmap.
    glBindTexture(GL_TEXTURE_RECTANGLE_ARB , g_ctx.label.gl_texture);
	glEnable(GL_BLEND);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    //Linear filtering.
    glTexParameteri(GL_TEXTURE_RECTANGLE_ARB , GL_TEXTURE_MIN_FILTER , GL_LINEAR);
    glTexParameteri(GL_TEXTURE_RECTANGLE_ARB , GL_TEXTURE_MAG_FILTER , GL_LINEAR);


	if(surf->format->BitsPerPixel == 32)
		glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 4, surf->w, surf->h, 0, GL_BGRA, GL_UNSIGNED_BYTE, surf->pixels);
	else
		glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 3, surf->w, surf->h, 0, GL_BGR, GL_UNSIGNED_BYTE, surf->pixels);

	glDisable(GL_BLEND);
	glDisable(GL_TEXTURE_RECTANGLE_ARB);
//	LOG_PARANOIC( "GL_InitTextTexture exit");
}

void GL_InitLabelRect(int label_x, int label_y){
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		g_ctx.label.gl_rect.left = (GLfloat)(label_x - (int)(g_ctx.label.width  * (g_config.zoom_x / 100.0)));
		g_ctx.label.gl_rect.top = (GLfloat)(label_y - (int)(g_ctx.label.height * (g_config.zoom_y / 100.0)));
		g_ctx.label.gl_rect.right = (GLfloat)(label_x - (int)(g_ctx.label.width  * (g_config.zoom_x / 100.0)) + g_ctx.label.width);
		g_ctx.label.gl_rect.bottom = (GLfloat)(label_y - (int)(g_ctx.label.height * (g_config.zoom_y / 100.0)) + g_ctx.label.height);
	}else{
		if(g_config.label_scale > 0){
			g_ctx.label.gl_rect.left = (GLfloat)((label_x * g_config.magnify_cols) - (g_config.width * g_config.magnify_col));
			g_ctx.label.gl_rect.top = (GLfloat)((label_y * g_config.magnify_rows) - (g_config.height * g_config.magnify_row));
			g_ctx.label.gl_rect.right = (GLfloat)(((label_x+g_ctx.label.width) * g_config.magnify_cols) - (g_config.width * g_config.magnify_col));
			g_ctx.label.gl_rect.bottom = (GLfloat)(((label_y+g_ctx.label.height) * g_config.magnify_rows) - (g_config.height * g_config.magnify_row));
		}else{
			g_ctx.label.gl_rect.left = (GLfloat)(label_x);
			g_ctx.label.gl_rect.top = (GLfloat)(label_y);
			g_ctx.label.gl_rect.right = (GLfloat)(label_x+g_ctx.label.width);
			g_ctx.label.gl_rect.bottom = (GLfloat)(label_y+g_ctx.label.height);
		}	
	}
}

bool GL_InitText1RowWithFloatingBand(){// LABEL_POLICY_1ROW_WITH_FLOATING_BAND 3
	if(g_config.label1.empty()){
		GL_InitTextTexture(NULL);
		return false;
	}

	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}
	g_ctx.label.width = frame_width;
//	g_ctx.label.height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label.height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);

	LOG_INFO( "GL_InitText1RowWithFloatingBand (frame %d x %d)(label %d x %d)", frame_width, frame_height, g_ctx.label.width, g_ctx.label.height);

	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label.height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)((fontsize/10.0) + 0.5); 

	std::string text = std::string(" ") + g_config.label1;

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_INFO( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);		

	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;	
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	foregroundColor.a = g_config.text_color.A;
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.a = g_config.shadow_color.A;
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.a = g_config.background_color.A;

//	if(!(TTF_SurfaceText = TTF_RenderText_Shaded(ttfont, text.c_str(), foregroundColor, backgroundColor)))	
	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}	
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText, 255);
//	if(!(TTF_SurfaceShadow = TTF_RenderText_Shaded(ttfont, text.c_str(), shadowColor, backgroundColor)))	
	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
//	SDL_SetAlpha(TTF_SurfaceShadow, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow, 255);
//	SDL_SetColorKey(TTF_SurfaceShadow, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceShadow->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));

	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, frame_height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, frame_width-offset_x);


	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, frame_width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

//	SDL_FillRect(surf, NULL, SDL_MapRGB(surf->format, backgroundColor.r, backgroundColor.g, backgroundColor.b));
	SDL_FillRect(temp2, NULL, SDL_MapRGBA(temp2->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a));

//	SDL_SetAlpha(temp2, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(temp2, 255);

	SDL_Surface *surf = SDL_ConvertSurfaceFormat(temp2, SDL_PIXELFORMAT_ARGB8888, 0);


	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow.. [bpp:%d]", TTF_SurfaceShadow->format->BytesPerPixel);
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text.. [bpp:%d]", TTF_SurfaceText->format->BytesPerPixel);
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label.height = h;
	g_ctx.label.width = frame_width;
	int label_x = 0;
	int label_y = frame_height - h - offset;

	GL_InitLabelRect(label_x, label_y);

	GL_InitTextTexture(surf);

	SDL_FreeSurface(surf);
	SDL_FreeSurface(temp2);

	LOG_INFO( "created TrueType Text Overlay [pos: x=%d y=%d][size: %d x %d][%s][band RGBA: %d,%d,%d,%d][text RGBA: %d,%d,%d,%d][text shadow RGBA: %d,%d,%d,%d]", label_x, label_y, frame_width, h, text.c_str(), backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a, foregroundColor.r, foregroundColor.g, foregroundColor.b, foregroundColor.a, shadowColor.r, shadowColor.g, shadowColor.b, shadowColor.a);
	return true;
}

bool GL_InitText1RowTransparent(){ //LABEL_POLICY_1ROW_TRANSPARENT 1 
	if(g_config.label1.empty()){
		GL_InitTextTexture(NULL);
		return false;
	}
	std::string text = std::string(" ") + g_config.label1;

	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}
	g_ctx.label.width = frame_width;
//	g_ctx.label.height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label.height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label.height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)((fontsize/10.0) + 0.5); 

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_INFO( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);	

	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	foregroundColor.a = g_config.text_color.A; 
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.a = g_config.shadow_color.A; 

	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		TTF_CloseFont(ttfont);
		return false;	
	}	
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText, 255);
	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
//	SDL_SetAlpha(TTF_SurfaceShadow, 0, 0);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow, 255);

	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, frame_height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, frame_width - offset_x);

	// create new image with alpha
	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, frame_width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );


	Uint32 transparentColor = SDL_MapRGBA(temp2->format, 
								(shadowColor.r < 128) ? (shadowColor.r+40) : (shadowColor.r-40), 
								(shadowColor.g < 128) ? (shadowColor.g+40) : (shadowColor.g-40),
								(shadowColor.b < 128) ? (shadowColor.b+40) : (shadowColor.b-40),
								0);
	SDL_FillRect(temp2, NULL, transparentColor);


//	SDL_Surface *surf = SDL_DisplayFormatAlpha(temp2);
	SDL_Surface *surf = SDL_ConvertSurfaceFormat(temp2, SDL_PIXELFORMAT_ARGB8888, 0);
	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x + shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow..");
//	if(!SDL_BlitNonTransparent(surf, TTF_SurfaceShadow, rc.x, rc.y))
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text..");
	if(!SDL_BlitNonTransparent(surf, TTF_SurfaceText, rc.x, rc.y))
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceText failed");


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label.height = h;
	g_ctx.label.width = frame_width;
	int label_x = 0;
	int label_y = frame_height - h - offset;

	GL_InitLabelRect(label_x, label_y);

	GL_InitTextTexture(surf);

	SDL_FreeSurface(surf);
	SDL_FreeSurface(temp2);


	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][text RGBA: %d,%d,%d,%d][shadow RGBA: %d,%d,%d,%d]",  frame_width, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, foregroundColor.a, shadowColor.r, shadowColor.g, shadowColor.b, shadowColor.a);
	return true;
}



bool GL_InitText1RowWithBackground(){// LABEL_POLICY_1ROW_WITH_BACK 4
	if(g_config.label1.empty()){
		GL_InitTextTexture(NULL);
		return false;
	}

	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}
	g_ctx.label.width = frame_width;
//	g_ctx.label.height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label.height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label.height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)((fontsize/10.0) + 0.5); 

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_INFO( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);

	std::string text = std::string(" ") + g_config.label1 + std::string(" ");

	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B;
	foregroundColor.a = g_config.text_color.A;
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.a = g_config.shadow_color.A;
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.a = g_config.background_color.A;


	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());
		TTF_CloseFont(ttfont);
		return false;	
	}	
	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		TTF_CloseFont(ttfont);
		return false;	
	}
//	SDL_SetAlpha(TTF_SurfaceText, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText, 255);
//	SDL_SetColorKey(TTF_SurfaceText, SDL_TRUE, SDL_MapRGBA(TTF_SurfaceText->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a));
//	SDL_SetAlpha(TTF_SurfaceShadow, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow, 255);
//	SDL_SetColorKey(TTF_SurfaceShadow, SDL_TRUE, SDL_MapRGBA(TTF_SurfaceShadow->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a));

	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, frame_height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, frame_width - offset_x);

	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
	SDL_FillRect(temp2, NULL, SDL_MapRGBA(temp2->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a));
//	SDL_SetAlpha(surf, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(temp2, 255);

	SDL_Surface *surf = SDL_ConvertSurfaceFormat(temp2, SDL_PIXELFORMAT_ARGB8888, 0);


	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow..");
//	if(!SDL_BlitNonTransparent(surf, TTF_SurfaceShadow, rc.x, rc.y))
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text..");
//	if(!SDL_BlitNonTransparent(surf, TTF_SurfaceText, rc.x, rc.y))
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label.height=h;
	g_ctx.label.width=w;
	int label_x=0;
//	g_ctx.label_y=offset;
	int label_y = frame_height - h - offset;

	GL_InitLabelRect(label_x, label_y);

	GL_InitTextTexture(surf);

	SDL_FreeSurface(surf);
	SDL_FreeSurface(temp2);

	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][text RGBA: %d,%d,%d,%d][shadow RGBA: %d,%d,%d,%d][background RGBA: %d,%d,%d,%d]",  frame_width, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, foregroundColor.a, shadowColor.r, shadowColor.g, shadowColor.b, shadowColor.a, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a);
	return true;
}



bool GL_InitText2RowsTransparent(){// LABEL_POLICY_2ROWS_TRANSPARENT 2
	std::string text = g_config.label1;
	if(text.empty()){
		GL_InitTextTexture(NULL);
		return false;
	}

	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}

	std::string row1_text=std::string("");
	std::string row2_text=text;

	try{
		if(!g_config.label2.empty()){
			row1_text = g_config.label2;
			ltrim(row1_text);
			ltrim(row2_text);
		}else{
			ltrim(text);

			//si splitta la stringa in pezzi separati da spazi
			//ci dovrebbero essere almeno 4 chunks
			//es. <A1 km. 343,0 Viadotto Caprenne>
			////////////////////////////////
			std::vector<std::string> chunks;  
			const char* delim = " ";
			char* token; 
			std::string str = text ;
			token = strtok((char*)str.c_str(), delim); 
			while (token != NULL){ 
				chunks.push_back(std::string(token));         
				token = strtok(NULL, delim); 
			} 
			if(chunks.size()<3){
				;//non si fa niente
			}else if(chunks[0].length() >= (text.length()/2)){
				row1_text=chunks[0];
				row2_text=chunks[1];
				for(int i=2; i<chunks.size(); i++){
					row2_text += std::string(" ") + chunks[i];
				}
			}
			else {
				row1_text=std::string("");
				row2_text=std::string("");
				std::string tmp1;
				bool km_found = false;
				bool nkm_found = false;
				for(int i=0; i<chunks.size(); i++){
					tmp1 = to_lowercase(chunks[i]);
					ltrim(tmp1);
					if(tmp1.length()<=0)//il chunk vuoto lo salto
						continue;

					if(!km_found){//dobbiamo ancora trovare la scritta 'km'
						size_t found;
						found = tmp1.find("km");
						if (found!=std::string::npos){
							//ho trovato la scritta 'km': 
							//quindi ora prendo la cifra successiva e spezzo
							km_found=true;
						}
						row1_text += std::string(" ") + chunks[i];
					}else if(!nkm_found){//dobbiamo prendere la cifra con i km
						nkm_found = true;
						row1_text += std::string(" ") + chunks[i];
					}else{//il resto va sulla seconda linea
						row2_text += std::string(" ") + chunks[i];
					}
				}
				ltrim(row1_text);
				ltrim(row2_text);
			}
			////////////////////////////////
		}
	}catch(...){
	}

	if((row1_text.empty())||(row2_text.empty())){
		return GL_InitText1RowTransparent();
	}
	row1_text=std::string(" ") + row1_text;
	row2_text=std::string(" ") + row2_text;

	g_ctx.label.width = frame_width;
//	g_ctx.label.height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label.height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label.height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)((fontsize/10.0) + 0.5); 


	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_INFO( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);		

	SDL_Surface *TTF_SurfaceText1, *TTF_SurfaceShadow1;	
	SDL_Surface *TTF_SurfaceText2, *TTF_SurfaceShadow2;
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	foregroundColor.a = g_config.text_color.A; 
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.a = g_config.shadow_color.A; 


	if(!(TTF_SurfaceText1 = TTF_RenderText_Blended(ttfont, row1_text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}
	if(!(TTF_SurfaceText2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		SDL_FreeSurface(TTF_SurfaceText2);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}
	if(!(TTF_SurfaceShadow1 = TTF_RenderText_Blended(ttfont, row1_text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}
	if(!(TTF_SurfaceShadow2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		SDL_FreeSurface(TTF_SurfaceShadow2);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}
	TTF_CloseFont(ttfont);

	SDL_SetSurfaceAlphaMod(TTF_SurfaceText1, 255);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText2, 255);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow1, 255);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow2, 255);


	int h1 = min(TTF_SurfaceText1->h, frame_height);
	int h2 = min(TTF_SurfaceText2->h, frame_height);
	//l'altezza deve essere pari
	h1 += h1 % 2;
	h2 += h2 % 2;
	int h = h1 + h2 + 2;
	int offset_x = 2;
	int w1 = min(TTF_SurfaceText1->w + 4, frame_width-offset_x);
	int w2 = min(TTF_SurfaceText2->w + 4, frame_width-offset_x);
	int w = max( w1, w2 );

	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	Uint32 transparentColor = SDL_MapRGBA(temp2->format, 
								(shadowColor.r < 128) ? (shadowColor.r+40) : (shadowColor.r-40), 
								(shadowColor.g < 128) ? (shadowColor.g+40) : (shadowColor.g-40),
								(shadowColor.b < 128) ? (shadowColor.b+40) : (shadowColor.b-40),
								0);
	SDL_FillRect(temp2, NULL, transparentColor);
//	SDL_SetAlpha(TTF_SurfaceShadow1, 0, 0);
//	SDL_SetAlpha(TTF_SurfaceShadow2, 0, 0);

//	SDL_Surface* surf = SDL_DisplayFormatAlpha(temp2);
	SDL_Surface *surf = SDL_ConvertSurfaceFormat(temp2, SDL_PIXELFORMAT_ARGB8888, 0);
	SDL_Rect rc;
	rc.h=h1;
	rc.w=w1;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_INFO( "blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow1, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow1 failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_INFO( "blitting text..");
	if(!SDL_BlitNonTransparent(surf, TTF_SurfaceText1, rc.x, rc.y))
//	if(SDL_BlitSurface(surf, NULL, TTF_SurfaceText1, &rc) < 0)
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceText1 failed");


	rc.h=h2;
	rc.w=w2;
	rc.x=offset_x+shadow_distance;
	rc.y=h1 +2 +shadow_distance;

	LOG_INFO( "blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow2, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow2 failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=h1 +2;
	LOG_INFO( "blitting text..");
	if(!SDL_BlitNonTransparent(surf, TTF_SurfaceText2, rc.x, rc.y))
//	if(SDL_BlitSurface(surf, NULL, TTF_SurfaceText2, &rc) < 0)
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceText2 failed");


	SDL_FreeSurface(TTF_SurfaceText1);

	SDL_FreeSurface(TTF_SurfaceText2);
	SDL_FreeSurface(TTF_SurfaceShadow1);
	SDL_FreeSurface(TTF_SurfaceShadow2);


	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label.height=h;
	g_ctx.label.width=w;
	int label_x = 0;
	int label_y = frame_height - h - offset;

	GL_InitLabelRect(label_x, label_y);

	GL_InitTextTexture(surf);

	SDL_FreeSurface(surf);
	SDL_FreeSurface(temp2);

	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][text RGBA: %d,%d,%d,%d][shadow RGBA: %d,%d,%d,%d]",  w, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, foregroundColor.a, shadowColor.r, shadowColor.g, shadowColor.b, shadowColor.a);
	return true;
}

bool GL_InitText2RowsWithBackground(){// LABEL_POLICY_2ROWS_WITH_BACK 5
	if(g_config.label1.empty()){
		GL_InitTextTexture(NULL);
		return false;
	}
	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}

	std::string text = g_config.label1;

	std::string row1_text=std::string("");
	std::string row2_text=text;

	try{
		if(!g_config.label2.empty()){
			row1_text = g_config.label2;
			ltrim(row1_text);
			ltrim(row2_text);
		}else{
			ltrim(text);

			//si splitta la stringa in pezzi separati da spazi
			//ci dovrebbero essere almeno 4 chunks
			//es. <A1 km. 343,0 Viadotto Caprenne>
			////////////////////////////////
			std::vector<std::string> chunks;  
			const char* delim = " ";
			char* token; 
			std::string str = text ;
			token = strtok((char*)str.c_str(), delim); 
			while (token != NULL){ 
				chunks.push_back(std::string(token));         
				token = strtok(NULL, delim); 
			} 
			if(chunks.size()<3){
				;//non si fa niente
			}else if(chunks[0].length() >= (text.length()/2)){
				row1_text=chunks[0];
				row2_text=chunks[1];
				for(int i=2; i<chunks.size(); i++){
					row2_text += std::string(" ") + chunks[i];
				}
			}
			else {
				row1_text=std::string("");
				row2_text=std::string("");
				std::string tmp1;
				bool km_found = false;
				bool nkm_found = false;
				for(int i=0; i<chunks.size(); i++){
					tmp1 = to_lowercase(chunks[i]);
					ltrim(tmp1);
					if(tmp1.length()<=0)//il chunk vuoto lo salto
						continue;

					if(!km_found){//dobbiamo ancora trovare la scritta 'km'
						size_t found;
						found = tmp1.find("km");
						if (found!=std::string::npos){
							//ho trovato la scritta 'km': 
							//quindi ora prendo la cifra successiva e spezzo
							km_found=true;
						}
						row1_text += std::string(" ") + chunks[i];
					}else if(!nkm_found){//dobbiamo prendere la cifra con i km
						nkm_found = true;
						row1_text += std::string(" ") + chunks[i];
					}else{//il resto va sulla seconda linea
						row2_text += std::string(" ") + chunks[i];
					}
				}
				ltrim(row1_text);
				ltrim(row2_text);
			}
			////////////////////////////////
		}
	}catch(...){
	}

	if((row1_text.empty())||(row2_text.empty())){
		return GL_InitText1RowWithBackground();
	}
	row1_text=std::string(" ") + row1_text + std::string(" ");
	row2_text=std::string(" ") + row2_text + std::string(" ");

	g_ctx.label.width = frame_width;
//	g_ctx.label.height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label.height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label.height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)((fontsize/10.0) + 0.5); 

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_INFO( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);

	SDL_Surface *TTF_SurfaceText1, *TTF_SurfaceShadow1;	
	SDL_Surface *TTF_SurfaceText2, *TTF_SurfaceShadow2;
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B;
	foregroundColor.a = g_config.text_color.A;
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.a = g_config.shadow_color.A;
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.a = g_config.background_color.A;

	if(!(TTF_SurfaceText1 = TTF_RenderText_Blended(ttfont, row1_text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	if(!(TTF_SurfaceText2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		SDL_FreeSurface(TTF_SurfaceText2);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	if(!(TTF_SurfaceShadow1 = TTF_RenderText_Blended(ttfont, row1_text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	if(!(TTF_SurfaceShadow2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		SDL_FreeSurface(TTF_SurfaceShadow2);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		TTF_CloseFont(ttfont);
		return false;	
	}

//	SDL_SetAlpha(TTF_SurfaceText1, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText1, 255);
//	SDL_SetColorKey(TTF_SurfaceText1, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceText1->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
//	SDL_SetAlpha(TTF_SurfaceText2, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText2, 255);
//	SDL_SetColorKey(TTF_SurfaceText2, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceText2->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
//	SDL_SetAlpha(TTF_SurfaceShadow1, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow1, 255);
//	SDL_SetColorKey(TTF_SurfaceShadow1, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceShadow1->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
//	SDL_SetAlpha(TTF_SurfaceShadow2, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow2, 255);
//	SDL_SetColorKey(TTF_SurfaceShadow2, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceShadow2->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));


	TTF_CloseFont(ttfont);

	int h1 = min(TTF_SurfaceText1->h, frame_height);
	int h2 = min(TTF_SurfaceText2->h, frame_height);
	//l'altezza deve essere pari
	h1 += h1 % 2;
	h2 += h2 % 2;
	int h = h1 + h2 + 2;
	int offset_x = 2;
	int w1 = min(TTF_SurfaceText1->w + 4, frame_width-offset_x);
	int w2 = min(TTF_SurfaceText2->w + 4, frame_width-offset_x);
	int w = max( w1, w2 );


	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
	SDL_FillRect(temp2, NULL, SDL_MapRGBA(temp2->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a));
//	SDL_SetAlpha(surf, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(temp2, 255);

	SDL_Surface *surf = SDL_ConvertSurfaceFormat(temp2, SDL_PIXELFORMAT_ARGB8888, 0);

	SDL_Rect rc;
	rc.h=h1;
	rc.w=w1;
	rc.x=offset_x + shadow_distance;
	rc.y=shadow_distance;

	LOG_INFO( "blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow1, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow1 failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_INFO( "blitting text..");
	if(SDL_BlitSurface(TTF_SurfaceText1, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText1 failed: %s", SDL_GetError());


	rc.h=h2;
	rc.w=w2;
	rc.x=offset_x + shadow_distance;
	rc.y=h1 +2 + shadow_distance;

	LOG_INFO( "blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow2, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow2 failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=h1 +2;
	LOG_INFO( "blitting text..");
	if(SDL_BlitSurface(TTF_SurfaceText2, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText2 failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText1);
	SDL_FreeSurface(TTF_SurfaceText2);
	SDL_FreeSurface(TTF_SurfaceShadow1);
	SDL_FreeSurface(TTF_SurfaceShadow2);

	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label.height=h;
	g_ctx.label.width=w;
	int label_x = 0;
	int label_y = frame_height - h - offset;

	GL_InitLabelRect(label_x, label_y);

	GL_InitTextTexture(surf);

	SDL_FreeSurface(surf);
	SDL_FreeSurface(temp2);


	LOG_INFO( "created TrueType Text Overlay [pos: x=%d y=%d][size: %d x %d][%s][bg RGBA: %d,%d,%d,%d][text RGBA: %d,%d,%d,%d][text shadow RGBA: %d,%d,%d,%d]", label_x, label_y, frame_width, h, text.c_str(), backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a, foregroundColor.r, foregroundColor.g, foregroundColor.b, foregroundColor.a, shadowColor.r, shadowColor.g, shadowColor.b, shadowColor.a);
	return true;
}


bool GL_InitText1RowWithLowerBand(){// LABEL_POLICY_1ROW_WITH_LOWER_BAND 6
	if(g_config.label1.empty()){
		GL_InitTextTexture(NULL);
		return false;
	}

	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}
	g_ctx.label.width = frame_width;
//	g_ctx.label.height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label.height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);

	LOG_DEBUG( "GL_InitText1RowWithLowerBand (frame %d x %d)(label %d x %d)", frame_width, frame_height, g_ctx.label.width, g_ctx.label.height);

	std::string font = g_config.fontpath;

//	int fontsize = (int) ((g_ctx.label.height * 14.0 / 16.0) + 0.5);
	int fontsize = (int) (g_ctx.label.height);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)((fontsize/10.0) + 0.5); 

	std::string text = std::string(" ") + g_config.label1;

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_DEBUG( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);		

	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;	
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	foregroundColor.a = g_config.text_color.A;
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.a = g_config.shadow_color.A;
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.a = g_config.background_color.A;

//	char lbl[MAX_PATH];
//	sprintf(lbl, "-%c-%c-%c-\0", '€', 0x20AC, 0xe282ac); text = text + std::string(lbl);
//	text = text + std::string("\u20AC-\ue282ac-\0");
	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}	
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText, 255);
	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
//	SDL_SetAlpha(TTF_SurfaceText, SDL_SRCALPHA, 255);
//	SDL_SetColorKey(TTF_SurfaceText, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceText->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
//	SDL_SetAlpha(TTF_SurfaceShadow, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow, 255);
//	SDL_SetColorKey(TTF_SurfaceShadow, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceShadow->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));

	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, frame_height);
//	h += frame_height / 100;
	//l'altezza deve essere pari
	h += (h % 2) + 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, frame_width-offset_x);


	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, frame_width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
	LOG_DEBUG( "GL_InitText1RowWithLowerBand: created %d x %d RGB surface", frame_width, h);

	SDL_FillRect(temp2, NULL, SDL_MapRGBA(temp2->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a));

//	SDL_SetAlpha(surf, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(temp2, 255);

	SDL_Surface *surf = SDL_ConvertSurfaceFormat(temp2, SDL_PIXELFORMAT_ARGB8888, 0);

	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;
//SDL_SRCCOLORKEY, SDL_BLENDMODE_BLEND

//	SDL_SetSurfaceBlendMode(Alpha, SDL_BLENDMODE_BLEND);

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow.. [bpp:%d]", TTF_SurfaceShadow->format->BytesPerPixel);
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=1;
	LOG_DEBUG( "SDL_InitTextBand: blitting text.. [bpp:%d]", TTF_SurfaceText->format->BytesPerPixel);
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	g_ctx.label.height = h;
	g_ctx.label.width = frame_width;
	int label_x = 0;
	int label_y = frame_height - h;

	GL_InitLabelRect(label_x, label_y);

	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	GL_InitTextTexture(surf);

	SDL_FreeSurface(surf);
	SDL_FreeSurface(temp2);

	LOG_INFO( "created TrueType Text Overlay [pos: x=%d y=%d][size: %d x %d][%s][band RGBA: %d,%d,%d,%d][text RGBA: %d,%d,%d,%d][text shadow RGBA: %d,%d,%d,%d]", label_x, label_y, frame_width, h, text.c_str(), backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a, foregroundColor.r, foregroundColor.g, foregroundColor.b, foregroundColor.a, shadowColor.r, shadowColor.g, shadowColor.b, shadowColor.a);
	return true;
}






bool GL_InitPiPTexture(){
	SDL_Surface* surf = SDL_CreateRGBSurface(SDL_SWSURFACE, g_ctx.pip_width, g_ctx.pip_height, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	SDL_FillRect(surf, NULL, SDL_MapRGBA(surf->format, 255, 128, 128, 10));

	if(!glIsTexture(g_ctx.pip.gl_texture)){
		//Create the texture.
		glGenTextures(1 , &g_ctx.pip.gl_texture);
		LOG_INFO( "generated texture [%d] for pip overlay..", g_ctx.pip.gl_texture);
	}

    //Typical texture generation using data from the bitmap.
    glBindTexture(GL_TEXTURE_RECTANGLE_ARB , g_ctx.pip.gl_texture);
	glEnable(GL_BLEND);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    //Linear filtering.
    glTexParameteri(GL_TEXTURE_RECTANGLE_ARB , GL_TEXTURE_MIN_FILTER , GL_LINEAR);
    glTexParameteri(GL_TEXTURE_RECTANGLE_ARB , GL_TEXTURE_MAG_FILTER , GL_LINEAR);


	if(surf->format->BitsPerPixel == 32)
		glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 4, surf->w, surf->h, 0, GL_BGRA, GL_UNSIGNED_BYTE, surf->pixels);
	else
		glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 3, surf->w, surf->h, 0, GL_BGR, GL_UNSIGNED_BYTE, surf->pixels);

	SDL_FreeSurface(surf);

	LOG_INFO( "created Picture in Picture Overlay [size: %d x %d]",  g_ctx.pip_width, g_ctx.pip_height);
	return true;
}



bool GL_InitTextOverlay(){
	if(g_config.label_policy == LABEL_POLICY_NONE){
		return false;
	}

//	if((g_config.label1.empty())&&(g_config.label2.empty()))
	if(g_config.label1.empty())
		return false;
	LOG_DEBUG( "GL_InitTextOverlay..");

	switch(g_config.label_policy)
	{
		case LABEL_POLICY_1ROW_TRANSPARENT:
			GL_InitText1RowTransparent();
			break;
		case LABEL_POLICY_2ROWS_TRANSPARENT:
			GL_InitText2RowsTransparent();
			break;
		case LABEL_POLICY_1ROW_WITH_FLOATING_BAND:
			GL_InitText1RowWithFloatingBand();
			break;
		case LABEL_POLICY_1ROW_WITH_BACK:
			GL_InitText1RowWithBackground();
			break;
		case LABEL_POLICY_2ROWS_WITH_BACK:
			GL_InitText2RowsWithBackground();
			break;
		case LABEL_POLICY_1ROW_WITH_LOWER_BAND:
			GL_InitText1RowWithLowerBand();
			break;

	}

	return true;
}


bool ChangeTextOverlay(std::string newlabel){
	if(g_config.label_policy == LABEL_POLICY_NONE){
		return false;
	}
	if(newlabel.empty())
		return false;

	g_config.label1 = newlabel;
	g_ctx.label_changed=true;
	return true;
}

void GL_ShowPiP(){

	if(g_ctx.pip.gl_texture > 0){
//	 	LOG_INFO( "blitting label..");
		glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.pip.gl_texture);

		glEnable(GL_BLEND);
//		glEnable(GL_BLEND_DST);
		glEnable(GL_ALPHA_TEST);

//		glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
//		glBlendFunc(GL_DST_ALPHA, GL_ZERO);
		glBlendFunc(GL_SRC_ALPHA,GL_SRC_ALPHA);
		glEnable(GL_TEXTURE_RECTANGLE_ARB);
		glBegin(GL_QUADS);
			glTexCoord2i(0,0);
			glVertex2f((GLfloat)g_ctx.pip_x, (GLfloat)g_ctx.pip_y);
			glTexCoord2i(g_ctx.pip_width, 0);
			glVertex2f((GLfloat)(g_ctx.pip_x + g_ctx.pip_width),(GLfloat) g_ctx.pip_y);
			glTexCoord2i(g_ctx.pip_width, g_ctx.pip_height);
			glVertex2f((GLfloat)(g_ctx.pip_x + g_ctx.pip_width), (GLfloat)(g_ctx.pip_y + g_ctx.pip_height));
			glTexCoord2i(0, g_ctx.pip_height);
			glVertex2f((GLfloat)g_ctx.pip_x, (GLfloat)(g_ctx.pip_y + g_ctx.pip_height));
		glEnd();
		glDisable(GL_TEXTURE_RECTANGLE_ARB);
		glDisable(GL_ALPHA_TEST);
		glDisable(GL_BLEND);
//		glDisable(GL_BLEND_DST);
	}


return;

	glViewport(0,0,50,50);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();

	glOrtho(0,50,0,50,-1,1);


	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
	glColor4f(1.0,0.0,0.0, 0.2f);

	glBegin(GL_QUADS);
		glTexCoord2i(0,0);
		glVertex2f((GLfloat)10, (GLfloat)10);
		glTexCoord2i(50, 0);
		glVertex2f((GLfloat)(10 + 50),(GLfloat) 10);
		glTexCoord2i(50, 50);
		glVertex2f((GLfloat)(10 + 50), (GLfloat)(10 + 50));
		glTexCoord2i(0, 50);
		glVertex2f((GLfloat)10, (GLfloat)(10 + 50));
	glEnd();

	//prova picture in picture
//	glRectf(0.0f, 0.0f, (GLfloat)50, (GLfloat)50);

	glDisable(GL_BLEND);
//glClear(GL_COLOR_BUFFER_BIT);
/*
//	glOrtho(0, g_config.width, 0, g_config.height, -1, 1);
*/
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
//	glOrtho(0, g_config.width, 0, g_config.height, -1, 1);
	glOrtho(0, g_config.width, g_config.height, 0, -1, 1);
	glViewport(0, 0, g_config.width, g_config.height);
/*
    glViewport(0,0,50,50);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    glOrtho(0,g_config.width,0,g_config.height,-1,1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glColor4f(1.0,1.0,1.0, 0.8f);
	glRectf(0.0f, 0.0f, (GLfloat)50, (GLfloat)50);
/*
	glBegin(GL_QUADS);
		glTexCoord2f((GLfloat)g_ctx.frame_left, (GLfloat)g_ctx.frame_top);
		glVertex2f(0.0,0.0);
		glTexCoord2f((GLfloat)g_ctx.frame_right, (GLfloat)g_ctx.frame_top);
		glVertex2f((GLfloat)g_config.width, 0.0);
		glTexCoord2f((GLfloat)g_ctx.frame_right, (GLfloat)g_ctx.frame_bottom);
		glVertex2f((GLfloat)g_config.width, (GLfloat)g_config.height);
		glTexCoord2f((GLfloat)g_ctx.frame_left, (GLfloat)g_ctx.frame_bottom);
		glVertex2f(0.0, (GLfloat)g_config.height);
	glEnd();
*/
/*
    glBegin(GL_LINES);
    glVertex2i(0,0);
    glVertex2i(windowWidth,0);
    glVertex2i(windowWidth,0);
    glVertex2i(windowWidth,windowHeight);
    glVertex2i(windowWidth,windowHeight);
    glVertex2i(0,windowHeight);
    glVertex2i(0,windowHeight);
    glVertex2i(0,0);
    glVertex2i(0,600);
    glVertex2i(800,0);
    glEnd();
*/
	/*

*/
}

int curr_ani_x = 0;
void GL_ShowAnimation(){
		int R=255;
		int G=0;
		int B=0;
		float curr_color[4];

		curr_ani_x++;
		if(curr_ani_x >= g_config.width)
			curr_ani_x=0;


		glGetFloatv(GL_CURRENT_COLOR, curr_color);
		glColor4f ((GLfloat)(R/255.0), (GLfloat)(G/255.0), (GLfloat)(B/255.0), 1.0);
		glLineWidth((GLfloat)3);
		glBegin(GL_LINE_LOOP);
			glVertex2f((GLfloat)curr_ani_x, 0.0f);
			glVertex2f((GLfloat)curr_ani_x, (GLfloat) (g_config.height-1.0));
			glVertex2f((GLfloat)curr_ani_x, 0.0f);
		glEnd();
//		glLineWidth(1.0f);
		glColor4f(curr_color[0], curr_color[1], curr_color[2], curr_color[3]);

}


void GL_ShowMask(){
	if(g_ctx.mask.gl_texture > 0){
//	 	LOG_PARANOIC( "blitting mask..");
		glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.mask.gl_texture);

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		glEnable(GL_TEXTURE_RECTANGLE_ARB);
		glBegin(GL_QUADS);


		glTexCoord2i(0,0);
		glVertex2f((GLfloat)(0), (GLfloat)(0));
		glTexCoord2i(g_ctx.mask.width, 0);
		glVertex2f((GLfloat)(g_config.width), (GLfloat)(0));
		glTexCoord2i(g_ctx.mask.width, g_ctx.mask.height);
		glVertex2f((GLfloat)(g_config.width), (GLfloat)(g_config.height));
		glTexCoord2i(0, g_ctx.mask.height);
		glVertex2f((GLfloat)(0), (GLfloat)(g_config.height));

		glEnd();
		glDisable(GL_TEXTURE_RECTANGLE_ARB);
		glDisable(GL_BLEND);
	}
}




void GL_ShowLogo(){
	if(g_ctx.logo.gl_texture > 0){
		if(g_config.bLogoBlink){
			time_t now = time(NULL);
			if(now % 2) return;
		}

//	 	LOG_PARANOIC( "blitting logo..");
		glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.logo.gl_texture);

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		glEnable(GL_TEXTURE_RECTANGLE_ARB);
		glBegin(GL_QUADS);


		glTexCoord2i(0,0);
		glVertex2f((GLfloat)(g_ctx.logo.gl_rect.left), 
					(GLfloat)(g_ctx.logo.gl_rect.top));
		glTexCoord2i(g_ctx.logo.width, 0);
		glVertex2f((GLfloat)(g_ctx.logo.gl_rect.right), 
					(GLfloat)(g_ctx.logo.gl_rect.top));
		glTexCoord2i(g_ctx.logo.width, g_ctx.logo.height);
		glVertex2f((GLfloat)(g_ctx.logo.gl_rect.right), 
				   (GLfloat)(g_ctx.logo.gl_rect.bottom));
		glTexCoord2i(0, g_ctx.logo.height);
		glVertex2f((GLfloat)(g_ctx.logo.gl_rect.left), 
				   (GLfloat)(g_ctx.logo.gl_rect.bottom));

		glEnd();
		glDisable(GL_TEXTURE_RECTANGLE_ARB);
		glDisable(GL_BLEND);
	}
}





void GL_ShowLabel(){
	if(g_ctx.label_changed)
	{
		switch(g_config.label_policy)
		{
			case LABEL_POLICY_1ROW_TRANSPARENT:
				GL_InitText1RowTransparent();
				break;
			case LABEL_POLICY_2ROWS_TRANSPARENT:
				GL_InitText2RowsTransparent();
				break;
			case LABEL_POLICY_1ROW_WITH_FLOATING_BAND:
				GL_InitText1RowWithFloatingBand();
				break;
			case LABEL_POLICY_1ROW_WITH_BACK:
				GL_InitText1RowWithBackground();
				break;
			case LABEL_POLICY_2ROWS_WITH_BACK:
				GL_InitText2RowsWithBackground();
				break;
			case LABEL_POLICY_1ROW_WITH_LOWER_BAND:
				GL_InitText1RowWithLowerBand();
				break;
		}
		g_ctx.label_changed=false;
	}
	if(g_ctx.label.gl_texture > 0){
//	 	LOG_PARANOIC( "blitting label..");
		glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.label.gl_texture);

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

		glEnable(GL_TEXTURE_RECTANGLE_ARB);
		glBegin(GL_QUADS);

		glTexCoord2i(0,0);
		glVertex2f(g_ctx.label.gl_rect.left, g_ctx.label.gl_rect.top);
		glTexCoord2i(g_ctx.label.width, 0);
		glVertex2f(g_ctx.label.gl_rect.right, g_ctx.label.gl_rect.top);
		glTexCoord2i(g_ctx.label.width, g_ctx.label.height);
		glVertex2f(g_ctx.label.gl_rect.right, g_ctx.label.gl_rect.bottom);
		glTexCoord2i(0, g_ctx.label.height);
		glVertex2f(g_ctx.label.gl_rect.left, g_ctx.label.gl_rect.bottom);

		glEnd();
		glDisable(GL_TEXTURE_RECTANGLE_ARB);
		glDisable(GL_BLEND);
	}
}

void GL_ShowBorder(){
	if(g_config.border_size > 0){
		int R=g_config.border_color.R;
		int G=g_config.border_color.G;
		int B=g_config.border_color.B;
		float curr_color[4];

//		glEnable(GL_BLEND);
//		glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

//		glDisable(GL_TEXTURE_RECTANGLE_ARB);


		glGetFloatv(GL_CURRENT_COLOR, curr_color);
		glColor4f ((GLfloat)(R/255.0), (GLfloat)(G/255.0), (GLfloat)(B/255.0), 1.0);
//		glLineWidth((GLfloat)g_config.border_size);
		glBegin(GL_LINE_LOOP);
			glVertex2f(1.0, 0.0);
			glVertex2f(1.0,(GLfloat) (g_config.height-1.0));
			glVertex2f((GLfloat)g_config.width, (GLfloat) (g_config.height-1.0));
			glVertex2f((GLfloat)g_config.width, 0.0);
		glEnd();
//		glLineWidth(1.0f);
		glColor4f(curr_color[0], curr_color[1], curr_color[2], curr_color[3]);
//		glDisable(GL_BLEND);
	}
}


void GL_SaveShot(){
	if (g_config.screenshot.empty())
		return;

	time_t entry = time(NULL);
	if (entry - g_timeSaveScreenshot <= g_config.screenshotFreq)
		return;

 	LOG_DEBUG( "saving screenshot..");
	CxImage img;

	if(g_ctx.screenshot_surf){
		glReadPixels(0, 0, g_ctx.screenshot_surf->w, g_ctx.screenshot_surf->h, GL_BGRA, GL_UNSIGNED_BYTE, g_ctx.screenshot_surf->pixels);
		img.CreateFromArray((BYTE*)g_ctx.screenshot_surf->pixels, 
							g_ctx.screenshot_surf->w, 
							g_ctx.screenshot_surf->h, 
							g_ctx.screenshot_surf->format->BitsPerPixel,
							g_ctx.screenshot_surf->pitch,
							false);
	}

	if(img.IsValid())
	{
		std::string shotpath = g_config.screenshot;
		if((g_ctx.nSnapshotHeight != g_ctx.screenshot_surf->h)||(g_ctx.nSnapshotWidth != g_ctx.screenshot_surf->w)){
			CxImage scaled_img;
			img.Resample(g_ctx.nSnapshotWidth, g_ctx.nSnapshotHeight, 2, &scaled_img);
			if(scaled_img.Save(shotpath.c_str()))
			{
				LOG_VERBOSE( "image %s saved", g_config.screenshot.c_str());
			}
			else
			{
				LOG_WARNING( "save image %s failed", shotpath.c_str());
			}

			if(!g_config.thumb.empty()){
				RGBQUAD q={128,128,128,0};
				if(scaled_img.Thumbnail((scaled_img.GetWidth()/2), (scaled_img.GetHeight()/2), q)){
					shotpath = g_config.thumb;
					if(scaled_img.Save(shotpath.c_str()))
					{
						LOG_VERBOSE( "image %s saved", g_config.thumb.c_str());
					}
					else
					{
						LOG_WARNING( "save image %s failed", shotpath.c_str());
					}
				}
				else
				{
					LOG_INFO( "thumbnail image not valid");
				}
			}
		}else{
			if(img.Save(shotpath.c_str()))
			{
				LOG_VERBOSE( "image %s saved", g_config.screenshot.c_str());
			}
			else
			{
				LOG_WARNING( "save image %s failed", shotpath.c_str());
			}

			if(!g_config.thumb.empty()){
				RGBQUAD q={128,128,128,0};
				if(img.Thumbnail((img.GetWidth()/2), (img.GetHeight()/2), q)){
					shotpath = g_config.thumb;
					if(img.Save(shotpath.c_str()))
					{
						LOG_VERBOSE( "image %s saved", g_config.thumb.c_str());
					}
					else
					{
						LOG_WARNING( "save image %s failed", shotpath.c_str());
					}
				}
				else
				{
					LOG_INFO( "thumbnail image not valid");
				}
			}
		}

	}
	else
	{
		LOG_INFO( "preview image not valid");
	}
	g_timeSaveScreenshot = time(NULL);
	LOG_DEBUG( "GL_SaveShot duration: %ld millis", g_timeSaveScreenshot - entry);
}



void GL_ShowSplash(){
	if(g_ctx.splash.gl_texture > 0){
#ifdef LOG_ALL
	 	LOG_PARANOIC( "blitting splash image..");
#endif



		// GL_TEXTURE_RECTANGLE al posto di GL_TEXTURE_RECTANGLE_ARB
		glBindTexture(GL_TEXTURE_RECTANGLE, g_ctx.splash.gl_texture);

		glEnable(GL_TEXTURE_RECTANGLE);

		glBegin(GL_QUADS);
			glTexCoord2i(0,0);
			glVertex2f(0.0,0.0);
			glTexCoord2i(g_ctx.splash.width, 0);
			glVertex2f((GLfloat)g_config.width, 0.0);
			glTexCoord2i(g_ctx.splash.width, g_ctx.splash.height);
			glVertex2f((GLfloat)g_config.width, (GLfloat)g_config.height);
			glTexCoord2i(0, g_ctx.splash.height);
			glVertex2f(0.0, (GLfloat)g_config.height);
		glEnd();

		glDisable(GL_TEXTURE_RECTANGLE_ARB);

		GL_ShowLabel();

		GL_ShowBorder();

//		glFlush();

		GL_SaveShot();

	    //Update screen
	    SDL_GL_SwapWindow(g_pWindow);

	}else
	 	LOG_ERROR( "none splash image to display");
}

void GL_InitSplashTexture(){
	std::string splashdir = g_config.splashImgDir;
	std::string splashpath = "";
	SDL_Surface *textureImage = NULL;
	if(splashdir == ""){
		splashpath = std::string("./splash.bmp");
		textureImage = SDL_LoadBMP ( splashpath.c_str() );
	}else{
		splashpath = splashdir + std::string("splash.bmp");
		textureImage = SDL_LoadBMP ( splashpath.c_str() );
		if (( !textureImage )&&(g_config.splashImgDir != std::string("./"))){
			LOG_INFO( "SDL_LoadBMP [%s] failed: %s; retry with default", splashpath.c_str(), SDL_GetError () );
			splashpath = std::string("./splash.bmp");
			textureImage = SDL_LoadBMP ( splashpath.c_str() );
		}
	}

	if ( !textureImage ){
		LOG_INFO( "SDL_LoadBMP [%s] failed: %s", splashpath.c_str(), SDL_GetError () );
	}else{
        //Create the texture.
		glGenTextures(1 , &g_ctx.splash.gl_texture);
		LOG_DEBUG( "generated texture [%d] for splash screen..", g_ctx.splash.gl_texture);
        //Typical texture generation using data from the bitmap.
        glBindTexture(GL_TEXTURE_RECTANGLE_ARB , g_ctx.splash.gl_texture);
		g_ctx.splash.width=textureImage->w;
		g_ctx.splash.height=textureImage->h;

		LOG_INFO(  "SDL_LoadBMP [%s] [%d x %d][%d BitsPerPixel][%d BytesPerPixel]", splashpath.c_str(), textureImage->w, textureImage->h, textureImage->format->BitsPerPixel, textureImage->format->BytesPerPixel);

        //Linear filtering.
		glTexParameteri(GL_TEXTURE_RECTANGLE_ARB , GL_TEXTURE_MIN_FILTER , GL_LINEAR);
        glTexParameteri(GL_TEXTURE_RECTANGLE_ARB , GL_TEXTURE_MAG_FILTER , GL_LINEAR);

        //Generate the texture.
		if(textureImage->format->BitsPerPixel == 32)
			glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 3, textureImage->w, textureImage->h, 0, GL_BGRA, GL_UNSIGNED_BYTE, textureImage->pixels);
		else
			glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 3, textureImage->w, textureImage->h, 0, GL_BGR, GL_UNSIGNED_BYTE, textureImage->pixels);

		SDL_FreeSurface(textureImage);
	}
}

void GL_InitLogoTexture(){
//return;
	std::string logopath = g_config.logoImgPath;
	SDL_Surface *textureImage = NULL;
	textureImage = IMG_Load(logopath.c_str());
//	textureImage = SDL_LoadBMP ( logopath.c_str() );

	if ( !textureImage ){
		LOG_INFO( "IMG_Load [%s] failed: %s", logopath.c_str(), SDL_GetError () );
	}else{
//		textureImage->format->Amask = 0xFF000000;  //???????????
//		textureImage->format->Ashift = 24;  //??????????????
//		SDL_SetAlpha(textureImage, SDL_SRCALPHA, 255);
//		SDL_SetColorKey(textureImage, SDL_SRCCOLORKEY, SDL_MapRGB(textureImage->format, 255, 255, 255));


		g_ctx.logo.width=textureImage->w;
		g_ctx.logo.height=textureImage->h;

		//le dimensioni del logo vengono accordate in rapporto ad un video largo 800 pixel
		switch(g_config.logoPosition){ 
			case LOGO_TOP_LEFT:
				g_ctx.logo.gl_rect.top = 0;
				g_ctx.logo.gl_rect.left = 0;
				g_ctx.logo.gl_rect.bottom = g_ctx.logo.height * (g_config.width / 800.0);
				g_ctx.logo.gl_rect.right = g_ctx.logo.width * (g_config.width / 800.0);
				break;
			case LOGO_TOP_RIGHT:
			default:
				g_ctx.logo.gl_rect.top = 0;
				g_ctx.logo.gl_rect.left = g_config.width - (g_ctx.logo.width * (g_config.width / 800.0));
				g_ctx.logo.gl_rect.bottom = g_ctx.logo.height * (g_config.width / 800.0);
				g_ctx.logo.gl_rect.right = g_config.width;
				break;
			case LOGO_BOTTOM_LEFT:
				g_ctx.logo.gl_rect.top =  g_config.height - g_ctx.logo.height * (g_config.width / 800.0);
				g_ctx.logo.gl_rect.left = 0;
				g_ctx.logo.gl_rect.bottom = g_config.height;
				g_ctx.logo.gl_rect.right = g_ctx.logo.width * (g_config.width / 800.0);
				break;
			case LOGO_BOTTOM_RIGHT:
				g_ctx.logo.gl_rect.top = g_config.height - g_ctx.logo.height * (g_config.width / 800.0);
				g_ctx.logo.gl_rect.left = g_config.width - (g_ctx.logo.width * (g_config.width / 800.0));
				g_ctx.logo.gl_rect.bottom = g_config.height;
				g_ctx.logo.gl_rect.right = g_config.width;
				break;
		}

		LOG_INFO(  "IMG_Load [%s] [%d x %d][%d BitsPerPixel][%d BytesPerPixel]", logopath.c_str(), textureImage->w, textureImage->h, textureImage->format->BitsPerPixel, textureImage->format->BytesPerPixel);
		LOG_INFO(  "GL_InitLogoTexture [logoPosition:%d] [top:%f, left:%f, bottom:%f, right:%f]", g_config.logoPosition, g_ctx.logo.gl_rect.top, g_ctx.logo.gl_rect.left, g_ctx.logo.gl_rect.bottom, g_ctx.logo.gl_rect.right);
 


		SDL_PixelFormat pf;
		pf.palette = 0;
		pf.BitsPerPixel = 32;
		pf.BytesPerPixel = 4;
		pf.Bshift = pf.Rloss = pf.Gloss = pf.Bloss = pf.Aloss = 0;
		pf.Bmask = 0x000000ff;
		pf.Gshift = 8;
		pf.Gmask = 0x0000ff00;
		pf.Rshift = 16;
		pf.Rmask = 0x00ff0000;
		pf.Ashift = 24;
		pf.Amask = 0xff000000;

		SDL_Surface* glSurface = SDL_ConvertSurface(textureImage, &pf, SDL_SWSURFACE);

		//Create the texture.
		glGenTextures(1 , &g_ctx.logo.gl_texture);
		LOG_DEBUG( "generated texture [%d] for logo..", g_ctx.logo.gl_texture);
        //Typical texture generation using data from the image.
        glBindTexture(GL_TEXTURE_RECTANGLE_ARB , g_ctx.logo.gl_texture);

		glEnable(GL_BLEND);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

        //Linear filtering.
		glTexParameteri(GL_TEXTURE_RECTANGLE_ARB , GL_TEXTURE_MIN_FILTER , GL_LINEAR);
        glTexParameteri(GL_TEXTURE_RECTANGLE_ARB , GL_TEXTURE_MAG_FILTER , GL_LINEAR);

		glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 4, textureImage->w, textureImage->h, 0, GL_BGRA, GL_UNSIGNED_BYTE, glSurface->pixels);

		glDisable(GL_BLEND);
		glDisable(GL_TEXTURE_RECTANGLE_ARB);
		SDL_FreeSurface(glSurface);
		SDL_FreeSurface(textureImage);

	}
}

void GL_InitMaskTexture(){
	std::string maskpath = g_config.maskImgPath;
	SDL_Surface *textureImage = NULL;
	textureImage = IMG_Load(maskpath.c_str());

	if ( !textureImage ){
		LOG_INFO( "IMG_Load [%s] failed: %s", maskpath.c_str(), SDL_GetError () );
	}else{
		g_ctx.mask.width=textureImage->w;
		g_ctx.mask.height=textureImage->h;

		LOG_INFO(  "IMG_Load [%s] [%d x %d][%d BitsPerPixel][%d BytesPerPixel]", maskpath.c_str(), textureImage->w, textureImage->h, textureImage->format->BitsPerPixel, textureImage->format->BytesPerPixel);

		SDL_PixelFormat pf;
		pf.palette = 0;
		pf.BitsPerPixel = 32;
		pf.BytesPerPixel = 4;
		pf.Bshift = pf.Rloss = pf.Gloss = pf.Bloss = pf.Aloss = 0;
		pf.Bmask = 0x000000ff;
		pf.Gshift = 8;
		pf.Gmask = 0x0000ff00;
		pf.Rshift = 16;
		pf.Rmask = 0x00ff0000;
		pf.Ashift = 24;
		pf.Amask = 0xff000000;

		SDL_Surface* glSurface = SDL_ConvertSurface(textureImage, &pf, SDL_SWSURFACE);

		//Create the texture.
		glGenTextures(1 , &g_ctx.mask.gl_texture);
		LOG_DEBUG( "generated texture [%d] for mask..", g_ctx.mask.gl_texture);
        //Typical texture generation using data from the image.
        glBindTexture(GL_TEXTURE_RECTANGLE_ARB , g_ctx.mask.gl_texture);

		glEnable(GL_BLEND);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

        //Linear filtering.
		glTexParameteri(GL_TEXTURE_RECTANGLE_ARB , GL_TEXTURE_MIN_FILTER , GL_LINEAR);
        glTexParameteri(GL_TEXTURE_RECTANGLE_ARB , GL_TEXTURE_MAG_FILTER , GL_LINEAR);

		glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 4, textureImage->w, textureImage->h, 0, GL_BGRA, GL_UNSIGNED_BYTE, glSurface->pixels);

		glDisable(GL_BLEND);
		glDisable(GL_TEXTURE_RECTANGLE_ARB);
		SDL_FreeSurface(glSurface);
		SDL_FreeSurface(textureImage);

	}
}







bool GL_Configure(int x, int y, int w, int h)
{
	LOG_DEBUG( "GL_Configure..");
	g_ctx.mutex = SDL_CreateMutex();

	// disattiva il cursore del mouse sopra 
	SDL_ShowCursor(SDL_DISABLE);


	int options = 0;
//	options |= SDL_WINDOW_ALLOW_HIGHDPI;
//	if(g_config.bHWaccel){
		LOG_DEBUG( "Abilito l'accelerazione hardware");
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
		options =   SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN;
/*
	}else{
		LOG_DEBUG( "Disabilito l'accelerazione hardware");
//		SDL_GL_SetAttribute(SDL_GL_ACCELERATED_VISUAL, 0);
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 0);
		options =   SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN;
	}
*/
	if(g_config.borderLess)
		options |=   SDL_WINDOW_BORDERLESS;
	LOG_DEBUG(  "Creating video window [x=%d, y=%d, w=%d, h=%d]..", x, y, w, h);
	g_pWindow = SDL_CreateWindow("AutostradeTech Live FFviewer", x, y, w, h, options);
    if(!g_pWindow)
    {
        LOG_ERROR( "cannot create window");
        return false;
    }
/*
	int h1, w1;
	SDL_GetWindowSize(g_pWindow, &w1, &h1);
	LOG_DEBUG(  "SDL_GetWindowSize [w=%d, h=%d]..", w1, h1);
	SDL_GL_GetDrawableSize(g_pWindow, &w1, &h1);
	LOG_DEBUG(  "SDL_GL_GetDrawableSize [w=%d, h=%d]..", w1, h1);
*/

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetSwapInterval(0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    //VLC opengl context needs to be shared with SDL context
//    SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
	g_GLContext = SDL_GL_CreateContext(g_pWindow);


//	g_pRenderer = SDL_CreateRenderer( g_pWindow, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_TARGETTEXTURE);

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

	if(!GL_Init()){
      // Problem: glewInit failed, something is seriously wrong.
      LOG_ERROR( "GL_Init failed" );
	  return false;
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
	LOG_PARANOIC("GL_Configure exit");
	return true;
}


