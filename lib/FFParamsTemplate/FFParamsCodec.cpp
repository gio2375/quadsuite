// FFParamsCodec.cpp: implementation of the CFFParamsCodec class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "FFParamsCodec.h"
#include "FFParamsUtil.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CFFParamsCodec::CFFParamsCodec()
{
	m_id="";
	m_description="H264 on UDP Layer";
	m_codec="H264 video";
	m_codecDescription="H264";
	m_agent="UDP Multicast/Sender";
	m_transmission="udp";
	m_transmissionDescription="UDP Layer";

	//elements
	m_params="-v 0 $AUDIO_INPUT_PARAMS$ $VIDEO_INPUT_PARAMS$ $AUDIO_OUTPUT_PARAMS$ $VIDEO_OUTPUT_PARAMS$";
	m_audioInputParam="";
	m_audioOutputParam="-an";
	m_videoInputParam="-f dshow -framerate $FPS$ -i video=\"$VDSHOW$\"";
	m_videoOutputParam="-threads 0 -c:v libx264 -preset:v ultrafast -tune zerolatency -tune fastdecode -b:v $BITRATE$k -g $GOP$ -pix_fmt yuv420p -f mpegts udp://$VIDEO_ADDRESS$:$VIDEO_PORT$";
	m_sdp="";
	m_audioSdp="";
	m_videoSdp="";
	m_bExternalSdp=false;
	m_bVideoOnly=false;
}

CFFParamsCodec::~CFFParamsCodec()
{

}

CFFParamsCodec& CFFParamsCodec::operator=(CFFParamsCodec& f)
{
	this->m_id=f.m_id;
	this->m_description=f.m_description;
	this->m_codec=f.m_codec;
	this->m_codecDescription=f.m_codecDescription;
	this->m_agent=f.m_agent;
	this->m_transmission=f.m_transmission;
	this->m_transmissionDescription=f.m_transmissionDescription;
	this->m_params=f.m_params;
	this->m_audioInputParam = f.m_audioInputParam;
	this->m_audioOutputParam = f.m_audioOutputParam;
	this->m_videoInputParam = f.m_videoInputParam;
	this->m_videoOutputParam = f.m_videoOutputParam;
	this->m_sdp = f.m_sdp;
	this->m_audioSdp = f.m_audioSdp;
	this->m_videoSdp = f.m_videoSdp;
	this->m_bExternalSdp = f.m_bExternalSdp;
	this->m_bVideoOnly = f.m_bVideoOnly;

	return *this;
}


HRESULT CFFParamsCodec::Load(CArchive& ar)
{
	CString stringa, nome;
	int i;

	while((ar.ReadString(stringa))&&(stringa!="*ENDCODEC*"))
	{
		//Cerco un commento all'inizio della stringa
		i = stringa.FindOneOf("@/\\");
		if(i==0)
			continue;

		if(stringa=="*SDP_PARAMS*")
		{
			m_sdp = CFFParamsUtil::LoadElement(ar, "*ENDSDP_PARAMS*");
			continue;
		}
		else if(stringa=="*SDP_AUDIO_PARAMS*")
		{
			m_audioSdp = CFFParamsUtil::LoadElement(ar, "*ENDSDP_AUDIO_PARAMS*");
			continue;
		}
		else if(stringa=="*SDP_VIDEO_PARAMS*")
		{
			m_videoSdp = CFFParamsUtil::LoadElement(ar, "*ENDSDP_VIDEO_PARAMS*");
			continue;
		}

		i = stringa.Find("=");
		if(i<=0)
			continue;
		nome = stringa.Left(i);
		stringa = stringa.Right(stringa.GetLength()-i-1);

		if(nome=="ID")
		{
			m_id = stringa;
		}
		else if(nome=="DESCRIPTION")
		{
			m_description = stringa;
		}
		else if(nome=="CODEC")
		{
			m_codec = stringa;
		}
		else if(nome=="CODEC_DESCRIPTION")
		{
			m_codecDescription = stringa;
		}
		else if(nome=="AGENT")
		{
			m_agent = stringa;
		}
		else if(nome=="TRANSMISSION")
		{
			m_transmission = stringa;
		}
		else if(nome=="TRANSMISSION_DESCRIPTION")
		{
			m_transmissionDescription = stringa;
		}
		else if(nome=="PARAMS")
		{
			m_params = stringa;
		}
		else if(nome=="AUDIO_INPUT_PARAMS")
		{
			m_audioInputParam = stringa;
		}
		else if(nome=="AUDIO_OUTPUT_PARAMS")
		{
			m_audioOutputParam = stringa;
		}
		else if(nome=="VIDEO_INPUT_PARAMS")
		{
			m_videoInputParam = stringa;
		}
		else if(nome=="VIDEO_OUTPUT_PARAMS")
		{
			m_videoOutputParam = stringa;
		}
		else if(nome=="EXTERNAL_SDP")
		{
			m_bExternalSdp = stringa == "1";
		}
		else if(nome=="VIDEO_ONLY")
		{
			m_bVideoOnly = stringa == "1";
		}
	}

	return 0;
}

CString CFFParamsCodec::GetSdp(CString videoAddressDest, CString videoPortDest, CString width, CString height, CString bitrate, CString framerate, CString gop, bool hasAudio, CString audioPortDest)
{
	CString audioSdp = "";
	if(hasAudio)
	{
		audioSdp = m_audioSdp;
		audioSdp.Replace("$VIDEO_ADDRESS$", videoAddressDest);
		audioSdp.Replace("$AUDIO_PORT$", audioPortDest);
	}	

	CString videoSdp = m_videoSdp;
	videoSdp.Replace("$VIDEO_ADDRESS$", videoAddressDest);
	videoSdp.Replace("$VIDEO_PORT$", videoPortDest);
	videoSdp.Replace("$WIDTH$", width);
	videoSdp.Replace("$HEIGHT$", height);
	videoSdp.Replace("$FPS$", framerate);
	videoSdp.Replace("$BITRATE$", bitrate);
	videoSdp.Replace("$GOP$", gop);

	CString sdp = m_sdp;
	sdp.Replace("$AUDIO_SDP$", audioSdp);
	sdp.Replace("$VIDEO_SDP$", videoSdp);

	return sdp;
}







CString CFFParamsCodec::GetFFParams(CString videoDirectshowSource, CString videoAddressDest, CString videoPortDest, CString width, CString height, CString bitrate, CString framerate, CString gop, bool hasAudio, CString audioDirectshowSource, CString audioPortDest, CString sdpPath)
{
	bool bHasAudio = hasAudio;
	if(audioDirectshowSource == "")
		bHasAudio = false;
	CString audioInputParam = "";
	if(bHasAudio)
	{
		audioInputParam = m_audioInputParam;
		audioInputParam.Replace("$ADSHOW$", audioDirectshowSource);
	}
	CString audioOutputParam = "-an";
	if(bHasAudio)
	{
		audioOutputParam = m_audioOutputParam;
		audioOutputParam.Replace("$VIDEO_ADDRESS$", videoAddressDest);
		audioOutputParam.Replace("$AUDIO_PORT$", audioPortDest);
	}	
	CString videoInputParam = m_videoInputParam;
	videoInputParam.Replace("$VDSHOW$", videoDirectshowSource);
	videoInputParam.Replace("$WIDTH$", width);
	videoInputParam.Replace("$HEIGHT$", height);
	videoInputParam.Replace("$FPS$", framerate);

	CString videoOutputParam = m_videoOutputParam;
	videoOutputParam.Replace("$VIDEO_ADDRESS$", videoAddressDest);
	videoOutputParam.Replace("$VIDEO_PORT$", videoPortDest);
	videoOutputParam.Replace("$WIDTH$", width);
	videoOutputParam.Replace("$HEIGHT$", height);
	videoOutputParam.Replace("$FPS$", framerate);
	videoOutputParam.Replace("$BITRATE$", bitrate);
	videoOutputParam.Replace("$GOP$", gop);

	CString params = m_params;
	params.Replace("$AUDIO_INPUT_PARAMS$", audioInputParam);
	params.Replace("$AUDIO_OUTPUT_PARAMS$", audioOutputParam);
	params.Replace("$VIDEO_INPUT_PARAMS$", videoInputParam);
	params.Replace("$VIDEO_OUTPUT_PARAMS$", videoOutputParam);
	params.Replace("$SDP_PATH$", sdpPath);

	return params;
}







