
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include "watchdog.h"



CWatchDog::CWatchDog(int wd_id, int timeout, wd_error_function_t func) :
	m_wd_id(wd_id),
	m_timeout(timeout),
	m_error_function(func),
	m_bInitOk(false)
{
}


CWatchDog::~CWatchDog()
{
	Stop();
	m_wd_id = -1;
	m_timeout = 10000;
	m_error_function = NULL;
	m_bInitOk = false;
}


void CWatchDog::do_thread_init()
{
	m_bInitOk = this->OnInit();
}

void CWatchDog::do_thread_terminate()
{
	this->OnTerminate();
}


void CWatchDog::worker_thread()
{
	if ( !m_bInitOk) {
		
		return;
	}

	while(thread_running()) {
		int counter = 0;
		int num_wait = m_timeout / 100;
		m_checked = false;

		while ( (counter < num_wait) && thread_running() ) {
			
			WaitCheck(100);
			counter++;
		}
		
		if ( !thread_running() ) {
			break;
		}
		
		if ( !m_checked ) {
			
			if (m_error_function != NULL) {
				
				(*m_error_function)(m_wd_id);
			}
			
		}
	}
}


bool CWatchDog::Start()
{
	
	Stop();

	
	return this->start_thread();
}


void CWatchDog::Stop()
{
	this->terminate_thread();
	m_bInitOk = false;
}



CWatchDogClient::CWatchDogClient()
{
}
