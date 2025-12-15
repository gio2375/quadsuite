
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eng_buffer.h"



#define INITIAL_SIZE 8192


static int ENG_BUFFER_increase(ENG_BUFFER * buf, unsigned int size)
{
	unsigned char *new_buffer;
	unsigned int new_size;

	new_size = size + buf->buffer_size;
	new_buffer = (unsigned char*)calloc(new_size, 1);
	if (new_buffer == NULL) {
		return -1;
	}
	
	memcpy(new_buffer, buf->buffer, buf->data_size);
	buf->buffer_size = new_size;
	
	free(buf->buffer);
	buf->buffer = new_buffer;
	return 0;
}


void ENG_BUFFER_init(ENG_BUFFER * buf)
{
	buf->buffer = NULL;
	buf->buffer_size = 0;
	buf->data_size = 0;
}


int ENG_BUFFER_alloc(ENG_BUFFER * buf)
{
	ENG_BUFFER_free(buf);
	buf->buffer = (unsigned char*)calloc(INITIAL_SIZE, 1);
	if (buf->buffer == NULL) {
		buf->buffer_size = buf->data_size = 0;
		return -1;
	}
	buf->buffer_size = INITIAL_SIZE;
	buf->data_size = 0;
	return 0;
}

void ENG_BUFFER_free(ENG_BUFFER * buf)
{
	if (buf->buffer != NULL) {
		free(buf->buffer);
		buf->buffer = NULL;
	}
	buf->buffer_size = 0;
	buf->data_size = 0;
}


int ENG_BUFFER_add_data(ENG_BUFFER * buf, unsigned char* data, unsigned int data_size)
{
	unsigned int new_data_size;

	new_data_size = buf->data_size + data_size;
	if (new_data_size > buf->buffer_size) {
		int diff = new_data_size - buf->buffer_size;
		if ( ENG_BUFFER_increase(buf, (unsigned int)diff*2) < 0) {
			return -1;
		}
	}
	memcpy(buf->buffer + buf->data_size, data, data_size);
	buf->data_size = new_data_size;
	return 0;
}


