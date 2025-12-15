#include "VlcPlayer.h"

#define CURL_STATICLIB
#define CONNECT_TIMEOUT 1
#define READ_TIMEOUT 2

extern "C" {
#include "curl/curl.h"
#include "curl/types.h"
#include "curl/easy.h"
}


extern CViewerConfig g_config;
extern VIDEO_CONTEXT g_ctx;
extern bool g_bExit;
extern SDL_Surface *g_pScreen;
extern libvlc_instance_t * g_pLibvlc;
extern time_t g_timeSaveScreenshot;



void CURL_start(void){
	
	curl_global_init(CURL_GLOBAL_ALL);
}

void CURL_stop(void){
	
	curl_global_cleanup();
}


struct http_response_data {
    size_t size;
    char* data;
};

static size_t WriteResponseCallback(void *contents, size_t size, size_t nmemb, void *userp)
{
  size_t realsize = size * nmemb;
  struct http_response_data *http_data = (struct http_response_data *)userp;
 
  http_data->data = (char*)realloc(http_data->data, http_data->size + realsize + 1);
  if(http_data->data == NULL) {
    /* out of memory! */ 
    LOG_ERROR("not enough memory (realloc returned NULL)");
    return 0;
  }
 
  memcpy(&(http_data->data[http_data->size]), contents, realsize);
  http_data->size += realsize;
  http_data->data[http_data->size] = 0;
 
  return realsize;
}

string OpenUrlGet(std::string url, int timeout = CONNECT_TIMEOUT)
{
	CURL *curl_handle = NULL;
	
	struct http_response_data http_data;
    http_data.size = 0;
    http_data.data = (char*)malloc(4096); // reasonable size initial buffer 
    if(NULL == http_data.data) {
		LOG_ERROR( "OpenUrlGet: Failed to allocate memory" );
		return string();
    }
    http_data.data[0] = '\0';

	int result=0;

	curl_handle = curl_easy_init();
	if (curl_handle == NULL) {
		LOG_ERROR( "Errore di memoria nell'allocazione del client http");
		curl_global_cleanup();
		return string();
	}
	
	curl_easy_setopt(curl_handle, CURLOPT_FORBID_REUSE , 1);
	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT, timeout);
	curl_easy_setopt(curl_handle, CURLOPT_TIMEOUT, timeout);
	curl_easy_setopt(curl_handle, CURLOPT_AUTOREFERER , 1);
	curl_easy_setopt(curl_handle, CURLOPT_FOLLOWLOCATION  , 1);
	curl_easy_setopt(curl_handle, CURLOPT_MAXCONNECTS , 1);
	curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, WriteResponseCallback);
	curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA , &http_data);
	curl_easy_setopt(curl_handle, CURLOPT_URL, url.c_str());
	result = curl_easy_perform(curl_handle);

	if (result != 0) {
		LOG_WARNING( "\tApertura di %s: %d - %s", url.c_str(), result, curl_easy_strerror((CURLcode)result) );
	} else {
		LOG_DEBUG( "\tApertura di %s: %d - %s", url.c_str(), result, curl_easy_strerror((CURLcode)result) );

	}
	curl_easy_cleanup(curl_handle);
	if (result != 0) {
		return string();
	}
	return string(http_data.data);
}


string OpenUrlPost(std::string url, std::string postdata, int connectTimeout = CONNECT_TIMEOUT, int readTimeout = READ_TIMEOUT)
{
	CURL *curl_handle = NULL;
	if(url.empty())
		return string();

	struct http_response_data http_data;
    http_data.size = 0;
    http_data.data = (char*)malloc(4096); // reasonable size initial buffer 
    if(NULL == http_data.data) {
		LOG_ERROR( "OpenUrlPost: Failed to allocate memory" );
		return string();
    }
    http_data.data[0] = '\0';

	curl_handle = curl_easy_init();
	if (curl_handle == NULL) {
		LOG_ERROR( "Errore di memoria nell'allocazione del client http");
		curl_global_cleanup();
		return string();
	}
	
	// First set the URL that is about to receive our POST. This URL can
	// just as well be a https:// URL if that is what should receive the
	// data.  
	curl_easy_setopt(curl_handle, CURLOPT_URL, url.c_str());
	// Now specify the POST data  
	if(!postdata.empty())
		curl_easy_setopt(curl_handle, CURLOPT_POSTFIELDS, postdata.c_str());
    curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, WriteResponseCallback);
    curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, &http_data);
	curl_easy_setopt(curl_handle, CURLOPT_FORBID_REUSE , 1);
	// Time-out connect operations after this amount of seconds
	curl_easy_setopt(curl_handle, CURLOPT_CONNECTTIMEOUT, connectTimeout);
	// Time-out the read operation after this amount of seconds
	curl_easy_setopt(curl_handle, CURLOPT_TIMEOUT, readTimeout);
	curl_easy_setopt(curl_handle, CURLOPT_MAXCONNECTS, 1);

  
	// Perform the request, res will get the return code  
	CURLcode res = curl_easy_perform(curl_handle);
	// Check for errors  
	if(res != CURLE_OK){
		LOG_WARNING( "\tFallita apertura in POST di %s: %s", url.c_str(), curl_easy_strerror(res) );
	}else {
		LOG_DEBUG( "\tApertura in POST di %s: %s", url.c_str(), curl_easy_strerror(res) );
	}
	
	curl_easy_cleanup(curl_handle);
	if(res != CURLE_OK){
		return string();
	}

	return string((char*)http_data.data);
}










CVlcPlayer::CVlcPlayer(void)
{
	m_pMedia = NULL;
	m_pMediaPlayer = NULL;
	m_pEvtManager = NULL;
	m_pMediaStats = NULL;
	m_pMediaListPlayer = NULL;
	m_pMediaList = NULL;

    put_count = 0;
    get_count = 0;
	planar_buffer = NULL;
	packed_surf = NULL;
	overlay = NULL;
	mutex = NULL;

	m_bIsRolling=false;
	m_bEOF=false;
	callbackIndex=0;
	bRestartVlc = false;
	bCheckVlcState = true;
	iVlcPlayerState=libvlc_NothingSpecial;
	m_bUseVlcStats = false;
	iDecodedFrames=0;
	nCountMalfunctions = 0;
	nMaxMalfunctions = 10;
	timeLastMalfunction = 0;
	bIsStarted=false;
	CURL_start();
}

CVlcPlayer::~CVlcPlayer(void)
{
	CURL_stop();
}


void CVlcPlayer::AddOption(const char* pszNewOption)
{
	// Add a new option
	if(pszNewOption)
	{
		if(m_pMedia)
		{
			libvlc_media_add_option (m_pMedia, pszNewOption);
			LOG_INFO( "[CVlcPlayer %x] added VLC option: %s", this, pszNewOption);		
		}
		else
		{
			LOG_ERROR( "[CVlcPlayer %x] impossible to add VLC option [%s]: media not exists", this, pszNewOption);		
		}
	}
}

void *CVlcPlayer::LockCallback(void *opaque, void **p_pixels)
{
	CVlcPlayer *pPlayer = static_cast<CVlcPlayer *>(opaque);
	if(!pPlayer){
		return NULL;
	}
	pPlayer->callbackIndex++;

//	LOG_VERBOSE(  "lock: loop %ld [RGB %spresent][YUV overlay %spresent][planar buffer %spresent]", callbackIndex, ((!ctx->surf)?"not ":""), ((!ctx->over)?"not ":""), ((!ctx->buffer)?"not ":""));
#ifdef LOG_ALL
	LOG_PARANOIC(  "[CVlcPlayer %x] lock: loop %ld ", pPlayer, pPlayer->callbackIndex);
#endif

    SDL_LockMutex(pPlayer->mutex);
	if(pPlayer->packed_surf)
	{
		SDL_LockSurface(pPlayer->packed_surf);
		*p_pixels = pPlayer->packed_surf->pixels;

	}else if(pPlayer->planar_buffer)
	{
		p_pixels[0] = reinterpret_cast<void *>(pPlayer->planar_buffer->pixels[0]);
		p_pixels[1] = reinterpret_cast<void *>(pPlayer->planar_buffer->pixels[1]);
		p_pixels[2] = reinterpret_cast<void *>(pPlayer->planar_buffer->pixels[2]);
/*
		for (unsigned int i = 0; i < pPlayer->overlay->planes; i++) {
			p_pixels[i] = reinterpret_cast<void *>(pPlayer->planar_buffer->pixels[i]);
		}
*/


	}
	else if(pPlayer->overlay)
	{
		SDL_LockYUVOverlay(pPlayer->overlay);
		for (unsigned int i = 0; i < pPlayer->overlay->planes; i++) {
			p_pixels[i] = reinterpret_cast<void *>(pPlayer->overlay->pixels[i]);
		}
	}
    return NULL; /* picture identifier, not needed here */
}


void CVlcPlayer::DisplayCallback(void *opaque, void *id)
{
	CVlcPlayer *pPlayer = static_cast<CVlcPlayer *>(opaque);
	if(!pPlayer){
		return;
	}

#ifdef LOG_ALL
	LOG_PARANOIC(  "[CVlcPlayer %x] display: loop %ld", pPlayer, pPlayer->callbackIndex);
#endif
	return;
}

void CVlcPlayer::UnlockCallback(void *opaque, void *id, void *const *p_pixels)
{
	CVlcPlayer *pPlayer = static_cast<CVlcPlayer *>(opaque);
	if(!pPlayer){
		return;
	}

#ifdef LOG_ALL
	LOG_PARANOIC(  "[CVlcPlayer %x] unlock: loop %ld", pPlayer, pPlayer->callbackIndex);
#endif

	if(pPlayer->packed_surf)
		SDL_UnlockSurface(pPlayer->packed_surf);
	if(pPlayer->overlay)
		SDL_UnlockYUVOverlay(pPlayer->overlay);

	pPlayer->have_new_frame = true;
	pPlayer->put_count++;

    SDL_UnlockMutex(pPlayer->mutex);

	return;
}





unsigned CVlcPlayer::VideoFormatCallback(void **opaque, char *chroma,
                                           unsigned *width, unsigned *height,
                                           unsigned *pitches,
                                           unsigned *lines)
{
	CVlcPlayer *pPlayer = static_cast<CVlcPlayer *>(*opaque);
	if(!pPlayer){
		LOG_ERROR( "[CVlcPlayer] VideoFormat none opaque data");
		return 0;
	}
	LOG_INFO( "[CVlcPlayer %x] VideoFormat callback [original chroma: %s][%d x %d][pitches %d][lines %d]", pPlayer, chroma, *width, *height, *pitches, *lines);
	if(g_bExit)
		return 0;

	if(g_config.bHWaccel == false){
		if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
			//si forzano le dimensioni alla grandezza della finestra
			*width=g_config.width;
			*height=g_config.height;
		}else{
			//si forzano le dimensioni alla grandezza della finestra scalate
			*width = g_config.width * g_config.magnify_cols;
			*height = g_config.height * g_config.magnify_rows;
		}
		strcpy(chroma, VLC_CODEC_RGB32);
		LOG_WARNING( "[CVlcPlayer %x] VideoFormat callback: hardware acceleration disabled [forced chroma to %s]", pPlayer, VLC_CODEC_RGB32);
/*
		if((g_config.magnify_cols > 1)||(g_config.magnify_rows > 1) || ((g_config.zoom_w > 0.0)||(g_config.zoom_h > 0.0))){
			strcpy(chroma, VLC_CODEC_I420);
			LOG_WARNING( "[CVlcPlayer %x] VideoFormat callback: hardware acceleration disabled [forced chroma to %s]", pPlayer, VLC_CODEC_I420);
		}else{
			strcpy(chroma, VLC_CODEC_RGB32);
			LOG_WARNING( "[CVlcPlayer %x] VideoFormat callback: hardware acceleration disabled [forced chroma to %s]", pPlayer, VLC_CODEC_RGB32);
		}
*/
	}else{
		if(pPlayer->m_bIsRolling){ //se c'e' accelerazione hardware e siamo in rolling forzo l'uscita a YV12 per tutte
			strcpy(chroma, VLC_CODEC_YV12);
			LOG_WARNING( "[CVlcPlayer %x] VideoFormat callback: hardware acceleration enabled [forced chroma to %s]", pPlayer, VLC_CODEC_YV12);
		}
	}




	int planes = 1;
	int w = *width;
	int h = *height;

//	if(h == 1088)
//		*height=1080;


	if((w < 100)||(h < 100)){
		LOG_WARNING( "[CVlcPlayer %x] VideoFormat callback: size too small: exit [%d x %d]", pPlayer, w, h);
		Sleep(10);
		exit(0);
	}

	pPlayer->frame_width = w;
	pPlayer->frame_height = h;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		pPlayer->frame_top = g_config.zoom_y * (h * 1.0) / 100.0;
		pPlayer->frame_left = g_config.zoom_x * (w * 1.0) / 100.0;
		pPlayer->frame_bottom = (g_config.zoom_y + g_config.zoom_h) * ((h * 1.0) / 100.0);
		pPlayer->frame_right = (g_config.zoom_x + g_config.zoom_w) * ((w * 1.0) / 100.0);
	}else{
		if(w>0){
//		if(g_config.bHWaccel){
			pPlayer->frame_top = g_config.magnify_row * ((h * 1.0) / g_config.magnify_rows);
			pPlayer->frame_left = g_config.magnify_col * ((w * 1.0) / g_config.magnify_cols);
			pPlayer->frame_bottom = (g_config.magnify_row + 1) * ((h * 1.0) / g_config.magnify_rows);
			pPlayer->frame_right = (g_config.magnify_col + 1) * ((w * 1.0) / g_config.magnify_cols);
		}else{

			int w = *width;
			int h = *height;
			pPlayer->frame_top = 0;
			pPlayer->frame_left = 0;
			pPlayer->frame_bottom = h;
			pPlayer->frame_right = w;
		}
	}

	pPlayer->frame_rect.x = pPlayer->frame_left;
	pPlayer->frame_rect.y = pPlayer->frame_top;
	pPlayer->frame_rect.w = pPlayer->frame_right - pPlayer->frame_left;
	pPlayer->frame_rect.h = pPlayer->frame_bottom - pPlayer->frame_top;
	LOG_DEBUG( "[CVlcPlayer %x] VideoFormat callback: frame_rect [pos: x=%d, y=%d][size: %d x %d] ", pPlayer, pPlayer->frame_rect.x, pPlayer->frame_rect.y, pPlayer->frame_rect.w, pPlayer->frame_rect.h);


	//TEST: si forza VLC ad un formato [RV32, RV16, I420, YV12, YUYV, YUY2, UYVY]
//	strcpy(chroma, "RV32");

/*
	if((g_config.bHWaccel == false)&&
	   ((g_config.label1.empty() == false)&&(g_config.label_policy != LABEL_POLICY_NONE))&&
	   (((g_config.zoom_w > 0) && (g_config.zoom_h > 0))||(g_config.magnify_rows>1 || g_config.magnify_cols>1)) ){
		// se siamo senza accelerazione hardware
		// e c'e' una label
		// e c'e' uno zoom (freestanding o videowall)

		strcpy(chroma, "RV32");
	}
*/

	bool shouldNeedShader = ((strcmp(chroma, VLC_CODEC_I420) == 0) || 
							 (strcmp(chroma, VLC_CODEC_J420) == 0) || 
							 (strcmp(chroma, VLC_CODEC_YV12) == 0) || 
							 (strcmp(chroma, VLC_CODEC_YUYV) == 0) || 
							 (strcmp(chroma, VLC_CODEC_YUY2) == 0) || 
							 (strcmp(chroma, VLC_CODEC_UYVY) == 0) || 
							 (strcmp(chroma, VLC_CODEC_NV12) == 0));

	if(shouldNeedShader && g_config.bHWaccel){
		if(g_ctx.useFragmentShader == false){
			//se la macchina non supporta gli shaders, allora si forza VLC a fare la conversione a RGB32
			LOG_WARNING( "[CVlcPlayer %x] VideoFormat callback: shader not supported for chroma %s [forced chroma to %s] ", pPlayer, chroma, VLC_CODEC_RGB32);
			strcpy(chroma, VLC_CODEC_RGB32);
		}else{

			//se lo shader e' gia' partito faccio un confronto fra i formati
//			if((g_ctx.glsl_PHandle != NULL) && (!pPlayer->chroma.empty())){
			if((g_ctx.glsl_PHandle != NULL) && (!g_ctx.chroma.empty())){
				bool restartShader = true;
				if(g_ctx.chroma == std::string(chroma)){
					LOG_TRACE( "[CVlcPlayer %x] VideoFormat callback: nessun cambio di formato per chroma %s [%d X %d]", pPlayer, chroma, w, h);
					restartShader = false;
				}else if((g_ctx.chroma == VLC_CODEC_I420)||(g_ctx.chroma == VLC_CODEC_J420)||(g_ctx.chroma == VLC_CODEC_NV12)){
					if((strcmp(chroma, VLC_CODEC_I420) == 0) || (strcmp(chroma, VLC_CODEC_J420) == 0) || (strcmp(chroma, VLC_CODEC_NV12) == 0)){
						restartShader = false;
						LOG_DEBUG( "[CVlcPlayer %x] VideoFormat callback: cambio di formato per chroma da %s a %s [%d X %d] nessun riavvio dello shader", pPlayer, g_ctx.chroma.c_str(), chroma, w, h);
					}
				}else if((g_ctx.chroma == VLC_CODEC_YUY2)||(g_ctx.chroma == VLC_CODEC_YUYV)){
					if((strcmp(chroma, VLC_CODEC_YUY2) == 0) || (strcmp(chroma, VLC_CODEC_YUYV) == 0)){
						restartShader = false;
						LOG_DEBUG( "[CVlcPlayer %x] VideoFormat callback: cambio di formato per chroma da %s a %s [%d X %d] nessun riavvio dello shader", pPlayer, g_ctx.chroma.c_str(), chroma, w, h);
					}
				}

				if(restartShader){
					LOG_DEBUG( "[CVlcPlayer %x] VideoFormat callback: cambio di formato per chroma da %s a %s [%d X %d] restaring shader", pPlayer, g_ctx.chroma.c_str(), chroma, w, h);
					glDeleteObjectARB(g_ctx.glsl_PHandle);
					g_ctx.glsl_PHandle = NULL;
				}
			}

		}
	}




	if((strcmp(chroma, VLC_CODEC_I420) == 0) || 
	   (strcmp(chroma, VLC_CODEC_J420) == 0) || 
	   (strcmp(chroma, VLC_CODEC_YV12) == 0) || 
	   (strcmp(chroma, VLC_CODEC_DX11) == 0) || 
	   (strcmp(chroma, VLC_CODEC_DXA9) == 0) || 
	   (strcmp(chroma, VLC_CODEC_NV12) == 0))
	{
		//I420 or J420 or YV12: planar 4:2:0, order YUV
		if(SDL_LockMutex(pPlayer->mutex) == 0){

			if((strcmp(chroma, VLC_CODEC_DX11) == 0) || 
				(strcmp(chroma, VLC_CODEC_DXA9) == 0))
			{
				LOG_ERROR(  "[CVlcPlayer %x] Chroma %s NOT supported: forcing %s..", pPlayer, chroma, VLC_CODEC_NV12);
				strcpy(chroma, VLC_CODEC_NV12);
			}

			if(g_config.bHWaccel){
				if(pPlayer->planar_buffer != NULL){
					LOG_WARNING( "[CVlcPlayer %x] VideoFormat callback: cambio di formato per chroma %s  da [%d X %d] a [%d X %d]", pPlayer, chroma, pPlayer->planar_buffer->w[0], pPlayer->planar_buffer->h[0], w, h);
					if(pPlayer->planar_buffer->pixels[2])
						free(pPlayer->planar_buffer->pixels[2]);
					if(pPlayer->planar_buffer->pixels[1])
						free(pPlayer->planar_buffer->pixels[1]);
					if(pPlayer->planar_buffer->pixels[0])
						free(pPlayer->planar_buffer->pixels[0]);
					free(pPlayer->planar_buffer);
					pPlayer->planar_buffer=NULL;
					LOG_INFO( "[CVlcPlayer %x] cleaned PlanarFrameBuffer", pPlayer);
				}
				pPlayer->planar_buffer = new PlanarFrameBuffer;
				for(int i=0; i<3; i++)
				{
					pPlayer->planar_buffer->w[i] = i==0 ? w : w/2;
					pPlayer->planar_buffer->h[i] = i==0 ? h : h/2;
					pPlayer->planar_buffer->pitch[i] = i==0 ? w : w/2;
					pPlayer->planar_buffer->lines[i] = i==0 ? h : h/2;
					pPlayer->planar_buffer->pixels[i] = (Uint8*) malloc( pPlayer->planar_buffer->pitch[i] * pPlayer->planar_buffer->h[i] ); 
					memset(pPlayer->planar_buffer->pixels[i], 0x00, sizeof(pPlayer->planar_buffer->pixels[i]));
					pitches[i]=pPlayer->planar_buffer->pitch[i];
					lines[i]=pPlayer->planar_buffer->lines[i];
				}
				planes = 3;
				pPlayer->planes=planes;
				LOG_INFO( "[CVlcPlayer %x] Created PlanarFrameBuffer for chroma %s[%d X %d][%d planes][pitch(0)=%d][pitch(1)=%d][pitch(2)=%d]", pPlayer, chroma, w, h, pPlayer->planes, pPlayer->planar_buffer->pitch[0], pPlayer->planar_buffer->pitch[1], pPlayer->planar_buffer->pitch[2]);

			}else{
				// **************   lo YUVOverlay NON va bene per la gestione normale: il blit della label sopra l'overlay blinka  **********************
				// **************   lo usiamo solo in configurazione videowall con magnificazione (senza label)  **********************
				// bisogna usare la superfice RV32
				//		*width=g_config.width * g_config.magnify_cols;
				//		*height=g_config.height * g_config.magnify_rows

				if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
					pPlayer->displayRect.y = -(g_config.height * g_config.zoom_y) / g_config.zoom_h;
					pPlayer->displayRect.x = -(g_config.width * g_config.zoom_x) / g_config.zoom_w;
					pPlayer->displayRect.w = (g_config.width * 100.0) / g_config.zoom_w;
					pPlayer->displayRect.h = (g_config.height * 100.0) / g_config.zoom_h;
				}else{
					pPlayer->displayRect.y = -g_config.magnify_row * g_config.height;
					pPlayer->displayRect.x = -g_config.magnify_col * g_config.width;
					pPlayer->displayRect.w = g_config.width * g_config.magnify_cols;
					pPlayer->displayRect.h = g_config.height * g_config.magnify_rows;
				}
				LOG_DEBUG( "[CVlcPlayer %x] VideoFormat callback: displayRect [pos: x=%d, y=%d][size: %d x %d] ", pPlayer, pPlayer->displayRect.x, pPlayer->displayRect.y, pPlayer->displayRect.w, pPlayer->displayRect.h);

				pPlayer->overlay = SDL_CreateYUVOverlay(w, h, SDL_IYUV_OVERLAY, g_pScreen);
				planes = 3;
				pPlayer->planes=planes;
				if(pPlayer->overlay){
					for(int i=0; i<3; i++)
					{
						pitches[i]=pPlayer->overlay->pitches[i];
						lines[i] = i==0 ? h : h/2;
					}
					LOG_INFO( "[CVlcPlayer %x] Created YUVOverlay for chroma %s[%d X %d][%d planes]", pPlayer, chroma, w, h, pPlayer->planes);
				}else
					LOG_ERROR( "[CVlcPlayer %x] YUVOverlay not created for chroma %s[%d X %d][%d planes]", pPlayer, chroma, w, h, pPlayer->planes);
			}



			pPlayer->chroma = std::string(chroma);
			SDL_UnlockMutex(pPlayer->mutex);
		}else{
			LOG_DEBUG( "[CVlcPlayer %x] error on SDL_LockMutex", pPlayer);
			return 0;
		}


	}

	else if((strcmp(chroma, VLC_CODEC_RGB32) == 0) || 
			(strcmp(chroma, VLC_CODEC_RGB16) == 0) || 
			(strcmp(chroma, VLC_CODEC_YUYV) == 0) || 
			(strcmp(chroma, VLC_CODEC_YUY2) == 0) || 
			(strcmp(chroma, VLC_CODEC_UYVY) == 0))
	{
		if(SDL_LockMutex(pPlayer->mutex) == 0){
			if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
				pPlayer->displayRect.y = -(g_config.height * g_config.zoom_y) / g_config.zoom_h;
				pPlayer->displayRect.x = -(g_config.width * g_config.zoom_x) / g_config.zoom_w;
				pPlayer->displayRect.w = (g_config.width * 100.0) / g_config.zoom_w;
				pPlayer->displayRect.h = (g_config.height * 100.0) / g_config.zoom_h;
			}else{
				pPlayer->displayRect.y = -g_config.magnify_row * g_config.height;
				pPlayer->displayRect.x = -g_config.magnify_col * g_config.width;
				pPlayer->displayRect.w = g_config.width * g_config.magnify_cols;
				pPlayer->displayRect.h = g_config.height * g_config.magnify_rows;
			}
			LOG_DEBUG( "[CVlcPlayer %x] VideoFormat callback: displayRect [pos: x=%d, y=%d][size: %d x %d] ", pPlayer, pPlayer->displayRect.x, pPlayer->displayRect.y, pPlayer->displayRect.w, pPlayer->displayRect.h);

			if(pPlayer->packed_surf != NULL){
				LOG_WARNING( "[CVlcPlayer %x] VideoFormat callback: cambio di formato per chroma %s  da [%d X %d] a [%d X %d]", pPlayer, chroma, pPlayer->packed_surf->w, pPlayer->packed_surf->h, w, h);
				SDL_FreeSurface(pPlayer->packed_surf);
				pPlayer->packed_surf=NULL;
				LOG_INFO( "[CVlcPlayer %x] cleaned RGBSurface for packed data", pPlayer);
			}

			if(strcmp(chroma, VLC_CODEC_RGB16) == 0){
				g_ctx.rmask = 0xf800;
				g_ctx.gmask = 0x07e0;
				g_ctx.bmask = 0x001f;
				g_ctx.amask = 0;
				pPlayer->packed_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 16, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
				pitches[0] = w * 2;
			}else if((strcmp(chroma, VLC_CODEC_YUY2) == 0) || (strcmp(chroma, VLC_CODEC_YUYV) == 0)){
				//YUY2 e YUYV sono sinonimi
				pPlayer->packed_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 16, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
				pitches[0] = w * 2;
			}else if(strcmp(chroma, VLC_CODEC_UYVY) == 0){
				pPlayer->packed_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 16, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
				pitches[0] = w * 2;
			}else{
				pPlayer->packed_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
				pitches[0] = w * 4;
			}
			LOG_INFO(  "[CVlcPlayer %x] Created RGBSurface for chroma %s [%d x %d][%d BitsPerPixel][%d BytesPerPixel][%d pitch][%d alpha][pix[0]=0x%05x][pix[0]=0x%05x]]", pPlayer, chroma, w, h, pPlayer->packed_surf->format->BitsPerPixel, pPlayer->packed_surf->format->BytesPerPixel, pPlayer->packed_surf->pitch, pPlayer->packed_surf->format->alpha, &pPlayer->packed_surf->pixels);

			lines[0] = h;
			planes = 1;
			pPlayer->chroma = std::string(chroma);


			SDL_UnlockMutex(pPlayer->mutex);
		}else{
			LOG_DEBUG( "[CVlcPlayer %x] error on SDL_LockMutex", pPlayer);
			return 0;
		}
	}
/*
	else if((strcmp(chroma, VLC_CODEC_DX11) == 0) || 
			(strcmp(chroma, VLC_CODEC_DXA9) == 0))
	{
		LOG_ERROR(  "[CVlcPlayer %x] Chroma %s NOT supported: forcing %s..", pPlayer, chroma, VLC_CODEC_RGB32);
		SDL_LockMutex(pPlayer->mutex);
		strcpy(chroma, VLC_CODEC_RGB32);

		pPlayer->packed_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
		LOG_DEBUG(  "[CVlcPlayer %x] Created RGBSurface [%d x %d][%d BitsPerPixel][%d BytesPerPixel][%d pitch][%d alpha]", pPlayer, w, h, pPlayer->packed_surf->format->BitsPerPixel, pPlayer->packed_surf->format->BytesPerPixel, pPlayer->packed_surf->pitch, pPlayer->packed_surf->format->alpha);

		pitches[0] = w * 4;
		lines[0] = h;
		planes = 1;
		pPlayer->chroma = std::string(chroma);

		SDL_UnlockMutex(pPlayer->mutex);
	}
	else if((strcmp(chroma, VLC_CODEC_NV12) == 0) ||
		    (strcmp(chroma, VLC_CODEC_DX11) == 0) || 
			(strcmp(chroma, VLC_CODEC_DXA9) == 0))
	{
		//I420 or J420 or YV12: planar 4:2:0, order YUV
		if(SDL_LockMutex(pPlayer->mutex) == 0){

			if((strcmp(chroma, VLC_CODEC_DX11) == 0) || 
				(strcmp(chroma, VLC_CODEC_DXA9) == 0))
			{
				LOG_ERROR(  "[CVlcPlayer %x] Chroma %s NOT supported: forcing %s..", pPlayer, chroma, VLC_CODEC_NV12);
				strcpy(chroma, VLC_CODEC_NV12);
			}

			if(g_config.bHWaccel){
				if(pPlayer->planar_buffer != NULL){
					LOG_WARNING( "[CVlcPlayer %x] VideoFormat callback: cambio di formato per chroma %s  da [%d X %d] a [%d X %d]", pPlayer, chroma, pPlayer->planar_buffer->w[0], pPlayer->planar_buffer->h[0], w, h);
					if(pPlayer->planar_buffer->pixels[1])
						free(pPlayer->planar_buffer->pixels[1]);
					if(pPlayer->planar_buffer->pixels[0])
						free(pPlayer->planar_buffer->pixels[0]);
					free(pPlayer->planar_buffer);
					pPlayer->planar_buffer=NULL;
					LOG_INFO( "[CVlcPlayer %x] cleaned PlanarFrameBuffer", pPlayer);
				}
				pPlayer->planar_buffer = new PlanarFrameBuffer;
				for(int i=0; i<2; i++)
				{
					pPlayer->planar_buffer->w[i] = w;
					pPlayer->planar_buffer->h[i] = h;
					pPlayer->planar_buffer->pitch[i] = w;
					pPlayer->planar_buffer->lines[i] = h;
					pPlayer->planar_buffer->pixels[i] = (Uint8*) malloc( pPlayer->planar_buffer->pitch[i] * pPlayer->planar_buffer->h[i] ); 
					memset(pPlayer->planar_buffer->pixels[i], 0x00, sizeof(pPlayer->planar_buffer->pixels[i]));
					pitches[i]=pPlayer->planar_buffer->pitch[i];
					lines[i]=pPlayer->planar_buffer->lines[i];
				}
				planes = 2;
				pPlayer->planes=planes;
				LOG_INFO( "[CVlcPlayer %x] Created PlanarFrameBuffer for chroma %s[%d X %d][%d planes][pitch(0)=%d][pitch(1)=%d]", pPlayer, chroma, w, h, pPlayer->planes, pPlayer->planar_buffer->pitch[0], pPlayer->planar_buffer->pitch[1]);

			}
			else{
				// **************   lo YUVOverlay NON va bene per la gestione normale: il blit della label sopra l'overlay blinka  **********************
				// **************   lo usiamo solo in configurazione videowall con magnificazione (senza label)  **********************
				// bisogna usare la superfice RV32
				//		*width=g_config.width * g_config.magnify_cols;
				//		*height=g_config.height * g_config.magnify_rows

				if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
					pPlayer->displayRect.y = -(g_config.height * g_config.zoom_y) / g_config.zoom_h;
					pPlayer->displayRect.x = -(g_config.width * g_config.zoom_x) / g_config.zoom_w;
					pPlayer->displayRect.w = (g_config.width * 100.0) / g_config.zoom_w;
					pPlayer->displayRect.h = (g_config.height * 100.0) / g_config.zoom_h;
				}else{
					pPlayer->displayRect.y = -g_config.magnify_row * g_config.height;
					pPlayer->displayRect.x = -g_config.magnify_col * g_config.width;
					pPlayer->displayRect.w = g_config.width * g_config.magnify_cols;
					pPlayer->displayRect.h = g_config.height * g_config.magnify_rows;
				}
				LOG_DEBUG( "[CVlcPlayer %x] VideoFormat callback: displayRect [pos: x=%d, y=%d][size: %d x %d] ", pPlayer, pPlayer->displayRect.x, pPlayer->displayRect.y, pPlayer->displayRect.w, pPlayer->displayRect.h);

				pPlayer->overlay = SDL_CreateYUVOverlay(w, h, SDL_IYUV_OVERLAY, g_pScreen);
				planes = 3;
				pPlayer->planes=planes;
				if(pPlayer->overlay){
					for(int i=0; i<3; i++)
					{
						pitches[i]=pPlayer->overlay->pitches[i];
						lines[i] = i==0 ? h : h/2;
					}
					LOG_INFO( "[CVlcPlayer %x] Created YUVOverlay for chroma %s[%d X %d][%d planes]", pPlayer, chroma, w, h, pPlayer->planes);
				}else
					LOG_ERROR( "[CVlcPlayer %x] YUVOverlay not created for chroma %s[%d X %d][%d planes]", pPlayer, chroma, w, h, pPlayer->planes);
			}



			pPlayer->chroma = std::string(chroma);
			SDL_UnlockMutex(pPlayer->mutex);
		}else{
			LOG_DEBUG( "[CVlcPlayer %x] error on SDL_LockMutex", pPlayer);
			return 0;
		}

	}
*/
	else //chroma not supported
	{
		LOG_ERROR(  "[CVlcPlayer %x] Chroma %s NOT supported: forcing %s..", pPlayer, chroma, VLC_CODEC_RGB32);
		SDL_LockMutex(pPlayer->mutex);
		strcpy(chroma, VLC_CODEC_RGB32);

		pPlayer->packed_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
		LOG_DEBUG(  "[CVlcPlayer %x] Created RGBSurface [%d x %d][%d BitsPerPixel][%d BytesPerPixel][%d pitch][%d alpha]", pPlayer, w, h, pPlayer->packed_surf->format->BitsPerPixel, pPlayer->packed_surf->format->BytesPerPixel, pPlayer->packed_surf->pitch, pPlayer->packed_surf->format->alpha);

		pitches[0] = w * 4;
		lines[0] = h;
		planes = 1;
		pPlayer->chroma = std::string(chroma);

		SDL_UnlockMutex(pPlayer->mutex);
	}

	LOG_INFO( "[CVlcPlayer %x] exit from VideoFormat callback [%d planes][%d pitch][%d lines]", pPlayer, planes, pitches[0], lines[0]);

    return planes; /* number of planes */
//    return 0; /* failure */

}

void CVlcPlayer::VideoCleanupCallback(void *opaque)
{
	CVlcPlayer *pPlayer = static_cast<CVlcPlayer *>(opaque);
	if(!pPlayer){
		LOG_ERROR( "[CVlcPlayer] VideoCleanup none opaque data");
		return;
	}
   SDL_LockMutex(pPlayer->mutex);
	LOG_WARNING( "[CVlcPlayer %x] VideoCleanup callback: richiesta di cleaning delle risorse", pPlayer);
	if(pPlayer->planar_buffer){
		if(pPlayer->planar_buffer->pixels[2])
			free(pPlayer->planar_buffer->pixels[2]);
		if(pPlayer->planar_buffer->pixels[1])
			free(pPlayer->planar_buffer->pixels[1]);
		if(pPlayer->planar_buffer->pixels[0])
			free(pPlayer->planar_buffer->pixels[0]);
		free(pPlayer->planar_buffer);
		pPlayer->planar_buffer=NULL;
		LOG_WARNING( "[CVlcPlayer %x] cleaned PlanarFrameBuffer", pPlayer);
	}
	if(pPlayer->packed_surf){
		SDL_FreeSurface(pPlayer->packed_surf);
		pPlayer->packed_surf=NULL;
		LOG_WARNING( "[CVlcPlayer %x] cleaned RGBSurface for packed data", pPlayer);
	}
	

    SDL_UnlockMutex(pPlayer->mutex);

  	

   return;
}




void CVlcPlayer::HandleEvents(const struct libvlc_event_t * evt, void * pUserData)
{    
	CVlcPlayer *pPlayer = (CVlcPlayer*) pUserData;
	if(!pPlayer){
		LOG_ERROR( "[CVlcPlayer] HandleEvents none opaque data");
		return;
	}

        
    switch(evt->type)
    {
    case libvlc_MediaMetaChanged:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaMetaChanged", pPlayer);
		break;
    case libvlc_MediaSubItemAdded:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaSubItemAdded", pPlayer);
		break;
    case libvlc_MediaDurationChanged:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaDurationChanged", pPlayer);
		break;
    case libvlc_MediaFreed:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaFreed", pPlayer);
		break;
    case libvlc_MediaStateChanged:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaStateChanged", pPlayer);
		break;
	case libvlc_MediaPlayerMediaChanged:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaPlayerMediaChanged", pPlayer);
		break;
    case libvlc_MediaPlayerNothingSpecial:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaPlayerNothingSpecial", pPlayer);
		break;
    case libvlc_MediaPlayerOpening:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaPlayerOpening", pPlayer);
		break;
    case libvlc_MediaPlayerBuffering:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaPlayerBuffering", pPlayer);
		break;
    case libvlc_MediaPlayerPlaying:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaPlayerPlaying", pPlayer);
		pPlayer->OnPlaying();
		break;
    case libvlc_MediaPlayerPaused:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaPlayerPaused", pPlayer);
		break;
    case libvlc_MediaPlayerStopped:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaPlayerStopped", pPlayer);
		if(pPlayer->bIsStarted)
			pPlayer->OnStopped();
		break;
    case libvlc_MediaPlayerForward:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaPlayerForward", pPlayer);
		break;
    case libvlc_MediaPlayerBackward:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaPlayerBackward", pPlayer);
		break;
    case libvlc_MediaPlayerEndReached:
        LOG_ERROR( "[CVlcPlayer %x] libvlc_MediaPlayerEndReached", pPlayer);
		if(pPlayer->bIsStarted)
			pPlayer->OnStopped();
		break;
    case libvlc_MediaPlayerEncounteredError:
        LOG_ERROR( "[CVlcPlayer %x] libvlc_MediaPlayerEncounteredError", pPlayer);
		if(pPlayer->bIsStarted)
			pPlayer->OnStopped();
		break;
    case libvlc_MediaPlayerTimeChanged:
        LOG_INFO( "[CVlcPlayer %x] libvlc_MediaPlayerTimeChanged", pPlayer);
        break;
    }

}







void CVlcPlayer::InitVmem(libvlc_instance_t * pLibvlc)
{
    LOG_INFO( "[CVlcPlayer %x] Init", this);
	if(g_config.bIsSplash)
		return;
	if(!pLibvlc)
		return;

	mutex = SDL_CreateMutex();

	m_pMediaPlayer = libvlc_media_player_new(pLibvlc);

	// Create an event manager for the player for handling Playing and Stopped events
	m_pEvtManager = libvlc_media_player_event_manager(m_pMediaPlayer);
	libvlc_event_attach(m_pEvtManager,        
							libvlc_MediaPlayerPlaying,
							&HandleEvents,
							this/*void *user_data*/);
	libvlc_event_attach(m_pEvtManager,        
							libvlc_MediaPlayerStopped,
							&HandleEvents,
							this/*void *user_data*/);
	libvlc_event_attach(m_pEvtManager,        
							libvlc_MediaPlayerEndReached,
							&HandleEvents,
							this/*void *user_data*/);
	libvlc_event_attach(m_pEvtManager,        
							libvlc_MediaPlayerEncounteredError,
							&HandleEvents,
							this/*void *user_data*/);
	libvlc_event_attach(m_pEvtManager,        
							libvlc_MediaPlayerMediaChanged,
							&HandleEvents,
							this/*void *user_data*/);


	libvlc_video_set_callbacks(m_pMediaPlayer, LockCallback, UnlockCallback, DisplayCallback, this);

	//solo dalla versione 2.0.0 in avanti
	libvlc_video_set_format_callbacks(m_pMediaPlayer, VideoFormatCallback, VideoCleanupCallback);


	if(g_config.bIsPlaylist)
	{
		m_pMediaListPlayer = libvlc_media_list_player_new(pLibvlc);
		libvlc_media_list_player_set_media_player(m_pMediaListPlayer, m_pMediaPlayer);
	}

}


void CVlcPlayer::InitWnd(libvlc_instance_t * pLibvlc, void* pHwnd)
{
    LOG_INFO( "[CVlcPlayer %x] InitWnd", this);
	if(g_config.bIsSplash)
		return;
	if(!pLibvlc)
		return;

	mutex = SDL_CreateMutex();

	m_pMediaPlayer = libvlc_media_player_new(pLibvlc);

	// Create an event manager for the player for handling Playing and Stopped events
	m_pEvtManager = libvlc_media_player_event_manager(m_pMediaPlayer);
	libvlc_event_attach(m_pEvtManager,        
							libvlc_MediaPlayerPlaying,
							&HandleEvents,
							this/*void *user_data*/);
	libvlc_event_attach(m_pEvtManager,        
							libvlc_MediaPlayerStopped,
							&HandleEvents,
							this/*void *user_data*/);
	libvlc_event_attach(m_pEvtManager,        
							libvlc_MediaPlayerEndReached,
							&HandleEvents,
							this/*void *user_data*/);
	libvlc_event_attach(m_pEvtManager,        
							libvlc_MediaPlayerEncounteredError,
							&HandleEvents,
							this/*void *user_data*/);
	libvlc_event_attach(m_pEvtManager,        
							libvlc_MediaPlayerMediaChanged,
							&HandleEvents,
							this/*void *user_data*/);

	libvlc_media_player_set_hwnd(m_pMediaPlayer, pHwnd);


	if(g_config.bIsPlaylist)
	{
		m_pMediaListPlayer = libvlc_media_list_player_new(pLibvlc);
		libvlc_media_list_player_set_media_player(m_pMediaListPlayer, m_pMediaPlayer);
	}

}


void CVlcPlayer::OnStopped()
{
	LOG_INFO( "[CVlcPlayer %x] OnStopped", this);
	chroma="";
	if(!g_bExit){
		if(m_bIsFile){
			LOG_INFO( "[CVlcPlayer %x] EOF..", this);
			m_bEOF = true;
		}else if(!bRestartVlc){
			LOG_INFO( "[CVlcPlayer %x] Checking State..", this);
			CheckState();
		}
	}
}
void CVlcPlayer::OnPlaying()
{
	LOG_INFO( "[CVlcPlayer %x] OnPlaying", this);
	bRestartVlc = false;
	bCheckVlcState = true;
	timeCheckVlcState = time(NULL);
	timeLastDecodedFrame = time(NULL);
	if(g_config.bIsPlaylist){
		if(m_pMediaPlayer)
		{
			libvlc_media_t *pMedia = libvlc_media_player_get_media(m_pMediaPlayer);
			if(pMedia){
				libvlc_media_parse(pMedia);
				char *str = 0;
				str = libvlc_media_get_meta(pMedia, libvlc_meta_URL);
				LOG_INFO( "[CVlcPlayer %x] OnPlaying - C_Tel= %s", this, str );
				if((str!=NULL)&&(strlen(str) > 0))
					this->SetCTel(std::string(str));
				else
					this->SetCTel(std::string(""));
				str = libvlc_media_get_meta(pMedia, libvlc_meta_Description);
				LOG_INFO( "[CVlcPlayer %x] OnPlaying - Description= %s", this, str );
				if((str!=NULL)&&(strlen(str) > 0)){
					g_config.label1 = std::string(str);
					this->SetLabel(std::string(str));
				}else{
					g_config.label1 = "";
					this->SetLabel(std::string(""));
				}
				g_ctx.label_changed = true;

/*
				str = libvlc_media_get_meta(pMedia, libvlc_meta_URL);
				LOG_INFO( "[CVlcPlayer %x] OnPlaying - URL= %s", this, str );
				str = libvlc_media_get_meta(pMedia, libvlc_meta_Publisher);
				LOG_INFO( "[CVlcPlayer %x] OnPlaying - Publisher= %s", this, str );
				str = libvlc_media_get_meta(pMedia, libvlc_meta_ArtworkURL);
				LOG_INFO( "[CVlcPlayer %x] OnPlaying - ArtworkURL= %s", this, str );
				str = libvlc_media_get_meta(pMedia, libvlc_meta_EncodedBy);
				LOG_INFO( "[CVlcPlayer %x] OnPlaying - EncodedBy= %s", this, str );
				str = libvlc_media_get_meta(pMedia, libvlc_meta_Setting);
				LOG_INFO( "[CVlcPlayer %x] OnPlaying - Setting= %s", this, str );
				str = libvlc_media_get_meta(pMedia, libvlc_meta_TrackID);
				LOG_INFO( "[CVlcPlayer %x] OnPlaying - TrackID= %s", this, str );
				str = libvlc_media_get_meta(pMedia, libvlc_meta_TrackNumber);
				LOG_INFO( "[CVlcPlayer %x] OnPlaying - TrackNumber= %s", this, str );
*/
/*
				str = libvlc_media_get_meta(media, libvlc_meta_Artist);
				str = libvlc_media_get_meta(media, libvlc_meta_Genre);
				str = libvlc_media_get_meta(media, libvlc_meta_Copyright);
				str = libvlc_media_get_meta(media, libvlc_meta_Album);
				str = libvlc_media_get_meta(media, libvlc_meta_TrackNumber);
				str = libvlc_media_get_meta(media, libvlc_meta_Description);
				str = libvlc_media_get_meta(media, libvlc_meta_Rating);
				str = libvlc_media_get_meta(media, libvlc_meta_Date);
				str = libvlc_media_get_meta(media, libvlc_meta_Setting);
				str = libvlc_media_get_meta(media, libvlc_meta_URL);
				str = libvlc_media_get_meta(media, libvlc_meta_Language);
				str = libvlc_media_get_meta(media, libvlc_meta_NowPlaying);
				str = libvlc_media_get_meta(media, libvlc_meta_Publisher);
				str = libvlc_media_get_meta(media, libvlc_meta_EncodedBy);
				str = libvlc_media_get_meta(media, libvlc_meta_ArtworkURL);
				str = libvlc_media_get_meta(media, libvlc_meta_TrackID);
*/

				//typedef enum libvlc_meta_t {
				//    libvlc_meta_Title,
				//    libvlc_meta_Artist,
				//    libvlc_meta_Genre,
				//    libvlc_meta_Copyright,
				//    libvlc_meta_Album,
				//    libvlc_meta_TrackNumber,
				//    libvlc_meta_Description,
				//    libvlc_meta_Rating,
				//    libvlc_meta_Date,
				//    libvlc_meta_Setting,
				//    libvlc_meta_URL,
				//    libvlc_meta_Language,
				//    libvlc_meta_NowPlaying,
				//    libvlc_meta_Publisher,
				//    libvlc_meta_EncodedBy,
				//    libvlc_meta_ArtworkURL,
				//    libvlc_meta_TrackID
				//    /* Add new meta types HERE */
				//} libvlc_meta_t;
				libvlc_media_release(pMedia);

			}
		}
	}
}

void CVlcPlayer::CheckState()
{
	timeCheckVlcState = time(NULL);
	LOG_TRACE( "CheckState");
//	if(m_pMediaPlayer){
	if((m_pMediaPlayer)&&(bIsStarted)){
		int state = libvlc_media_player_get_state (m_pMediaPlayer);
		iVlcPlayerState=state;
		switch(state)
		{
			case libvlc_NothingSpecial:
				//non si fa niente
				LOG_INFO( "[CVlcPlayer %x] CheckState: libvlc_NothingSpecial", this);
				break;
			case libvlc_Opening:
				//non si fa niente
				LOG_INFO( "[CVlcPlayer %x] CheckState: libvlc_Opening", this);
				break;
			case libvlc_Buffering:
				//non si fa niente
				LOG_INFO( "[CVlcPlayer %x] CheckState: libvlc_Buffering", this);
				break;
			case libvlc_Playing:
				//non si fa niente
				if(iVlcPlayerState!=state)
					LOG_INFO( "[CVlcPlayer %x] CheckState: libvlc_Playing", this);
				break;
			case libvlc_Paused:
				LOG_INFO( "[CVlcPlayer %x] CheckState: libvlc_Paused", this);
				//non si fa niente
				//se il flusso riprende si riallinea da solo
				break;
			case libvlc_Stopped:
				LOG_INFO( "[CVlcPlayer %x] CheckState: libvlc_Stopped", this);
			case libvlc_Ended:
				LOG_INFO( "[CVlcPlayer %x] CheckState: libvlc_Ended", this);
			case libvlc_Error:
				//si tenta di riavviare il play
				//si ferma il timer di check dello stato
				bCheckVlcState = false;
				if(bIsStarted){
					if(m_bIsFile)
						m_bEOF = true;

					//si avvia il timer di restart del flusso
					bRestartVlc = true;
					//si allinea il timer di restart del flusso
					timeRestartVlc = time(NULL);
					LOG_INFO( "[CVlcPlayer %x] CheckState: stream morto, si tenta di riavviare", this);
				}
				break;
			default:
				break;
		}
	}
}

const char* CVlcPlayer::GetStatus()
{
	time_t now = time(NULL);
	switch(iVlcPlayerState)
	{
		case libvlc_NothingSpecial:
			return "inactive";
		case libvlc_Opening:
			//se il flusso resta in opening verra' riavviato dal manager
			LOG_INFO( "[CVlcPlayer %x] libvlc_Opening: malfunction", this);
			return "malfunction";
		case libvlc_Buffering:
			LOG_INFO( "[CVlcPlayer %x] libvlc_Buffering: malfunction", this);
			return "malfunction";
		case libvlc_Playing:
			if(m_bUseVlcStats){
				if((nCountMalfunctions > nMaxMalfunctions) || (now - timeLastDecodedFrame > 15) )
					return "malfunction";
			}
			return "active";
		case libvlc_Paused:
			return "paused";
		case libvlc_Stopped:
			LOG_INFO( "[CVlcPlayer %x] libvlc_Stopped: malfunction", this);
			return "malfunction";
		case libvlc_Ended:
			LOG_INFO( "[CVlcPlayer %x] libvlc_Ended: malfunction", this);
			return "malfunction";
		case libvlc_Error:
			LOG_INFO( "[CVlcPlayer %x] libvlc_Error: malfunction", this);
			return "malfunction";
		default:
			return "malfunction";
	}
}

void CVlcPlayer::CheckStateByStats()
{
	if((!m_pMediaPlayer)|| (!m_pMedia) || (!m_pMediaStats) || (!bIsStarted))
		return;

	unsigned int width=0;
	unsigned int height=0;
	libvlc_video_get_size(m_pMediaPlayer, 0, &width, &height);

	time_t now = time(NULL);
	timeCheckVlcStatistics = now;
	if(libvlc_media_get_stats(m_pMedia, m_pMediaStats )){
		if( m_pMediaStats->i_decoded_video > iDecodedFrames ){
			LOG_DEBUG( "[CVlcPlayer %x] libvlc_media_get_stats: [size %d x %d][decoded video: %ld][displayed pictures: %ld][demux bitrate: %f kb/s]", this, width, height, m_pMediaStats->i_decoded_video, 
																				m_pMediaStats->i_displayed_pictures,
																				m_pMediaStats->f_demux_bitrate * 1000 * 8);
			iDecodedFrames = m_pMediaStats->i_decoded_video;
			timeLastDecodedFrame = now;

			if((timeLastMalfunction > 0)&&((now - timeLastMalfunction) > 60 )){
				//se e' trascorso abbastanza tempo (60 sec.) dall'ultimo malfunction resetto il contatore
				LOG_INFO( "[CVlcPlayer %x] Reset del contatore di 'malfunction' (%d) dopo %d secondi di attivita'", this, nCountMalfunctions, (now - timeLastMalfunction));
				nCountMalfunctions=0;
				timeLastMalfunction=0;
			}
		}else{
			LOG_INFO( "[CVlcPlayer %x] CheckStateByStats: nessun nuovo frame decodificato: [size %d x %d][decoded video: %ld (prima: %ld)][displayed pictures: %ld][demux bitrate: %f kb/s]", this, width, height, m_pMediaStats->i_decoded_video, iDecodedFrames,
																				m_pMediaStats->i_displayed_pictures,
																				m_pMediaStats->f_demux_bitrate * 1000 * 8);
			nCountMalfunctions++;
			if (nCountMalfunctions <= nMaxMalfunctions){
				timeLastMalfunction = now;
			}
		}

	}else{
		LOG_INFO( "[CVlcPlayer %x] CheckStateByStats: libvlc_media_get_stats fallito", this);
	}
}

void CVlcPlayer::ReleaseMedia()
{
 	LOG_DEBUG( "[CVlcPlayer %x] ReleaseMedia", this);
	if(m_pMedia)
	{
		libvlc_media_release (m_pMedia);
	 	LOG_DEBUG( "[CVlcPlayer %x] media released", this);
		m_pMedia=NULL;
	}
	if(m_pMediaStats){
		delete (m_pMediaStats);
	 	LOG_DEBUG( "[CVlcPlayer %x] media stats deleted", this);
		m_pMediaStats=NULL;
	}
}

void CVlcPlayer::StopMedia()
{
 	LOG_DEBUG( "[CVlcPlayer %x] StopMedia", this);
	bIsStarted=false;
	chroma="";
	if(m_pMediaPlayer){
		libvlc_media_player_stop(m_pMediaPlayer);
	 	LOG_DEBUG( "[CVlcPlayer %x] media player stopped", this);
	}
	ReleaseMedia();
}

void CVlcPlayer::RestartMedia()
{
 	LOG_DEBUG( "[CVlcPlayer %x] RestartMedia", this);
	timeRestartVlc = time(NULL);
	ReleaseMedia();
	StartMedia();
}

void CVlcPlayer::StartTunnel()
{
	if (m_tunnel_url.empty()){
		return ;
	}
	LOG_INFO( "[CVlcPlayer %x] startRtspTunnelStream [%s]", this, m_tunnel_url.c_str());
	std::string sXMLrisposta = OpenUrlGet(m_tunnel_url, 2);
	if (sXMLrisposta.empty()){
		return ;
	}

	LOG_PARANOIC( "[CVlcPlayer %x] Ricevuto XML\n%s\n", this, sXMLrisposta.c_str());
	return;
}

void CVlcPlayer::StartMedia()
{
 	LOG_INFO( "[CVlcPlayer %x] StartMedia", this);

	if(g_config.bIsSplash)
		return;

	if(!m_pMediaPlayer)
		return;
	if(!m_tunnel_url.empty())
		StartTunnel();
	if(m_bIsPlaylist)
		StartPlaylist();
	else if(g_config.codec == CODEC_GENERIC_FILE)
		StartFile();
	else{
		if(m_bUseVlcStats)
			m_pMediaStats = new libvlc_media_stats_t;
		timeLastDecodedFrame = time(NULL);
		iDecodedFrames=0;

		if(m_bIsFile)
			m_pMedia = libvlc_media_new_path(g_pLibvlc, m_url.c_str());
		else
			m_pMedia = libvlc_media_new_location(g_pLibvlc, m_url.c_str()); //VLC 2.2.6
		LOG_INFO( "[CVlcPlayer %x] created libvlc_media [%s]", this, m_url.c_str());

		libvlc_media_player_set_media (m_pMediaPlayer, m_pMedia);

		if(g_config.bLowLatency)//per minimizzare la latenza
			AddOption("network-caching=200");

		//--rtsp-tcp
		if(g_config.useTcp)
			AddOption("rtsp-tcp");

		//--loop
		if(m_bIsFile){
//			AddOption("repeat");
			AddOption("loop");
//			AddOption("playlist-enqueue");
		}



		//--hw-accel
		if(g_config.bHWaccel){
/*
			if(!m_bIsRolling){
				AddOption("avcodec-hw=any");
				AddOption("ffmpeg-hw");
//				AddOption("vmem-chroma=YV12");
			}
*/
//				AddOption("avcodec-hw=any"); PROBLEMI CON I FLUSSI TGN
//				AddOption("ffmpeg-hw"); PROBLEMI CON I FLUSSI TGN
//				AddOption("vmem-chroma=I420");
//				AddOption("vmem-chroma=YV12");

//			AddOption("avcodec-hw=none");
//			AddOption("avcodec-hw=d3d11va");
//			AddOption("avcodec-hw=dxva");
//			AddOption("avcodec-hw=dxva2");
//			AddOption("vmem-chroma=RV32");
//			AddOption("ffmpeg-threads=4");
//			AddOption("ffmpeg-skiploopfilter=2");

	//		AddOption("ffmpeg-lowres=2");
	//		AddOption("ffmpeg-fast");

//			AddOption("vmem-width=1920");
//			AddOption("vmem-height=1080");
//			AddOption("vmem-chroma=NV12");
		}else{
//			AddOption("ffmpeg-hw");
//			AddOption("clock-synchro=1");
//			AddOption("rate=25");

//				AddOption("avcodec-hw=any");
//				AddOption("ffmpeg-hw");
		}



		LOG_INFO( "[CVlcPlayer %x] created libvlc_media_player", this);
		libvlc_media_player_play(m_pMediaPlayer);
		LOG_INFO( "[CVlcPlayer %x] libvlc_media_player started", this);	
		bIsStarted=true;
		m_bEOF=false;
	}

/*
	else if( (g_config.codec == CODEC_MPEG4_RTSP) ||
		(g_config.codec == CODEC_H264_RTSP) ||
		(g_config.codec == CODEC_GENERIC_RTSP))
		StartRtspUrl();
	else if(g_config.codec == CODEC_UDP_MULTICAST)
		StartUdpMulticast();
	else if(g_config.codec == CODEC_RTP_MULTICAST)
		StartRtpMulticast();
	else if(g_config.codec == CODEC_MJPEG_RTSP)
		StartMjpegRtspUrl();
*/


/*
	else if(g_config.codec == CODEC_JPEG_URL)
		VLC_StartJpegUrl();
	else if(g_config.codec == CODEC_CGI_URL)
		VLC_StartCgiUrl();
*/
}

void CVlcPlayer::TakeSnapshot()
{
	if(g_config.screenshot == "")
		return;

	time_t entry = time(NULL);
	if (entry - g_timeSaveScreenshot <= g_config.screenshotFreq)
		return;

	LOG_DEBUG( "[CVlcPlayer %x] TakeSnapshot..", this);
	if(m_pMediaPlayer){
		if(libvlc_video_take_snapshot(m_pMediaPlayer, 0, g_config.screenshot.c_str(), g_config.width, 0) == 0)
 			LOG_TRACE( "[CVlcPlayer %x] snapshot taked from video", this);
	}

	g_timeSaveScreenshot = time(NULL);
	LOG_DEBUG( "[CVlcPlayer %x] TakeSnapshot [%s] duration: %ld millis", this, g_config.screenshot.c_str(), g_timeSaveScreenshot - entry);

}

void CVlcPlayer::StartPlaylist()
{
 	LOG_INFO( "[CVlcPlayer %x] StartPlaylist", this);
	if((!g_pLibvlc) || (!m_pMediaListPlayer)|| (g_config.sRtspUrl.empty()))
		return;

	m_bUseVlcStats = false;
	m_pMediaStats = NULL;
//	g_pMediaStats = new libvlc_media_stats_t;
	timeLastDecodedFrame = time(NULL);
	iDecodedFrames=0;

	if(!m_pMediaList){
		m_pMediaList = libvlc_media_list_new(g_pLibvlc);
		libvlc_media_list_player_set_media_list(m_pMediaListPlayer, m_pMediaList);
	}


//	g_pMedia = libvlc_media_new_path(g_pLibvlc, g_config.sRtspUrl.c_str());
	m_pMedia = libvlc_media_new_location(g_pLibvlc, g_config.sRtspUrl.c_str()); //VLC 2.2.6
	LOG_INFO( "[CVlcPlayer %x] created libvlc_media [%s]", this, g_config.sRtspUrl.c_str());

	libvlc_media_player_set_media (m_pMediaPlayer, m_pMedia);

	if(g_config.bLowLatency){//per minimizzare la latenza
		AddOption("network-caching=200");
	}

	//--rtsp-tcp
	if(g_config.useTcp)
		AddOption("rtsp-tcp");

	//--hw-accel
	if(g_config.bHWaccel){
//		VLC_AddOption("avcodec-hw=dxva2");
//		AddOption("ffmpeg-hw");
	}

    libvlc_media_list_lock(m_pMediaList);
    libvlc_media_list_add_media(m_pMediaList, m_pMedia);
    libvlc_media_list_unlock(m_pMediaList);

	libvlc_media_release(m_pMedia);
	m_pMedia = NULL;

	libvlc_media_list_player_set_playback_mode(m_pMediaListPlayer, libvlc_playback_mode_loop);


	libvlc_media_list_player_play(m_pMediaListPlayer);
	LOG_INFO( "[CVlcPlayer %x] libvlc_media_list_player started", this);
	bIsStarted=true;
	m_bEOF=false;
}


void CVlcPlayer::StartRtspUrl()
{
 	LOG_INFO( "[CVlcPlayer %x] startRtspUrl", this);
	if((!g_pLibvlc) ||(!m_pMediaPlayer)|| (g_config.sRtspUrl.empty()))
		return;

	m_bUseVlcStats = true;
	m_pMediaStats = new libvlc_media_stats_t;
	timeLastDecodedFrame = time(NULL);
	iDecodedFrames=0;

//	g_pMedia = libvlc_media_new_path(g_pLibvlc, g_config.sRtspUrl.c_str());
	m_pMedia = libvlc_media_new_location(g_pLibvlc, g_config.sRtspUrl.c_str()); //VLC 2.2.6
	LOG_INFO( "[CVlcPlayer %x] created libvlc_media [%s]", this, g_config.sRtspUrl.c_str());

	libvlc_media_player_set_media (m_pMediaPlayer, m_pMedia);

	if(g_config.bLowLatency){//per minimizzare la latenza
		AddOption("network-caching=200");
	}

	//--rtsp-tcp
	if(g_config.useTcp)
		AddOption("rtsp-tcp");

	//--hw-accel
	if(g_config.bHWaccel){
//		AddOption("ffmpeg-hw"); PROBLEMI CON I FLUSSI TGN
//		VLC_AddOption("avcodec-hw=dxva2");
//		AddOption("ffmpeg-threads=10");
//		AddOption("ffmpeg-lowres=2");
//		AddOption("ffmpeg-fast");
//		AddOption("ffmpeg-skiploopfilter=2");
	}

	LOG_INFO( "[CVlcPlayer %x] created libvlc_media_player", this);

	libvlc_media_player_play(m_pMediaPlayer);
	LOG_INFO( "[CVlcPlayer %x] libvlc_media_player started", this);		

}

void CVlcPlayer::StartUdpMulticast()
{
 	LOG_INFO( "[CVlcPlayer %x] StartUdpMulticast", this);
	if((!g_pLibvlc) || (!m_pMediaPlayer)|| (g_config.videoaddress.empty())|| (g_config.videoport <= 0))
		return;

	std::string path = string("udp://@") + g_config.videoaddress + string(":") + CStringUtil::to_string(g_config.videoport);

	//vlc non si accorge se il flusso udp termina
	//allora bisogna andare a vedere le statistiche
	m_bUseVlcStats = true;
	m_pMediaStats = new libvlc_media_stats_t;
	timeLastDecodedFrame = time(NULL);
	iDecodedFrames=0;

//	g_pMedia = libvlc_media_new_path(g_pLibvlc, path.c_str());
	m_pMedia = libvlc_media_new_location(g_pLibvlc, path.c_str()); //VLC 2.2.6
	LOG_INFO( "[CVlcPlayer %x] created libvlc_media [%s]", this, path.c_str());

	libvlc_media_player_set_media (m_pMediaPlayer, m_pMedia);

	if(g_config.bLowLatency)//per minimizzare la latenza
		AddOption("network-caching=200");

	LOG_INFO( "[CVlcPlayer %x] created libvlc_media_player", this);

	libvlc_media_player_play(m_pMediaPlayer);
	LOG_INFO( "[CVlcPlayer %x] libvlc_media_player started", this);		

}

void CVlcPlayer::StartRtpMulticast()
{
 	LOG_INFO( "[CVlcPlayer %x] StartRtpMulticast", this);
	if((!g_pLibvlc) || (!m_pMediaPlayer)|| (g_config.sRtspUrl.empty()))
		return;

	//vlc non si accorge se il flusso rtp termina
	//allora bisogna andare a vedere le statistiche
	m_bUseVlcStats = true;
	m_pMediaStats = new libvlc_media_stats_t;
	timeLastDecodedFrame = time(NULL);
	iDecodedFrames=0;

//	g_pMedia = libvlc_media_new_path(g_pLibvlc, g_config.sRtspUrl.c_str());
	m_pMedia = libvlc_media_new_location(g_pLibvlc, g_config.sRtspUrl.c_str()); //VLC 2.2.6
	LOG_INFO( "[CVlcPlayer %x] created libvlc_media [%s]", this, g_config.sRtspUrl.c_str());

	libvlc_media_player_set_media (m_pMediaPlayer, m_pMedia);

	if(g_config.bLowLatency)//per minimizzare la latenza
		AddOption("network-caching=200");

	LOG_INFO( "[CVlcPlayer %x] created libvlc_media_player", this);

	libvlc_media_player_play(m_pMediaPlayer);
	LOG_INFO( "[CVlcPlayer %x] libvlc_media_player started", this);		
}

void CVlcPlayer::StartFile()
{
 	LOG_INFO( "[CVlcPlayer %x] StartFile", this);
	if((!g_pLibvlc) || (!m_pMediaPlayer)|| (g_config.filename.empty())){
		LOG_ERROR( "[CVlcPlayer %x] StartFile error: not possible to setup", this);
		return;
	}

//	m_pMedia = libvlc_media_new_path(g_pLibvlc, g_config.filename.c_str());
//	note To refer to a local file with this function,
//	the file://... URI syntax <b>must</b> be used (see IETF RFC3986).
	if(g_config.filename.rfind("file://", 0) == 0) {
		m_pMedia = libvlc_media_new_location(g_pLibvlc, g_config.filename.c_str()); 
	}else{
		m_pMedia = libvlc_media_new_path(g_pLibvlc, g_config.filename.c_str());
	}
	if(!m_pMedia){
		LOG_ERROR( "[CVlcPlayer %x] StartFile error: libvlc_media not created", this);
		return;
	}
	LOG_INFO( "[CVlcPlayer %x] created libvlc_media [%s]", this, g_config.filename.c_str());

	libvlc_media_player_set_media (m_pMediaPlayer, m_pMedia);

	if(g_config.bLowLatency)//per minimizzare la latenza
		AddOption("network-caching=200");

	//--rtsp-tcp
	if(g_config.useTcp)
		AddOption("rtsp-tcp");


	LOG_INFO( "[CVlcPlayer %x] created libvlc_media_player", this);

	libvlc_media_player_play(m_pMediaPlayer);
	LOG_INFO( "[CVlcPlayer %x] libvlc_media_player started", this);		
	bIsStarted=true;
	m_bEOF=false;

}

void CVlcPlayer::StartMjpegRtspUrl()
{
 	LOG_INFO( "VLC_startMjpegRtspUrl");
	if((!g_pLibvlc) || (!m_pMediaPlayer)|| (g_config.sRtspUrl.empty()))
		return;

//	g_pMedia = libvlc_media_new_path(g_pLibvlc, g_config.sRtspUrl.c_str());
	m_pMedia = libvlc_media_new_location(g_pLibvlc, g_config.sRtspUrl.c_str()); //VLC 2.2.6
	LOG_INFO( "created libvlc_media [%s]", g_config.sRtspUrl.c_str());

	libvlc_media_player_set_media (m_pMediaPlayer, m_pMedia);

	if(g_config.bLowLatency)//per minimizzare la latenza
		AddOption("network-caching=200");

	//--rtsp-tcp
	if(g_config.useTcp)
		AddOption("rtsp-tcp");


	LOG_INFO( "created libvlc_media_player");

	libvlc_media_player_play(m_pMediaPlayer);
	LOG_INFO( "libvlc_media_player started");		

}



void CVlcPlayer::Shutdown()
{

    /*
     * Stop stream and clean up libVLC
     */
	if((m_pMediaPlayer)&&(bIsStarted)){
		LOG_DEBUG(  "[CVlcPlayer %x] libvlc_media_player_stop..", this);
		libvlc_media_player_stop(m_pMediaPlayer);
	}
	if(m_pMediaPlayer){
		LOG_DEBUG(  "[CVlcPlayer %x] libvlc_media_player_release..", this);
		libvlc_media_player_release(m_pMediaPlayer);
	}
	if(m_pMedia){
		LOG_DEBUG(  "[CVlcPlayer %x] libvlc_media_release..", this);
		libvlc_media_release(m_pMedia);
	}

    /*
     * Close window and clean up libSDL
     */
	if(mutex){
		SDL_LockMutex(mutex);
	}
	if(planar_buffer){
		LOG_DEBUG(  "[CVlcPlayer %x] destroy planar buffer..", this);
		if(planar_buffer->pixels)
			free(planar_buffer->pixels);
		free(planar_buffer);
	}
	if(packed_surf){
		LOG_DEBUG(  "[CVlcPlayer %x] SDL_FreeSurface..", this);
		SDL_FreeSurface(packed_surf);
	}
	if(mutex){
		SDL_UnlockMutex(mutex);
	}

	if(mutex){
		LOG_DEBUG(  "[CVlcPlayer %x] SDL_DestroyMutex..", this);
		SDL_DestroyMutex(mutex);
	}
}