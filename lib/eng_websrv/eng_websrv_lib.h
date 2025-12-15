
/*****************************************************************
 *
 *	File:  eng_websrv_lib.h
 *	       header della classe  CEngWebSrvLib
 *
 * All rights reserved. The Autostrade Tecnologie S.p.A. software License Agreement
 * specifies the terms and conditions for use and redistribution.
 *
 *	Copyright (c) 2010	Autostrade Tecnologie S.p.A.
 *
 *
 * HISTORY
 * versione 0.0.6	Mirko Pasqualetti
 *					Corretto un bug sulla scrittura di buffers multipli
 *					sulla stessa connessione(WriteBuffer)
 * versione 1.0.0	Mirko Pasqualetti
 *					Aggiunti i commenti in stile javadoc per una generazione
 *					automatica della documentazione
 * versione 1.0.1	Mirko Pasqualetti
 * 					Aggiunta la funzione AddHeaderLine alla CEngWebSrvConnection
 * versione 1.0.2	Mirko Pasqualetti
 * 					Corretto bug in AddHeaderLine
 * versione 1.0.3	Mirko Pasqualetti
 *					Aggiunta la set_cloexec_flag anche al socket principale
 * versione 1.0.4	Mirko Pasqualetti
 *					Aggiunta la SendRedirect
 *					Aggiunta la portabilita' su cygwin
 * versione 1.0.5	Mirko Pasqualetti
 *					Corretto un memory leak sulla CEngWebSrvConnection
 * versione 1.0.6	Mirko Pasqualetti
 *					Esportato il parametro Host della richiesta http
*****************************************************************
 */




#ifndef ENG_WEBSRV_LIB_H
#define ENG_WEBSRV_LIB_H


//headers del namespace std della STL
#include <map>
#include <vector>
#include <string>
#include <sstream>

#ifdef _WIN32
// disabilita un warning del visual studio 6
#pragma warning (disable : 4786)
#endif

/**
* @class CEngWebSrvConnection 
* @author Mirko Pasqualetti
* @short Contiene tutti i dati di una connessione ricevuta
*  contiene anche il socket usato per la comunicazione <br>
*  Questa classe viene usata per leggere i dati passati dal client
*  e per inviare la risposta
*/
class CEngWebSrvConnection
{
	friend class CEngWebSrvLib;
	// flag che indica che l'header e' stato inviato
	bool m_bHeaderSent;
	//descrittore socket per gestione servizio http con client
	int m_sock;
	// file richiesto (completo di parametri)	
	std::string	m_sFileName;
	// pagina richiesta
	std::string m_sPageName;
	// parametri richiesti	
	std::string m_sPageParams;
	// User-Agent del client
	std::string m_sUserAgent;
	// Host richiesto dal client
	std::string m_sRequestHost;
	// tipo di richiesta (GET, POST)
	std::string m_sRequestType;
	// indirizzo del client
	std::string	m_sClientAddr;
	// porta del client
	unsigned short int m_nClientPort; // IN HOST BYTE ORDER!!!!
	// parametri ricevuti
	std::vector< std::pair<std::string, std::string> > m_params;
	// dati di POST
	std::string m_sPostData;
	// Nome del Server
	std::string m_sServerName;
	// mime type della risposta
	std::string m_sMimeType;
	// righe da aggiungere all'header della risposta
	std::vector<std::string> m_headerLines;

	// cache da inviare
	unsigned char *m_pCache;
	// dimensione della cache
	unsigned int m_nCacheSize;
	// dimensione dei dati nella cache
	unsigned int m_nCacheDataSize;


public:
	/**
	* Mime type di tipo html
	*/
	static const std::string MIME_TEXT_HTML;
	/**
	* Mime type di tipo xml
	*/
	static const std::string MIME_TEXT_XML;
	/**
	* Mime type di tipo jpeg
	*/
	static const std::string MIME_IMAGE_JPEG;

public:
	/**
	* Costruttore di default. Inizializza la classe
	*/
	CEngWebSrvConnection();
	/**
	* Distruttore. Rilascia le risorse
	*/
	~CEngWebSrvConnection();
	/**
	* Azzera tutte le variabili e chiude eventuali socket attivi
	*/
	void Reset();
	/**
	* Controlla se la connessione e' aperta
	* @return true se la connessione e' aperta e false altrimenti
	*/
	bool IsOpen() { return (m_sock > 0); };
	/**
	* Svuota la cache e la scrive sul socket
	* @param error puntatore ad una stringa dove viene scritto un
	*  eventuale messaggio di errore
	* @return true in caso di esecuzione corretta e false altrimenti
	*/
	bool Flush(char* error = NULL);
	/**
	* Recupera un parametro a partire dal nome
	* @param name nome del parametro da cercare
	* @return se trova il parametro ritorna il suo valore, altrimenti una 
	*  stringa vuota
	*/
	std::string FindParam(std::string name);
	/**
	* Recupera il nome della pagina richiesta dal client
	* @return il nome della pagina
	*/
	std::string GetPage() { return m_sPageName;};
	/**
	* Recupera il file richiesto dal client. Il file e' composto dalla
	* pagina richiesta piu' tutti gli eventuali parametri passati in GET
	* @return il nome del file
	*/
	std::string GetFullPath() { return m_sFileName; };
	/**
	* Recupera l'user agent del client
	* @return il nome dell'user agent
	*/
	std::string GetUserAgent() { return m_sUserAgent; };
	/**
	* Recupera ll'host richiesto dal client
	* @return il nome dell'host
	*/
	std::string GetRequestHost() { return m_sRequestHost; };
	/**
	* Recupera i dati passati in POST
	* @return dati di POST
	*/
	std::string GetPostData() { return m_sPostData; };
	/**
	* Recupera l'indirizzo ip usato dal client per la connessione
	* @return indirizzo ip del client
	*/
	std::string GetClientAddr() { return m_sClientAddr; };
	/**
	* Recupera la porta usata dal client per la connessione
	* @return la porta del client
	*/
	unsigned short int GetClientPort() { return m_nClientPort; } ;
	/**
	* Imposta il mime type che verra' usato per inviare la risposta al
	* client
	* @param il mime type desiderato
	*/
	void SetMimeType(std::string type) { m_sMimeType = type; };
	/**
	* Invia un buffer al client e poi chiude la connessione. Una volta chiusa
	* la connessione non sara' piu' possibile inviare altri dati
	* @param buffer buffer da inviare al client
	* @param buffer_size dimensione del buffer da inviare
	* @param error puntatore ad una stringa dove viene scritto un
	*  eventuale messaggio di errore
	* @return true in caso di esecuzione corretta e false altrimenti
	*/
	bool SendBuffer(unsigned char* buffer, unsigned int buffer_size, 
		char* error = NULL);
	/**
	* Invia una stringa al client e poi chiude la connessione. Una volta chiusa
	* la connessione non sara' piu' possibile inviare altri dati
	* @param str stringa da inviare al client
	* @param error puntatore ad una stringa dove viene scritto un
	*  eventuale messaggio di errore
	* @return true in caso di esecuzione corretta e false altrimenti
	*/
	bool SendString(std::string str, char* error = NULL);
	/**
	* Invia un buffer al client senza chiudere la connessione. 
	* Questa funzione permette di inviare altri buffers in seguito. <br>
	* Serve per invio di buffers grossi spezzati in piu' parti
	* @param buffer buffer da inviare al client
	* @param buffer_size dimensione del buffer da inviare
	* @param error puntatore ad una stringa dove viene scritto un
	*  eventuale messaggio di errore
	* @return true in caso di esecuzione corretta e false altrimenti
	*/
	bool WriteBuffer(unsigned char* buffer, unsigned int buffer_size,
		char* error = NULL);
	/**
	* Invia un buffer al client senza chiudere la connessione.
	* Questa funzione permette di inviare altri buffers in seguito. <br>
	* Serve per invio di buffers grossi spezzati in piu' parti
	* @param buffer buffer da inviare al client
	* @param buffer_size dimensione del buffer da inviare
	* @param error puntatore ad una stringa dove viene scritto un
	*  eventuale messaggio di errore
	* @return true in caso di esecuzione corretta e false altrimenti
	*/
	bool WriteString(std::string str,char* error = NULL);
	/**
	* Invia al client una risposta http con codice di errore 404 (<b>Not found</b>)
	* ed in seguito chiude la connessione
	* @param buffer buffer da inviare al client (tale buffer viene tipicamente
	*  visualizzato dal browser, se non viene inviato il browser usa una pagina
	*  di default)
	* @param buffer_size dimensione del buffer suddetto
	* @param error puntatore ad una stringa dove viene scritto un
	*  eventuale messaggio di errore
	* @return true in caso di esecuzione corretta e false altrimenti
	*/
	bool SendNotFound(unsigned char* buffer = NULL, unsigned int buffer_size = 0,
					char* error = NULL);
	/**
	* Invia al client una risposta http con codice di 303 (<b>Redirect</b>)
	* ed in seguito chiude la connessione
	* @param url url verso cui eseguire il redirect
	* @param error puntatore ad una stringa dove viene scritto un
	*  eventuale messaggio di errore
	* @return true in caso di esecuzione corretta e false altrimenti
	*/
	bool SendRedirect(std::string url, char* error = NULL);
	/**
	* Invia al client una risposta html con codice di errore 505 (<b>Internal Server
	* Error </b>) ed in seguito chiude la connessione
	* @param buffer buffer da inviare al client (tale buffer viene tipicamente
	*  visualizzato dal browser, se non viene inviato il browser usa una pagina
	*  di default)
	* @param buffer_size dimensione del buffer suddetto
	* @param error puntatore ad una stringa dove viene scritto un
	*  eventuale messaggio di errore
	* @return true in caso di esecuzione corretta e false altrimenti
	*/
	bool SendInternalError(unsigned char* buffer = NULL, unsigned int buffer_size = 0,
					char* error = NULL);
	/**
	* Recupera un vettore con tutti i parametri della connessione. I parametri sono
	* memorizzati come coppie nome - valore.
	* @return il vettore con le coppie di parametri. Se non ci sono parametri o c'e'
	*  un errore il vettore non contiene elementi
	*/
	std::vector< std::pair<std::string, std::string> > GetParams() { return m_params; };

	/**
	* Aggiunge una riga da scrivere nell'header html dopo quelli "classici"
	* @param line riga da aggiungere nell'header
	*/
	void AddHeaderLine(std::string line);

	/**
	* Duplica i dati di una connessione trasferendo il socket. Con questa funzione
	* viene allocata una nuova connessione su cui vengono copiati tutti i dati. <br>
	* Il socket viene assegnato alla nuova connessione e quindi ogni operazione
	* di scrittura sulla connessione corrente fallira'
	* @return la nuova connessione
	*/
	CEngWebSrvConnection* Duplicate();

protected:
	//inserisce in coda la coppia parametro valore
	void InsertParam(std::string& param, std::string& value) {
		m_params.push_back(std::make_pair(param, value));
	};
	// imposta il socket
	void SetSocket(int sock);
	// chiude il socket (se si fa https va overloadata)
	void CloseSocket();
	// imposta i parametri del client
	void SetClientAddr(std::string addr) { m_sClientAddr = addr; };
	void SetClientPort(unsigned short int port) { m_nClientPort = port; } ;
	
	// imposta il nome del server
	void SetServerName(std::string sServerName) { m_sServerName = sServerName; };

	// legge i dati di POST inviati dal client
	int ReadPostData(char* buffer, int buflen, char* error);
	// legge la richiesta dal client
	int ReadRequest(char* buffer, int buflen, char* error);
	// recupera l'header
	bool GetHeader(char* error = NULL);
	//parserizza l'url
	void ParseURL();
	//decodifica alcuni caratteri
	void DecodeHexChars(std::string& URL);
	//parserizza l'header
	bool ParseHeader(char *buffer, const int length);
	//costruisce l' header http di risposta
	std::string MakeHttpHeader(int type, int len);
	// scrive un buffer in cache e, se necessario, sul socket
	bool DoWriteBuffer(unsigned char* buffer, unsigned int buffer_size, char* error = NULL);
	// scrive un buffer sul socket
	bool DoSocketWrite(unsigned char* buffer, unsigned int buffer_size, char* error);
	// Scrive l'header http
	bool WriteHttpHeader(int type, unsigned int data_size, char* error = NULL);
};




class CEngWebSrvLib {
	
	unsigned short int m_nWebPort;
	
	std::string m_sWebAddress;
	
	int m_main_sock;
	
	std::string m_sServerName;
	
	unsigned int m_nMaxNumClients;

public:
	static std::string CurrentTime();

public:
	
	CEngWebSrvLib();
	
	CEngWebSrvLib(unsigned short int webport);
	
	CEngWebSrvLib(std::string address, unsigned short int webport);
	
	virtual ~CEngWebSrvLib();
	
	static const char* Version();
	
	bool StartListening(std::string address, unsigned int port, char* error = NULL);
	
	bool StartListening(unsigned int port, char* error = NULL);
	
	bool StartListening(char* error = NULL);
	
	void StopListening();
	
	bool WaitConnection(CEngWebSrvConnection& conn, int timeout = -1)
	{
		return WaitConnection(&conn, timeout);
	}
	
	bool WaitConnection(CEngWebSrvConnection* pConn, int timeout = -1);
	
	void SetServerName(std::string sServerName) { m_sServerName = sServerName; };
	
	std::string GetServerName() { return m_sServerName; };
	
	std::string GetWebAddress() { return m_sWebAddress; };
	
	unsigned int GetWebPort() { return m_nWebPort; };
	
	bool IsActive() { return (m_main_sock > 0); };
	
	void SetMaxNumClients(unsigned int nMaxNumClients) { 
		m_nMaxNumClients = nMaxNumClients;
	};
	
	void FindWebAddress(void);

protected:
	
	void Init(std::string address, unsigned short int webport);
	
	bool OpenSocket(char* error = NULL);
	void CloseSocket();
	
	bool AcceptConnection(CEngWebSrvConnection* pConn);
};

#endif 
