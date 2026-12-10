/**
* 定时器,基于目前的架构，定时器的作用是将需要执行的执行体统一调度到当前玩家的线程中去执行，而不是直接就在定时器线程中执行(线程安全执行体除外)
*
* @author dingzw  2014.7.25

*/
#ifndef __TIMER_HANDLLER_H__
#define __TIMER_HANDLLER_H__

#include <iostream>
#include <map>
#include "base/lock.h"
#include "base/utils.h"
#include "base/thread.h"
#include <queue>

#include "framework/thread/threadmanager.h"
#include "framework/thread/thread.h"
#include "framework/net/reactor/reactor.h"
#include "framework/net/reactor/timerreactor/timerreactor.h"
#include "framework/util/eventhandler.h"
//#include "daytrace.h"



using namespace base;
using namespace std;
using namespace cdf;

typedef void (*callBackFunc) (void*);
typedef void (*dataFreeFuc)(void *);

class SProxy;

struct TimerCallBackInfo
{
	callBackFunc cbFunc;//执行回调函数，调用时需填写
	dataFreeFuc freeFunc;//释放回调函数,调用时需填写
	void* data;//回调函数参数，调用时需填写
	int  m_nTid; //是否指定线程id执行,-1 任意的线程id，调用时需填写 值是：PUID模线程数
	IEventHandlerPtr  m_pEvent;  //这个调用的时候不需要填写，内部生产
	TimerCallBackInfo()
	{
		data = NULL;
		cbFunc = NULL;
		freeFunc = NULL;
		m_nTid = -1;
		m_pEvent = NULL;
	};		
};

	/*
	* push事件到线程的定时器
	用法:
	  TimerCallBackInfo info1;
		info1.cbFunc = SProxy::do_stats;
		info1.data = this;
		info1.freeFunc= xxxx;
		info1.m_nTid =xxxx;
		TimerHandller::instance()->execute(info1,cdf::CInterval(60, 0),cdf::CInterval(60, 0));
	*/
	class Push2ProcessTimer
		:public cdf::IEventHandler
	{
	public:
		virtual int handleTimeout(
			const cdf::CDateTime &currentTime,
			const void *act);
			void setCallBackInfo(const TimerCallBackInfo& info){m_sInfo = info;};
			void setSproxy(SProxy* info){m_pProxy = info;};
	private:
		SProxy* m_pProxy;
		TimerCallBackInfo m_sInfo;
	};
	
typedef cdf::CHandle<Push2ProcessTimer> Push2ProcessTimerPtr;

class TimerHandller: public base::Thread
{		
public:
	static TimerHandller *instance();
	void setSproxy(SProxy* proxy);
	
	static  void finalize();
	
	//返回唯一的一个标识
	IEventHandlerPtr execute(
			const TimerCallBackInfo& info,   //callback 信息
			const CInterval &futureTime,  //时间戳
			const CInterval &interval   //时间间隔
			);

   
	 IEventHandlerPtr execute(
	    const TimerCallBackInfo& info,
			const cdf::CDateTime& futureTime,
			const CInterval &interval );

	 int cancel(const IEventHandlerPtr& handler );
	
private:	
	static TimerHandller* m_pHandller;
	~TimerHandller();
	TimerHandller();
//	DayTrace* m_pDayLogMonitor;
	SProxy* m_pSproxy;
private:
	int run();
};

#endif

 
