// Util.h: interface for the CUtil class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_UTIL_H__428E2DA8_F960_4369_A938_8DDB36B13EC2__INCLUDED_)
#define AFX_UTIL_H__428E2DA8_F960_4369_A938_8DDB36B13EC2__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <string>


class CUtil  
{
public:
	static CString encodeURI(CString& aString);
	static CString Escape(CString& aString);
	static CString toHexEscape(char val);
	static char fromHexEscape(const CString aString);
	static void Unescape(CString& uri);
	static void url_decode(char *pszDecodedOut, size_t nBufferSize, const char *pszEncodedIn);
	static void url_decode(std::string& URL);
	static void substitute(const std::string& var, std::string& orig, const std::string& val);

	CUtil();
	virtual ~CUtil();

};

#endif // !defined(AFX_UTIL_H__428E2DA8_F960_4369_A938_8DDB36B13EC2__INCLUDED_)
