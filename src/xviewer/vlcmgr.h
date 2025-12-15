#pragma once

#include "stdafx.h"
#include "xviewer_common.h"
#include "xml/rapidxml.hpp"
#include "xml/rapidxml_utils.hpp"


/*
void ViewMpeg1Rtp()
{
	if(g_config.rtpPort <= 0)
		return S_FALSE;

//ShowViewerBox();
//StartHeartbeatThread();
//return S_OK;

	CString opt;
	opt.Format("udp://@:%d", g_params.rtpPort);
	AT_LOG_TRACE( "CXViewerDlg", "ViewMpeg1Rtp", "", opt );
	g_VLCPlayer.OpenMedia(opt); 

	TRACE("video width=%d, height=%d\n", g_VLCPlayer.GetVideoWidth(), g_VLCPlayer.GetVideoHeight());

	g_VLCPlayer.AddOption("access=access_udp"); 
	g_VLCPlayer.AddOption("udp-caching=500"); 
	g_VLCPlayer.AddOption("demux=avformat"); 
	g_VLCPlayer.AddOption("ffmpeg-mux=C:\\prd\\FFmpeg\\ffmpeg.exe"); 
	g_VLCPlayer.AddOption("ffmpeg-fast"); 
//	g_VLCPlayer.AddOption("no-prefer-system-codecs"); 
	g_VLCPlayer.AddOption("codec=avcodec,dmo,quicktime"); 
	g_VLCPlayer.AddOption("no-drop-late-frames"); 
	g_VLCPlayer.AddOption("no-skip-frames"); 
	g_VLCPlayer.AddOption("video-on-top"); 
	
	




//	g_VLCPlayer.AddOption("noaudio"); 
	g_VLCPlayer.AddOption("vvv"); 
	g_VLCPlayer.AddOption("ttl=127"); 


	g_VLCPlayer.AddOption("no-video-title-show");        
//	g_VLCPlayer.AddOption("sout-all");        
//	g_VLCPlayer.AddOption("sout-keep");        
	g_VLCPlayer.AddOption("no-video-deco"); 

//	if(g_params.hwAcceleration==false)
		g_VLCPlayer.AddOption("no-overlay"); 

	g_VLCPlayer.AddOption("monitor-par=-1"); 

	AddLabel();

	StartHeartbeatThread();

	
	g_VLCPlayer.Play();

	return S_OK;
}



void StartHeartbeatThread()
{
	if((g_config.hbAdr!="")&&(g_config.hbPort>0)&&(g_config.hbMsg!=""))
	{
		HEARTBEATSTRUCT * pHS;
		pHS = new HEARTBEATSTRUCT;
		pHS->address = g_params.hbAdr;
		pHS->port = g_params.hbPort;
		pHS->msg = g_params.hbMsg;
		pHS->timeout = 5;
		CWinThread* pThread;
		pThread=NULL;
		pThread = AfxBeginThread(UDPClientThreadProc, (LPVOID)pHS, THREAD_PRIORITY_NORMAL);
		pThread->m_bAutoDelete=TRUE;

		AT_LOG_TRACE("CXViewerDlg", "StartHeartbeatThread", "UDP client for heartbeat started", "");
	}

}

UINT UDPClientThreadProc(LPVOID pParam)
{
	HEARTBEATSTRUCT * pHS = (HEARTBEATSTRUCT*) pParam;
	std::string address = pHS->address;
	int port = pHS->port;
	std::string heartbeat_msg = pHS->msg;
	int timeout = pHS->timeout;
	delete pHS;
	if(port <= 0)
	{
		AT_LOG_ERROR( "UDPClientThreadProc", "", "", "wrong port configuration" );
		return 1;
	}
	else if(timeout <= 0)
	{
		AT_LOG_ERROR( "UDPClientThreadProc", "", "", "wrong timeout configuration" );
		return 1;
	}
	AT_LOG_TRACE( "UDPClientThreadProc", "", "", "starting UDP client" );
	CUDPClient* p_hbclient = new CUDPClient(port, address);


	double last_heartbeat = 0.0;

	while(!g_bExit)
	{
		if (p_hbclient && gettimer() > last_heartbeat + timeout) 
		{
			try 
			{
				p_hbclient->send(heartbeat_msg.c_str(), heartbeat_msg.size());
			}
			catch (...) {
			}
			last_heartbeat = gettimer();
		}
		Sleep(50);
	}

	delete p_hbclient;
	return 0;
}
*/


void VLC_StartMedia(CVlcPlayer* pPlayer)
{
 	LOG_INFO( "VLC_StartMedia");

	if(g_config.bIsSplash)
		return;

	if(pPlayer){
		pPlayer->SetPlaylist(false);
		pPlayer->SetUseVlcStats(false);
		pPlayer->SetFile(false);


		if((g_config.bIsPlaylist) && (!g_config.sRtspUrl.empty())){
			pPlayer->SetPlaylist(true);
			pPlayer->SetUrl(g_config.sRtspUrl);
		}else if(( (g_config.codec == CODEC_MPEG4_RTSP) ||
			(g_config.codec == CODEC_H264_RTSP) ||
			(g_config.codec == CODEC_GENERIC_RTSP) ||
			(g_config.codec == CODEC_RTP_MULTICAST)) && (!g_config.sRtspUrl.empty())){
			pPlayer->SetUrl(g_config.sRtspUrl);
			pPlayer->SetUseVlcStats(true);
		}else if((g_config.codec == CODEC_UDP_MULTICAST)&&(!g_config.videoaddress.empty()) && (g_config.videoport > 0)){
//			std::string path = string("udp://@") + g_config.videoaddress + string(":") + CStringUtil::to_string(g_config.videoport);
			std::string path = string("udp://@") + g_config.videoaddress + string(":") + CStringUtil::to_string(g_config.videoport) + string("?pkt_size=1316");
			pPlayer->SetUrl(path);
			pPlayer->SetUseVlcStats(true);
		}else if((g_config.codec == CODEC_GENERIC_FILE) && (!g_config.filename.empty())){
			pPlayer->SetFile(true);
			pPlayer->SetUrl(g_config.filename);
		}else if((g_config.codec == CODEC_MJPEG_RTSP) && (!g_config.sRtspUrl.empty())){
			pPlayer->SetUrl(g_config.sRtspUrl);
		}

		pPlayer->StartMedia();
	}
}

void VLC_ReleaseMedia(CVlcPlayer* pPlayer)
{
 	LOG_INFO( "VLC_ReleaseMedia");
	if(pPlayer)
		pPlayer->ReleaseMedia();
}

void VLC_StopMedia(CVlcPlayer* pPlayer)
{
 	LOG_INFO( "VLC_StopMedia");
	if(pPlayer)
		pPlayer->StopMedia();
	VLC_ReleaseMedia(pPlayer);
}


void VLC_CheckStateByStats(CVlcPlayer* pPlayer)
{
	if(pPlayer)
		pPlayer->CheckStateByStats();
}


void VLC_CheckState(CVlcPlayer* pPlayer)
{
	if(pPlayer)
		pPlayer->CheckState();
}

const char* VLC_GetStatus(CVlcPlayer* pPlayer)
{
	if(pPlayer)
		return pPlayer->GetStatus();
	return "malfunction";
}

void LoadRolling(){
	if(g_config.filename.empty()){
		LOG_INFO( "LoadRolling no");
		return;
	}
 	LOG_INFO( "LoadRolling");
    try
    {
		// Parse the xml into doc 
		rapidxml::file<> xmlFile(g_config.filename.c_str()); // Default template is char
		rapidxml::xml_document<> doc;
		doc.parse<0>(xmlFile.data());//parse_default 
		
		LOG_DEBUG( "loading rolling from %s [size: %d bytes]", g_config.filename.c_str(), xmlFile.size());
		

		bool isUTF8=true;
		rapidxml::xml_attribute<> * encoding = doc.first_attribute("encoding");
		if(encoding != NULL){
			std::string t_encoding = std::string(encoding->value());
			if((t_encoding.find("utf-8") == string::npos)&&
				(t_encoding.find("UTF-8") == string::npos)){
				isUTF8=false;
				LOG_DEBUG( "encoding is not UTF-8 [encoding %s]", t_encoding.c_str());
			}
		}
		g_ctx.rollinglist.clear();
				
		rapidxml::xml_node<> * root_node;

		// Find our root node
		root_node = doc.first_node("TLCLIST");
		if(root_node)
		{
			bool b_addindex = false;
			rapidxml::xml_attribute<> * addindex = root_node->first_attribute("addindex");
			if(addindex != NULL){
				b_addindex = (std::string(addindex->value()) == std::string("1"));
			}

			// Iterate over the <TLC> nodes
			rapidxml::xml_node<> * tlc_node = root_node->first_node("TLC");
			for ( ; tlc_node; tlc_node = tlc_node->next_sibling())
			{
				ROLLINGITEMSTRUCT roll;
				rapidxml::xml_attribute<> * url = tlc_node->first_attribute("url");
				if(url == NULL){
					continue;
				}
				std::string t_url = std::string(url->value());
				roll.url = t_url;

				rapidxml::xml_attribute<> * c_tel = tlc_node->first_attribute("c_tel");
				std::string t_c_tel = "";
				if(c_tel != NULL){
					t_c_tel = std::string(c_tel->value());
				}
				roll.c_tel = t_c_tel;
				
				rapidxml::xml_attribute<> * t_des = tlc_node->first_attribute("t_des");
				std::string t_t_des = "";
				if(t_des != NULL){
					t_t_des = std::string(t_des->value());
				}
				roll.label = t_t_des;
//				url_decode(roll.label);


				rapidxml::xml_attribute<> * tunnel_url = tlc_node->first_attribute("tunnel_url");
				std::string t_tunnel_url;
				if(tunnel_url != NULL){
					t_tunnel_url = std::string(tunnel_url->value());
					roll.tunnel_url = t_tunnel_url;
				}
				
				rapidxml::xml_attribute<> * duration = tlc_node->first_attribute("duration");
				std::string t_duration = std::string("60");
				if(duration != NULL){
					t_duration = std::string(duration->value());
				}
				try{
					roll.duration = atoi(t_duration.c_str());
				}catch(...){
					roll.duration = 60;
				}

				roll.addindex = b_addindex;

				LOG_DEBUG( "<TLC c_tel='%s' url='%s' duration='%s' t_des='%s' tunnel_url='%s' addindex='%d'>", t_c_tel.c_str(), t_url.c_str(), t_duration.c_str(), t_t_des.c_str(), t_tunnel_url.c_str(), b_addindex);

				g_ctx.rollinglist.push_back(roll);
			}
		}	
		doc.clear();
    }
    catch (const std::runtime_error& e)
    {
 		LOG_ERROR("LoadRolling [%s]. Runtime error: %s", g_config.filename.c_str(), e.what());
		return;
    }
    catch (const rapidxml::parse_error& e)
    {
 		LOG_ERROR("LoadRolling [%s]. Parse error: %s", g_config.filename.c_str(), e.what());
		return;
    }
    catch (const std::exception& e)
    {
 		LOG_ERROR("LoadRolling [%s]. Error: %s", g_config.filename.c_str(), e.what());
		return;
    }
    catch (...)
    {
 		LOG_ERROR("LoadRolling [%s]. An unknown error occurred", g_config.filename.c_str());
		return;
    }

}