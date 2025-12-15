#include "UploadManager.h"

#define CURL_STATICLIB

extern "C" {
#include "curl/curl.h"
//#include "curl/types.h"
#include "curl/easy.h"
}
/*
#ifdef _WIN32
#define stat _stat
#define mkdir _mkdir
#else
#include <unistd.h>
#endif
*/

extern bool g_want_stop;
#include "app_config.h"
extern CAppConfig g_config;
extern CUploadManager g_manager;

/*
static int pthread_mutex_init(pthread_mutex_t *mutex, void *unused) {
	unused = NULL;
	*mutex = CreateMutex(NULL, FALSE, NULL);
	return *mutex == NULL ? -1 : 0;
}

static int pthread_mutex_destroy(pthread_mutex_t *mutex) {
	return CloseHandle(*mutex) == 0 ? -1 : 0;
}

static int pthread_mutex_lock(pthread_mutex_t *mutex) {
	LOG_PARANOIC( "pthread_mutex_lock %x", mutex);
	return (WaitForSingleObject(*mutex, INFINITE) == WAIT_OBJECT_0 ? 0 : -1);
}

static int pthread_mutex_unlock(pthread_mutex_t *mutex) {
	LOG_PARANOIC( "pthread_mutex_unlock %x", mutex);
	return ReleaseMutex(*mutex) == 0 ? -1 : 0;
}
*/

static int pthread_mutex_init(SDL_mutex **mutex, void *unused) {
  unused = NULL;
  *mutex = SDL_CreateMutex();
  return *mutex != NULL;
}

static int pthread_mutex_destroy(SDL_mutex **mutex) {
	if(*mutex!=NULL)
		SDL_DestroyMutex(*mutex);
	return 1;
}

static int pthread_mutex_lock(SDL_mutex **mutex) {
	LOG_PARANOIC( "SDL_LockMutex %x", *mutex);
	return SDL_LockMutex(*mutex);
}

static int pthread_mutex_unlock(SDL_mutex **mutex) {
	LOG_PARANOIC( "SDL_UnlockMutex %x", *mutex);
  return SDL_UnlockMutex(*mutex);
}

static time_t  filetime_to_timet(FILETIME const& ft) {    
	ULARGE_INTEGER ull;    
	ull.LowPart = ft.dwLowDateTime;    
	ull.HighPart = ft.dwHighDateTime;    
	return ull.QuadPart / 10000000ULL - 11644473600ULL;  
}

static size_t curl_file_read_callback(void *ptr, size_t size, size_t nmemb, void *stream)
{
	if(g_want_stop)
		return CURL_READFUNC_ABORT;

	/* in real-world cases, this would probably get this data differently
	 as this fread() stuff is exactly what the library already would do
	 by default internally */ 
	size_t retcode = fread(ptr, size, nmemb, (FILE *) stream);
	return retcode;
}

static std::string GetCurlStatistic(CURL *curl)
{
	char msg[256];
	memset(msg, 0x00, 256);
	if(curl)
	{
		double speed_upload, total_time;
		curl_easy_getinfo(curl, CURLINFO_SPEED_UPLOAD, &speed_upload);
		curl_easy_getinfo(curl, CURLINFO_TOTAL_TIME, &total_time);
		if(speed_upload > 1024*1024)
		{
			speed_upload /= (1024*1024);
			sprintf_s(msg, "[%.3f sec] [%.2f Mbytes/sec]", total_time, speed_upload);
		}
		else if(speed_upload > 1024)
		{
			speed_upload /= (1024);
			sprintf_s(msg, "[%.3f sec] [%.1f Kbytes/sec] ", total_time, speed_upload);
		}else{
			sprintf_s(msg, "[%.3f sec] [%.1f bytes/sec] ", total_time, speed_upload);
		}


	}
	return std::string(msg);
}

int ThreadUploadFile(void *arg)
{
	if(arg == NULL)
		return -1;
	UPLOADITEMSTRUCT* pTlc = static_cast<UPLOADITEMSTRUCT*>(arg);
	std::string name = pTlc->filename;

	LOG_DEBUG("[thread] uploading this file: %s", name.c_str());
	bool ret = g_manager.FileUpload(name);
	if(ret){
		LOG_INFO("[thread] uploaded file: %s", name.c_str());
	}else{
		LOG_WARNING("[thread] file NOT uploaded: %s", name.c_str());
	}
	g_manager.FileUploaded(name, ret);
	return 0;
}

CUploadManager::CUploadManager(void)
{
	(void) pthread_mutex_init(&m_mutex, NULL);
}

CUploadManager::~CUploadManager(void)
{
	pthread_mutex_destroy(&m_mutex);
}

void CUploadManager::Init(void)
{
}

void CUploadManager::DestroyManager(void)
{
	uploadmap.clear();
}

int CUploadManager::FileUploaded(std::string filename, bool done)
{
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	LOG_VERBOSE("file %suploaded event: %s", done?"":"NOT ", filename.c_str());
	std::map<std::string, UPLOADITEMSTRUCT>::iterator it;
	it = uploadmap.find(filename);
	if (it != uploadmap.end()){
		//found
		if(done)
			it->second.last_upload = time(NULL);
		it->second.uploading = false;
		LOG_TRACE("map %supdated: %s", done?"":"NOT ", filename.c_str());
	}

	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);
	return 0;
}

void CUploadManager::CheckFilelist(void)
{
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);
	BOOL fOk;
	WIN32_FILE_ATTRIBUTE_DATA fileInfo;
	char	searchPath[256];
	std::string name;
	for(int i=0; i<g_config.sourcelist.size(); i++){
		name = g_config.sourcelist[i];
		sprintf_s(searchPath, "%s%s", g_config.sSourceDir.c_str(), name.c_str());
		fOk = GetFileAttributesEx(searchPath, GetFileExInfoStandard, (void *)&fileInfo);
		if(fOk){
			time_t last_modify = filetime_to_timet(fileInfo.ftLastWriteTime);
			std::map<std::string, UPLOADITEMSTRUCT>::iterator it;
			it = uploadmap.find(name);
			UPLOADITEMSTRUCT item;
			if (it != uploadmap.end()){
				//found
				item = it->second;


			}else{
				//not found
				item.filename = name;
				item.filepath = g_config.sSourceDir + name;
				item.last_upload = -1;
				item.uploading = false;
//					uploadmap[name] = item;
				uploadmap.insert(pair<string,UPLOADITEMSTRUCT>(name, item));
				LOG_TRACE("added new file to inspect: %s", name.c_str());
			}
			item.last_update = last_modify;
			if(item.uploading){
				LOG_DEBUG("this file is uploading, so skip it: %s", name.c_str());
			}else{
				if(item.last_update > item.last_upload){
					LOG_DEBUG("we need to upload this file: %s [last_update: %d][last_upload: %d]", name.c_str(), item.last_update, item.last_upload);
					item.uploading = true;
					if (it != uploadmap.end()){
						it->second = item;
					}else{
						it = uploadmap.find(name);
						if (it != uploadmap.end()){
							it->second = item;
						}
					}

					SDL_Thread *my_upload_thread = SDL_CreateThread(ThreadUploadFile, NULL, &item);
				}else{
					LOG_TRACE("we DONT need to upload this file: %s [last_update: %d][last_upload: %d]", name.c_str(), (int)item.last_update, (int)item.last_upload);
				}
			}
		}
	}
	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);
}

void CUploadManager::CheckDirectory(void)
{
	//si bloccano gli altri thread
	pthread_mutex_lock(&m_mutex);

	LOG_INFO("CUploadManager::CheckDirectory");
	WIN32_FIND_DATA		findData;
	char				searchPath[256];
	if(g_config.sSourceFilter.empty())
		sprintf_s(searchPath, "%s*", g_config.sSourceDir.c_str());
	else
		sprintf_s(searchPath, "%s%s", g_config.sSourceDir.c_str(), g_config.sSourceFilter.c_str());
	LOG_DEBUG("searchPath: %s" , searchPath);

	HANDLE h = FindFirstFileEx(searchPath, FindExInfoStandard, &findData, FindExSearchNameMatch, NULL, 0);
//	HANDLE h = FindFirstFile(searchPath, &findData);
	if (h != INVALID_HANDLE_VALUE)
	{
		do
		{
			if ((!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) && (findData.cFileName[0] != '.'))
			{
				time_t last_modify = filetime_to_timet(findData.ftLastWriteTime);
				std::string name = std::string(findData.cFileName);
				std::map<std::string, UPLOADITEMSTRUCT>::iterator it;
				it = uploadmap.find(name);
				UPLOADITEMSTRUCT item;
				if (it != uploadmap.end()){
					//found
					item = it->second;
				}else{
					//not found
					item.filename = name;
					item.filepath = g_config.sSourceDir + name;
					item.last_update = last_modify;
					item.last_upload = -1;
					item.uploading = false;
//					uploadmap[name] = item;
					uploadmap.insert(pair<string,UPLOADITEMSTRUCT>(name, item));
					LOG_INFO("added new file to inspect: %s", name.c_str());
				}
				if(item.last_update > item.last_upload){
					LOG_INFO("we need to upload this file: %s", name.c_str());
					item.last_update = time(NULL);
				}
			}
		}
		while (FindNextFile(h, &findData));
	}
	FindClose(h);

	//si sbloccano i thread
	pthread_mutex_unlock(&m_mutex);
}

bool CUploadManager::FileUpload(std::string filename)
{
	if(g_config.bFtp)
		return FtpFileUpload(filename);
	else
		return HttpFileUpload(filename);
}
bool CUploadManager::FtpFileUpload(std::string filename)
{
	bool ret = false;
	CURLcode res;
	FILE *hd_src;
	struct stat file_info;
	curl_off_t fsize;

	std::string sLocalFilePath = g_config.sSourceDir + filename;
	std::string sRemoteFileName = filename;

	struct curl_slist *headerlist=NULL;
	std::string UPLOAD_FILE_AS_command = std::string("RNFR ") + sRemoteFileName + std::string(".temp");
	std::string RENAME_FILE_TO_command = std::string("RNTO ") + sRemoteFileName;
	std::string DELETE_FILE_command = std::string("DELE ") + sRemoteFileName;
	std::string REMOTE_URL_command = g_config.sDestUrl + sRemoteFileName + std::string(".temp");
	std::string REMOTE_CREDENTIAL_command = g_config.sDestUser + std::string(":") + g_config.sDestPwd;


	/* get the file size of the local file */ 
	if(stat(sLocalFilePath.c_str(), &file_info)) {
		LOG_ERROR("FtpFileUpload - Couldnt open '%s': %s", sLocalFilePath.c_str(), strerror(errno));
		return ret;
	}
	fsize = (curl_off_t)file_info.st_size;
 
 
	/* get a FILE * of the same file */ 
	hd_src = fopen(sLocalFilePath.c_str(), "rb");


	/* get a curl handle */ 
	CURL *curl = curl_easy_init();
	if(curl) 
	{
		std::string msg;
		try
		{
			/* build a list of commands to pass to libcurl */ 
			headerlist = curl_slist_append(headerlist, UPLOAD_FILE_AS_command.c_str());
			headerlist = curl_slist_append(headerlist, DELETE_FILE_command.c_str());
			headerlist = curl_slist_append(headerlist, RENAME_FILE_TO_command.c_str());

			/* we want to use our own read function */ 
			curl_easy_setopt(curl, CURLOPT_READFUNCTION, curl_file_read_callback);

			/* enable uploading */ 
			curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);

			/* skip EPSV, pass directly to PASV */ 
			curl_easy_setopt(curl, CURLOPT_FTP_USE_EPSV, 0L);

			/* specify target */ 
			curl_easy_setopt(curl,CURLOPT_URL, REMOTE_URL_command.c_str());

			/* specify credentials */ 
			curl_easy_setopt(curl,CURLOPT_USERPWD, REMOTE_CREDENTIAL_command.c_str());

			// Time-out connect operations after 8 seconds
			curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 8);

			// number seconds that the transfer speed should be below the CURLOPT_LOW_SPEED_LIMIT for the library to consider it too slow and abort
			curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 10);

			// average transfer speed in bytes per second that the transfer should be below during CURLOPT_LOW_SPEED_TIME seconds for libcurl to consider it to be too slow and abort. 
			curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 100);

			//set larger buffer size then CURL_MAX_WRITE_SIZE
//			curl_easy_setopt(curl, CURLOPT_BUFFERSIZE, CURL_MAX_WRITE_SIZE*8);

			/* specify credentials */ 
//			curl_easy_setopt(curl,CURLOPT_FTP_SSL, CURLFTPSSL_TRY);
//			curl_easy_setopt(curl,CURLOPT_FTP_SSL, CURLFTPSSL_NONE);

			/* pass in that last of FTP commands to run after the transfer */ 
			curl_easy_setopt(curl, CURLOPT_POSTQUOTE, headerlist);

			/* now specify which file to upload */ 
			curl_easy_setopt(curl, CURLOPT_READDATA, hd_src);

			/* Set the size of the file to upload (optional).  If you give a *_LARGE
			option you MUST make sure that the type of the passed-in argument is a
			curl_off_t. If you use CURLOPT_INFILESIZE (without _LARGE) you must
			make sure that to pass in a type 'long' argument. */ 
			curl_easy_setopt(curl, CURLOPT_INFILESIZE_LARGE, (curl_off_t)fsize);

/*
			// Internal CURL progressmeter must be disabled if we provide our own callback
			curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
			// Install the callback function
			curl_easy_setopt(curl, CURLOPT_PROGRESSFUNCTION, progress_callback);
			// Pass a pointer to the callback function
			curl_easy_setopt(curl, CURLOPT_PROGRESSDATA, this);
*/


			/* Now run off and do what you've been told! */ 
			res = curl_easy_perform(curl);
			if(res == CURLE_OK)
			{ 
				/* now extract transfer info */
				std::string stat = GetCurlStatistic(curl);

				LOG_VERBOSE("Trasferimento FTP [%s]-->[%s%s] completato %s.", sLocalFilePath.c_str(), g_config.sDestUrl.c_str(), sRemoteFileName.c_str(), stat.c_str());
				ret = true;
			}
			else if(res == CURLE_ABORTED_BY_CALLBACK)
			{ 
				//non si fa niente, si esce e basta
				LOG_WARNING("Trasferimento FTP [%s]-->[%s%s] interrotto", sLocalFilePath.c_str(), g_config.sDestUrl.c_str(), sRemoteFileName.c_str());
			}
			else
			{
				LOG_ERROR("Trasferimento FTP [%s]-->[%s%s] fallito: [%d][%s].", sLocalFilePath.c_str(), g_config.sDestUrl.c_str(), sRemoteFileName.c_str(), res, curl_easy_strerror(res));
			} 

		}catch(...)
		{
			LOG_ERROR("Eccezione durante il trasferimento FTP [%s]-->[%s%s].", sLocalFilePath.c_str(), g_config.sDestUrl.c_str(), sRemoteFileName.c_str());
		}

		/* clean up the FTP commands list */ 
		curl_slist_free_all (headerlist);

		/* always cleanup */ 
		curl_easy_cleanup(curl);
	}
	fclose(hd_src); /* close the local file */ 

	return ret;
}


bool CUploadManager::HttpFilePut(std::string filename)
{
	bool ret = false;
	CURLcode res;
	FILE *hd_src;
	struct stat file_info;
	curl_off_t fsize;

	std::string sLocalFilePath = g_config.sSourceDir + filename;
	std::string sRemoteFileName = filename;

	std::string UPLOAD_FILE_AS_command = sLocalFilePath;
	std::string REMOTE_URL_command = g_config.sDestUrl;
	std::string REMOTE_CREDENTIAL_command;
	REMOTE_CREDENTIAL_command = g_config.sDestUser + std::string(":") + g_config.sDestPwd;

	/* get the file size of the local file */ 
	if(stat(sLocalFilePath.c_str(), &file_info)) {
		LOG_ERROR("Couldnt open '%s': %s", sLocalFilePath.c_str(), strerror(errno));
		return ret;
	}
	fsize = (curl_off_t)file_info.st_size;
 
 
	/* get a FILE * of the same file */ 
	hd_src = fopen(sLocalFilePath.c_str(), "rb");

	/* In windows, this will init the winsock stuff */ 
	curl_global_init(CURL_GLOBAL_ALL);

	/* get a curl handle */ 
	CURL *curl = curl_easy_init();
	if(curl) 
	{
		try
		{
			struct curl_slist *curl_headers = NULL;
//			curl_headers = curl_slist_append(curl_headers, "Content-Type: image/jpeg");
			curl_headers = curl_slist_append(curl_headers, "Content-Type: image/jpeg");
			curl_headers = curl_slist_append(curl_headers, "Connection: close");
			curl_easy_setopt(curl, CURLOPT_HTTPHEADER, curl_headers); 

			/* we want to use our own read function */ 
			curl_easy_setopt(curl, CURLOPT_READFUNCTION, curl_file_read_callback);

			/* enable uploading */ 
			curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);

			/* HTTP PUT please */ 
			curl_easy_setopt(curl, CURLOPT_PUT, 1L);

			/* specify target */ 
			curl_easy_setopt(curl, CURLOPT_URL, REMOTE_URL_command.c_str());

			/* specify credentials */ 
			curl_easy_setopt(curl,CURLOPT_USERPWD, REMOTE_CREDENTIAL_command.c_str());


			/* specify credentials */ 
//			curl_easy_setopt(curl,CURLOPT_FTP_SSL, CURLFTPSSL_TRY);

			/* pass in that last of FTP commands to run after the transfer */ 
//			curl_easy_setopt(curl, CURLOPT_POSTQUOTE, headerlist);

			/* now specify which file to upload */ 
			curl_easy_setopt(curl, CURLOPT_READDATA, hd_src);

			/* Set the size of the file to upload (optional).  If you give a *_LARGE
			option you MUST make sure that the type of the passed-in argument is a
			curl_off_t. If you use CURLOPT_INFILESIZE (without _LARGE) you must
			make sure that to pass in a type 'long' argument. */ 
			curl_easy_setopt(curl, CURLOPT_INFILESIZE_LARGE, (curl_off_t)fsize);


			/* Now run off and do what you've been told! */ 
			res = curl_easy_perform(curl);
			if(res == CURLE_OK)
			{ 
				/* now extract transfer info */
				std::string stat = GetCurlStatistic(curl);

				LOG_VERBOSE("Trasferimento Http [%s]-->[%s%s] completato: %s.", sLocalFilePath.c_str(), g_config.sDestUrl.c_str(), sRemoteFileName.c_str(), stat.c_str());
				ret = true;
			}
			else if(res == CURLE_ABORTED_BY_CALLBACK)
			{ 
				//non si fa niente, si esce e basta
				LOG_WARNING("Trasferimento Http [%s]-->[%s%s] interrotto", sLocalFilePath.c_str(), g_config.sDestUrl.c_str(), sRemoteFileName.c_str());
			}
			else
			{
				LOG_ERROR("Trasferimento Http [%s]-->[%s%s] fallito: [%d][%s].", sLocalFilePath.c_str(), g_config.sDestUrl.c_str(), sRemoteFileName.c_str(), res, curl_easy_strerror(res));
			} 

		}catch(...)
		{
			LOG_ERROR("Eccezione durante il trasferimento Http [%s]-->[%s%s].", sLocalFilePath.c_str(), g_config.sDestUrl.c_str(), sRemoteFileName.c_str());
		}

		/* always cleanup */ 
		curl_easy_cleanup(curl);
	}
	fclose(hd_src); /* close the local file */ 

	curl_global_cleanup();

	return ret;
}











bool CUploadManager::HttpFileUpload(std::string filename)
{
	bool ret = false;
	CURL *curl;
	CURLcode res;

	curl_mime *form = NULL;
	curl_mimepart *field = NULL;
	struct curl_slist *headerlist = NULL;
	std::string sLocalFilePath = g_config.sSourceDir + filename;

	curl = curl_easy_init();
	if(curl) {
		/* Create the form */
		form = curl_mime_init(curl);

		/* Fill in the file upload field */
		field = curl_mime_addpart(form);
		curl_mime_name(field, "file");
		curl_mime_filedata(field, sLocalFilePath.c_str());

		/* Fill in the filename field */
		field = curl_mime_addpart(form);
		curl_mime_name(field, "name");
		curl_mime_data(field, filename.c_str(), CURL_ZERO_TERMINATED);

		/* Fill in the submit field too, even if this is rarely needed */
		field = curl_mime_addpart(form);
		curl_mime_name(field, "submit");
		curl_mime_data(field, "send", CURL_ZERO_TERMINATED);

		/* what URL that receives this POST */
		curl_easy_setopt(curl, CURLOPT_URL, g_config.sDestUrl.c_str());

		curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0);	
		curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0);

		/* initialize custom header list (stating that Expect: 100-continue is not
		wanted */
		static const char buf[] = "Expect:";
//		headerlist = curl_slist_append(headerlist, buf);

//		headerlist = curl_slist_append(headerlist, "Connection: close");
//		curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headerlist);

		curl_easy_setopt(curl, CURLOPT_MIMEPOST, form);

		/* Perform the request, res will get the return code */
		res = curl_easy_perform(curl);
		/* Check for errors */
		if(res == CURLE_OK)
		{ 
			/* now extract transfer info */
			std::string stat = GetCurlStatistic(curl);

			LOG_DEBUG("Trasferimento Http [%s]-->[%s] completato: %s.", sLocalFilePath.c_str(), g_config.sDestUrl.c_str(), stat.c_str());
			ret = true;
		}
		else if(res == CURLE_ABORTED_BY_CALLBACK)
		{ 
			//non si fa niente, si esce e basta
			LOG_WARNING("Trasferimento Http [%s]-->[%s] interrotto", sLocalFilePath.c_str(), g_config.sDestUrl.c_str());
		}
		else
		{
			LOG_ERROR("Trasferimento Http [%s]-->[%s] fallito: [%d][%s].", sLocalFilePath.c_str(), g_config.sDestUrl.c_str(), res, curl_easy_strerror(res));
		} 

		/* always cleanup */
		curl_easy_cleanup(curl);

		/* then cleanup the form */
		curl_mime_free(form);
		/* free slist */
		curl_slist_free_all(headerlist);
	}




	return ret;
}










