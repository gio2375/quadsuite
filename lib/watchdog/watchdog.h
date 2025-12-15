

#ifndef WATCHDOG_H
#define WATCHDOG_H

#define ENG_WATCHDOG_VERSION "1.0.2"

#include "wd_thread.h"

typedef void (*wd_error_function_t)(int wd_id);

class CWatchDog : public CWatchDogThread {
private:
	
	int m_wd_id;
	
	unsigned int m_timeout;
	
	bool m_checked;
	
	bool m_bInitOk;


protected:
	
	wd_error_function_t m_error_function;

public:
	CWatchDog(int wd_id, int timeout, wd_error_function_t func);
	virtual ~CWatchDog();

	
	bool Start();
	
	void Stop();


protected:
	
	virtual bool OnInit() = 0;
	
	virtual void OnTerminate() = 0;
	
	virtual void WaitCheck(unsigned int millisec) = 0;
	
	void SetChecked() { m_checked = true; };
	
	bool IsChecked() { return m_checked; };

protected:
	void do_thread_init();
	void do_thread_terminate();
	void worker_thread();
};


class CWatchDogClient {
public:
	CWatchDogClient();

	virtual bool SendCheck() = 0;
};

#endif 


