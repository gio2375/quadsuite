#ifndef AVVIDEOPLAYER_H
#define AVVIDEOPLAYER_H

#pragma once

#include "stdafx.h"
#include "viewer_common.h"

enum ShaderFormat {
    SHADERFORMAT_NONE = -1,
    I420_SHADERFORMAT,   
    NV12_SHADERFORMAT 
};

typedef struct PacketQueue {
  AVPacketList *first_pkt, *last_pkt;
  int nb_packets;
  int size;
  SDL_mutex *mutex;
  SDL_cond *cond;
} PacketQueue;

typedef struct FrameElement {
	AVFrame *frame;
	double pts;
	double fps;
	int time_to_next;
	int guessed_time_to_next;
	bool locked;
} FrameElement;

typedef struct PacketElement {
	AVPacket *packet;
	double frame_rate;
} PacketElement;

static int systime_diff(SYSTEMTIME &from, SYSTEMTIME &to){

	int t_from = from.wMilliseconds + (from.wSecond*1000) + (from.wMinute*1000*60) + (from.wHour*1000*60*60);
	int t_to = to.wMilliseconds + (to.wSecond*1000) + (to.wMinute*1000*60) + (to.wHour*1000*60*60);
	return t_to - t_from;
}

static double round(double number)
{
    return number < 0.0 ? ceil(number - 0.5) : floor(number + 0.5);
}



class AVVideoPlayer
{
public:
	AVVideoPlayer(void);
	~AVVideoPlayer(void);


	static int AV_init_hardware_decoder(AVCodecContext *ctx, AVCodec *cdc);
	static int AV_hw_decoder_init(AVCodecContext *ctx, AVCodec *cdc, const enum AVHWDeviceType type);
	static int AV_flush_decoder(AVCodecContext *ctx, AVPacket *packet);
	static int AV_decode_frame(AVCodecContext *ctx, AVPacket *packet, AVFrame* dst);
	static int AV_copy_frame(AVFrame* src, AVFrame* dst);
	static int AV_copy_packet(AVPacket &src, AVPacket &dst);
	static int AV_copy_packet2(AVPacket *src, AVPacket *dst);
	static int read_thread(void *arg);
	static int decode_thread(void *arg);
	static int AV_interrupt_cb(void *av_obj);
	static enum AVPixelFormat AV_get_hw_format(AVCodecContext *ctx, const enum AVPixelFormat *pix_fmts);
	static std::string AV_get_mimetype(int codec, int profile, int level);

	bool init_decoder(AVCodecID codecID, bool use_hw_accel);
	bool init_hardware_decoder();
	int hw_decoder_init(const enum AVHWDeviceType type);
	void find_decoder(AVCodecID codecID);
	bool initInteropDX9(AVHWDeviceContext *ctx, AVFrame *pFrame);
	void drawWithOpenglInterop(void);
	bool ARB_createShader();
	void stopMedia();
	int drawOnSDL();
	int drawOnSDLTexture();
	int drawOnOpenglTexture();
	bool initGLTextures();
	void resize(unsigned width, unsigned height);
	bool playMedia(std::string url, bool useTcp, std::string hwaccel, bool isRolling = false);
	void SetUrl(std::string url){m_url = url;};
	void SetLabel(std::string label){m_label = label;};
	void SetCTel(std::string c_tel){m_c_tel = c_tel;};
	void SetTunnelUrl(std::string tunnel_url){m_tunnel_url = tunnel_url;};
	void SetStatus(std::string status){m_status = status;};
	void SetRolling(bool bIsRolling){m_bIsRolling = bIsRolling;};
	std::string GetUrl(){return m_url;};
	std::string GetLabel(){return m_label;};
	std::string GetCTel(){return m_c_tel;};
	std::string GetTunnelUrl(){return m_tunnel_url;};
	std::string GetStatus(){return m_status;};
	void SetId(int t_id){id = t_id;};
	bool ThreadNeedStop(SDL_threadID threadID);

	int GetPacketFromQueue(PacketQueue *q, AVPacket *pkt, int block, SDL_threadID threadID, Uint32 timeout);
	static int PutPacketIntoQueue(PacketQueue *q, AVPacket *pkt);
	static void InitPacketqueue(PacketQueue *q);
private: 
	void AV_initLibrary(void);
	int AV_setup(SDL_threadID threadID);
	void AV_clean(void);
	void AdjustThrottle(void);
public:
	//AV objects 
    AVFormatContext    *m_pAVFormatCtx;
    AVCodecContext     *m_pAVCodecCtx;
    AVCodec            *m_pAVCodec;
	int				   videoindex;
	std::string			sHWaccel;
	AVBufferRef			*m_pAVHw_device_ctx;
	enum AVHWDeviceType AVHW_device_type;
	enum AVPixelFormat  AVHw_pix_fmt;
	enum AVPixelFormat  AVSw_pix_fmt;
	enum ShaderFormat	m_ShaderFormat;

	std::string m_url;
	std::string m_label;
	std::string m_c_tel;
	std::string m_tunnel_url;
	bool m_bIsRolling;
	bool useTcp;
	std::string m_status;
	bool bIsStarted;
	bool m_bRestart;

	int frame_width;
	int frame_height;
	float frame_top;
	float frame_left;
	float frame_bottom;
	float frame_right;
	SDL_Rect frame_rect;
	double frame_rate;
	int average_bitrate;

    //FBO data
	FrameElement   input_framequeue[VIDEO_PICTURE_QUEUE_SIZE];
//	PacketElement  input_packetqueue[VIDEO_PICTURE_QUEUE_SIZE];
	PacketQueue input_packetqueue;
	int queue_read_index, queue_write_index;
	//buffer forSDL blitting
	SDL_Texture *sdl_texture;
	GLuint glTexture;
	HANDLE hDX9Device;
	HANDLE hGLSharedTexture;
    long put_count;
    long get_count;
	double read_pts, write_pts;
	int id;
	int throttle;
	int buffer_in_millis;
	int buffer_in_frames;

    //SDL context
	SDL_mutex *mutex;
	//SDL_thread
	SDL_threadID m_currentThread;
};

#endif // AVVIDEOPLAYER_H


