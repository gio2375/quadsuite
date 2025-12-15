#if !defined(EngXmlStream_H)
#define EngXmlStream_H

#include "EngXmlParser.h"
#include "EngXmlNotify.h"

#include <string>
#include <iostream>
using namespace std;

#define ENG_XML_LIB_VERSION "0.0.5"









class CEngXmlStream :
	public string
{
	CEngXmlNotify *			_subscriber;	
public:

	CEngXmlStream () :

		string (),
		_subscriber(NULL)

	{}

	virtual ~CEngXmlStream ()
	{ 
		release(); 
	}

	
	bool create ()
	{
		return true;
	}

	bool create ( char * buffer, long len )
	{
		if ( buffer && len > 0 )
		{
			assign( buffer, len );
			return true;
		}
		else
			return false;
	}

	void release ()
	{
		erase( begin(), end() );
	}

	
	void startNode		( string & name, string & attributes );
	void endNode		( string & name);
	void foundElement	( string & name, string & value, string & attributes );

	
	bool save		( char * buffer );
	bool load		( char * buffer );

	
	bool parse			();
	bool parse			( char * buffer, long parseLength, bool bNeedHeader = false );
	bool parseNodes		( CEngXmlParser & parser, char * buffer, long parseLength );

	
	bool hasSubscriber ()
	{
		if ( _subscriber )
			return true;
		else
			return false;
	}

	CEngXmlNotify * getSubscriber ()
	{
		return _subscriber;
	}

	void setSubscriber ( CEngXmlNotify & set )
	{
		_subscriber = &set;
	}

	
	CEngXmlStream & getTagStream ()
	{ return *this; }


	
	string & str()
	{ return (string &) *this; }

protected:
	
	
	
	int parseXmlHeader ( char * buffer, long parseLength );
};


#endif 

