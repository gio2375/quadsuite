// ScheduledAction.cpp: implementation of the CScheduledAction class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "ScheduledAction.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CScheduledAction::CScheduledAction()
{
	m_name="";
	m_actionType=ACTION_EXE;
	m_action="";
	m_repetitionType=REPETITION_NONE;
	m_second=0;
	m_minute=0;
	m_hour=0;
	m_dayOfWeek=MONDAY;
	m_dayOfMonth=1;
	m_monthOfYear=1;
	m_year=1970;
}

CScheduledAction::~CScheduledAction()
{

}

CScheduledAction& CScheduledAction::operator=(CScheduledAction& f)
{
	this->m_name=f.m_name;
	this->m_actionType=f.m_actionType;
	this->m_action = f.m_action;
	this->m_repetitionType = f.m_repetitionType;
	this->m_second = f.m_second;
	this->m_minute = f.m_minute;
	this->m_hour = f.m_hour;
	this->m_dayOfWeek = f.m_dayOfWeek;
	this->m_dayOfMonth = f.m_dayOfMonth;
	this->m_monthOfYear = f.m_monthOfYear;
	this->m_year = f.m_year;

	return *this;
}


HRESULT CScheduledAction::Load(CArchive& ar)
{
	CString stringa, nome;
	int i;

	while((ar.ReadString(stringa))&&(stringa!="*ENDACTION*"))
	{
		//Cerco un commento all'inizio della stringa
		i = stringa.FindOneOf("@/\\");
		if(i==0)
			continue;

		i = stringa.Find("=");
		if(i<=0)
			continue;
		nome = stringa.Left(i);
		stringa = stringa.Right(stringa.GetLength()-i-1);

		if(nome=="NAME")
		{
			m_name = stringa;
		}
		else if(nome=="ACTION_TYPE")
		{
			m_actionType = atoi(stringa);
		}
		else if(nome=="ACTION")
		{
			m_action = stringa;
		}
		else if(nome=="REPETITION_TYPE")
		{
			m_repetitionType = atoi(stringa);
		}
		else if(nome=="SECOND")
		{
			m_second = atoi(stringa);
		}
		else if(nome=="MINUTE")
		{
			m_minute = atoi(stringa);
		}
		else if(nome=="HOUR")
		{
			m_hour = atoi(stringa);
		}
		else if(nome=="DAY_OF_WEEK")
		{
			m_dayOfWeek = atoi(stringa);
		}
		else if(nome=="DAY")
		{
			m_dayOfMonth = atoi(stringa);
		}
		else if(nome=="MONTH")
		{
			m_monthOfYear = atoi(stringa);
		}
		else if(nome=="YEAR")
		{
			m_year = atoi(stringa);
		}
	}

	return 0;
}

int CScheduledAction::GetWaitSeconds()
{
	time_t now = time(NULL);
	time_t next = GetNextTime();
	return next - now;
}

time_t CScheduledAction::GetNextTime()
{
	time_t now = time(NULL);
	std::tm tm_now;
	localtime_s(&tm_now, &now);
	time_t ret = 0;
	std::tm tm_comp;

	switch(m_repetitionType)
	{
		case REPETITION_NONE:
			tm_comp.tm_year = m_year-1900;
			tm_comp.tm_mon = m_monthOfYear-1;
			tm_comp.tm_mday = m_dayOfMonth;
//			tm_comp.tm_wday = m_dayOfWeek;
			tm_comp.tm_hour = m_hour;
			tm_comp.tm_min = m_minute;
			tm_comp.tm_sec = m_second;
			tm_comp.tm_isdst = -1;
			ret = mktime(&tm_comp);
			break;
		case REPETITION_SECONDS:
			ret = now + m_second;
			break;
		case REPETITION_MINUTES:
			ret = now + (m_minute * 60) + m_second;
			break;
		case REPETITION_HOURS:
			ret = now + (m_hour * 60 * 60) + (m_minute * 60) + m_second;
			break;
		case REPETITION_DAILY:
			//confronto hh:mm:ss indicate con l'ora attuale
			if((m_hour*3600 + m_minute*60 + m_second) >= (tm_now.tm_hour*3600 + tm_now.tm_min*60 + tm_now.tm_sec)){
				//se l'ora indicata non è ancora passata nella giornata, prendo quella
				tm_comp.tm_year = tm_now.tm_year;
				tm_comp.tm_mon = tm_now.tm_mon;
				tm_comp.tm_mday = tm_now.tm_mday;
				tm_comp.tm_hour = m_hour;
				tm_comp.tm_min = m_minute;
				tm_comp.tm_sec = m_second;
				tm_comp.tm_isdst = -1;
				ret = mktime(&tm_comp);
			}else{
				//se l'ora indicata nella giornata è già passata, prendo quella del giorno successivo
				tm_comp.tm_year = tm_now.tm_year;
				tm_comp.tm_mon = tm_now.tm_mon;
				tm_comp.tm_mday = tm_now.tm_mday + 1;
				tm_comp.tm_hour = m_hour;
				tm_comp.tm_min = m_minute;
				tm_comp.tm_sec = m_second;
				tm_comp.tm_isdst = -1;
				ret = mktime(&tm_comp);
			}
			break;
		case REPETITION_WEEKLY:
			if(m_dayOfWeek > tm_now.tm_wday){
				//se il giorno della settimana indicato non è ancora passato
				//prendo hh:mm:ss nella giornata di oggi e poi aggiungo i giorni che mancano
				tm_comp.tm_year = tm_now.tm_year;
				tm_comp.tm_mon = tm_now.tm_mon;
				tm_comp.tm_mday = tm_now.tm_mday + (m_dayOfWeek - tm_now.tm_wday);
				tm_comp.tm_hour = m_hour;
				tm_comp.tm_min = m_minute;
				tm_comp.tm_sec = m_second;
				tm_comp.tm_isdst = -1;
				ret = mktime(&tm_comp);
			}else if(m_dayOfWeek < tm_now.tm_wday){
				//se il giorno della settimana indicato è già passato
				//prendo hh:mm:ss nella giornata della settimana passata e poi aggiungo 7 giorni
				tm_comp.tm_year = tm_now.tm_year;
				tm_comp.tm_mon = tm_now.tm_mon;
				tm_comp.tm_mday = tm_now.tm_mday - ( tm_now.tm_wday - m_dayOfWeek) + 7;
				tm_comp.tm_hour = m_hour;
				tm_comp.tm_min = m_minute;
				tm_comp.tm_sec = m_second;
				tm_comp.tm_isdst = -1;
				ret = mktime(&tm_comp);
			}else{
				//se il giorno della settimana indicato è già uguale
				//confronto hh:mm:ss indicate con l'ora attuale
				if((m_hour*3600 + m_minute*60 + m_second) >= (tm_now.tm_hour*3600 + tm_now.tm_min*60 + tm_now.tm_sec)){
					//se l'ora indicata non è ancora passata nella giornata, prendo quella
					tm_comp.tm_year = tm_now.tm_year;
					tm_comp.tm_mon = tm_now.tm_mon;
					tm_comp.tm_mday = tm_now.tm_mday;
					tm_comp.tm_hour = m_hour;
					tm_comp.tm_min = m_minute;
					tm_comp.tm_sec = m_second;
					tm_comp.tm_isdst = -1;
					ret = mktime(&tm_comp);
				}else{
					//altrimenti prendo quella della settimana successiva
					tm_comp.tm_year = tm_now.tm_year;
					tm_comp.tm_mon = tm_now.tm_mon;
					tm_comp.tm_mday = tm_now.tm_mday + 7;
					tm_comp.tm_hour = m_hour;
					tm_comp.tm_min = m_minute;
					tm_comp.tm_sec = m_second;
					tm_comp.tm_isdst = -1;
					ret = mktime(&tm_comp);
				}
			}
			break;
		case REPETITION_MONTHLY:
			if(m_dayOfMonth > tm_now.tm_mday){
				//se il giorno del mese indicato non è ancora passato
				//prendo hh:mm:ss nella giornata di oggi e poi aggiungo i giorni che mancano
				tm_comp.tm_year = tm_now.tm_year;
				tm_comp.tm_mon = tm_now.tm_mon;
				tm_comp.tm_mday = tm_now.tm_mday + (m_dayOfMonth - tm_now.tm_mday);
				tm_comp.tm_hour = m_hour;
				tm_comp.tm_min = m_minute;
				tm_comp.tm_sec = m_second;
				tm_comp.tm_isdst = -1;
				ret = mktime(&tm_comp);
			}else if(m_dayOfMonth < tm_now.tm_mday){
				//se il giorno del mese indicato è già passato
				//prendo hh:mm:ss nella giornata del mese passata e poi aggiungo 1 mese
				tm_comp.tm_year = tm_now.tm_year;
				tm_comp.tm_mon = tm_now.tm_mon + 1;
				tm_comp.tm_mday = tm_now.tm_mday - ( tm_now.tm_mday - m_dayOfMonth);
				tm_comp.tm_hour = m_hour;
				tm_comp.tm_min = m_minute;
				tm_comp.tm_sec = m_second;
				tm_comp.tm_isdst = -1;
				ret = mktime(&tm_comp);
			}else{
				//se il giorno del mese indicato è uguale all'attuale
				//confronto hh:mm:ss indicate con l'ora attuale
				if((m_hour*3600 + m_minute*60 + m_second) >= (tm_now.tm_hour*3600 + tm_now.tm_min*60 + tm_now.tm_sec)){
					//se l'ora indicata non è ancora passata nella giornata, prendo quella
					tm_comp.tm_year = tm_now.tm_year;
					tm_comp.tm_mon = tm_now.tm_mon;
					tm_comp.tm_mday = tm_now.tm_mday;
					tm_comp.tm_hour = m_hour;
					tm_comp.tm_min = m_minute;
					tm_comp.tm_sec = m_second;
					tm_comp.tm_isdst = -1;
					ret = mktime(&tm_comp);
				}else{
					//altrimenti prendo quella del mese successivo
					tm_comp.tm_year = tm_now.tm_year;
					tm_comp.tm_mon = tm_now.tm_mon + 1;
					tm_comp.tm_mday = tm_now.tm_mday;
					tm_comp.tm_hour = m_hour;
					tm_comp.tm_min = m_minute;
					tm_comp.tm_sec = m_second;
					tm_comp.tm_isdst = -1;
					ret = mktime(&tm_comp);
				}
			}
			break;
		default:
			break;
	}
	return ret;
}


