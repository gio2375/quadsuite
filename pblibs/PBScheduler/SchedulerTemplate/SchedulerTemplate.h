// SchedulerTemplate.h: interface for the CSchedulerTemplate class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_SCHEDULERTEMPLATE_H__708385B4_E888_4CE6_83B5_012B9DB87A35__INCLUDED_)
#define AFX_SCHEDULERTEMPLATE_H__708385B4_E888_4CE6_83B5_012B9DB87A35__INCLUDED_

#include "stdafx.h"

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "ScheduledAction.h"

typedef CSimpleMap<CString /*ScheduledID*/,CScheduledAction* /*ScheduledObject*/> CScheduledActionMap; 

class DLLEXPORT CSchedulerTemplate  
{
public:
	CScheduledAction* GetAction(CString actionID);
	CScheduledAction* GetActionAt(int i);
	int GetNumScheduled(){return m_actionMap.GetSize();};
	CString m_name;


	CScheduledActionMap m_actionMap;

	CSchedulerTemplate();
	virtual ~CSchedulerTemplate();

	void FreeTemplate();
	HRESULT Load(CArchive& ar);

private:
	void SetDefaultValues();


};

#endif // !defined(AFX_SCHEDULERTEMPLATE_H__708385B4_E888_4CE6_83B5_012B9DB87A35__INCLUDED_)
