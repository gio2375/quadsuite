#include "VodManager.h"
#include <fstream>
#include <sstream>
#include <eng_log.h>
extern CEngLog g_logger;
#include "stringutil.h"

CVodManager::CVodManager()
{
	m_bActive=false;
	m_config="";
}

CVodManager::~CVodManager(void)
{
	vodServiceMap.clear();
}


void CVodManager::LoadVodServiceConfiguration(std::string config){

	if(config.empty())
		return;
	m_config = config;
	std::ifstream fs(m_config.c_str());
	std::string str;
	std::string::size_type p;
    if (fs.is_open())
    {
		if((std::getline(fs, str))&&(str.compare(std::string("*CONFIG*")) == 0)){
			while (std::getline(fs, str)) {
				if(str.compare(std::string("*ENDCONFIG*")) == 0)
					break;
	
				if (str.empty())
					continue;
				if (((p = str.find('\\')) != std::string::npos)&&(p == 0))
					continue;
				if (((p = str.find('/')) != std::string::npos)&&(p == 0))
					continue;
				if (((p = str.find('@')) != std::string::npos)&&(p == 0))
					continue;



				if(str.compare(std::string("*VODSERVICE*")) == 0)
				{
					vod_service vod;
					std::string str1;

					while (std::getline(fs, str1)) {
						if(str1.compare(std::string("*ENDVODSERVICE*")) == 0)
							break;

						if (str1.empty())
							continue;
						if (((p = str1.find('\\')) != std::string::npos)&&(p == 0))
							continue;
						if (((p = str1.find('/')) != std::string::npos)&&(p == 0))
							continue;
						if (((p = str1.find('@')) != std::string::npos)&&(p == 0))
							continue;

						std::string key, val;
						std::istringstream iss(str1);
						if(std::getline(std::getline(iss, key, '='), val)){
							if(key.compare(std::string("SOURCE")) == 0)
								vod.source = val;
							else if(key.compare(std::string("URL")) == 0)
								vod.url = val;
							else if(key.compare(std::string("POSTDATA")) == 0)
								vod.postdata = val;
							else if(key.compare(std::string("TYPE")) == 0)
								vod.type = val;
							else if(key.compare(std::string("DESTIP")) == 0)
								vod.dest_ip = val;
							else if(key.compare(std::string("DESTIPNAT")) == 0)
								vod.dest_ip_nat = val;
							else
								g_logger.Log(ENG_LOG_DEBUG, "VODSERVICE unknown param [%s: %s]", key.c_str(), val.c_str());
						}
						else{
							if(str1.compare(std::string("SOURCE=")) == 0)
								vod.source = "";
							else if(str1.compare(std::string("URL=")) == 0)
								vod.url = "";
							else if(str1.compare(std::string("POSTDATA=")) == 0)
								vod.postdata = "";
							else if(str1.compare(std::string("TYPE=")) == 0)
								vod.type = "";
							else if(str1.compare(std::string("DESTIP=")) == 0)
								vod.dest_ip = "";
							else if(str1.compare(std::string("DESTIPNAT=")) == 0)
								vod.dest_ip_nat = "";
							else
								g_logger.Log(ENG_LOG_DEBUG, "unknown line: %s", str1.c_str());
						}
					}

					vodServiceMap.insert(std::pair<std::string, vod_service>(vod.source, vod));
					g_logger.Log(ENG_LOG_DEBUG, "added new vod service: [type: %s][source: %s][url: %s ][data: %s]", vod.type.c_str(), vod.source.c_str(), vod.url.c_str(), vod.postdata.c_str());
				}
				else
					g_logger.Log(ENG_LOG_DEBUG, "unknown line: %s", str.c_str());

			}
			
		}else{
			g_logger.Log(ENG_LOG_ERR, "Non trovato *CONFIG* in %s", m_config.c_str());
		}
		fs.close();
	}else{
		g_logger.Log(ENG_LOG_ERR, "Impossibile aprire %s", m_config.c_str());
	}

	if(!vodServiceMap.empty())
		m_bActive=true;
}

bool CVodManager::FindService(std::string url, vod_service& vod){
		g_logger.Log(ENG_LOG_DEBUG, "VOD FindService %s", url.c_str());
	if(vodServiceMap.empty())
		return false;
	std::map<std::string, vod_service>::iterator it;
	for(it = vodServiceMap.begin(); it != vodServiceMap.end(); ++it)
	{
		if(CStringUtil::match(it->first.c_str(), url.c_str())){
			vod = it->second;
			g_logger.Log(ENG_LOG_DEBUG, "found VOD: %s matches %s - [%s][%s]", it->first.c_str(), url.c_str(), it->second.source.c_str(), it->second.url.c_str());
			return true;
		}
		g_logger.Log(ENG_LOG_DEBUG, "VOD %s doesn't matches %s", it->first.c_str(), url.c_str());
	}
	return false;
}

