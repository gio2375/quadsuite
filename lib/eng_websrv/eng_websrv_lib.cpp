/*****************************************************************
 *
 *	File:  eng_websrv_lib.h
 *	       implementazione della classe  CEngWebSrvLib
 *
 * All rights reserved. The Autostrade Tecnologie S.p.A. software License Agreement
 * specifies the terms and conditions for use and redistribution.
 *
 *	Copyright (c) 2010	Autostrade Tecnologie S.p.A.
 *
 *
 *****************************************************************
 */

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <assert.h>
#include <time.h>
#include <fcntl.h>


#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#include <sys/timeb.h>
#else
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>
#include <sys/time.h>
#include <signal.h>
#endif

#include "eng_websrv_lib.h"
#include ".\eng_websrv_lib.h"

using namespace std;


//-----------------------------------------------------------
// Macro
//-----------------------------------------------------------
#define SAFE_DELETE(p) { if( p != 0 ) { delete p; p = 0; } }
#define SAFE_DELETE_ARRAY(p) { if( p != 0 ) { delete [] p; p = 0; } }
#ifdef _WIN32
#else
#define closesocket(s) close(s)
#endif



//-----------------------------------------------------------
// Defines
//-----------------------------------------------------------
#define ENG_WEBSRV_VERSION "1.0.8"

#define SERVER "EngWebSrv"

#define rfc2616_protocol              "HTTP/1.0 "
#define rfc2616_status_200            "200 OK"
#define rfc2616_status_404            "404 Not Found"
#define rfc2616_status_303            "303 See Other"
#define rfc2616_status_505            "505 Internal Server error"
#define rfc2616_server                "\r\nServer: "
#define rfc2616_date                  "\r\nDate: "
#define rfc2616_content_type          "\r\nContent-type: "
#define rfc2616_last_modified         "\r\nLast-modified: "
#define rfc2616_content_length        "\r\nContent-length: "
#define rfc2616_expires               "\r\nExpires: "
#define rfc2616_header_end            "\r\n\r\n"


#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0 // in windows la recv non lo accetta
#endif

#ifndef O_NONBLOCK
#define O_NONBLOCK 1
#endif

// dimensione del buffer di una singola scrittura su socket
#define SOCKET_STEP_SIZE 1024

// dimensione della cache
#define CACHE_SIZE 1024






//-----------------------------------------------------------
// Variabili globali locali locali
//-----------------------------------------------------------
#ifndef _WIN32
static bool g_pipe_signal_ignore = false;
#endif





static void pipe_signal_init()
{
#ifndef _WIN32
	// la prima volta che si entra qui indica di ignorare SIGPIPE
	if (!g_pipe_signal_ignore) {
		g_pipe_signal_ignore = true;
		signal(SIGPIPE, SIG_IGN);
	}
#endif
}


static void msleep(int msecs)
{
#ifdef WIN32
	Sleep(msecs);
#else
	usleep(msecs * 1000);
#endif
}

#ifdef _WIN32
static int gettimeofday (struct timeval *t, void *foo)
{
	struct _timeb temp;
	_ftime(&temp);
	t->tv_sec = (long)temp.time;
	t->tv_usec = (long)temp.millitm * 1000;
	return (0);
}
#endif


void set_fl(int fd, int flags)
{
#ifndef _WIN32
	int             val;

	if ((val = fcntl(fd, F_GETFL, 0)) < 0) {
		return;
	}
	val |= flags;
	if (fcntl(fd, F_SETFL, val) < 0) {
		return;
	}
#endif
}


static void error_printf(char* error, const char*fmt, ...)
{
	if (error == NULL) {
		return;
	}
	va_list ap;
	
	va_start(ap, fmt);
	vsprintf(error, fmt, ap);
	va_end(ap);
#ifdef _DEBUG_WEBSRV
	printf("%s\n", error);
#endif
}


static int get_sock_error()
{
#ifdef _WIN32
	return WSAGetLastError();
#else
	return errno;
#endif
}


static const char *get_sock_error_message(int msg_no)
{
#ifdef _WIN32
	switch (msg_no) {
	case WSAHOST_NOT_FOUND:
		return "WSAHOST_NOT_FOUND: Host not found";
	case WSATRY_AGAIN:
		return "WSATRY_AGAIN: Non-Authoritative Host not found";
	case WSANO_RECOVERY:
		return "WSANO_RECOVERY: Non-Recoverable errors: FORMERR, REFUSED, NOTIMP";
	case WSANO_DATA:
		return "WSANO_DATA: Valid name, no data record of requested type";
	case WSASYSNOTREADY:
		return "WSASYSNOTREADY: Network SubSystem is unavailable";
	case WSAVERNOTSUPPORTED:
		return "WSAVERNOTSUPPORTED: WINSOCK DLL Version out of range";
	case WSANOTINITIALISED:	
		return "WSANOTINITIALISED: Successful WSASTARTUP not yet performed";
	case WSAEHOSTDOWN:
		return "WSAEHOSTDOWN: Host is down";
	case WSAEHOSTUNREACH:
		return "WSAEHOSTUNREACH: No Route to Host";
	case WSAENOTEMPTY:
		return "WSAENOTEMPTY: Directory not empty";
	case WSAEPROCLIM:
		return "WSAEPROCLIM: Too many processes";
	case WSAEUSERS:
		return "WSAEUSERS: Too many users";
	case WSAEDQUOT:
		return "WSAEDQUOT: Disc Quota Exceeded";
	case WSAESTALE:
		return "WSAESTALE: Stale NFS file handle";
	case WSAEREMOTE:
		return "WSAEREMOTE: Too many levels of remote in path";
	case WSAEADDRINUSE:
		return "WSAEADDRINUSE: Address already in use";
	case WSAEADDRNOTAVAIL:
		return "WSAEADDRNOTAVAIL: Can't assign requested address";
	case WSAENETDOWN:
		return "WSAENETDOWN: Network is down";
	case WSAENETUNREACH:
		return "WSAENETUNREACH: Network is unreachable";
	case WSAENETRESET:
		return "WSAENETRESET: Net dropped connection or reset";
	case WSAECONNABORTED:
		return "WSAECONNABORTED: Software caused connection abort";
	case WSAECONNRESET:
		return "WSAECONNRESET: Connection reset by peer";
	case WSAENOBUFS:
		return "WSAENOBUFS: No buffer space available";
	case WSAEISCONN:
		return "WSAEISCONN: Socket is already connected";
	case WSAENOTCONN:
		return "WSAENOTCONN: Socket is not connected";
	case WSAESHUTDOWN:
		return "WSAESHUTDOWN: Can't send after socket shutdown";
	case WSAETOOMANYREFS:
		return "WSAETOOMANYREFS: Too many references, can't splice";
	case WSAETIMEDOUT:
		return "WSAETIMEDOUT: Connection timed out";
	case WSAECONNREFUSED:
		return "WSAECONNREFUSED: Connection refused";
	case WSAELOOP:
		return "WSAELOOP: Too many levels of symbolic links";
	case WSAENAMETOOLONG:
		return "WSAENAMETOOLONG: File name too long";
	case WSAEWOULDBLOCK:
		return "WSAEWOULDBLOCK: Operation would block";
	case WSAEINPROGRESS:
		return "WSAEINPROGRESS: Operation now in progress";
	case WSAEALREADY:
		return "WSAEALREADY: Operation already in progress";
	case WSAENOTSOCK:
		return "WSAENOTSOCK: Socket operation on non-socket";
	case WSAEDESTADDRREQ:
		return "WSAEDESTADDRREQ: Destination address required";
	case WSAEMSGSIZE:
		return "WSAEMSGSIZE: Message too long";
	case WSAEPROTOTYPE:
		return "WSAEPROTOTYPE: Protocol wrong type for socket";
	case WSAENOPROTOOPT:
		return "WSAENOPROTOOPT: Bad protocol option";
	case WSAEPROTONOSUPPORT:
		return "WSAEPROTONOSUPPORT: Protocol not supported";
	case WSAESOCKTNOSUPPORT:
		return "WSAESOCKTNOSUPPORT: Socket type not supported";
	case WSAEOPNOTSUPP:
		return "WSAEOPNOTSUPP: Operation not supported on socket";
	case WSAEINVAL:
		return "WSAEINVAL: Invalid argument";
	case WSAEMFILE:
		return "WSAEMFILE: Too many open files";
	case WSAEINTR:
		return "WSAEINTR: Interrupted system call";
	case WSAEBADF:
		return "WSAEBADF: Bad file number";
	case WSAEFAULT:
		return "WSAEFAULT: Bad address";
	default:
		return "Socket Err: Unknown error"; 
	}
#else 
	return strerror(msg_no); 
#endif 
}


static int tcp_read(int sock, unsigned char* buffer, unsigned int buflen,
					int timeout, char* error, char* msg)
{
	if (timeout >= 0) {
		struct timeval tv;
		fd_set rfds;
		FD_ZERO(&rfds);
		FD_SET(sock, &rfds);
		tv.tv_sec = timeout / 1000;
		tv.tv_usec = (timeout % 1000) * 1000;
		int rc = select(sock + 1, &rfds, NULL, NULL, &tv);
		if (rc == -1) {
			error_printf(error, "Fallita la select");
			error_printf(msg, "Fallita la select");
			return -1;
		} else if (rc == 0) {
			error_printf(msg, "Ricevuto timeout");
			error_printf(error, "Ricevuto timeout");
			return 0;
		}
		if ( !FD_ISSET(sock, &rfds)) {
			return 0;
		}
	}
	int len = 0;
	error_printf(msg, "faccio una recv di lung=%d", buflen);
	len = recv(sock, (char*)buffer, buflen, MSG_NOSIGNAL);
	if (len < 0) {
		int error_code = get_sock_error();
#ifndef _WIN32
		if (error_code == EAGAIN) {
			error_printf(msg, "recv: EAGAIN");
			error_printf(error, "recv: EAGAIN");
			return 0;
		} else if (error_code == EPIPE) {
			error_printf(msg, "recv: Il client ha chiuso la connessione (header 1)");
			error_printf(error, "recv: Il client ha chiuso la connessione (header 1)");
			return -1;
		}
#endif			
		error_printf(msg, "errore sulla recv (%s)", get_sock_error_message(error_code));
		error_printf(error, "errore sulla recv (%s)", get_sock_error_message(error_code));
		return -1;
	}
	if (len == 0) {
		error_printf(msg, "recv: Il client ha chiuso la connessione (header 2)");
		error_printf(error, "recv: Il client ha chiuso la connessione (header 2)");
		return 0;
	}
	return len;
}


static double gettimer()
{
	struct timeval  tv;

	gettimeofday(&tv, NULL);
	return tv.tv_sec + (tv.tv_usec / 1e6);
}

static string to_string(unsigned short int val)
{
	char s[100];

	
	sprintf(s, "%d", (int) val);
	return string(s);
}


static void substitute(const string & var, string & orig, 
					   const string & val)
{
	string::size_type idx = 0;

	while (idx < orig.size() && (idx = orig.find(var, idx)) != string::npos) {
		orig.replace(idx, var.size(), val);
		idx += val.size();
	}
}

/*
//Replaces all the instances of search with replace in string; returns the number of substitutions done
static unsigned int ReplaceString(std::string & string,const std::string & search,const std::string & replace)
{
	unsigned int ret=0;
	for(std::string::size_type pos=string.find(search);pos!=string.npos;ret++,pos=string.find(search,++pos))
	{
		if(search.length()>replace.length())
			string.erase(pos,search.length()-replace.length());
		if(search.length()<replace.length())
			string.insert(pos,replace.length()-search.length(),_T(' '));
		string.replace(pos,replace.length(),replace);
	}
	return ret;
}
*/
static int set_cloexec_flag (int fd, int value)
{
#ifdef WIN32
	return 0;
#else
	if (fd == -1) {
		return -1;
	}
	int oldflags = fcntl (fd, F_GETFD, 0);
	
	if (value != 0) {
		oldflags |= FD_CLOEXEC;
	} else {
		oldflags &= ~FD_CLOEXEC;
	}
	
	return fcntl (fd, F_SETFD, oldflags);
#endif
}




static string get_rfc1123_time(void)
{
	char buffer[64];

/*
	struct timeval tv;
	struct tm *tms;

	gettimeofday(&tv, NULL);
	tms = localtime(&tv.tv_sec); 
	strftime(buffer, 64, "%a, %d %b %Y %H:%M:%S GMT%z", tms);
*/

	time_t rawtime;
	struct tm * tms;
	time ( &rawtime );
	tms = localtime ( &rawtime );
    strftime(buffer, 64, "%a, %d %b %Y %H:%M:%S GMT%z", tms);


	return buffer;
}









const std::string CEngWebSrvConnection::MIME_TEXT_HTML = "text/html";
const std::string CEngWebSrvConnection::MIME_TEXT_XML = "text/xml";
const std::string CEngWebSrvConnection::MIME_IMAGE_JPEG = "image/jpeg";



CEngWebSrvConnection::CEngWebSrvConnection()
{
	m_sock = -1;
	m_nCacheSize = CACHE_SIZE;
	m_pCache = new unsigned char[m_nCacheSize];
	if (m_pCache == NULL) {
		m_nCacheSize = 0;
	}
	m_nCacheDataSize = 0;
	Reset();
}

CEngWebSrvConnection::~CEngWebSrvConnection()
{
	Reset();
	SAFE_DELETE_ARRAY(m_pCache);
}

CEngWebSrvConnection* CEngWebSrvConnection::Duplicate()
{
	CEngWebSrvConnection* pConn = new CEngWebSrvConnection();

	if (pConn == NULL) {
		return NULL;
	}

	pConn->m_bHeaderSent = m_bHeaderSent;
	pConn->m_sFileName = m_sFileName;
	pConn->m_sPageName = m_sPageName;
	pConn->m_sPageParams = m_sPageParams;
	pConn->m_sClientAddr = m_sClientAddr;
	pConn->m_params = m_params;
	pConn->m_sMimeType = m_sMimeType;
	pConn->m_nCacheDataSize = m_nCacheDataSize;
	pConn->m_headerLines = m_headerLines;
	pConn->m_sServerName = m_sServerName;
	if (m_pCache == NULL) {
		pConn->m_pCache = NULL;
		m_nCacheSize = 0;
		pConn->m_nCacheDataSize = 0;
	} else {
		if (pConn->m_nCacheSize != m_nCacheSize) {
			
			delete [] pConn->m_pCache;
			pConn->m_pCache = new unsigned char[m_nCacheSize];
		}
		if (pConn->m_pCache == NULL) {
			pConn->m_nCacheSize = 0;
		} else {
			
			memcpy(pConn->m_pCache, m_pCache, m_nCacheDataSize);
		}
		pConn->m_nCacheDataSize = m_nCacheDataSize;
	}
	if ( m_sock != -1 ) {
		pConn->m_sock = m_sock;
		
		
		m_sock = -1;
	}

	return pConn;
}

void CEngWebSrvConnection::CloseSocket()
{
	Flush();
	if ( m_sock != -1 ) {
		shutdown(m_sock, 2);
		closesocket(m_sock);
		m_sock = -1;
	}
}

void CEngWebSrvConnection::Reset()
{
	CloseSocket();
	m_bHeaderSent = false;
	m_sFileName.clear();
	m_sPageName.clear();
	m_sPageParams.clear();
	m_sClientAddr.clear();
	m_params.clear();
	m_sMimeType = MIME_TEXT_HTML;
	m_nCacheDataSize = 0;
	m_headerLines.clear();
	m_sServerName = string(SERVER) + string("/") + string(ENG_WEBSRV_VERSION);
	m_sUserAgent.clear();
	m_sRequestHost.clear();
	m_sPostData.clear();
	m_sRequestType = string("GET");
}

void CEngWebSrvConnection::SetSocket(int sock)
{
	if ( m_sock != -1 ) {
		closesocket(m_sock);
	}
	m_sock = sock;
}


void CEngWebSrvConnection::AddHeaderLine(std::string line)
{
	m_headerLines.push_back(line);
}


std::string CEngWebSrvConnection::FindParam(std::string name)
{
	vector<pair<string, string> >::iterator wit;
	for (wit = m_params.begin(); wit != m_params.end(); wit++) {
		if ((*wit).first == name) {
			return (*wit).second;
		}
	}
	return string();
}


int CEngWebSrvConnection::ReadRequest(char* buffer, int buflen, char* error)
{
	const char* end_of_request = "\r\n\r\n";
	int rc;
	int offset = 0;
	char msg[1024] = "";
	while (true) {
		int timeout = 5000;

		rc = tcp_read(m_sock, (unsigned char*)&buffer[offset], 1, timeout, error, msg);
		if (rc < 0) {
			// errore
			buffer[offset] = '\0';
			return -1;
		} else if (rc == 0) {
			// lettura terminata			
			buffer[offset] = '\0';
			return offset;
		}
		offset++;
		if (offset >= buflen) {
			return -1;
		}
		// termina la stringa
		buffer[offset] = '\0';
		// cerca la fine dell'header
		if (offset > 4) {
			int size = (int)strlen(end_of_request);
			char* cp = &buffer[offset - size];
			if (strcmp(cp, end_of_request) == 0) {
				// richiesta terminata
				break;
			}
		}
	}
	return offset;
}

int CEngWebSrvConnection::ReadPostData(char* buffer, int buflen, char* error)
{
	const char* terminatore = "\r\n";
	const char* doppio_terminatore = "\r\n\r\n";
	int rc;
	int offset = 0;
	char msg[1024] = "";
//	while (true) {
		int timeout = 5000;

		rc = tcp_read(m_sock, (unsigned char*)&buffer[offset], buflen, timeout, error, msg);
		if (rc < 0) {
			// errore
			buffer[offset] = '\0';
			return -1;
		} else if (rc == 0) {
			// lettura terminata			
			buffer[offset] = '\0';
			return offset;
		}
		offset = rc;
		if (offset >= buflen) {
			return -1;
		}
		// termina la stringa
		buffer[offset] = '\0';
/*
		// cerca la fine dell'header
		if (offset > 4) {
			int size = (int)strlen(doppio_terminatore);
			char* cp = &buffer[offset - size];
			if (strcmp(cp, doppio_terminatore) == 0) {
				// richiesta terminata
				break;
			}
			size = (int)strlen(terminatore);
			cp = &buffer[offset - size];
			if (strcmp(cp, terminatore) == 0) {
				// richiesta terminata
				break;
			}
		}
*/
//	}
	return offset;
}



bool CEngWebSrvConnection::GetHeader(char* error)
{
	int buflen = 0;
	char buffer[4096] = "";

	buflen = ReadRequest(buffer, 4095, error);
	if (buflen < 0) {
		return false;
	}

#ifdef _DEBUG_WEBSRV
	printf("Parse_header e DecodeHexChars\n");
	fflush(stdout);
#endif 
	if (ParseHeader(buffer, buflen)) {
		DecodeHexChars(m_sFileName);

		if ( m_sRequestType == string("POST") ) {
			memset(buffer, 0x00, sizeof(buffer));
			buflen = ReadPostData(buffer, 4095, error);
			m_sPostData = buffer;
			if ( m_sPostData != string("") )
//				m_sPostData.erase("\r\n");
				DecodeHexChars(m_sPostData);
		}
		return true;
	} else {
		error_printf(error, "Header troppo lungo");
		return false;
	}
}

bool CEngWebSrvConnection::ParseHeader(char *buffer, const int length)
{
	char *endbuf, *EOL, *tmp;
	char localcopy[4096];
	int copylen;
	bool hasPost=false;

#ifdef _DEBUG_WEBSRV
	printf("Parse_header\n");
	fflush(stdout);
	printf("---------\n%s\n---------\n", buffer);
#endif 
	strncpy(localcopy, buffer, length+1);
	endbuf = buffer + length;
	tmp = strstr(buffer,"\r\n\r\n"); 
	if (tmp!=NULL) {
		int len = (int)strlen("\r\n\r\n");
		copylen = (int)(endbuf - tmp) -len;
		endbuf = tmp;
	} else {
		return false;
	}
	while (buffer < endbuf) {
		if (isspace(buffer[0]))	{
			buffer++;
			continue;
		}
		EOL=strchr(buffer, '\n');
		if (EOL == NULL) EOL=endbuf;

		if (EOL-buffer < 4) {
			buffer++;
			continue;
		}
		if (strncmp("GET ", buffer, 4)==0){
			m_sRequestType=string("GET");
			
			buffer+=4;
			tmp=strchr(buffer, ' ');
			if (tmp == 0) {
				tmp=EOL-1;
				// HTTP version 9;
			} else {
				EOL = tmp;
				// HTTP version 10;
			}
			if (tmp > endbuf) continue;
			if ((tmp-buffer) <= 1) {
				m_sFileName = "";
			} else {
				*EOL = 0;
				m_sFileName = buffer;
				if (strncmp(buffer, "http://", 7) == 0) {
					m_sFileName = strchr(&buffer[7], '/');
				}
#ifdef _DEBUG_WEBSRV
				printf("Parse_URL\n");
				fflush(stdout);
#endif 
				ParseURL();
			} 
			buffer=EOL+1;	
			continue;
		}else if (strncmp("POST ", buffer, 5)==0){
			m_sRequestType=string("POST");
			hasPost=true;
			buffer+=5;
			tmp=strchr(buffer, ' ');
			if (tmp == 0) {
				tmp=EOL-1;
				// HTTP version 9;
			} else {
				EOL = tmp;
				// HTTP version 10;
			}
			if (tmp > endbuf) continue;
			if ((tmp-buffer) <= 1) {
				m_sFileName = "";
			} else {
				*EOL = 0;
				m_sFileName = buffer;
				if (strncmp(buffer, "http://", 7) == 0) {
					m_sFileName = strchr(&buffer[7], '/');
				}
#ifdef _DEBUG_WEBSRV
				printf("Parse_URL\n");
				fflush(stdout);
#endif 
				ParseURL();
			} 
			buffer=EOL+1;	
			continue;
		}else if (strncmp("User-Agent: ", buffer, 12) == 0) {
			
			buffer += 12;
			
			tmp = strchr(buffer, '\r');
			if (tmp != NULL) {
				*tmp = '\0';
			} else {
				// se il client ha ben formattato la richiesta da
				// qui non ci dovrebbe passare ma nel dubbio ....
				*EOL = '\0';
			}
			m_sUserAgent = buffer;
			buffer=EOL+1;
		} else if (strncmp("Host: ", buffer, 6) == 0) {
			
			buffer += 6;
			
			tmp = strchr(buffer, '\r');
			if (tmp != NULL) {
				*tmp = '\0';
			} else {
				// se il client ha ben formattato la richiesta da
				// qui non ci dovrebbe passare ma nel dubbio ....
				*EOL = '\0';
			}
			m_sRequestHost = buffer;
			buffer=EOL+1;
		}/*
		else if (hasPost) {
			tmp = strchr(buffer, '\r');
			if (tmp != NULL) {
				*tmp = '\0';
			} else {
				*EOL = '\0';
			}
			m_sPostData = buffer;
//			DecodeHexChars(m_sPostData);
			buffer=EOL+1;
		}*/
		buffer = EOL+1;
	}
	strncpy(buffer, localcopy, copylen+1);
#ifdef _DEBUG_WEBSRV
	printf("Parse_header terminata OK\n");
	fflush(stdout);
#endif 
	return true;
}

void CEngWebSrvConnection::ParseURL()
{
	string str(m_sFileName);
	string::size_type p, q;

	
	
	if ((p = str.find('?')) != string::npos) {
		
#ifdef _DEBUG_WEBSRV
		printf("Cut the pagename and get ready to read params after the ?\n");
		fflush(stdout);
#endif 
		m_sPageName = str.substr(0, p);
		if(str.length() == (p+1) )//se alla fine dell'url c'e' solo la ?
		{
			DecodeHexChars(m_sPageName);
			return;
		}
		DecodeHexChars(m_sPageName);
		m_sPageParams = str.substr(p);
		DecodeHexChars(m_sPageParams);
		str = str.substr(p+1);
	} else {
		
#ifdef _DEBUG_WEBSRV
		printf("There were no parameters fine parse_URL\n");
		fflush(stdout);
#endif 
		m_sPageName = str;
		DecodeHexChars(m_sPageName);
		return;
	}
	while (true) {
		if ((p = str.find('&')) != string::npos) {
			if ((q = str.find('=')) != string::npos) {
				string s1 = str.substr(0,q);
				string s2 = str.substr(q+1,p-q-1);
				DecodeHexChars(s1);
				DecodeHexChars(s2);
#ifdef _DEBUG_WEBSRV
				printf("Trovato parametro %s con valore %s\n",
					s1.c_str(), s2.c_str());
				fflush(stdout);
#endif 
				InsertParam(s1, s2);
			} else {
				m_sPageName = m_sFileName; 
				DecodeHexChars(m_sFileName);
#ifdef _DEBUG_WEBSRV
				printf("Fine ParseURL\n");
				fflush(stdout);
#endif 
				return;
			}
		} else {
			
			if ((q = str.find('=')) != string::npos) {
				string s1 = str.substr(0,q);
				string s2 = str.substr(q+1);
				DecodeHexChars(s1);
				DecodeHexChars(s2);
				InsertParam(s1, s2);
#ifdef _DEBUG_WEBSRV
				printf("Trovato parametro %s con valore %s - parse_URL\n",
					s1.c_str(), s2.c_str());
				fflush(stdout);
#endif 
				return;
			} else {
				m_sPageName = m_sFileName; 
				DecodeHexChars(m_sFileName);
#ifdef _DEBUG_WEBSRV
				printf("Fine parse_URL\n");
				fflush(stdout);
#endif 
				return;
			}
		}
		str = str.substr(p+1);
	}
}


void CEngWebSrvConnection::DecodeHexChars(std::string& URL)
{
	string::size_type idx=0;
	char val, val2, ch;

	substitute("+", URL, " ");
	while ((idx = URL.find("%", idx)) != string::npos) {
		val = URL[idx+1];

		if (val > 'Z') val-=0x20;
		val = val - '0';
		if (val < 0) val=0; 
		if (val > 9) val-=7;
		if (val > 15) val=15;

		val2 = URL[idx+2];
		if (val2 > 'Z') val2-=0x20;
		val2 = val2 - '0';
		if (val2 < 0) val2=0; 
		if (val2 > 9) val2-=7;
		if (val2 > 15) val2=15;

		ch = val*16+val2;
		URL.replace(idx, 3, 1, ch);
		idx += 1;
	}
}

std::string CEngWebSrvConnection::MakeHttpHeader(int type, int len)
{
	ostringstream os;
	string endline = string("\r\n");

	os << rfc2616_protocol;
	switch (type) {
		case 200:
			os << rfc2616_status_200;
			break;
		case 505:
			os << rfc2616_status_505;
			break;
		case 303:
			os << rfc2616_status_303;
			break;
		default:
			os << rfc2616_status_404;
			break;
	}
	string now = CEngWebSrvLib::CurrentTime();
	os << rfc2616_server << m_sServerName
		<< rfc2616_date << now
		<< rfc2616_content_type << m_sMimeType
		<< rfc2616_last_modified << now;
	if (len > 0) {
		os << rfc2616_content_length << len;
	}
	os << rfc2616_expires << now;

	
	vector<string>::iterator wit;
	for (wit = m_headerLines.begin(); wit != m_headerLines.end(); wit++) {
		os << endline << *wit;
	} 

	
	os << rfc2616_header_end;

	return os.str();
}

bool CEngWebSrvConnection::WriteHttpHeader(int type, unsigned int data_size, char* error)
{
	
	if (m_bHeaderSent) {
		return true;
	}
	string header = MakeHttpHeader(type, data_size);
	int header_len = (int)header.size();
	char *header_buf = new char[header_len];
	if (header_buf == NULL) {
		error_printf(error, "Errore di memoria");
		return false;
	}
	
	strncpy(header_buf, header.c_str(), header_len);
	
	
	
	if ( !DoWriteBuffer((unsigned char*)header_buf, header_len, error) ) {
		delete [] header_buf;
		return false;
	}
	delete [] header_buf;
	m_bHeaderSent = true;
	return true;
}


bool CEngWebSrvConnection::SendNotFound(unsigned char* buffer,
										unsigned int buffer_size,
										char* error)
{
	if (m_bHeaderSent) {
		
		error_printf(error, "Header gia' inviato");
		return false;
	}
	
	if ( !WriteHttpHeader(404, buffer_size, error) ) {
		return false;
	}

	
	if ( (buffer != NULL) && (buffer_size > 0) ) {
		return DoWriteBuffer(buffer, buffer_size, error);
	}
	return true;
}

bool CEngWebSrvConnection::SendInternalError(unsigned char* buffer,
											 unsigned int buffer_size,
											 char* error)
{
	if (m_bHeaderSent) {
		
		error_printf(error, "Header gia' inviato");
		return false;
	}
	
	if ( !WriteHttpHeader(505, buffer_size, error) ) {
		return false;
	}
	
	if ( (buffer != NULL) && (buffer_size > 0) ) {
		return DoWriteBuffer(buffer, buffer_size, error);
	}
	return true;
}

bool CEngWebSrvConnection::SendRedirect(std::string url, char* error)
{
	if (m_bHeaderSent) {
		
		error_printf(error, "Header gia' inviato");
		return false;
	}
	if ( url.empty() ) {
		error_printf(error, "Url non accettabile");
		return false;
	}
	
	std::string header = string("Location: ") + url;
	AddHeaderLine(header);
	
	if ( !WriteHttpHeader(303, 0, error) ) {
		return false;
	}
	return true;
}

bool CEngWebSrvConnection::SendBuffer(unsigned char* buffer,
									  unsigned int buffer_size,
									  char* error)
{
#ifdef _DEBUG_WEBSRV
	printf("SendBuffer - inizio\n");
	fflush(stdout);
#endif 

	
	
	if (!m_bHeaderSent) {
		if ( !WriteHttpHeader(200, buffer_size, error) ) {
			return false;
		}
	}
	
	
	bool ret = DoWriteBuffer(buffer, buffer_size, error);
	CloseSocket();
	return ret;
}

bool CEngWebSrvConnection::WriteBuffer(unsigned char* buffer,
									unsigned int buffer_size,
									char* error)
{
#ifdef _DEBUG_WEBSRV
	printf("WriteBuffer - inizio\n");
	fflush(stdout);
#endif 

	
	
	if (!m_bHeaderSent) {
		if ( !WriteHttpHeader(200, 0, error) ) {
			return false;
		}
	}
	
	
	return DoWriteBuffer(buffer, buffer_size, error);
}

bool CEngWebSrvConnection::SendString(std::string str, char* error)
{
	int len = (int)str.size();
	char *buf = new char[len];
	if (buf == NULL) {
		error_printf(error, "Errore di memoria");
		return false;
	}
	
	strncpy(buf, str.c_str(), len);
	if ( !SendBuffer((unsigned char*)buf, len, error) ) {
		delete [] buf;
		return false;
	}
	delete [] buf;
	return true;
}

bool CEngWebSrvConnection::WriteString(std::string str, char* error)
{
	int len = (int)str.size();
	char *buf = new char[len];
	if (buf == NULL) {
		error_printf(error, "Errore di memoria");
		return false;
	}
	
	strncpy(buf, str.c_str(), len);
	if ( !WriteBuffer((unsigned char*)buf, len, error) ) {
		delete [] buf;
		return false;
	}
	delete [] buf;
	return true;
}

bool CEngWebSrvConnection::DoWriteBuffer(unsigned char* buffer, 
									   unsigned int buffer_size,
									   char* error)
{
	
	unsigned int nCacheFree, nWritten, nRemain;
	unsigned char* offset;

	nCacheFree = m_nCacheSize - m_nCacheDataSize;
	if ( (m_pCache != NULL) && (nCacheFree > buffer_size) ) {
		
		memcpy(m_pCache + m_nCacheDataSize, buffer, buffer_size);
		m_nCacheDataSize += buffer_size;
		return true;
	}
	
	
	
	if (m_pCache != NULL) {
		memcpy(m_pCache + m_nCacheDataSize, buffer, nCacheFree);
		m_nCacheDataSize += nCacheFree;
		
		if ( !Flush(error) ) {
			return false;
		}
		nWritten = nCacheFree;
	} else {
		nWritten = 0;
	}

	
	
	
	offset = buffer + nWritten;
	nRemain = buffer_size - nWritten;
	while (nRemain > m_nCacheSize) {
		if ( !DoSocketWrite(offset, m_nCacheSize, error) ) {
			return false;
		}
		
		nWritten += m_nCacheSize;
		nRemain = buffer_size - nWritten;
		offset = buffer + nWritten;
	}

	
	if (m_pCache != NULL) {
		memcpy(m_pCache, offset, nRemain);
		m_nCacheDataSize = nRemain;
	} else {
		if ( !DoSocketWrite(offset, nRemain, error) ) {
			return false;
		}
	}

	return true;
}

bool CEngWebSrvConnection::Flush(char* error)
{
	if ( m_pCache == NULL) {
		return false;
	}
	bool ret = true;
	if (m_nCacheDataSize > 0) {
		ret = DoSocketWrite(m_pCache, m_nCacheDataSize, error);
	}
	m_nCacheDataSize = 0;
	return ret;
}


bool CEngWebSrvConnection::DoSocketWrite(unsigned char* buffer, 
									   unsigned int buffer_size,
									   char* error)
{
	unsigned int total_size;
	unsigned int step_size = SOCKET_STEP_SIZE;
	total_size = buffer_size;

	unsigned int sent_bytes = 0;

	while (sent_bytes < total_size) {
		unsigned char *buf = buffer + sent_bytes;
		int size = step_size;
		int to_be_sent = total_size - sent_bytes;
		if (to_be_sent <= size) {
			size = to_be_sent;
		}
		int rc = send(m_sock, (char*)buf, size, 0);
#ifndef _WIN32
		if ((rc == -1) && (errno == EAGAIN)) {
			error_printf(error, "Errore %d nella send", rc);
			continue;
		}
#endif
		if (rc < 0) {
			int error_code = get_sock_error();
#ifndef _WIN32
			if (errno == EPIPE) {
				error_printf(error, "Connessione chiusa dal client");
			} else {
				error_printf(error, "Errore nella send (%s)",
					get_sock_error_message(error_code));
			}
#else
			error_printf(error, "Errore nella send (%s)",
				get_sock_error_message(error_code));
#endif
			return false;
		}
		
		
		sent_bytes += rc;
	}

	
	return true;
}








const char* CEngWebSrvLib::Version()
{
	return ENG_WEBSRV_VERSION;
}

CEngWebSrvLib::CEngWebSrvLib(std::string address, unsigned short int webport)
{
	Init(address, webport);
}

CEngWebSrvLib::CEngWebSrvLib(unsigned short int webport)
{
	Init("", webport);
}


CEngWebSrvLib::CEngWebSrvLib()
{
	Init("", 0);
}

void CEngWebSrvLib::Init(std::string address, unsigned short int webport)
{
#ifdef WIN32
	WORD wVersionRequested;
	WSADATA wsaData;
	int err;

	wVersionRequested = MAKEWORD( 2, 2 );
	err = WSAStartup( wVersionRequested, &wsaData );
	if ( err != 0 ) {
		return;
	}


	if ( address.compare( std::string ( "" ) ) == 0 )
		FindWebAddress();
	
#endif
	
	pipe_signal_init();
	
	m_nMaxNumClients = 1;
	
	m_main_sock  = -1;
	
	m_nWebPort = webport;
	
	if ( address.compare( std::string ( "" ) ) != 0 )
		m_sWebAddress = address;
}

CEngWebSrvLib::~CEngWebSrvLib()
{
	StopListening();
#ifdef _WIN32
	WSACleanup();
#endif
}

bool CEngWebSrvLib::OpenSocket(char* error)
{
	struct sockaddr_in sin;
	int flags;
	int rc;

	CloseSocket();

	m_main_sock = (int)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
//	m_main_sock = (int)socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
	
	if (m_main_sock < 0) {
		error_printf(error, "errore durante la creazione del socket");
		return false;
	}
	flags = 1;
	rc = setsockopt(m_main_sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&flags, sizeof(int));
//	rc = setsockopt(m_main_sock, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&flags, sizeof(int));
	if (rc < 0) {
		CloseSocket();
		error_printf(error, "setsockopt fallita");
		return false;
	}
	sin.sin_family = AF_INET;
	if (m_sWebAddress.empty()) {
		sin.sin_addr.s_addr = INADDR_ANY;
	} else {
		sin.sin_addr.s_addr = inet_addr(m_sWebAddress.c_str());
	}
	sin.sin_port         = htons(m_nWebPort);
	if (bind(m_main_sock, (struct sockaddr *)&sin, sizeof(sin)) < 0) {
		CloseSocket();
		error_printf(error, "bind fallita");
		return false;
	}
	
	set_cloexec_flag(m_main_sock, 1);

	return true;
}

void CEngWebSrvLib::CloseSocket()
{
	if (m_main_sock > 0){
		closesocket(m_main_sock);
	}
	m_main_sock = -1;
}

bool CEngWebSrvLib::StartListening(std::string address, unsigned int port, 
								   char* error)
{
	m_sWebAddress = address;
	return StartListening(port, error);
}


bool CEngWebSrvLib::StartListening(unsigned int port, char* error)
{
	m_nWebPort = port;
	return StartListening(error);
}

bool CEngWebSrvLib::StartListening(char* error)
{
	if ( !OpenSocket(error) ) {
		return false;
	}
	if (listen(m_main_sock, m_nMaxNumClients) < 0) {
		int err = get_sock_error();
		CloseSocket();
		error_printf(error, "listen fallita (%s)", get_sock_error_message(err));
		return false;
	}
#ifndef WIN32
	set_fl(m_main_sock, O_NONBLOCK);
#endif
#ifdef _DEBUG_WEBSRV
	printf("Effettuata la listen sul mains socket\n");
	fflush(stdout);
#endif
	return true;
}


void CEngWebSrvLib::StopListening()
{
	CloseSocket();
}

bool CEngWebSrvLib::WaitConnection(CEngWebSrvConnection* pConn, int timeout)
{
	struct timeval tv;
	fd_set rfds;
	int rc;

	if (pConn == NULL) {
		return false;
	}

	pConn->Reset();

#ifdef _DEBUG_WEBSRV
	
	
#endif
	
          
	
	if (timeout >= 0) {
		FD_ZERO(&rfds);
		FD_SET(m_main_sock, &rfds);
		tv.tv_sec = timeout / 1000;
		tv.tv_usec = (timeout % 1000) * 1000;
		
		rc = select(m_main_sock + 1, &rfds, NULL, NULL, &tv);
		if (rc == -1) {
			return false;
		} else if (rc == 0) {
			
			return false;
		}
		if ( !FD_ISSET(m_main_sock, &rfds) ) {
			return false;
		}
	}
	if (!AcceptConnection(pConn)) {
		pConn->Reset();
		return false;
	}
	if( !pConn->GetHeader() ) {
		pConn->Reset();
		return false;
	}
	return true;
}


bool CEngWebSrvLib::AcceptConnection(CEngWebSrvConnection* pConn)
{
	struct sockaddr_in cliaddr;
#ifndef WIN32
	socklen_t len;
#else
	int len;
#endif 

	len = sizeof(cliaddr);
	int sock = (int)accept(m_main_sock, (struct sockaddr *)&cliaddr, &len);
	if (sock < 0) {
		return false;
	}
	set_cloexec_flag(sock, 1);

	string client_addr = inet_ntoa(cliaddr.sin_addr);
	int port = ntohs(cliaddr.sin_port);
	set_fl(sock, O_NONBLOCK);

	
	pConn->SetSocket(sock);
	
	pConn->SetClientAddr(client_addr);
	pConn->SetClientPort(port);
	
	pConn->SetServerName(m_sServerName);

	return true;
}

std::string CEngWebSrvLib::CurrentTime()
{
	char buffer[64];

/*
	struct timeval tv;
	struct tm *tms, loc_time;

	gettimeofday(&tv, NULL);
	tms = localtime(&tv.tv_sec);
	loc_time = *tms;
	strftime(buffer, 64, "%a, %d %b %Y %H:%M:%S GMT%z", &loc_time);
*/

	time_t rawtime;
	struct tm * tms;
	time ( &rawtime );
	tms = localtime ( &rawtime );
    strftime(buffer, 64, "%a, %d %b %Y %H:%M:%S GMT%z", tms);

	return string(buffer);
}







void CEngWebSrvLib::FindWebAddress(void)
{
#ifdef WIN32
	// Get the local hostname
	char szHostName[255];
	gethostname(szHostName, 255);
	struct hostent *host_entry;
	host_entry=gethostbyname(szHostName);
	m_sWebAddress = std::string( inet_ntoa (*(struct in_addr *)*host_entry->h_addr_list) );
#endif 

}
