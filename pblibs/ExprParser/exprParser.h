#ifndef EXPRPARSER_H
#define EXPRPARSER_H

#ifdef WIN32
  
// disable warnings about long names
  #pragma warning( disable : 4786)

#endif

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


class DLLEXPORT ExprParser
  {
  
  public:
	static bool EvaluateExpression(CString &str);

	ExprParser();
	virtual ~ExprParser();


  };  // end of ExprParser




#endif // EXPRPARSER_H

