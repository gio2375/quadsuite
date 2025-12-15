//#pragma once
//#include "stdafx.h"



//#include "viewer_common.h"

#include "AVVideoPlayer.h"
//#include <GL/glew.h>
#include <GL/wglew.h>
#include <d3d9helper.h>


#ifndef ETIMEDOUT
#  define ETIMEDOUT 138
#endif


extern long g_iDisplayedFrames;
extern time_t g_timeDecodedLastFrame;
extern VIDEO_CONTEXT g_ctx;
extern SDL_Renderer *g_pRenderer;
extern CViewerConfig g_config;
extern bool g_bExit;
extern const GLchar *g_ARB_NV12_fragment_source;
extern const GLchar *g_ARB_I420_fragment_source;

typedef struct DXVA2DevicePriv {
	HMODULE d3dlib;
	HMODULE dxva2lib;
	HANDLE device_handle;
	IDirect3D9       *d3d9;
	IDirect3DDevice9 *d3d9device;
} DXVA2DevicePriv;

std::string ffversion(unsigned ver) {
	unsigned major = ver >> 16;
	unsigned minor = (ver >> 8) & 0xFF;
	unsigned micro = ver & 0xFF;
	std::ostringstream oss;
	oss << major << "." << minor << "." << micro << (micro >= 100 ? "(ff)" : "(lav)");
	return oss.str();
}

AVVideoPlayer::AVVideoPlayer()
{
	id = 0;
	throttle = 0;
	buffer_in_millis = 0;
	buffer_in_frames = 0;
	m_pAVFormatCtx = NULL;
	m_pAVCodecCtx = NULL;
	m_pAVCodec = NULL;
	m_url = std::string("");
	m_label = std::string("");
	m_c_tel = std::string("");
	m_tunnel_url = std::string("");
	m_status = std::string(FF_STATUS_IDLE);
	bIsStarted=false;
	sHWaccel = std::string("auto");
	m_pAVHw_device_ctx = NULL;
	AVHW_device_type = AV_HWDEVICE_TYPE_NONE;
	AVHw_pix_fmt = AV_PIX_FMT_NONE;
	AVSw_pix_fmt = AV_PIX_FMT_NONE;

	frame_rate=25.0;
	frame_width=0;
	frame_height=0;
	m_bIsRolling=false;
	m_bRestart=false;


	for(int j=0; j<VIDEO_PICTURE_QUEUE_SIZE; j++){
		input_framequeue[j].frame = NULL;
		input_framequeue[j].pts = 0;
		input_framequeue[j].fps = 0;
		input_framequeue[j].time_to_next = -1;	
		input_framequeue[j].guessed_time_to_next = -1;	
		input_framequeue[j].locked = false;	

//		input_packetqueue[j].packet = NULL;
/*
		av_init_packet(&input_packetqueue[j].packet);	
		input_packetqueue[j].packet->size = 0;
		input_packetqueue[j].packet->data = NULL;
*/
	}

	sdl_texture=NULL;
	glTexture = NULL;
	hDX9Device = NULL;
	hGLSharedTexture = NULL;
	m_currentThread = 0;

	put_count=0;
	get_count=-(VIDEO_PICTURE_QUEUE_SIZE/2);
	read_pts=0;
	write_pts=0;
	queue_read_index=-1;
	queue_write_index=-1;

	m_ShaderFormat=SHADERFORMAT_NONE;

    //opengl context needs to be shared with SDL context
//       SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
//        m_ctx = SDL_GL_CreateContext(window);
	mutex = SDL_CreateMutex();
	LOG_DEBUG( "[AVVideoPlayer %x] SDL_CreateMutex..", this);

	AV_initLibrary();
}

AVVideoPlayer::~AVVideoPlayer()
{
    stopMedia();
	AV_clean();
	if(mutex){
		SDL_DestroyMutex(mutex);
	}
}

void AVVideoPlayer::drawWithOpenglInterop(void)
{
	glClearColor(0.0, 0.0, 0.0, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);

    // Lock the shared surface
    if (WGLEW_NV_DX_interop)
    {
		wglDXLockObjectsNV(hDX9Device, 1, &hGLSharedTexture);

		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, glTexture);

		glPushMatrix();

		glBegin(GL_QUADS);
			glTexCoord2f((GLfloat)frame_left, (GLfloat)frame_top);
			glVertex2f(0.0,0.0);
			glTexCoord2f((GLfloat)frame_right, (GLfloat)frame_top);
			glVertex2f((GLfloat)g_config.width, 0.0);
			glTexCoord2f((GLfloat)frame_right, (GLfloat)frame_bottom);
			glVertex2f((GLfloat)g_config.width, (GLfloat)g_config.height);
			glTexCoord2f((GLfloat)frame_left, (GLfloat)frame_bottom);
			glVertex2f(0.0, (GLfloat)g_config.height);
		glEnd();

		glPopMatrix();

	//    SwapBuffers(g_hDCGL);

		wglDXUnlockObjectsNV(hDX9Device, 1, &hGLSharedTexture);
    }
}

/*
LPDIRECT3D9EX g_pD3d = NULL;
LPDIRECT3DDEVICE9EX g_pDevice = NULL;
IDirect3DSurface9*  g_pSharedSurface = NULL;
HANDLE              g_hSharedSurface = NULL;
IDirect3DTexture9*  g_pSharedTexture = NULL;
HANDLE              g_hSharedTexture = NULL;

HDC                 g_hDCGL = NULL;
HANDLE              g_hDX9Device = NULL;
HANDLE              g_hGLSharedTexture = NULL;
GLuint g_GLTexture = NULL;
*/
bool AVVideoPlayer::initInteropDX9(AVHWDeviceContext *ctx, AVFrame *pFrame)
{
	if(!pFrame->data[3]){
		LOG_DEBUG( "[AVVideoPlayer %x] initInterop failed: IDirect3DSurface9* is NULL", this);
		goto fail;
	}

	IDirect3DSurface9 *pSharedSurface = (IDirect3DSurface9*)pFrame->data[3];
	LOG_DEBUG( "[AVVideoPlayer %x] initInterop: found IDirect3DSurface9*", this);
	Sleep(2);
	IDirect3DDevice9 *pDevice = NULL;
	HANDLE hSharedSurface = NULL;
	

	IDirect3DDevice9 *pDevice2 = NULL;
	HRESULT hr = pSharedSurface->GetDevice(&pDevice2);
	if(hr == D3D_OK){
		LOG_DEBUG( "[AVVideoPlayer %x] initInterop: found IDirect3DSurface9->GetDevice  ok [%d] [%x][caps: %d x %d]", this, hr, pDevice2, pDevice2->Caps.MaxTextureWidth, pDevice2->Caps.MaxTextureHeight);
		Sleep(2);
	}else{
		LOG_DEBUG( "[AVVideoPlayer %x] initInterop failed: IDirect3DSurface9->GetDevice [%d]", this, hr);
		Sleep(2);
		goto fail;
	}

/*
	if(!ctx->user_opaque){
		LOG_DEBUG( "[AVVideoPlayer %x] initInterop failed: user_opaque of context is NULL", this);
		goto fail;
	}
	LOG_DEBUG( "[AVVideoPlayer %x] initInterop: found user_opaque of context", this);
	Sleep(2);
	DXVA2DevicePriv *priv = (DXVA2DevicePriv *)ctx->user_opaque;
	pDevice = priv->d3d9device;
	hSharedSurface = priv->device_handle;
	LOG_DEBUG( "[AVVideoPlayer %x] initInterop: [d3d9device: %x][caps: %d x %d][hSharedSurface: %x]", this, pDevice, pDevice->Caps.MaxTextureWidth, pDevice->Caps.MaxTextureHeight, hSharedSurface);
	Sleep(2);
*/
    // Register the shared DX texture with OGL
    if (WGLEW_NV_DX_interop2)
    {
		LOG_DEBUG( "[AVVideoPlayer %x] initInterop: found WGLEW_NV_DX_interop extension, try to wglDXOpenDeviceNV of device %x", this, pDevice);
		Sleep(2);
        // Acquire a handle to the D3D device for use in OGL
        HANDLE g_hDX9Device = wglDXOpenDeviceNV(pDevice);
        if (g_hDX9Device)
        {
			LOG_DEBUG( "[AVVideoPlayer %x] initInterop: wglDXOpenDeviceNV ok of device [0x00%x]", this, GetLastError());
			Sleep(2);
            glGenTextures(1, &glTexture);

            // This registers a resource that was created as shared in DX with its shared handle
//            bool success = wglDXSetResourceShareHandleNV(pSharedSurface, hSharedSurface);
//			LOG_DEBUG( "[AVVideoPlayer %x] initInterop failed: wglDXSetResourceShareHandleNV returns %d", this, success);

            // g_hGLSharedTexture is the shared texture data, now identified by the glTexture name
            hGLSharedTexture = wglDXRegisterObjectNV(hDX9Device,
                                                       pSharedSurface,
                                                       glTexture,
                                                       GL_TEXTURE_2D,
                                                       WGL_ACCESS_READ_ONLY_NV);
			if(!hGLSharedTexture){
				LOG_DEBUG( "[AVVideoPlayer %x] initInterop failed: wglDXRegisterObjectNV failed", this);
				goto fail;
			LOG_DEBUG( "[AVVideoPlayer %x] initInterop sucess!!!", this);
			}
        }else{
			LOG_DEBUG( "[AVVideoPlayer %x] initInterop failed: wglDXOpenDeviceNV failed [0x00%x]", this, GetLastError());
			Sleep(2);
			goto fail;
		}
	}else{
		LOG_DEBUG( "[AVVideoPlayer %x] initInterop failed: WGLEW_NV_DX_interop not verified", this);
		Sleep(2);
		goto fail;
	}
	return true;
fail:
	return false;
}

/*
    if (WGLEW_NV_DX_interop)
    {
        if (g_hGLSharedTexture)
            wglDXUnregisterObjectNV(g_hDX9Device, g_hGLSharedTexture);
        if (g_hDX9Device)
            wglDXCloseDeviceNV(g_hDX9Device);
    }
    if (g_pSharedSurface)
        g_pSharedSurface->Release();
    if (g_pSharedTexture)
        g_pSharedTexture->Release();
    if (g_pVB)
        g_pVB->Release();
    if (g_pDevice)
        g_pDevice->Release();
    if (g_pD3d)
		g_pD3d->Release();
*/

int AVVideoPlayer::AV_copy_frame(AVFrame* src, AVFrame* dst){
	if(src == NULL)
		return -999;
//	if(dst)
//		av_frame_free(&dst);
//	dst = av_frame_alloc();
	if(!dst)	
		return -998;
	int ret;
/*
	dst->format = src->format;
	dst->width = src->width;
	dst->height = src->height;
	dst->channels = src->channels;
	dst->channel_layout = src->channel_layout;
	dst->nb_samples = src->nb_samples;
//	ret = av_frame_get_buffer(dst, 0);
//	ret = av_frame_get_buffer(dst, 32);
	if(ret < 0){
		LOG_ERROR("av_frame_get_buffer FAILED [%d] ", ret);
		return ret;
	}
	av_frame_unref(dst);
	av_frame_move_ref(dst, src);
	return 0;
*/

/*
	dst = av_frame_clone(src);
	return 0;

*/
	dst->format = src->format;
	dst->width = src->width;
	dst->height = src->height;
	dst->channels = src->channels;
	dst->channel_layout = src->channel_layout;
	dst->nb_samples = src->nb_samples;
	ret = av_frame_get_buffer(dst, 0);
//	ret = av_frame_get_buffer(dst, 32);
	if(ret < 0){
		char errbuf[256];
		av_strerror(ret, errbuf, sizeof(errbuf));
		switch(ret)
		{
			case AVERROR_EXIT:
			case AVERROR(ENOMEM):
				LOG_ERROR("av_frame_get_buffer FAILED  [%d] [%s] this error need exit", ret, errbuf );
				g_bExit=true;
				break;
			default:
				LOG_ERROR("av_frame_get_buffer FAILED [%d] %s", ret, errbuf);
				break;
		}

		return ret;
	}
//return ret;
	ret = av_frame_copy(dst, src);
	if(ret < 0){
		char errbuf[256];
		av_strerror(ret, errbuf, sizeof(errbuf));
		LOG_ERROR("av_frame_copy FAILED [%d] %s", ret, errbuf);
		return ret;
	}
/*
	ret = av_frame_copy_props(dst, src);
	if(ret < 0){
		char errbuf[256];
		av_strerror(ret, errbuf, sizeof(errbuf));
		LOG_ERROR("av_frame_copy_props FAILED [%d] %s", ret, errbuf);
		return ret;
	}
*/
//	dst->pts = src->pts;
	return ret;

}
int AVVideoPlayer::AV_copy_packet(AVPacket &src, AVPacket &dst)
{
	//si inizializza la struttura
	if(dst.data){
		free(dst.data);
		dst.data = NULL;
		dst.size = 0;
	}

	// si copiano i dati
	dst = AVPacket(src);
	dst.data = reinterpret_cast<uint8_t*>(new uint64_t[(src.size + AV_INPUT_BUFFER_PADDING_SIZE)/sizeof(uint64_t) + 1]);
	dst.size = src.size;
	dst.pts = src.pts;
	memcpy(dst.data, src.data, src.size);
	return 0;
}


int AVVideoPlayer::AV_copy_packet2(AVPacket *src, AVPacket *dst)
{
#ifdef LOG_ALL
		LOG_PARANOIC("AV_copy_packet2 entry [src %x] [dst %x]", src, dst);
#endif
	if(!src)
		return -1;
	//si inizializza la struttura
	if(!dst){
		dst = (AVPacket*)malloc(sizeof(struct AVPacket));
		av_init_packet(dst);
		dst->size = 0;
		dst->data = NULL;
	}
	if(dst->data){
		free(dst->data);
		dst->data = NULL;
		dst->size = 0;
	}


	// si copiano i dati
//	av_packet_ref(dst, src);
//	dst = av_packet_clone(src);
//	av_new_packet
	av_packet_ref(dst, src);
/*
	dst->data = reinterpret_cast<uint8_t*>(new uint64_t[(src->size + AV_INPUT_BUFFER_PADDING_SIZE)/sizeof(uint64_t) + 1]);
	dst->size = src->size;
	dst->pts = src->pts;
	dst->stream_index = src->stream_index;
	memcpy(dst->data, src->data, src->size);
*/
//	av_packet_unref(src);
#ifdef LOG_ALL
	LOG_PARANOIC("AV_copy_packet2 exit [src %x] [dst %x][dst.size %d]", src, dst, dst->size);
#endif
	return 0;
}

void AVVideoPlayer::AV_initLibrary()
{
	// Initialize library
	av_log_set_level( AV_LOG_INFO ); // AV_LOG_TRACE, AV_LOG_DEBUG AV_LOG_INFO
	av_register_all();
	avcodec_register_all(); 	
	avformat_network_init();
	LOG_DEBUG("AV_initLibrary [0x%x] FFmpeg library: [avcodec: %s][avformat: %s][avutil: %s][swscale: %s]", this, ffversion(avcodec_version()).c_str(), ffversion(avformat_version()).c_str(), ffversion(avutil_version()).c_str(), ffversion(swscale_version()).c_str());	
}
void AVVideoPlayer::AV_clean()
{
	LOG_PARANOIC("Player[%d] AV_clean..", this->id );
	if(this->m_pAVCodecCtx){
		LOG_TRACE("Player[%d] try to free CodecContext", this->id );
//			avcodec_close(m_pAVCodecCtx);
		avcodec_free_context(&this->m_pAVCodecCtx);
		this->m_pAVCodec = NULL;
	}
	if(this->m_pAVFormatCtx){
		LOG_TRACE("Player[%d] try to close FormatContext", this->id );
		avformat_close_input(&this->m_pAVFormatCtx);
	}
	if(this->m_pAVHw_device_ctx){
		LOG_TRACE("Player[%d] try to free HwDeviceContext", this->id );
		av_buffer_unref(&this->m_pAVHw_device_ctx);
		this->m_pAVHw_device_ctx = NULL;
	}
}

int AVVideoPlayer::AV_setup(SDL_threadID threadID)
{
	LOG_DEBUG("AV_setup init [0x%x]", this);
	//load input
	AV_clean();
	
	LOG_INFO("opening input: %s", m_url.c_str());

	if(this->m_pAVFormatCtx == NULL){
/*
		// Initialize library
		av_log_set_level( AV_LOG_INFO ); // AV_LOG_TRACE, AV_LOG_DEBUG AV_LOG_INFO
		av_register_all();
		avcodec_register_all(); 	
		avformat_network_init();
*/
		this->m_pAVFormatCtx = avformat_alloc_context();

		this->m_pAVFormatCtx->interrupt_callback.callback = AV_interrupt_cb;
		this->m_pAVFormatCtx->interrupt_callback.opaque = this;
	}



	AVDictionary *opts = 0;

	if(this->useTcp){
//			av_dict_set(&opts, "rtsp_transport", "tcp", 0);
		av_dict_set(&opts, "rtsp_flags", "prefer_tcp", 0);
		av_dict_set(&opts, "stimeout", "30000000", 0);
		LOG_DEBUG("FormatContext: [transport protocol: TCP]");
	}else{
//			av_dict_set(&opts, "rtsp_flags", "prefer_tcp", 0);
//		av_dict_set(&opts, "rtsp_transport", "udp", 0);
//		av_dict_set(&opts, "rtsp_transport", "http", 0);

//			av_dict_set(&opts, "reorder_queue_size", "25", 0);



		av_dict_set(&opts, "stimeout", "5000000", 0);




//		av_dict_set(&opts, "max_delay", "200000", 0);
//		av_dict_set(&opts, "buffer_size", "500000000", 0);

	}


	int ret = 0;
	ret = avformat_open_input(&this->m_pAVFormatCtx, this->m_url.c_str(), NULL, &opts);
	if(ThreadNeedStop(threadID)){
		LOG_DEBUG("Player[%d] open [%s][%s] aborted (%s)", this->id, this->m_label.c_str(), this->m_url.c_str(), (g_bExit?"exit from application":"stop thread"));
		AV_clean();
		return -1;
	}
	if(ret!=0){
		char errbuf[256];
		av_strerror(ret, errbuf, sizeof(errbuf));
		if(ret == AVERROR(ETIMEDOUT))
			sprintf(errbuf, "ETIMEDOUT");
		LOG_ERROR("Unable to open input [%s][%s] (ret: %d) (%s)", this->m_label.c_str(), this->m_url.c_str(), ret, errbuf);
		this->SetStatus(FF_STATUS_MALFUNCTION);
		if(ret == AVERROR_EXIT){
			LOG_ERROR("%s: so now EXIT", errbuf);
			g_bExit=true;
		}
		AV_clean();
		return -1;
	}

	av_format_inject_global_side_data(this->m_pAVFormatCtx);
	ret = avformat_find_stream_info(this->m_pAVFormatCtx, NULL);
	if(ret<0)
	{
		char errbuf[256];
		av_strerror(ret, errbuf, sizeof(errbuf));
		LOG_ERROR("Unable to find stream information [%s][%s] (ret: %d) (%s)", this->m_label.c_str(), this->m_url.c_str(), ret, errbuf);
		this->SetStatus(FF_STATUS_MALFUNCTION);
		AV_clean();
		return ret;
	}
//	av_read_play(this->m_pAVFormatCtx);

	LOG_DEBUG("FormatContext: [max_delay %d][max_index_size %d][max_picture_buffer %d]", this->m_pAVFormatCtx->max_delay, this->m_pAVFormatCtx->max_index_size, this->m_pAVFormatCtx->max_picture_buffer, this->m_pAVFormatCtx->protocol_whitelist);

	this->videoindex=-1;

	this->videoindex = av_find_best_stream(this->m_pAVFormatCtx, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
	if(this->videoindex < 0)
	{
		LOG_ERROR("Didn't find a video stream. [%s]", this->m_url.c_str());
		this->SetStatus(FF_STATUS_MALFUNCTION);
		AV_clean();
		return -1;
	}

	LOG_DEBUG("Codec info [Size %d x %d]", this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->width, this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->height);
	LOG_DEBUG("[id %d][profile %d][level %d][mimeType: %s]", this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->codec_id, this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->profile, this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->level, AV_get_mimetype(this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->codec_id, this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->profile, this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->level).c_str() );
	double avg_frame_rate = av_q2d(this->m_pAVFormatCtx->streams[this->videoindex]->avg_frame_rate);
	double r_frame_rate = av_q2d(this->m_pAVFormatCtx->streams[this->videoindex]->r_frame_rate);
	AVRational guessed_fps = av_guess_frame_rate(this->m_pAVFormatCtx, this->m_pAVFormatCtx->streams[this->videoindex], NULL);
//	LOG_DEBUG("Framerate [avg num %d / %d][avg %f][real %f][timebase %f]", that->m_pAVFormatCtx->streams[that->videoindex]->avg_frame_rate.num, that->m_pAVFormatCtx->streams[that->videoindex]->avg_frame_rate.den, avg_frame_rate, r_frame_rate, av_q2d(that->m_pAVFormatCtx->streams[that->videoindex]->time_base) );
	LOG_DEBUG("Framerate [avg num %d / %d][avg %f][real %f][guessed %d / %d][timebase %f]", this->m_pAVFormatCtx->streams[this->videoindex]->avg_frame_rate.num, this->m_pAVFormatCtx->streams[this->videoindex]->avg_frame_rate.den, avg_frame_rate, r_frame_rate, guessed_fps.num, guessed_fps.den, av_q2d(this->m_pAVFormatCtx->streams[this->videoindex]->time_base) );
	this->frame_rate = r_frame_rate;
	if(this->frame_rate <= 0)
		this->frame_rate = 25.0;

	if(ThreadNeedStop(threadID)){
		LOG_DEBUG("Player[%d] open [%s][%s] aborted (%s)", this->id, this->m_label.c_str(), this->m_url.c_str(), (g_bExit?"exit from application":"stop thread"));
		AV_clean();
		return -1;
	}

init_decoder_step:
	if ((!this->m_bIsRolling)&&(this->sHWaccel != "none")){
		if(this->init_decoder(this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->codec_id, true) == false)
		{
			LOG_WARNING("Impossible to init hardware decoder for [%d]. Retry with software decoder..", this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->codec_id );
			if(this->init_decoder(this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->codec_id, false) == false)
			{
				LOG_ERROR("Impossible to init software decoder for [%d].", this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->codec_id );
				this->SetStatus(FF_STATUS_MALFUNCTION);
				AV_clean();
				return -1;
			}
		}
	}else{
		if(this->init_decoder(this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->codec_id, false) == false)
		{
			LOG_ERROR("Impossible to init software decoder for [%d] not found.", this->m_pAVFormatCtx->streams[this->videoindex]->codecpar->codec_id );
			this->SetStatus(FF_STATUS_MALFUNCTION);
			AV_clean();
			return -1;
		}
	}

	if(ThreadNeedStop(threadID)){
		LOG_DEBUG("Player[%d] open [%s][%s] aborted (%s)", this->id, this->m_label.c_str(), this->m_url.c_str(), (g_bExit?"exit from application":"stop thread"));
		AV_clean();
		return -1;
	}

	AVDictionary *opts1 = NULL;

//	av_dict_set(&opts1, "refcounted_frames", "1", 0);
//	av_dict_set(&opts1, "muxdelay", "0.5", 0);
//	av_dict_set(&opts1, "max_delay", "1000000", 0);
//	av_dict_set(&opts1, "reorder_queue_size", "30", 0);
//	that->m_pAVCodecCtx->has_b_frames = 12;
	this->m_pAVCodecCtx->delay = 15;



	LOG_DEBUG("avcodec_open2..");
	if ((ret = avcodec_open2(this->m_pAVCodecCtx, this->m_pAVCodec, &opts1)) < 0) {
		char errbuf[256];
		av_strerror(ret, errbuf, sizeof(errbuf));
		LOG_ERROR("Could not open codec.. (ret: %d) (%s)", ret, errbuf);
		this->SetStatus(FF_STATUS_MALFUNCTION);
		AV_clean();
		return ret;
	}

	if(ThreadNeedStop(threadID)){
		LOG_DEBUG("Player[%d] open [%s][%s] aborted (%s)", this->id, this->m_label.c_str(), this->m_url.c_str(), (g_bExit?"exit from application":"stop thread"));
		AV_clean();
		return -1;
	}

	if(this->m_pAVHw_device_ctx){
		for (int i = 0;; i++) {
			const AVCodecHWConfig *config = avcodec_get_hw_config(m_pAVCodec, i);
			if (!config) {
				LOG_WARNING("Hardware decoder %s does not support device type %s.", m_pAVCodec->name, av_hwdevice_get_type_name(this->AVHW_device_type));
				this->sHWaccel = "none";
				goto init_decoder_step;
//				return 0;
			}
			if (config->methods & AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX &&
				config->device_type == this->AVHW_device_type) {
//				g_ctx.AVHw_pix_fmt = config->pix_fmt;
				this->AVHw_pix_fmt = config->pix_fmt;
				LOG_INFO("Hardware decoder %s support device type %s. [hardware pixel format %s (%d)]", m_pAVCodec->name, av_hwdevice_get_type_name(this->AVHW_device_type), av_get_pix_fmt_name(this->AVHw_pix_fmt), this->AVHw_pix_fmt );
				break;
			}
		}
	}


	//The output information on position
//    printf("File information -----------------------------------------\n");
	av_dump_format(this->m_pAVFormatCtx, 0, this->m_url.c_str(), 0);
//    printf("-------------------------------------------------\n");
	//------------------------------

//		SDL_GL_MakeCurrent(that->m_win, g_glc);

	this->resize(this->m_pAVCodecCtx->width, this->m_pAVCodecCtx->height);

	if(ThreadNeedStop(threadID)){
		LOG_DEBUG("Player[%d] open [%s][%s] aborted (%s)", this->id, this->m_label.c_str(), this->m_url.c_str(), (g_bExit?"exit from application":"stop thread"));
		AV_clean();
		return -1;
	}

	return 1;
}

bool AVVideoPlayer::ThreadNeedStop(SDL_threadID threadID)
{
	bool ret = ((g_bExit)||(threadID != this->m_currentThread));
	if(ret)
		LOG_VERBOSE("Player[%d] ThreadNeedStop", this->id );
	return ret;
}

int AVVideoPlayer::decode_thread(void *arg)
{
//	SDL_threadID thisThread = SDL_GetThreadID(NULL);

	AVVideoPlayer* that = static_cast<AVVideoPlayer*>(arg);
	int ret=0;
	LOG_DEBUG("Player[%d] decode_thread entry", that->id);
	//si presuppone che il thread di lettura sia ancora in piedi
	SDL_threadID readThread = that->m_currentThread;

	if(!that->m_pAVFormatCtx){
		LOG_WARNING("[player %d] decode_thread need to stop: AVFormatCtx is NULL", that->id );
		return -1;
	}

	AVFrame *pFrame = NULL;

	AVFrame *tmp_frame = NULL;


	struct SwsContext *img_convert_ctx=NULL;

	that->AVSw_pix_fmt = that->m_pAVCodecCtx->pix_fmt;


	bool needSwsScale = true;
	bool firstTime = true;
	LOG_DEBUG("size [original %d x %d] [displayed %d x %d]", that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, g_ctx.displayRect.w, g_ctx.displayRect.h );

//	AVPacket *packet=NULL;
	AVPacket pkt1, *packet = &pkt1;

//---------------
	int got_picture;

	Uint32 rate_time = 40; //40 ms. assuming 25 fps
	if(that->frame_rate>0)
		rate_time = (1000.0/that->frame_rate);
	LOG_DEBUG("assumed [framerate %.3f fps] [delay %d ms]", that->frame_rate, rate_time );

	SYSTEMTIME T0, T1, T2, T3, T4, T5, T6, T7, T8;
	GetSystemTime(&T0);
	GetSystemTime(&T5);
	GetSystemTime(&T6);
	GetSystemTime(&T7);
	GetSystemTime(&T8);


	long num_frames=0, error=0, I_frames=0, P_frames=0, B_frames=0;
	double frame_pts, old_pts=0;
	that->average_bitrate = 0;
	int average_size = 0;
	char errbuf[512];
	int k=0;
	char frame_type;
	bool bstop = false;
	const Uint32 timeout = 50;
	while(that->ThreadNeedStop(readThread) == false)
	{
		if(that->GetPacketFromQueue(&that->input_packetqueue, packet, 1, readThread, 50) < 0) {
			LOG_PARANOIC("[player %d] GetPacketFromQueue < 0 means we quit getting packets", that->id);
			// means we quit getting packets
			break;
		}
		if(packet == NULL){
#ifdef LOG_ALL
			LOG_PARANOIC("[player %d] GetPacketFromQueue returns packet NULL", that->id);
#endif
			goto continue_tour_decode;
		}

//		goto continue_tour_decode;


		ret = 0;


		if(!that->m_pAVFormatCtx){
			LOG_WARNING("[player %d] decode_thread need to stop: AVFormatCtx is NULL", that->id );
			break;
		}

		if(packet->stream_index != that->videoindex){
#ifdef LOG_ALL
			LOG_PARANOIC("[player %d] packet->stream_index [%d] not videoindex [%d]", that->id, packet->stream_index, that->videoindex);
#endif
			goto continue_tour_decode;
		}

		GetSystemTime(&T2);
	
		ret = avcodec_send_packet(that->m_pAVCodecCtx, packet);
		switch(ret)
		{
			case 0:
				//ok continue
				break;
			case AVERROR(EAGAIN):
				av_strerror(ret, errbuf, sizeof(errbuf));
				LOG_VERBOSE("[player %d]avcodec_send_packet [ret %d] EAGAIN [%s]", that->id, ret, errbuf);
				break;
			case AVERROR_EOF:
			case AVERROR(EINVAL):
			case AVERROR_EXTERNAL:
				av_strerror(ret, errbuf, sizeof(errbuf));
				LOG_ERROR("[player %d]avcodec_send_packet: Frame getting error (%d) [%s] exit from thread!", that->id, ret, errbuf);
				that->SetStatus(FF_STATUS_MALFUNCTION);
				bstop=true;
				goto continue_tour_decode;
			case AVERROR_INVALIDDATA:
				if(that->sHWaccel != "none"){
					that->sHWaccel = "none";
					LOG_WARNING("[player %d] avcodec_send_packet AVERROR_INVALIDDATA: restarting thread!", that->id);
					that->m_bRestart=true;
					bstop=true;
					goto continue_tour_decode;
				}
				LOG_WARNING("[player %d] avcodec_send_packet AVERROR_INVALIDDATA: skipping packet", that->id);
				goto continue_tour_decode;	
			default:
				av_strerror(ret, errbuf, sizeof(errbuf));
				LOG_ERROR("[player %d]avcodec_send_packet [ret %d] [%s]: skipping packet", that->id, ret, errbuf);
				goto continue_tour_decode;	
		}


		if(that->ThreadNeedStop(readThread) || bstop){
			goto continue_tour_decode;
		}
		if(!that->m_pAVFormatCtx){
			LOG_WARNING("[player %d] decode_thread need to stop: AVFormatCtx is NULL", that->id );
			break;
		}


		k=0;
		while(1){ // avcodec_receive_frame  loop
			if(pFrame)
				av_frame_free(&pFrame);
			pFrame = av_frame_alloc();
			if(pFrame == NULL) {
				LOG_ERROR("[player %d] av_frame_alloc failed [%s][%s] ENOMEM: this error need exit", that->id, that->m_label.c_str(), that->m_url.c_str() );
				g_bExit=true;
				bstop=true;
				goto continue_tour_decode;
			}

			ret = avcodec_receive_frame(that->m_pAVCodecCtx, pFrame);
			switch(ret)
			{
				case 0:
					//ok continue
					got_picture = 1;
					k++;
					break;
				case AVERROR(EAGAIN):
					av_strerror(ret, errbuf, sizeof(errbuf));
#ifdef LOG_ALL
					if(k==0){
						LOG_PARANOIC("[player %d]avcodec_receive_frame: EAGAIN(%d) (%s)!", that->id, ret, errbuf);
					}
#endif
					got_picture = 0;
					break;
				case AVERROR_EOF:
					av_strerror(ret, errbuf, sizeof(errbuf));
#ifdef LOG_ALL
					LOG_PARANOIC("[player %d]avcodec_receive_frame: EOF(%d) (%s)!", that->id, ret, errbuf);
#endif
					got_picture = 0;
//					bstop=true;
//					goto continue_tour_decode;
					break;
				case AVERROR_EXIT:
				case AVERROR(EBADF):
				case AVERROR(ENOMEM):
					av_strerror(ret, errbuf, sizeof(errbuf));
					LOG_ERROR("[player %d]avcodec_receive_frame [%s][%s] [%d] [%s] this error need exit", that->id, that->m_label.c_str(), that->m_url.c_str(), ret, errbuf );
					g_bExit=true;
					bstop=true;
					goto continue_tour_decode;
				default:
					av_strerror(ret, errbuf, sizeof(errbuf));
					LOG_ERROR("[player %d]avcodec_receive_frame: some other decoding error (%d) (%s)!", that->id, ret, errbuf);
					that->SetStatus(FF_STATUS_MALFUNCTION);
					got_picture = 0;
					break;
			}
//				LOG_PARANOIC("[player %d]avcodec_receive_frame [ret %d] [frame %x]", that->id, ret, pFrame);
			if(pFrame == NULL) {
				LOG_VERBOSE("[player %d]avcodec_receive_frame: none frame returned!", that->id);
//					that->SetStatus(FF_STATUS_MALFUNCTION);
				got_picture = 0;
				goto continue_tour_decode;
			}else if(got_picture != 1) {
				goto continue_tour_decode;
			}

			// ********************* abbiamo una nuova frame valida ***************************************
			GetSystemTime(&T3);

			if(that->ThreadNeedStop(readThread) || bstop){
				goto continue_tour_decode;
			}
			if((!that->m_pAVFormatCtx)||(!that->m_pAVCodecCtx)){
				LOG_WARNING("[player %d] decode_thread need to stop: AVContext is NULL", that->id );
				break;
			}


			if(firstTime){
				firstTime=false;
//				int sws_algo = SWS_BICUBIC; //default, bicubic
//				int sws_algo = SWS_FAST_BILINEAR;
				int sws_algo = SWS_POINT;
				if((that->AVHw_pix_fmt != AV_PIX_FMT_NONE)&&(pFrame)&&(pFrame->hw_frames_ctx)){ // HW ACCELERATION
					if((that->AVHw_pix_fmt == AV_PIX_FMT_DXVA2_VLD)||
					   (that->AVHw_pix_fmt == AV_PIX_FMT_D3D11VA_VLD)||
					   (that->AVHw_pix_fmt == AV_PIX_FMT_D3D11)||
					   (that->AVHw_pix_fmt == AV_PIX_FMT_QSV)||
					   (that->AVHw_pix_fmt == AV_PIX_FMT_CUDA)){
						if(that->m_bIsRolling){ //se c'e' accelerazione hardware e siamo in rolling forzo l'uscita a I420 per tutte
							that->AVSw_pix_fmt = AV_PIX_FMT_NV12;
							that->m_ShaderFormat = I420_SHADERFORMAT;
							img_convert_ctx = sws_getContext(that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, that->AVSw_pix_fmt, that->frame_width, that->frame_height, AV_PIX_FMT_YUV420P, sws_algo, NULL, NULL, NULL); 
							needSwsScale = true;
							LOG_DEBUG("stream is rolling so we need an uniform format [original %d x %d, hw format %s (%d), sw format %s (%d)] [scaled to %d x %d, format %s (%d)[algorithm %d]][then converted to RGBA by I420 shader]", that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, av_get_pix_fmt_name(that->AVHw_pix_fmt), that->AVHw_pix_fmt, av_get_pix_fmt_name(that->AVSw_pix_fmt), that->AVSw_pix_fmt, that->frame_width, that->frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUV420P), AV_PIX_FMT_YUV420P, sws_algo );
							if(img_convert_ctx == NULL)
								LOG_ERROR("sws_getContext FAILED [original %d x %d, format %s (%d)] [converted %d x %d, format %s (%d)][algorithm %d]", that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, av_get_pix_fmt_name(that->m_pAVCodecCtx->pix_fmt), that->m_pAVCodecCtx->pix_fmt, that->frame_width, that->frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUV420P), AV_PIX_FMT_YUV420P, sws_algo );
						}else{
							if(g_ctx.sRender=="gl"){
								needSwsScale = false;
								that->AVSw_pix_fmt = AV_PIX_FMT_NV12;
								that->m_ShaderFormat = NV12_SHADERFORMAT;
								LOG_DEBUG("stream not need to be scaled [converted from hw format %s (%d), sw format %s (%d) to RGBA by NV12 shader] 2", av_get_pix_fmt_name(that->AVHw_pix_fmt), that->AVHw_pix_fmt, av_get_pix_fmt_name(AV_PIX_FMT_NV12), AV_PIX_FMT_NV12 );
							}else{
								that->AVSw_pix_fmt = AV_PIX_FMT_NV12;
								that->m_ShaderFormat = I420_SHADERFORMAT;
								img_convert_ctx = sws_getContext(that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, that->AVSw_pix_fmt, that->frame_width, that->frame_height, AV_PIX_FMT_YUV420P, sws_algo, NULL, NULL, NULL); 
								needSwsScale = true;
								LOG_DEBUG("stream need to be scaled due to SDL renderer [original %d x %d, hw format %s (%d), sw format %s (%d)] [scaled to %d x %d, format %s (%d)[algorithm %d]][then blitted by SDL renderer]", that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, av_get_pix_fmt_name(that->AVHw_pix_fmt), that->AVHw_pix_fmt, av_get_pix_fmt_name(that->AVSw_pix_fmt), that->AVSw_pix_fmt, that->frame_width, that->frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUV420P), AV_PIX_FMT_YUV420P, sws_algo );
								if(img_convert_ctx == NULL)
									LOG_ERROR("sws_getContext FAILED [original %d x %d, format %s (%d)] [converted %d x %d, format %s (%d)][algorithm %d]", that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, av_get_pix_fmt_name(that->m_pAVCodecCtx->pix_fmt), that->m_pAVCodecCtx->pix_fmt, that->frame_width, that->frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUV420P), AV_PIX_FMT_YUV420P, sws_algo );
							}
						}
					}
					else if((that->m_pAVCodecCtx->pix_fmt == AV_PIX_FMT_YUV420P)||
							(that->m_pAVCodecCtx->pix_fmt == AV_PIX_FMT_YUVJ420P)){
						needSwsScale = false;
						that->AVSw_pix_fmt = AV_PIX_FMT_YUV420P;
						that->m_ShaderFormat = I420_SHADERFORMAT;
						LOG_DEBUG("stream not need to be scaled [converted from hw format %s (%d), sw format %s (%d) to RGBA by I420 shader] 2", av_get_pix_fmt_name(that->AVHw_pix_fmt), that->AVHw_pix_fmt, av_get_pix_fmt_name(that->m_pAVCodecCtx->pix_fmt), that->m_pAVCodecCtx->pix_fmt );
					}else{
						that->AVSw_pix_fmt = AV_PIX_FMT_YUV420P;
						that->m_ShaderFormat = I420_SHADERFORMAT;
						img_convert_ctx = sws_getContext(that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, that->m_pAVCodecCtx->pix_fmt, that->frame_width, that->frame_height, AV_PIX_FMT_YUV420P, sws_algo, NULL, NULL, NULL); 
						needSwsScale = true;
						LOG_DEBUG("stream need to be scaled [original %d x %d, hw format %s (%d), sw format %s (%d)] [scaled to %d x %d, format %s (%d)[algorithm %d]][then converted to RGBA by I420 shader]", that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, av_get_pix_fmt_name(that->AVHw_pix_fmt), that->AVHw_pix_fmt, av_get_pix_fmt_name(that->m_pAVCodecCtx->pix_fmt), that->m_pAVCodecCtx->pix_fmt, that->frame_width, that->frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUV420P), AV_PIX_FMT_YUV420P, sws_algo );
						if(img_convert_ctx == NULL)
							LOG_ERROR("sws_getContext FAILED [original %d x %d, format %s (%d)] [converted %d x %d, format %s (%d)][algorithm %d]", that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, av_get_pix_fmt_name(that->m_pAVCodecCtx->pix_fmt), that->m_pAVCodecCtx->pix_fmt, that->frame_width, that->frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUV420P), AV_PIX_FMT_YUV420P, sws_algo );
					}
				}else{ // NO HW ACCELERATION
					if((that->m_pAVCodecCtx->pix_fmt == AV_PIX_FMT_YUV420P)||
					   (that->m_pAVCodecCtx->pix_fmt == AV_PIX_FMT_YUVJ420P)){
						that->m_ShaderFormat = I420_SHADERFORMAT;
						needSwsScale = false;
	//						decode_on_queue = true;
						LOG_DEBUG("stream not need to be scaled [original %d x %d, format %s (%d)] will be decoded on queue", that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, av_get_pix_fmt_name(that->m_pAVCodecCtx->pix_fmt), that->m_pAVCodecCtx->pix_fmt );
					}else{
						img_convert_ctx = sws_getContext(that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, that->m_pAVCodecCtx->pix_fmt, that->frame_width, that->frame_height, AV_PIX_FMT_YUV420P, sws_algo, NULL, NULL, NULL); 
						needSwsScale = true;
						that->m_ShaderFormat = I420_SHADERFORMAT;
						LOG_DEBUG("stream need to be scaled [original %d x %d, format %s (%d)] [converted %d x %d, format %s (%d)][algorithm %d]", that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, av_get_pix_fmt_name(that->m_pAVCodecCtx->pix_fmt), that->m_pAVCodecCtx->pix_fmt, that->frame_width, that->frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUV420P), AV_PIX_FMT_YUV420P, sws_algo );
						if(img_convert_ctx == NULL)
							LOG_ERROR("sws_getContext FAILED [original %d x %d, format %s (%d)] [converted %d x %d, format %s (%d)][algorithm %d]", that->m_pAVCodecCtx->width, that->m_pAVCodecCtx->height, av_get_pix_fmt_name(that->m_pAVCodecCtx->pix_fmt), that->m_pAVCodecCtx->pix_fmt, that->frame_width, that->frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUV420P), AV_PIX_FMT_YUV420P, sws_algo );
					}
				}
			}


			frame_pts = pFrame->pts * av_q2d(that->m_pAVFormatCtx->streams[that->videoindex]->time_base);
			that->frame_rate = av_q2d( that->m_pAVFormatCtx->streams[that->videoindex]->r_frame_rate );
			rate_time = (1000.0/that->frame_rate);

			

			frame_type = av_get_picture_type_char(pFrame->pict_type);
			if(frame_type == 'I')
				I_frames++;
			else if(frame_type == 'P')
				P_frames++;
			else if(frame_type == 'B')
				B_frames++;

			if(that->queue_write_index >= 0){
				//sulla base dei PTS vecchio/nuovo si imposta il tempo di attesa
				if(old_pts >= frame_pts){
					that->frame_rate = av_q2d( that->m_pAVFormatCtx->streams[that->videoindex]->r_frame_rate );
					rate_time = (1000.0/that->frame_rate);
					LOG_WARNING("decoded frame PTS_ERROR [%c][frame_pts %f][old_pts %f][assuming time_to_next %d]...", frame_type, frame_pts, old_pts, rate_time);
					that->input_framequeue[that->queue_write_index].time_to_next = rate_time;
					that->input_framequeue[that->queue_write_index].fps = that->frame_rate;
				}else{
					rate_time = (int)round((frame_pts - old_pts)*1000.0);
					that->input_framequeue[that->queue_write_index].time_to_next = rate_time;
					if(frame_pts > old_pts){
						//si calcola il framerate corrente
						that->frame_rate = 1000.0 / rate_time;
						that->input_framequeue[that->queue_write_index].fps = that->frame_rate;
					}
				}
			}

			that->queue_write_index++;
			if(that->queue_write_index == VIDEO_PICTURE_QUEUE_SIZE) {
				that->queue_write_index = 0;
			}

			SDL_LockMutex(that->mutex);
			that->input_framequeue[that->queue_write_index].locked = true;
			SDL_UnlockMutex(that->mutex);

			that->input_framequeue[that->queue_write_index].guessed_time_to_next = (int)round(av_q2d(av_div_q(av_make_q(1000, 1), that->m_pAVFormatCtx->streams[that->videoindex]->r_frame_rate)));
			if(that->input_framequeue[that->queue_write_index].frame){
				av_frame_free(&that->input_framequeue[that->queue_write_index].frame);
			}
			that->input_framequeue[that->queue_write_index].frame = av_frame_alloc();

			GetSystemTime(&T4);
			//decodifica hardware
			if ((that->AVHw_pix_fmt != AV_PIX_FMT_NONE)&&(pFrame->hw_frames_ctx)) {


				if(needSwsScale){
					if(!tmp_frame){
						tmp_frame = av_frame_alloc();
					}

//					LOG_PARANOIC("av_hwframe_transfer_data then sws_scale..");
					// retrieve data from GPU to CPU 
					if ((ret = av_hwframe_transfer_data(tmp_frame, pFrame, 0)) < 0) {
						LOG_ERROR("Error transferring the data to system memory");
						break;
					}

					tmp_frame->pts = pFrame->pts;
					GetSystemTime(&T5);



					// si scala l'immagine nella coda
					if(img_convert_ctx != NULL){
						GetSystemTime(&T6);

						that->input_framequeue[that->queue_write_index].frame->format = AV_PIX_FMT_YUV420P;
						that->input_framequeue[that->queue_write_index].frame->width = that->m_pAVCodecCtx->width;
						that->input_framequeue[that->queue_write_index].frame->height = that->m_pAVCodecCtx->height;
						that->input_framequeue[that->queue_write_index].frame->channels = tmp_frame->channels;
						that->input_framequeue[that->queue_write_index].frame->channel_layout = tmp_frame->channel_layout;
						that->input_framequeue[that->queue_write_index].frame->nb_samples = tmp_frame->nb_samples;
						ret = av_frame_get_buffer(that->input_framequeue[that->queue_write_index].frame, 0);
						if(ret < 0){
							errbuf[256];
							av_strerror(ret, errbuf, sizeof(errbuf));
							LOG_ERROR("av_frame_get_buffer FAILED [%d] (%s)!", ret, errbuf);
						}

						if(sws_scale(img_convert_ctx, (const uint8_t* const*)tmp_frame->data, tmp_frame->linesize, 0, tmp_frame->height, that->input_framequeue[that->queue_write_index].frame->data, that->input_framequeue[that->queue_write_index].frame->linesize) < 0){
							LOG_ERROR("sws_scale failed" );
						}
						that->input_framequeue[that->queue_write_index].frame->pts = tmp_frame->pts;
						GetSystemTime(&T7);
					}
				}else{
					//se non si scala, si copia la frame dalla memoria video direttamente nella coda
					// retrieve data from GPU to CPU 
//					LOG_PARANOIC("av_hwframe_transfer_data to queue..");
					if ((ret = av_hwframe_transfer_data(that->input_framequeue[that->queue_write_index].frame, pFrame, 0)) < 0) {
						LOG_ERROR("Error transferring the data to system memory");
						goto continue_tour_decode;
					}
					tmp_frame = that->input_framequeue[that->queue_write_index].frame;
					tmp_frame->pts = pFrame->pts;
					GetSystemTime(&T5);

				}



			} // fine decodifica hardware
			else{
				// senza decodifica hardware o si scala l'immagine o si copia cosi' com'e'
				GetSystemTime(&T5);
				if(needSwsScale){
					GetSystemTime(&T6);
					// si scala l'immagine nella coda
					if(img_convert_ctx != NULL){
						that->input_framequeue[that->queue_write_index].frame->format = pFrame->format;
						that->input_framequeue[that->queue_write_index].frame->width = that->m_pAVCodecCtx->width;
						that->input_framequeue[that->queue_write_index].frame->height = that->m_pAVCodecCtx->height;
						that->input_framequeue[that->queue_write_index].frame->channels = pFrame->channels;
						that->input_framequeue[that->queue_write_index].frame->channel_layout = pFrame->channel_layout;
						that->input_framequeue[that->queue_write_index].frame->nb_samples = pFrame->nb_samples;
						ret = av_frame_get_buffer(that->input_framequeue[that->queue_write_index].frame, 0);
	//							ret = av_frame_get_buffer(that->input_framequeue[that->queue_write_index].frame, 32);
						if(ret < 0){
							errbuf[256];
							av_strerror(ret, errbuf, sizeof(errbuf));
							LOG_ERROR("av_frame_get_buffer FAILED [%d] (%s)!", ret, errbuf);
						}
						if(sws_scale(img_convert_ctx, (const uint8_t* const*)pFrame->data, pFrame->linesize, 0, pFrame->height, that->input_framequeue[that->queue_write_index].frame->data, that->input_framequeue[that->queue_write_index].frame->linesize) < 0){
							LOG_ERROR("sws_scale failed" );
						}
						that->input_framequeue[that->queue_write_index].frame->pts = pFrame->pts;
						GetSystemTime(&T7);
					}
				}else{ //if(needSwsScale){
					GetSystemTime(&T6);
					// si copia l'immagine nella coda
					ret = AV_copy_frame(pFrame, that->input_framequeue[that->queue_write_index].frame);
					if (ret < 0){
#ifdef LOG_ALL
						LOG_ERROR("AV_copy_frame error : [index %d] %d ", that->queue_write_index, ret);
#endif
						goto continue_tour_decode;
					}
					GetSystemTime(&T7);
				}
			}

			that->input_framequeue[that->queue_write_index].pts = frame_pts;

			SDL_LockMutex(that->mutex);
			that->input_framequeue[that->queue_write_index].locked = false;

			old_pts = frame_pts;


			GetSystemTime(&T8);

#ifdef LOG_ALL
			LOG_PARANOIC("[player %d]Frame decoded [%d] [fps %f][frame_pts %f][decode %d ms][GPU copy %d ms][scale %d ms][rate_time %ld][key_frame %d]", that->id, that->queue_write_index, that->frame_rate, frame_pts, systime_diff(T2, T3), systime_diff(T4, T5), systime_diff(T6, T7), rate_time, pFrame->key_frame);
#endif

			num_frames++;
			that->put_count++;
			that->write_pts = frame_pts;
			g_timeDecodedLastFrame = time(NULL);
			that->SetStatus(FF_STATUS_ACTIVE);

			SDL_UnlockMutex(that->mutex);

		}//		while(1){ avcodec_receive_frame  loop

		

continue_tour_decode:		

		if(packet){
//			av_free_packet(packet);
			av_packet_unref(packet);
//			packet=NULL; //non si mette a NULL perche' punta a pkt1
		}

		if(pFrame){
//			av_frame_unref(pFrame);
			av_frame_free(&pFrame);
		}
		if(that->ThreadNeedStop(readThread) || bstop || that->m_bRestart)
			break;

	} // while(that->ThreadNeedStop(readThread) == false)    
	//fine del ciclo di decode


//	avcodec_close(that->m_pAVCodecCtx);
//	avcodec_free_context(&that->m_pAVCodecCtx);

//	avformat_close_input(&that->pAVFormatCtx);
	LOG_PARANOIC("[player %d] exit from loop", that->id);

//	AVVideoPlayer::AV_flush_decoder(that->m_pAVCodecCtx, &packet);


	if(packet){
		av_packet_unref(packet);
		packet=NULL;
	}

	if(pFrame){
		av_frame_free(&pFrame);
	}

	if(img_convert_ctx)
		sws_freeContext(img_convert_ctx);


//	that->SetStatus(FF_STATUS_IDLE);
	LOG_DEBUG("[player %d] exit from decode_thread [tot frames %d][I frames %d][P frames %d][B frames %d]", that->id,  num_frames, I_frames, P_frames, B_frames);
	return 0;
}




int AVVideoPlayer::read_thread(void *arg)
{
	SDL_threadID thisThread = SDL_GetThreadID(NULL);

	AVVideoPlayer* that = static_cast<AVVideoPlayer*>(arg);
	int ret=0;
	LOG_DEBUG("Player[%d] read_thread entry", that->id);

init_read_thread:

	LOG_INFO("Player[%d] opening input: %s", that->id, that->m_url.c_str());
	that->SetStatus(FF_STATUS_ACTIVE);
	that->put_count=0;
	that->get_count=-(VIDEO_PICTURE_QUEUE_SIZE/2);
	that->read_pts=0;
	that->write_pts=0;
	that->queue_read_index=-1;
	that->queue_write_index=-1;
	that->m_bRestart=false;

	if((ret = that->AV_setup(thisThread)) < 0){
		LOG_INFO("Unable to setup stream [%s]: quit the thread", that->m_url.c_str());
//		that->SetStatus(FF_STATUS_MALFUNCTION);
//		that->SetStatus(FF_STATUS_IDLE);
//		that->bIsStarted=false;
		return -1;
	}
	
	AVVideoPlayer::InitPacketqueue(&that->input_packetqueue);
	SDL_Thread *my_decode_thread = SDL_CreateThread(decode_thread, NULL, that);

	if(my_decode_thread == NULL){
		LOG_ERROR("[player %d] Unable to create a decode thread: this error need exit", that->id);
		g_bExit=true;
		return -1;
	}

	bool bstop = false;


//---------------
	int got_picture;

	Uint32 rate_time = 40; //40 ms. assuming 25 fps
	if(that->frame_rate>0)
		rate_time = (1000.0/that->frame_rate);
	LOG_DEBUG("current [framerate %.3f fps] [delay %d ms]", that->frame_rate, rate_time );

	SYSTEMTIME T0, T1, T2, T3, T4, T5, T6, T7, T8;
	GetSystemTime(&T4);
	GetSystemTime(&T5);
	GetSystemTime(&T6);
	GetSystemTime(&T7);
	GetSystemTime(&T8);


//	AVPacket *packet = NULL;
	AVPacket pkt1, *packet = &pkt1;
//	packet.data = NULL;
//	packet.size = 0;

	double packet_pts=0, old_pts=0;
	that->average_bitrate = 0;
	int average_size = 0;
	char errbuf[512];
	int k=0;
	char frame_type;
	while(that->ThreadNeedStop(thisThread) == false)
	{
		if(!that->m_pAVFormatCtx){
			LOG_WARNING("[player %d] read_thread need to stop: AVFormatCtx is NULL", that->id );
			break;
		}

		//per non farlo salire troppo di memoria
		if(that->input_packetqueue.nb_packets > VIDEO_PICTURE_QUEUE_SIZE) {
			SDL_Delay(10);
			continue;
		}
		GetSystemTime(&T0);
		ret = av_read_frame(that->m_pAVFormatCtx, packet);
		GetSystemTime(&T1);

		if((!that->m_pAVFormatCtx)||(!that->m_pAVFormatCtx->streams[that->videoindex])){
			LOG_WARNING("[player %d] Context is down: need to exit", that->id );
			break;
		}
		if(!packet){
			LOG_ERROR("[player %d]av_read_frame return NULL packet [ret=%d]: try to continue", that->id, ret );
			that->SetStatus(FF_STATUS_MALFUNCTION);
			goto continue_tour_read;
		}
		packet_pts = packet->pts * av_q2d(that->m_pAVFormatCtx->streams[that->videoindex]->time_base);
#ifdef LOG_ALL
		LOG_PARANOIC("[player %d] av_read_frame in %d millis [ret %d][pts %f][size %d bytes][average %d Kb/s]", that->id, systime_diff(T0, T1), ret, packet_pts, packet->size, that->average_bitrate );
#endif
		switch(ret)
		{
			case 0:
				//ok continue
				break;
			case AVERROR(EPIPE):
			case AVERROR_EOF:
			case AVERROR_BSF_NOT_FOUND:
			case AVERROR_BUG:
			case AVERROR_BUFFER_TOO_SMALL:
			case AVERROR_DECODER_NOT_FOUND:
			case AVERROR_DEMUXER_NOT_FOUND:
			case AVERROR_ENCODER_NOT_FOUND:
			case AVERROR_EXTERNAL:
			case AVERROR_FILTER_NOT_FOUND:
			case AVERROR_INVALIDDATA:
			case AVERROR_MUXER_NOT_FOUND:
			case AVERROR_STREAM_NOT_FOUND:
			case AVERROR_BUG2:
			case AVERROR_UNKNOWN:
			case AVERROR_INPUT_CHANGED:
			case AVERROR_OUTPUT_CHANGED:
			case AVERROR(EACCES):
			case AVERROR(EINTR):
			case AVERROR(EIO):
			case AVERROR(ENODEV):
			case AVERROR(ENOEXEC):
				av_strerror(ret, errbuf, sizeof(errbuf));
				LOG_ERROR("[player %d]av_read_frame [%s][%s] [%d] [%s] error need stop this thread and restart", that->id, that->m_label.c_str(), that->m_url.c_str(), ret, errbuf );
				bstop=true;
				that->m_bRestart=true;
				goto continue_tour_read;
			case AVERROR_EXIT:
			case AVERROR(EBADF):
			case AVERROR(ENOMEM):
				av_strerror(ret, errbuf, sizeof(errbuf));
				LOG_ERROR("[player %d]av_read_frame [%s][%s] [%d] [%s] this error need exit", that->id, that->m_label.c_str(), that->m_url.c_str(), ret, errbuf );
				g_bExit=true;
				bstop=true;
				goto continue_tour_read;
			case AVERROR(SO_RCVTIMEO):
				LOG_ERROR("[player %d]av_read_frame [%s][%s] SO_RCVTIMEO [%d] try to continue", that->id, that->m_label.c_str(), that->m_url.c_str(), ret );
				that->SetStatus(FF_STATUS_MALFUNCTION);
				goto continue_tour_read;
			case AVERROR(ETIMEDOUT):
				LOG_ERROR("[player %d]av_read_frame [%s][%s] ETIMEDOUT [%d] try to continue", that->id, that->m_label.c_str(), that->m_url.c_str(), ret );
				that->SetStatus(FF_STATUS_MALFUNCTION);
				goto continue_tour_read;
			case AVERROR(EAGAIN):
				LOG_ERROR("[player %d]av_read_frame [%s][%s] EAGAIN [%d] continuing anyway..", that->id, that->m_label.c_str(), that->m_url.c_str(), ret );
				goto continue_tour_read;
			default:
				av_strerror(ret, errbuf, sizeof(errbuf));
				LOG_ERROR("[player %d]av_read_frame [%s][%s] error ???????? [%d] [%s] try to continue", that->id, that->m_label.c_str(), that->m_url.c_str(), ret, errbuf );
				that->SetStatus(FF_STATUS_MALFUNCTION);
				goto continue_tour_read;
		}

		if(that->ThreadNeedStop(thisThread) || bstop)
			goto continue_tour_read;
//goto continue_tour_read;


		average_size += packet->size;
		if(systime_diff(T6, T1) >= 1000){//ogni secondo si aggiorna la statistica
			that->average_bitrate = (average_size * 8) / 1000; // in Kb/s
			T6 = T1;
			average_size = 0;
		}

		packet->dts = packet->pts;

		if(packet->stream_index != that->videoindex){
#ifdef LOG_ALL
			LOG_PARANOIC("[player %d] packet->stream_index [%d] not videoindex [%d]", packet->stream_index, that->videoindex);
#endif
			goto continue_tour_read;
		}

		GetSystemTime(&T2);

		if(AVVideoPlayer::PutPacketIntoQueue(&that->input_packetqueue, packet) < 0){
			LOG_ERROR("[player %d] PutPacketIntoQueue failed: need to exit", that->id );
			break;
		}

		old_pts = packet_pts;


continue_tour_read:		

		if(that->ThreadNeedStop(thisThread) || bstop || that->m_bRestart)
			break;

	}    
	//fine del ciclo di read 


//	avcodec_close(that->m_pAVCodecCtx);
//	avcodec_free_context(&that->m_pAVCodecCtx);

//	avformat_close_input(&that->pAVFormatCtx);


//	that->AV_clean();


	if((that->ThreadNeedStop(thisThread) == false)||(that->m_bRestart)){
		LOG_WARNING( "[player %d] stopped: try to restart..", that->id);
		goto init_read_thread;
	}

	if(my_decode_thread != NULL){
		SDL_DetachThread(my_decode_thread);
	}


	LOG_DEBUG("[player %d] exit from read_thread", that->id);
//Sleep(200);
	return 0;
}

void AVVideoPlayer::InitPacketqueue(PacketQueue *q) {
  memset(q, 0, sizeof(PacketQueue));
  q->mutex = SDL_CreateMutex();
  q->cond = SDL_CreateCond();
}

int AVVideoPlayer::GetPacketFromQueue(PacketQueue *q, AVPacket *packet, int block, SDL_threadID threadID, Uint32 timeout)
{
	AVPacketList *pktlist;
	int ret;

	SDL_LockMutex(q->mutex);

	for(;;) {
		if(ThreadNeedStop(threadID)) {
			ret = -1;
			break;
		}

		pktlist = q->first_pkt;
		if (pktlist) {
			q->first_pkt = pktlist->next;
			if (!q->first_pkt)
				q->last_pkt = NULL;
			q->nb_packets--;
			q->size -= pktlist->pkt.size;
			*packet = pktlist->pkt;
//			LOG_PARANOIC("GetPacketFromQueue [queue lenght %d]", q->nb_packets);
			av_free(pktlist);
			ret = 1;
			break;
		} else if (!block) {
			ret = 0;
			break;
		} else {
//			SDL_CondWait(q->cond, q->mutex);
			ret = SDL_CondWaitTimeout(q->cond, q->mutex, timeout);
			if(ret == SDL_MUTEX_TIMEDOUT){ //timeout occurred
				continue;
			}else if(ret < 0){ // ERROR
				LOG_PARANOIC("SDL_CondWaitTimeout --> ERROR %s", SDL_GetError());
				continue;
			}// else --> condition signaled
		}
	}
	SDL_UnlockMutex(q->mutex);
	return ret;
}


int AVVideoPlayer::PutPacketIntoQueue(PacketQueue *q, AVPacket *packet) {

	AVPacketList *pktlist;
	if(av_dup_packet(packet) < 0) {
		return -1;
	}
	pktlist = (AVPacketList *)av_malloc(sizeof(AVPacketList));
	if (!pktlist)
		return -1;
	pktlist->pkt = *packet;
	pktlist->next = NULL;

	SDL_LockMutex(q->mutex);

	if (!q->last_pkt)
		q->first_pkt = pktlist;
	else
		q->last_pkt->next = pktlist;
	q->last_pkt = pktlist;
	q->nb_packets++;
	q->size += pktlist->pkt.size;
	SDL_CondSignal(q->cond);
//	LOG_PARANOIC("PutPacketIntoQueue [queue lenght %d][pts %f][%d bytes]", q->nb_packets, pktlist->pkt.pts, pktlist->pkt.size);

	SDL_UnlockMutex(q->mutex);
	return 0;
}

bool AVVideoPlayer::playMedia(std::string url, bool useTcp, std::string hwaccel, bool isRolling)
{
	LOG_DEBUG( "[AVVideoPlayer %x] playMedia.. [%s]", this, url.c_str());
	if(url.empty())
		return false;
	this->m_url = url;
	this->useTcp = useTcp;
	this->sHWaccel = hwaccel;
	SDL_Thread *thread = SDL_CreateThread(read_thread, NULL, this);
	if (thread == NULL) {
		LOG_ERROR( "SDL_CreateThread of read_thread failed: %s", SDL_GetError());
		return false;
	}
	this->m_currentThread = SDL_GetThreadID(thread);
	this->bIsStarted = true;

    return true;
}

int AVVideoPlayer::AV_interrupt_cb(void *av_obj)
{
	if(!av_obj)
		return -1;
	AVVideoPlayer* that = static_cast<AVVideoPlayer*>(av_obj);

	if(that->m_currentThread == 0){
		if(that->m_bIsRolling){
			LOG_DEBUG("Player[%d] AV_interrupt_cb: stop stream", that->id);
		}else{
			LOG_WARNING("Player[%d] AV_interrupt_cb must exit", that->id);
		}
		if(that->input_packetqueue.cond)
			SDL_CondSignal(that->input_packetqueue.cond);
		return -1;
	}

	// do something
	return 0;
}
bool AVVideoPlayer::ARB_createShader()
{
	LOG_DEBUG( "ARB_createShader[%d].. ", m_ShaderFormat);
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
	if (m_ShaderFormat == SHADERFORMAT_NONE)
	{
		LOG_WARNING( "ARB_createShader skipped");
	   return false;
	}

	char *s;
	char *val;
	int i;
	// Set up program objects. 
	LOG_DEBUG( "creating shader..");
	g_ctx.glsl_PHandle = glCreateProgramObjectARB();
	GLhandleARB glsl_FSHandle=glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);

	// Compile the shader. 

	switch(m_ShaderFormat){
		case NV12_SHADERFORMAT:
			{
				LOG_DEBUG( "compiling [%s] shader ..", "g_ARB_NV12_fragment_source" );
				glShaderSourceARB(glsl_FSHandle , 1, &g_ARB_NV12_fragment_source, NULL);
				break;
			}
		case I420_SHADERFORMAT:
		default:
			{
				LOG_DEBUG( "compiling [%s] shader ..", "g_ARB_I420_fragment_source" );
				glShaderSourceARB(glsl_FSHandle , 1, &g_ARB_I420_fragment_source, NULL);
				break;
			}
	}
	glCompileShaderARB(glsl_FSHandle);


	// Print the compilation log. 
	glGetObjectParameterivARB(glsl_FSHandle,GL_OBJECT_COMPILE_STATUS_ARB,&i);
	s=(char*)malloc(32768);
	glGetInfoLogARB(glsl_FSHandle,32768,NULL,s);
	//substitute CR -> SPACE
	while((val=strchr(s,'\n')) != NULL) {
		*val=' ';
	}
	LOG_DEBUG("Compile shader Log: %s", s);
	free(s);


	// Create a complete program object. 
	LOG_DEBUG( "linking shader..");
	glAttachObjectARB(g_ctx.glsl_PHandle, glsl_FSHandle);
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

	glUseProgramObjectARB(0);

	return true;
}


enum AVPixelFormat AVVideoPlayer::AV_get_hw_format(AVCodecContext *ctx, const enum AVPixelFormat *pix_fmts)
{
	const enum AVPixelFormat *p;

	if(!ctx)
		return AV_PIX_FMT_NONE;
	AVVideoPlayer* that = static_cast<AVVideoPlayer*>(ctx->opaque);
	LOG_TRACE("AV_get_hw_format: [searching format %s (%d)]", av_get_pix_fmt_name(that->AVHw_pix_fmt), that->AVHw_pix_fmt );

	for (p = pix_fmts; *p != -1; p++) {
		LOG_TRACE("AV_get_hw_format: [try format %s (%d)]", av_get_pix_fmt_name(*p), *p );
		if (*p == that->AVHw_pix_fmt){
			LOG_DEBUG("AV_get_hw_format: trovato! [found format %s (%d)]", av_get_pix_fmt_name(*p), *p );


			if (*p == AV_PIX_FMT_QSV) {
	            AVHWFramesContext  *frames_ctx;
//	            AVQSVFramesContext *frames_hwctx;
	            int ret;
	 
	            // create a pool of surfaces to be used by the decoder 
	            ctx->hw_frames_ctx = av_hwframe_ctx_alloc(that->m_pAVHw_device_ctx);
	            if (!ctx->hw_frames_ctx)
	                return AV_PIX_FMT_NONE;
	            frames_ctx   = (AVHWFramesContext*)ctx->hw_frames_ctx->data;
//	            frames_hwctx = frames_ctx->hwctx;
	 
	            frames_ctx->format            = AV_PIX_FMT_QSV;
	            frames_ctx->sw_format         = ctx->sw_pix_fmt;
	            frames_ctx->width             = FFALIGN(ctx->coded_width,  32);
	            frames_ctx->height            = FFALIGN(ctx->coded_height, 32);
	            frames_ctx->initial_pool_size = 32;
//	            frames_hwctx->frame_type = MFX_MEMTYPE_VIDEO_MEMORY_DECODER_TARGET;
//	            frames_ctx->hwctx->frame_type = MFX_MEMTYPE_VIDEO_MEMORY_DECODER_TARGET;
	 
	            ret = av_hwframe_ctx_init(ctx->hw_frames_ctx);
	            if (ret < 0)
	                return AV_PIX_FMT_NONE;
	 
	            return AV_PIX_FMT_QSV;
	        }

			return *p;
		}
	}

	LOG_ERROR("Failed to get HW surface format. Try to get software decoder");
	that->AVHw_pix_fmt = AV_PIX_FMT_NONE;
/*
	ctx->get_format  = NULL;
	av_buffer_unref(&ctx->hw_device_ctx);
	ctx->hw_device_ctx = NULL;
	av_buffer_unref(&that->m_pAVHw_device_ctx);
	that->m_pAVHw_device_ctx = NULL;
	if(that->init_decoder(that->m_pAVFormatCtx->streams[that->videoindex]->codecpar->codec_id, false) == false)
	{
		LOG_ERROR("Impossible to init software decoder for [%d] not found.", that->m_pAVFormatCtx->streams[that->videoindex]->codecpar->codec_id );
		that->SetStatus(FF_STATUS_MALFUNCTION);
	}
*/
	return AV_PIX_FMT_NONE;
}

int AVVideoPlayer::AV_hw_decoder_init(AVCodecContext *ctx, AVCodec *cdc, const enum AVHWDeviceType type)
{
	if(!ctx)
		return 0;
	AVVideoPlayer* that = static_cast<AVVideoPlayer*>(ctx->opaque);
	int err = 0;
	LOG_DEBUG("Trying to create %s (%d) device.", av_hwdevice_get_type_name(type), type);
	switch(type){
		case AV_HWDEVICE_TYPE_DXVA2:
			{
				if ((err = av_hwdevice_ctx_create(&that->m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_DXVA2, "auto", NULL, 0)) < 0) {
					char errbuf[256];
					av_strerror(err, errbuf, sizeof(errbuf));
					LOG_ERROR("Failed to create [%s] HW device. (ret: %d) (%s)", av_hwdevice_get_type_name(type), err, errbuf);
					return err;
				}
				break;
			}
		case AV_HWDEVICE_TYPE_CUDA:
			{
				if ((err = av_hwdevice_ctx_create(&that->m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_CUDA, "auto", NULL, 0)) < 0) {
					char errbuf[256];
					av_strerror(err, errbuf, sizeof(errbuf));
					LOG_ERROR("Failed to create [%s] HW device. (ret: %d) (%s)", av_hwdevice_get_type_name(type), err, errbuf);
					return err;
				}
				break;
			}
		case AV_HWDEVICE_TYPE_QSV:
			{

//				if ((err = av_hwdevice_ctx_create(&that->m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_QSV, NULL, NULL, 0)) < 0) {
//				if ((err = av_hwdevice_ctx_create(&that->m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_QSV, "auto", NULL, 0)) < 0) {
//				if ((err = av_hwdevice_ctx_create(&that->m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_QSV, "auto_any", NULL, 0)) < 0) {
				if ((err = av_hwdevice_ctx_create(&that->m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_QSV, "qsv=qsv:MFX_IMPL_hw_any", NULL, 0)) < 0) {
//				if ((err = av_hwdevice_ctx_create(&that->m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_QSV, "hw_any", NULL, 0)) < 0) {
					char errbuf[256];
					av_strerror(err, errbuf, sizeof(errbuf));
					LOG_ERROR("Failed to create [%s] HW device. (ret: %d) (%s)", av_hwdevice_get_type_name(type), err, errbuf);
					return err;
				}else{
					char errbuf[256];
					av_strerror(err, errbuf, sizeof(errbuf));
					LOG_DEBUG("av_hwdevice_ctx_create [%s](%d) ok (%s).", av_hwdevice_get_type_name(type), type, errbuf);
					ctx->hw_device_ctx = av_buffer_ref(that->m_pAVHw_device_ctx);
					that->AVHw_pix_fmt = AV_PIX_FMT_QSV;
					ctx->get_format  = AV_get_hw_format;
					LOG_DEBUG("Created [%s] hardware device: [pixel format: %s (%d)] .", av_hwdevice_get_type_name(type), av_get_pix_fmt_name(that->AVHw_pix_fmt), that->AVHw_pix_fmt);
					return err;
				}
				break;
			}
		default:
			{
				if ((err = av_hwdevice_ctx_create(&that->m_pAVHw_device_ctx, type, NULL, NULL, 0)) < 0) {
					char errbuf[256];
					av_strerror(err, errbuf, sizeof(errbuf));
					LOG_ERROR("Failed to create [%s] HW device. (ret: %d) (%s)", av_hwdevice_get_type_name(type), err, errbuf);
					return err;
				}
				break;
			}
	} 

	for (int i = 0;; i++) {
		const AVCodecHWConfig *config = avcodec_get_hw_config(cdc, i);
		if (!config) {
			LOG_ERROR("Decoder %s does not support device type %s (%d).", cdc->name, av_hwdevice_get_type_name(type), type);
			return -1;
		}
		if (config->methods & AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX &&
			config->device_type == type) {
			that->AVHw_pix_fmt = config->pix_fmt;
			break;
		}
	}
	ctx->hw_device_ctx = av_buffer_ref(that->m_pAVHw_device_ctx);
	ctx->get_format  = AV_get_hw_format;
	LOG_DEBUG("Created [%s] hardware device: [pixel format: %s (%d)] .", av_hwdevice_get_type_name(type), av_get_pix_fmt_name(that->AVHw_pix_fmt), that->AVHw_pix_fmt);

	return err;
}

bool AVVideoPlayer::init_decoder(AVCodecID codecID, bool use_hw_accel)
{
	LOG_TRACE("Player[%d] init_decoder", this->id );

//	if(!m_bIsRolling){
		if(m_pAVCodecCtx){
			LOG_TRACE("Player[%d] try to free CodecContext", this->id );
//			avcodec_close(m_pAVCodecCtx);
			avcodec_free_context(&m_pAVCodecCtx);
			m_pAVCodec = NULL;
		}
		if(m_pAVHw_device_ctx){
			LOG_TRACE("Player[%d] try to free HwDeviceContext", this->id );
			av_buffer_unref(&m_pAVHw_device_ctx);
			m_pAVHw_device_ctx = NULL;
		}
//	}

	if(use_hw_accel){
		if(init_hardware_decoder()){
			if(AVHw_pix_fmt == AV_PIX_FMT_CUDA){
				if(codecID == AV_CODEC_ID_MJPEG){
					LOG_DEBUG("Found MJPEG: try to get <mjpeg_cuvid> decoder" );
					m_pAVCodec = avcodec_find_decoder_by_name("mjpeg_cuvid");
				}else if(codecID == AV_CODEC_ID_MPEG1VIDEO){
					LOG_DEBUG("Found MPEG1: try to get <mpeg1_cuvid> decoder" );
					m_pAVCodec = avcodec_find_decoder_by_name("mpeg1_cuvid");
				}else if(codecID == AV_CODEC_ID_MPEG2VIDEO){
					LOG_DEBUG("Found MPEG2: try to get <mpeg2_cuvid> decoder" );
					m_pAVCodec = avcodec_find_decoder_by_name("mpeg2_cuvid");
				}else if(codecID == AV_CODEC_ID_MPEG4){
					LOG_DEBUG("Found MPEG4: try to get <mpeg4_cuvid> decoder" );
					m_pAVCodec = avcodec_find_decoder_by_name("mpeg4_cuvid");
				}else if(codecID == AV_CODEC_ID_H264){
					LOG_DEBUG("Found H264: try to get <h264_cuvid> decoder" );
					m_pAVCodec = avcodec_find_decoder_by_name("h264_cuvid");
				}else if(codecID == AV_CODEC_ID_H265){
					LOG_DEBUG("Found H265: try to get <hevc_cuvid> decoder" );
					m_pAVCodec = avcodec_find_decoder_by_name("hevc_cuvid");
				}else
					m_pAVCodec = avcodec_find_decoder(codecID);
			}else if(AVHw_pix_fmt == AV_PIX_FMT_QSV){
				if(codecID == AV_CODEC_ID_MPEG2VIDEO){
					LOG_DEBUG("Found MPEG2: try to get <mpeg2_qsv> decoder" );
					m_pAVCodec = avcodec_find_decoder_by_name("mpeg2_qsv");
				}else if(codecID == AV_CODEC_ID_H264){
					LOG_DEBUG("Found H264: try to get <h264_qsv> decoder" );
					m_pAVCodec = avcodec_find_decoder_by_name("h264_qsv");
				}else if(codecID == AV_CODEC_ID_H265){
					LOG_DEBUG("Found H265: try to get <hevc_qsv> decoder" );
					m_pAVCodec = avcodec_find_decoder_by_name("hevc_qsv");
				}else
					m_pAVCodec = avcodec_find_decoder(codecID);
			}
			LOG_DEBUG("Starting with decoding hardware accelerated");
		}else{
			LOG_DEBUG("Starting without decoding hardware accelerated");
		}

	}else{
		LOG_DEBUG("Starting without decoding hardware accelerated");
	}

	if(m_pAVCodec == NULL){
		LOG_TRACE("Player[%d] try to find decoder %d", this->id, codecID );
		m_pAVCodec = avcodec_find_decoder(codecID);
	}
	if(m_pAVCodec==NULL)
	{
		LOG_ERROR("Codec [%d] not found.", codecID );
		return false;
	}
	m_pAVCodecCtx = avcodec_alloc_context3(m_pAVCodec);
//	avcodec_copy_context(m_pAVCodecCtx, m_pAVFormatCtx->streams[videoindex]->codec);

	avcodec_parameters_to_context(m_pAVCodecCtx, m_pAVFormatCtx->streams[videoindex]->codecpar);


	LOG_DEBUG("Codec [id %d][%s][%s]", m_pAVCodecCtx->codec_id, m_pAVCodec->name, m_pAVCodec->long_name );
	LOG_DEBUG("Pixel format [id %d][%s]", m_pAVCodecCtx->pix_fmt, av_get_pix_fmt_name (m_pAVCodecCtx->pix_fmt) );
	LOG_DEBUG("[gop %d]", m_pAVCodecCtx->gop_size);

	m_pAVCodecCtx->opaque = (void*)this;
	if(m_pAVHw_device_ctx){
		m_pAVCodecCtx->hw_device_ctx = av_buffer_ref(m_pAVHw_device_ctx);
		m_pAVCodecCtx->get_format  = AV_get_hw_format;
	}
	LOG_TRACE("Player[%d] init_decoder exit", this->id );
	return true;
}
bool AVVideoPlayer::init_hardware_decoder()
{
	int err = 0;
	enum AVHWDeviceType type = AV_HWDEVICE_TYPE_NONE;
	enum AVHWDeviceType type_order_list[4] = {AV_HWDEVICE_TYPE_CUDA, AV_HWDEVICE_TYPE_DXVA2, AV_HWDEVICE_TYPE_D3D11VA, AV_HWDEVICE_TYPE_QSV};

	if((sHWaccel.empty())||(sHWaccel == std::string("none"))){
		LOG_INFO("init_hardware_decoder skipped: none method suggested");
		return false;
	}else if(sHWaccel == std::string("cuda")){
		type_order_list[0] = AV_HWDEVICE_TYPE_CUDA;
		type_order_list[1] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[2] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[3] = AV_HWDEVICE_TYPE_NONE;
	}else if(sHWaccel == "qsv"){
		type_order_list[0] = AV_HWDEVICE_TYPE_QSV;
		type_order_list[1] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[2] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[3] = AV_HWDEVICE_TYPE_NONE;
	}else if(sHWaccel == "d3d11va"){
		type_order_list[0] = AV_HWDEVICE_TYPE_D3D11VA;
		type_order_list[1] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[2] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[3] = AV_HWDEVICE_TYPE_NONE;
	}else if(sHWaccel == "dxva2"){
		type_order_list[0] = AV_HWDEVICE_TYPE_DXVA2;
		type_order_list[1] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[2] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[3] = AV_HWDEVICE_TYPE_NONE;
	}else if(sHWaccel == "pref_d3d11va"){
		type_order_list[0] = AV_HWDEVICE_TYPE_D3D11VA;
		type_order_list[1] = AV_HWDEVICE_TYPE_DXVA2;
		type_order_list[2] = AV_HWDEVICE_TYPE_CUDA;
		type_order_list[3] = AV_HWDEVICE_TYPE_QSV;
	}else if(sHWaccel == "pref_dxva2"){
		type_order_list[0] = AV_HWDEVICE_TYPE_DXVA2;
		type_order_list[1] = AV_HWDEVICE_TYPE_D3D11VA;
		type_order_list[2] = AV_HWDEVICE_TYPE_CUDA;
		type_order_list[3] = AV_HWDEVICE_TYPE_QSV;
	}else if(sHWaccel == "pref_qsv"){
		type_order_list[0] = AV_HWDEVICE_TYPE_QSV;
		type_order_list[1] = AV_HWDEVICE_TYPE_DXVA2;
		type_order_list[2] = AV_HWDEVICE_TYPE_D3D11VA;
		type_order_list[3] = AV_HWDEVICE_TYPE_CUDA;
	}


	for(int i=0;i<4;i++){
		if(type_order_list[i] == AV_HWDEVICE_TYPE_NONE)
			continue;
		err = hw_decoder_init(type_order_list[i]);
		if(err >= 0)
			return true;
	}
	return false;
}


int AVVideoPlayer::hw_decoder_init(const enum AVHWDeviceType type)
{
	int err = 0;
	LOG_DEBUG("Trying to create %s (%d) device.", av_hwdevice_get_type_name(type), type);
	switch(type){
		case AV_HWDEVICE_TYPE_DXVA2:
			{
				if ((err = av_hwdevice_ctx_create(&m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_DXVA2, "auto", NULL, 0)) < 0) {
					char errbuf[256];
					av_strerror(err, errbuf, sizeof(errbuf));
					LOG_ERROR("Failed to create [%s] HW device. (ret: %d) (%s)", av_hwdevice_get_type_name(type), err, errbuf);
					return err;
				}
				AVHw_pix_fmt = AV_PIX_FMT_DXVA2_VLD;
				break;
			}
		case AV_HWDEVICE_TYPE_CUDA:
			{
				if ((err = av_hwdevice_ctx_create(&m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_CUDA, "auto", NULL, 0)) < 0) {
					char errbuf[256];
					av_strerror(err, errbuf, sizeof(errbuf));
					LOG_ERROR("Failed to create [%s] HW device. (ret: %d) (%s)", av_hwdevice_get_type_name(type), err, errbuf);
					return err;
				}
				AVHw_pix_fmt = AV_PIX_FMT_CUDA;
				break;
			}
		case AV_HWDEVICE_TYPE_QSV: 
			{//per compilare con Quick Sync e' necessario installare Intel Media SDK

//				if ((err = av_hwdevice_ctx_create(&that->m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_QSV, NULL, NULL, 0)) < 0) {
				if ((err = av_hwdevice_ctx_create(&m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_QSV, "auto", NULL, 0)) < 0) {
//				if ((err = av_hwdevice_ctx_create(&that->m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_QSV, "auto_any", NULL, 0)) < 0) {
//				if ((err = av_hwdevice_ctx_create(&m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_QSV, "qsv=qsv:MFX_IMPL_hw_any", NULL, 0)) < 0) {
//				if ((err = av_hwdevice_ctx_create(&that->m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_QSV, "hw_any", NULL, 0)) < 0) {
					char errbuf[256];
					av_strerror(err, errbuf, sizeof(errbuf));
					LOG_ERROR("Failed to create [%s] HW device. (ret: %d) (%s)", av_hwdevice_get_type_name(type), err, errbuf);
					return err;
				}
				AVHw_pix_fmt = AV_PIX_FMT_QSV;
				break;
			}
		case AV_HWDEVICE_TYPE_D3D11VA:
			{
				if ((err = av_hwdevice_ctx_create(&m_pAVHw_device_ctx, AV_HWDEVICE_TYPE_D3D11VA, "auto", NULL, 0)) < 0) {
					char errbuf[256];
					av_strerror(err, errbuf, sizeof(errbuf));
					LOG_ERROR("Failed to create [%s] HW device. (ret: %d) (%s)", av_hwdevice_get_type_name(type), err, errbuf);
					return err;
				}
				AVHw_pix_fmt = AV_PIX_FMT_D3D11;
				break;
			}
		default:
			{
				LOG_ERROR("%d [%s] HW device NOT found.", type, av_hwdevice_get_type_name(type));
				return -1;
			}
	} 
	LOG_DEBUG("Created [%s] hardware device: [hardware pixel format: %s (%d)] .", av_hwdevice_get_type_name(type), av_get_pix_fmt_name(AVHw_pix_fmt), AVHw_pix_fmt);
	this->AVHW_device_type = type;

	return err;
}






void AVVideoPlayer::find_decoder(AVCodecID codecID)
{
	//se siamo in rolling non cerco decodificatore hardware 
	if(m_bIsRolling){
		m_pAVCodec = avcodec_find_decoder(codecID);
	}else if((sHWaccel.empty())||(sHWaccel == std::string("none"))){
		m_pAVCodec = avcodec_find_decoder(codecID);
	}else if(sHWaccel == std::string("cuda")){
		if(codecID == AV_CODEC_ID_MJPEG){
			LOG_DEBUG("Found MJPEG: try to get <mjpeg_cuvid> decoder" );
			m_pAVCodec = avcodec_find_decoder_by_name("mjpeg_cuvid");
		}else if(codecID == AV_CODEC_ID_MPEG1VIDEO){
			LOG_DEBUG("Found MPEG1: try to get <mpeg1_cuvid> decoder" );
			m_pAVCodec = avcodec_find_decoder_by_name("mpeg1_cuvid");
		}else if(codecID == AV_CODEC_ID_MPEG2VIDEO){
			LOG_DEBUG("Found MPEG2: try to get <mpeg2_cuvid> decoder" );
			m_pAVCodec = avcodec_find_decoder_by_name("mpeg2_cuvid");
		}else if(codecID == AV_CODEC_ID_MPEG4){
			LOG_DEBUG("Found MPEG4: try to get <mpeg4_cuvid> decoder" );
			m_pAVCodec = avcodec_find_decoder_by_name("mpeg4_cuvid");
		}else if(codecID == AV_CODEC_ID_H264){
			LOG_DEBUG("Found H264: try to get <h264_cuvid> decoder" );
			m_pAVCodec = avcodec_find_decoder_by_name("h264_cuvid");
		}else if(codecID == AV_CODEC_ID_H265){
			LOG_DEBUG("Found H265: try to get <hevc_cuvid> decoder" );
			m_pAVCodec = avcodec_find_decoder_by_name("hevc_cuvid");
		}else
			m_pAVCodec = avcodec_find_decoder(codecID);
	}else if(sHWaccel == "qsv"){
		if(codecID == AV_CODEC_ID_MPEG2VIDEO){
			LOG_DEBUG("Found MPEG2: try to get <mpeg2_qsv> decoder" );
			m_pAVCodec = avcodec_find_decoder_by_name("mpeg2_qsv");
		}else if(codecID == AV_CODEC_ID_H264){
			LOG_DEBUG("Found H264: try to get <h264_qsv> decoder" );
			m_pAVCodec = avcodec_find_decoder_by_name("h264_qsv");
		}else if(codecID == AV_CODEC_ID_H265){
			LOG_DEBUG("Found H265: try to get <hevc_qsv> decoder" );
			m_pAVCodec = avcodec_find_decoder_by_name("hevc_qsv");
		}else
			m_pAVCodec = avcodec_find_decoder(codecID);
	}else{
		m_pAVCodec = avcodec_find_decoder(codecID);
	}
	if(m_pAVCodec == NULL)
		m_pAVCodec = avcodec_find_decoder(codecID);
}

int AVVideoPlayer::AV_init_hardware_decoder(AVCodecContext *ctx, AVCodec *cdc)
{
	if(!ctx){
		LOG_ERROR("AV_init_hardware_decoder skipped: AVCodecContext is NULL");
		return -1;
	}
	if(!ctx->opaque){
		LOG_ERROR("AV_init_hardware_decoder skipped: AVCodecContext->opaque is NULL");
		return -1;
	}
	AVVideoPlayer* that = static_cast<AVVideoPlayer*>(ctx->opaque);
	int err = 0;
	enum AVHWDeviceType type = AV_HWDEVICE_TYPE_NONE;
	enum AVHWDeviceType type_order_list[4] = {AV_HWDEVICE_TYPE_CUDA, AV_HWDEVICE_TYPE_DXVA2, AV_HWDEVICE_TYPE_D3D11VA, AV_HWDEVICE_TYPE_QSV};

	if((that->sHWaccel.empty())||(that->sHWaccel == std::string("none"))){
		LOG_INFO("AV_init_hardware_decoder skipped: none method suggested");
		return -1;
	}else if(that->sHWaccel == std::string("cuda")){
		type_order_list[0] = AV_HWDEVICE_TYPE_CUDA;
		type_order_list[1] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[2] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[3] = AV_HWDEVICE_TYPE_NONE;
	}else if(that->sHWaccel == "qsv"){
		type_order_list[0] = AV_HWDEVICE_TYPE_QSV;
		type_order_list[1] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[2] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[3] = AV_HWDEVICE_TYPE_NONE;
	}else if(that->sHWaccel == "d3d11va"){
		type_order_list[0] = AV_HWDEVICE_TYPE_D3D11VA;
		type_order_list[1] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[2] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[3] = AV_HWDEVICE_TYPE_NONE;
	}else if(that->sHWaccel == "dxva2"){
		type_order_list[0] = AV_HWDEVICE_TYPE_DXVA2;
		type_order_list[1] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[2] = AV_HWDEVICE_TYPE_NONE;
		type_order_list[3] = AV_HWDEVICE_TYPE_NONE;
	}else if(that->sHWaccel == "pref_d3d11va"){
		type_order_list[0] = AV_HWDEVICE_TYPE_D3D11VA;
		type_order_list[1] = AV_HWDEVICE_TYPE_DXVA2;
		type_order_list[2] = AV_HWDEVICE_TYPE_CUDA;
		type_order_list[3] = AV_HWDEVICE_TYPE_QSV;
	}else if(that->sHWaccel == "pref_dxva2"){
		type_order_list[0] = AV_HWDEVICE_TYPE_DXVA2;
		type_order_list[1] = AV_HWDEVICE_TYPE_D3D11VA;
		type_order_list[2] = AV_HWDEVICE_TYPE_CUDA;
		type_order_list[3] = AV_HWDEVICE_TYPE_QSV;
	}


	for(int i=0;i<4;i++){
		if(type_order_list[i] == AV_HWDEVICE_TYPE_NONE)
			continue;
		err = AV_hw_decoder_init(ctx, cdc, type_order_list[i]);
		if(err >= 0)
			break;
	}
	return err;
}






void AVVideoPlayer::stopMedia()
{
	LOG_DEBUG( "[AVVideoPlayer %d] stopMedia..", this->id);
	bIsStarted = false;
	m_currentThread = 0;
}

int AVVideoPlayer::drawOnSDL()
{
	if(mutex)
		SDL_LockMutex(mutex);

	int next_read_index = queue_read_index + 1;
	if(next_read_index == VIDEO_PICTURE_QUEUE_SIZE) {
		next_read_index = 0;
	}

	if((put_count <= 0)||(queue_write_index < 0)){
#ifdef LOG_ALL
		LOG_PARANOIC(  "[player %d]drawOnSDL skip: decoder not started", this->id);
#endif
		if(mutex)
			SDL_UnlockMutex(mutex);
		return -1;
	}
	if(get_count < -1){
#ifdef LOG_ALL
		LOG_PARANOIC(  "[player %d]drawOnSDL skip: [read %ld][write %ld]", this->id, get_count, put_count);
#endif
		get_count++;
		if(mutex)
			SDL_UnlockMutex(mutex);
		return -1;
	}
	if(input_framequeue[next_read_index].locked){
#ifdef LOG_ALL
		LOG_PARANOIC(  "[player %d]drawOnSDL skip: [frame %d locked]", this->id, next_read_index);		
#endif
		if(mutex)
			SDL_UnlockMutex(mutex);
		return -1;
	}
	if(next_read_index == queue_write_index){
		LOG_DEBUG(  "[player %d]drawOnSDL skip: [frame %d on write] buffering..", this->id, next_read_index);		
		if(mutex)
			SDL_UnlockMutex(mutex);
		return BUFFER_MILLIS;
	}

	if((read_pts >= input_framequeue[next_read_index].pts)&&(input_framequeue[queue_write_index].pts >= input_framequeue[next_read_index].pts)){
		LOG_DEBUG(  "[player %d]drawOnSDL PTS reset, continuing anyway.. : [read index=%d  pts=%f][search index=%d  pts=%f][write index=%d  pts=%f]", this->id, queue_read_index, read_pts, next_read_index, input_framequeue[next_read_index].pts, queue_write_index, input_framequeue[queue_write_index].pts);		
	}
	else if((read_pts >= input_framequeue[next_read_index].pts)||(queue_read_index == queue_write_index)){
		next_read_index = queue_write_index-(VIDEO_PICTURE_QUEUE_SIZE/2);
		if(next_read_index < 0)
			next_read_index += VIDEO_PICTURE_QUEUE_SIZE;

		if(put_count >= VIDEO_PICTURE_QUEUE_SIZE){
			double search_pts = input_framequeue[queue_write_index].pts - (BUFFER_MILLIS / 1000.0);
			for(int i=1; i<VIDEO_PICTURE_QUEUE_SIZE; i++){
				int probe_index = queue_write_index - i;
				if(probe_index < 0)
					probe_index = VIDEO_PICTURE_QUEUE_SIZE - 1;
				if(input_framequeue[probe_index].pts <= search_pts){
					next_read_index = probe_index;
					break;
				}
			}
		}
		LOG_DEBUG(  "[player %d]drawOnSDL rewind: [read index=%d  pts=%f][search index=%d  pts=%f][write index=%d  pts=%f][throttle=%d]", this->id, queue_read_index, read_pts, next_read_index, input_framequeue[next_read_index].pts, queue_write_index, input_framequeue[queue_write_index].pts, throttle);		
	}

	int time_to_next = -1;

	
	if(!sdl_texture){
		if(!g_pRenderer){
			LOG_DEBUG( "SDL_CreateTexture of YUV texture [%d x %d] skipped: rendered NULL", frame_width, frame_height);
			if(mutex)
				SDL_UnlockMutex(mutex);
			return -1;
		}
		sdl_texture = SDL_CreateTexture(g_pRenderer, SDL_PIXELFORMAT_YV12, SDL_TEXTUREACCESS_STREAMING, frame_width, frame_height);
		if(!sdl_texture){
			LOG_ERROR( "SDL_CreateTexture of YUV texture [%d x %d] FAILED: %s", frame_width, frame_height, SDL_GetError());
			if(mutex)
				SDL_UnlockMutex(mutex);
			return -1;
		}
		LOG_DEBUG( "created YUV texture [%d x %d]", frame_width, frame_height);
	}


	queue_read_index = next_read_index;

	AdjustThrottle();

	get_count++;
	read_pts = input_framequeue[queue_read_index].pts;
	time_to_next = input_framequeue[queue_read_index].time_to_next;
//	time_to_next = input_framequeue[queue_read_index].guessed_time_to_next;
	if((input_framequeue[queue_read_index].frame)&&(input_framequeue[queue_read_index].frame->data[0])&&(sdl_texture)){
#ifdef LOG_ALL
		LOG_PARANOIC(  "[player %d]drawOnSDL: [read=%d  pts=%f][write=%d  pts=%f][throttle=%d]", this->id, queue_read_index, input_framequeue[queue_read_index].pts, queue_write_index, input_framequeue[queue_write_index].pts, throttle);		
#endif

		if(SDL_UpdateYUVTexture(
				sdl_texture,
				NULL,
				input_framequeue[queue_read_index].frame->data[0],
				input_framequeue[queue_read_index].frame->linesize[0],
				input_framequeue[queue_read_index].frame->data[1],
				input_framequeue[queue_read_index].frame->linesize[1],
				input_framequeue[queue_read_index].frame->data[2],
				input_framequeue[queue_read_index].frame->linesize[2]
			) < 0){
			LOG_ERROR( "SDL_UpdateYUVTexture FAILED: %s", SDL_GetError());
		}

	}
	if(mutex)
		SDL_UnlockMutex(mutex);

    SDL_RenderClear(g_pRenderer);
//	if(SDL_RenderCopy(g_pRenderer, sdl_texture, NULL, &g_ctx.displayRect) < 0){
	if(SDL_RenderCopy(g_pRenderer, sdl_texture, &this->frame_rect, &g_ctx.displayRect) < 0){
		LOG_ERROR( "SDL_RenderCopy of YUV texture FAILED: %s", SDL_GetError());
	}
//		SDL_RenderPresent(g_pRenderer);


	return (time_to_next + throttle);
}

void AVVideoPlayer::AdjustThrottle()
{
	if(((this->queue_read_index % (VIDEO_PICTURE_QUEUE_SIZE/2)) == 0)&&(this->input_framequeue[this->queue_read_index].fps > 0.0)){
		int actual_buffer_in_frames = this->queue_write_index - this->queue_read_index;
		if(actual_buffer_in_frames <= 0 )
			actual_buffer_in_frames += VIDEO_PICTURE_QUEUE_SIZE;
//		int buffer_in_frames = BUFFER_MILLIS / frame_rate;
		int system_buffer_in_frames = (BUFFER_MILLIS / 1000.0) * this->input_framequeue[this->queue_read_index].fps;
		this->throttle = system_buffer_in_frames - actual_buffer_in_frames;
/*
		if(actual_buffer_in_frames > system_buffer_in_frames){
			throttle--;
		}else if(actual_buffer_in_frames < system_buffer_in_frames){
			throttle++;
		}else
			throttle = 0;
*/
		if(this->throttle > MAX_THROTTLE)
			this->throttle = MAX_THROTTLE;
		else if(this->throttle < -MAX_THROTTLE)
			this->throttle = -MAX_THROTTLE;
		this->buffer_in_millis = (actual_buffer_in_frames * 1000.0) / this->input_framequeue[this->queue_read_index].fps;
		this->buffer_in_frames = actual_buffer_in_frames;
#ifdef LOG_ALL
		LOG_PARANOIC(  "[player %d]adjust throttle: [actual buffer=%d frames, %d ms][system buffer=%d frames, %d ms][throttle=%d]", this->id, this->buffer_in_frames, this->buffer_in_millis, system_buffer_in_frames, BUFFER_MILLIS, this->throttle);		
#endif
		LOG_DEBUG(  "[player %d]: [bitrate %d Kb/s][%f fps][throttle %d]", this->id, this->average_bitrate, this->input_framequeue[this->queue_read_index].fps, this->throttle);	

	}
}

int AVVideoPlayer::drawOnSDLTexture()
{
	if(mutex)
		SDL_LockMutex(mutex);

	int i = queue_read_index + 1;
	if(i == VIDEO_PICTURE_QUEUE_SIZE) {
		i = 0;
	}

	if(get_count < -1){
#ifdef LOG_ALL
		LOG_PARANOIC(  "drawOnSDLTexture skip: [read %ld][write %ld]", get_count, put_count);
#endif
		get_count++;
		if(mutex)
			SDL_UnlockMutex(mutex);
		return -1;
	}
	if(input_framequeue[i].locked){
#ifdef LOG_ALL
		LOG_PARANOIC(  "[player %x]drawOnSDLTexture skip: [frame %d locked]", this, i);		
#endif
		if(mutex)
			SDL_UnlockMutex(mutex);
		return -1;
	}
	if((input_framequeue[i].pts==0.0)&&(read_pts >= input_framequeue[i].pts)&&(put_count > 0)){
#ifdef LOG_ALL
		LOG_PARANOIC(  "drawOnSDLTexture PTS reset, continuing anyway.. : [read index=%d  pts=%f][search index=%d  pts=%f][write index=%d  pts=%f]", queue_read_index, read_pts, i, input_framequeue[i].pts, queue_write_index, input_framequeue[queue_write_index].pts);		
#endif
	}
	else if((read_pts >= input_framequeue[i].pts)||(queue_read_index == queue_write_index)){
#ifdef LOG_ALL
		LOG_PARANOIC(  "drawOnSDLTexture skip: [read index=%d  pts=%f][search index=%d  pts=%f][write index=%d  pts=%f]", queue_read_index, read_pts, i, input_framequeue[i].pts, queue_write_index, input_framequeue[queue_write_index].pts);		
#endif
		get_count = -(VIDEO_PICTURE_QUEUE_SIZE/2);
		read_pts = input_framequeue[i].pts;

		if(mutex)
			SDL_UnlockMutex(mutex);
		return -1;
	}
/*
	if(g_ctx.get_count >= g_ctx.put_count){
#ifdef LOG_ALL
		LOG_PARANOIC(  "drawOnSDLTexture skip: [loop %ld][read %ld][write %ld]", mainIndex, g_ctx.get_count, g_ctx.put_count);
#endif
		g_ctx.get_count = -(VIDEO_PICTURE_QUEUE_SIZE/2);
		return false;
	}
*/

	int time_to_next = -1;

	
	if(!sdl_texture){
		if(!g_pRenderer){
			LOG_DEBUG( "SDL_CreateTexture of NV12 texture [%d x %d] skipped: rendered NULL", frame_width, frame_height);
			if(mutex)
				SDL_UnlockMutex(mutex);
			return -1;
		}
		sdl_texture = SDL_CreateTexture(g_pRenderer, SDL_PIXELFORMAT_NV12, SDL_TEXTUREACCESS_STREAMING, frame_width, frame_height);
		if(!sdl_texture){
			LOG_ERROR( "SDL_CreateTexture of NV12 texture [%d x %d] FAILED: %s", frame_width, frame_height, SDL_GetError());
			if(mutex)
				SDL_UnlockMutex(mutex);
			return -1;
		}
		LOG_DEBUG( "created NV12 texture [%d x %d]", frame_width, frame_height);
	}


	queue_read_index++;
	if(queue_read_index == VIDEO_PICTURE_QUEUE_SIZE) {
		queue_read_index = 0;
	}
	get_count++;
	read_pts = input_framequeue[queue_read_index].pts;
	time_to_next = input_framequeue[queue_read_index].time_to_next;
	if((input_framequeue[queue_read_index].frame)&&(input_framequeue[queue_read_index].frame->data[0])&&(sdl_texture)){
#ifdef LOG_ALL
		LOG_PARANOIC(  "drawOnSDLTexture: [read index %ld][write index %ld][pts %f]", queue_read_index, queue_write_index, read_pts);
#endif
/*
		if(SDL_UpdateYUVTexture(
				g_ctx.overlay,
				NULL,
				input_framequeue[queue_read_index].frame->data[0],
				input_framequeue[queue_read_index].frame->linesize[0],
				input_framequeue[queue_read_index].frame->data[1],
				input_framequeue[queue_read_index].frame->linesize[1],
				NULL,
				0
			) < 0){
			LOG_ERROR( "SDL_UpdateYUVTexture FAILED: %s", SDL_GetError());
		}
*/
		if(SDL_UpdateTexture(
				sdl_texture,
				NULL,
				input_framequeue[queue_read_index].frame->data[0],
				input_framequeue[queue_read_index].frame->linesize[0]+input_framequeue[queue_read_index].frame->linesize[1]
			) < 0){
			LOG_ERROR( "SDL_UpdateYUVTexture FAILED: %s", SDL_GetError());
		}

	}
	if(mutex)
		SDL_UnlockMutex(mutex);


//				LOG_PARANOIC( "gl blit..");
    SDL_RenderClear(g_pRenderer);
	if(SDL_RenderCopy(g_pRenderer, sdl_texture, NULL, &g_ctx.displayRect) < 0){
		LOG_ERROR( "SDL_RenderCopy of NV12 texture FAILED: %s", SDL_GetError());
	}
//		SDL_RenderPresent(g_pRenderer);


	return time_to_next;
}










int AVVideoPlayer::drawOnOpenglTexture()
{
	if(mutex)
		SDL_LockMutex(mutex);

	int next_read_index = queue_read_index + 1;
	if(next_read_index == VIDEO_PICTURE_QUEUE_SIZE) {
		next_read_index = 0;
	}

	if((put_count <= 0)||(queue_write_index < 0)){
#ifdef LOG_ALL
		LOG_PARANOIC(  "[player %d]drawOnOpenglTexture skip: decoder not started", this->id);
#endif
		if(mutex)
			SDL_UnlockMutex(mutex);
		return -1;
	}
	if(get_count < -1){
#ifdef LOG_ALL
		LOG_PARANOIC(  "[player %d]drawOnOpenglTexture skip: [read %ld][write %ld]", this->id, get_count, put_count);
#endif
		get_count++;
		if(mutex)
			SDL_UnlockMutex(mutex);
		return -1;
	}
	if(input_framequeue[next_read_index].locked){
#ifdef LOG_ALL
		LOG_PARANOIC(  "[player %d]drawOnOpenglTexture skip: [frame %d locked]", this->id, next_read_index);		
#endif
		if(mutex)
			SDL_UnlockMutex(mutex);
		return -1;
	}
	if(next_read_index == queue_write_index){
		if(mutex)
			SDL_UnlockMutex(mutex);
		if(m_status != std::string(FF_STATUS_ACTIVE)){
			LOG_DEBUG(  "[player %d]drawOnOpenglTexture skip: [frame %d on write] [decoder %s]..", this->id, next_read_index, m_status.c_str());		
			return -1;
		}
		LOG_DEBUG(  "[player %d]drawOnOpenglTexture skip: [frame %d on write] buffering..", this->id, next_read_index);		
		return BUFFER_MILLIS;
	}

#ifdef LOG_ALL
//		LOG_PARANOIC(  "[player %d]drawOnOpenglTexture: [read (current=%d  pts=%f)(next=%d  pts=%f)][write=%d  pts=%f]", this->id, queue_read_index, input_framequeue[queue_read_index].pts, next_read_index, input_framequeue[next_read_index].pts, queue_write_index, input_framequeue[queue_write_index].pts);		
#endif


	if((read_pts >= input_framequeue[next_read_index].pts)&&(input_framequeue[queue_write_index].pts >= input_framequeue[next_read_index].pts)){
		LOG_DEBUG(  "[player %d]drawOnOpenglTexture PTS reset, continuing anyway.. : [read index=%d  pts=%f][search index=%d  pts=%f][write index=%d  pts=%f]", this->id, queue_read_index, read_pts, next_read_index, input_framequeue[next_read_index].pts, queue_write_index, input_framequeue[queue_write_index].pts);		
	}
	else if((read_pts >= input_framequeue[next_read_index].pts)||(queue_read_index == queue_write_index)){
		next_read_index = queue_write_index-(VIDEO_PICTURE_QUEUE_SIZE/2);
		if(next_read_index < 0)
			next_read_index += VIDEO_PICTURE_QUEUE_SIZE;

		if(put_count >= VIDEO_PICTURE_QUEUE_SIZE){
			double search_pts = input_framequeue[queue_write_index].pts - (BUFFER_MILLIS / 1000.0);
			for(int i=1; i<VIDEO_PICTURE_QUEUE_SIZE; i++){
				int probe_index = queue_write_index - i;
				if(probe_index < 0)
					probe_index = VIDEO_PICTURE_QUEUE_SIZE - 1;
				if(input_framequeue[probe_index].pts <= search_pts){
					next_read_index = probe_index;
					break;
				}
			}
		}
		LOG_DEBUG(  "[player %d]drawOnOpenglTexture rewind: [read index=%d  pts=%f][search index=%d  pts=%f][write index=%d  pts=%f][fps=%f][throttle=%d]", this->id, queue_read_index, read_pts, next_read_index, input_framequeue[next_read_index].pts, queue_write_index, input_framequeue[queue_write_index].pts, this->frame_rate, throttle);		
	}


	int time_to_next = -1;

	
	if(!g_ctx.glsl_PHandle){
		if(!ARB_createShader()){
			if(mutex)
				SDL_UnlockMutex(mutex);
			return -1;
		}
	}
	glUseProgramObjectARB(g_ctx.glsl_PHandle);


	switch(m_ShaderFormat){
		case NV12_SHADERFORMAT:
			{
				if((!g_ctx.y_texture)||(!g_ctx.uv_texture)){
					//Initialize OpenGL textures
					if(!initGLTextures()){
						if(mutex)
							SDL_UnlockMutex(mutex);
						return -1;
					}
					LOG_DEBUG( "init NV12 texture");


					// This might not be required, but should not hurt. 
					glEnable(GL_TEXTURE_RECTANGLE_ARB);

					glActiveTexture(GL_TEXTURE1); //Activate texture unit 1
					int i=glGetUniformLocationARB(g_ctx.glsl_PHandle, "UVtex");
					glUniform1iARB(i, 1);  // Bind Utex to texture unit 1
					glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.uv_texture);

					glActiveTexture(GL_TEXTURE0); //Activate texture unit 0
					i=glGetUniformLocationARB(g_ctx.glsl_PHandle, "Ytex");
					glUniform1iARB(i, 0);  // Bind Ytex to texture unit 0
					glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.y_texture);
				}
				break;
			}
		case I420_SHADERFORMAT:
		default:
			{
				if((!g_ctx.y_texture)||(!g_ctx.u_texture)||(!g_ctx.v_texture)){
					//Initialize OpenGL textures
					if(!initGLTextures()){
						if(mutex)
							SDL_UnlockMutex(mutex);
						return -1;
					}
					LOG_DEBUG( "init YUV texture");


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
				break;
			}
	}



	queue_read_index = next_read_index;

/*
//	if((queue_read_index == 0)&&(frame_rate > 0.0)){
	if((queue_read_index == 0)&&(input_framequeue[queue_read_index].fps > 0.0)){
		int actual_buffer_in_frames = queue_write_index;
//		int buffer_in_frames = BUFFER_MILLIS / frame_rate;
		int system_buffer_in_frames = (BUFFER_MILLIS / 1000.0) * input_framequeue[queue_read_index].fps;
		throttle = system_buffer_in_frames - actual_buffer_in_frames;
		if(throttle > MAX_THROTTLE)
			throttle = MAX_THROTTLE;
		else if(throttle < -MAX_THROTTLE)
			throttle = -MAX_THROTTLE;
		this->buffer_in_millis = (actual_buffer_in_frames * 1000.0) / input_framequeue[queue_read_index].fps;
		this->buffer_in_frames = actual_buffer_in_frames;
#ifdef LOG_ALL
		LOG_PARANOIC(  "[player %d]adjust throttle: [actual buffer=%d frames, %d ms][system buffer=%d frames, %d ms][throttle=%d]", this->id, this->buffer_in_frames, this->buffer_in_millis, system_buffer_in_frames, BUFFER_MILLIS, this->throttle);		
#endif
		LOG_DEBUG(  "[player %d]: [bitrate %d Kb/s][%f fps]", this->id, this->average_bitrate, this->input_framequeue[queue_read_index].fps);		
	}
*/
	AdjustThrottle();

	get_count++;
	read_pts = input_framequeue[queue_read_index].pts;
	time_to_next = input_framequeue[queue_read_index].time_to_next;
//	time_to_next = input_framequeue[queue_read_index].guessed_time_to_next;
	
	if((input_framequeue[queue_read_index].frame)&&(input_framequeue[queue_read_index].frame->data[0])){
#ifdef LOG_ALL
//		LOG_PARANOIC(  "[player %d]drawOnOpenglTexture: [read index %ld][write index %ld][pts %f]", this->id, queue_read_index, queue_write_index, read_pts);
		LOG_PARANOIC(  "[player %d]drawOnOpenglTexture: [read=%d  pts=%f][write=%d  pts=%f][throttle=%d]", this->id, queue_read_index, input_framequeue[queue_read_index].pts, queue_write_index, input_framequeue[queue_write_index].pts, throttle);		
#endif
		// This might not be required, but should not hurt. 
		glEnable(GL_TEXTURE_RECTANGLE_ARB);

		switch(m_ShaderFormat){
			case NV12_SHADERFORMAT:
				{
					glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.uv_texture);
					glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, GL_LUMINANCE_ALPHA, input_framequeue[queue_read_index].frame->linesize[1]/2, input_framequeue[queue_read_index].frame->height/2, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, input_framequeue[queue_read_index].frame->data[1]);

					glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.y_texture);
					glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
					glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
					glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
					glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, GL_LUMINANCE, input_framequeue[queue_read_index].frame->linesize[0], input_framequeue[queue_read_index].frame->height, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, input_framequeue[queue_read_index].frame->data[0]);

					break;
				}
			case I420_SHADERFORMAT:
			default:
				{
					glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.u_texture);
					glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, GL_LUMINANCE, input_framequeue[queue_read_index].frame->linesize[1], input_framequeue[queue_read_index].frame->height/2, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, input_framequeue[queue_read_index].frame->data[1]);

					glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.v_texture);
					glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, GL_LUMINANCE, input_framequeue[queue_read_index].frame->linesize[2], input_framequeue[queue_read_index].frame->height/2, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, input_framequeue[queue_read_index].frame->data[2]);

					glBindTexture(GL_TEXTURE_RECTANGLE_ARB, g_ctx.y_texture);
					glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
					glTexParameteri(GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
					glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
					glTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, GL_LUMINANCE, input_framequeue[queue_read_index].frame->linesize[0], input_framequeue[queue_read_index].frame->height, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, input_framequeue[queue_read_index].frame->data[0]);

					break;
				}
		}

	}else{
		if(mutex)
			SDL_UnlockMutex(mutex);
#ifdef LOG_ALL
		LOG_PARANOIC(  "[player %d]drawOnOpenglTexture frame[%d] failed: %s", this->id, queue_read_index, (!input_framequeue[queue_read_index].frame)?"frame is NULL":"frame data is NULL");
#endif
		return -1;
	}
//		glUseProgramObjectARB(0);
	if(mutex)
		SDL_UnlockMutex(mutex);


//				LOG_PARANOIC( "gl blit..");
//				glUseProgramObjectARB(glsl_PHandle);
//				glEnable(GL_TEXTURE_RECTANGLE_ARB);
/*
			glBegin(GL_QUADS);
				glTexCoord2f((GLfloat)0, (GLfloat)0);
				glVertex2f(0.0,0.0);
				glTexCoord2f((GLfloat)frame_width, (GLfloat)0);
				glVertex2f((GLfloat)g_width, 0.0);
				glTexCoord2f((GLfloat)frame_width, (GLfloat)frame_height);
				glVertex2f((GLfloat)g_width, (GLfloat)g_height);
				glTexCoord2f((GLfloat)0, (GLfloat)frame_height);
				glVertex2f(0.0, (GLfloat)g_height);
			glEnd();
*/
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
			glBegin(GL_QUADS);
				glTexCoord2f((GLfloat)frame_left, (GLfloat)frame_top);
				glVertex2f(0.0,0.0);
				glTexCoord2f((GLfloat)frame_right, (GLfloat)frame_top);
				glVertex2f((GLfloat)g_config.width, 0.0);
				glTexCoord2f((GLfloat)frame_right, (GLfloat)frame_bottom);
				glVertex2f((GLfloat)g_config.width, (GLfloat)g_config.height);
				glTexCoord2f((GLfloat)frame_left, (GLfloat)frame_bottom);
				glVertex2f(0.0, (GLfloat)g_config.height);
			glEnd();


			glDisable(GL_TEXTURE_RECTANGLE_ARB);
			glUseProgramObjectARB(0);

	return (time_to_next + throttle);
}




/// return the texture to be displayed
bool AVVideoPlayer::initGLTextures()
{
	int ret;
	switch(m_ShaderFormat){
		case NV12_SHADERFORMAT:
			{
				if(!g_ctx.y_texture){
					glGenTextures(1, &g_ctx.y_texture);
					ret = glGetError();
					if( ret != GL_NO_ERROR ){
						LOG_ERROR( "glGenTextures OPENGL failed for Y component: %s", gluErrorString(ret));
						return false;
					}
					LOG_DEBUG( "generated video texture [%d] for Y component", g_ctx.y_texture);
				}
				if(!g_ctx.uv_texture){
					glGenTextures(1, &g_ctx.uv_texture);
					ret = glGetError();
					if( ret != GL_NO_ERROR ){
						LOG_ERROR( "glGenTextures OPENGL failed for UV component: %s", gluErrorString(ret));
						return false;
					}
					LOG_DEBUG( "generated video texture [%d] for UV component", g_ctx.uv_texture);
				}
				break;
			}
		case I420_SHADERFORMAT:
		default:
			{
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
				break;
			}
	}


	return true;
}


void AVVideoPlayer::resize(unsigned width, unsigned height)
{
	LOG_DEBUG( "resize_callback:[%d x %d]", width, height);

//    frame_width = g_ctx.displayRect.w;
//    frame_height = g_ctx.displayRect.h;
	frame_width = width;
	frame_height = height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_top = g_config.zoom_y * (frame_height * 1.0) / 100.0;
		frame_left = g_config.zoom_x * (frame_width * 1.0) / 100.0;
		frame_bottom = (g_config.zoom_y + g_config.zoom_h) * ((frame_height * 1.0) / 100.0);
		frame_right = (g_config.zoom_x + g_config.zoom_w) * ((frame_width * 1.0) / 100.0);
	}else{
		frame_top = g_config.magnify_row * ((frame_height * 1.0) / g_config.magnify_rows);
		frame_left = g_config.magnify_col * ((frame_width * 1.0) / g_config.magnify_cols);
		frame_bottom = (g_config.magnify_row + 1) * ((frame_height * 1.0) / g_config.magnify_rows);
		frame_right = (g_config.magnify_col + 1) * ((frame_width * 1.0) / g_config.magnify_cols);
	}
	frame_rect.x = frame_left;
	frame_rect.y = frame_top;
	frame_rect.w = frame_right - frame_left;
	frame_rect.h = frame_bottom - frame_top;
	LOG_DEBUG("displayRect: [x %d][y %d][w %d][h %d]", g_ctx.displayRect.x, g_ctx.displayRect.y, g_ctx.displayRect.w, g_ctx.displayRect.h);
	LOG_DEBUG("frame_rect: [x %d][y %d][w %d][h %d][top %f, left %f, bottom %f, right %f]", frame_rect.x, frame_rect.y, frame_rect.w, frame_rect.h, frame_top, frame_left, frame_bottom, frame_right);
	SDL_LockMutex(mutex);
	if(sdl_texture){
		LOG_DEBUG("SDL_DestroyTexture of sdl_texture");
		SDL_DestroyTexture(sdl_texture);
		sdl_texture=NULL;
	}
	SDL_UnlockMutex(mutex);
}
std::string AVVideoPlayer::AV_get_mimetype(int codec, int profile, int level){
	std::string mt = "";
	char t[50];
	if(codec == AV_CODEC_ID_H264){
		switch(profile){
			case FF_PROFILE_H264_BASELINE:
				sprintf(t, "video/mp4; codecs=\"avc1.4200%02x\"", level);
				mt = std::string(t);
				break;
			case FF_PROFILE_H264_CONSTRAINED_BASELINE:
				sprintf(t, "video/mp4; codecs=\"avc1.4240%02x\"", level);
				mt = std::string(t);
				break;
			case FF_PROFILE_H264_MAIN:
				sprintf_s(t, "video/mp4; codecs=\"avc1.4d00%02x\"", level);
				mt = t;
				break;
			case FF_PROFILE_H264_EXTENDED:
				sprintf(t, "video/mp4; codecs=\"avc1.5800%02x\"", level);
				mt = std::string(t);
				break;
			case FF_PROFILE_H264_HIGH:
				sprintf(t, "video/mp4; codecs=\"avc1.6400%02x\"", level);
				mt = std::string(t);
				break;
			case FF_PROFILE_H264_HIGH_10:
				sprintf(t, "video/mp4; codecs=\"avc1.6e00%02x\"", level);
				mt = std::string(t);
				break;
			case FF_PROFILE_H264_HIGH_10_INTRA:
				sprintf(t, "video/mp4; codecs=\"avc1.6e10%02x\"", level);
				mt = std::string(t);
				break;
			case FF_PROFILE_H264_HIGH_422:
				sprintf(t, "video/mp4; codecs=\"avc1.7a00%02x\"", level);
				mt = std::string(t);
				break;
			case FF_PROFILE_H264_HIGH_444:
				sprintf(t, "video/mp4; codecs=\"avc1.f400%02x\"", level);
				mt = std::string(t);
				break;
			default:
				break;
		}
	}else if(codec == AV_CODEC_ID_H265){
		switch(profile){
			case FF_PROFILE_HEVC_MAIN:
			case FF_PROFILE_HEVC_MAIN_10:
			case FF_PROFILE_HEVC_MAIN_STILL_PICTURE:
			case FF_PROFILE_HEVC_REXT:
				sprintf(t, "video/mp4; codecs=\"hvc1\"");
				mt = std::string(t);
				break;
			default:
				break;
		}
	}else if(codec == AV_CODEC_ID_MPEG4){
		switch(profile){
			case FF_PROFILE_MPEG4_SIMPLE:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (level>0 ? level : 8)); //0x08, 0x01, 0x02, 0x03, Simple Profile, Level x
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_SIMPLE_SCALABLE:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (16+level)); //0x10, 0x11, 0x12..
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_CORE:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (32+level)); //0x21, 0x22
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_MAIN:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (48+level)); //0x32, 0x33
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_N_BIT:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (64+level)); //0x42, N-bit Profile, Level 2
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_SCALABLE_TEXTURE:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (80+level)); //0x51, Scalable Texture Profile, Level 1
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_SIMPLE_FACE_ANIMATION:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (96+level)); //0x61, Simple Face Animation, Level x
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_BASIC_ANIMATED_TEXTURE:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (112+level)); //0x71, Basic Animated Texture Profile, Level x
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_HYBRID:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (128+level)); //0x81, Hybrid Profile, Level x
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_ADVANCED_REAL_TIME:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (144+level)); //0x91, Advanced Real Time Simple Profile, Level x
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_CORE_SCALABLE:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (160+level)); //0xA1, Core Scalable Profile, Level x
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_ADVANCED_CODING:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (176+level)); //0xB1, Advanced Coding Efficiency Profile, Level x
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_ADVANCED_CORE:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (192+level)); //0xC1, Advanced Core Profile, Level x
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_ADVANCED_SCALABLE_TEXTURE:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (208+level)); //0xD1, Advanced Scalable Texture, Level x
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_SIMPLE_STUDIO:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (224+level)); //0xE1, Simple Studio Profile, Level x
				mt = std::string(t);
				break;
			case FF_PROFILE_MPEG4_ADVANCED_SIMPLE:
				sprintf(t, "video/mp4; codecs=\"mp4v.20.%d\"", (240+level)); //0xF0, 0xF1, 0xF2..
				mt = std::string(t);
				break;

			default:
				sprintf(t, "video/mp4");
				mt = std::string(t);
				break;
		}
	}
/*
            h.264 profile, xx is level
            baseline = avc1.42E0xx;
            constrained main = avc1.4D40xx;
            main = avc1.4D00xx
            high = avc1.6400xx;
            h.264 level (hex values)
            3.0 = 1E
            3.1 = 1F;
            4.0 = 28;
            4.1 = 29;
            4.2 = 2A;
            audio
            mp4a.40.2
*/
	return mt;
}

int AVVideoPlayer::AV_flush_decoder(AVCodecContext *ctx, AVPacket *packet)
{
	LOG_DEBUG("AV_flush_decoder..");
	if(!ctx){
		LOG_ERROR("AV_flush_decoder skipped: AVCodecContext is NULL");
		return -1;
	}
    AVFrame *frame = NULL, *sw_frame = NULL;
    int ret = 0;
    ret = avcodec_send_packet(ctx, packet);
    if (ret < 0) {
		char errbuf[256];
		av_strerror(ret, errbuf, sizeof(errbuf));
		LOG_DEBUG("avcodec_send_packet failed: %d (%s)", AVERROR(ret), errbuf);
        return ret;
    }
    while (1) {
        if (!(frame = av_frame_alloc()) ) {
			LOG_ERROR("Cannot alloc frame");
            ret = AVERROR(ENOMEM);
            goto fail;
        }
        ret = avcodec_receive_frame(ctx, frame);
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
            if(frame) av_frame_free(&frame);
            if(sw_frame) av_frame_free(&sw_frame);
			char errbuf[256];
			av_strerror(ret, errbuf, sizeof(errbuf));
			LOG_DEBUG("AV_flush_decoder exit: avcodec_receive_frame returns %d (%s)", AVERROR(ret), errbuf);
            return 0;
        } else if (ret < 0) {
			char errbuf[256];
			av_strerror(ret, errbuf, sizeof(errbuf));
			LOG_DEBUG("avcodec_receive_frame failed: %d (%s)", AVERROR(ret), errbuf);
            goto fail;
        }
        if (frame->hw_frames_ctx) {
			if ( !(sw_frame = av_frame_alloc()) ) {
				LOG_ERROR("Can not alloc frame");
				ret = AVERROR(ENOMEM);
				goto fail;
			}
            /* retrieve data from GPU to CPU */
            if ((ret = av_hwframe_transfer_data(sw_frame, frame, 0)) < 0) {
				LOG_ERROR("Error transferring the data to system memory");
                goto fail;
            }
        } 
    fail:
		if(frame)
			av_frame_free(&frame);
        if(sw_frame)
			av_frame_free(&sw_frame);
        if (ret < 0)
            return ret;
    }
	return ret;
}








