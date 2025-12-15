

#if !defined(REGUTIL_H)
#define REGUTIL_H

#include <string>
#include <vector>

#include <fcntl.h>

#include <stdarg.h>
#include <windows.h>

class CRegUtil
{
public:
	static std::string getkey(HKEY startkey, const std::string& driver);
	static bool getkeyDword(HKEY startkey, const std::string& driver, LPTSTR keyname, DWORD& dwValue);

	static bool createkey(HKEY startkey, const std::string& subKey, const std::string& defaultValue);
	static bool setkey(HKEY startkey, const std::string& driver, LPTSTR keyname, LPTSTR value);
	static bool setkeyDword(HKEY startkey, const std::string& driver, LPTSTR keyname, DWORD dwValue);

	static bool deletekey(HKEY startkey, const std::string& driver, LPTSTR keyname);
	static bool deleteValue(HKEY startkey, const std::string& driver, LPTSTR valuename);
};
#endif

