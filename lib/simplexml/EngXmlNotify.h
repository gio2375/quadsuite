#if !defined(EngXmlNotify_H)
#define EngXmlNotify_H










#include <string>

class CEngXmlNotify
{
public:
	CEngXmlNotify ()
	{}

	
	virtual void startNode( std::string & name, std::string & attributes ) = 0;
	virtual void endNode( std::string & name) = 0;
	virtual void foundElement( std::string & name, std::string & value, std::string & attributes ) = 0;
};

#endif
