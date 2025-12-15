// SchedulerTemplate.cpp: implementation of the CSchedulerTemplate class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "SchedulerTemplate.h"
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CSchedulerTemplate::CSchedulerTemplate()
{
	SetDefaultValues();
}

CSchedulerTemplate::~CSchedulerTemplate()
{
	FreeTemplate();
}

HRESULT CSchedulerTemplate::Load(CArchive& ar)
{
	CString stringa, nome;
	int i;
	if((ar.ReadString(stringa))&&(stringa!="*TEMPLATE*"))
		return E_FAIL;

	while((ar.ReadString(stringa))&&(stringa!="*ENDTEMPLATE*"))
	{
		//Cerco un commento all'inizio della stringa
		i = stringa.FindOneOf("@/\\");
		if(i==0)
			continue;

		if(stringa=="*ACTION*")
		{
			CScheduledAction* newAction = new CScheduledAction();
			newAction->Load(ar);
			this->m_actionMap.Add(newAction->m_name, newAction);
			continue;
		}


		i = stringa.Find("=");
		if(i<=0)
			continue;
		nome = stringa.Left(i);
		stringa = stringa.Right(stringa.GetLength()-i-1);

		if(nome=="NAME")
		{
			m_name = stringa;
		}

	}
	try
	{
		ar.Close();
	}catch(...){}
	return 0;
}


void CSchedulerTemplate::FreeTemplate()
{
	try
	{
		for(int i=m_actionMap.GetSize()-1; i>=0; i--)
		{
			CScheduledAction * t_pAction = m_actionMap.GetValueAt(i);
			if( t_pAction )
			{
				delete t_pAction;
				t_pAction = NULL;
			}
		}
	}
	catch(...){}
	try
	{
		m_actionMap.RemoveAll();
	}
	catch(...){}
	SetDefaultValues();
}

CScheduledAction* CSchedulerTemplate::GetActionAt(int i)
{
	CScheduledAction * t_pAction = NULL;

	if(i<m_actionMap.GetSize())
	{
		t_pAction = m_actionMap.GetValueAt( i );
		if( t_pAction )
		{
			return t_pAction;
		}
	}
	return NULL;
}

CScheduledAction* CSchedulerTemplate::GetAction(CString actionID)
{
	if(actionID=="")
		return NULL;
	CScheduledAction * t_pAction = NULL;

	t_pAction = m_actionMap.Lookup(actionID);
	if( t_pAction )
	{
		return t_pAction;
	}
	return NULL;

}
void CSchedulerTemplate::SetDefaultValues()
{
	m_name="";
}

