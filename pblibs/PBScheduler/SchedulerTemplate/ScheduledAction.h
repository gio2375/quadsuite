// ScheduledItem.h: interface for the CScheduledAction class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_SCHEDULEDITEM_H__B26CEDE2_B9E1_4518_A254_E00C57C98D63__INCLUDED_)
#define AFX_SCHEDULEDITEM_H__B26CEDE2_B9E1_4518_A254_E00C57C98D63__INCLUDED_

#include "stdafx.h"

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define REPETITION_NONE		0
#define REPETITION_SECONDS	1
#define REPETITION_MINUTES	2
#define REPETITION_HOURS	3
#define REPETITION_DAILY	4
#define REPETITION_WEEKLY	5
#define REPETITION_MONTHLY	6

#define ACTION_EXE		0
#define ACTION_URL		1
#define ACTION_CMD		2
#define ACTION_REBOOT	3
#define ACTION_SHUTDOWN	4

#define SUNDAY		0
#define MONDAY		1
#define TUESDAY		2
#define WEDNESDAY	3
#define THURSDAY	4
#define FRIDAY		5
#define SATURDAY	6


class DLLEXPORT CScheduledAction  
{
public:
	CString GetAction(){return m_action;};
	bool IsExe(){return m_actionType==ACTION_EXE;};
	CString GetExe(){return m_actionType==ACTION_EXE ? m_action : "";};
	bool IsUrl(){return m_actionType==ACTION_URL;};
	CString GetUrl(){return m_actionType==ACTION_URL ? m_action : "";};
	bool IsCmd(){return m_actionType==ACTION_CMD;};
	CString GetCmd(){return m_actionType==ACTION_CMD ? m_action : "";};
	bool IsReboot(){return m_actionType==ACTION_REBOOT;};
	bool IsShutdown(){return m_actionType==ACTION_SHUTDOWN;};

	bool IsStatic(){return m_repetitionType==REPETITION_NONE;};
	bool IsDailyRepeated(){return m_repetitionType==REPETITION_DAILY;};
	bool IsWeeklyRepeated(){return m_repetitionType==REPETITION_WEEKLY;};
	bool IsMonthlyRepeated(){return m_repetitionType==REPETITION_MONTHLY;};


	time_t GetNextTime();
	int GetWaitSeconds();
	CString m_name;


	CScheduledAction& operator=(CScheduledAction& f);
	CScheduledAction();
	virtual ~CScheduledAction();

	HRESULT Load(CArchive& ar);

private:
	int m_actionType;
	CString m_action;
	int m_repetitionType;
	int m_second;
	int m_minute;
	int m_hour;
	int m_dayOfWeek;
	int m_dayOfMonth;
	int m_monthOfYear;
	int m_year;

};

#endif // !defined(AFX_SCHEDULEDITEM_H__B26CEDE2_B9E1_4518_A254_E00C57C98D63__INCLUDED_)
