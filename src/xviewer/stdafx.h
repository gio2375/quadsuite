// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once

#include <iostream>
#include <tchar.h>

#include <winsock2.h>
#include <windows.h>

// TODO: reference additional headers your program requires here
#include "PBLoggerLib.h"
#include "PBCmdLineLib.h"

// per le nuove versioni di VLC > 3.0.0
//#include "ssize_t.h"
typedef SSIZE_T ssize_t;
