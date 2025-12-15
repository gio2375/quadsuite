#pragma once
#define DSHOW_VIDEO_INPUT 1
#define DSHOW_AUDIO_INPUT 2
class CDshowDeviceInfo
{
public:
    CDshowDeviceInfo  operator=(CDshowDeviceInfo& n);
	CDshowDeviceInfo(void);
	CDshowDeviceInfo(int t_type, CString t_friendlyName, CString t_description, int t_minWidth=0, int t_maxWidth=0, int t_minHeight=0, int t_maxHeight=0, int t_minFps=0, int t_maxFps=0, int t_minBpp=0, int t_maxBpp=0);
	~CDshowDeviceInfo(void);

	CString friendlyName;
	CString description;
	int type;

	int minWidth;
	int maxWidth; 
	int minHeight;
	int maxHeight;
	int minFps;
	int maxFps;
	int minBpp;
	int maxBpp;
};
