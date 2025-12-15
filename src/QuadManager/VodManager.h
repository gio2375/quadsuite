#pragma once
#include <string>
#include <map>

typedef struct _vod_service{
	std::string source;
	std::string url;
	std::string postdata;
	std::string type;
	std::string dest_ip;
	std::string dest_ip_nat;
} vod_service;


typedef struct _vod_request{
	vod_service service;
	std::string dest;
	std::string origin;
} vod_request;


class CVodManager
{
public:
	CVodManager();
	~CVodManager(void);

	bool isActive(){return m_bActive;};
	void LoadVodServiceConfiguration(std::string config);
	bool FindService(std::string url, vod_service& vod);
private:
	bool m_bActive;
	std::string m_config;
	std::map<std::string, vod_service> vodServiceMap;

};
