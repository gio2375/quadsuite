// FFParamsTemplate.h: interface for the CFFParamsTemplate class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_FFSTREAMTEMPLATE_H__708385B4_E888_4CE6_83B5_012B9DB87A35__INCLUDED_)
#define AFX_FFSTREAMTEMPLATE_H__708385B4_E888_4CE6_83B5_012B9DB87A35__INCLUDED_

#include "stdafx.h"

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "FFParamsCodec.h"
#include "FFParamsUtil.h"

typedef CSimpleMap<CString /*CodecID*/,CFFParamsCodec* /*InputObject*/> CFFParamsCodecMap; 

class DLLEXPORT CFFParamsTemplate  
{
public:
	static CString GenerateUuid(){return CFFParamsUtil::GenerateUuid();};
	bool EvaluateFunctions(CString &str);

	
	void GetCodecProperties(CString codecID, bool &bHasSdp, bool &bExternalSdp, bool &bVideoOnly);
	CString GetCodecFFParams(CString codecID, CString videoDirectshowSource, CString videoAddressDest, CString videoPortDest, CString width = "1024", CString height = "576", CString bitrate = "2000", CString framerate = "25", CString gop = "50", bool hasAudio = false, CString audioDirectshowSource = "", CString audioPortDest = "", CString sdpPath = "");
	CString GetCodecSdp(CString codecID, CString videoAddressDest, CString videoPortDest, CString width = "1024", CString height = "576", CString bitrate = "2000", CString framerate = "25", CString gop = "50", bool hasAudio = false, CString audioPortDest = "");

	CFFParamsCodec* GetCodec(CString codecID);
	CFFParamsCodec* GetCodecAt(int i);
	int GetNumCodecs(){return m_codecMap.GetSize();};
	bool GetCodecInfo(int index, CString &sId, CString &sCodec, CString &sCodecDescription, bool bAvoidDuplicate = true);
	bool GetTransmissionInfo(int index, CString &sId, CString &sTransmission, CString &sTransmissionDescription, bool bAvoidDuplicate = true);
	bool GetTemplateInfo(int index, CString &sId, CString &sDescription, CString &sCodec, CString &sCodecDescription, CString &sAgent, CString &sTransmission, CString &sTransmissionDescription);
	bool GetTemplateInfo(CString codecID, CString &sDescription, CString &sCodec, CString &sCodecDescription, CString &sAgent, CString &sTransmission, CString &sTransmissionDescription);

	CString m_name;

	CFFParamsCodecMap m_codecMap;

	CFFParamsTemplate();
	virtual ~CFFParamsTemplate();

	void FreeTemplate();
	HRESULT Load(CArchive& ar);

private:
	void SetDefaultValues();


};

#endif // !defined(AFX_FFSTREAMTEMPLATE_H__708385B4_E888_4CE6_83B5_012B9DB87A35__INCLUDED_)
