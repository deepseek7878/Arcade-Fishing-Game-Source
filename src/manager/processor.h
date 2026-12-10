#ifndef ___PROCESSOR_H__
#define ___PROCESSOR_H__

#include <iostream>
#include <assert.h>
#include <errno.h>
#include <string.h>
#include "base/fileconfig.h"
#include "cmd.h"
#include "protocolmgr.h"
#include "base/logger.h"
#include "daytrace.h"
#include "async_log.h"

enum ThreadDataType
{
    ThreadData_Normal = 0,
    ThreadData_OFFLINE = 1,
    ThreadData_SvrCmd = 2,
    ThreadData_Reload_request = 3,
    ThreadData_Reload_done = 4,
    ThreadData_PHP_ADMIN = 5,
    ThreadData_ONLINE = 6,
    ThreadData_Process_Monitor = 7,
    ThreadData_Process_TimerHandller = 8,
    ThreadData_RESONSE = 9,
//    ThreadData_LOG = 10
};

enum Thread_status
{
    thread_status_working = 0,
    thread_status_reloading,
};

enum ReloadDataFlag
{
    ReloadDataFlag_IDLETHREAD = 0,
	ReloadDataFlag_SAVEDATA = 1,
};

#define LOG_TYPE_SYS 0
#define LOG_TYPE_SDK 1
#define LOG_TYPE_DAY 2

//线程类型
enum Thread_Type
{
    thread_type_normal = 0,  // 普通类型，处理请求
    thread_type_response = 1,//响应线程，处理响应
//    thread_type_log = 2     // 日志线程
};


class Processor;

using namespace std;

typedef std::map<int,Cmd*>  CmdMap;

class SProxy;
class  ThreadData;

class Processor
{
public:
	Processor(SProxy* driver,int index);
	virtual ~Processor();
	void init(Thread_Type type = thread_type_normal) throw(runtime_error);
	//发送数据接口
	void sendResponse(Connection* pCon,const char* data,const int nLength);
	void* handle();
	
	void process(ThreadData* data);
	SProxy* getSproxy()const {return m_pProxy;};
	Thread_Type getThread_type(){return m_eThread_type;};
	void regist( int cmd, Cmd* handler );
	

private :
	void heartBeat();
	
public:
	int m_nOpenTime;
	int m_nIndex;
    AsyncSysLogger *m_pLog;
//	base::Logger* m_pLog;
	Thread_status m_threadStatus;
private:
	SProxy* m_pProxy;	
	base::FileConfig*  m_pConf;
	CmdMap m_mapCmds;
	CmdMap m_mapSvrCmds;
	bool m_bSupportPython;

private:
	time_t m_tLastSync;
	Thread_Type m_eThread_type;
	long m_lLastDoTimeOut; //上次调用业务线程定时器处理时间，毫秒级

	Cmd* getCmd(int cmd);
};
#endif

