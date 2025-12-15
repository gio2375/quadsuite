#pragma once

#include <d3d9.h>
#include <dxva2api.h>

#include "av_utils.h"

static int AV_save_DXVA2_frame(AVFrame* src, FILE *output_file){
	if(src == NULL)
		return -999;
//	if(dst)
//		av_frame_free(&dst);
//	dst = av_frame_alloc();
	if(!output_file)	
		return -998;
	uint8_t *buffer = NULL;
    int size;
	int ret = 0;
	size = av_image_get_buffer_size((AVPixelFormat)src->format, src->width, src->height, 1);
    buffer = (uint8_t *) av_malloc(size);
    if (!buffer) {
        LOG_ERROR("Can not alloc buffer");
        ret = AVERROR(ENOMEM);
        goto fail;
    }
    ret = av_image_copy_to_buffer(buffer, size,
                                  (const uint8_t * const *)src->data,
                                  (const int *)src->linesize, (AVPixelFormat)src->format,
                                  src->width, src->height, 1);
    if (ret < 0) {
        LOG_ERROR("Can not copy image to buffer");
        goto fail;
    }
	LOG_PARANOIC("av_image_copy_to_buffer ok [%d] ", ret);

    if ((ret = fwrite(buffer, 1, size, output_file)) < 0) {
        LOG_ERROR("Failed to dump raw data.");
        goto fail;
	}


	ret = -998; goto fail;
fail:
    av_freep(&buffer);
	return ret;
}


static int AV_copy_DXVA2_frame(AVFrame* src, AVFrame* dst){
	if(src == NULL)
		return -999;
//	if(dst)
//		av_frame_free(&dst);
//	dst = av_frame_alloc();
	if(!dst)	
		return -998;
	uint8_t *buffer = NULL;
    int size;
	int ret = 0;
	size = av_image_get_buffer_size((AVPixelFormat)src->format, src->width, src->height, 1);
    buffer = (uint8_t *) av_malloc(size);
    if (!buffer) {
        LOG_ERROR("Can not alloc buffer");
        ret = AVERROR(ENOMEM);
        goto fail;
    }
    ret = av_image_copy_to_buffer(buffer, size,
                                  (const uint8_t * const *)src->data,
                                  (const int *)src->linesize, (AVPixelFormat)src->format,
                                  src->width, src->height, 1);
    if (ret < 0) {
        LOG_ERROR("Can not copy image to buffer");
        goto fail;
    }
	LOG_PARANOIC("av_image_copy_to_buffer ok [%d] ", ret);
	ret = -998; goto fail;

	IDirect3DSurface9 *surface = (IDirect3DSurface9*)src->data[3];
//	src->hw_frames_ctx
//	DXGI_FORMAT_NV12
//	surface->LockRect();
	D3DSURFACE_DESC d3dDesc;
	surface->GetDesc(&d3dDesc);
//	D3DRESOURCETYPE type = surface->GetType();
//	D3DXSaveSurfaceToFileA(tName, D3DXIFF_JPG, pDestTarget, NULL, NULL);
//	D3DXSaveSurfaceToFileInMemory(

	dst->format = src->format;
	dst->width = src->width;
	dst->height = src->height;
	dst->channels = src->channels;
	dst->channel_layout = src->channel_layout;
	dst->nb_samples = src->nb_samples;
//	ret = av_frame_get_buffer(dst, 32);
	ret = av_frame_get_buffer(dst, 0);
	if(ret < 0){
		LOG_PARANOIC("av_frame_get_buffer FAILED [%d] ", ret);
        goto fail;
	}
	ret = av_frame_copy(dst, src);
	if(ret < 0){
		LOG_PARANOIC("av_frame_copy FAILED [%d] ", ret);
        goto fail;
	}
	ret = av_frame_copy_props(dst, src);
	if(ret < 0){
		LOG_PARANOIC("av_frame_copy_props FAILED [%d] ", ret);
        goto fail;
	}
//	dst->pts = src->pts;
fail:
    av_freep(&buffer);
	return ret;
}


static int AV_read_hw_decode_thread(void *arg)
{
	LOG_DEBUG("AV_read_hw_decode_thread init");

	if(!g_ctx.pAVCodecCtx)
		return -1;
	if(!g_ctx.pAVCodec)
		return -1;

	g_startTime = time(NULL);
	strcpy(g_ffstatus, FF_STATUS_ACTIVE);



    AVFrame    *pFrame, *pFrameConverted;
	AVFrame *tmp_frame = NULL;
	AVFrame *frame_from_hw = NULL;
	pFrame = av_frame_alloc();
    frame_from_hw = av_frame_alloc();
    pFrameConverted = av_frame_alloc();
	pFrameConverted->width = g_ctx.frame_width;
	pFrameConverted->height = g_ctx.frame_height;
	pFrameConverted->format = AV_PIX_FMT_YUVJ420P;
    uint8_t *out_buffer = NULL;
    static struct SwsContext *img_convert_ctx = NULL;
	bool bstop = false;
	bool needSwsScale = true;
	if((g_ctx.pAVCodecCtx->pix_fmt == AV_PIX_FMT_YUVJ420P) &&
		(g_ctx.frame_width == g_ctx.pAVCodecCtx->width) && (g_ctx.frame_height == g_ctx.pAVCodecCtx->height))
		needSwsScale = false;
	if(g_ctx.AVHw_pix_fmt == AV_PIX_FMT_DXVA2_VLD)
		needSwsScale = true;

	out_buffer=new uint8_t[avpicture_get_size(AV_PIX_FMT_YUVJ420P, g_ctx.frame_width, g_ctx.frame_height)];
	avpicture_fill((AVPicture *)pFrameConverted, out_buffer, AV_PIX_FMT_YUVJ420P, g_ctx.frame_width, g_ctx.frame_height);

	if(needSwsScale){
		if (g_ctx.AVHw_pix_fmt == AV_PIX_FMT_NONE) {
			LOG_INFO("stream need to be scaled [original %d x %d, format %s (%d)] [converted %d x %d, format %s (%d)]", g_ctx.pAVCodecCtx->width, g_ctx.pAVCodecCtx->height, av_get_pix_fmt_name(g_ctx.pAVCodecCtx->pix_fmt), g_ctx.pAVCodecCtx->pix_fmt, g_ctx.frame_width, g_ctx.frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUVJ420P), AV_PIX_FMT_YUVJ420P );
			img_convert_ctx = sws_getContext(g_ctx.pAVCodecCtx->width, g_ctx.pAVCodecCtx->height, g_ctx.pAVCodecCtx->pix_fmt, g_ctx.frame_width, g_ctx.frame_height, AV_PIX_FMT_YUVJ420P, SWS_BICUBIC, NULL, NULL, NULL); 
		}else if (g_ctx.AVHw_pix_fmt == AV_PIX_FMT_DXVA2_VLD) {
			LOG_INFO("stream need to be scaled [original %d x %d, format %s (%d)] [converted %d x %d, format %s (%d)]", g_ctx.pAVCodecCtx->width, g_ctx.pAVCodecCtx->height, av_get_pix_fmt_name(AV_PIX_FMT_NV12), AV_PIX_FMT_NV12, g_ctx.frame_width, g_ctx.frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUVJ420P), AV_PIX_FMT_YUVJ420P );
			img_convert_ctx = sws_getContext(g_ctx.pAVCodecCtx->width, g_ctx.pAVCodecCtx->height, AV_PIX_FMT_NV12, g_ctx.frame_width, g_ctx.frame_height, AV_PIX_FMT_YUVJ420P, 0, NULL, NULL, NULL); 
		}else if (g_ctx.AVHw_pix_fmt == AV_HWDEVICE_TYPE_D3D11VA) {
			LOG_INFO("stream need to be scaled [original %d x %d, format %s (%d)] [converted %d x %d, format %s (%d)]", g_ctx.pAVCodecCtx->width, g_ctx.pAVCodecCtx->height, av_get_pix_fmt_name(AV_PIX_FMT_NV12), AV_PIX_FMT_NV12, g_ctx.frame_width, g_ctx.frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUVJ420P), AV_PIX_FMT_YUVJ420P );
			img_convert_ctx = sws_getContext(g_ctx.pAVCodecCtx->width, g_ctx.pAVCodecCtx->height, AV_PIX_FMT_NV12, g_ctx.frame_width, g_ctx.frame_height, AV_PIX_FMT_YUVJ420P, 0, NULL, NULL, NULL); 
		}else{
			LOG_INFO("stream need to be scaled [original %d x %d, format %s (%d)] [converted %d x %d, format %s (%d)]", g_ctx.pAVCodecCtx->width, g_ctx.pAVCodecCtx->height, av_get_pix_fmt_name(g_ctx.AVHw_pix_fmt), g_ctx.AVHw_pix_fmt, g_ctx.frame_width, g_ctx.frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUVJ420P), AV_PIX_FMT_YUVJ420P );
			img_convert_ctx = sws_getContext(g_ctx.pAVCodecCtx->width, g_ctx.pAVCodecCtx->height, AV_PIX_FMT_NV12, g_ctx.frame_width, g_ctx.frame_height, AV_PIX_FMT_YUVJ420P, 0, NULL, NULL, NULL); 
		}
		if(img_convert_ctx == NULL)
			LOG_ERROR("sws_getContext FAILED [original %d x %d, format %s (%d)] [converted %d x %d, format %s (%d)]", g_ctx.pAVCodecCtx->width, g_ctx.pAVCodecCtx->height, av_get_pix_fmt_name(g_ctx.AVHw_pix_fmt), g_ctx.AVHw_pix_fmt, g_ctx.frame_width, g_ctx.frame_height, av_get_pix_fmt_name(AV_PIX_FMT_YUVJ420P), AV_PIX_FMT_YUVJ420P );
	}

	int linealignment = 0;
	if((((int)(g_ctx.frame_width/2)) % 32) > 0)
		linealignment = 32 - ((int)(g_ctx.frame_width/2)) % 32;


//---------------
    int got_picture;

    int y_size = g_ctx.pAVCodecCtx->width * g_ctx.pAVCodecCtx->height;
	Uint32 rate_time = (1000.0/g_ctx.input_frame_rate);
	LOG_INFO("current [framerate %.3f fps] ", g_ctx.input_frame_rate );

	SYSTEMTIME Tinit, T0, T1, T2, T3, T4, T5, T6;

    AVPacket packet;
	av_new_packet(&packet, y_size);
    av_init_packet(&packet);
	packet.data = NULL;
	packet.size = 0;


	int ret;
	g_startTime = time(NULL);
	long num_frames=0, error=0, I_frames=0, P_frames=0, B_frames=0;
	int current_delay=0;
	double frame_pts, packet_pts, old_pts=0, current_fps=g_ctx.input_frame_rate;
	GetSystemTime(&Tinit);
    while(!g_bExit)
    {
		time_t now = time(NULL);

		GetSystemTime(&T0);
		ret = av_read_frame(g_ctx.pAVFormatCtx, &packet);
		GetSystemTime(&T1);
		if (ret == AVERROR(EAGAIN)){
#ifdef LOG_ALL
			LOG_PARANOIC("av_read_frame error : continuing anyway.. ");
#endif
            continue;
		}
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
			case AVERROR_EXIT:
			case AVERROR_EXTERNAL:
			case AVERROR_FILTER_NOT_FOUND:
			case AVERROR_INVALIDDATA:
			case AVERROR_MUXER_NOT_FOUND:
			case AVERROR_STREAM_NOT_FOUND:
			case AVERROR_BUG2:
			case AVERROR_UNKNOWN:
			case AVERROR_INPUT_CHANGED:
			case AVERROR_OUTPUT_CHANGED:
				char errbuf[256];
				av_strerror(ret, errbuf, sizeof(errbuf));
				LOG_INFO("av_read_frame break [%d] [%s]", ret, errbuf );
				bstop=true;
				break;
			case AVERROR(SO_RCVTIMEO):
				LOG_INFO("av_read_frame SO_RCVTIMEO [%d]", ret );
				break;
			case AVERROR(ETIMEDOUT):
				LOG_INFO("av_read_frame ETIMEDOUT [%d]", ret );
				break;
			default:
				LOG_INFO("av_read_frame ???????? [%d]", ret );
				break;
		}

		if(g_bExit)
			break;
		if(bstop){
//			LOG_INFO("AV_read_hw_decode_thread interrupt: need to exit");
//			g_bExit = true;
			LOG_INFO("AV_read_hw_decode_thread interrupt: going to error mode");
			g_bError = true;
			break;
		}

        AVPacket orig_pkt = packet;
		packet.dts = packet.pts;

		g_nCountMalfunctions=0;

        if(packet.stream_index == g_ctx.videoindex)
        {

            int size = 0;
			GetSystemTime(&T2);

			// AVERROR(EAGAIN) means that we need to feed more
            // That we can decode Frame or Packet

			do {
				ret = avcodec_send_packet(g_ctx.pAVCodecCtx, &packet);
#ifdef LOG_ALL
				LOG_PARANOIC("avcodec_send_packet [ret %d]",  ret);
#endif
			} while(ret == AVERROR(EAGAIN));

			if(ret == AVERROR_EOF || ret == AVERROR(EINVAL)) {
				LOG_ERROR("fe_read_frame: Frame getting error (%d)!", ret);
				got_picture = 0;
				break;
			}
			if(g_bExit)
				break;
			ret = avcodec_receive_frame(g_ctx.pAVCodecCtx, pFrame);
#ifdef LOG_ALL
			LOG_PARANOIC("avcodec_receive_frame [ret %d]",  ret);
#endif


            if(ret == AVERROR_EOF || ret == AVERROR(EINVAL) || ret == AVERROR(EAGAIN)) {
                // An error or EOF occured,index break out and return what
                // we have so far.
				LOG_ERROR("fe_read_frame: EOF or some othere decoding error (%d)!", ret);
				got_picture = 0;
			}else
				got_picture = 1;

			GetSystemTime(&T3);

			if(g_bExit)
				break;
		
            if(got_picture)
            {
				frame_pts = pFrame->pts * av_q2d(g_ctx.pAVFormatCtx->streams[g_ctx.videoindex]->time_base);
#ifdef LOG_ALL
				LOG_PARANOIC("decoded frame: pts(%f)", frame_pts);
#endif


				if (g_ctx.AVHw_pix_fmt != AV_PIX_FMT_NONE) {
					/* retrieve data from GPU to CPU */
					if ((ret = av_hwframe_transfer_data(frame_from_hw, pFrame, 0)) < 0) {
						LOG_ERROR("Error transferring the data to system memory");
						break;
					}
					tmp_frame = frame_from_hw;
					tmp_frame->pts = pFrame->pts;

#ifdef LOG_ALL
					LOG_PARANOIC("Frame hardware decoded [%ld] [index %d][linesize(0) %d][linesize(1) %d][linesize(2) %d][linesize(3) %d]", g_ctx.decoded_count, g_ctx.input_queue_write_index, tmp_frame->linesize[0], tmp_frame->linesize[1], tmp_frame->linesize[2], tmp_frame->linesize[3]);
#endif

/*
					IDirect3DSurface9 *surface = (IDirect3DSurface9*)frame_from_hw->data[3];
				//	src->hw_frames_ctx
				//	DXGI_FORMAT_NV12
				//	surface->LockRect();
					D3DSURFACE_DESC d3dDesc;
					if(surface){
						surface->GetDesc(&d3dDesc);
					}


					LOG_PARANOIC("Frame hardware decoded [%ld] [index %d][size %d x %d][format %d][size %d bytes][key_frame %d]", g_ctx.decoded_count, g_ctx.input_queue_write_index, d3dDesc.Width, d3dDesc.Height, d3dDesc.Format, orig_pkt.size, tmp_frame->key_frame);
*/
				} else{
					tmp_frame = pFrame;
#ifdef LOG_ALL
					LOG_PARANOIC("Frame software decoded [%ld] [index %d][Input: pts(%f) dts(%f)][Output: pts(%f) opaque(%f) pkt_pts(%f) pkt_dts(%f)][size %d bytes][key_frame %d]", g_ctx.decoded_count, g_ctx.input_queue_write_index, packet.pts, packet.dts, tmp_frame->pts, tmp_frame->reordered_opaque, tmp_frame->pkt_pts, tmp_frame->pkt_dts, orig_pkt.size, tmp_frame->key_frame);
#endif
				}

//continue;


				packet_pts = orig_pkt.pts * av_q2d(g_ctx.pAVFormatCtx->streams[g_ctx.videoindex]->time_base);
				orig_pkt.dts = orig_pkt.pts == AV_NOPTS_VALUE ? orig_pkt.dts : orig_pkt.pts;

				
				char frame_type = av_get_picture_type_char(pFrame->pict_type);
				if(frame_type == 'I')
					I_frames++;
				else if(frame_type == 'P')
					P_frames++;
				else if(frame_type == 'B')
					B_frames++;

				GetSystemTime(&T4);
				if((needSwsScale)&&(img_convert_ctx != NULL)){
					if(sws_scale(img_convert_ctx, (const uint8_t* const*)tmp_frame->data, tmp_frame->linesize, 0, g_ctx.pAVCodecCtx->height, pFrameConverted->data, pFrameConverted->linesize) < 0){
						LOG_ERROR("sws_scale failed", );
					}
					pFrameConverted->pts = tmp_frame->pts;
				}
				GetSystemTime(&T5);

				SDL_LockMutex(g_ctx.mutex_video_input);

				if(g_ctx.input_queue_write_index >= 0){
					if(old_pts >= frame_pts){
						LOG_ERROR("decoded frame PTS_ERROR [%c][frame_pts %f][old_pts %f]...", frame_type, frame_pts, old_pts);
						g_ctx.input_framequeue[g_ctx.input_queue_write_index].time_to_next = rate_time;
					}else{
						g_ctx.input_framequeue[g_ctx.input_queue_write_index].time_to_next = (int)((frame_pts - old_pts)*1000.0);
					}
					current_delay =  g_ctx.input_framequeue[g_ctx.input_queue_write_index].time_to_next;
				}



				g_ctx.input_queue_write_index++;
				if(g_ctx.input_queue_write_index == INPUT_QUEUE_SIZE) {
					g_ctx.input_queue_write_index = 0;
				}
				if(g_ctx.input_queue_read_index < 0){
					g_ctx.input_queue_read_index++;
				}

				if(g_ctx.input_framequeue[g_ctx.input_queue_write_index].frame)
					av_frame_free(&g_ctx.input_framequeue[g_ctx.input_queue_write_index].frame);
				g_ctx.input_framequeue[g_ctx.input_queue_write_index].frame = av_frame_alloc();				
				if(needSwsScale)
					ret = AV_copy_frame(pFrameConverted, g_ctx.input_framequeue[g_ctx.input_queue_write_index].frame);
				else
					ret = AV_copy_DXVA2_frame(tmp_frame, g_ctx.input_framequeue[g_ctx.input_queue_write_index].frame);
				if (ret < 0){
#ifdef LOG_ALL
					LOG_PARANOIC("AV_copy_frame error : [index %d] %d ", g_ctx.input_queue_write_index, ret);
#endif
					SDL_UnlockMutex(g_ctx.mutex_video_input);
					continue;
				}

				g_ctx.input_framequeue[g_ctx.input_queue_write_index].pts = frame_pts;
				old_pts = frame_pts;

				GetSystemTime(&T6);

				num_frames++;
				if(current_delay > 0)
					current_fps = (num_frames * 1000.0) / (systime_diff(Tinit, T6));
				g_timeDecodedLastFrame = time(NULL);
				strcpy(g_ffstatus, FF_STATUS_ACTIVE);
				g_ctx.decoded_count++;
				g_ctx.write_pts = packet_pts;

				SDL_UnlockMutex(g_ctx.mutex_video_input);

#ifdef LOG_ALL
				LOG_PARANOIC("Frame[%d] decoded [num. %ld] [frame_pts %f][size %d bytes] [read %d ms][decode %d ms][scale %d ms][time_to_next %d ms][rate_time %ld][frame_type %c][current_fps %.2f]", g_ctx.input_queue_write_index, g_ctx.decoded_count, frame_pts, orig_pkt.size, systime_diff(T0, T1), systime_diff(T2, T3), systime_diff(T4, T5), current_delay, rate_time, frame_type, current_fps);
//				LOG_PARANOIC("Frame decoded [%d] [size %d bytes] [read %d ms][decode %d ms][scale %d ms][delay %d ms][frame_pts %f][packet_pts %f][avstream time_base %d / %d][avcontext time_base %d / %d]", g_ctx.pAVCodecCtx->frame_number, orig_pkt.size, systime_diff(T0, T1), systime_diff(T2, T3), systime_diff(T3, T4), delay, frame_pts, packet_pts, g_ctx.pAVFormatCtx->streams[g_ctx.videoindex]->time_base.num, g_ctx.pAVFormatCtx->streams[g_ctx.videoindex]->time_base.den, g_ctx.pAVCodecCtx->time_base.num, g_ctx.pAVCodecCtx->time_base.den);
//				LOG_PARANOIC("Frame decoded [key_frame %d][frame_type %c]", systime_diff(T2, T3), systime_diff(T3, T4), current_delay, delay, rate_time, av_get_picture_type_char(pFrame->pict_type));
//				LOG_PARANOIC("Frame decoded [%ld] [index %d][packet_pts %f][dts %f] [size %d bytes][key_frame %d]", g_ctx.pAVCodecCtx->frame_number, g_ctx.input_queue_write_index, packet_pts, orig_pkt.dts, orig_pkt.size, pFrame->key_frame);
//				LOG_PARANOIC("Frame decoded [%ld] [index %d][frame_pts %f][packet_pts %f][avstream time_base %d / %d][avcontext time_base %d / %d]", g_ctx.pAVCodecCtx->frame_number, g_ctx.input_queue_write_index, frame_pts, packet_pts, g_ctx.pAVFormatCtx->streams[g_ctx.videoindex]->time_base.num, g_ctx.pAVFormatCtx->streams[g_ctx.videoindex]->time_base.den, g_ctx.pAVCodecCtx->time_base.num, g_ctx.pAVCodecCtx->time_base.den);
//				LOG_PARANOIC("Frame decoded [%d][format %d] [%dx%d] linesize [%d][%d][%d] ", g_ctx.pAVCodecCtx->frame_number, pFrame->format, pFrame->width, pFrame->height, pFrame->linesize[0], pFrame->linesize[1], pFrame->linesize[2]);
//				LOG_PARANOIC("Frame converted [%d][format %d][%dx%d] linesize [%d][%d][%d] ", g_ctx.pAVCodecCtx->frame_number, pFrameConverted->format, pFrameConverted->width, pFrameConverted->height, pFrameConverted->linesize[0], pFrameConverted->linesize[1], pFrameConverted->linesize[2]);
#endif


                //Delay 40ms
//                if(delay > 0)
//					SDL_Delay(delay);
			}else{
//				LOG_PARANOIC("none picture ");
//				SDL_Delay(delay);
			}

		}else{
//			LOG_PARANOIC("packet->stream_index not videoindex");
		}
		av_packet_unref(&orig_pkt);
		packet.data = NULL;
		packet.size = 0;
		av_frame_unref(pFrame);
    }
//	if(out_buffer)
//		free( out_buffer );
//    delete[] out_buffer;
	av_frame_free(&frame_from_hw);
    av_free(pFrameConverted);
    avcodec_close(g_ctx.pAVCodecCtx);
    avformat_close_input(&g_ctx.pAVFormatCtx);
	strcpy(g_ffstatus, FF_STATUS_MALFUNCTION);
	LOG_INFO("exit from AV_read_hw_decode_thread [tot frames %d][I frames %d][P frames %d][B frames %d]", num_frames, I_frames, P_frames, B_frames);
	return 0;
}

