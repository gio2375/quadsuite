#pragma once

class CMonitorInfo
{
public:
    CMonitorInfo  operator=(CMonitorInfo& n);
	CMonitorInfo(void);
	CMonitorInfo(CString t_logicalName, CRect t_rect);
	~CMonitorInfo(void);

	CString LogicalName; //e.g. 'Monitor Primario'
	CString DeviceName;
	CRect LogicalRect;
	CSize PhysicalSize;
	int zoomScaling;
	int bitPerPixel;
	int screenFrequency; //in Hz
	int displayOrientation; // 0 DMDO_DEFAULT (LANDSCAPE), 1 DMDO_90 (PORTRAIT), 2 DMDO_180 (LANDSCAPE), 3 DMDO_270 (PORTRAIT)
	bool isVertical;
};
