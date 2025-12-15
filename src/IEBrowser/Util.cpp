// Util.cpp: implementation of the CUtil class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Util.h"

using namespace std;


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CUtil::CUtil()
{

}

CUtil::~CUtil()
{

}

CString CUtil::toHexEscape(char val) {
	CString buf = "";
	buf.Format("%%%X", val&0x0FF);
	return buf;
}

char CUtil::fromHexEscape(const CString aString) {
	unsigned int res = 0;
	sscanf(aString, "%X", &res);
	return static_cast<char>(res);
}

CString CUtil::encodeURI(CString& aString) {
	if(aString=="")
		return "";
	char notallowed[] = ";/?:@&=+$," // reserved
							"<>#%\"'"    // delimiters
							" {}|\\^[]`"; // unwise
	CString prima = aString;
	CString dopo = "";
	CString p;
	for(int i=0; i< prima.GetLength(); i++)
	{
		p.Format("%c", prima[i]);
		if(((int)((byte)prima[i])<=31)||//caratteri superiori a 0x001F (31)
		   ((int)((byte)prima[i])>=127)||//carattere 0x007F (127)
		   (p.FindOneOf(";/?:@&=+$,<>#%\"' {}|\\^[]`") >= 0))//caratteri non ammessi
		{
			p.Format("%s", CUtil::toHexEscape(prima[i]));
			dopo += p;
		}
		else if((int)((byte)prima[i])==32)//carattere 0x0020 (32) spazio
		{
			p.Format("+");
			dopo += p;
		}
		else
			dopo += prima[i];
	}
	return dopo;
}

void CUtil::url_decode(char *pszDecodedOut, size_t nBufferSize, const char *pszEncodedIn) 
{     
	memset(pszDecodedOut, 0, nBufferSize);      
	enum DecodeState_e     
	{         
		STATE_SEARCH = 0, ///< searching for an ampersand to convert         
		STATE_CONVERTING, ///< convert the two proceeding characters from hex     
	};      
	DecodeState_e state = STATE_SEARCH;      
	for(unsigned int i = 0; i < strlen(pszEncodedIn)-1; ++i)     
	{         
		switch(state)         
		{         
		case STATE_SEARCH:             
			{                 
				if(pszEncodedIn[i] != '%')                 
				{                     
					strncat(pszDecodedOut, &pszEncodedIn[i], 1);                     
					break;                 
				}                  
				// We are now converting                 
				state = STATE_CONVERTING;             
			}             
			break;          
		case STATE_CONVERTING:             
			{                 
				// Conversion complete (i.e. don't convert again next iter)                 
				state = STATE_SEARCH;                  
				// Create a buffer to hold the hex. For example, if %20, this                 
				// buffer would hold 20 (in ASCII)                 
				char pszTempNumBuf[3] = {0};                 
				strncpy(pszTempNumBuf, &pszEncodedIn[i], 2);                  
				// Ensure both characters are hexadecimal                 
				bool bBothDigits = true;                  
				for(int j = 0; j < 2; ++j)                 
				{                     
					if(!isxdigit(pszTempNumBuf[j]))                         
						bBothDigits = false;                 
				}                  
				if(!bBothDigits)                     
					break;                  
				// Convert two hexadecimal characters into one character                 
				int nAsciiCharacter;                 
				sscanf(pszTempNumBuf, "%x", &nAsciiCharacter);                  
				// Ensure we aren't going to overflow                 
				if(strlen(pszDecodedOut) >= nBufferSize)
					return;
				// Concatenate this character onto the output                 
				strncat(pszDecodedOut, (char*)&nAsciiCharacter, 1);                  
				// Skip the next character                 
				i++;             
			}             
			break;         
		}     
	} 
}

void CUtil::url_decode(std::string& URL)
{
	string::size_type idx=0;
	char val, val2, ch;

	substitute("+", URL, " ");
	substitute("&quot;", URL, "\"");
	substitute("&amp;", URL, "&");
	substitute("&gt;", URL, ">");
	substitute("&lt;", URL, "<");
	while ((idx = URL.find("%", idx)) != string::npos) {
		val = URL[idx+1];

		if (val > 'Z') val-=0x20;
		val = val - '0';
		if (val < 0) val=0; 
		if (val > 9) val-=7;
		if (val > 15) val=15;

		val2 = URL[idx+2];
		if (val2 > 'Z') val2-=0x20;
		val2 = val2 - '0';
		if (val2 < 0) val2=0; 
		if (val2 > 9) val2-=7;
		if (val2 > 15) val2=15;

		ch = val*16+val2;
		URL.replace(idx, 3, 1, ch);
		idx += 1;
	}
}

void CUtil::substitute(const string& var, string& orig, const string& val)
{
	string::size_type idx = 0;

	while (idx < orig.size() && (idx = orig.find(var, idx)) != string::npos) {
		orig.replace(idx, var.size(), val);
		idx += val.size();
	}
}

CString CUtil::Escape(CString& aString) {
	if(aString=="")
		return "";
	CString prima = aString;
	CString dopo = "";
	CString p;
	for(int i=0; i< prima.GetLength(); i++)
	{
		p.Format("%s", CUtil::toHexEscape(prima[i]));
		dopo += p;

	}
	return dopo;
}

void CUtil::Unescape(CString &uri)
{
	uri.Replace("&amp;", "&");
	///Ciclo per il controllo dei caratteri
	CString p;
	CString prima = uri;
	CString dopo = "";
	try
	{
		for(int i=0; i< prima.GetLength(); i++)
		{
			if((prima[i] == '%') &&(i < prima.GetLength()-2))
			{
				if(((((int)((byte)prima[i+1])>=48)&&((int)((byte)prima[i+1])<=57)) ||//caratteri numerici (tra 0 e 9)
					(((int)((byte)prima[i+1])>=65)&&((int)((byte)prima[i+1])<=70))) &&//caratteri tra A e F
				   ((((int)((byte)prima[i+2])>=48)&&((int)((byte)prima[i+2])<=57)) ||//caratteri numerici (tra 0 e 9)
					(((int)((byte)prima[i+2])>=65)&&((int)((byte)prima[i+2])<=70))))//caratteri tra A e F
				{
					char hex[5];
					memset(hex, 0x00, sizeof(hex));
					hex[0] = '0';
					hex[1] = 'X';
					hex[2] = prima[i+1];
					hex[3] = prima[i+2];
					int val=0;
					int ret = sscanf(hex, "%X", &val);
					p.Format("%c", val);
					dopo += (char)val;
					i += 2;
				}
				else
					dopo += prima[i];
			}
			else
				dopo += prima[i];
		}
	}
	catch(...)
	{
		return;
	}
	if(dopo.Compare(prima)!=0)
	{
		uri = dopo;
		TRACE("[%s] -> [%s]\n", prima, dopo);
	}
}
