
#pragma once

#include "stdafx.h"
#include "sdl_utils.h"
#include "xviewer_common.h"
#include "common_utils.h"
#include "GLFont/GLFont.h"
#include "GLFont/StaticFontHeader.h"
#include "SDL_image.h"

GLFont* g_font = NULL;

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

const GLcharARB *g_from_planar_NV12_to_RGBA_shader=
	"#version 120\n"
    // ITU-R BT.709 color standard for HDTV 
    "const vec3 BT709_bias = vec3 (0.0, -0.5, -0.5);"
    "const mat3 BT709 = mat3 (1.0000,  0.0000,  1.4022,"
    "                         1.0000, -0.3456, -0.7145,"
    "                         1.0000,  1.7710,  0.0000);"

    "const mat3 NV12 = mat3 (1.0000,  0.0000,  1.13983,"
    "                         1.0000, -0.39465, -0.58060,"
    "                         1.0000,  2.03211,  0.0000);"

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
	"  color[Y] = texture2DRect(Ytex,vec2(nx,ny)).r + BT709_bias.x;\n"
	"  color[Cb] = texture2DRect(CbCrtex,vec2(nx/2.0,ny/2.0)).r + BT709_bias.y;\n"
	"  color[Cr] = texture2DRect(CbCrtex,vec2(nx/2.0,ny/2.0)).a + BT709_bias.z;\n"
	"  gl_FragColor = vec4(color * BT709, 1.0);\n"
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
	LOG_INFO( "init GLEW..");
    GLenum err = glewInit();
    if (GLEW_OK != err)
    {
      // Problem: glewInit failed, something is seriously wrong.
      LOG_ERROR( "glewInit Error: %s", glewGetErrorString(err));
	  return false;
    }
	LOG_INFO( "glewInit done");
    LOG_NOTICE( "Status: Using GLEW %s", glewGetString(GLEW_VERSION));

	LOG_NOTICE( "init OPENGL [version %s][vendor %s][renderer %s]..", glGetString( GL_VERSION ), glGetString( GL_VENDOR ), glGetString( GL_RENDERER ));

	LOG_NOTICE( "starting GLSL [version %s]..", glGetString( GL_SHADING_LANGUAGE_VERSION ));



	LOG_INFO( "glMatrixMode..");
    glMatrixMode(GL_PROJECTION);
	LOG_INFO( "glLoadIdentity..");
    glLoadIdentity();
//	glOrtho(0, g_config.width, 0, g_config.height, -1, 1);
	LOG_INFO( "glOrtho..");
	glOrtho(0, g_config.width, g_config.height, 0, -1, 1);
	LOG_INFO( "glViewport..");
	glViewport(0, 0, g_config.width, g_config.height);
//	glScissor(0, 0, g_config.width, g_config.height);



/*
    glEnable(GL_ALPHA_TEST);        
    glEnable(GL_DEPTH_TEST);        
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_LIGHTING);          
    glEnable(GL_LIGHT0); 
    glEnable(GL_BLEND);             
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0, 0, 0, 0);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
*/

	LOG_INFO( "glClearColor..");
	glClearColor((GLclampf)0.1961, (GLclampf)0.1961, (GLclampf)0.1961, (GLclampf)1.0);
	LOG_INFO( "glClear..");
	glClear(GL_COLOR_BUFFER_BIT);




	if(g_config.border_size > 0){
	LOG_INFO( "glLineWidth..");
		glLineWidth((GLfloat)g_config.border_size);
	}

	if(g_config.bShowClock){
		g_font = new GLFont();
		bool ret = g_font->loadFromArray(standardStaticFont, sizeof(standardStaticFont));
		LOG_INFO( "Loaded static font : %d", ret);
//		bool ret = g_font->load("./CALIBRI.TTF");
//		LOG_INFO( "Loaded Calibri font : %d", ret);
	}

    //If everything initialized
	LOG_INFO( "GL_Init exit");
//	Sleep(2000);
    return true;
}



bool GL_InitShader(std::string chroma)
{
	if (GL_TRUE != glewGetExtension( "GL_ARB_fragment_program"))
	{
	   LOG_ERROR( "GL_ARB_fragment_program extension is not available!");
	   return false;
	}

	if (GL_TRUE != glewGetExtension( "GL_ARB_fragment_shader"))
	{
	   LOG_ERROR( "GL_ARB_fragment_shader extension is not available!");
	   return false;
	}

	if (GL_TRUE != glewGetExtension("GL_ARB_vertex_shader"))
	{
	   LOG_ERROR( "GL_ARB_vertex_shader extension is not available!");
	   return false;
	}

	if (GL_TRUE != glewGetExtension( "GL_ARB_shader_objects"))
	{
	   LOG_ERROR( "GL_ARB_shader_objects extension is not available!");
	   return false;
	}
	char *s;
	char *val;
	int i;
    // Set up program objects. 
	LOG_INFO( "creating shader..");
	g_ctx.glsl_PHandle=glCreateProgramObjectARB();
	g_ctx.glsl_FSHandle=glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);

    // Compile the shader. 
//	LOG_INFO( "compiling shader..");
	if((chroma == VLC_CODEC_I420)||(chroma == VLC_CODEC_J420)||(chroma == VLC_CODEC_NV12)){
		//I420 e J420 sono simili, cambia solo il range della luminanza, i piani sono gli stessi
		LOG_INFO( "compiling [%s] shader for [%s] chroma..", "planar_I420_to_RGBA", chroma.c_str());
		glShaderSourceARB(g_ctx.glsl_FSHandle , 1, &g_from_planar_I420_to_RGBA_shader, NULL);
		glCompileShaderARB(g_ctx.glsl_FSHandle);
	}else if(chroma == VLC_CODEC_NV12){
		LOG_INFO( "compiling [%s] shader for [%s] chroma..", "planar_NV12_to_RGBA", chroma.c_str());
		glShaderSourceARB(g_ctx.glsl_FSHandle , 1, &g_from_planar_NV12_to_RGBA_shader, NULL);
		glCompileShaderARB(g_ctx.glsl_FSHandle);
	}else if(chroma == VLC_CODEC_YV12){
		LOG_INFO( "compiling [%s] shader for [%s] chroma..", "planar_YV12_to_RGBA", chroma.c_str());
		glShaderSourceARB(g_ctx.glsl_FSHandle , 1, &g_from_planar_YV12_to_RGBA_shader, NULL);
		glCompileShaderARB(g_ctx.glsl_FSHandle);
	}else if((chroma == VLC_CODEC_YUY2)||(chroma == VLC_CODEC_YUYV)){
		//YUY2 e YUYV sono sinonimi
		LOG_INFO( "compiling [%s] shader for [%s] chroma..", "packed_YUY2_to_RGBA", chroma.c_str());
		glShaderSourceARB(g_ctx.glsl_FSHandle , 1, &g_from_packed_YUY2_to_RGBA_shader, NULL);
		glCompileShaderARB(g_ctx.glsl_FSHandle);
	}else if(chroma == VLC_CODEC_UYVY){
		LOG_INFO( "compiling [%s] shader for [%s] chroma..", "packed_UYVY_to_RGBA", chroma.c_str());
		glShaderSourceARB(g_ctx.glsl_FSHandle , 1, &g_from_packed_UYVY_to_RGBA_shader, NULL);
		glCompileShaderARB(g_ctx.glsl_FSHandle);
	}

    // Print the compilation log. 
    glGetObjectParameterivARB(g_ctx.glsl_FSHandle,GL_OBJECT_COMPILE_STATUS_ARB,&i);
    s=(char*)malloc(32768);
    glGetInfoLogARB(g_ctx.glsl_FSHandle,32768,NULL,s);
	//substitute CR -> SPACE
	while((val=strchr(s,'\n')) != NULL) {
		*val=' ';
	}
    LOG_DEBUG("Compile shader Log: %s", s);
    free(s);


    // Create a complete program object. 
	LOG_INFO( "linking shader..");
    glAttachObjectARB(g_ctx.glsl_PHandle, g_ctx.glsl_FSHandle);
	glDeleteObjectARB(g_ctx.glsl_FSHandle); // Release
	g_ctx.glsl_FSHandle = NULL;

    glLinkProgramARB(g_ctx.glsl_PHandle);

    // And print the link log. 
    s=(char*)malloc(32768);
    glGetInfoLogARB(g_ctx.glsl_PHandle,32768,NULL,s);
	//substitute CR -> SPACE
	while((val=strchr(s,'\n')) != NULL) {
		*val=' ';
	}
    LOG_DEBUG("Link shader Log: %s", s);
    free(s);

	GLint programLinked = 0;
    glGetObjectParameterivARB(g_ctx.glsl_PHandle, GL_OBJECT_LINK_STATUS_ARB, &programLinked);

	if( !programLinked ){
		glDeleteObjectARB(g_ctx.glsl_PHandle);
		g_ctx.glsl_PHandle = NULL;
		return false;
	}

	glUseProgramObjectARB(0);

    //If everything initialized
    return true;
}

bool GL_ShaderAvailable()
{
	if (GL_TRUE != glewGetExtension( "GL_ARB_fragment_program"))
	{
	   LOG_ERROR( "GL_ARB_fragment_program extension is not available!");
	   return false;
	}

	if (GL_TRUE != glewGetExtension( "GL_ARB_fragment_shader"))
	{
	   LOG_ERROR( "GL_ARB_fragment_shader extension is not available!");
	   return false;
	}

	if (GL_TRUE != glewGetExtension("GL_ARB_vertex_shader"))
	{
	   LOG_ERROR( "GL_ARB_vertex_shader extension is not available!");
	   return false;
	}

	if (GL_TRUE != glewGetExtension( "GL_ARB_shader_objects"))
	{
	   LOG_ERROR( "GL_ARB_shader_objects extension is not available!");
	   return false;
	}
	return true;
}

bool GL_InitRGBVideoTexture()
{
	int ret;

	glGenTextures(1, &g_ctx.rgb_texture);
	ret = glGetError();
	if( ret != GL_NO_ERROR ){
		LOG_ERROR( "glGenTextures OPENGL failed %s", gluErrorString(ret));
		return false;
	}
	LOG_DEBUG( "generated video texture [%d] for RGB frames", g_ctx.rgb_texture);
    return true;
}

bool GL_InitPlanarYUVVideoTextures()
{
	int ret;

	if(!g_ctx.y_texture){
		glGenTextures(1, &g_ctx.y_texture);
		ret = glGetError();
		if( ret != GL_NO_ERROR ){
			LOG_ERROR( "glGenTextures OPENGL failed for Y component: %s", gluErrorString(ret));
			return false;
		}
		LOG_DEBUG( "generated video texture [%d] for Y component", g_ctx.y_texture);
	}
	if(!g_ctx.u_texture){
		glGenTextures(1, &g_ctx.u_texture);
		ret = glGetError();
		if( ret != GL_NO_ERROR ){
			LOG_ERROR( "glGenTextures OPENGL failed for U component: %s", gluErrorString(ret));
			return false;
		}
		LOG_DEBUG( "generated video texture [%d] for U component", g_ctx.u_texture);
	}
	if(!g_ctx.v_texture){
		glGenTextures(1, &g_ctx.v_texture);
		ret = glGetError();
		if( ret != GL_NO_ERROR ){
			LOG_ERROR( "glGenTextures OPENGL failed for V component: %s", gluErrorString(ret));
			return false;
		}
		LOG_DEBUG( "generated video texture [%d] for V component", g_ctx.v_texture);
	}
    return true;
}

bool GL_InitPackedYUVVideoTextures()
{
	int ret;

	if(!g_ctx.y_texture){
		glGenTextures(1, &g_ctx.y_texture);
		ret = glGetError();
		if( ret != GL_NO_ERROR ){
			LOG_ERROR( "glGenTextures OPENGL failed for Y component: %s", gluErrorString(ret));
			return false;
		}
		LOG_DEBUG( "generated video texture [%d] for Y component", g_ctx.y_texture);
	}
	if(!g_ctx.cbcr_texture){
		glGenTextures(1, &g_ctx.cbcr_texture);
		ret = glGetError();
		if( ret != GL_NO_ERROR ){
			LOG_ERROR( "glGenTextures OPENGL failed for CbCr component: %s", gluErrorString(ret));
			return false;
		}
		LOG_DEBUG( "generated video texture [%d] for CbCr component", g_ctx.cbcr_texture);
	}
    return true;
}

// Load a texture
bool GL_LoadVideoTexture(CVlcPlayer* pPlayer) {
//return true;
	if(!pPlayer)
		return false;
	if(pPlayer->put_count <= pPlayer->get_count){
#ifdef LOG_ALL
		LOG_PARANOIC( "GL_LoadVideoTexture skip: [put %ld][get %ld] %ld", pPlayer->put_count, pPlayer->get_count, pPlayer->put_count);
#endif
		return false;
	}
#ifdef LOG_ALL
	LOG_PARANOIC(  "GL_LoadVideoTexture: loop %ld", mainIndex);
#endif
	
	if((pPlayer->chroma == VLC_CODEC_I420) || (pPlayer->chroma == VLC_CODEC_J420) || (pPlayer->chroma == VLC_CODEC_YV12) || (pPlayer->chroma == VLC_CODEC_NV12)){
		if(!g_ctx.glsl_PHandle){
			if(!GL_InitShader(pPlayer->chroma))
				return false;
			g_ctx.chroma = pPlayer->chroma;
		}
		glUseProgramObjectARB(g_ctx.glsl_PHandle);

		if((!g_ctx.y_texture)||(!g_ctx.u_texture)||(!g_ctx.v_texture)){
			//Initialize OpenGL textures
			if(!GL_InitPlanarYUVVideoTextures())
				return false;
			LOG_DEBUG( "init texture [%s]", pPlayer->chroma.c_str());

			// This might not be required, but should not hurt. 
			glEnable(GL_TEXTURE_RECTANGLE_ARB);

			glActiveTexture(GL_TEXTURE1); //Activate texture unit 1
			int i=glGetUniformLocationARB(g_ctx.glsl_PHandle, "Utex");
			glUniform1iARB(i, 1);  // Bind Utex to texture unit 1
			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.u_texture);

			glActiveTexture(GL_TEXTURE2); //Activate texture unit 2
			i=glGetUniformLocationARB(g_ctx.glsl_PHandle, "Vtex");
			glUniform1iARB(i, 2);  // Bind Vtex to texture unit 2
			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.v_texture);

			glActiveTexture(GL_TEXTURE0); //Activate texture unit 0
			i=glGetUniformLocationARB(g_ctx.glsl_PHandle, "Ytex");
			glUniform1iARB(i, 0);  // Bind Ytex to texture unit 0
			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.y_texture);
		}
		pPlayer->get_count = pPlayer->put_count;
		SDL_LockMutex(pPlayer->mutex);
		if((pPlayer->planar_buffer)&&((pPlayer->planar_buffer->pixels))){

			// This might not be required, but should not hurt. 
			glEnable(GL_TEXTURE_RECTANGLE_ARB);

			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.u_texture);
			glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, GL_LUMINANCE, pPlayer->planar_buffer->pitch[1], pPlayer->planar_buffer->lines[1], 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, pPlayer->planar_buffer->pixels[1]);

			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.v_texture);
			glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, GL_LUMINANCE, pPlayer->planar_buffer->pitch[2], pPlayer->planar_buffer->lines[2], 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, pPlayer->planar_buffer->pixels[2]);

			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.y_texture);
			glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
			glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, GL_LUMINANCE, pPlayer->planar_buffer->pitch[0], pPlayer->planar_buffer->lines[0], 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, pPlayer->planar_buffer->pixels[0]);
		}
		SDL_UnlockMutex(pPlayer->mutex);
		glUseProgramObjectARB(0);
	}
/*
	else if(pPlayer->chroma == VLC_CODEC_NV12){
		if(!g_ctx.glsl_PHandle){
			if(!GL_InitShader(pPlayer->chroma))
				return false;
			g_ctx.chroma = pPlayer->chroma;
		}
		glUseProgramObjectARB(g_ctx.glsl_PHandle);

		if((!g_ctx.y_texture)||(!g_ctx.cbcr_texture)){
			//Initialize OpenGL textures
			if(!GL_InitPackedYUVVideoTextures())
				return false;
			LOG_DEBUG( "init texture [%s]", pPlayer->chroma.c_str());

			glActiveTexture(GL_TEXTURE1); //Activate texture unit 1
			int i=glGetUniformLocationARB(g_ctx.glsl_PHandle, "CbCrtex");
			glUniform1iARB(i, 1);  // Bind Utex to texture unit 1
			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.cbcr_texture);

			glActiveTexture(GL_TEXTURE0); //Activate texture unit 0
			i=glGetUniformLocationARB(g_ctx.glsl_PHandle, "Ytex");
			glUniform1iARB(i, 0);  // Bind Ytex to texture unit 0
			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.y_texture);
		}
		pPlayer->get_count = pPlayer->put_count;
		SDL_LockMutex(pPlayer->mutex);
		if((pPlayer->planar_buffer)&&((pPlayer->planar_buffer->pixels))){

			// This might not be required, but should not hurt. 
			glEnable(GL_TEXTURE_RECTANGLE_ARB);

			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.u_texture);
			glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, GL_LUMINANCE_ALPHA, pPlayer->planar_buffer->pitch[1], pPlayer->planar_buffer->lines[1], 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, pPlayer->planar_buffer->pixels[1]);

			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.y_texture);
			glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
			glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, GL_LUMINANCE, pPlayer->planar_buffer->pitch[0], pPlayer->planar_buffer->lines[0], 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, pPlayer->planar_buffer->pixels[0]);
		}
		SDL_UnlockMutex(pPlayer->mutex);
		glUseProgramObjectARB(0);
	}
*/
	else if((pPlayer->chroma == VLC_CODEC_YUYV) || (pPlayer->chroma == VLC_CODEC_YUY2) || (pPlayer->chroma == VLC_CODEC_UYVY)){
		if(!g_ctx.glsl_PHandle){
			if(!GL_InitShader(pPlayer->chroma))
				return false;
			g_ctx.chroma = pPlayer->chroma;
		}
		glUseProgramObjectARB(g_ctx.glsl_PHandle);

		SDL_LockMutex(pPlayer->mutex);
		if(pPlayer->packed_surf){
			SDL_LockSurface(pPlayer->packed_surf);
			// This might not be required, but should not hurt. 
			glEnable(GL_TEXTURE_RECTANGLE_ARB);
			if((!g_ctx.y_texture)||(!g_ctx.cbcr_texture)){
				//Initialize OpenGL textures
				if(!GL_InitPackedYUVVideoTextures()){
					SDL_UnlockSurface(pPlayer->packed_surf);
					SDL_UnlockMutex(pPlayer->mutex);
					return false;
				}
				LOG_DEBUG( "init texture [%s]", pPlayer->chroma.c_str());

				glActiveTexture(GL_TEXTURE1); //Activate texture unit 1
				int i=glGetUniformLocationARB(g_ctx.glsl_PHandle, "CbCrtex");
				glUniform1iARB(i, 1);  // Bind Utex to texture unit 1
				glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.cbcr_texture);

				glActiveTexture(GL_TEXTURE0); //Activate texture unit 0
				i=glGetUniformLocationARB(g_ctx.glsl_PHandle, "Ytex");
				glUniform1iARB(i, 0);  // Bind Ytex to texture unit 0
				glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.y_texture);
			}


			//la texture della crominanza va caricata con le crominanze accorpate, e.g. a 32bit per pixel [Y0 U0 Y1 V0][Y2 U1 Y3 V1]..
			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.cbcr_texture);
			glTexImage2D( GL_TEXTURE_RECTANGLE_ARB, 0, GL_RGBA8, pPlayer->packed_surf->w/2, pPlayer->packed_surf->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pPlayer->packed_surf->pixels );

			//la texture della luminanza va caricata con le luminanze separate, e.g. a 16bit per pixel [Y0 U0][Y1 V0][Y2 U1][Y3 V1]..
			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.y_texture);
			glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
			glTexImage2D( GL_TEXTURE_RECTANGLE_ARB, 0, GL_RG8, pPlayer->packed_surf->w, pPlayer->packed_surf->h, 0, GL_RG, GL_UNSIGNED_BYTE, pPlayer->packed_surf->pixels );

			pPlayer->get_count = pPlayer->put_count;


			SDL_UnlockSurface(pPlayer->packed_surf);
		}
		SDL_UnlockMutex(pPlayer->mutex);
		glUseProgramObjectARB(0);
	}

	else if(pPlayer->chroma == VLC_CODEC_RGB32){
		if(!g_ctx.rgb_texture){
			//Initialize OpenGL
			if(!GL_InitRGBVideoTexture())
				return false;
			LOG_DEBUG( "init texture [%s]", pPlayer->chroma.c_str());
			g_ctx.chroma = pPlayer->chroma;
		}
		if(pPlayer->packed_surf){
			SDL_LockMutex(pPlayer->mutex);
			SDL_LockSurface(pPlayer->packed_surf);
			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.rgb_texture);

			// This might not be required, but should not hurt. 
			glEnable(GL_TEXTURE_RECTANGLE_ARB);
			// This is necessary for non-power-of-two textures
			glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glTexParameteri( GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
			glTexParameteri( GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
			glTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

			glTexImage2D( GL_TEXTURE_RECTANGLE_ARB, 0, 3, pPlayer->packed_surf->w, pPlayer->packed_surf->h, 0, GL_BGRA, GL_UNSIGNED_BYTE, pPlayer->packed_surf->pixels );

			pPlayer->get_count = pPlayer->put_count;
			SDL_UnlockSurface(pPlayer->packed_surf);
			SDL_UnlockMutex(pPlayer->mutex);
//			LOG_VERBOSE( "loaded rgb surf -> texture ");
			return true;
		}	
		return false;
	}
	else if(pPlayer->chroma == VLC_CODEC_RGB16){
		if(!g_ctx.rgb_texture){
			//Initialize OpenGL
			if(!GL_InitRGBVideoTexture())
				return false;
			LOG_DEBUG( "init texture [%s]", pPlayer->chroma.c_str());
			g_ctx.chroma = pPlayer->chroma;
		}
		if(pPlayer->packed_surf){
			SDL_LockMutex(pPlayer->mutex);
			SDL_LockSurface(pPlayer->packed_surf);
			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.rgb_texture);

			// This might not be required, but should not hurt. 
			glEnable(GL_TEXTURE_RECTANGLE_ARB);
			// This is necessary for non-power-of-two textures
			glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glTexParameteri( GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
			glTexParameteri( GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
			glTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

			glTexImage2D( GL_TEXTURE_RECTANGLE_ARB, 0, GL_RGB, pPlayer->packed_surf->w, pPlayer->packed_surf->h, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5_REV, pPlayer->packed_surf->pixels );


			pPlayer->get_count = pPlayer->put_count;
			SDL_UnlockSurface(pPlayer->packed_surf);
			SDL_UnlockMutex(pPlayer->mutex);
//			LOG_VERBOSE( "loaded rgb surf -> texture ");
			return true;
		}	
		return false;
	}
	else
		return false;


	return true;


}


void GL_InitTextTexture(SDL_Surface* surf){
	if(!surf){
		if(g_ctx.label_texture > 0){
			glDeleteTextures(1, &g_ctx.label_texture);
			g_ctx.label_texture=0;
		}
		return;
	}
//	LOG_PARANOIC( "GL_InitTextTexture entry..");


	if(g_ctx.label_texture == 0){
		GLuint t_texture=0;
		//Create the texture.
		glGenTextures(1 , &t_texture);
		LOG_INFO( "generated texture [%d] for text overlay..", t_texture);
		if(t_texture==0){
			LOG_ERROR( "generation texture failed for text overlay.. %s\0", gluErrorString(glGetError()));
			return;
		}else
			g_ctx.label_texture = t_texture;
	}


    //Typical texture generation using data from the bitmap.
    glBindTexture(GL_TEXTURE_RECTANGLE_ARB , g_ctx.label_texture);
	glEnable(GL_BLEND);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    //Linear filtering.
    glTexParameteri(GL_TEXTURE_RECTANGLE_ARB , GL_TEXTURE_MIN_FILTER , GL_LINEAR);
    glTexParameteri(GL_TEXTURE_RECTANGLE_ARB , GL_TEXTURE_MAG_FILTER , GL_LINEAR);


//	LOG_INFO( "surf BitsPerPixel= %d",surf->format->BitsPerPixel);
	if(surf->format->BitsPerPixel == 32){
		glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 4, surf->w, surf->h, 0, GL_BGRA, GL_UNSIGNED_BYTE, surf->pixels);
	}else{
		glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 3, surf->w, surf->h, 0, GL_BGR, GL_UNSIGNED_BYTE, surf->pixels);
	}

	glDisable(GL_BLEND);
	glDisable(GL_TEXTURE_RECTANGLE_ARB);
//	LOG_PARANOIC( "GL_InitTextTexture exit");
}

bool GL_InitText1RowWithLowerBand(){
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
	g_ctx.label_width = frame_width;
//	g_ctx.label_height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label_height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);

	LOG_DEBUG( "GL_InitText1RowWithLowerBand (frame %d x %d)(label %d x %d)", frame_width, frame_height, g_ctx.label_width, g_ctx.label_height);

	std::string font = g_config.fontpath;
//	std::string font = "Verdana.ttf";	//ok, immenso
//	std::string font = "Arialnb.ttf"; //Arial narrow bold, ok, giusto
//	std::string font = "Calibri.ttf";  //simboli tagliati
//	std::string font = "Arial.ttf";
//	std::string font = "Arialn.ttf"; //Arial narrow, leggero, corto
//	std::string font = "Times.ttf"; //ok, grandi le maiuscole
//	std::string font = "GothamHTF-Medium.ttf";
//	std::string font = "MyriadPro-Regular.ttf";
//	std::string font = "SkyNews-Regular.ttf";
//	std::string font = "Sky_Reg.ttf";
//	std::string font = "tahoma.ttf"; //ok, grande
//	std::string font = "swisscl.ttf"; //ok, corto
//	std::string font = "PER_____.ttf"; //perpetua, ok, corto
//	std::string font = "GothamHTF-BookCondensed.ttf"; //ok, corto
//	std::string font = "georgia.ttf"; //bello ma un po' grosso
//	std::string font = "FRAMDCN.ttf"; //franklin Gothic Medium, ok, bello, corto
//	std::string font = "FRABK.ttf"; //franklin Gothic Book, ok, bello
//	std::string font = "CALIST.ttf"; //Calisto, ok, grande
//	std::string font = "BOD_CR.ttf"; //Bodoni Cond, molto corto
//	std::string font = "BOD_CB.ttf"; //Bodoni Cond bold, molto corto
//	std::string font = "BLUEHIGH.ttf"; //blue highway, bello, corto
//	std::string font = "AGENCYB.ttf"; //Agency bold, inzomma, corto
//	std::string font = "lte50543.ttf"; //Trade Gothic Lite, bello, molto corto
//	std::string font = "GothamHTF-MediumCondensed.ttf"; //ok, molto corto
//	std::string font = "GothamHTF-BoldCondensed.ttf"; //ok, molto corto

//	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
	int fontsize = (int) (g_ctx.label_height);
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
	foregroundColor.unused = g_config.text_color.A;
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.unused = g_config.shadow_color.A;
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.unused = g_config.background_color.A;

//	char lbl[MAX_PATH];
//	sprintf(lbl, "-%c-%c-%c-\0", '€', 0x20AC, 0xe282ac); text = text + std::string(lbl);
//	text = text + std::string("\u20AC-\ue282ac-\0");
//	Uint16 text1[]={'H','e','l','l','o',' ','W','o','r','l','d','\u20AC'};

	if(!(TTF_SurfaceText = TTF_RenderText_Shaded(ttfont, text.c_str(), foregroundColor, backgroundColor)))	
//	if(!(TTF_SurfaceText = TTF_RenderUTF8_Shaded(ttfont, text.c_str(), foregroundColor, backgroundColor)))	
//	if(!(TTF_SurfaceText = TTF_RenderUNICODE_Shaded(ttfont, text1, foregroundColor, backgroundColor)))	
//	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}	
	if(!(TTF_SurfaceShadow = TTF_RenderText_Shaded(ttfont, text.c_str(), shadowColor, backgroundColor)))	
//	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	SDL_SetAlpha(TTF_SurfaceText, SDL_SRCALPHA, 255);
	SDL_SetColorKey(TTF_SurfaceText, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceText->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
	SDL_SetAlpha(TTF_SurfaceShadow, SDL_SRCALPHA, 255);
	SDL_SetColorKey(TTF_SurfaceShadow, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceShadow->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));

	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, frame_height);
//	h += frame_height / 100;
	//l'altezza deve essere pari
	h += (h % 2) + 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, frame_width-offset_x);


	SDL_Surface* surf = SDL_CreateRGBSurface(SDL_SWSURFACE, frame_width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
	LOG_DEBUG( "GL_InitText1RowWithLowerBand: created %d x %d RGB surface", frame_width, h);

//	SDL_FillRect(surf, NULL, SDL_MapRGB(surf->format, backgroundColor.r, backgroundColor.g, backgroundColor.b));
	SDL_FillRect(surf, NULL, SDL_MapRGBA(surf->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));

//	SDL_SetAlpha(TTF_SurfaceText, SDL_SRCALPHA, 128);
	SDL_SetAlpha(surf, SDL_SRCALPHA, 255);

	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;
//SDL_SRCCOLORKEY, SDL_BLENDMODE_BLEND

//	SDL_SetSurfaceBlendMode(Alpha, SDL_BLENDMODE_BLEND);

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow.. [bpp:%d][alpha:%d]", TTF_SurfaceShadow->format->BytesPerPixel, TTF_SurfaceShadow->format->alpha);
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=1;
	LOG_DEBUG( "SDL_InitTextBand: blitting text.. [bpp:%d][alpha:%d]", TTF_SurfaceText->format->BytesPerPixel, TTF_SurfaceText->format->alpha);
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	g_ctx.label_height = h;
	g_ctx.label_width = frame_width;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y = frame_height - h;
//	g_ctx.label_y = frame_height - TTF_SurfaceText->h;

	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	if((g_config.bShowClock)&&(g_font)){
		if(g_font->lineHeight() != 0){
			g_config.clockScale = (g_ctx.label_height * 1.0) / (g_font->lineHeight() * 1.0);
			g_config.clockY = g_ctx.label_y - (g_font->lineHeight())/2;
		}else{
			g_config.clockScale = 1.0;
			g_config.clockY = g_ctx.label_y - frame_height / 100;
		}
		

//		g_config.clockScale = fontsize;
//		g_config.clockScale *= g_font->lineHeight();
		int a, b;
//		g_font->getTextSize("00:00", a, b, fontsize);
		a = g_font->string_width("00:00");
		g_config.clockX = g_ctx.label_width - a*g_config.clockScale - frame_width/50;
		LOG_DEBUG( "created Clock Font [pos: x=%d y=%d][scale: %f][lineHeight=%d][TextSize=%d]", g_config.clockX, g_config.clockY, g_config.clockScale, g_font->lineHeight(), a);

	}

	GL_InitTextTexture(surf);

	SDL_FreeSurface(surf);

	LOG_INFO( "created TrueType Text Overlay [pos: x=%d y=%d][size: %d x %d][%s][band RGB: %d,%d,%d][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]", g_ctx.label_x, g_ctx.label_y, frame_width, h, text.c_str(), backgroundColor.r, backgroundColor.g, backgroundColor.b, foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	return true;
}



bool GL_InitText1RowWithFloatingBand(){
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
	g_ctx.label_width = frame_width;
//	g_ctx.label_height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label_height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);

	LOG_INFO( "GL_InitText1RowWithFloatingBand (frame %d x %d)(label %d x %d)", frame_width, frame_height, g_ctx.label_width, g_ctx.label_height);

	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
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
	foregroundColor.unused = g_config.text_color.A;
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.unused = g_config.shadow_color.A;
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.unused = g_config.background_color.A;

	if(!(TTF_SurfaceText = TTF_RenderText_Shaded(ttfont, text.c_str(), foregroundColor, backgroundColor)))	
//	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}	
	if(!(TTF_SurfaceShadow = TTF_RenderText_Shaded(ttfont, text.c_str(), shadowColor, backgroundColor)))	
//	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	SDL_SetAlpha(TTF_SurfaceText, SDL_SRCALPHA, 255);
	SDL_SetColorKey(TTF_SurfaceText, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceText->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
	SDL_SetAlpha(TTF_SurfaceShadow, SDL_SRCALPHA, 255);
	SDL_SetColorKey(TTF_SurfaceShadow, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceShadow->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));

	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, frame_height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, frame_width-offset_x);


	SDL_Surface* surf = SDL_CreateRGBSurface(SDL_SWSURFACE, frame_width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

//	SDL_FillRect(surf, NULL, SDL_MapRGB(surf->format, backgroundColor.r, backgroundColor.g, backgroundColor.b));
	SDL_FillRect(surf, NULL, SDL_MapRGBA(surf->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));

//	SDL_SetAlpha(TTF_SurfaceText, SDL_SRCALPHA, 128);
	SDL_SetAlpha(surf, SDL_SRCALPHA, 255);

	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow.. [bpp:%d][alpha:%d]", TTF_SurfaceShadow->format->BytesPerPixel, TTF_SurfaceShadow->format->alpha);
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text.. [bpp:%d][alpha:%d]", TTF_SurfaceText->format->BytesPerPixel, TTF_SurfaceText->format->alpha);
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label_height = h;
	g_ctx.label_width = frame_width;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y = frame_height - h - offset;

	if((g_config.bShowClock)&&(g_font)){
		g_config.clockY = g_ctx.label_y - frame_height / 100;

		if(g_font->lineHeight() != 0)
			g_config.clockScale = (g_ctx.label_height * 1.0) / (g_font->lineHeight() * 1.0);
		else
			g_config.clockScale = 1.0;

//		g_config.clockScale = fontsize;
//		g_config.clockScale *= g_font->lineHeight();
		int a, b;
//		g_font->getTextSize("00:00", a, b, fontsize);
		a = g_font->string_width("00:00");
		g_config.clockX = g_ctx.label_width - a*g_config.clockScale - frame_width/50;
		LOG_INFO( "created Clock Font [pos: x=%d y=%d][scale: %f][lineHeight=%d][TextSize=%d]", g_config.clockX, g_config.clockY, g_config.clockScale, g_font->lineHeight(), a);

	}

	GL_InitTextTexture(surf);

	SDL_FreeSurface(surf);

	LOG_INFO( "created TrueType Text Overlay [pos: x=%d y=%d][size: %d x %d][%s][band RGB: %d,%d,%d][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]", g_ctx.label_x, g_ctx.label_y, frame_width, h, text.c_str(), backgroundColor.r, backgroundColor.g, backgroundColor.b, foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	return true;
}

bool GL_InitText1RowTransparent(){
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
	g_ctx.label_width = frame_width;
//	g_ctx.label_height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label_height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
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
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 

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
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}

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
//	SDL_SetAlpha(temp2, 0, 0);
	SDL_FillRect(temp2, NULL, transparentColor);
//	SDL_SetAlpha(TTF_SurfaceText, 0, 0);
	SDL_SetAlpha(TTF_SurfaceShadow, 0, 0);

	SDL_Surface* surf = SDL_DisplayFormatAlpha(temp2);
	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x + shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text..");
	if(!SDL_BlitNonTransparent(surf, TTF_SurfaceText, rc.x, rc.y))
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceText failed");


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label_height = h;
	g_ctx.label_width = frame_width;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y = frame_height - h - offset;


	GL_InitTextTexture(surf);

	SDL_FreeSurface(surf);
	SDL_FreeSurface(temp2);


	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]",  frame_width, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	return true;
}

bool GL_InitText1RowWithBackground(){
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
	g_ctx.label_width = frame_width;
//	g_ctx.label_height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label_height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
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
	foregroundColor.unused = g_config.text_color.A;
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.unused = g_config.shadow_color.A;
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.unused = g_config.background_color.A;
	SDL_Color key;
	key.r = (shadowColor.r < 128) ? (shadowColor.r+40) : (shadowColor.r-40);
	key.g = (shadowColor.g < 128) ? (shadowColor.g+40) : (shadowColor.g-40);
	key.b = (shadowColor.b < 128) ? (shadowColor.b+40) : (shadowColor.b-40);


	if(!(TTF_SurfaceText = TTF_RenderText_Shaded(ttfont, text.c_str(), foregroundColor, backgroundColor)))	
//	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());
		TTF_CloseFont(ttfont);
		return false;	
	}	
	if(!(TTF_SurfaceShadow = TTF_RenderText_Shaded(ttfont, text.c_str(), shadowColor, backgroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());		
		TTF_CloseFont(ttfont);
		return false;	
	}
	SDL_SetAlpha(TTF_SurfaceText, SDL_SRCALPHA, 255);
	SDL_SetColorKey(TTF_SurfaceText, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceText->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
	SDL_SetAlpha(TTF_SurfaceShadow, SDL_SRCALPHA, 255);
	SDL_SetColorKey(TTF_SurfaceShadow, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceShadow->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));

	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, frame_height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, frame_width - offset_x);

	SDL_Surface* surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
	SDL_FillRect(surf, NULL, SDL_MapRGBA(surf->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
	SDL_SetAlpha(surf, SDL_SRCALPHA, 255);


	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text..");
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label_height=h;
	g_ctx.label_width=w;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y = frame_height - h - offset;

	GL_InitTextTexture(surf);

	SDL_FreeSurface(surf);

	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]",  frame_width, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	return true;
}


bool GL_InitText2RowsTransparent(){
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
		}
		////////////////////////////////
	}catch(...){
	}

	if((row1_text.empty())||(row2_text.empty())){
		return GL_InitText1RowTransparent();
	}
	row1_text=std::string(" ") + row1_text;
	row2_text=std::string(" ") + row2_text;

	g_ctx.label_width = frame_width;
//	g_ctx.label_height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label_height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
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
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	SDL_Color key;
	key.r = (shadowColor.r < 128) ? (shadowColor.r+40) : (shadowColor.r-40);
	key.g = (shadowColor.g < 128) ? (shadowColor.g+40) : (shadowColor.g-40);
	key.b = (shadowColor.b < 128) ? (shadowColor.b+40) : (shadowColor.b-40);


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
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());		
		return false;	
	}
	if(!(TTF_SurfaceShadow2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		SDL_FreeSurface(TTF_SurfaceShadow2);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());		
		return false;	
	}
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

	Uint32 transparentColor = SDL_MapRGBA(temp2->format, 
								(shadowColor.r < 128) ? (shadowColor.r+40) : (shadowColor.r-40), 
								(shadowColor.g < 128) ? (shadowColor.g+40) : (shadowColor.g-40),
								(shadowColor.b < 128) ? (shadowColor.b+40) : (shadowColor.b-40),
								0);
	SDL_FillRect(temp2, NULL, transparentColor);
	SDL_SetAlpha(TTF_SurfaceShadow1, 0, 0);
	SDL_SetAlpha(TTF_SurfaceShadow2, 0, 0);

	SDL_Surface* surf = SDL_DisplayFormatAlpha(temp2);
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
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceText2 failed");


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
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceText2 failed");


	SDL_FreeSurface(TTF_SurfaceText1);
	SDL_FreeSurface(TTF_SurfaceText2);
	SDL_FreeSurface(TTF_SurfaceShadow1);
	SDL_FreeSurface(TTF_SurfaceShadow2);


	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label_height=h;
	g_ctx.label_width=w;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y = frame_height - h - offset;

	GL_InitTextTexture(surf);

	SDL_FreeSurface(surf);
	SDL_FreeSurface(temp2);

	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]",  w, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	return true;
}

bool GL_InitText2RowsWithBackground(){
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

	g_ctx.label_width = frame_width;
//	g_ctx.label_height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label_height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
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
	foregroundColor.unused = g_config.text_color.A;
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.unused = g_config.shadow_color.A;
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.unused = g_config.background_color.A;

//	if(!(TTF_SurfaceText1 = TTF_RenderText_Blended(ttfont, row1_text.c_str(), foregroundColor)))	
	if(!(TTF_SurfaceText1 = TTF_RenderText_Shaded(ttfont, row1_text.c_str(), foregroundColor, backgroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
//	if(!(TTF_SurfaceText2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), foregroundColor)))	
	if(!(TTF_SurfaceText2 = TTF_RenderText_Shaded(ttfont, row2_text.c_str(), foregroundColor, backgroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		SDL_FreeSurface(TTF_SurfaceText2);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	if(!(TTF_SurfaceShadow1 = TTF_RenderText_Shaded(ttfont, row1_text.c_str(), shadowColor, backgroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	if(!(TTF_SurfaceShadow2 = TTF_RenderText_Shaded(ttfont, row2_text.c_str(), shadowColor, backgroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		SDL_FreeSurface(TTF_SurfaceShadow2);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());		
		TTF_CloseFont(ttfont);
		return false;	
	}

	SDL_SetAlpha(TTF_SurfaceText1, SDL_SRCALPHA, 255);
	SDL_SetColorKey(TTF_SurfaceText1, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceText1->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
	SDL_SetAlpha(TTF_SurfaceText2, SDL_SRCALPHA, 255);
	SDL_SetColorKey(TTF_SurfaceText2, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceText2->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
	SDL_SetAlpha(TTF_SurfaceShadow1, SDL_SRCALPHA, 255);
	SDL_SetColorKey(TTF_SurfaceShadow1, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceShadow1->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
	SDL_SetAlpha(TTF_SurfaceShadow2, SDL_SRCALPHA, 255);
	SDL_SetColorKey(TTF_SurfaceShadow2, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceShadow2->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));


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


	SDL_Surface* surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
	SDL_FillRect(surf, NULL, SDL_MapRGBA(surf->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
	SDL_SetAlpha(surf, SDL_SRCALPHA, 255);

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
	g_ctx.label_height=h;
	g_ctx.label_width=w;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y = frame_height - h - offset;

	GL_InitTextTexture(surf);

	SDL_FreeSurface(surf);


	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]",  w, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	return true;
}


bool GL_InitPiPTexture(){
	SDL_Surface* surf = SDL_CreateRGBSurface(SDL_SWSURFACE, g_ctx.pip_width, g_ctx.pip_height, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	SDL_FillRect(surf, NULL, SDL_MapRGBA(surf->format, 255, 128, 128, 10));

	if(!glIsTexture(g_ctx.pip_texture)){
		//Create the texture.
		glGenTextures(1 , &g_ctx.pip_texture);
		LOG_INFO( "generated texture [%d] for pip overlay..", g_ctx.pip_texture);
	}

    //Typical texture generation using data from the bitmap.
    glBindTexture(GL_TEXTURE_RECTANGLE_ARB , g_ctx.pip_texture);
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
	if(g_config.label1.empty()){
		GL_InitTextTexture(NULL);
		return false;
	}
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


bool GL_ChangeTextOverlay(std::string newlabel){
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

	if(g_ctx.pip_texture > 0){
//	 	LOG_INFO( "blitting label..");
		glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.pip_texture);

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

/**
	@brief Prints text in defined position
	@param posx x position of text lower left corner
	@param posy y position of text lower left corner
	@param angle angle in degrees counterclockwise to rotate text
	@param scale font scaling
	@param fmt text format and parameters
*/
GLvoid GL_RenderText(float posx, float posy, float angle, float scale, unsigned int rgba, const char *fmt, ...)
{
	if(g_font == NULL) return;

	char text[256];	                // Holds our string
	va_list ap;	        	// Pointer to list of arguments

	if (fmt == NULL)		// If there's no text
		return;			// Do nothing

	va_start(ap, fmt);		// Parses the string for variables
		vsprintf(text, fmt, ap);	// And converts symbols to actual numbers
	va_end(ap);			// Results are stored in text

	glPushMatrix();
	glTranslatef(posx, posy, 0);
	glRotatef(angle, 0, 0, 1);

//	LOG_INFO( "GL_RenderText.. %s", text);

	//if font has been loaded
	glEnable(GL_TEXTURE_2D);
//	g_font->render_textWorldSpace(text, 0, 0, scale, rgba);
	g_font->render_textScreenSpace(text, 0, 0, scale * g_font->lineHeight(), rgba);
	

	glPopMatrix();
    glDisable(GL_TEXTURE_2D);
}

void GL_ShowClock(){
	if((!g_config.bShowClock)||(g_font==NULL)) return;

	time_t rawtime;
	struct tm * timeinfo;
	char buffer [20];

	time (&rawtime);
	timeinfo = localtime (&rawtime);
	int hh = timeinfo->tm_hour;
	int mm = timeinfo->tm_min;
	int hasMark = timeinfo->tm_sec % 2;
	sprintf(buffer, "%02d%s%02d", hh, hasMark ? ":" : " ", mm);

//	strftime (buffer, sizeof(buffer), "Now it's %I:%M%p.", timeinfo);
//	GL_RenderText(50, 50, 0, (float)g_font->lineHeight(), getColor4b(255, g_config.text_color.R, g_config.text_color.G, g_config.text_color.B), buffer);

	GL_RenderText(g_config.clockX, g_config.clockY, 0, g_config.clockScale, getColor4b(255, g_config.text_color.R, g_config.text_color.G, g_config.text_color.B), buffer);

}
void GL_ShowMask(){
	if(g_ctx.mask_texture > 0){
//	 	LOG_PARANOIC( "blitting mask..");
		glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.mask_texture);

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		glEnable(GL_TEXTURE_RECTANGLE_ARB);
		glBegin(GL_QUADS);


		glTexCoord2i(0,0);
		glVertex2f((GLfloat)(0), (GLfloat)(0));
		glTexCoord2i(g_ctx.mask_width, 0);
		glVertex2f((GLfloat)(g_config.width), (GLfloat)(0));
		glTexCoord2i(g_ctx.mask_width, g_ctx.mask_height);
		glVertex2f((GLfloat)(g_config.width), (GLfloat)(g_config.height));
		glTexCoord2i(0, g_ctx.mask_height);
		glVertex2f((GLfloat)(0), (GLfloat)(g_config.height));

		glEnd();
		glDisable(GL_TEXTURE_RECTANGLE_ARB);
		glDisable(GL_BLEND);
	}
}




void GL_ShowLogo(){
	if(g_ctx.logo_texture > 0){
		if(g_config.bLogoBlink){
			time_t now = time(NULL);
			if(now % 2) return;
		}

//	 	LOG_PARANOIC( "blitting logo..");
		glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.logo_texture);

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		glEnable(GL_TEXTURE_RECTANGLE_ARB);
		glBegin(GL_QUADS);


		glTexCoord2i(0,0);
		glVertex2f((GLfloat)(g_ctx.logo_rect.left), 
					(GLfloat)(g_ctx.logo_rect.top));
		glTexCoord2i(g_ctx.logo_width, 0);
		glVertex2f((GLfloat)(g_ctx.logo_rect.right), 
					(GLfloat)(g_ctx.logo_rect.top));
		glTexCoord2i(g_ctx.logo_width, g_ctx.logo_height);
		glVertex2f((GLfloat)(g_ctx.logo_rect.right), 
				   (GLfloat)(g_ctx.logo_rect.bottom));
		glTexCoord2i(0, g_ctx.logo_height);
		glVertex2f((GLfloat)(g_ctx.logo_rect.left), 
				   (GLfloat)(g_ctx.logo_rect.bottom));

		glEnd();
		glDisable(GL_TEXTURE_RECTANGLE_ARB);
		glDisable(GL_BLEND);
	}
}



void GL_ShowLabel(){
	bool ret = false;
	if(g_ctx.label_changed)
	{
		GL_InitTextOverlay();
		g_ctx.label_changed=false;
//		if(!ret)
//			return;
	}
	if(g_ctx.label_texture > 0){
//	 	LOG_PARANOIC( "blitting label..");
		glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.label_texture);

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

		glEnable(GL_TEXTURE_RECTANGLE_ARB);
		glBegin(GL_QUADS);
		if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
			glTexCoord2i(0,0);
			glVertex2f((GLfloat)(g_ctx.label_x - (int)(g_ctx.label_width  * (g_config.zoom_x / 100.0))), 
					   (GLfloat)(g_ctx.label_y - (int)(g_ctx.label_height * (g_config.zoom_y / 100.0))));
			glTexCoord2i(g_ctx.label_width, 0);
			glVertex2f((GLfloat)(g_ctx.label_x - (int)(g_ctx.label_width  * (g_config.zoom_x / 100.0)) + g_ctx.label_width), 
					   (GLfloat)(g_ctx.label_y - (int)(g_ctx.label_height * (g_config.zoom_y / 100.0))));
			glTexCoord2i(g_ctx.label_width, g_ctx.label_height);
			glVertex2f((GLfloat)(g_ctx.label_x - (int)(g_ctx.label_width  * (g_config.zoom_x / 100.0)) + g_ctx.label_width), 
					   (GLfloat)(g_ctx.label_y - (int)(g_ctx.label_height * (g_config.zoom_y / 100.0)) + g_ctx.label_height));
			glTexCoord2i(0, g_ctx.label_height);
			glVertex2f((GLfloat)(g_ctx.label_x - (int)(g_ctx.label_width  * (g_config.zoom_x / 100.0))), 
					   (GLfloat)(g_ctx.label_y - (int)(g_ctx.label_height * (g_config.zoom_y / 100.0)) + g_ctx.label_height));
		}else{

			if(g_config.label_scale > 0){
				glTexCoord2i(0,0);
				glVertex2f((GLfloat)((g_ctx.label_x * g_config.magnify_cols) - (g_config.width * g_config.magnify_col)), 
						   (GLfloat)((g_ctx.label_y * g_config.magnify_rows) - (g_config.height * g_config.magnify_row)));
				glTexCoord2i(g_ctx.label_width, 0);
				glVertex2f((GLfloat)(((g_ctx.label_x+g_ctx.label_width) * g_config.magnify_cols) - (g_config.width * g_config.magnify_col)), 
						   (GLfloat)((g_ctx.label_y * g_config.magnify_rows) - (g_config.height * g_config.magnify_row)));
				glTexCoord2i(g_ctx.label_width, g_ctx.label_height);
				glVertex2f((GLfloat)(((g_ctx.label_x+g_ctx.label_width) * g_config.magnify_cols) - (g_config.width * g_config.magnify_col)), 
						   (GLfloat)(((g_ctx.label_y+g_ctx.label_height) * g_config.magnify_rows) - (g_config.height * g_config.magnify_row)));
				glTexCoord2i(0, g_ctx.label_height);
				glVertex2f((GLfloat)((g_ctx.label_x * g_config.magnify_cols) - (g_config.width * g_config.magnify_col)), 
						   (GLfloat)(((g_ctx.label_y+g_ctx.label_height) * g_config.magnify_rows) - (g_config.height * g_config.magnify_row)));
			}else{
				glTexCoord2i(0,0);
				glVertex2f((GLfloat)g_ctx.label_x, (GLfloat)g_ctx.label_y);
				glTexCoord2i(g_ctx.label_width, 0);
				glVertex2f((GLfloat)(g_ctx.label_x + g_ctx.label_width),(GLfloat) g_ctx.label_y);
				glTexCoord2i(g_ctx.label_width, g_ctx.label_height);
				glVertex2f((GLfloat)(g_ctx.label_x + g_ctx.label_width), (GLfloat)(g_ctx.label_y + g_ctx.label_height));
				glTexCoord2i(0, g_ctx.label_height);
				glVertex2f((GLfloat)g_ctx.label_x, (GLfloat)(g_ctx.label_y + g_ctx.label_height));
			}
/*

*/
		}
		glEnd();
		glDisable(GL_TEXTURE_RECTANGLE_ARB);
		glDisable(GL_BLEND);
	}


/*
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		g_ctx.frame_top = g_config.zoom_y * (h * 1.0) / 100.0;
		g_ctx.frame_left = g_config.zoom_x * (w * 1.0) / 100.0;
		g_ctx.frame_bottom = (g_config.zoom_y + g_config.zoom_h) * ((h * 1.0) / 100.0);
		g_ctx.frame_right = (g_config.zoom_x + g_config.zoom_w) * ((w * 1.0) / 100.0);
	}else{
		g_ctx.frame_top = g_config.magnify_row * ((h * 1.0) / g_config.magnify_rows);
		g_ctx.frame_left = g_config.magnify_col * ((w * 1.0) / g_config.magnify_cols);
		g_ctx.frame_bottom = (g_config.magnify_row + 1) * ((h * 1.0) / g_config.magnify_rows);
		g_ctx.frame_right = (g_config.magnify_col + 1) * ((w * 1.0) / g_config.magnify_cols);
	}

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

	GL_ShowClock();
//	GL_RenderText(50, 50, 0, (float)1.0, getColor4b(255, g_config.text_color.R, g_config.text_color.G, g_config.text_color.B), "vaffanculo");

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
	LOG_DEBUG( "screenshot duration: %ld millis", g_timeSaveScreenshot - entry);

}

void GL_ShowSplash(){
	if(g_ctx.splash_texture > 0){
	 	LOG_PARANOIC( "blitting splash image..");

	    //Clear the screen
	    glClear( GL_COLOR_BUFFER_BIT );

		glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.splash_texture);

		glEnable(GL_TEXTURE_RECTANGLE_ARB);

		glBegin(GL_QUADS);
			glTexCoord2i(0,0);
			glVertex2f(0.0,0.0);
			glTexCoord2i(g_ctx.splash_width, 0);
			glVertex2f((GLfloat)g_config.width, 0.0);
			glTexCoord2i(g_ctx.splash_width, g_ctx.splash_height);
			glVertex2f((GLfloat)g_config.width, (GLfloat)g_config.height);
			glTexCoord2i(0, g_ctx.splash_height);
			glVertex2f(0.0, (GLfloat)g_config.height);
		glEnd();

		glDisable(GL_TEXTURE_RECTANGLE_ARB);

		GL_ShowMask();

		GL_ShowLabel();

		GL_ShowLogo();
//		GL_ShowClock();

		GL_ShowBorder();

		glFlush();

		GL_SaveShot();

	    //Update screen
	    SDL_GL_SwapBuffers();

	}else
	 	LOG_ERROR( "none splash image to display");
}



void GL_ShowVideoTexture(CVlcPlayer* pPlayer){
	if(!pPlayer) return;
//return;
	if((pPlayer->chroma == VLC_CODEC_I420) || 
	   (pPlayer->chroma == VLC_CODEC_J420) ||
	   (pPlayer->chroma == VLC_CODEC_YV12) ||
	   (pPlayer->chroma == VLC_CODEC_YUYV) ||
	   (pPlayer->chroma == VLC_CODEC_YUY2) ||
	   (pPlayer->chroma == VLC_CODEC_UYVY) ||
	   (pPlayer->chroma == VLC_CODEC_NV12)){
		if(g_ctx.y_texture){
#ifdef LOG_ALL
			LOG_PARANOIC(  "GL_ShowVideoTexture: loop %ld", mainIndex);
#endif			

/*
glEnable(GL_BLEND);
//glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
//glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
//glBlendFunc(GL_SRC_ALPHA, GL_ZERO);
glEnable(GL_ALPHA_TEST);
//glAlphaFunc(GL_GREATER,0.0f);
//glBlendFunc(GL_SRC_ALPHA,GL_SRC_ALPHA);
*/
			glUseProgramObjectARB(g_ctx.glsl_PHandle);
			glEnable(GL_TEXTURE_RECTANGLE_ARB);
//		 	LOG_INFO( "blitting YUV frame..");

//ok
			glBegin(GL_QUADS);
				glTexCoord2f((GLfloat)pPlayer->frame_left, (GLfloat)pPlayer->frame_top);
				glVertex2f(0.0,0.0);
				glTexCoord2f((GLfloat)pPlayer->frame_right, (GLfloat)pPlayer->frame_top);
				glVertex2f((GLfloat)g_config.width, 0.0);
				glTexCoord2f((GLfloat)pPlayer->frame_right, (GLfloat)pPlayer->frame_bottom);
				glVertex2f((GLfloat)g_config.width, (GLfloat)g_config.height);
				glTexCoord2f((GLfloat)pPlayer->frame_left, (GLfloat)pPlayer->frame_bottom);
				glVertex2f(0.0, (GLfloat)g_config.height);
			glEnd();
/*
glDisable(GL_BLEND);
glDisable(GL_ALPHA_TEST);
*/
			
/*
//prova proiezione 3d
glBegin(GL_QUADS); 
glTexCoord2f((GLfloat)g_ctx.frame_left, (GLfloat)g_ctx.frame_top);		glVertex3f(g_config.width/3, 0,-1.0);
glTexCoord2f((GLfloat)g_ctx.frame_right, (GLfloat)g_ctx.frame_top);		glVertex3f((GLfloat)(g_config.width-g_config.width/3), 0,-1.0);
glTexCoord2f((GLfloat)g_ctx.frame_right, (GLfloat)g_ctx.frame_bottom);	glVertex3f((GLfloat)g_config.width, (GLfloat)g_config.height,0.0);
glTexCoord2f((GLfloat)g_ctx.frame_left, (GLfloat)g_ctx.frame_bottom);	glVertex3f(0.0, (GLfloat)g_config.height,0.0);
glEnd();
*/



			glDisable(GL_TEXTURE_RECTANGLE_ARB);
			glUseProgramObjectARB(0);

		}

	}

	else if((pPlayer->chroma == VLC_CODEC_RGB32)||(pPlayer->chroma == VLC_CODEC_RGB16)){
		if(g_ctx.rgb_texture){
#ifdef LOG_ALL
			LOG_PARANOIC(  "GL_ShowVideoTexture: loop %ld", mainIndex);
#endif			
			glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.rgb_texture);
			glEnable(GL_TEXTURE_RECTANGLE_ARB);
//		 	LOG_VERBOSE( "blitting RGB frame..");

			glBegin(GL_QUADS);
				glTexCoord2f((GLfloat)pPlayer->frame_left, (GLfloat)pPlayer->frame_top);
				glVertex2f(0.0,0.0);
				glTexCoord2f((GLfloat)pPlayer->frame_right, (GLfloat)pPlayer->frame_top);
				glVertex2f((GLfloat)g_config.width, 0.0);
				glTexCoord2f((GLfloat)pPlayer->frame_right, (GLfloat)pPlayer->frame_bottom);
				glVertex2f((GLfloat)g_config.width, (GLfloat)g_config.height);
				glTexCoord2f((GLfloat)pPlayer->frame_left, (GLfloat)pPlayer->frame_bottom);
				glVertex2f(0.0, (GLfloat)g_config.height);
			glEnd();
	
			glDisable(GL_TEXTURE_RECTANGLE_ARB);
		}
	} 
}

void GL_InitSplashTexture(){
//return;
	std::string splashdir = g_config.splashImgDir;
	std::string splashpath = "";
	SDL_Surface *textureImage = NULL;
	if(!g_config.splashImgPath.empty()){
		splashpath = g_config.splashImgPath;
		textureImage = SDL_LoadBMP ( splashpath.c_str() );
	}else if(splashdir == ""){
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
		glGenTextures(1 , &g_ctx.splash_texture);
		LOG_DEBUG( "generated texture [%d] for splash screen..", g_ctx.splash_texture);
        //Typical texture generation using data from the bitmap.
        glBindTexture(GL_TEXTURE_RECTANGLE_ARB , g_ctx.splash_texture);
		g_ctx.splash_width=textureImage->w;
		g_ctx.splash_height=textureImage->h;

		LOG_INFO(  "SDL_LoadBMP [%s] [%d x %d][%d BitsPerPixel][%d BytesPerPixel][%d alpha]", splashpath.c_str(), textureImage->w, textureImage->h, textureImage->format->BitsPerPixel, textureImage->format->BytesPerPixel, textureImage->format->alpha);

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


		g_ctx.logo_width=textureImage->w;
		g_ctx.logo_height=textureImage->h;

		//le dimensioni del logo vengono accordate in rapporto ad un video largo 800 pixel
		switch(g_config.logoPosition){ 
			case LOGO_TOP_LEFT:
				g_ctx.logo_rect.top = 0;
				g_ctx.logo_rect.left = 0;
				g_ctx.logo_rect.bottom = g_ctx.logo_height * (g_config.width / 800.0);
				g_ctx.logo_rect.right = g_ctx.logo_width * (g_config.width / 800.0);
				break;
			case LOGO_TOP_RIGHT:
			default:
				g_ctx.logo_rect.top = 0;
				g_ctx.logo_rect.left = g_config.width - (g_ctx.logo_width * (g_config.width / 800.0));
				g_ctx.logo_rect.bottom = g_ctx.logo_height * (g_config.width / 800.0);
				g_ctx.logo_rect.right = g_config.width;
				break;
			case LOGO_BOTTOM_LEFT:
				g_ctx.logo_rect.top =  g_config.height - g_ctx.logo_height * (g_config.width / 800.0);
				g_ctx.logo_rect.left = 0;
				g_ctx.logo_rect.bottom = g_config.height;
				g_ctx.logo_rect.right = g_ctx.logo_width * (g_config.width / 800.0);
				break;
			case LOGO_BOTTOM_RIGHT:
				g_ctx.logo_rect.top = g_config.height - g_ctx.logo_height * (g_config.width / 800.0);
				g_ctx.logo_rect.left = g_config.width - (g_ctx.logo_width * (g_config.width / 800.0));
				g_ctx.logo_rect.bottom = g_config.height;
				g_ctx.logo_rect.right = g_config.width;
				break;
		}

		LOG_INFO(  "IMG_Load [%s] [%d x %d][%d BitsPerPixel][%d BytesPerPixel][%d alpha]", logopath.c_str(), textureImage->w, textureImage->h, textureImage->format->BitsPerPixel, textureImage->format->BytesPerPixel, textureImage->format->alpha);
		LOG_INFO(  "GL_InitLogoTexture [logoPosition:%d] [top:%f, left:%f, bottom:%f, right:%f]", g_config.logoPosition, g_ctx.logo_rect.top, g_ctx.logo_rect.left, g_ctx.logo_rect.bottom, g_ctx.logo_rect.right);
 


		SDL_PixelFormat pf;
		pf.palette = 0;
		pf.BitsPerPixel = 32;
		pf.BytesPerPixel = 4;
		pf.alpha = 255;
		pf.Bshift = pf.Rloss = pf.Gloss = pf.Bloss = pf.Aloss = pf.colorkey = 0;
		pf.Bmask = 0x000000ff;
		pf.Gshift = 8;
		pf.Gmask = 0x0000ff00;
		pf.Rshift = 16;
		pf.Rmask = 0x00ff0000;
		pf.Ashift = 24;
		pf.Amask = 0xff000000;

		SDL_Surface* glSurface = SDL_ConvertSurface(textureImage, &pf, SDL_SWSURFACE);

		//Create the texture.
		glGenTextures(1 , &g_ctx.logo_texture);
		LOG_DEBUG( "generated texture [%d] for logo..", g_ctx.logo_texture);
        //Typical texture generation using data from the image.
        glBindTexture(GL_TEXTURE_RECTANGLE_ARB , g_ctx.logo_texture);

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
		g_ctx.mask_width=textureImage->w;
		g_ctx.mask_height=textureImage->h;

		LOG_INFO(  "IMG_Load [%s] [%d x %d][%d BitsPerPixel][%d BytesPerPixel][%d alpha]", maskpath.c_str(), textureImage->w, textureImage->h, textureImage->format->BitsPerPixel, textureImage->format->BytesPerPixel, textureImage->format->alpha);

		SDL_PixelFormat pf;
		pf.palette = 0;
		pf.BitsPerPixel = 32;
		pf.BytesPerPixel = 4;
		pf.alpha = 255;
		pf.Bshift = pf.Rloss = pf.Gloss = pf.Bloss = pf.Aloss = pf.colorkey = 0;
		pf.Bmask = 0x000000ff;
		pf.Gshift = 8;
		pf.Gmask = 0x0000ff00;
		pf.Rshift = 16;
		pf.Rmask = 0x00ff0000;
		pf.Ashift = 24;
		pf.Amask = 0xff000000;

		SDL_Surface* glSurface = SDL_ConvertSurface(textureImage, &pf, SDL_SWSURFACE);

		//Create the texture.
		glGenTextures(1 , &g_ctx.mask_texture);
		LOG_DEBUG( "generated texture [%d] for mask..", g_ctx.mask_texture);
        //Typical texture generation using data from the image.
        glBindTexture(GL_TEXTURE_RECTANGLE_ARB , g_ctx.mask_texture);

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





