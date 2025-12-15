
#include "EngXmlStream.h"
#include "EngXmlParser.h"


long CEngXmlParser::_parseid = 0;



const bool showDebugInfo = false;


bool CEngXmlStream::save ( char * buffer )
{
	
	bool success = true;
	try
	{
		
		memcpy( buffer,(char *) c_str(), size() );
	}
	catch(...)
	{
		success = false;
	}

	return success;
}

bool CEngXmlStream::load ( char * buffer )
{
	
	if ( !buffer )
		return false;

	
	bool success = true;
	try
	{
		
		str() = buffer;
	}
	catch(...)
	{
		success = false;
	}

	return success;
}





void CEngXmlStream::startNode ( string & name, string & attributes )
{
	
	if ( name.empty() )
		return;

	if ( showDebugInfo )
	{
		
		cout << "Found Node: " << endl;
		cout << "name: " << name << endl;

		if ( !attributes.empty() )
			cout << "attributes: " << attributes << endl;

		cout << endl;
	}
	
	
	if ( _subscriber )
		_subscriber->startNode(name,attributes);
}

void CEngXmlStream::endNode ( string & name)
{
	
	if ( name.empty() )
		return;

	
	if ( _subscriber )
		_subscriber->endNode(name);
}

void CEngXmlStream::foundElement ( string & name, string & value, string & attributes )
{
	
	if ( name.empty() )
		return;

	
	if ( showDebugInfo )
	{
		cout << "Found Element: " << endl;
		cout << "name: " << name << endl;

		if ( !value.empty() )
			cout << "value: " << value << endl;

		if ( !attributes.empty() )
			cout << "attributes: " << attributes << endl;

		cout << endl;
	}
	
	
	if ( _subscriber )
		_subscriber->foundElement(name,value,attributes);
}



bool CEngXmlStream::parseNodes ( CEngXmlParser & parser, char * buffer, long parseLength )
{
	
	
	
	
	
	
	
	

	
	if ( showDebugInfo )
	{
		cout.flush();
		cout << "parse node: " << parser._id << endl;
		cout << endl;
	}

	
	
	while ( parser.parse(buffer,parseLength) )
	{
		
		if ( parser.valueHasTag() )
		{
			
			string   name		 = parser.getName();
			string	 attributes  = parser.getAttributes();

			
			startNode( name, attributes );

			
			long valueLength;
			char * valueBuffer =
			parser.getValueState(valueLength);

			
			CEngXmlParser parserNode;
			if ( !parseNodes(parserNode,valueBuffer,valueLength) )
				return false;

			endNode( name);

			
			
			char * curPos     = parserNode.getCurPos();
			char * lastCurPos = parser.getLastTagPos();
			if ( curPos >= lastCurPos )
			{
				break;
			}
		}
		else
		{
			
			string   name		 = parser.getName();
			string   value		 = parser.getValue();
			string	 attributes  = parser.getAttributes();

			foundElement(name,value,attributes);
		}

		
		buffer = parser.getParseState(parseLength);
	}
	return true;
}



int CEngXmlStream::parseXmlHeader ( char * buffer, long parseLength )
{
	int start, end;
	std::string buf(buffer, parseLength);

	
	start = (int)buf.find("<?");
	if (start < 0) {
		return 0;
	}
	end = (int)buf.find("?>");
	if (end < 0) {
		return -1;
	}

	
	std::string header = buf.substr(start + 2, end - start - 2);

	
	if (header.find("xml") < 0) {
		return -1;
	}
	
	int version_start = (int)header.find("version");
	if (version_start < 0) {
		return -1;
	}
	
	int tmp1, tmp2;
	tmp1 = (int)header.find("=", version_start);
	if (tmp1 < 0) {
		return -1;
	}
	tmp2 = (int)header.find("'", tmp1);
	if (tmp2 < 0) {
		
		tmp2 = (int)header.find("\"", tmp1);
		if (tmp2 < 0) {
			return -1;
		}
	}
	std::string version = header.substr(tmp2, 5);
	if ( (version != "'1.0'") && (version != "\"1.0\"") ) {
		return -1;
	}	

	return end;
}





bool CEngXmlStream::parse ( char * buffer, long length, bool bNeedHeader )
{
	
	if ( !buffer || length <= 0 ){
		if ( showDebugInfo ) {
			cout << "buffer nullo" << endl;
		}
		return false;
	}

	
	assign( buffer, length );

	
	if ( showDebugInfo )
	{
		cout << "----- parse document -----" << endl;
		cout << buffer << endl;
		cout << endl;
		cout << "----- start parsing -----" << endl;
		cout << endl;
	}

	int headerSize = parseXmlHeader(buffer,length);
	if ( (headerSize < 0) && bNeedHeader ){
		if ( showDebugInfo ) {
			cout <<  "headerSize = 0" << endl;
			cout.flush();
		}
		return false;
	}

	char* buffer_xml = buffer + headerSize;
	long length_xml = length - headerSize;

	
	CEngXmlParser parser;

	
	bool docParsed = parseNodes(parser,buffer_xml,length_xml);	
	if (!docParsed){
		if ( showDebugInfo ) {
			cout <<  "Parserizzazione fallita" << endl;
			cout.flush();
		}
	}

	return docParsed;
}

