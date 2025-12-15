#pragma once

#include <stdlib.h>
#include <vector>
#include <string>
#include <sstream>
#include <iostream>

class CStringUtil
{
public:

	static std::string getElementTextFromXml(const std::string& xml, const std::string elem){
		std::string toSearch = std::string("<"+elem+">");
		unsigned start = xml.find(toSearch);
		if (start == std::string::npos) {
			return std::string("");
		}
		start += elem.size() + 2;
		toSearch = std::string("</"+elem+">");
		unsigned end = xml.find(toSearch, start);
		if (end == std::string::npos) {
			return std::string("");
		}
		return std::string(xml.substr(start, end-start));
	}

	static int is_number(std::string s)
	{
		if(s.size() <= 0)
			return false;
		int i;
		char tmp[1024];
		strcpy(tmp, s.c_str());
		int index=0;
		if ( (tmp[0] == '-') ) {
			index=1; //per considerare anche i numeri negativi
		}
		for (i = index; i < strlen(tmp); i++) {
			if ( (tmp[i] < '0') || (tmp[i] > '9') ) {
				return false;
			}
		}
		return true;
	}

	static int is_number(const char* str)
	{
		if((str==NULL)||(strlen(str)<=0))
			return false;
		int index=0;
		if ( (str[0] == '-') ) {
			index=1; //per considerare anche i numeri negativi
		}

		for (int i = index; i < strlen(str); i++) {
			if ( (str[i] < '0') || (str[i] > '9') ) {
				return false;
			}
		}
		return true;
/*
		try{
			int ret = atoi(str);
		}catch(...){return false;}
*/
	}



	//splitta una stringa in un array di tokens
	static std::vector<std::string> split(const std::string& str, const char* delim){ 
		std::vector<std::string> vs;     
		char* token; 
		token = strtok((char*)str.c_str(), delim); 
		while (token != NULL){ 
			vs.push_back(std::string(token));         
			token = strtok(NULL, delim); 
		} 
		return vs; 
	}

	//controlla se la stringa contiene una tripletta RGB
	static bool is_RGB(std::string str){
		if(str.size()==0)
			return false;

		int t_r, t_g, t_b;
		try{
			////////////////////////////////
			std::vector<std::string> clrs = CStringUtil::split(str, ",");
			if(clrs.size()<3)
				return false;
			t_r = atoi(clrs[0].c_str());
			t_g = atoi(clrs[1].c_str());
			t_b = atoi(clrs[2].c_str());
			if((t_r<0)||(t_r>255))
				return false;
			if((t_g<0)||(t_g>255))
				return false;
			if((t_b<0)||(t_b>255))
				return false;
			////////////////////////////////
		}catch(...){return false;}
		return true;
	}


	static std::string add_dir_separator(const char* dir)
	{
		char str[1024];
		strcpy(str, dir);
		if ( (str[strlen(str) - 1] != '/') &&
			(str[strlen(str) - 1] != '\\') ) {
			
			strcat(str, "/");
		}
		return std::string(str);
	}

	static std::string to_string(int n)
	{
		char tmp[1024];
		sprintf(tmp, "%d", n);
		return std::string(tmp);
	}

	static int to_int(std::string s)
	{
		int i;
		char tmp[1024];
		strcpy(tmp, s.c_str());
		for (i = 0; i < strlen(tmp); i++) {
			if ( (tmp[i] < '0') || (tmp[i] > '9') ) {
				return 0;
			}
		}
		return atoi(tmp);
	}

	static std::string string_format(const char *fmt, ...)
	{
		char text[1024];
		va_list ap;
		va_start(ap, fmt);
		int ret = vsnprintf_s(text, _countof(text), _TRUNCATE, fmt, ap);
		va_end(ap);
		std::string str(text); 
		return str;
	}

	static std::string utf8_encode(std::string str)
	{
		std::ostringstream os;
		unsigned int i;

		try
		{
		for (i = 0; i < str.length(); i++) {
			char ch = str.at(i);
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
				 
				 os << ch;
			} 
			else if(ch == '"'){
				os << "&quot;";
			}
			else if(ch == '&'){
				os << "&amp;";
			}
			else if(ch == '>'){
				os << "&gt;";
			}
			else if(ch == '<'){
				os << "&lt;";
			}
			else if(ch == '\''){
				os << "&apos;";
			}
	/*
			else if(ch == 'à'){
				os << "&#224;";
			}
			else if(ch == 'è'){
				os << "&#232;";
			}
			else if(ch == 'é'){
				os << "&#233;";
			}
			else if(ch == 'ì'){
				os << "&#236;";
			}
			else if(ch == 'ò'){
				os << "&#242;";
			}
			else if(ch == 'ù'){
				os << "&#249;";
			}
	*/
			else {
				char tmp[10];
				sprintf(tmp, "&#%d;", ch&0x0FF);
				os << tmp;
			}
		}
		}catch(...)
		{
			return std::string("exception on utf8_encode");
		}
		return os.str();
	}

	static std::string to_lowercase(const std::string& s)
	{
		std::string t;
		for (std::string::const_iterator i = s.begin(); i != s.end(); ++i)
			t += tolower(*i);
		return t;
	}

	static std::string to_uppercase(const std::string& s)
	{
		std::string t;
		for (std::string::const_iterator i = s.begin(); i != s.end(); ++i)
			t += toupper(*i);
		return t;
	}

	/*
	 * Erase First Occurrence of given  substring from main string.
	 */
	static std::string removeSubstringFromString(const std::string & mainStr, const std::string & toErase)
	{
		std::string t = mainStr;
		// Search for the substring in string
		size_t pos = t.find(toErase);
		if (pos != std::string::npos)
		{
			// If found then erase it from string
			t.erase(pos, toErase.length());
		}
		return t;
	}

	// The main function that checks if two given strings
	// match. The first string may contain wildcard characters
	static bool match(const char* first, const char* second)
	{
		// If we reach at the end of both strings, we are done
		if (*first == '\0' && *second == '\0')
			return true;
	 
		// Make sure to eliminate consecutive '*'
		if (*first == '*') {
			while (*(first + 1) == '*')
				first++;
		}
	 
		// Make sure that the characters after '*' are present
		// in second string. This function assumes that the
		// first string will not contain two consecutive '*'
		if (*first == '*' && *(first + 1) != '\0'
			&& *second == '\0')
			return false;
	 
		// If the first string contains '?', or current
		// characters of both strings match
		if (*first == '?' || *first == *second)
			return match(first + 1, second + 1);
	 
		// If there is *, then there are two possibilities
		// a) We consider current character of second string
		// b) We ignore current character of second string.
		if (*first == '*')
			return match(first + 1, second)
				   || match(first, second + 1);
		return false;
	}

};
