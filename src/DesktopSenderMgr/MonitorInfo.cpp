#include "StdAfx.h"
#include "MonitorInfo.h"

CMonitorInfo::CMonitorInfo(void)
{
}

CMonitorInfo::~CMonitorInfo(void)
{
}
CMonitorInfo::CMonitorInfo(CString t_logicalName, CRect t_rect)
{
	LogicalName = t_logicalName;
	LogicalRect = t_rect;
}

CMonitorInfo CMonitorInfo::operator=(CMonitorInfo& n)
{
	this->LogicalName = n.LogicalName;
	this->LogicalRect = n.LogicalRect;
	this->DeviceName = n.DeviceName;
	this->PhysicalSize = n.PhysicalSize;
	this->zoomScaling = n.zoomScaling;
	this->bitPerPixel = n.bitPerPixel;
	this->screenFrequency = n.screenFrequency;
	this->displayOrientation = n.displayOrientation;
	this->isVertical = n.isVertical;	
	return *this;
}