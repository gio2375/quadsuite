// FFParamsUtil.h: interface for the CFFParamsUtil class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_FFSTREAMUTIL_H__53001A30_2992_43CF_91BB_4756A912F65B__INCLUDED_)
#define AFX_FFSTREAMUTIL_H__53001A30_2992_43CF_91BB_4756A912F65B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

class CFFParamsUtil  
{
public:
	static CString GetFiletitle(CString filepath, CString extension = "");
	static CString GetFilename(CString filepath);
	CFFParamsUtil();
	virtual ~CFFParamsUtil();

	static CString GetStringFromXmlElement(CString xml, CString elementName, CString defaultValue = "");
	static int GetIntFromXmlElement(CString xml, CString elementName, int defaultValue = -1);
	static double GetDoubleFromXmlElement(CString xml, CString elementName, double defaultValue = -1.0);
	static CString Frames2Time(long frm, double frmrate = 25.0);
	static CString GenerateUuid();
	static CString EscapeString(CString s);
	static bool EvaluateFunction(CString funcName, CString &str);
	static CString LoadElement(CArchive& ar, CString endtag);
};

#endif // !defined(AFX_FFSTREAMUTIL_H__53001A30_2992_43CF_91BB_4756A912F65B__INCLUDED_)
