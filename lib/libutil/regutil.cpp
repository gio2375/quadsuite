
#ifdef WIN32
#pragma warning(disable: 4786)
#include <windows.h>
#endif

#include <stdarg.h>


#include "regutil.h"




std::string CRegUtil::getkey(HKEY startkey, const std::string& driver) 
{
	DWORD dirlen = 1024;
	char val[1024];
	long nResult = ERROR_SUCCESS;
	HKEY driver_key;

//	nResult = RegOpenKeyEx(startkey, driver.c_str(), 0L, KEY_ALL_ACCESS | KEY_READ | KEY_WOW64_32KEY | KEY_WOW64_64KEY, &driver_key);
	nResult = RegOpenKeyEx(startkey, driver.c_str(), 0L, KEY_READ | KEY_WOW64_32KEY, &driver_key);
	if (nResult == ERROR_SUCCESS) {
		nResult = RegQueryValueExA(driver_key, "", 0, 0, (unsigned char *)val, &dirlen);
		RegCloseKey(driver_key);
		if (nResult == ERROR_SUCCESS) {
                        return std::string(val);
		}
	}
        return std::string();
}

bool CRegUtil::getkeyDword(HKEY startkey, const std::string& driver, LPTSTR keyname, DWORD& dwValue) 
{
	DWORD dwType;
	DWORD dwCount = sizeof ( DWORD );

	long nResult = ERROR_SUCCESS;
	HKEY driver_key;

//	nResult = RegOpenKeyEx(startkey, driver.c_str(), 0L, KEY_READ | KEY_WOW64_32KEY | KEY_WOW64_64KEY, &driver_key);
	nResult = RegOpenKeyEx(startkey, driver.c_str(), 0L, KEY_READ | KEY_WOW64_32KEY, &driver_key);
	if (nResult == ERROR_SUCCESS) {
		nResult = RegQueryValueEx ( driver_key, keyname, NULL, &dwType, (LPBYTE)&dwValue, &dwCount );
		RegCloseKey(driver_key);
		if (nResult == ERROR_SUCCESS) {
			return true;
		}
	}
    return false;
}


bool CRegUtil::createkey(HKEY startkey, const std::string& subKey, const std::string& defaultValue) 
{
	long nResult = ERROR_SUCCESS;
	HKEY driver_key;

	nResult = RegCreateKeyEx(startkey, subKey.c_str(), 0L, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &driver_key, NULL);
	if (nResult == ERROR_SUCCESS){
		if(strlen(defaultValue.c_str()) > 0)
			nResult = RegSetValueEx(driver_key, NULL, 0, REG_SZ, (LPBYTE)(defaultValue.c_str()), strlen(defaultValue.c_str()));
		RegCloseKey(driver_key);
		if (nResult == ERROR_SUCCESS) {
			return true;
		}
	}
    return false;
}

bool CRegUtil::setkey(HKEY startkey, const std::string& driver, LPTSTR keyname, LPTSTR value) 
{
	long nResult = ERROR_SUCCESS;
	HKEY driver_key;

	nResult = RegOpenKeyEx(startkey, driver.c_str(), 0L, KEY_SET_VALUE | KEY_WOW64_32KEY, &driver_key);
	if (nResult == ERROR_SUCCESS) {
		nResult = RegSetValueEx(driver_key, keyname, 0, REG_SZ, (LPBYTE)(value), sizeof(value));
		RegCloseKey(driver_key);
		if (nResult == ERROR_SUCCESS) {
			return true;
		}
	}
    return false;
}


bool CRegUtil::setkeyDword(HKEY startkey, const std::string& driver, LPTSTR keyname, DWORD dwValue) 
{
	long nResult = ERROR_SUCCESS;
	HKEY driver_key;

	nResult = RegOpenKeyEx(startkey, driver.c_str(), 0L, KEY_SET_VALUE | KEY_WOW64_32KEY, &driver_key);
	if (nResult == ERROR_SUCCESS) {
		nResult = RegSetValueEx(driver_key, keyname, 0, REG_DWORD, (const BYTE*)&dwValue, sizeof(dwValue));
		RegCloseKey(driver_key);
		if (nResult == ERROR_SUCCESS) {
			return true;
		}
	}
    return false;
}

bool CRegUtil::deletekey(HKEY startkey, const std::string& driver, LPTSTR keyname) 
{
	long nResult = ERROR_SUCCESS;
	HKEY driver_key;

	nResult = RegOpenKeyEx(startkey, driver.c_str(), 0L, KEY_SET_VALUE | KEY_WOW64_32KEY, &driver_key);
	if (nResult == ERROR_SUCCESS) {
		nResult = RegDeleteKeyEx(driver_key, keyname, KEY_WOW64_32KEY, 0);
		RegCloseKey(driver_key);
		if ((nResult == ERROR_SUCCESS)||(nResult == ERROR_FILE_NOT_FOUND)) {
			return true;
		}
	}
    return false;
}


bool CRegUtil::deleteValue(HKEY startkey, const std::string& driver, LPTSTR valuename) 
{
	long nResult = ERROR_SUCCESS;
	HKEY driver_key;

	nResult = RegOpenKeyEx(startkey, driver.c_str(), 0L, KEY_SET_VALUE | KEY_WOW64_32KEY, &driver_key);
	if (nResult == ERROR_SUCCESS) {
		nResult = RegDeleteValue(driver_key, valuename);
		RegCloseKey(driver_key);
		if ((nResult == ERROR_SUCCESS)||(nResult == ERROR_FILE_NOT_FOUND)) {
			return true;
		}
	}
    return false;
}
