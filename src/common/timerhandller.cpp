#include "timerhandller.h"
#include "sproxy.h"

int Push2ProcessTimer::handleTimeout( const cdf::CDateTime &currentTime, const void *act )
{
//	m_pProxy->getMonTimerHandllerLog()->trace_normal( "%x|Push2ProcessTimer::handleTimeout timeout|cur_time:%s|tid:%d",this,currentTime.asString().c_str(),m_sInfo.m_nTid);
    //当前线程执行
	if (m_sInfo.m_nTid == -1)
	{
		m_sInfo.cbFunc(m_sInfo.data);
		if (m_sInfo.freeFunc)
		{
			m_sInfo.freeFunc(m_sInfo.data);
		}
		return 0;		
	}
    //其他非当前线程执行推送到其他线程的队列中
	m_pProxy->pushTimerEvent(m_sInfo);
	return 0;
}


TimerHandller* TimerHandller::m_pHandller= NULL;

TimerHandller::TimerHandller()
{
    m_pSproxy = NULL;
	m_pHandller = NULL;
	//m_pDayLogMonitor = NULL;
}

TimerHandller::~TimerHandller()
{
	//pthread_mutexattr_destroy(&m_mutexattr);
}

TimerHandller *TimerHandller::instance()
{
	if (m_pHandller!= NULL)
	{
		return m_pHandller;
	}

	if(NULL == m_pHandller)
	{
		m_pHandller = new TimerHandller();
		m_pHandller->start();
	}
	return m_pHandller;
}



IEventHandlerPtr TimerHandller::execute(
			const TimerCallBackInfo& info,   //callback 信息
			const CInterval &futureTime,  //时间戳
			const CInterval &interval   //时间间隔
			)
{
	Push2ProcessTimerPtr pPushHandller = new Push2ProcessTimer();
	TimerCallBackInfo sTmp = info;
	sTmp.m_pEvent = pPushHandller;
	pPushHandller->setCallBackInfo(sTmp);
	pPushHandller->setSproxy(m_pSproxy);
	
	cdf::CReactor::instance()->schedule(pPushHandller , NULL, futureTime, interval);
//	m_pDayLogMonitor->trace_normal( "%x|TimerHandller::execute,CInterval set |futuretime:%s|interval:%s|tid:%d",
///	                             pPushHandller.get(),futureTime.asString().c_str(),interval.asString().c_str(),info.m_nTid);
	return pPushHandller;
}

IEventHandlerPtr TimerHandller::execute(
	    const TimerCallBackInfo& info,
			const cdf::CDateTime& futureTime,
			const CInterval &interval 
			)
{
	Push2ProcessTimerPtr pPushHandller = new Push2ProcessTimer();
	TimerCallBackInfo sTmp = info;
	sTmp.m_pEvent = pPushHandller;
	pPushHandller->setCallBackInfo(sTmp);
	pPushHandller->setSproxy(m_pSproxy);
	
	cdf::CReactor::instance()->schedule(pPushHandller , NULL, futureTime, interval);
//	m_pDayLogMonitor->trace_normal( "%x|TimerHandller::execute,CDateTime set|futuretime:%s|interval:%s|tid:%d",
//	                             pPushHandller.get(),futureTime.asString().c_str(),interval.asString().c_str(),info.m_nTid);
	return pPushHandller;
}


int TimerHandller::cancel(const IEventHandlerPtr& handler )
{
	cdf::CReactor::instance()->cancelAll(handler);
//	m_pDayLogMonitor->trace_normal( "%x|TimerHandller::cancel",
//	                             handler.get());
}

void TimerHandller::setSproxy(SProxy* proxy)
{
	m_pSproxy = proxy; 
//	m_pDayLogMonitor = m_pSproxy->getMonTimerHandllerLog();
};





int TimerHandller::run()
{   
	while(1)
	{
		if(m_threadstate == 0)
		{
			return 0;
		}
		try
		{
	    cdf::CReactor::instance()->runEventLoop();
		}
		catch (...)
		{
			cout <<"timerHandller : unknowed except"<<endl;
		}
		return 0;
  }
}




