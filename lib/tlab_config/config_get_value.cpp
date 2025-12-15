#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "tlab_config.h"

#define PROGRAM_NAME "config_get_value"

static void print_version()
{
	fprintf(stderr, "%s versione %s\n", PROGRAM_NAME, TLAB_CONFIG_VERSION);
}

static void usage()
{
	print_version();
	fprintf(stderr, "Uso: %s -f <file> -k <chiave> [-s <sezione>]\n", PROGRAM_NAME);
	fprintf(stderr, "-f <file>: nome del file di configurazione\n");
	fprintf(stderr, "-k <chiave>: nome della chiave da impostare\n");
	fprintf(stderr, "-s <sezione>: nome della sezione in cui mettere la chiave\n");
}

int main(int argc, char **argv)
{
	char config_file[1024]="";
	char key[1024]="";
	char section[1024]="GENERAL";
	bool stop = false;
	argv++;
	argc--;


	
	stop = false;
	while (!stop) {
		stop = true;
		if (argc) {
			if (strcmp(*argv, "-f") == 0) {
				argv++;
				argc--;
				if (argc == 0) {
					
					usage();
					return(1);
				}
				strncpy(config_file, *argv, 1024);
				argc--;
				argv++;
				stop = false;
			} else if (strcmp(*argv, "-k") == 0) {
				argv++;
				argc--;
				if (argc == 0) {
					
					usage();
					return(1);
				}
				strncpy(key, *argv, 1024);
				argc--;
				argv++;
				stop = false;
			} else if (strcmp(*argv, "-s") == 0) {
				argv++;
				argc--;
				if (argc == 0) {
					
					usage();
					return(1);
				}
				strncpy(section, *argv, 1024);
				argc--;
				argv++;
				stop = false;
			} else if (strcmp(*argv, "-h") == 0) {
				usage();
				return (0);
			} else if (strcmp(*argv, "-v") == 0) {
				print_version();
				return (0);
			} else if(*argv[0] == '-') {
				fprintf(stderr, "opzione sconosciuta: %s\n", *argv);
				usage();
				return (1);
			}
		}
	} 

	if (strlen(config_file) == 0) {
		fprintf(stderr, "Specificare un file di configurazione\n");
		usage();
		return (1);
	}
	if (strlen(key) == 0) {
		fprintf(stderr, "Specificare una chiave\n");
		usage();
		return (1);
	}

	CTlabConfig config;
	tlab_config_key_t keys[] = {
		{ 1, key, section, T_string, "", DEFAULT_UNACCEPTED},
	};
	
	if ( !config.Init(keys, 1, config_file) ) {
		fprintf(stderr, "Impossibile leggere il file %s\n", config_file);
		CTlabConfig::PrintLastError(stderr);
		return 1;
	}
	
	fprintf(stdout, "%s\n", config.GetString(1) );

	return 0;
}

