
#ifndef ENG_BUFFER_H
#define ENG_BUFFER_H

#ifdef __cplusplus
extern "C" {
#endif


#define ENG_BUFFER_VERSION "0.0.2"

typedef struct _eng_buffer_struct{
	unsigned char * buffer;
	unsigned int buffer_size;
	unsigned int data_size;
} ENG_BUFFER;


void ENG_BUFFER_init(ENG_BUFFER * buf);
int ENG_BUFFER_alloc(ENG_BUFFER * buf);
void ENG_BUFFER_free(ENG_BUFFER * buf);
int ENG_BUFFER_add_data(ENG_BUFFER * buf, unsigned char* data, unsigned int data_size);

#ifdef __cplusplus
}
#endif


#ifdef __cplusplus
class CEngBuffer {
	ENG_BUFFER m_buffer;  
	
public:
	CEngBuffer() {ENG_BUFFER_init(&m_buffer);ENG_BUFFER_alloc(&m_buffer);};
	virtual ~CEngBuffer() { ENG_BUFFER_free(&m_buffer); };
	bool AddData(unsigned char* data, unsigned int data_size) { 
		return (ENG_BUFFER_add_data(&m_buffer, data, data_size)==0);
	};
	void Free() { ENG_BUFFER_free(&m_buffer); };

	unsigned char *GetData() { return m_buffer.buffer; };
	unsigned int GetDataSize() { return m_buffer.data_size ;};

};


#endif


#endif 
