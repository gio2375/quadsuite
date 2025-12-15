#pragma once
#include "stdafx.h"

#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <assert.h>
#include <time.h>
#include <map>
using namespace std;

//typedef HANDLE pthread_mutex_t;

typedef struct _UPLOADITEMSTRUCT{
	std::string filename;
	std::string filepath;
	time_t last_upload;
	time_t last_update;
	bool uploading;
} UPLOADITEMSTRUCT;

class CUploadManager
{
private:
	std::map<std::string, UPLOADITEMSTRUCT> uploadmap;
//	pthread_mutex_t m_mutex;     // Protects (max|num)_threads
	SDL_mutex *m_mutex;     // Protects (max|num)_threads
public:
	CUploadManager(void);
	~CUploadManager(void);

	void Init(void);
	void CheckFilelist(void);
	void CheckDirectory(void);
	void DestroyManager(void);
	int FileUploaded(std::string filename, bool done);
	bool FileUpload(std::string filename);
	bool FtpFileUpload(std::string filename);
	bool HttpFilePut(std::string filename);
	bool HttpFileUpload(std::string filename);
};
