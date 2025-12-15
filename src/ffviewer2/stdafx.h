// stdafx.h : file di inclusione per file di inclusione di sistema standard
// o file di inclusione specifici del progetto utilizzati di frequente, ma
// modificati raramente
//

#pragma once

//#include "targetver.h"

#include <iostream>
#include <stdio.h>
#include <tchar.h>
#include <signal.h>
//#include <stdint.h>
//#include <stdlib.h>
#include <vector>
#include <string>



// TODO: fare riferimento qui alle intestazioni aggiuntive richieste dal programma

#include "mongoose.h"

#include <windows.h>
#include "PBLoggerLib.h"
#include "PBCmdLineLib.h"



// FFMPEG
extern "C" {
#ifndef __STDC_CONSTANT_MACROS
#  define __STDC_CONSTANT_MACROS
#endif

#include "libavcodec/avcodec.h"
#include "libavformat/avformat.h"
#include "libavutil/mathematics.h"
//#include "libavutil/old_pix_fmts.h"
#include "libswscale/swscale.h"
#include "libavutil/pixdesc.h"

#include "libavutil/buffer.h"
#include "libavutil/error.h"

//per compilare con Quick Sync e' necessario installare Intel Media SDK
//#include "libavutil/hwcontext.h"
//#include "libavutil/hwcontext_qsv.h"
}
