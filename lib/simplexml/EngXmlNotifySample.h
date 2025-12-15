#if !defined(EngXmlNotifySample_H)
#define EngXmlNotifySample_H










#include <string>
#include <string>
#include <iostream>

class CEngXmlNotifySample : public CEngXmlNotify
{
public:


	CEngXmlNotifySample ()
	{}


	
	void startNode		( std::string & name, std::string & attributes ) {
		std::cout << "startNode: " << std::endl;
		std::cout << "    name:       " << name.c_str() << std::endl;
		std::cout << "    attributes: " << attributes.c_str() << std::endl;
	}
	void endNode( std::string & name) {
		std::cout << "endNode: " << std::endl;
		std::cout << "    name:       " << name.c_str() << std::endl;
	}
	void foundElement	( std::string & name, std::string & value, std::string & attributes ) {
		std::cout << "foundElement: " << std::endl;
		std::cout << "    name:       " << name.c_str() << std::endl;
		std::cout << "    attributes: " << attributes.c_str() << std::endl;
		std::cout << "    value:       " << value.c_str() << std::endl;
	}

};

#endif
