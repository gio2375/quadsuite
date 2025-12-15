#if !defined(EngXmlParser_H)
#define EngXmlParser_H

#include "EngXmlUtil.h"

#include <stdio.h>
#include <algorithm>
#include <string>
#include <sstream>
#include <iostream>
using namespace std;








class CEngXmlParser
{
public:

	static long _parseid;
	
	
	long		_id;

	
	string		_strParse;

	
	char *		_buffer;
	long		_parseLength;

	
	long		_current;

	
	long		_firstTagStart;
	long		_firstTagEnd;

	long		_lastTagStart;
	long		_lastTagEnd;

	long		_nameStart;
	long		_nameEnd;
	long		_attrStart;
	long		_attrEnd;
	long		_valueStart;
	long		_valueEnd;


	CEngXmlParser () :
		_strParse()
	{ 
		clear(); 

		
		_id = _parseid;

		
		_parseid++;
	}

	
	bool create ( const char * buffer, long parseStart, long parseEnd )
	{
		
		if ( !buffer || parseStart < 0 || parseEnd < parseStart )
			return false;

		return create( buffer + parseStart, getLength(parseStart,parseEnd) );
	}	



	bool create ( const char * buffer, long length )
	{
		
		if ( !buffer || length <= 0 )
			return false;

		
		_buffer      = (char *) buffer;
		_parseLength = length;

		
		_current    = 0;

		return true;
	}	

	void release ()
	{

	}

	
	long getCurrent ()
	{
		return _current;
	}

	long getParseLength ()
	{
		return _parseLength;
	}

	long getCurLength ()
	{
		return getOffsetLength(_current);
	}

	long getOffsetLength ( long offset )
	{
		return getLength(offset,_parseLength - 1);
	}


	char * getBufferPos ()
	{
		return _buffer;
	}

	char * getLastBufferPos ()
	{
		return _buffer + _parseLength;
	}

	char * getCurPos ()
	{
		if ( isValid() )
			return _buffer + _current;
		else
			return NULL;
	}

	char * getParseState ( long & parseLength )
	{
		
		if ( !isValid() )
		{
			parseLength = 0;
			return getCurPos();
		}
		
		parseLength = getCurLength();
		
		return getCurPos();
	}

	
	string & str ()
	{
		return _strParse;
	}

	
	void reset ()
	{
		resetTagPositions();
	}

	bool isValid ()
	{
		
		if ( !_buffer || _parseLength <= 0 )
			return false;

		
		if ( _current < 0 || _current > _parseLength )
			return false;

		return true;
	}

	void resetTagPositions ( long start=-1 )
	{
		
		_firstTagStart  = start;
		_firstTagEnd	= start;

		_lastTagStart   = start;
		_lastTagEnd	    = start;

		_nameStart	    = start;
		_nameEnd		= start;

		_attrStart      = start;
		_attrEnd        = start;

		_valueStart     = start;
		_valueEnd       = start;
	}
	
	void clear ()
	{
		
		_buffer		 = 0;
		_parseLength = 0;

		
		_current	= 0;

		
		reset();
	}

	
	bool parse ( const char * buffer, long parseStart, long parseEnd )
	{
		
		if ( !create(buffer,parseStart,parseEnd) ) {
			return false;
		}

		return parse();
	}

	bool parse ( const char * buffer, long parseLength )
	{
		
		if ( !create(buffer,parseLength) ) {
			return false;
		}
		return parse();
	}

	bool parse () 
	{
		
		_firstTagStart = _current;
		_firstTagEnd   = _current;

		_lastTagStart  = _current;
		_lastTagEnd    = _current;

				     
		
		long first = find( idTagLeft, _current );

		if ( first == -1 ){
			return false;
		}


		
		long last  = find( idTagRight, first );
		if ( last == -1  )
			return false;

		
		_firstTagStart = first;
		_firstTagEnd   = last;

		
		if ( !parseName() )
			return false;

		
		parseAttributes();

		
		if ( hasNullTag() )
		{
			
			_current  = _firstTagEnd + idTagRightLength;

			
			return true;
		}		

		
		string endTag;
		endTag  = idTagEnd;
		endTag += getName();
		endTag += idTagRight;

		
		first = find( endTag, last );
		if ( first == -1 )
			return false;

		
		_lastTagStart = first;
		_lastTagEnd   = first + (long)endTag.size();

		
		if ( !hasNullTag() )
			parseValue();

		
		
		
		
		long pos = find( idTagLeft, _lastTagEnd );
		if ( pos != -1 )
			_current = pos;
		else
			_current = _lastTagEnd;


		return true;
	}

	bool parse ( string & name,
				 string & value,
				 string & attributes,
				 long & current )
	{

		return true;
	}



	

	bool hasNullTag ()
	{
		
		char * buffer = _buffer + _firstTagEnd - 1;

		
		if ( *buffer == '/' && *(buffer+1) == '>' )
			return true;
		else
			return false;
	}

	
	
	
	
	

protected:

	
	bool parseName ()
	{
		
		if ( _firstTagStart < 0 ||  _firstTagEnd < 0 ||
			 _firstTagEnd <= _firstTagStart )
		{
			_nameStart = -1;
			_nameEnd   = -1;
			return false;
		}

		
		_nameStart = _firstTagStart + idTagLeftLength;
		_nameEnd   = _firstTagEnd - 1;

		
		
		if ( hasNullTag() )
			_nameEnd -= 1;

		
		long last = find(' ',_nameStart, getNameLength());
		if ( last != -1 )
		{
			
			
			_nameEnd = last - 1;
		}

		return true;
	}

	bool parseName ( string & name )
	{
		
		if ( !parseName() )
			return false;

		name = getName();

		return true;
	}

	
	bool parseAttributes ()
	{
		
		_attrStart = -1;
		_attrEnd   = -1;

		
		long tagLength  = getTagLength();
		long nameLength = getNameLength();
		if ( tagLength <= 0 || nameLength <= 0 )
			return 0;

		
		
		
		long diff = getTagLength() - getNameLength();

		switch ( diff )
		{
			
			case 0:
			case 1:
			case 2:
				return false;

			
			case 3:
				return false;
		}

		
		_attrStart = _nameEnd + 2;

		
		
		_attrEnd = _firstTagEnd - 1;
		if ( hasNullTag() )
			_attrEnd -= -1;

		return true;
	}

	bool parseAttributes ( string & attributes )
	{
		
		if ( !parseAttributes() )
			return false;

		attributes = getAttributes();

		return true;
	}


	
	bool parseValue ()
	{
		
		if ( _firstTagStart < 0 ||  _lastTagEnd < 0 ||
			 _lastTagEnd <= _firstTagStart )
		{
			_valueStart = -1;
			_valueEnd   = -1;
			return false;
		}

		
		_valueStart = _firstTagEnd + 1;
		_valueEnd   = _lastTagStart - 1;

		return true;
	}


	bool parseValue ( string & value )
	{
		
		if ( !parseValue() )
			return false;

		value = getValue();

		return true;
	}

public:

	
	char * getNamePos ()
	{
		if ( hasName() )
			return _buffer + _nameStart;
		else
			return NULL;
	}

	bool hasName ()
	{
		if ( getNameLength() > 0 )
			return true;
		else
			return false;
	}

	long getNameLength ()
	{
		long length = getLength(_nameStart,_nameEnd);
		return length;
	}


	string getName ()
	{
		
		long length = getNameLength();

		
		
		if ( length <= 0 )
			return string("");
		else
			return substr(_nameStart,length);
	}


	
	char * getAttributesPos ()
	{
		if ( hasAttributes() )
			return _buffer + _attrStart;
		else
			return NULL;
	}

	bool hasAttributes ()
	{
		if ( getValueLength() > 0 )
			return true;
		else
			return false;
	}

	long getAttributesLength ()
	{
		long length = getLength(_attrStart,_attrEnd);
		return length;
	}

	string getAttributes ()
	{
		
		long length = getAttributesLength();

		
		
		if ( length <= 0 )
			return string("");
		else
			return substr(_attrStart,length);
	}

	
	char * getValuePos ()
	{
		if ( hasValue() )
			return _buffer + _valueStart;
		else
			return NULL;
	}

	bool hasValue ()
	{
		if ( getValueLength() > 0 )
			return true;
		else
			return false;
	}

	long getValueLength ()
	{
		long length = getLength(_valueStart,_valueEnd);
		return length;
	}

	string getValue ()
	{
		
		long length = getValueLength();

		
		
		if ( length <= 0 )
			return string("");
		else
			return substr(_valueStart,length);
	}

	char * getValueState ( long & valueLength )
	{
		
		valueLength = getValueLength();

		
		return _buffer + _valueStart;
	}

	bool valueHasTag ()
	{
		
		long pos = find( idTagLeft, _valueStart, getValueLength() );

		
		if ( pos != -1 )
			return true;
		else
			return false;
	}

	
	long getTagLength ()
	{
		long length = getLength( _firstTagStart, _firstTagEnd );
		return length;
	}

	long getLastTagLength ()
	{
		long length = getLength( _lastTagStart, _lastTagEnd );
		return length;
	}

	bool hasTag ()
	{
		if ( getTagLength() > 0 )
			return true;
		else
			return false;
	}

	bool hasLastTag ()
	{
		if ( getLastTagLength() > 0 )
			return true;
		else
			return false;
	}

	char * getTagPos ()
	{
		if ( hasTag() )
			return _buffer + _firstTagStart;
		else
			return NULL;
	}

	char * getLastTagPos ()
	{
		if ( hasTag() )
			return _buffer + _lastTagStart;
		else
			return NULL;
	}

	string getTag ()
	{
		
		long length = getTagLength();
		return substr(_firstTagStart,length);
	}

	
	long getLength ( long startPos,
			         long endPos )
	{
		
		if ( startPos < 0 || endPos < 0 ||
			 endPos < startPos )
			return 0;

		
		long length = endPos - startPos + 1;
		return length;
	}

/*
	string ::iterator begin ()
	{		
		string::iterator buf = string::iterator(_buffer);
		return string::iterator(buf);
	}
*/
	//sostituzione
	string ::iterator begin__z ()
	{		
		std::string buf = std::string(_buffer);
		return buf.begin();
	}

/*
	string ::iterator end ()
	{
		string::iterator buf = string::iterator(_buffer + _parseLength); 
		return string::iterator(buf);
	}
*/

	//sostituzione
	string ::iterator end__z ()
	{
		std::string buf = std::string(_buffer + _parseLength); 
		return buf.end();
	}

/*
	long find ( char srchChar, long offset, long length = -1 )
	{
		
		
		if ( length == -1 )
			length = getOffsetLength(offset);

		
		
		string::iterator start = string::iterator(_buffer + offset); 
		
		string::iterator end = string::iterator(_buffer + (offset + length)); 

		
		string::iterator found = std::find( start, end, srchChar );

		
		if ( found >= end )
		{
			return -1;
		}
		else
		{
			
			if ( found < start )
				return -1;

			
			long pos = (long)(found - start);
			pos += offset;

			return pos;
		}
	}
*/
	//sostituzione
	long find ( char srchChar, long offset, long length = -1 )
	{
		if ( length == -1 )
			length = getOffsetLength(offset);
		
		std::string str;
		
		string::iterator found = std::find( str.begin(), str.end(), srchChar );
		
		if ( found >= str.end() )
		{
			return -1;
		}
		else
		{
			if ( found < str.begin() )
				return -1;
			
			long pos = (long)(found - str.begin());
			pos += offset;
			return pos;
		}
	}

/*
	long find ( char * srchStr, long offset, long length = -1 )
	{
		
		
		if ( length == -1 )
			length = getOffsetLength(offset);

		string::iterator start = string::iterator(_buffer + offset); 
		
		string::iterator end = string::iterator(_buffer + (offset + length));
		
		string::iterator srchStart = string::iterator(srchStr); 
		
		string::iterator srchEnd = string::iterator(srchStr + strlen(srchStr)); 

		string::iterator found = std::search( start, end, srchStart, srchEnd );

		
		if ( found >= end )
		{
			return -1;
		}
		else
		{
			
			if ( found < start )
				return -1;

			
			long pos = (long)(found - start);
			pos += offset;

			return pos;
		}
	}
*/

	//sostituzione
	long find ( char * srchStr, long offset, long length = -1 )
	{
		
		
		if ( length == -1 )
			length = getOffsetLength(offset);

		
		std::string str = std::string(_buffer + offset); 
		
		std::string srchString = std::string(srchStr); 
		
		string::iterator found = std::search( str.begin(), str.end(), srchString.begin(), srchString.end() );

		
		if ( found >= str.end() )
		{
			return -1;
		}
		else
		{
			
			if ( found < str.begin() )
				return -1;

			
			long pos = (long)(found - str.begin());
			pos += offset;

			return pos;
		}
	}
/*
	long find ( string & srchStr, long offset, long length = -1 )
	{
		
		
		if ( length == -1 )
			length = getOffsetLength(offset);

		
		
		string::iterator start =  string::iterator(_buffer + offset); 
		
		string::iterator end =  string::iterator(_buffer + (offset + length)); 

		string::iterator srchStart = srchStr.begin();
		string::iterator srchEnd   = srchStr.end();

		
		string::iterator found = std::search( start, end, srchStart, srchEnd );

		
		if ( found >= end )
		{
			return -1;
		}
		else
		{
			
			if ( found < start )
				return -1;

			
			long pos = (long)(found - start);
			pos += offset;

			return pos;
		}
	}
*/
	//sostituzione
	long find ( string & srchStr, long offset, long length = -1 )
	{
		if ( length == -1 )
			length = getOffsetLength(offset);
		
		std::string str = std::string(_buffer + offset);

		string::iterator found = std::search( str.begin(), str.end(), srchStr.begin(), srchStr.end() );

		
		if ( found >= str.end() )
		{
			return -1;
		}
		else
		{
			if ( found < str.begin() )
				return -1;
			
			long pos = (long)(found - str.begin());
			pos += offset;
			return pos;
		}
	}

	long rfind ( char srchChar, long offset, long length )
	{
		
		char srchStr[2];
		srchStr[0] = srchChar;
		srchStr[1] = '\0';

		return rfind(srchStr,offset,length);
	}

	long rfind ( char * srchStr, long offset, long length )
	{
		
		long pos = 0;

		return pos;
	}


	string substr ( long offset, long length )
	{
		
		char * ptr = _buffer + offset;

		
		string str;
		str.assign( ptr, length );

		return string(str);
	}


};


#endif

