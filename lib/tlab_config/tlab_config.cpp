/****************************************************************************
 * @(#)tlab_config.c: implementation of the config library
 *
 * Copyright (c) 2010 Autostrade Tecnologie S.p.A.
 *
 *			   NOTICE
 * Acquisition, use, and distribution of this module and related
 * materials are subject to the restrictions of a licence agreement.
 *
 ****************************************************************************
 */
//#include <string.h>
#include <assert.h>
#include <sys/stat.h>
#include <sstream>


/*
#include <stdlib.h>
#include <string>
#include <vector>
#include <sstream>
#include <iostream>
using namespace std;


#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <iostream>
#include <iterator>

*/


//using namespace std;

#ifdef WIN32
//#define stat _stat
//#define rename _rename
#else
#include <unistd.h>
#endif

#include "tlab_config.h"






#define MAX_STR_LEN 1024

#define DEFAULT_XML_HEADER "engine"









//------------------------------------------------
//
//  Variabili globali locali
//
//------------------------------------------------

static char g_last_error[1024] = "";



//------------------------------------------------
//
//  Funzioni locali
//
//------------------------------------------------

// Corregge un bug durante il debug in windows
static char* mystrdup(char* str){
	int size;
	char* res;
	size=strlen(str);
	res = (char*)calloc(size+10,1);
	if(res==NULL){
		return NULL;
	}
	strcpy(res, str);
	return res;
}

// controlla se una stringa contiene un numero
int is_number(char* string)
{
	unsigned int i;
	for (i = 0; i < strlen(string); i++) {
		if ( (string[i] < '0') || (string[i] > '9') ) {
			return -1;
		}
	}
	return 0;
}


// esegue una fprintf
static void my_fprintf(FILE* fp, const char* fmt, ...)
{
	va_list ap;
	
	va_start(ap, fmt);
#ifdef _WIN32
	if ( (fp == stdout) || (fp == stderr) ){
		vprintf(fmt, ap);
	} else {
		vfprintf(fp, fmt, ap);
	}
#else
	vfprintf(fp, fmt, ap);
#endif
	va_end(ap);
}

// toglie gli spazi all'inizio ed alla fine di una stringa
static void trim_string(char* string)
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
}
// toglie gli spazi all'inizio di una stringa
static void ltrim_string(char* string)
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
}
// toglie gli spazi alla fine di una stringa
static void rtrim_string(char* string)
{
	char tmp[1024];
	unsigned int i;


	// copia la stringa temporanea
	strcpy(tmp, string);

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
}

// esegue una atoi anche se ho un esadecimale
static int my_atoi(char* string)
{
	char* hex;
	int ret, pow;
	unsigned int i;

	if (strlen(string) < 2) {
		// troppo corto per essere un esadecimale
		// controlla che sia un numero
		if (is_number(string) != 0) {
			//printf("%s non e' un numero\n", string);
			return 0;
		}
		//printf("%s e' un numero\n", string);
		return atoi(string);
	}

	// controlla se e' un esadecimale
	if ( (string[1] != 'x') && (string[1] != 'X') ) {
		// e' in base 10
		//printf("%s e' base 10\n", string);
		return atoi(string);
	}
	// dovrebbe essere un esadecimale
	if (string[0] != '0') {
		// il primo carattere non e' uno 0: non torna qualcosa
		//printf("%s e' un esadecimale senza 0 all'inizio\n", string);
		return 0;
	}
	
	//printf("%s e' un esadecimale\n", string);

	// recupera l'inizio del valore esadecimale
	hex = string+2;
	// costruisce il valore finale
	ret = 0;
	pow = 1;
	for (i = 1; i <= strlen(hex); i++) {
		int val;
		char c;
		c = hex[strlen(hex) - i];
		// esegue la conversione hex -> bin
		val = 0;
		if ( (c >= '0') && (c <= '9') ) {
			val = c - '0';
		} else if ( (c >= 'A') && (c <= 'F') ) {
			val = c - 'A' + 10;
		} else if ( (c >= 'a') && (c <= 'f') ) {
			val = c - 'a' + 10;
		}
		// aggiorna il valore finale
		ret += (val * pow);
		//printf("%d) c=%c \t  pow = %d \t  val = %d \t ret = %d\n", i, c, pow, val, ret);
		// incrementa il valore del moltiplicatore
		pow *= 16;
	}
	return ret;
}

static void SetVal(tlab_config_t* config, char *option, char *value, char *section)
{
    int i;
	int size;

	size = config->m_num_entries;

    for (i = 0; i < size; i++) {
		if (config->m_entries[i].m_type == T_unused) {
			// chiave non impostata
			continue;
		}

		// se non sono nella sezione voluta passo alla entry successiva
		if (strcmp(config->m_entries[i].m_section, section) != 0) {
			continue;
		}

		if (strcmp(option, config->m_entries[i].m_key_string) == 0) {
			// a seconda del tipo di variabile imposta il dato
			switch (config->m_entries[i].m_type) {

			case T_char:
				config->m_entries[i].m_value.m_char_value = value[0];
				break;

			case T_int:
				config->m_entries[i].m_value.m_int_value = my_atoi(value);
				break;

			case T_float:
				config->m_entries[i].m_value.m_float_value = (float) atof(value);
				break;

			case T_string:
				if (config->m_entries[i].m_value.m_string_value != NULL) {
					free(config->m_entries[i].m_value.m_string_value);
				}
				config->m_entries[i].m_value.m_string_value = _strdup(value);
				break;
			}

			// imposta il valore come non piu' di default
			config->m_entries[i].m_is_default = 0;

			// esce dal ciclo
			break;
		}
    }
}


static void SetEntry(tlab_config_key_t* key, tlab_config_entry_t* entry)
{
	entry->m_type = key->m_type;
	entry->m_key_string = _strdup(key->m_key_string);
	entry->m_section = _strdup(key->m_section);

	// imposta il valore di default
	switch (entry->m_type) {
	case T_char:
		entry->m_value.m_char_value =	key->m_default_value[0];
		break;
	case T_int:
		entry->m_value.m_int_value = my_atoi(key->m_default_value);
		break;
	case T_float:
		entry->m_value.m_float_value = (float)atof(key->m_default_value);
		break;
	case T_string:
		entry->m_value.m_string_value = _strdup(key->m_default_value);

		break;
	}
	// imposta il flag che indica che e' un valore di default
	entry->m_is_default = 1;
}

static void write_single_entry(tlab_config_t* config, int index, FILE* fp)
{
	// a seconda del tipo di variabile imposta il dato
	switch (config->m_entries[index].m_type) {

	case T_char:
		my_fprintf(fp, "%s=%c\n",
			config->m_entries[index].m_key_string,
			config->m_entries[index].m_value.m_char_value);
		break;

	case T_int:
		my_fprintf(fp, "%s=%d\n",
			config->m_entries[index].m_key_string,
			config->m_entries[index].m_value.m_int_value);
		break;

	case T_float:
		my_fprintf(fp, "%s=%f\n",
			config->m_entries[index].m_key_string,
			config->m_entries[index].m_value.m_float_value);
		break;

	case T_string:
		my_fprintf(fp, "%s=%s\n", 
			config->m_entries[index].m_key_string,
			config->m_entries[index].m_value.m_string_value);
		break;
	}
}

static void write_all_entries(tlab_config_t* config, int* written, FILE* fp)
{
	tlab_config_entry_t* entries;
	int num_entries, i;
//	char current_section[MAX_STR_LEN] = "GENERAL";
	char current_section[MAX_STR_LEN] = "";

	entries = config->m_entries;
	num_entries = config->m_num_entries;

	for (i = 0; i < num_entries; i++) {
		if (entries[i].m_type == T_unused) {
			// chiave non impostata
			continue;
		}
		// controlla se l'entry in posizione i deve essere scritta
		if (written[i] != 0)
			continue;
		// controlla se la sezione della entry corrisponde a quella attuale
		if (strcmp(current_section, entries[i].m_section)!=0) {
			// crea una nuova sezione
			my_fprintf(fp, "\n[%s]\n", entries[i].m_section);
			strcpy(current_section, entries[i].m_section);
		}
		// scrive l'entry
		write_single_entry(config, i, fp);

		// imposta l'entry come scritta
		written[i] = 1;
	}
}




static int find_entry_index(tlab_config_t* config, const char* key_string,
							const char* section)
{
	int i;
	int index = -1;

	assert(config != NULL);

	for (i = 0; i < config->m_num_entries; i++) {
		if ( (strcmp(config->m_entries[i].m_key_string, key_string)==0) &&
			 (strcmp(config->m_entries[i].m_section, section)==0) ) {
			index = i;
			break;
		}
	}

	return index;
}


static int config_read_file_plain(tlab_config_t* config, const char* filename)
{
	
	FILE* fp;
	char section[MAX_STR_LEN] = "GENERAL"; // sezione corrente
	char string[MAX_STR_LEN];
	char* cp;
	char option[MAX_STR_LEN], value[MAX_STR_LEN];

	fp = fopen(filename, "r");
    if (fp == NULL) {
		sprintf(g_last_error, "Impossibile aprire %s", filename);
		return -1;
	}
	int ret=0;


    while (!feof(fp)) {
		if (my_fgets_u(string, MAX_STR_LEN, fp) == NULL){
//			break;
			if(ferror(fp)){
				sprintf(g_last_error, "Errore nella lettura di %s", filename);
				ret=-1;
				break;
			}
			if(feof(fp))
				break;
			if(string==NULL)
				continue;
		}
		// toglie la fine della riga al valore
		cp = strchr(string, '\r');
		if (cp != NULL) {
			*cp = 0;
		}
		cp = strchr(string, '\n');
		if (cp != NULL) {
			*cp = 0;
		}

		if (string[0] == '#')
			continue;		// e' un commento

		if (string[0] == '[') {
			// stiamo entrando in una sezione
			cp = strchr(string, ']');
			// controllo se la parentesi si chiude
			if (cp == NULL)
				continue; // passa alla riga successiva
			// faccio terminare la stringa
			*cp = 0;
			// copio la sezione corrente
			strcpy(section, &string[1]);

			// passa alla riga successiva
			continue;
		}
/*
		// toglie un eventuale commento a meta' riga
		cp = strchr(string, '#');
		if (cp != NULL) {
			*cp = 0;
		}
*/
		// cerca lo spazio
		cp = strchr(string, '=');
		if (cp == NULL) {
			// cerca un tab
			cp = strchr(string, ' ');
			if (cp == NULL) {
				// cerca un =
				cp = strchr(string, '\t');
			}
		}
		// controlla se ha trovato qualcosa
		if (cp == NULL) {
			//errore: la riga non contiene parametri
			continue;
		}

		// copia il nome
		*cp = 0;
		strcpy(option, string);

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
		trim_string(option);
		ltrim_string(value);

		//printf("config_read_file_plain: option = <%s>", option);
		//printf("\tvalue = <%s>\n", value);

		// imposta il valore dell'opzione a seconda di quanto
		// impostato nella keytable
		SetVal(config, option, value, section);
    }

	fclose(fp);

    return ret;
}


/*
static int config_write_first_section(const char* filename, char *section)
{
	char name[1024];
	char tmp_name[MAX_STR_LEN];
	FILE* fp;
	FILE* fp_orig;
//	char section[MAX_STR_LEN] = "GENERAL"; // sezione corrente
//	char section[MAX_STR_LEN] = ""; // sezione corrente
	char string[MAX_STR_LEN], tmp_string[MAX_STR_LEN];
	char* cp;
	char option[MAX_STR_LEN], value[MAX_STR_LEN];
	struct stat filestatus;
	int i;
	int firstSectionWritten=0;
	int* written; // vettore che indica quale entry e' gia' stata scritta

	assert(config != NULL);

	written = calloc(config->m_num_entries, sizeof(int));

	if ( (filename != NULL) && (strlen(filename) > 0) ){
		if (strlen(filename) > 1023) {
			sprintf(g_last_error, "Impossibile scrivere su un file il cui nome ha dimensione %d (max=1023)", strlen(filename));
			return -1;
		}
		strcpy(name, filename);
	} else {
		strcpy(name, config->m_config_file);
	}

	// controlla se il file esiste
	if (stat(name, &filestatus) != 0) {
		// il file non esiste: si esce
		return 0;
	}

	// esiste gia' un file di configurazione precedente, si leggono i commenti
	// e le altre cose da quel file e le si scrivono in un file temporaneo
	// con i nuovi valori, alla fine si fara' un rename

	fp_orig = fopen(name, "r");
    if (fp_orig == NULL) {
		free(written);
		sprintf(g_last_error, "Impossibile aprire %s", name);
		return -1;
	}

	sprintf(tmp_name, "%s.tmp_config_filename.tmp", name);
	fp = fopen(tmp_name, "w");
	if (fp == NULL) {
		free(written);
		fclose(fp_orig);
		return -1;
	}

    while (!feof(fp_orig)) {
		if (fgets_u(string, MAX_STR_LEN, fp_orig) == NULL)
			break;

		if (string[0] == '#') {
			// scrive sul nuovo file
			my_fprintf(fp, "%s", string);
			continue;		// e' un commento
		}

		if (string[0] == '[') {
			strcpy(tmp_string, string);
			// stiamo entrando in una sezione
			cp = strchr(tmp_string, ']');
			// controllo se la parentesi si chiude
			if (cp == NULL) {
				// scrive sul nuovo file
				my_fprintf(fp, "%s", string);
				firstSectionWritten=1;
				continue; // passa alla riga successiva
			}
			// faccio terminare la stringa
			*cp = 0;
			// copio la sezione corrente
			strcpy(section, &tmp_string[1]);

			// scrive sul nuovo file
			my_fprintf(fp, "%s", string);

			firstSectionWritten=1;
			// passa alla riga successiva
			continue;
		}

		cp = strchr(string, '#');
		if (cp != NULL)
			*cp = 0;

		if (sscanf(string, "%s %s", option, value) < 2) {
			// scrive sul nuovo file
			my_fprintf(fp, "%s", string);
			continue;  // errore nella sscanf, passa alla riga successiva
		}

		// cerca nella struttura la chiave letta
		i = find_entry_index(config, option, section);
		if (i < 0) {
			// non e' stata trovata alcuna entry: non si copia nel nuovo file
			continue;
		}
		if(firstSectionWritten==0){
			my_fprintf(fp, "[%s]", section);
			firstSectionWritten=1;			
		}
		//scrive nel file la nuova entry
		write_single_entry(config, i, fp);

		// indica che l'entry corrente e' stata scritta
		written[i] = 1;
    }

	// scrive eventuali entries non scritte
	write_all_entries(config, written, fp);

	fclose(fp);
	fclose(fp_orig);

	// rinomina il file
	unlink(name);
	rename(tmp_name, name);

	// libera la ram
	free(written);

    return 0;
}
*/


static int config_write_file_plain(tlab_config_t* config, const char* filename)
{
	char name[1024];
	char tmp_name[MAX_STR_LEN];
	FILE* fp;
	FILE* fp_orig;
	char section[MAX_STR_LEN] = "GENERAL"; // sezione corrente
//	char section[MAX_STR_LEN] = ""; // sezione corrente
	char string[MAX_STR_LEN], tmp_string[MAX_STR_LEN];
	char* cp;
	char option[MAX_STR_LEN], value[MAX_STR_LEN];
	struct stat filestatus;
	int i;
	int firstSectionWritten=0;
	int* written; // vettore che indica quale entry e' gia' stata scritta

	assert(config != NULL);

	written = (int *)calloc(config->m_num_entries, sizeof(int));

	if ( (filename != NULL) && (strlen(filename) > 0) ){
		if (strlen(filename) > 1023) {
			sprintf(g_last_error, "Impossibile scrivere su un file il cui nome ha dimensione %d (max=1023)", strlen(filename));
			return -1;
		}
		strcpy(name, filename);
	} else {
		strcpy(name, config->m_config_file);
	}

	// controlla se il file esiste
	if (stat(name, &filestatus) != 0) {
		// il file non esiste: si crea un file nuovo
		fp = fopen(name, "w");
		if (fp == NULL) {
			free(written);
			sprintf(g_last_error, "Impossibile aprire %s", name);
			return -1;
		}
		write_all_entries(config, written, fp);
		fclose(fp);
		free(written);
		return 0;
	}

	// esiste gia' un file di configurazione precedente, si leggono i commenti
	// e le altre cose da quel file e le si scrivono in un file temporaneo
	// con i nuovi valori, alla fine si fara' un rename

	fp_orig = fopen(name, "r");
    if (fp_orig == NULL) {
		free(written);
		sprintf(g_last_error, "Impossibile aprire %s", name);
		return -1;
	}

	sprintf(tmp_name, "%s.tmp_config_filename.tmp", name);
	fp = fopen(tmp_name, "w");
	if (fp == NULL) {
		free(written);
		fclose(fp_orig);
		return -1;
	}

    while (!feof(fp_orig)) {
		if (my_fgets_u(string, MAX_STR_LEN, fp_orig) == NULL)
			break;

		if (string[0] == '#') {
			// scrive sul nuovo file
			my_fprintf(fp, "%s", string);
			continue;		// e' un commento
		}

		if (string[0] == '[') {
			strcpy(tmp_string, string);
			// stiamo entrando in una sezione
			cp = strchr(tmp_string, ']');
			// controllo se la parentesi si chiude
			if (cp == NULL) {
				// scrive sul nuovo file
				my_fprintf(fp, "%s", string);
				firstSectionWritten=1;
				continue; // passa alla riga successiva
			}
			// faccio terminare la stringa
			*cp = 0;
			// copio la sezione corrente
			strcpy(section, &tmp_string[1]);

			// scrive sul nuovo file
			my_fprintf(fp, "%s", string);

			firstSectionWritten=1;
			// passa alla riga successiva
			continue;
		}

		cp = strchr(string, '#');
		if (cp != NULL)
			*cp = 0;

		if (sscanf(string, "%s %s", option, value) < 2) {
			// scrive sul nuovo file
			my_fprintf(fp, "%s", string);
			continue;  // errore nella sscanf, passa alla riga successiva
		}

		// cerca nella struttura la chiave letta
		i = find_entry_index(config, option, section);
		if (i < 0) {
			// non e' stata trovata alcuna entry: non si copia nel nuovo file
			continue;
		}
		if(firstSectionWritten==0){
			my_fprintf(fp, "[%s]", section);
			firstSectionWritten=1;			
		}
		//scrive nel file la nuova entry
		write_single_entry(config, i, fp);

		// indica che l'entry corrente e' stata scritta
		written[i] = 1;
    }

	// scrive eventuali entries non scritte
	write_all_entries(config, written, fp);

	fclose(fp);
	fclose(fp_orig);

	// rinomina il file
	_unlink(name);
	rename(tmp_name, name);

	// libera la ram
	free(written);

    return 0;
}


static int config_write_file_plain2(tlab_config_t* config, const char* filename)
{
	char name[1024];
	char tmp_name[MAX_STR_LEN];
	FILE* fp;
	char section[MAX_STR_LEN] = "GENERAL"; // sezione corrente
//	char section[MAX_STR_LEN] = ""; // sezione corrente
	struct stat filestatus;
	int* written; // vettore che indica quale entry e' gia' stata scritta

	assert(config != NULL);

	written = (int *)calloc(config->m_num_entries, sizeof(int));

	if ( (filename != NULL) && (strlen(filename) > 0) ){
		if (strlen(filename) > 1023) {
			sprintf(g_last_error, "Impossibile scrivere su un file il cui nome ha dimensione %d (max=1023)", strlen(filename));
			return -1;
		}
		strcpy(name, filename);
	} else {
		strcpy(name, config->m_config_file);
	}

	sprintf(tmp_name, "%s.tmp_config_filename.tmp", name);
	fp = fopen(tmp_name, "w");
	if (fp == NULL) {
		free(written);
		return -1;
	}
	write_all_entries(config, written, fp);
	fclose(fp);

	// controlla se il file esiste
	if (stat(name, &filestatus) == 0) {
		// il file esiste: si cancella
		_unlink(name);
	}
	// rinomina il file
	rename(tmp_name, name);

	// libera la ram
	free(written);

    return 0;
}


static void append_string(char** src, int* src_size, char* string)
{

	if ( (strlen(*src) + strlen(string)) > *src_size ) {
		// si deve eseguire una reallocazione
		char* tmp, *old;
		int new_size;
		// alloca di nuovo la stringa
		new_size = (*src_size) * 2 + strlen(string);
		tmp = (char *)malloc(new_size);
		// copia i dati sulla nuova stringa
		strcpy(tmp, *src);
		*src_size = new_size;
		// assegna il nuovo valore
		old = *src;
		*src = tmp;
		// elimina il vecchio
		free(old);
	}
	strcat(*src, string);
}

static void append_char(char** src, int* src_size, char c)
{
	char string[2];
	string[0] = c;
	string[1] = 0;
	append_string(src, src_size, string);
}

static void remove_chars(char* string, unsigned int num_chars)
{

	unsigned int size = (unsigned int)strlen(string);
	if (num_chars < size) {
		string[size - num_chars] = 0;
	} else {
		string[0] = 0;
	}
}

// stati della ricerca
#define START_TAG_SEARCH 0
#define START_TAG 1
#define INSIDE_TAG 2
#define SUSPECT_END_TAG 3
#define END_TAG 4

// Legge l'header xml in un buffer
// buffer (in): buffer con i dati
// buffer_size (in): dimensione del buffer
// ritorna numero di caratteri processati oppure -1
// NOTA: per ora l'header non viene parserizzato.
static int read_header(char* buffer, unsigned int buffer_size)
{
	char c;
	unsigned int buffer_pos;
	char* tmp;

	buffer_pos = 0;
	/*
	*	1) Cerca l'inizio del tag header
	*/
	while ( buffer_pos < buffer_size ) {
		// legge un carattere
		c = buffer[buffer_pos];
		buffer_pos++;
		// sostituisce un tab con uno spazio
		if ( (c == '\t') || (c == '\r') || (c == '\n') ) {
			continue;
		}
		if (c == '<') {
			// ha trovato l'inizio dell'header
			break;
		}
	}
	if (buffer_pos >= buffer_size) {
		return -1;
	}
	
	/*
	*	2) Controlla l'header
	*/
	tmp = buffer + buffer_pos;
	if ( strncmp(tmp, "?xml", 4) != 0 ) {
		return -1;
	}
	buffer_pos += 4;

	/*
	*	1) Cerca la fine del tag header
	*/
	while ( buffer_pos < buffer_size ) {
		// legge un carattere
		c = buffer[buffer_pos];
		buffer_pos++;
		// sostituisce un tab con uno spazio
		if ( (c == '\t') || (c == '\r') || (c == '\n') ) {
			continue;
		}
		if (c == '>') {
			// ha trovato la fine dell'header
			break;
		}
	}
	if (buffer_pos >= buffer_size) {
		return -1;
	}

	return buffer_pos;
}

/*
 * Trova il contenuto di un tag contenuto in un buffer
 * buffer (in): buffer con i dati
 * buffer_size (in): dimensione del buffer
 * processed_chars (out): numero di caratteri processati
 * tag_name (out): nome del tag trovato
 * tag_attribute (out): eventuale attributo del tag
 * tag_value_ret (out): buffer con il contenuto del tag
 * tag_value_size_ret (out): dimensione del buffer dei risultati
 */
static int find_tag(char* buffer, int buffer_size,
		int* processed_chars,
		char* tag_name, char* tag_attribute,
		char** tag_value_ret, int* tag_value_size_ret)
{
	char start_tag[MAX_STR_LEN];
	char end_tag[MAX_STR_LEN];

	// buffer che contiene il tag
	char* tag_value;
	// dimensione del tag
	int tag_value_size;
	// dimensione del buffer che contiene il tag
	int tag_value_buf_size;

	char* tmp_buffer;
	unsigned int tmp_buffer_size;

	unsigned int first_char, last_char;

	char c;
	unsigned int buffer_pos;


	int status;
	// valori per i commenti
	char last_chars[4];
	int prev_status = -1;
	
	strcpy(tag_name, "");
	strcpy(tag_attribute, "");

	tag_value_buf_size = MAX_STR_LEN;
	tag_value = (char *)calloc(tag_value_buf_size, sizeof(char));
	if (tag_value == NULL) {
		return -1;
	}
	tag_value_size = 0;

	buffer_pos = 0;
	status = START_TAG_SEARCH;
	c = last_chars[0] = last_chars[1] = last_chars[2] = last_chars[3]= 0;


	while ( (status != END_TAG) && (buffer_pos < buffer_size) ) {
		// scorre il buffer con i caratteri precedenti
		last_chars[0] = last_chars[1];
		last_chars[1] = last_chars[2];
		last_chars[2] = c;

		// legge un carattere
		c = buffer[buffer_pos];
		buffer_pos++;
		// sostituisce un tab con uno spazio
		if ( (c == '\t') || (c == '\r') || (c == '\n') ) {
			c = ' ';
		}

		switch (status) {

		case START_TAG_SEARCH:
			{
				// scorre alla ricerca del tag
				if (c == '<') {
					// inizia il tag
					status = START_TAG;
					strcpy(start_tag, "");
				}
				break;
			}

		case START_TAG:
			{
				if (c == '>') {
					// fine del tag di start
					// controlla se ci sono atributi
					char* cp;
					cp = strchr(start_tag, ' ');
					if (cp != NULL) {
						// c'e' un attributo
						*cp = 0;
						strcpy(tag_name, start_tag);
						cp++;
						while (*cp == ' ') {
							cp++;
						}
						strcpy(tag_attribute, cp);
					} else {
						// non ci sono attributi
						strcpy(tag_name, start_tag);
					}
					// cambia lo stato
					status = INSIDE_TAG;
				} else {
					// aggiunge il carattere
					sprintf(start_tag, "%s%c", start_tag, c);
				}
				break;
			}

		case INSIDE_TAG:
			{
				if (c == '<') {
					// e' finito il valore
					status = SUSPECT_END_TAG;
					strcpy(end_tag, "");
				} else {
					append_char(&tag_value, &tag_value_buf_size, c);
					tag_value_size++;
				}
				break;
			}

		case SUSPECT_END_TAG:
			{
				// controlla se e' il tag giusto
				if ( (c == '>') && (strcmp(end_tag + 1, start_tag) == 0) ){
					// il tag e' finito
					status = END_TAG;
				} else {
					// aggiunge il carattere appena letto
					sprintf(end_tag, "%s%c", end_tag, c);
					// per il confronto aggiunge 1 in quanto
					// alla fine del tag c'e' un /
					if (strlen(end_tag + 1) > strlen(start_tag)) {
						// non era la fine del tag voluto
						status = INSIDE_TAG;
						append_string(&tag_value, &tag_value_buf_size, "<");
						tag_value_size += 2;
						append_string(&tag_value, 
							&tag_value_buf_size, end_tag);
						tag_value_size += (unsigned int)strlen(end_tag);
					}
				}
				break;
			}

		}
	}
	
	if (status != END_TAG) {
		if (tag_value != NULL) {
			free(tag_value);
			tag_value = NULL;
		}
		return -1;
	}

	//
	// rimuove gli spazi iniziali e/o finali
	//
	// cerca il primo carattere
	for (first_char = 0; first_char < tag_value_buf_size; first_char++) {
		if ( tag_value[first_char] != ' ') {
			break;
		}
	}
	// cerca l'ultimo carattere
	for (last_char = (tag_value_size - 1); last_char > 0; last_char--) {
		if ( (tag_value[last_char] != ' ') &&
			 (tag_value[last_char] != 0) ) {
			break;
		}
	}
	// alloca un nuovo buffer
	tmp_buffer_size = (last_char - first_char) + 2;
	tmp_buffer = (char *)malloc(tmp_buffer_size);
	if (tmp_buffer == NULL) {
		free(tag_value);
		return -1;
	}

	// copia i dati sul buffer
	memcpy(tmp_buffer, tag_value + first_char, tmp_buffer_size);
	tmp_buffer[tmp_buffer_size - 1] = 0;

	// elimina l'altro buffer
	free(tag_value);

	// assegna i nuovi valori
	tag_value = tmp_buffer;
	tag_value_buf_size = tmp_buffer_size;

	// cupia i valuri sui buffers di uscita
	*tag_value_ret = tag_value;
	*tag_value_size_ret = tag_value_buf_size;
	*processed_chars = buffer_pos;

	return 0;
}

/*
 * Rimuove i commenti da un buffer di caratteri
 */
#define INSIDE_COMMENT 100
#define SEARCH_COMMENT 101
static void remove_comments(char** buf, int* buf_size)
{
	char* buffer;
	unsigned int buffer_size;

	char* tmp_buffer;
	unsigned int tmp_buffer_pos;

	unsigned int buffer_pos;

	int status;
	
	buffer = *buf;
	buffer_size = *buf_size;

	tmp_buffer = (char *)calloc(buffer_size, sizeof(char));
	if (tmp_buffer == NULL) {
		return;
	}

	buffer_pos = tmp_buffer_pos = 0;
	status = SEARCH_COMMENT;


	while ( buffer_pos < buffer_size ) {

		switch (status) {

		case SEARCH_COMMENT:
			{
				if ( (buffer[buffer_pos] == '<') &&
					 (buffer_size - buffer_pos > 5) &&
					 (buffer[buffer_pos + 1] == '!') &&
					 (buffer[buffer_pos + 2] == '-') &&
					 (buffer[buffer_pos + 3] == '-') ) {
					// e' un commento
					status = INSIDE_COMMENT;
				} else {
					// copia i dati
					tmp_buffer[tmp_buffer_pos] = buffer[buffer_pos];
					tmp_buffer_pos++;
				}

				break;
			}
	
		case INSIDE_COMMENT:
			{
				if ( (buffer[buffer_pos] == '>') &&
					 (buffer[buffer_pos - 1] == '-') && 
					 (buffer[buffer_pos - 2] == '-') ) {
						// fine del commento
					status = SEARCH_COMMENT;
				}
				break;
			}
		}

		// incerementa il buffer
		buffer_pos++;
	}

	// copia i dati sul buffer
	free(*buf);
	*buf_size = tmp_buffer_pos;
	*buf = (char *)malloc(tmp_buffer_pos);
	if (*buf != NULL) {
		memcpy(*buf, tmp_buffer, tmp_buffer_pos);
		free(tmp_buffer);
	}
}





/*
 * Parserizza una sezione
 * config (in/out): struttura con i dati di configurazione
 * section_name (in): nome della sessione
 * data_buffer (in): bufer con i dati contenuti nel tag della sessione
 * data_buffer_size (in): dimensione del buffer con i dati
 * data_buffer_offset (in): offset del buffer con la sezione
 * processed_chars (out): numero di caratteri processati
 */
static int parse_section_xml(tlab_config_t* config,
			char* section_name,
			char* data_buffer,
			unsigned int data_buffer_size,
			unsigned int data_buffer_offset,
			unsigned int* processed_chars)
{
	int rc;
	unsigned int total_processed;
	char tag_name[MAX_STR_LEN], tag_attribute[MAX_STR_LEN];
	char* tag_value = NULL;
	int tag_value_size;

	char* section_buffer = data_buffer + data_buffer_offset;
	unsigned int section_buffer_size = data_buffer_size;

	total_processed = 0;
	while (total_processed < section_buffer_size-1) {
		char* buffer;
		unsigned int buffer_size;
		int processed;

		buffer = section_buffer + total_processed;
		buffer_size = section_buffer_size - total_processed;

		rc = find_tag(buffer, buffer_size,
			&processed,
			tag_name, tag_attribute,
			&tag_value, &tag_value_size);
		if (rc < 0) {
			return -1;
		}
		total_processed += processed;
		// Adesso inserisce il valore trovato nella struttura config
		// .....
		// .....
		// .....
		// imposta il valore dell'opzione a seconda di quanto
		// impostato nella keytable
		SetVal(config, tag_name, tag_value, section_name);

		// libera la memoria del tag
		free(tag_value);
		tag_value = NULL;
	}
	*processed_chars = total_processed;
	return 0;
}

static int parse_all_section_xml(tlab_config_t* config,
			char* data_buffer, 
			unsigned int data_buffer_size,
			unsigned int data_buffer_offset)
{
	int rc;
	int total_processed, processed_chars;
	char tag_name[MAX_STR_LEN], tag_attribute[MAX_STR_LEN];
	unsigned int offset = data_buffer_offset;
	char* tag_value;
	int tag_value_size;

	// scorre le varie sezioni
	total_processed = 0;
	while (total_processed < data_buffer_size - 1) {
		char* buffer;
		unsigned int size;
		char section_name[MAX_STR_LEN], string[MAX_STR_LEN];
		unsigned int processed;

		// assegna il buffer
		buffer = data_buffer + offset;
		size = data_buffer_size - offset;

		// revupera il buffer della sezione
		rc = find_tag(buffer, size, &processed_chars,
			tag_name, tag_attribute, &tag_value, &tag_value_size);
		if (rc < 0) {
			break;
		}
		// incrementa l'offset
		offset += processed_chars;
		// incrementa il numero di caratteri processati
		total_processed += processed_chars;

		//
		// controlla la sezione
		//
		if (strcmp(tag_name, "section") != 0) {
			// non era una sezione valida: passa alla successiva
			free(tag_value);
			continue;
		}
		//cerca il nome della sezione
		strcpy(string, tag_attribute);
		strcpy(section_name, "GENERAL");
		if (strlen(string) != 0) {
			// cerca il nome
			char* cp;
			cp = strstr(string, "name");
			if (cp != NULL) {
				char *start, *end;
				start = strchr(cp, '"');
				if (start != NULL) {
					end = strchr(start+1, '"');
					if (end != NULL) {
						// ha trovato il nome della sezione
						*end = 0;
						strcpy(section_name, start + 1);
					}
				}
			}
		}
		// parserizza il contenuto della sezione
		rc = parse_section_xml(config, section_name,
							tag_value, tag_value_size, 0,
							&processed);
		// libera la memoria
		free(tag_value);
	}

	return 0;
}


static int config_read_file_xml(tlab_config_t* config, const char* filename)
{
	char name[1024];
	FILE* fp;
	char section[MAX_STR_LEN] = "GENERAL"; // sezione corrente
	char string[MAX_STR_LEN];
	char* file_buffer;
	int file_buffer_size;
	char* data_buffer;
	int data_buffer_size;
	
	int processed_chars;
	char tag_attribute[MAX_STR_LEN];
	char* tag_value;
	int tag_value_size;

	char main_tag[MAX_STR_LEN];

	int rc;

	assert(config != NULL);

	if ( (filename != NULL) && (strlen(filename) > 0) ){
		if (strlen(filename) > 1023) {
			sprintf(g_last_error, "Impossibile scrivere su un file il cui nome ha dimensione %d (max=1023)", strlen(filename));
			return -1;
		}
		strcpy(name, filename);
	} else {
		strcpy(name, config->m_config_file);
	}


	fp = fopen(name, "r");
    if (fp == NULL) {
		sprintf(g_last_error, "Impossibile aprire %s", name);
		return -1;
	}

	// mette il contenuto del file in un buffer
	file_buffer = (char *)calloc(MAX_STR_LEN, sizeof(char));
	if (file_buffer == NULL) {
		fclose(fp);
		free(file_buffer);
		return -1;
	}
	file_buffer_size = MAX_STR_LEN;

    while (!feof(fp)) {
		if (my_fgets_u(string, MAX_STR_LEN, fp) == NULL) {
			break;
		}
		append_string(&file_buffer, &file_buffer_size, string);	
	}

	fclose(fp);

	// rimuove i commenti
	remove_comments(&file_buffer, &file_buffer_size);
	if (file_buffer == NULL) {
		// errore di memoria all'interno della funzione
		return -1;
	}

	// legge l'header
	rc = read_header(file_buffer, file_buffer_size);
	if (rc == -1) {
		free(file_buffer);
		return -1;
	}

	// imposta le dimensioni del buffer
	data_buffer = file_buffer + rc;
	data_buffer_size = file_buffer_size - rc;

	// recupera il contenuto del tag principale
	rc = find_tag(data_buffer, data_buffer_size,
					&processed_chars,
					main_tag, tag_attribute,
					&tag_value, &tag_value_size);
	if (rc == -1) {
		free(file_buffer);
		return -1;
	}

	// dealloca il buffer con tutto il file: da adesso si usa il contenuto
	// del tag principale
	free(file_buffer);

	// controlla se c'e' una sezione
	if (strncmp(tag_value, "<section", strlen("<section")) == 0) {
		// c'e' almeno una sezione: le scorre tutte
		rc = parse_all_section_xml(config, tag_value, tag_value_size, 0);
	} else {
		unsigned int processed;
		// non ci sono sezioni: si prende quella di default "GENERAL"
		rc = parse_section_xml(config, "GENERAL",
					tag_value, tag_value_size, 0,
					&processed);
	}

	/*
	if (rc == 0) {
		FILE* out;
		out = fopen("d:\\temp\\xml\\out.xml", "wt");
		if (out != NULL) {
			my_fprintf(out, "%s\n", tag_value);
			fclose(out);
		}
	}
	*/

	// libera la memoria allocata 
	free(tag_value);

    return 0;
}


static void write_single_entry_xml(tlab_config_t* config, int index, FILE* fp)
{
	char value[MAX_STR_LEN];

	// a seconda del tipo di variabile imposta il dato
	switch (config->m_entries[index].m_type) {

	case T_char:
		sprintf(value,"%c", config->m_entries[index].m_value.m_char_value);
		break;

	case T_int:
		sprintf(value,"%d", config->m_entries[index].m_value.m_int_value);
		break;
		
	case T_float:
		sprintf(value,"%f", config->m_entries[index].m_value.m_float_value);
		break;

	case T_string:
		sprintf(value,"%s", config->m_entries[index].m_value.m_string_value);
		break;
	default:
		return;
	}

	my_fprintf(fp, "<%s> %s </%s>\n",
			config->m_entries[index].m_key_string, value,
			config->m_entries[index].m_key_string);
}


static int write_all_entries_xml(tlab_config_t*config, FILE* fp, char* header)
{
	tlab_config_entry_t* entries;
	int num_entries, i;
	char current_section[MAX_STR_LEN] = "GENERAL";
	if (header == NULL) {
		header = DEFAULT_XML_HEADER;
	}

	entries = config->m_entries;
	num_entries = config->m_num_entries;

	my_fprintf(fp, "<%s>\n", header);

	// apre la sessione general
	my_fprintf(fp, "<section name=\"GENERAL\" >\n");

	for (i = 0; i < num_entries; i++) {
		if (entries[i].m_type == T_unused) {
			// chiave non impostata
			continue;
		}
		// controlla se la sezione della entry corrisponde a quella attuale
		if (strcmp(current_section, entries[i].m_section) != 0) {
			// chiude la precedente sezione
			my_fprintf(fp, "</section>\n");
			// crea una nuova sezione
			my_fprintf(fp, "<section name=\"%s\" >\n", entries[i].m_section);
			strcpy(current_section, entries[i].m_section);
		}
		// scrive l'entry
		write_single_entry_xml(config, i, fp);
	}
	
	// chiude la sezione aperta
	my_fprintf(fp, "</section>\n");

	my_fprintf(fp, "</%s>\n", header);

	return 0;
}


static int config_write_file_xml(tlab_config_t* config, const char* filename)
{
	char name[1024];
	FILE* fp;
	char section[MAX_STR_LEN] = "GENERAL"; // sezione corrente

	assert(config != NULL);


	if ( (filename != NULL) && (strlen(filename) > 0) ){
		if (strlen(filename) > 1023) {
			sprintf(g_last_error, "Impossibile scrivere su un file il cui nome ha dimensione %d (max=1023)", strlen(filename));
			return -1;
		}
		strcpy(name, filename);
	} else {
		strcpy(name, config->m_config_file);
	}

	// il file non esiste: si crea un file nuovo
	fp = fopen(name, "w");
	if (fp == NULL) {
		sprintf(g_last_error, "Impossibile aprire %s", name);
		return -1;
	}

	// scrive l'header
	my_fprintf(fp, "<?xml version='1.0' ?>\n");

	// scrive i dati sul file
	write_all_entries_xml(config, fp, NULL);

	fclose(fp);
	return 0;
}







//------------------------------------------------
//
//  Funzioni di libreria
//
//------------------------------------------------


/**
* @fn void config_print_params(tlab_config_t* config, FILE * fp)
* @brief scrive i parametri su un file
* @param  config: struttura di configurazione
* @param  fp: puntatore al file dove vongono stampati i parametri 
*		(se e' NULL si stampa su stdout)
*/
void config_print_params(tlab_config_t* config, FILE * fp_out)
{
    int i;
	
	if (fp_out == NULL) {
		fp_out = stdout;
	}

    for (i = 0; i < config->m_num_entries; i++) {
		if (config->m_entries[i].m_type == T_unused) {
			// chiave non impostata
			continue;
		}

		// a seconda del tipo di variabile imposta il dato
		switch (config->m_entries[i].m_type) {

		case T_char:
			my_fprintf(fp_out, "[%s]\t%s = %c\n",
				config->m_entries[i].m_section,
				config->m_entries[i].m_key_string,
				config->m_entries[i].m_value.m_char_value);
			break;

		case T_int:
			my_fprintf(fp_out, "[%s]\t%s = %d\n",
				config->m_entries[i].m_section,
				config->m_entries[i].m_key_string,
				config->m_entries[i].m_value.m_int_value);
			break;

		case T_float:
			my_fprintf(fp_out, "[%s]\t%s = %f\n",
				config->m_entries[i].m_section,
				config->m_entries[i].m_key_string,
				config->m_entries[i].m_value.m_float_value);
			break;

		case T_string:
			my_fprintf(fp_out, "[%s]\t%s = '%s'\n",
				config->m_entries[i].m_section,
				config->m_entries[i].m_key_string,
				config->m_entries[i].m_value.m_string_value);
			break;
		}
    }
}



/**
* @fn void config_print_last_error(FILE * fp)
* @brief scrive su un file l'ultimo errore avvenuto
* @param  fp: puntatore al file dove vongono stampati i parametri 
*		(se e' NULL si stampa su stdout)
*/
void config_print_last_error(FILE * fp)
{
	if (fp == NULL) {
		fp = stdout;
	}
	my_fprintf(fp, "%s\n", g_last_error);
	fflush(fp);
}


/**
* @fn void config_get_last_error(char* string, int size)
* @brief scrive su una stringa l'ultimo errore avvenuto
* @param string (out): stringa su cui si stampa il messaggio
* @param size (in): dimensione della stringa
*/
void config_get_last_error(char* string, int size)
{
	strncpy(string, g_last_error, size);
}


/**
* @fn int config_free(tlab_config_t* config)
* @brief libera la struttura e la memoria allocate da config_init
* @param config: puntatore alla struttura di configurazione
* @sa config_init
* @return restituisce 0 in caso di successo e -1 in caso di errore
*/
int config_free(tlab_config_t* config)
{
	int i;
	tlab_config_entry_t * entry;

	if (config == NULL) {
		return -1;
	}
	// elimina l'area di memoria delle varie chiavi
	for (i = 0; i < config->m_num_entries; i++) {
		entry = &(config->m_entries[i]);
		free(entry->m_section);
		free(entry->m_key_string);
		if (entry->m_type == T_string) {
			// libera la ram delle stringhe
			free(entry->m_value.m_string_value);
		}
	}
	free(config->m_entries);
	// libera la struttura
	free(config);

	return 0;
}


/**
* @fn config_build_xml_element(const char* filename)
* @brief costruisce una stringa con i valori di configurazione formattati in xml
* @param filename: nome del file di configurazione
* @param head: tag head dell'xml
* @return const char* con l'xml desiderato
*/

const char*  config_build_xml_element(const char* filename, const char* head)
{
return NULL;
	//append_string(char** src, unsigned int* src_size, char* string)
/*
std::string ss;
	std::ostringstream os;
	char section[1024];
	FILE* fp;

	strcpy(section, "GENERAL");

	// apre il file
	fp = fopen(filename, "r");
	if ( fp == NULL) {
		sprintf(g_last_error, "Impossibile aprire %s", filename);
		return "";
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
		if (fgets_u(line, 1024, fp) == NULL) {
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
		ltrim_string(line);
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
		trim_string(option);
		ltrim_string(value);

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
*/
}




/**
* @fn int config_file_set_param(const char* filename, const char* option, const char* value, const char* section)
* @brief modifica un valore in un file di configurazione, se il valore non e' presente lo aggiunge
* @param filename: nome del file di configurazione
* @param option: nome della chiave di configurazione
* @param value: nome del valore da inserire
* @param section: nome della sezione in cui inserire il valore (se NULL viene usata la sezione GENERAL)
* @param bTrim: abilita il trim in testa ed in code del valore
* @return restituisce 0 in caso di successo e -1 in caso di errore
*/
int config_file_set_param(const char* filename, const char* option, const char* value, const char* section)
{
	FILE *fp_orig, *fp_new;
	char curr_section[1024], temp_filename[1024];
	int value_changed;
	char key_section[1024];
	
	if ( (section == NULL) || (strlen(section) == 0) ) {
		strcpy(key_section, "GENERAL");
	} else {
		strcpy(key_section, section);
	}

	value_changed = 0;
	strcpy(curr_section, "GENERAL");

	// apre il file di origine
	fp_orig = fopen(filename, "r");
	if ( fp_orig == NULL) {
		sprintf(g_last_error, "Impossibile aprire %s", filename);
		return -1;
	}
	// apre un file temporaneo
	sprintf(temp_filename, "%s.tmp", filename);
	fp_new = fopen(temp_filename, "w");
	if ( fp_new == NULL) {
		fclose(fp_orig);
		sprintf(g_last_error, "Impossibile aprire %s", temp_filename);
		return -1;
	}


	// scorre il file e costruisce l'xml
	while ( !feof(fp_orig) ) {
		char line[1024], line_tmp[1024], curr_option[1024], curr_value[1024], *cp, sep;

		// legge una riga
		if (my_fgets_u(line, 1024, fp_orig) == NULL) {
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
		// toglie spazi all'inizio ed alla fine
//		trim_string(line);
		ltrim_string(line);

		// se dopo queste operazioni la stringa e' vuota o inizia con un commento passa alla riga successiva
		if ( (strlen(line) == 0) || (line[0] == '#')){
			fprintf(fp_new, "%s\n", line);
			continue;
		}
		
		// copia la riga su una stringa temporanea
		strcpy(line_tmp, line);
		
		// elimina eventuali commenti a meta' riga
		cp = strchr(line_tmp, '#');
		if (cp != NULL) {
			*cp = 0;
		}

		if (line_tmp[0] == '[') {
			// stiamo entrando in una sezione
			cp = strchr(line_tmp, ']');
			// controllo se la parentesi si chiude
			if (cp == NULL)
				continue; // passa alla riga successiva
			// faccio terminare la stringa
			*cp = 0;

			// copio la sezione corrente
			strcpy(curr_section, &line_tmp[1]);

			fprintf(fp_new, "%s\n", line);

			// passa alla riga successiva
			continue;
		}
		
		// se si arriva qui significa che la riga corrente non e' un header di sezione
		if (strcmp(curr_section, key_section) != 0) {
			// siamo in una sezione diversa da quella in cui vogliamo cmabiare i dati: inutile
			// andare avanti
			fprintf(fp_new, "%s\n", line);
			continue;
		}

		// cerca l'uguale
		sep = '=';
		cp = strchr(line_tmp, '=');
		if (cp == NULL) {
			// cerca lo spazio
			sep = ' ';
			cp = strchr(line_tmp, ' ');
			if (cp == NULL) {
				// cerca un tab
				sep = '\t';
				cp = strchr(line_tmp, '\t');
			}
		}
		// controlla se ha trovato qualcosa
		if (cp == NULL) {
			//errore: la riga non contiene parametri
			continue;
		}

		// copia il nome
		*cp = 0;
		strcpy(curr_option, line_tmp);

		if (strlen(curr_option) == 0) {
			continue;
		}

		// cerca l'inizio del valore
		cp++;
		// scorre la stringa (nota: il seguente ciclo finisce sicuramente perche'
		// ci sara' alla fine uno \0)
		while ( (*cp == ' ') || (*cp == '\t') || (*cp == '=')) {
			cp++;
		}
		strcpy(curr_value, cp);

		// toglie gli spazi all'inizio ed alla fine
		trim_string(curr_option);
		ltrim_string(curr_value);

		// se option coincide col nuovo valore lo cambia, altrimenti riscrive la riga
		if (strcmp(curr_option, option) == 0) {
			fprintf(fp_new, "%s%c%s\n", option, sep, value);
			value_changed = 1;
		} else {
			fprintf(fp_new, "%s\n", line);
		}
	}
	// chiude il file originale
	fclose(fp_orig);

	if (value_changed == 0) {
		// il valore non e' stato cambiato: dobbiamo aggiungerlo
		// controlla se deve aggiungere anche una sezione
		if (strcmp(curr_section, key_section) != 0) {
			fprintf(fp_new, "\n");
			fprintf(fp_new, "[%s]\n", key_section);
		}
		fprintf(fp_new, "%s=%s\n", option, value);
	}
	// chiude il file temporaneo
	fclose(fp_new);
	
	// operazioni finali:
	//prima si rinomina il file originale in backup
	char backup_filename[1024];
	sprintf(backup_filename, "%s.bak", filename);
	int ret = rename(filename, backup_filename);
	if (ret != 0) {
		sprintf(g_last_error, "Impossibile rinominare %s in %s [%s]", filename, backup_filename, strerror(errno));
		return -1;
	}
	// poi rinomina il file temporaneo su quello originale
	ret = rename(temp_filename, filename);
	if (ret != 0) {
		sprintf(g_last_error, "Impossibile rinominare %s in %s [%s]: si ripristina il backup", temp_filename, filename, strerror(errno));
		//si ripristina il file originale
		ret = rename(backup_filename, filename);
		if (ret != 0) {
			sprintf(g_last_error, "Impossibile rinominare %s in %s [%s]: e' andato tutto storto", backup_filename, filename, strerror(errno));
			return -1;
		}
		return -1;
	}
	// infine elimina il backup
	ret = _unlink(backup_filename);
	if ( ret != 0) {
		sprintf(g_last_error, "Impossibile cancellare %s [%s]", filename, strerror(errno));
		return -1;
	}

	return 0;
}




/**
* @fn int config_file_del_param(const char* filename, const char* option, const char* section)
* @brief elimina una voce da un file di configurazione
* @param filename: nome del file di configurazione
* @param option: nome della chiave di configurazione
* @param section: nome della sezione in cui inserire il valore (se NULL viene usata la sezione GENERAL)
* @return restituisce 0 in caso di successo e -1 in caso di errore
*/
int config_file_del_param(const char* filename, const char* option, const char* section)
{
	FILE *fp_orig, *fp_new;
	char curr_section[1024], temp_filename[1024];
	char key_section[1024];
	
	if ( (section == NULL) || (strlen(section) == 0) ) {
		strcpy(key_section, "GENERAL");
	} else {
		strcpy(key_section, section);
	}

	strcpy(curr_section, "GENERAL");

	// apre il file di origine
	fp_orig = fopen(filename, "r");
	if ( fp_orig == NULL) {
		sprintf(g_last_error, "Impossibile aprire %s", filename);
		return -1;
	}
	// apre un file temporaneo
	sprintf(temp_filename, "%s.tmp", filename);
	fp_new = fopen(temp_filename, "w");
	if ( fp_new == NULL) {
		fclose(fp_orig);
		sprintf(g_last_error, "Impossibile aprire %s", temp_filename);
		return -1;
	}


	// scorre il file e costruisce l'xml
	while ( !feof(fp_orig) ) {
		char line[1024], line_tmp[1024], curr_option[1024], *cp, sep;

		// legge una riga
		if (my_fgets_u(line, 1024, fp_orig) == NULL) {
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
		// toglie spazi all'inizio ed alla fine
		ltrim_string(line);

		// se dopo queste operazioni la stringa e' vuota o inizia con un commento passa alla riga successiva
		if ( (strlen(line) == 0) || (line[0] == '#')){
			fprintf(fp_new, "%s\n", line);
			continue;
		}
		
		// copia la riga su una stringa temporanea
		strcpy(line_tmp, line);
		
		// elimina eventuali commenti a meta' riga
		cp = strchr(line_tmp, '#');
		if (cp != NULL) {
			*cp = 0;
		}

		if (line_tmp[0] == '[') {
			// stiamo entrando in una sezione
			cp = strchr(line_tmp, ']');
			// controllo se la parentesi si chiude
			if (cp == NULL)
				continue; // passa alla riga successiva
			// faccio terminare la stringa
			*cp = 0;

			// copio la sezione corrente
			strcpy(curr_section, &line_tmp[1]);

			fprintf(fp_new, "%s\n", line);

			// passa alla riga successiva
			continue;
		}
		
		// se si arriva qui significa che la riga corrente non e' un header di sezione
		if (strcmp(curr_section, key_section) != 0) {
			// siamo in una sezione diversa da quella in cui vogliamo cmabiare i dati: inutile
			// andare avanti
			fprintf(fp_new, "%s\n", line);
			continue;
		}

		// cerca l'uguale
		sep = '=';
		cp = strchr(line_tmp, '=');
		if (cp == NULL) {
			// cerca lo spazio
			sep = ' ';
			cp = strchr(line_tmp, ' ');
			if (cp == NULL) {
				// cerca un tab
				sep = '\t';
				cp = strchr(line_tmp, '\t');
			}
		}
		// controlla se ha trovato qualcosa
		if (cp == NULL) {
			//errore: la riga non contiene parametri
			continue;
		}

		// copia il nome
		*cp = 0;
		strcpy(curr_option, line_tmp);

		if (strlen(curr_option) == 0) {
			continue;
		}

		// toglie gli spazi all'inizio ed alla fine
		trim_string(curr_option);

		// se option non coincide col nuovo valore riscrive la riga altrimenti
		// non fa niente e quindi elimina il valore
		if (strcmp(curr_option, option) != 0) {
			fprintf(fp_new, "%s\n", line);
		}
	}
	// chiude il file originale
	fclose(fp_orig);

	// chiude il file temporaneo
	fclose(fp_new);
	
	// rinomina il file temporaneo su quello originale:
	// prioma elimina quello vecchio
	_unlink(filename);
	if ( rename(temp_filename, filename) != 0) {
		sprintf(g_last_error, "Impossibile rinominare %s in %s", temp_filename, filename);
		return -1;
	}

	return 0;
}


/**
* @fn int config_check_default_values(tlab_config_t* config, tlab_config_key_t* keys, int num_keys)
* @brief esegue il controllo dei valori di default
* @param config: puntatore alla struttura di configurazione
* @param keys:	puntatore ad un array di elementi contenenti le chiavi da cercare sul file
*			ed i valori di default (vedi sopra)
* @param num_keys: dimensione dell'array di chiavi
* @return restituisce 0 se il controllo ha successo e -1 altrimenti
*/
int config_check_default_values(tlab_config_t* config, tlab_config_key_t* keys, int num_keys)
{
	int i, j;
	// controlla che le chiavi con DEFAULT_UNACCEPTED non abbiano il valore di default
	for (i = 0; i < num_keys; i++) {
		j = keys[i].m_index;
		if( (keys[i].m_default_accepted == DEFAULT_UNACCEPTED) &&
			(config->m_entries[j].m_is_default == 1) ) {
			sprintf(g_last_error, "Il parametro '%s' non puo' avere valori di default", keys[i].m_key_string);
			return -1;
		}
	}
	return 0;
}

// a seconda dell'estensione legge un file xml o un file di testo semplice

/**
* @fn int config_read_file(tlab_config_t* config, const char* filename)
* @brief legge il file di configurazione
* @param config: puntatore alla struttura di configurazione
* @param filename: nome del file da cui leggere, se e' NULL si prende il nome indicato
*			 dentro la struttura config
* @return restituisce 0 in caso di successo e -1 in caso di errore
*/
int config_read_file(tlab_config_t* config, const char* filename)
{
	char name[1024];
	char* ext;
	int ret_val;

	assert(config != NULL);

	if ( (filename != NULL) && (strlen(filename) > 0) ){
		if (strlen(filename) > 1023) {
			sprintf(g_last_error, "Impossibile leggere da un file il cui nome ha dimensione %d (max=1023)", strlen(filename));
			return -1;
		}
		strcpy(name, filename);
	} else {
		strcpy(name, config->m_config_file);
	}

	if ( (name == NULL) || (strlen(name) == 0) ){
		sprintf(g_last_error, "Nessun nome di file specificato");
		return -1;
	}

	ext = strrchr(name, '.');

	if ( (ext != NULL) && (strcmp(ext, ".xml") == 0) ) {
		ret_val = config_read_file_xml(config, name);
	} else {
		ret_val = config_read_file_plain(config, name);
	}

	return ret_val;
}


/**
* @fn tlab_config_t* config_init_with_default_check(tlab_config_key_t* keys, int num_keys,
						   				const char* filename, int check_default)
* @brief alloca ed inizializza la struttura con una eventuale esclusione del
*  check dei valori di default
* @param keys puntatore ad un array di elementi contenenti le chiavi da cercare sul file
*			ed i valori di default (vedi sopra)
* @param num_keys dimensione dell'array di chiavi
* @param filename nome del file di configurazione (se vale null si prende il valore di default)
*			 "config.txt"
* @param check_default se vale 0 non viene effettuato il check dei valori di default
* @sa config_init
* @return un puntatore alla struttura allocata e NULL in caso di errore
*/
tlab_config_t* config_init_with_default_check(tlab_config_key_t* keys, int num_keys,
						   				const char* filename, int check_default)
{

	tlab_config_t* config;
	int i, j, dim;

	assert(keys != NULL);
	assert(num_keys > 0);

	config = (tlab_config_t*) calloc(sizeof(tlab_config_t), 1);
	if (config == NULL) {
		sprintf(g_last_error, "memory errorn impossibile allocare %d bytes", sizeof(tlab_config_t));
		return NULL;
	}

	// copia il nome
	if ( (filename != NULL) && (strlen(filename) > 0) ){
		if (strlen(filename) > 1023) {
			sprintf(g_last_error, "Impossibile scrivere su un file il cui nome ha dimensione %d (max=1023)", strlen(filename));
			free(config);
			return NULL;
		}
		strcpy(config->m_config_file, filename);
	} else {
		strcpy(config->m_config_file, "");
	}

	// adesso costruisce le strutture per le variabili
	// esegue un primo ciclo per cercare la chiave piu' alta
	dim = 0;
	for(i = 0; i < num_keys; i++) {
		if(keys[i].m_index > dim) {
			dim = keys[i].m_index;
		}
		if(keys[i].m_index < 0) {
			// errore
			free(config);
			return NULL;
		}
	}
	dim++;
	config->m_num_entries = dim;

	// alloca il vettore con le variabili
	config->m_entries = (_tlab_config_entry *)calloc(sizeof(tlab_config_entry_t), dim);
	if (config->m_entries == NULL) {
		free(config);
		sprintf(g_last_error, "memory error: impossibile allocare %d bytes", sizeof(tlab_config_entry_t) * dim);
		return NULL;
	}

	// imposta tutte le chiavi come non usate
	for (i = 0; i < config->m_num_entries; i++) {
		config->m_entries[i].m_type = T_unused;
	}


	// imposta le chiavi ed i valori di default
	for(i = 0; i < num_keys; i++) {
		j = keys[i].m_index;
		SetEntry( &(keys[i]), &(config->m_entries[j]) );
	}

	// legge il file di configurazione (se presente)
	if ( (filename != NULL) && (strlen(filename) > 0) ){
		if ( config_read_file(config, NULL) < 0) {
			// g_last_error e' stata scritta dalla config_read_file.
			//sprintf(g_last_error, "Impossibile leggere dal file '%s'", config->m_config_file);
			config_free(config);
			return NULL;
		}
	}

	if (check_default != 0) {
		if ( config_check_default_values(config, keys, num_keys) != 0 ) {
			config_free(config);
			return NULL;
		}
	}
	return config;
}

/**
* @fn tlab_config_t* config_init(tlab_config_key_t* keys, int num_keys, const char* filename)
* @brief alloca ed inizializza la struttura
* @param keys puntatore ad un array di elementi contenenti le chiavi da cercare sul file
*			ed i valori di default (vedi sopra)
* @param num_keys dimensione dell'array di chiavi
* @param filename nome del file di configurazione (se vale null si prende il valore di default)
*			 "config.txt"
* @sa config_init_with_default_check
* @return un puntatore alla struttura allocata e NULL in caso di errore
*/
tlab_config_t* config_init(tlab_config_key_t* keys, int num_keys, const char* filename)
{
	return config_init_with_default_check(keys, num_keys, filename, 1);
}


/**
* @fn int config_write_file(tlab_config_t* config, const char* filename)
* @brief scrive il file di configurazione
* @param config: puntatore alla struttura di configurazione
* @param filename: nome del file da cui leggere, se e' NULL si prende il nome indicato
*			 dentro la struttura config
* @return restituisce 0 in caso di successo e -1 in caso di errore
*/
int config_write_file(tlab_config_t* config, const char* filename)
{
	char name[1024];
	char* ext;
	int ret_val;

	assert(config != NULL);

	if ( (filename != NULL) && (strlen(filename) > 0) ){
		if (strlen(filename) > 1023) {
			sprintf(g_last_error, "Impossibile scrivere su un file il cui nome ha dimensione %d (max=1023)", strlen(filename));
			return -1;
		}
		strcpy(name, filename);
	} else {
		strcpy(name, config->m_config_file);
	}



	ext = strrchr(name, '.');
	if ( (ext != NULL) && (strcmp(ext, ".xml") == 0) ) {
		ret_val = config_write_file_xml(config, name);
	} else {
		ret_val = config_write_file_plain2(config, name);
	}


	return ret_val;
}





/**
* @fn char config_get_char(tlab_config_t* config, int ind)
* @brief  recupera un char
* @param config: struttura di configurazione
* @param ind: indice del parametro (secondo quanto indicato con l'array delle chiavi
*		  durante l'inizializzazione della struttura)
* @return restituisce il parametro
*/
char config_get_char(tlab_config_t* config, int index)
{
	assert(config != NULL);
	assert(index < config->m_num_entries);
	assert(config->m_entries[index].m_type == T_char);
	return config->m_entries[index].m_value.m_char_value;
}


/**
* @fn int config_get_int(tlab_config_t* config, int ind)
* @brief recupera un int
* @param config: struttura di configurazione
* @param ind: indice del parametro (secondo quanto indicato con l'array delle chiavi
*		  durante l'inizializzazione della struttura)
* @return restituisce il parametro
*/
int config_get_int(tlab_config_t* config, int index)
{
	assert(config != NULL);
	assert(index < config->m_num_entries);
	assert(config->m_entries[index].m_type == T_int);
	return config->m_entries[index].m_value.m_int_value;
}




/**
* @fn float config_get_float(tlab_config_t* config, int ind)
* @brief recupera un float
* @param config: struttura di configurazione
* @param ind: indice del parametro (secondo quanto indicato con l'array delle chiavi
*		  durante l'inizializzazione della struttura)
* @return restituisce il parametro
*/
float config_get_float(tlab_config_t* config, int index)
{
	assert(config != NULL);
	assert(index < config->m_num_entries);
	assert(config->m_entries[index].m_type == T_float);
	return config->m_entries[index].m_value.m_float_value;
}



/**
* @fn char* config_get_string(tlab_config_t* config, int ind)
* @brief recupera una stringa
* @param config: struttura di configurazione
* @param ind: indice del parametro (secondo quanto indicato con l'array delle chiavi
* @param		  durante l'inizializzazione della struttura)
* @return restituisce il puntatore ad una stringa allocata dentro la struttura config
*/
char* config_get_string(tlab_config_t* config, int index)
{
	assert(config != NULL);
	assert(index < config->m_num_entries);
	assert(config->m_entries[index].m_type == T_string);
	return config->m_entries[index].m_value.m_string_value;
}


/**
* @fn char* config_get_key(tlab_config_t* config, int index)
* @brief recupera una chiave
* @param config: struttura di configurazione
* @param index: indice del parametro (secondo quanto indicato con l'array delle chiavi
* @param		  durante l'inizializzazione della struttura)
* @return restituisce il puntatore ad una stringa allocata dentro la struttura config
*/
char* config_get_key(tlab_config_t* config, int index)
{
	assert(config != NULL);
	assert(index < config->m_num_entries);
	return config->m_entries[index].m_key_string;
}


/**
* @fn char* config_get_section(tlab_config_t* config, int index)
* @brief recupera la sezione
* @param config: struttura di configurazione
* @param index: indice del parametro (secondo quanto indicato con l'array delle chiavi
* @param		  durante l'inizializzazione della struttura)
* @return restituisce il puntatore ad una stringa allocata dentro la struttura config
*/
char* config_get_section(tlab_config_t* config, int index)
{
	assert(config != NULL);
	assert(index < config->m_num_entries);
	return config->m_entries[index].m_section;
}


/**
* @fn int config_set_char(tlab_config_t* config, int ind, const char c)
* @brief  modifica un char
* @param config: struttura di configurazione
* @param ind: indice del parametro (secondo quanto indicato con l'array delle chiavi
*		  durante l'inizializzazione della struttura)
* @param c: nuovo valore
* @return restituisce 0 in caso di successo e -1 in caso di errore
*/
int config_set_char(tlab_config_t* config, int index, const char c)
{
	assert(config != NULL);
	if(index >= config->m_num_entries)
		return -1;
	if(config->m_entries[index].m_type != T_char)
		return -1;
	config->m_entries[index].m_value.m_char_value = c;
	return 0;
}


/**
* @fn int config_set_int(tlab_config_t* config, int ind, const int i)
* @brief modifica un int
* @param config: struttura di configurazione
* @param ind: indice del parametro (secondo quanto indicato con l'array delle chiavi
*		  durante l'inizializzazione della struttura)
* @param i: nuovo valore
* @return restituisce 0 in caso di successo e -1 in caso di errore
*/
int config_set_int(tlab_config_t* config, int index, const int i)
{
	assert(config != NULL);
	if(index >= config->m_num_entries)
		return -1;
	if(config->m_entries[index].m_type != T_int)
		return -1;
	config->m_entries[index].m_value.m_int_value = i;
	return 0;
}


/**
* @fn int config_set_float(tlab_config_t* config, int ind, const float f)
* @brief modifica un float
* @param  config: struttura di configurazione
* @param  ind: indice del parametro (secondo quanto indicato con l'array delle chiavi
*		  durante l'inizializzazione della struttura)
* @param  f: nuovo valore
* @return restituisce 0 in caso di successo e -1 in caso di errore
*/
int config_set_float(tlab_config_t* config, int index, const float f)
{
	assert(config != NULL);
	if(index >= config->m_num_entries)
		return -1;
	if(config->m_entries[index].m_type != T_float)
		return -1;
	config->m_entries[index].m_value.m_float_value = f;
	return 0;
}


/**
* @fn int config_set_string(tlab_config_t* config, int ind, const char* string)
* @brief modifica una stringa
* @param config: struttura di configurazione
* @param ind: indice del parametro (secondo quanto indicato con l'array delle chiavi
*		  durante l'inizializzazione della struttura)
* @param string: nuovo valore
* @return restituisce 0 in caso di successo e -1 in caso di errore
*/
int config_set_string(tlab_config_t* config, int index, const char* string)
{
	assert(config != NULL);
	if(index >= config->m_num_entries)
		return -1;
	if(config->m_entries[index].m_type != T_string)
		return -1;
	if(config->m_entries[index].m_value.m_string_value != NULL) {
		free(config->m_entries[index].m_value.m_string_value);
	}
	config->m_entries[index].m_value.m_string_value = _strdup(string);
	return 0;
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////

/**
* costruttore di default
*/
CTlabConfig::CTlabConfig() 
{ 
	m_pConfig = NULL;
	bValid = false;
}
/**
* costruttore con parametri. RIchiama la init
* @sa Init
*/
CTlabConfig::CTlabConfig(tlab_config_key_t* keys, int num_keys, const char* filename, bool check_default)
{ 
	m_pConfig = NULL; 
	bValid = false;
	Init(keys, num_keys, filename, check_default);
}

CTlabConfig::~CTlabConfig() 
{ 
	Free(); 
	bValid = false;
}

/**
* @sa config_init
* @sa config_init_with_default_check
*/
bool CTlabConfig::Init(tlab_config_key_t* keys, int num_keys, const char* filename, bool check_default)
{
	if (m_pConfig != NULL) {
		config_free(m_pConfig);
	}
	m_pConfig = config_init_with_default_check(keys, num_keys, filename, (check_default)? 1 : 0 );
	return (m_pConfig != NULL);
}

/**
* @sa config_check_default_values
*/
bool CTlabConfig::CheckDefault(tlab_config_key_t* keys, int num_keys)
{
	if (m_pConfig == NULL) {
		return false;
	}
	return (config_check_default_values(m_pConfig, keys, num_keys) == 0);
}

/**
* @sa config_free
*/
void CTlabConfig::Free() 
{ 
	if(m_pConfig != NULL) config_free(m_pConfig); m_pConfig = NULL; 
}

/**
* @sa config_read_file
*/
bool CTlabConfig::ReadFile(const char* filename)
{ 
	return( config_read_file(m_pConfig, filename) == 0);
}

/**
* @sa config_write_file
*/
bool CTlabConfig::WriteFile(const char* filename)
{ 
	return( config_write_file(m_pConfig, filename) == 0); 
}

/**
* @sa config_get_char
*/
char CTlabConfig::GetChar(int ind) 
{ 
	return config_get_char(m_pConfig, ind);
}
/**
* @sa config_get_int
*/
int CTlabConfig::GetInt(int ind) 
{ 
	return config_get_int(m_pConfig, ind);
}
/**
* @sa config_get_float
*/
float CTlabConfig::GetFloat(int ind) 
{ 
	return config_get_float(m_pConfig, ind);
}
/**
* @sa config_get_string
*/
char* CTlabConfig::GetString(int ind) 
{ 
	return config_get_string(m_pConfig, ind);
}
/**
* @sa config_set_char
*/
bool CTlabConfig::SetChar(int ind, const char c)
{ 
	return (config_set_char(m_pConfig, ind, c) == 0);
}
/**
* @sa config_set_int
*/
bool CTlabConfig::SetInt(int ind, const int i)
{ 
	return (config_set_int(m_pConfig, ind, i) == 0);
}
/**
* @sa config_set_float
*/
bool CTlabConfig::SetFloat(int ind, const float f)
{ 
	return (config_set_float(m_pConfig, ind, f) == 0);
}
/**
* @sa config_set_string
*/
bool CTlabConfig::SetString(int ind, const char* string)
{ 
	return (config_set_string(m_pConfig, ind, string) == 0);
}


bool CTlabConfig::SetAndSaveChar(int ind, const char c, const char* filename){
	if(SetChar(ind, c)){
		char string[256];
		memset(string, 0x00, sizeof(string));
		sprintf(string, "%c", c);
		return (config_file_set_param(filename, config_get_key(m_pConfig, ind), string, config_get_section(m_pConfig, ind)) == 0);
	}
	return false;
}
bool CTlabConfig::SetAndSaveInt(int ind, const int i, const char* filename){
	if(SetInt(ind, i)){
		char string[256];
		memset(string, 0x00, sizeof(string));
		sprintf(string, "%d", i);
		return (config_file_set_param(filename, config_get_key(m_pConfig, ind), string, config_get_section(m_pConfig, ind)) == 0);
	}
	return false;
}
bool CTlabConfig::SetAndSaveFloat(int ind, const float f, const char* filename){
	if(SetFloat(ind, f)){
		char string[256];
		memset(string, 0x00, sizeof(string));
		sprintf(string, "%f", f);
		return (config_file_set_param(filename, config_get_key(m_pConfig, ind), string, config_get_section(m_pConfig, ind)) == 0);
	}
	return false;
}
bool CTlabConfig::SetAndSaveString(int ind, const char* string, const char* filename){ 
	if(SetString(ind, string)){
		return (config_file_set_param(filename, config_get_key(m_pConfig, ind), string, config_get_section(m_pConfig, ind)) == 0);
	}
	return false;
}
/**
* Recupera il nome del file di configurazione
* @param name buffer dove verra' scritto il nome del file di configurazione
* @return true in caso di esecuzione corretta e false altrimenti
*/
bool CTlabConfig::GetConfigFileName(char* name)
{
	if (m_pConfig == NULL) return false; strcpy(name, m_pConfig->m_config_file); return true;
}


/**
* @sa config_get_last_error
*/
void CTlabConfig::GetLastError(char* string, int size) 
{
	config_get_last_error(string, size);
}


/**
* @sa config_file_set_param
*/
bool CTlabConfig::FileSetParam(const char* filename, const char* option, const char* value, const char* section)
{ 
	return (config_file_set_param(filename, option, value, section) == 0); 
}
/**
* @sa config_file_del_param
*/
bool CTlabConfig::FileDelParam(const char* filename, const char* option, const char* section)
{ 
	return (config_file_del_param(filename, option, section) == 0); 
}

