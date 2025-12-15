// FFParamsTemplate.cpp: implementation of the CFFParamsTemplate class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "FFParamsTemplate.h"
#include "FFParamsUtil.h"
#include "exprParser.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CFFParamsTemplate::CFFParamsTemplate()
{
	SetDefaultValues();
}

CFFParamsTemplate::~CFFParamsTemplate()
{
	FreeTemplate();
}

HRESULT CFFParamsTemplate::Load(CArchive& ar)
{
	CString stringa, nome;
	int i;
	if((ar.ReadString(stringa))&&(stringa!="*TEMPLATE*"))
		return E_FAIL;

	while((ar.ReadString(stringa))&&(stringa!="*ENDTEMPLATE*"))
	{
		//Cerco un commento all'inizio della stringa
		i = stringa.FindOneOf("@/\\");
		if(i==0)
			continue;

		if(stringa=="*CODEC*")
		{
			CFFParamsCodec* newCodec = new CFFParamsCodec();
			newCodec->Load(ar);
			this->m_codecMap.Add(newCodec->m_id, newCodec);
			continue;
		}

		i = stringa.Find("=");
		if(i<=0)
			continue;
		nome = stringa.Left(i);
		stringa = stringa.Right(stringa.GetLength()-i-1);

		if(nome=="NAME")
		{
			m_name = stringa;
		}

	}
	try
	{
		ar.Close();
	}catch(...){}
	return 0;
}




void CFFParamsTemplate::FreeTemplate()
{
	try
	{
		for(int i=m_codecMap.GetSize()-1; i>=0; i--)
		{
			CFFParamsCodec * t_pInput = m_codecMap.GetValueAt(i);
			if( t_pInput )
			{
				delete t_pInput;
				t_pInput = NULL;
			}
		}
	}
	catch(...){}
	try
	{
		m_codecMap.RemoveAll();
	}
	catch(...){}
	SetDefaultValues();
}

CFFParamsCodec* CFFParamsTemplate::GetCodecAt(int i)
{
	CFFParamsCodec * t_pCodec = NULL;

	if(i<m_codecMap.GetSize())
	{
		t_pCodec = m_codecMap.GetValueAt( i );
		if( t_pCodec )
		{
			return t_pCodec;
		}
	}
	return NULL;
}

CFFParamsCodec* CFFParamsTemplate::GetCodec(CString codecID)
{
	if(codecID=="")
		return NULL;
	CFFParamsCodec * t_pCodec = NULL;

	t_pCodec = m_codecMap.Lookup(codecID);
	if( t_pCodec )
	{
		return t_pCodec;
	}
	return NULL;

}

bool CFFParamsTemplate::GetCodecInfo(int index, CString &sId, CString &sCodec, CString &sCodecDescription, bool bAvoidDuplicate)
{
	CFFParamsCodec * t1_pCodec = NULL;
	CFFParamsCodec * t2_pCodec = NULL;
	CString cdc1, desc1, id;
	CString cdc2, desc2;
	bool duplicated = false;

	if(index<m_codecMap.GetSize())
	{
		t1_pCodec = m_codecMap.GetValueAt( index );
		if( t1_pCodec )
		{
			id = t1_pCodec->m_id;
			cdc1 = t1_pCodec->GetCodec();
			desc1 = t1_pCodec->GetCodecDescription();

			if(bAvoidDuplicate)
			{
				for(int j=0; j<m_codecMap.GetSize(); j++)
				{
					if(index <= j)
						continue;
					t2_pCodec = m_codecMap.GetValueAt( j );
					if( t2_pCodec )
					{
						cdc2 = t2_pCodec->GetCodec();
						desc2 = t2_pCodec->GetCodecDescription();
						if((cdc1 == cdc2)&&(desc1 == desc2))
						{
							duplicated = true;
							break;
						}
					}
				}
			}
			if(!duplicated){
				sId = id;
				sCodec = cdc1;
				sCodecDescription = desc1;
				return true;
			}
			return false;
		}
	}
	return false;
}

bool CFFParamsTemplate::GetTransmissionInfo(int index, CString &sId, CString &sTransmission, CString &sTransmissionDescription, bool bAvoidDuplicate)
{
	CFFParamsCodec * t_pCodec = NULL;
	CString tx1, desc1, id;
	CString tx2, desc2;
	bool duplicated = false;

	if(index<m_codecMap.GetSize())
	{
		t_pCodec = m_codecMap.GetValueAt( index );
		if( t_pCodec )
		{
			id = t_pCodec->m_id;
			tx1 = t_pCodec->GetTransmission();
			desc1 = t_pCodec->GetTransmissionDescription();

			if(bAvoidDuplicate)
			{
				for(int j=0; j<m_codecMap.GetSize(); j++)
				{
					if(index <= j)
						continue;
					CFFParamsCodec * t1_pCodec = m_codecMap.GetValueAt( j );
					if( t1_pCodec )
					{
						tx2 = t1_pCodec->GetTransmission();
						desc2 = t1_pCodec->GetTransmissionDescription();
						if((tx1 == tx2)&&(desc1 == desc2))
						{
							duplicated = true;
							break;
						}
					}
				}
			}
			if(!duplicated){
				sId = id;
				sTransmission = tx1;
				sTransmissionDescription = desc1;
				return true;
			}
			return false;
		}
	}
	return false;
}

bool CFFParamsTemplate::GetTemplateInfo(int index, CString &sId, CString &sDescription, CString &sCodec, CString &sCodecDescription, CString &sAgent, CString &sTransmission, CString &sTransmissionDescription)
{
	CFFParamsCodec * t_pCodec = NULL;

	if(index<m_codecMap.GetSize())
	{
		t_pCodec = m_codecMap.GetValueAt( index );
		if( t_pCodec )
		{
			sId = t_pCodec->m_id;
			sDescription = t_pCodec->GetDescription();
			sCodec = t_pCodec->GetCodec();
			sCodecDescription = t_pCodec->GetCodecDescription();
			sAgent = t_pCodec->GetAgent();
			sTransmission = t_pCodec->GetTransmission();
			sTransmissionDescription = t_pCodec->GetTransmissionDescription();
			return true;
		}
	}
	return false;
}
bool CFFParamsTemplate::GetTemplateInfo(CString codecID, CString &sDescription, CString &sCodec, CString &sCodecDescription, CString &sAgent, CString &sTransmission, CString &sTransmissionDescription)
{
	CFFParamsCodec * t_pCodec = NULL;
	t_pCodec = GetCodec(codecID);
	if( t_pCodec )
	{
		sDescription = t_pCodec->GetDescription();
		sCodec = t_pCodec->GetCodec();
		sCodecDescription = t_pCodec->GetCodecDescription();
		sAgent = t_pCodec->GetAgent();
		sTransmission = t_pCodec->GetTransmission();
		sTransmissionDescription = t_pCodec->GetTransmissionDescription();
		return true;
	}
	return false;
}


CString CFFParamsTemplate::GetCodecSdp(CString codecID, CString videoAddressDest, CString videoPortDest, CString width, CString height, CString bitrate, CString framerate, CString gop, bool hasAudio, CString audioPortDest)
{
	if(codecID=="")
		return "";
	bool defaultCodec=true;
	CFFParamsCodec* pCodec = NULL;
	pCodec = GetCodec(codecID);
	if(pCodec!=NULL)
		defaultCodec=false;
	else
	{
		pCodec = new CFFParamsCodec();
	}

	CString sdp = pCodec->GetSdp(videoAddressDest, videoPortDest, width, height, bitrate, framerate, gop, hasAudio, audioPortDest);
	if(defaultCodec)
		delete pCodec;

	while(ExprParser::EvaluateExpression(sdp))
	;
	EvaluateFunctions(sdp);

	return sdp;
}



CString CFFParamsTemplate::GetCodecFFParams(CString codecID, CString videoDirectshowSource, CString videoAddressDest, CString videoPortDest, CString width, CString height, CString bitrate, CString framerate, CString gop, bool hasAudio, CString audioDirectshowSource, CString audioPortDest, CString sdpPath)
{
	if(codecID=="")
		return "";
	bool defaultCodec=true;
	CFFParamsCodec* pCodec = NULL;
	pCodec = GetCodec(codecID);
	if(pCodec!=NULL)
		defaultCodec=false;
	else
	{
		pCodec = new CFFParamsCodec();
	}

	CString params = pCodec->GetFFParams(videoDirectshowSource, videoAddressDest, videoPortDest, width, height, bitrate, framerate, gop, hasAudio, audioDirectshowSource, audioPortDest, sdpPath);
	if(defaultCodec)
		delete pCodec;

	while(ExprParser::EvaluateExpression(params))
		;
	while(EvaluateFunctions(params))
		;

	return params;
}

bool CFFParamsTemplate::EvaluateFunctions(CString &str)
{
	if(str=="")
		return false;

	bool res = false;
	res |= CFFParamsUtil::EvaluateFunction("trimCR", str);
	res |= CFFParamsUtil::EvaluateFunction("trimLF", str);
	res |= CFFParamsUtil::EvaluateFunction("trimEOL", str);
	res |= CFFParamsUtil::EvaluateFunction("trimRight", str);
	res |= CFFParamsUtil::EvaluateFunction("trimLeft", str);
	res |= CFFParamsUtil::EvaluateFunction("LF2CRLF", str);
	res |= CFFParamsUtil::EvaluateFunction("escape", str);
	res |= CFFParamsUtil::EvaluateFunction("round", str);
	res |= CFFParamsUtil::EvaluateFunction("floor", str);
	res |= CFFParamsUtil::EvaluateFunction("ceil", str);
	res |= CFFParamsUtil::EvaluateFunction("trunc", str);
	return res;
}

void CFFParamsTemplate::SetDefaultValues()
{
	m_name="";
}

void CFFParamsTemplate::GetCodecProperties(CString codecID, bool &bHasSdp, bool &bExternalSdp, bool &bVideoOnly)
{
	bool defaultCodec=true;
	CFFParamsCodec* pCodec = NULL;
	pCodec = GetCodec(codecID);
	if(pCodec!=NULL)
		defaultCodec=false;
	else
	{
		pCodec = new CFFParamsCodec();
	}


	bHasSdp = pCodec->HasSdp();
	bExternalSdp = pCodec->HasExternalSdp();
	bVideoOnly = pCodec->HasVideoOnly();
	if(defaultCodec)
		delete pCodec;
}

