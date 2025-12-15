// FFParamsUtil.cpp: implementation of the CFFParamsUtil class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "FFParamsUtil.h"
#include <math.h>

#ifdef WIN32
  
// disable warnings about long names
  #pragma warning( disable : 4786)

#endif
#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CFFParamsUtil::CFFParamsUtil()
{

}

CFFParamsUtil::~CFFParamsUtil()
{

}

CString CFFParamsUtil::GetFilename(CString filepath)
{
	CString filename = "";
	if(filepath == "")
		return filename;

	int sl = filepath.ReverseFind('\\');
	if(sl < 0)
	{
		filename = filepath;
		return filename;
	}
	filename = filepath.Right(filepath.GetLength() - sl - 1);
	return filename;
}

CString CFFParamsUtil::GetFiletitle(CString filepath, CString extension)
{
	if(filepath == "")
		return "";
	CString filename = CFFParamsUtil::GetFilename(filepath);
	CString filetitle = "";
	if(extension == "")
	{
		//si assume un'estenzione di 3; es: ".avi"
		if(filename.GetLength() > 4)
			filetitle = filename.Left(filename.GetLength()-4);
		else
			return filename;
	}
	else
	{
		filetitle = filename.Right(filename.GetLength()-extension.GetLength());
		if(filetitle == extension)
			filetitle = filename.Left(filename.GetLength()-extension.GetLength());
		else
			return filename;
	}
	return filetitle;
}

CString CFFParamsUtil::GetStringFromXmlElement(CString xml, CString elementName, CString defaultValue)
{
	if((xml=="")||(elementName==""))
		return defaultValue;
	int indice = xml.Find("<"+elementName+">");
	if(indice >= 0)
	{
		CString value = xml.Right(xml.GetLength()-indice-elementName.GetLength()-2);
		indice = value.Find("</"+elementName+">");
		if(indice >= 0)
			return value.Left(indice);
		else
			return defaultValue;
	}
	return defaultValue;
}

int CFFParamsUtil::GetIntFromXmlElement(CString xml, CString elementName, int defaultValue)
{
	if((xml=="")||(elementName==""))
		return defaultValue;
	int indice = xml.Find("<"+elementName+">");
	if(indice >= 0)
	{
		CString value = xml.Right(xml.GetLength()-indice-elementName.GetLength()-2);
		indice = value.Find("</"+elementName+">");
		if(indice >= 0)
			return atoi(value.Left(indice));
		else
			return defaultValue;
	}
	return defaultValue;
}

double CFFParamsUtil::GetDoubleFromXmlElement(CString xml, CString elementName, double defaultValue)
{
	if((xml=="")||(elementName==""))
		return defaultValue;
	int indice = xml.Find("<"+elementName+">");
	if(indice >= 0)
	{
		CString value = xml.Right(xml.GetLength()-indice-elementName.GetLength()-2);
		indice = value.Find("</"+elementName+">");
		if(indice >= 0)
			return atof(value.Left(indice));
		else
			return defaultValue;
	}
	return defaultValue;
}

CString CFFParamsUtil::Frames2Time(long frm, double frmrate)
{
	CString time = "00:00:00.000";
	if((frm <= 0)||(frmrate<=0.0))
		return time;
	long t;
	int hh, mm;
	double ss, x;
	x = frm / frmrate;	//num tot di sec. con i millisec.
	t = (long) x;		//num tot di sec. senza i millisec.
	t = t / 60;
	mm = t % 60;
	hh = t / 60;
	ss = x - (hh*3600) - (mm*60);

	time.Format("%02d:%02d:%06.3f", hh, mm, ss);

	return time;
}

CString CFFParamsUtil::GenerateUuid(){
	CString t_uuid;
	UUID uuid;
	::ZeroMemory(&uuid, sizeof(UUID));

	::UuidCreate(&uuid);

    char* buffer;
    if (UuidToString(&uuid, (RPC_CSTR*)&buffer) == RPC_S_OK){
		t_uuid = CString(buffer);
        RpcStringFree((RPC_CSTR*)&buffer);
    }
	return t_uuid;

}

CString CFFParamsUtil::EscapeString(CString s)
{
   CString sb="";
   int n = s.GetLength();
   for (int i = 0; i < n; i++) {
      char ch = s.GetAt(i);
		if ( ((ch >= '0') && (ch <= '9')) ||
			 ((ch >= 'a') && (ch <= 'z')) ||
			 ((ch >= 'A') && (ch <= 'Z')) ||
			 (ch == ':') || 
			 (ch == '/') || 
			 (ch == '.') || 
			 (ch == ' ') || 
			 (ch == ',') || 
			 (ch == '?') || 
			 (ch == '-') || 
			 (ch == '_') || 
			 (ch == '(') || 
			 (ch == ')') || 
			 (ch == '[') || 
			 (ch == ']') || 
			 (ch == '{') || 
			 (ch == '}') || 
			 (ch == '#') || 
			 (ch == '+') || 
			 (ch == '*') || 
			 (ch == '^') || 
			 (ch == '%') || 
			 (ch == '!') || 
			 (ch == '|') || 
			 (ch == '=') ){
			 
			 sb += ch;
		}else{
			int ci = (int)ch;
			switch (ci) {
				case 0x0D: sb+=("&#xD;"); break;
				case 0x0A: sb+=("&#xA;"); break;
				case (int)'<': sb+=("&lt;"); break;
				case (int)'>': sb+=("&gt;"); break;
				case (int)'&': sb+=("&amp;"); break;
				case (int)'"': sb+=("&quot;"); break;
				case (int)'à': sb+=("&agrave;");break;
				case (int)'À': sb+=("&Agrave;");break;
				case (int)'â': sb+=("&acirc;");break;
				case (int)'Â': sb+=("&Acirc;");break;
				case (int)'ä': sb+=("&auml;");break;
				case (int)'Ä': sb+=("&Auml;");break;
				case (int)'å': sb+=("&aring;");break;
				case (int)'Å': sb+=("&Aring;");break;
				case (int)'æ': sb+=("&aelig;");break;
				case (int)'Æ': sb+=("&AElig;");break;
				case (int)'ç': sb+=("&ccedil;");break;
				case (int)'Ç': sb+=("&Ccedil;");break;
				case (int)'é': sb+=("&eacute;");break;
				case (int)'É': sb+=("&Eacute;");break;
				case (int)'è': sb+=("&egrave;");break;
				case (int)'È': sb+=("&Egrave;");break;
				case (int)'ê': sb+=("&ecirc;");break;
				case (int)'Ê': sb+=("&Ecirc;");break;
				case (int)'ë': sb+=("&euml;");break;
				case (int)'Ë': sb+=("&Euml;");break;
				case (int)'ï': sb+=("&iuml;");break;
				case (int)'Ï': sb+=("&Iuml;");break;
				case (int)'ô': sb+=("&ocirc;");break;
				case (int)'Ô': sb+=("&Ocirc;");break;
				case (int)'ö': sb+=("&ouml;");break;
				case (int)'Ö': sb+=("&Ouml;");break;
				case (int)'ø': sb+=("&oslash;");break;
				case (int)'Ø': sb+=("&Oslash;");break;
				case (int)'ß': sb+=("&szlig;");break;
				case (int)'ù': sb+=("&ugrave;");break;
				case (int)'Ù': sb+=("&Ugrave;");break;         
				case (int)'û': sb+=("&ucirc;");break;         
				case (int)'Û': sb+=("&Ucirc;");break;
				case (int)'ü': sb+=("&uuml;");break;
				case (int)'Ü': sb+=("&Uuml;");break;
				case (int)'®': sb+=("&reg;");break;         
				case (int)'©': sb+=("&copy;");break;   
				case (int)'€': sb+=("&euro;"); break;
				// be carefull with this one (non-breaking whitee space)
				case (int)' ': sb+=("&nbsp;");break;         

				default:  
					{ 
						char tmp[10];
						sprintf_s(tmp, "&#%d;", ch&0x0FF);
						sb+= tmp;
						break;
					}
			}
		}


   }
   return sb;
}

bool CFFParamsUtil::EvaluateFunction(CString funcName, CString &str)
{
	if(funcName=="")
		return false;
	if(str=="")
		return false;
	try
	{
		CString toSearch;
		toSearch.Format("<FUNCTION_%s>", funcName);
		int i = str.Find(toSearch);
		if(i < 0)
			return false;
		CString before, funct, after;
		before = str.Left(i);
		funct = str.Right(str.GetLength()-i-11-funcName.GetLength());
		toSearch.Format("</FUNCTION_%s>", funcName);
		i = funct.Find(toSearch);
		if(i < 0)
			return false;
		after = str.Right(funct.GetLength()-i-12-funcName.GetLength());
		funct = funct.Left(i);

		CString result;
		if(funcName=="trimCR")
		{
			funct.Trim('\r');
			result = funct;

		}
		else if(funcName=="trimLF")
		{
			funct.Trim('\n');
			result = funct;

		}
		else if(funcName=="trimEOL")
		{
			funct.Trim("\r\n");
			result = funct;

		}
		else if(funcName=="LF2CRLF")
		{
			funct.Replace("\n", "\r\n");
			result = funct;

		}
		else if(funcName=="trimRight")
		{
			result = "";
			after = "";
		}
		else if(funcName=="trimLeft")
		{
			before = "";
			result = "";
		}
		else if (funcName=="escape")
		{
			result=CFFParamsUtil::EscapeString(funct);
		}
		else if (funcName=="round")
		{
			try{
				double db = atof(funct);
				result.Format("%d", floor(db + 0.5));
			}catch(...){result="error";}
		}
		else if (funcName=="floor")
		{
			try{
				double db = atof(funct);
				result.Format("%d", floor(db));
			}catch(...){result="error";}
		}
		else if (funcName=="ceil")
		{
			try{
				double db = atof(funct);
				result.Format("%d", ceil(db));
			}catch(...){result="error";}
		}
		else if (funcName=="trunc")
		{
			try{
				double db = atof(funct);
				int res=0;
				if(db>0) 
					res = floor(db);
				else
					res = ceil(db);
				result.Format("%d", res);
			}catch(...){result="error";}
		}
		else
			return false;
//		TRACE("FunctionParser::EvaluateFunction [%s]\n",  result);
		str = before + result + after;
	}catch(...)
	{
		return false;
	}
	return true;
}

CString CFFParamsUtil::LoadElement(CArchive& ar, CString endtag)
{
	CString stringa, nome, element;
	int i;
	element = "";
	if(endtag=="")
		return element;

	while((ar.ReadString(stringa))&&(stringa!=endtag))
	{
		//Cerco un commento all'inizio della stringa
		i = stringa.FindOneOf("@/\\");
		if(i==0)
			continue;

		//se viene trovata la direttiva {CRLF} si inserisce \r\n
		if(stringa.Replace("{CRLF}", "") != 0)
			stringa += "\r\n";
		//se non viene trovata la direttiva {noLF} si inserisce il line-feed
		else if(stringa.Replace("{noLF}", "") == 0)
			stringa += "\n";

		element += stringa;
	}

	return element;
}