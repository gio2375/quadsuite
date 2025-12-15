#include "StdAfx.h"
#include "DshowDeviceInfo.h"

CDshowDeviceInfo::CDshowDeviceInfo(void)
{
	type =DSHOW_VIDEO_INPUT;
}

CDshowDeviceInfo::~CDshowDeviceInfo(void)
{
}
CDshowDeviceInfo::CDshowDeviceInfo(int t_type, CString t_friendlyName, CString t_description, int t_minWidth, int t_maxWidth, int t_minHeight, int t_maxHeight, int t_minFps, int t_maxFps, int t_minBpp, int t_maxBpp)
{
	type = t_type;
	friendlyName = t_friendlyName;
	description = t_description;
	minWidth = t_minWidth;
	maxWidth = t_maxWidth; 
	minHeight = t_minHeight;
	maxHeight = t_maxHeight;
	minFps = t_minFps;
	maxFps = t_maxFps;
	minBpp = t_minBpp;
	maxBpp = t_maxBpp;
	if((description == "")&&(type == DSHOW_VIDEO_INPUT)){
		description=friendlyName +" ";
		CString str;
		if((minWidth>0)&&(minHeight>0)){
			if((minWidth == maxWidth)&&(minHeight == maxHeight))
				str.Format("(size %dx%d)", maxWidth, maxHeight);
			else
				str.Format("(size da %dx%d a %dx%d)", minWidth, minHeight, maxWidth, maxHeight);
			description += str;
		}
		if(minFps>0){
			if(minFps == maxFps)
				str.Format("(%d fps)", maxFps);
			else
				str.Format("(da %d a %d fps)", minFps, maxFps);
			description += str;
		}
		if(minBpp>0){
			if(minBpp == maxBpp)
				str.Format("(%d bpp)", maxBpp);
			else
				str.Format("(da %d a %d bpp)", minBpp, maxBpp);
			description += str;
		}
	}
}

CDshowDeviceInfo CDshowDeviceInfo::operator=(CDshowDeviceInfo& n)
{
	this->type = n.type;
	this->friendlyName = n.friendlyName;
	this->description = n.description;
	this->minWidth = n.minWidth;
	this->maxWidth = n.maxWidth;
	this->minHeight = n.minHeight;
	this->maxHeight = n.maxHeight;
	this->minFps = n.minFps;
	this->maxFps = n.maxFps;
	this->minBpp = n.minBpp;
	this->maxBpp = n.maxBpp;
	
	return *this;
}