


#ifndef _WIN32
#include <unistd.h>
#endif


#include "eng_websrv_lib.h"
#include "eng_websrv_d.h"





#define SAFE_DELETE(p) { if( p != 0 ) { delete p; p = 0; } }






static int g_rc = 0;











CEngWebSrvD::CEngWebSrvD(void)
{
	m_nWebPort = -1;
	m_bThreadRunning = true;
	m_bThreadDone = false;
#ifdef _WIN32
	m_hThread = 0;
#else
	m_pthread = 0;
#endif
}

CEngWebSrvD::~CEngWebSrvD(void)
{
	Stop();
}





bool CEngWebSrvD::IsActive()
{
	return ( m_bThreadRunning && !m_bThreadDone );
}

bool CEngWebSrvD::Start(int nWebPort)
{
	Stop();
	
	m_nWebPort = nWebPort;
	
	SetWatchDogFlag(true);

	Log(6, "CEngWebSrvD: Avvia il thread");

	
	m_bThreadRunning = true;
	m_bThreadDone = false;
	int err = 0;
#ifdef _WIN32
	m_hThread = CreateThread(NULL, 0, ThreadCallback,
		(void *)this, NULL, NULL);
	if (m_hThread == NULL) {
		Log(1, "CEngWebSrvD: Imposibile avviare il thread");
		err = -1;
	}
#else
	err = pthread_create(&m_pthread, NULL, ThreadCallback, this);
	if (err != 0) {
		Log(1, "CEngWebSrvD: Imposibile avviare il thread");
		m_pthread = 0;
	}
#endif
	if (err != 0) {
		m_bThreadRunning = false;
		m_bThreadDone = true;
		return false;
	}
	Log(6, "CEngWebSrvD: Start terminata con successo");
	return true;
}

void CEngWebSrvD::Stop()
{
	m_nWebPort = -1;

	Log(6, "CEngWebSrvD: Esegue uno stop");

#ifdef _WIN32
	m_bThreadRunning = false;
	if (m_hThread != NULL) {
		WaitForSingleObject(m_hThread, 4000);
		CloseHandle(m_hThread);
		m_hThread = NULL;
	}
	return;
#else
	int die_wait = 0;

	if (m_pthread) {
		if (m_bThreadDone) {
			pthread_join(m_pthread, NULL);
			m_pthread = 0;
			return;
		}
		m_bThreadRunning = false;
		while ((!m_bThreadDone) && (die_wait++ < 300)) {
			usleep(10000);
		}
		if (die_wait >= 300) {
			if (pthread_cancel(m_pthread)) {
				m_pthread = 0;
				return;
			}
		}
		pthread_join(m_pthread, NULL);
		m_pthread = 0;
	}
	m_bThreadRunning = false;
#endif
}

#ifdef _WIN32
DWORD WINAPI CEngWebSrvD::ThreadCallback(void* data)
{
	CEngWebSrvD *pThread = static_cast < CEngWebSrvD * >(data);
	return pThread->ThreadMain();
}
#else
void* CEngWebSrvD::ThreadCallback(void* data)
{
	CEngWebSrvD *pThread = static_cast < CEngWebSrvD * >(data);
	g_rc = pThread->ThreadMain();
	return (void*)(&g_rc);
}
#endif

int CEngWebSrvD::ThreadMain()
{
	CEngWebSrvLib* pWebServer;
	CEngWebSrvConnection* pConn;
	char error[1024];
	int rc = -1;
	
	pWebServer = new CEngWebSrvLib();
	if ( !pWebServer ) {
		goto end;
	}
	
	if ( !pWebServer->StartListening(m_nWebPort, error) ) {
		Log(2, "CEngWebSrvD: Impossibile avviare la listen sulla porta %d (%s)",
			m_nWebPort, error);
		goto end;
	}
	
	pConn = new CEngWebSrvConnection();
	if ( pConn == NULL ) {
		Log(2, "CEngWebSrvD: Errore di memoria durante l'allocazione di una connessione");
		goto end;
	}

	
	while ( m_bThreadRunning ) {
		
		SetWatchDogFlag(true);
		
		if ( !pWebServer->WaitConnection(pConn, 100) ) {
			continue;
		}
		Log(7, "CEngWebSrvD: Ricevuta una connessione");
		
		ProcessConnection(pConn);
		
		pConn->Reset();
	}

	Log(6, "CEngWebSrvD: ferma il server http");
	
	pWebServer->StopListening();

	rc = 0;

end:
	SAFE_DELETE(pConn);
	SAFE_DELETE(pWebServer);
	m_bThreadDone = true;

	return rc;
}


