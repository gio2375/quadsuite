#pragma once


/****************************************************************************
 * @(#)tlab_config.h: definition of the config library
 *
 * Copyright (c) 2010 Autostrade Tecnologie S.p.A.
 *
 *			   NOTICE
 * Acquisition, use, and distribution of this module and related
 * materials are subject to the restrictions of a licence agreement.
 *
 *
 *	HISTORY
 *  20.06.2002	Mirko Pasqualetti
 *				Created
 *  24.06.2002	Mirko Pasqualetti
 *				Added C++ class CTlabConfig
 *	11.09.2002	Mirko Pasqualetti & Antonio Capasso
 *				Aggiunto il controllo dei valori di default
 *	22.10.2002	Mirko Pasqualetti
 *				Aggiunta la funzione print_last_error
 *	 3.12.2003	Mirko Pasqualetti
 *				Aggiunta la possibilita' di leggere valori contenenti spazi
 *	 13.2.2004	Mirko Pasqualetti
 *				Aggiunta la possibilita' di leggere files xml
 *				Corretto bug nella write_file e nella deallocazione
 *	 21.6.2004	Mirko Pasqualetti
 *				Aggiunta la possibilita' di decidere se usare o meno i valori
 *				di default nella init
 *	 21.7.2004	Mirko Pasqualetti
 *				Nei files di configurazione plain si leggono anche stringhe
 *				che contengono spazi
 *	 11.8.2004	Mirko Pasqualetti
 *				Se alla init si passa un file di configurazione e fallisce la read
 *				ritorna errore anziche' mettere i valori di default
 *				Corretto un bug per i files senza estensione
 *	19.4.2005	Mirko Pasqualetti
 *				Corretto un bug per cui si creava un crash se il nome del file
 *				di configurazione e' una stringa vuota
 *	19.7.2005	Mirko Pasqualetti
 *				Aggiunta la possibilita' di scrivere interi in formato esadecimale
 *	23.8.2005	Mirko Pasqualetti
 *				Aggiunti i commenti in stile doxygen
 *				Corretto bug in GetFloat
  *	30.1.2006	Mirko Pasqualetti
 *				Aggiunta la funzione config_build_xml che genera un buffer xml a partire
 *				dal file di configurazione
 *	5.4.2006	Mirko Pasqualetti
 *				Tolta una printf rimasta per errore
 *				aggiunta config_file_set_param per cambiare un valore su un file di configurazione
 *	7.6.2006	Mirko Pasqualetti
 *				Aggiunta la config_file_del_param
 *				Aggiunti i programmi config_get_value e config_set_value. Questi non fanno 
 *				esattamente parte della libreria ma e' utile tenerli aggiornati con essa
 *	19.9.2006	Mirko Pasqualetti
 *				Chiarificati alcuni messaggi di errore
  *	9.11.2006	Gregorio Molinari
 *				Corretto un bug in Windows aggiungendo la funzione: "mystrdup" a sostituire "strdup"
 ****************************************************************************
 */
#ifndef TLAB_CONFIG_H
#define TLAB_CONFIG_H
/*
#include <sstream>
#include <iostream>
#include <iterator>
#include <stdio.h>
#include <stdarg.h>

using namespace std;
*/
/*
#ifdef __cplusplus
extern "C" {
#endif
#include <string.h>
*/
//#include <stdlib.h>
//#include <stdio.h>


#ifndef _WIN32
#include <unistd.h>
#else
#include <windows.h>
#endif

#include <string>
#include <sstream>
#include <stdio.h>

#define TLAB_CONFIG_VERSION "1.15"


/**
*******************************************************************************
* @file tlab_config.h
* @brief
* <h2>COME UTILIZZARE LA LIBRERIA</h2>
*
* per utilizzare la libreria di configurazione si devono individuare i parametri
* da memorizzare ed attribuire a ciascuno di essi un indice <b>univoco</b>. <br>
* ad esempio si possono usare delle define come segue: <br>
* <code>
* #define CONFIG_NAME			0     <br>
* #define CONFIG_THRESHOLD		1     <br>
* #define CONFIG_FRAME_NUMBER	2     <br>
* #define CONFIG_PREFIX			3     <br>
* </code>
* <br>
* oppure una enumerazione come la seguente: <br>
* <code>
*	enum {						<br>
* &nbsp;		CONFIG_NAME,			<br>
* &nbsp;		CONFIG_THRESHOLD,		<br>
* &nbsp;		CONFIG_FRAME_NUMBER,	<br>
* &nbsp;		CONFIG_PREFIX,			<br>
*	};
* </code>
* <br>
* una volta che e' sato costruito un indice per ogni chiave si costruisce un array
* di chiavi da cercare sul file di configurazione. Ogni elemento di questo array
* e' costituito da una struttura di tipo tlab_config_key_t; in questa struttura
* sono indicati:
* <ul>
*   <li> l'indice stabilito prima per quel parametro
*   <li> la stringa che identifica il parametro nel file di configurazione
*   <li> la sezione del file di configurazione in cui si trova il parametro
*   <li> il tipo del parametro (intero, float, ecc.) secondo le define sopra
*   <li> il valore di default espresso come stringa
*   <li> un flag (con valore DEFAULT_ACCEPTED oppure DEFAULT_UNACCEPTED) che indica
*   se i valori di default sono accettabili o se deve necessariamente essere letto
*   un valore dal file di configurazione
* </ul>
* un esempio di dichiarazionedi tale array e' il seguente: <br>
* <code>
*	tlab_config_key_t keys[] = {  <br>
*		{ CONFIG_NAME, "NAME", "GENERAL", T_string, "mirko.pnt", DEFAULT_ACCEPTED}, <br>
*		{ CONFIG_THRESHOLD, "THRESHOLD", "GENERAL", T_float, "0.1", DEFAULT_UNACCEPTED}, <br>
*		{ CONFIG_FRAME_NUMBER, "FRAME_NUM", "GENERAL", T_int, "1"}, <br>
*		{ CONFIG_PREFIX, "PREFIX", "GENERAL", T_char, "c"}, <br>
*	}; <br>
* </code>
* a questo punto e' possibile inizializzare la struttura di configurazione
* con una chiamata del tipo <br>
* <code> 
*	tlab_config_t* config;   <br>
*	int num_key;   <br>
*	num_key = sizeof(keys) / sizeof(tlab_config_key_t);   <br>
*	config = config_init("file.cfg", keys, 4);   <br>
* </code>   <br>
* se la struttura viene allocata correttamente e' possibile recuperare i parametri
* con le funzioni config_get_char, config_get_int, ecc. specificando l'indice
* univoco del parametro
*
* <hr>
*
* La classe <i>CTlabConfig</i> dichiarata sotto e' visibile (grazie ad una #ifdef) solo se
* il presente file viene incluso in un file c++.
* le dichiarazioni e le funzioni sono del tutto analoghe alle funzioni c
* la classe non e' altro che una interfaccia che richiama le funzioni c
********************************************************************************
*/


// Tipi di dato consentiti

/**
* \def T_unused indica un tipo di dati sconosciuto
*/
#define T_unused 0
/**
* \def T_int indica un tipo di dati intero con segno 
*      (eventualmente scritto in esadecimale)
*/
#define T_int   1
/**
* \def T_float indica un tipo di dati float con segno 
*/
#define T_float 2
/**
* \def T_string indica un tipo di dati string cioe' un
*      buffer di caratteri terminato da \0
*/
#define T_string 3
/**
* \def T_string indica un tipo di dati string cioe' un
*      buffer di caratteri terminato da l valore 0
*/
#define T_char 4


// indica se per un parametro si puo' accettare un valore di default
#define DEFAULT_ACCEPTED 1
#define DEFAULT_UNACCEPTED 0


/**
* @struct tlab_config_key struttura della chiave della tabella di configurazione
* @typedef tlab_config_key_t chiave della tabella di configurazione
*/
typedef struct tlab_config_key {
	int m_index; //!< indice all'interno del file
    char *m_key_string; //!< valore da ricercare nel file
    char *m_section; //!< sezione in cui ricercare il valore
    int m_type;//!< tipo della variabile (intero, stringa, ecc.)
	char* m_default_value;//!< valore di default espresso come stringa
	int m_default_accepted;//!< indica se per si puo' accettare un valore di default
} tlab_config_key_t;

/**
* @struct tlab_config struttura principale, contiene la tabella di configurazione
*  e le informazioni sul file di configurazione
* @typedef tlab_config_t tipo di dati config
*/
typedef struct tlab_config {
	char m_config_file[1024]; //!< nome del file di configurazione
	struct _tlab_config_entry * m_entries; //!< vettore con tutte le entries con i valori
	int m_num_entries; //!< dimensione del vettore con le entries
} tlab_config_t;


//------------------------------------------------
//
//  Strutture interne alla libreria
//
//------------------------------------------------
// valore della variabile
typedef union _tlab_config_value {
	int	m_int_value;
    char* m_string_value;
	char m_char_value;
    float m_float_value;
} tlab_config_value_t;

// entry del vettore all'interno della struttura
typedef struct _tlab_config_entry {
	// valore
	tlab_config_value_t m_value;
	// valore da ricercare nel file
    char *m_key_string;
    // sezione in cui ricercare il valore
    char *m_section;
    // tipo della variabile
    int m_type;
	// flag che indica se la entry ha il valore di default o meno
	int m_is_default;
} tlab_config_entry_t;

/*
#ifdef __cplusplus
}
#endif




#ifdef __cplusplus
// Implementazione della classe CTlabConfig

*/


// routine che esegue la fgets per files di testo in windows
// o in unix indifferentemente (fgets universale)
static char *my_fgets_u(char *string, int size, FILE * fp)
{
    char *cp;

    cp = fgets(string, size, fp);
    if (cp == NULL) {
		return NULL;
	}

    cp = strchr(string, '\r');
    if (cp != NULL) {
		*cp = 0;
	}

    return string;
};
// toglie gli spazi all'inizio di una stringa
static void my_ltrim_string(char* string)
{
	char tmp[1024];
	unsigned int i;

	// toglie gli spazi all'inizio
	i = 0;
	while (1) {
		if (string[i] == 0) {
			// ha finito la stringa: ritorna
			return;
		}
		if ( (string[i] != ' ') && (string[i] != '\t') ){
			// ha trovato un carattere
			break;
		}
		i++;
	}
	// copia la stringa temporanea
	strcpy(tmp, string + i);
	
	strcpy(string, tmp);
};
static void my_trim_string(char* string)
{
	char tmp[1024];
	unsigned int i;

	// toglie gli spazi all'inizio
	i = 0;
	while (1) {
		if (string[i] == 0) {
			// ha finito la stringa: ritorna
			return;
		}
		if ( (string[i] != ' ') && (string[i] != '\t') ){
			// ha trovato un carattere
			break;
		}
		i++;
	}
	// copia la stringa temporanea
	strcpy(tmp, string + i);

	// toglie gli spazi dalla fine della stringa
	i = (unsigned int)strlen(tmp) -1;
	while (1) {
		if (i == 0) {
			// ha finito la stringa
			break;
		}
		if ( (string[i] != ' ') && (string[i] != '\t') ){
			// ha trovato un carattere
			break;
		}
		tmp[i] = 0;
		i--;
	}
	
	strcpy(string, tmp);
};

static std::string utf8_encode(std::string str)
{
	if(str.empty())
		return std::string("");
	std::ostringstream os;
	unsigned int i;

	try
	{
	for (i = 0; i < str.length(); i++) {
		char ch = str.at(i);
		if ( ((ch >= '0') && (ch <= '9')) ||
			 ((ch >= 'a') && (ch <= 'z')) ||
			 ((ch >= 'A') && (ch <= 'Z')) ||
			 (ch == ':') || 
			 (ch == '/') || 
			 (ch == '.') || 
			 (ch == ' ') || 
			 (ch == ',') || 
			 (ch == '?') || 
			 (ch == '-') || 
			 (ch == '_') || 
			 (ch == '(') || 
			 (ch == ')') || 
			 (ch == '[') || 
			 (ch == ']') || 
			 (ch == '{') || 
			 (ch == '}') || 
			 (ch == '#') || 
			 (ch == '+') || 
			 (ch == '*') || 
			 (ch == '^') || 
			 (ch == '%') || 
			 (ch == '!') || 
			 (ch == '|') || 
			 (ch == '=') ){
			 
			 os << ch;
		} 
		else if(ch == '"'){
			os << "&quot;";
		}
		else if(ch == '&'){
			os << "&amp;";
		}
		else if(ch == '>'){
			os << "&gt;";
		}
		else if(ch == '<'){
			os << "&lt;";
		}
		else if(ch == '\''){
			os << "&apos;";
		}
/*
		else if(ch == 'à'){
			os << "&#224;";
		}
		else if(ch == 'è'){
			os << "&#232;";
		}
		else if(ch == 'é'){
			os << "&#233;";
		}
		else if(ch == 'ì'){
			os << "&#236;";
		}
		else if(ch == 'ò'){
			os << "&#242;";
		}
		else if(ch == 'ù'){
			os << "&#249;";
		}
*/
		else {
			char tmp[10];
			sprintf(tmp, "&#%d;", ch&0x0FF);
			os << tmp;
		}
	}
	}catch(...)
	{
		return std::string("exception on utf8_encode");
	}
	return os.str();
};





/**
* @class CTlabConfig
* @brief questa classe e' un wrapper per poter usare le funzioni della tlab_config
*  in un codice c++ in maniera piu' semplice da usare
*/
class CTlabConfig {
	tlab_config_t* m_pConfig;
	bool bValid;

public:
	/**
	* costruttore di default
	*/
	CTlabConfig();
	/**
	* costruttore con parametri. RIchiama la init
	* @sa Init
	*/
	CTlabConfig(tlab_config_key_t* keys, int num_keys, const char* filename = NULL, bool check_default=true);
	~CTlabConfig();
	/**
	* @sa config_init
	* @sa config_init_with_default_check
	*/
	bool Init(tlab_config_key_t* keys, int num_keys, const char* filename = NULL, bool check_default=true);

	/**
	* @sa config_check_default_values
	*/
	bool CheckDefault(tlab_config_key_t* keys, int num_keys);

	/**
	* @sa config_free
	*/
	void Free();

	/**
	* @sa config_read_file
	*/
	bool ReadFile(const char* filename = NULL);

	/**
	* @sa config_write_file
	*/
	bool WriteFile(const char* filename = NULL);

	/**
	* @sa config_get_char
	*/
	char GetChar(int ind);
	/**
	* @sa config_get_int
	*/
	int GetInt(int ind);
	/**
	* @sa config_get_float
	*/
	float GetFloat(int ind);
	/**
	* @sa config_get_string
	*/
	char* GetString(int ind);
	/**
	* @sa config_set_char
	*/
	bool SetChar(int ind, const char c);
	/**
	* @sa config_set_int
	*/
	bool SetInt(int ind, const int i);
	/**
	* @sa config_set_float
	*/
	bool SetFloat(int ind, const float f);
	/**
	* @sa config_set_string
	*/
	bool SetString(int ind, const char* string);


	bool SetAndSaveChar(int ind, const char c, const char* filename);
	bool SetAndSaveInt(int ind, const int i, const char* filename);
	bool SetAndSaveFloat(int ind, const float f, const char* filename);
	bool SetAndSaveString(int ind, const char* string, const char* filename);
	/**
	* Recupera il nome del file di configurazione
	* @param name buffer dove verra' scritto il nome del file di configurazione
	* @return true in caso di esecuzione corretta e false altrimenti
	*/
	bool GetConfigFileName(char* name);


	/**
	* @sa config_get_last_error
	*/
	static void GetLastError(char* string, int size);


	/**
	* @sa config_file_set_param
	*/
	static bool FileSetParam(const char* filename, const char* option, const char* value, const char* section = NULL);
	/**
	* @sa config_file_del_param
	*/
	static bool FileDelParam(const char* filename, const char* option, const char* section = NULL);


	std::string BuildXmlElement(std::string head)
	{
		int i;
		tlab_config_entry_t * entry;
		std::string xml = "";

		if (m_pConfig == NULL) {
			xml = "<"+head+"></"+head+">\r\n";
			return xml;
		}
		std::ostringstream os;
		std::string val;
		os << "<" << head.c_str() << ">\r\n";
		for (i = 0; i < m_pConfig->m_num_entries; i++) {
			entry = &(m_pConfig->m_entries[i]);
			if(entry && entry->m_key_string){
				// scrive l'xml del valore trovato
				os << "\t\t<" << entry->m_key_string << ">";
				if (entry->m_type == T_string) {
					val = std::string(entry->m_value.m_string_value);
					os << utf8_encode(val).c_str();
				}else if (entry->m_type == T_int) {
					os << entry->m_value.m_int_value;
				}else if (entry->m_type == T_float) {
					os << entry->m_value.m_float_value;
				}else if (entry->m_type == T_char) {
					os << entry->m_value.m_char_value;
				}
				os << "</" << entry->m_key_string << ">\r\n";
			}
		}
		// scrive la fine del tag head
		os << "</" << head.c_str() << ">\r\n";
		xml = os.str();
		return xml;
	};

	/**
	* @sa config_build_xml
	*/
	static const char* BuildXML(const char* filename, const char *head = "config")
	{
//	return NULL;
	
	std::string ss;
		std::ostringstream os;
		char section[1024];
		FILE* fp;

		strcpy(section, "GENERAL");

		// apre il file
		fp = fopen(filename, "r");
		if ( fp == NULL) {
			return "Impossibile aprire il file";
		}
		// scrive l'intestazione xml
	//	strcpy(res, "<?xml version='1.0' encoding='UTF-8' standalone='no'?>\r\n");
		os << "<" << head << ">\r\n";

		// scrive la prima sezione (GENERAL)
		os << "\t<section name =\"" << section << "\">\r\n";

		// scorre il file e costruisce l'xml
		while ( !feof(fp) ) {
			char line[1024], option[1024], value[1024], *cp;

			// legge una riga
			if (my_fgets_u(line, 1024, fp) == NULL) {
				break;
			}
			// elimina il fine riga
			cp = strchr(line, '\r');
			if (cp != NULL) {
				*cp = 0;
			}
			cp = strchr(line, '\n');
			if (cp != NULL) {
				*cp = 0;
			}
			// toglie i commenti
			cp = strchr(line, '#');
			if (cp != NULL) {
				*cp = 0;
			}
			// toglie spazi all'inizio ed alla fine
			my_ltrim_string(line);
			// se dopo queste operazioni la stringa e' vuota passa alla riga successiva
			if (strlen(line) == 0) {
				continue;
			}

			if (line[0] == '[') {
				// stiamo entrando in una sezione
				cp = strchr(line, ']');
				// controllo se la parentesi si chiude
				if (cp == NULL)
					continue; // passa alla riga successiva
				// faccio terminare la stringa
				*cp = 0;

				// copio la sezione corrente
				strcpy(section, &line[1]);
				
				// chiude la sezione precedente
				os <<  "\t</section>\r\n";
				// apre la nuova sezione
				os << "\t<section name =\"" << section << "\">\r\n";

				// passa alla riga successiva
				continue;
			}

			// cerca lo spazio
			cp = strchr(line, '=');
			if (cp == NULL) {
				// cerca un tab
				cp = strchr(line, ' ');
				if (cp == NULL) {
					// cerca un =
					cp = strchr(line, '\t');
				}
			}
			// controlla se ha trovato qualcosa
			if (cp == NULL) {
				//errore: la riga non contiene parametri
				continue;
			}

			// copia il nome
			*cp = 0;
			strcpy(option, line);

			if (strlen(option) == 0) {
				continue;
			}

			// cerca l'inizio del valore
			cp++;
			// scorre la stringa (nota: il seguente ciclo finisce sicuramente perche'
			// ci sara' alla fine uno \0)
			while ( (*cp == ' ') || (*cp == '\t') || (*cp == '=')) {
				cp++;
			}
			strcpy(value, cp);

			// toglie gli spazi all'inizio ed alla fine
			my_trim_string(option);
			my_ltrim_string(value);

			// scrive l'xml del valore trovato
			os << "\t\t<" << option << ">" << value << "</" << option << ">\r\n";
		}
		// chiude il file
		fclose(fp);

		// scrive la fine della sezione
		os << "\t</section>\r\n";

		// scrive la fine del tag head
		os << "</" << head << ">\r\n";
		std::string xml = os.str();
		return xml.c_str();	
	};

	bool isValid(){return bValid;};
};
//#endif // __cplusplus


#endif				// TLAB_CONFIG_H
