#ifndef VLC_PLAYER_H
#define VLC_PLAYER_H

#pragma once

#include "stdafx.h"

#include <vlc/vlc.h>
#include "xviewer_common.h"

class CVlcPlayer
{
public:
	CVlcPlayer(void);
	~CVlcPlayer(void);

	static void *LockCallback(void *opaque, void **p_pixels);
	static void DisplayCallback(void *opaque, void *id);
	static void UnlockCallback(void *opaque, void *id, void *const *p_pixels);
	static unsigned VideoFormatCallback(void **opaque, char *chroma,
                                           unsigned *width, unsigned *height,
                                           unsigned *pitches,
                                           unsigned *lines);
	static void VideoCleanupCallback(void *opaque);
	static void HandleEvents(const struct libvlc_event_t * evt, void * pUserData);
	void AddOption(const char* pszNewOption);


	void InitWnd(libvlc_instance_t * pLibvlc, void* pHwnd);
	void InitVmem(libvlc_instance_t * pLibvlc);
	void OnStopped();
	void OnPlaying();
	void CheckState();
	void CheckStateByStats();
	const char* GetStatus();
	void ReleaseMedia();
	void StopMedia();
	void RestartMedia();
	void StartMedia();
	void TakeSnapshot();
	void StartPlaylist();
	void StartRtspUrl();
	void StartUdpMulticast();
	void StartRtpMulticast();
	void StartFile();
	void StartMjpegRtspUrl();
	void Shutdown();
	bool UseVlcStats(){return m_bUseVlcStats;};
	void SetUseVlcStats(bool bUseVlcStats){m_bUseVlcStats = bUseVlcStats;};
	void SetPlaylist(bool bIsPlaylist){m_bIsPlaylist = bIsPlaylist;};
	void SetFile(bool bIsFile){m_bIsFile = bIsFile;};
	void SetRolling(bool bIsRolling){m_bIsRolling = bIsRolling;};
	bool IsRolling(){return m_bIsRolling;};
	bool IsEOF(){return m_bEOF;};
	

	void SetUrl(std::string url){m_url = url;};
	void SetLabel(std::string label){m_label = label;};
	void SetCTel(std::string c_tel){m_c_tel = c_tel;};
	void SetTunnelUrl(std::string tunnel_url){m_tunnel_url = tunnel_url;};
	std::string GetUrl(){return m_url;};
	std::string GetLabel(){return m_label;};
	std::string GetCTel(){return m_c_tel;};
	std::string GetTunnelUrl(){return m_tunnel_url;};

protected:
	void StartTunnel();
public:
	libvlc_media_t * m_pMedia;
	libvlc_media_player_t * m_pMediaPlayer;
	libvlc_event_manager_t* m_pEvtManager;
	libvlc_media_stats_t* m_pMediaStats;
	libvlc_media_list_player_t * m_pMediaListPlayer;
	libvlc_media_list_t * m_pMediaList;


	//buffer for planar video formats (I420, J420, YV12)
	PlanarFrameBuffer *planar_buffer;
	//buffer for packed video formats (RV32, RV16, YUY2, UYVY)
    SDL_Surface *packed_surf;
	//buffer forSDL blitting
	SDL_Overlay *overlay;

    SDL_mutex *mutex;


	bool have_new_frame;
    UINT64 put_count;
    UINT64 get_count;

	int planes;
	std::string chroma;
	int frame_width;
	int frame_height;
	SDL_Rect displayRect;

	float frame_top;
	float frame_left;
	float frame_bottom;
	float frame_right;
	SDL_Rect frame_rect;

	time_t timeLastDecodedFrame;
	bool bRestartVlc;
	time_t timeRestartVlc;
	bool bCheckVlcState;
	time_t timeCheckVlcState;
	bool bIsStarted;
private:
	long callbackIndex;
	int iVlcPlayerState;
	long iDecodedFrames;
	int nCountMalfunctions;
	int nMaxMalfunctions;
	time_t timeLastMalfunction;
	time_t timeCheckVlcStatistics;
	time_t timeSaveScreenshot;

	bool m_bUseVlcStats;
	bool m_bIsPlaylist;
	bool m_bIsRolling;
	bool m_bIsFile;
	bool m_bEOF;

	std::string m_url;
	std::string m_label;
	std::string m_c_tel;
	std::string m_tunnel_url;
};

#endif // VLC_PLAYER_H

