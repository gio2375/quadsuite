// FFParamsCodec.h: interface for the CFFParamsCodec class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_FFSTREAMCODEC_H__B26CEDE2_B9E1_4518_A254_E00C57C98D63__INCLUDED_)
#define AFX_FFSTREAMCODEC_H__B26CEDE2_B9E1_4518_A254_E00C57C98D63__INCLUDED_

#include "stdafx.h"

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

class DLLEXPORT CFFParamsCodec  
{
public:
	bool HasSdp(){return m_sdp!="";};
	bool HasExternalSdp(){return m_bExternalSdp;};
	bool HasVideoOnly(){return m_bVideoOnly;};
	CString GetSdp(CString videoAddressDest, CString videoPortDest, CString width = "1024", CString height = "576", CString bitrate = "2000", CString framerate = "25", CString gop = "50", bool hasAudio = false, CString audioPortDest = "");
	CString GetFFParams(CString videoDirectshowSource, CString videoAddressDest, CString videoPortDest, CString width = "1024", CString height = "576", CString bitrate = "2000", CString framerate = "25", CString gop = "50", bool hasAudio = false, CString audioDirectshowSource = "", CString audioPortDest = "", CString sdpPath = "");
	CString m_id;

	CString GetDescription(){return m_description;};
	CString GetCodec(){return m_codec;};
	CString GetCodecDescription(){return m_codecDescription;};
	CString GetAgent(){return m_agent;};
	CString GetTransmission(){return m_transmission;};
	CString GetTransmissionDescription(){return m_transmissionDescription;};


	CFFParamsCodec& operator=(CFFParamsCodec& f);
	CFFParamsCodec();
	virtual ~CFFParamsCodec();

	HRESULT Load(CArchive& ar);

private:
	//elements
	CString m_description;
	CString m_codec;
	CString m_codecDescription;
	CString m_agent;
	CString m_transmission;
	CString m_transmissionDescription;
	CString m_params;
	CString m_audioInputParam;
	CString m_audioOutputParam;
	CString m_videoInputParam;
	CString m_videoOutputParam;
	CString m_sdp;
	CString m_audioSdp;
	CString m_videoSdp;
	bool	m_bExternalSdp;
	bool	m_bVideoOnly;
};

#endif // !defined(AFX_FFSTREAMCODEC_H__B26CEDE2_B9E1_4518_A254_E00C57C98D63__INCLUDED_)
