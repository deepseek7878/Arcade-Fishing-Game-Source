#include <stdio.h>
#include "processor.h"
#include "timefuncdef.h"
#include "admin_commands.h"
#include "sproxy.h"
#include "user.h"
//#include "idlproxyapi.h"
#include <sys/types.h>
#include <sys/socket.h>
//#include "idlproxyapi.h"
#include "common_func.h"
#include "common_utils.h"
#include "proto_svr.h"

using namespace base;
using namespace std;
using namespace base;

SProxy::SProxy()
{
	m_pPythonEngine = NULL;
	m_bSupportPython = false;
	m_nCheckTime = time(NULL);
	m_nLastReportLoadTime = 0;
	m_nLastIdleThreadTime = 0;
}

SProxy::~SProxy()
{
}

void SProxy::startProcessor()
{
	try
	{
		for (m_nThreadIndex = 0; m_nThreadIndex < m_nThreadNum; ++m_nThreadIndex)
		{
			//创建业务线程消息队列
			ThreadMsgQueue threadMsgQueue;
			DO_LOCK_INIT(threadMsgQueue.m_lockThreadDataList);
			threadMsgQueue.m_pThreadDataList = new ThreadDataList(); 
			m_vecThreadData.push_back(threadMsgQueue);

			//创建业务线程执行序
			pthread_t pid;
			if (0 != pthread_create(&pid, NULL, child_thread, (void*)this))
			{
				throw runtime_error("SProxy::startProcessor : pthread_create fail");
			}
			usleep(200000); 
			pthread_detach(pid);
		}
	}
	catch(runtime_error &ex) 
	{
		cerr << "pthread_create caught runtime_error exception : " << ex.what() << endl;
		return;
	}
}

void SProxy::start_childThread()
{
	Processor * pro = new Processor(this,m_nThreadIndex);
	
	m_vecProcess.push_back(pro);
	try
	{
        Thread_Type type;
        // response 线程
        if(m_nThreadIndex == (m_nThreadNum - 1))
        {
            type = thread_type_response;
        }
        // 逻辑线程
        else
        {
            type = thread_type_normal;
        }
        pro->init(type);
        pro->handle();
	}
	catch (runtime_error& e)
	{
		cerr<<m_nThreadIndex <<':'<<"handle runtime error:"<<e.what()<<endl;
		return ;
	}
	catch(...)
	{
		cerr<<m_nThreadIndex <<':'<<"handle unknowned error"<<endl;	
		return ;
	}		
}

void *SProxy::child_thread(void *arg)
{
	SProxy * pThis = (SProxy *)arg;
	pthread_t id_thread = pthread_self();
	pthread_detach(id_thread);
	pThis->start_childThread();		
	return 0;
}




void SProxy::init(const char *conf_file)throw(runtime_error)
{
	try
	{
		// 产生随机种子
		srand((unsigned)time(NULL)+rand());
		m_strConfigFile = conf_file;	
		Server::init(conf_file);
		m_confMgr.Init(conf_file);
		
		string pidpath = m_confMgr["zeus\\pidLog\\Name"];
		string logpath = m_confMgr["zeus\\Log\\Name"];
		unsigned int logsize = s2u(m_confMgr["zeus\\Log\\Size"]);
		unsigned int lognum = s2u(m_confMgr["zeus\\Log\\Num"]);
		unsigned int log_level = s2u(m_confMgr["zeus\\Log\\Level"]);

		m_pSyncLogger = new base::Logger(logpath.c_str(), logsize, lognum,log_level, true, false);
        m_pRollLog = new AsyncSysLogger(m_pSyncLogger, log_level);
		
		m_nThreadNum = s2u(m_confMgr["zeus\\threads"]);
		m_nSvrId = base::s2i(m_confMgr["zeus\\svrInfo\\svrid"]);
		m_nIsDefaultSvr = base::s2i(m_confMgr["zeus\\svrInfo\\isdefaultsvr"]);

		init_daylog();
		init_sdkdaylog();

		//新框架业务层统一用单线程的架构，避免死锁和开发复杂度
		//index 为m_nThreadNum-1 固定为response线程
        if (m_nThreadNum != 2)
		{
		    string e("zeus\\threads must set to 2 ");
			throw conf_load_error(e.c_str());
		}
		m_bSupportPython = (bool)(base::s2i(m_confMgr["zeus\\pythonsupport"]));
		
		
		init_admin(); 

		m_ar_dbMgr.init_db_ar(m_confMgr,m_pSyncLogger,true);
		//m_ar_dbMgr.setDayLog((DayTrace*)(m_pDayLog[EXECUTE_SQL]),(DayTrace*)(m_pDayLog[All_SQL]));

		m_userMgr.init(this,s2u(m_confMgr["zeus\\maxuser"]));
		
		//TimerHandller::instance()->setSproxy(this);
		
		m_pUserSvrCache = new UserServerCache();
		m_pUserSvrCache->init(&m_ar_dbMgr, m_pSyncLogger);
		//init python
		PyUtils::init(this);
		m_pPythonEngine = new PythonEngine(m_pRollLog);
		m_pPythonEngine->init();
		
		//设置默认游戏服到Redis
		if(m_nIsDefaultSvr)
		{
			m_pUserSvrCache->setDefaultGameSvrId(m_nSvrId);
		}
	
	   /*
	    //启动定时器线程用来处理耗时事情
		TimerCallBackInfo info2;
		info2.cbFunc = SProxy::onTimeout;
		info2.data = this;
		TimerHandller::instance()->execute(info2,cdf::CInterval(10, 0),cdf::CInterval(100));
	    */
		

        /*
		TimerCallBackInfo infoDayEnd;
		infoDayEnd.cbFunc = SProxy::execute_at_day_end;
		infoDayEnd.data = this;
		int nLeftTime = TimeFuncDef::getLeftTimeToMidnight() - 30;
		TimerHandller::instance()->execute(infoDayEnd, cdf::CInterval(nLeftTime, 0), cdf::CInterval(TimeFuncDef::nSecsInOneDay, 0));*/

		//m_pRollLog->debug("gameserver_start(%d) succefully!", m_nServerType);
		
		//最后再初始化子线程，因为需要用到pythonengine，否则coredump
		startProcessor();
		redcordProcessPid(pidpath.c_str(), getpid());

		
		m_pRollLog->normal("gameserver start succefully!");
	}
	catch (conf_load_error &ex)
	{
        cout << ex.what() << endl;
		throw ex;
	}
	catch (conf_not_find& ex)
	{
        cout << ex.what() << endl;
		throw ex;
	}
	catch (std::string& e)
	{
        cout << e << endl;
		throw conf_load_error(e.c_str());
	}
	catch (ShmQueEx& e )
	{
		m_pRollLog->debug("ShmQueEx:%s", e._sError.c_str() );
		throw e;
	}
}

void SProxy::stats(std::ostream& os) 
{ 
	string s;
	s += string(" online: ") + base::i2s(m_userMgr.size());
	s += string(" valid dbconn: ") + base::i2s(m_ar_dbMgr.valid_db());
	os<<s<<endl;
} 

/***********************************
 * 函数功能:创建并初始化DayLog对象
 * 函数返回：空
 ***********************************/
void SProxy::init_daylog()
{
//    std::string strLogDir = m_confMgr["zeus\\dayLog\\LogDir"];
//   // std::string strLogName = m_confMgr["zeus\\dayLog\\timerhandller\\LogName"];
//    size_t nMaxSize = s2l(m_confMgr["zeus\\dayLog\\MaxSize"]);
//    int nLevel = s2u(m_confMgr["zeus\\dayLog\\Level"]);
//
//	m_pDayLog[TIMERHANDLLER_LOG] = new DayTrace();
//	m_pDayLog[TIMERHANDLLER_LOG]->setLogDir(strLogDir.c_str());
//	m_pDayLog[TIMERHANDLLER_LOG]->setLogName(m_confMgr["zeus\\dayLog\\timerhandller\\LogName"].c_str());
//	m_pDayLog[TIMERHANDLLER_LOG]->setMaxSize(nMaxSize);
//	m_pDayLog[TIMERHANDLLER_LOG]->setLevel(nLevel);
//
//	m_pDayLog[THREAD_MONITOR] = new DayTrace();
//	m_pDayLog[THREAD_MONITOR]->setLogDir(strLogDir.c_str());
//	m_pDayLog[THREAD_MONITOR]->setLogName(m_confMgr["zeus\\dayLog\\threadmonitor\\LogName"].c_str());
//	m_pDayLog[THREAD_MONITOR]->setMaxSize(nMaxSize);
//	m_pDayLog[THREAD_MONITOR]->setLevel(nLevel);
//
//	
//    m_dayLogMgr.addDayLogger(TIMERHANDLLER_LOG, strLogDir.c_str(), "", m_confMgr["zeus\\dayLog\\timerhandller\\LogName"].c_str(), 0, 0, nMaxSize, nLevel);
//    m_dayLogMgr.addDayLogger(THREAD_MONITOR, strLogDir.c_str(), "", m_confMgr["zeus\\dayLog\\threadmonitor\\LogName"].c_str(), 0, 0, nMaxSize, nLevel);
}

void SProxy::init_sdkdaylog()
{
//    std::string strLogDir = m_confMgr["zeus\\sdkdayLog\\LogDir"];
//    //std::string strLogName = m_confMgr["zeus\\sdkdayLog\\timerhandller\\LogName"];
//    size_t nMaxSize = s2l(m_confMgr["zeus\\sdkdayLog\\MaxSize"]);
//    int nLevel = s2u(m_confMgr["zeus\\sdkdayLog\\Level"]);
//	m_pSdkDayLog[TIMERHANDLLER_LOG] = new DayTrace();
//	m_pSdkDayLog[TIMERHANDLLER_LOG]->setLogDir(strLogDir.c_str());
//	m_pSdkDayLog[TIMERHANDLLER_LOG]->setLogName(m_confMgr["zeus\\sdkdayLog\\timerhandller\\LogName"].c_str());
//	m_pSdkDayLog[TIMERHANDLLER_LOG]->setMaxSize(nMaxSize);
//	m_pSdkDayLog[TIMERHANDLLER_LOG]->setLevel(nLevel);
//
//	m_pSdkDayLog[THREAD_MONITOR] = new DayTrace();
//	m_pSdkDayLog[THREAD_MONITOR]->setLogDir(strLogDir.c_str());
//	m_pSdkDayLog[THREAD_MONITOR]->setLogName(m_confMgr["zeus\\sdkdayLog\\threadmonitor\\LogName"].c_str());
//	m_pSdkDayLog[THREAD_MONITOR]->setMaxSize(nMaxSize);
//	m_pSdkDayLog[THREAD_MONITOR]->setLevel(nLevel);
//
//	
//    m_sdkLogMgr.addDayLogger(TIMERHANDLLER_LOG, strLogDir.c_str(), "", m_confMgr["zeus\\sdkdayLog\\timerhandller\\LogName"].c_str(), 0, 0, nMaxSize, nLevel);
//    m_sdkLogMgr.addDayLogger(THREAD_MONITOR, strLogDir.c_str(), "", m_confMgr["zeus\\sdkdayLog\\threadmonitor\\LogName"].c_str(), 0, 0, nMaxSize, nLevel);
}


void SProxy::init_syslog(char *pLogPath, unsigned int nLogSize, unsigned int nLogNum, unsigned int nLogLevel)
{
//	m_pSyncLogger = new base::Logger(pLogPath, nLogSize, nLogNum, nLogLevel, true, false);
//    m_pRollLog = new AsyncSysLogger(m_pSyncLogger, nLogLevel);
}


void SProxy::init_daylog(int nlogDefine, char* pLogDir, char *pLogName, long lLogSize, unsigned int nLogLevel, int nLogTime)
{
	m_pRollLog->debug("init daylog param(define:%d, dir:%s, name:%s, size:%ld, level:%d)", nlogDefine, pLogDir, pLogName, lLogSize, nLogLevel);

	struct timeval tv;
	gettimeofday(&tv,NULL);
	long lCurTime = tv.tv_sec*1000 + tv.tv_usec/1000;


	//m_pDayLog[nlogDefine] = new DayTrace();
	//m_pDayLog[nlogDefine]->setLogDir(pLogDir);
	//m_pDayLog[nlogDefine]->setSvrId(base::i2s(m_nSvrId));
	//m_pDayLog[nlogDefine]->setLogName(pLogName, lCurTime);
	//m_pDayLog[nlogDefine]->setLogTime(nLogTime);
	//m_pDayLog[nlogDefine]->setMaxSize(lLogSize);
	//m_pDayLog[nlogDefine]->setLevel(nLogLevel);

    // m_dayLogMgr.addDayLogger(nlogDefine, pLogDir, base::i2s(m_nSvrId).c_str(), pLogName, lCurTime, nLogTime, lLogSize, nLogLevel);
}

void SProxy::init_sdk_daylog(int nlogDefine, char* pLogDir, char *pLogName, long lLogSize, unsigned int nLogLevel, int nLogTime)
{
	m_pRollLog->debug("SProxy::init_sdk_daylog param(define:%d, dir:%s, name:%s, size:%ld, level:%d)", nlogDefine, pLogDir, pLogName, lLogSize, nLogLevel);

	struct timeval tv;
	gettimeofday(&tv,NULL);
	long lCurTime = tv.tv_sec*1000 + tv.tv_usec/1000;

	//m_pSdkDayLog[nlogDefine] = new DayTrace();
	//m_pSdkDayLog[nlogDefine]->setLogDir(pLogDir);
	//m_pSdkDayLog[nlogDefine]->setSvrId(base::i2s(m_nSvrId));
	//m_pSdkDayLog[nlogDefine]->setLogName(pLogName, lCurTime);
	//m_pSdkDayLog[nlogDefine]->setLogTime(nLogTime);
	//m_pSdkDayLog[nlogDefine]->setMaxSize(lLogSize);
	//m_pSdkDayLog[nlogDefine]->setLevel(nLogLevel);

    m_sdkLogMgr.addDayLogger(nlogDefine, pLogDir, base::i2s(m_nSvrId).c_str(), pLogName, lCurTime, nLogTime, lLogSize, nLogLevel);
}



void SProxy::connectionMade(Connection* pConn)
{
	m_pRollLog->debug ("SProxy::connectionMade : fd=%d, ip=%s",
			pConn->fd(),
			(char*)(pConn->getIPStr().c_str())
			);
}


void SProxy::prepare_reload()
{
    //停止所有线程不工作，把当前的队列重置为realod状态即可
	//目前只需要停止业务线程即可，回应线程还可以继续干活
    for (unsigned int i = 0 ;i < m_nThreadNum-1 ;++i)
	{
		ThreadData* dataTmp = new ThreadData(NULL,NULL,0);
		dataTmp->set_type(ThreadData_Reload_request);
		DO_LOCK(m_vecThreadData[i].m_lockThreadDataList);	
		m_vecThreadData[i].m_pThreadDataList->push_back(dataTmp);
		DO_UNLOCK(m_vecThreadData[i].m_lockThreadDataList);	
	}
	m_nLastIdleThreadTime = time(NULL);
}




void SProxy::reload_done()
{
	for (unsigned int i = 0 ;i < m_nThreadNum-1;++i)
	{
		ThreadData* dataTmp = new ThreadData(NULL,NULL,0);
		dataTmp->set_type(ThreadData_Reload_done);
		DO_LOCK(m_vecThreadData[i].m_lockThreadDataList);
		m_vecThreadData[i].m_pThreadDataList->push_back(dataTmp);
		DO_UNLOCK(m_vecThreadData[i].m_lockThreadDataList);
	}
	m_nLastIdleThreadTime = 0;
}

//c++层热更，只能完成更新配置文件 so等，所有需要c++热更的需要放在这里
void SProxy::do_cppHotFix()
{
	m_confMgr.Load();
	//重新加载动态库 
	//to do
}





//只能热更新c++层的数据，python层的热更交由python层自动检测
void SProxy::do_reload()
{
	m_pRollLog->normal ("sproxy:do_reload begin");	
	prepare_reload();
	
	//todo:需要考虑python层所有的业务都处理完成的情况
	while (true)
	{
		bool canReload = true;
		for (unsigned int i = 0 ;i < m_nThreadNum-1;++i)
		{
			if (m_vecProcess[i]->m_threadStatus != thread_status_reloading)
			{
				canReload = false;
				break;
			}
		} 
		if (canReload)
		{
			break;
		}
		usleep(100);
	}
	do_cppHotFix();
	reload_done();
	m_pRollLog->normal ("sproxy:do_reload succefully");
}

void SProxy::connectionLost(Connection* pConn)
{
	m_pRollLog->debug ("SProxy::connectionLost : fd=%d, ip=%s",
			pConn->fd(),
			(char*)(pConn->getIPStr().c_str())
			);
}



void SProxy::do_quit()
{
	m_pRollLog->normal ("SProxy::do_quit:enter");
	prepare_reload();
	m_nLastIdleThreadTime = 0;
	while (true)
	{
		bool canReload = true;
		for (unsigned int i = 0 ;i < m_nThreadNum-1;++i)
		{
			if (m_vecProcess[i]->m_threadStatus != thread_status_reloading)
			{
				canReload = false;
				break;
			}
		} 
		if (canReload)
		{
			break;
		}
		usleep(100);
	}
	m_pRollLog->normal ("SProxy::do_quit:call python begin");
	//通知python层保存数据
	Cpp2PythonContext context;
	context.puid = ReloadDataFlag_SAVEDATA;
	context.connection = NULL;
	context.type = Cpp2PythonData_Type_RELOAD;
	m_pPythonEngine->callPython_pythonHandler(context);
}



//!!!重要：此处跟datareceid 为同一线程，切忌不要做任何耗时的逻辑
void SProxy::timeoutHandller(time_t now)
{
	if (((int)now - m_nCheckTime) >= 120)
	{
		m_nCheckTime = now;
		m_pRollLog->normal("timeoutHandller:online player num:%d", m_userMgr.size());

        //增加统计
	    for (unsigned int i = 0 ;i < m_nThreadNum;++i)
	    {
		    DO_LOCK(m_vecThreadData[i].m_lockThreadDataList);	
		    int nSzie = m_vecThreadData[i].m_pThreadDataList->size();
			ThreadDataList*  pAddr = m_vecThreadData[i].m_pThreadDataList;
		    DO_UNLOCK(m_vecThreadData[i].m_lockThreadDataList);	
			m_pRollLog->normal("timeoutHandller:thread list size:%d,index:%d,addr:%x", nSzie,i,pAddr);
	    }
	}

    //这里增加容错处理：万一热更失败导致线程停住了，5秒超时把线程好恢复
	if (m_nLastIdleThreadTime > 0 && ((int)now - m_nLastIdleThreadTime) >= 5)
	{
		m_pRollLog->error("timeoutHandller:found thread idle timout,now resume the thread ");
		reload_done();
	}

    //just test
	//static int i = 0;
	
    //if (/*i < 1 &&*/ m_pPythonEngine != NULL)
	/*{
        Cpp2PythonContext context;
		context.puid = 7000;
		ProtocolMgr pack;
		pack.m_header.cmd = 10000;
		context.pack = &pack;
		//cout <<"timeoutHandller:"<<context.pack<<"point size:"<<sizeof(context.pack)<<",long:"<<sizeof(long)<<endl;
		m_pPythonEngine->callPython_pythonHandler(context);
		//++i;
	}*/


	//测试dbmgr代码by dingzw
	/*QueryParam newPara;
	newPara.tableName = "tbl_crazyzoouser_result_log";
	newPara.userIdFiledName = "uid";
	newPara.userid = 1000;
	newPara.keyFieldName = "index";
	newPara.key = 2;

	msgpack::sbuffer  sbuf;
	msgpack::packer<msgpack::sbuffer>   pker(&sbuf);
	// 序列化
	pker.pack_map(4);
	pker.pack(std::string("index"));
	pker.pack(3);
	pker.pack(std::string("uid"));
	pker.pack(1000);
	pker.pack(std::string("ratio"));
	pker.pack(2.15);
	pker.pack(string("msg"));
	pker.pack(string("hello world"));
	m_ar_dbMgr.set(newPara, string(sbuf.data(), sbuf.size()));


    sleep(0.5);
	DataVector res;
	m_ar_dbMgr.get(newPara,res);
	for (int i = 0 ; i < res.size();++i)
	{
	  msgpack::unpacked  unpack;	
	  msgpack::unpack(&unpack, res[i].data(), res[i].size());  
	  msgpack::object  obj1 = unpack.get();
	  std::cout << "i="<<i<<":"<<obj1 << std::endl;
	}*/
	
}


void SProxy::do_svr_request(Connection* pConn,const char* data,unsigned int nLength,const ProtocolMgr& packHead)
{
	m_pRollLog->debug("sproxy:do_svr_request:%d,command:%d", pConn->fd(),packHead.m_header.cmd);    
	unsigned int nThreadIndex = 0;
	if (packHead.m_header.cmd == SvrCmd::SetUserInfo)
	{ 
		GameUserInfo* pInfo = m_userMgr.getUserInfoByUid(packHead.m_header.ext);
		if (pInfo != NULL)
		{
			nThreadIndex = packHead.m_header.ext%(m_nThreadNum-1);
		}
	}

	ThreadData* dataTmp = new ThreadData(pConn,const_cast<char*>(data),nLength);
	dataTmp->set_type(ThreadData_SvrCmd);
	dataTmp->setUserId(packHead.m_header.ext);

	DO_LOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);	
	m_vecThreadData[nThreadIndex].m_pThreadDataList->push_back(dataTmp);
	DO_UNLOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);	
}

void SProxy::do_php_amdmin_opt(void* thread_opt_data, int target_puid, int over_time) 
{
}



void SProxy::dataReceived(Connection* pConn,const char* data,unsigned int nLength)
{
	/*******************************解码数据包*******************************/
	ProtocolMgr pack;
	try
	{
		pack.decode_header(data, nLength);
	}
	catch (std::string& e)
	{
		m_pRollLog->error("SProxy::dataReceived : string exception=%s", e.c_str());
		return;
	}
	catch (exception& e) 
	{
		m_pRollLog->error("SProxy::dataReceived : exception=%s" ,e.what());
		return;
	}
	catch (...)
	{
		m_pRollLog->error("SProxy::dataReceived : ... exception when decoding header");
		return;
	}
	
	try
	{
	/*******************************解码数据包*******************************/

	int iPUID = pack.m_header.ext;
	

	/*******************************服务器间命令*******************************/
	//来自网关
	//

	//m_pRollLog->debug("recv cmd=%d, uid:%d, nLength:%d-%d", pack.m_header.cmd, iPUID,nLength, pack.m_header.stx);
	if (pack.m_header.stx == 0x22)
	{
		ThreadData* dataTmp = NULL;
		unsigned int nThreadIndex = iPUID % (m_nThreadNum-1);
		switch(pack.m_header.cmd)
		{
			case protosvr::SVR_REGIST:
				responseRegisterCmd(pConn);
				break;

			case protosvr::SVR_USERSTATE:
				procUserStateChange(pConn, data, nLength);
				break;

			case protosvr::SVR_HEARTBEAT:
				//printf("HeartBeat\n");
				if(time(NULL) - m_nLastReportLoadTime > 60)
				{
					reportLoad(pConn);
					m_nLastReportLoadTime = time(NULL);
					responseRegisterCmd(pConn);
				}
				break;

			case protosvr::SVR_CONNECTIONMAKE:
				procConnMake(pConn, data, nLength);
				break;
			
			case protosvr::SVR_RELOADUSERDATA:
			case protosvr::SVR_ADDBYUSERCTRL:
			default:
				dataTmp = new ThreadData(pConn, const_cast<char*>(data), nLength);
				dataTmp->set_type(ThreadData_SvrCmd);
				dataTmp->setPUID(iPUID);
				
				//unsigned int nThreadIndex = iPUID % (m_nThreadNum-1);
				DO_LOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);
				m_vecThreadData[nThreadIndex].m_pThreadDataList->push_back(dataTmp);
				DO_UNLOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);

				//m_pRollLog->debug("SProxy::dataReceived : gate puid=%d SVR_RELOADUSERDATA", iPUID);
				//break;
				
			//default:
				//m_pRollLog->error("[%s:%d] sproxy::dataReceived unsupport cmd[%d]", __FILE__, __LINE__, pack.m_header.cmd);
				break;
		}
		//	enum SvrCommand 
		//	{
		//		connectionMade = 3,//玩家上线
		//		connectionLost = 4,//玩家下线
		//		hello = 5
		//	};
	    //	//目前只用于当server 重启时,pipersvr通知当前在线玩家重新加载玩家数据
		//	if (pack.m_header.cmd == connectionMade)
		//	{
		//		ThreadData* dataTmp = new ThreadData(pConn, const_cast<char*>(data), nLength);
		//		dataTmp->set_type(ThreadData_ONLINE);
		//		dataTmp->setPUID(iPUID);
		//	
		//		unsigned int nThreadIndex = iPUID % (m_nThreadNum-1);
		//		DO_LOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);
		//		m_vecThreadData[nThreadIndex].m_pThreadDataList->push_back(dataTmp);
		//		DO_UNLOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);

		//		m_pRollLog->debug("SProxy::dataReceived : gate puid=%d connectionMade", iPUID);
		//	}
		//	/*
		//	 * 玩家下线仅仅是网络连接断开，需要等业务处理完之后再实际处理下线。
		//	 */
		//	else if (pack.m_header.cmd == connectionLost)
		//	{		
		//		// 业务线程回收玩家对象及处理下线
		//		ThreadData* dataTmp = new ThreadData(pConn, NULL, 0);
		//		dataTmp->setPUID(iPUID);
		//		dataTmp->set_type(ThreadData_OFFLINE);
		//	
		//		unsigned int nThreadIndex = iPUID % (m_nThreadNum-1);
		//		DO_LOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);
		//		m_vecThreadData[nThreadIndex].m_pThreadDataList->push_back(dataTmp);
		//		DO_UNLOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);
		//		string userip = common_utils::ipv42s(pack.m_header.ext2).c_str();
		//		m_pRollLog->debug("SProxy::dataReceived : gate puid=%d,ip=%s connectionLost", iPUID,userip.c_str());
		//	}
		//	//cmd hello:get svrid
		//	else if (pack.m_header.cmd == hello)
		//	{
		//		processSvrCmdHello(data,nLength);


	    //        //test by dingzw
		//		/*Cpp2PythonContext context;
		//		context.puid = iPUID;
		//		context.userid = iPUID;
		//		context.connection = pConn;
		//		context.pData = (char*)(data+22);
		//		context.dataLen = nLength-22;
		//		context.pack = &pack;
		//		context.type = Cpp2PythonData_Type_CMD;
		//		m_pPythonEngine->callPython_pythonHandler(context);*/

		//		
		//	}
		//	else if (pack.m_header.cmd != hello && pack.m_header.cmd != Cmd::SetRedPacketState)
		//	{
		//	    do_svr_request(pConn, data, nLength, pack);
		//	}
		//	return;
			return;
		}
		/*******************************将命令转发到业务线程*******************************/
		this->push2Processor(iPUID, pConn, data, nLength);
	}
	catch (std::string& e)
	{
		m_pRollLog->error("SProxy::dataReceived : string exception=%s", e.c_str());
		return;
	}
	catch (exception& e) 
	{
		m_pRollLog->error("SProxy::dataReceived : exception=%s" ,e.what());
		return;
	}
	catch (...)
	{
		m_pRollLog->error("SProxy::dataReceived : ... exception when decoding header");
		return;
	}
}


void SProxy::push2Processor(int iProcessorKey, Connection* pConn, const char* data, unsigned int nLength)
{
    //防止线程未启动时造成的coredump(合服启动时遇到)
	//m_pRollLog->debug("SProxy::push2Processor thread size:%d", m_vecThreadData.size());
	if ( m_vecThreadData.size() == 0 ) 
	{
	    return;
	}	
	ThreadData* dataTmp = new ThreadData(pConn, const_cast<char*>(data), nLength);
	dataTmp->setPUID(iProcessorKey);

	//根据Key哈希到Processor
	unsigned int nThreadIndex = iProcessorKey % (m_nThreadNum-1);

	DO_LOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);	
	m_vecThreadData[nThreadIndex].m_pThreadDataList->push_back(dataTmp);
	DO_UNLOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);	
}



void SProxy::pushResponse2Processor(const int puidTarget,  Connection* pConn, const char* data, unsigned int nLength)
{
	if ( m_vecThreadData.size() == 0 ) 
	{
        m_pRollLog->error("SProxy::pushResponse2Processor::m_vecThreadData is 0");
		return;
	}	
	if (m_nThreadNum-1 >= m_vecThreadData.size()) 
	{
        m_pRollLog->error("SProxy::pushResponse2Processor::m_nThreadNum-1 >= m_vecThreadData.size(),m_nThreadNum-1:%d,m_vecThreadData.size:%d", \
			                                   m_nThreadNum-1,m_vecThreadData.size());
		return;
	}
	ThreadData* dataTmp = new ThreadData(pConn, const_cast<char*>(data), nLength);
	dataTmp->set_type(ThreadData_RESONSE);
	dataTmp->setPUID(puidTarget);

	//根据Key哈希到Processor
	unsigned int nThreadIndex = m_nThreadNum-1;

	DO_LOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);	
	m_vecThreadData[nThreadIndex].m_pThreadDataList->push_back(dataTmp);
	DO_UNLOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);	
}



/*
void SProxy::monitorProcessor(void* proxy)
{
	SProxy* sproxy = static_cast<SProxy*>(proxy);
	for ( int ii = 0; ii < sproxy->m_nThreadNum; ii++ )
	{
	    ThreadData* dataTmp = new ThreadData(NULL, NULL, 0 );
    	dataTmp->set_type(ThreadData_Process_Monitor);

	    DO_LOCK(sproxy->m_vecThreadData[ii].m_lockThreadDataList);	
	    sproxy->m_vecThreadData[ii].m_pThreadDataList->push_back(dataTmp);
	    DO_UNLOCK(sproxy->m_vecThreadData[ii].m_lockThreadDataList);	
	}
}*/

void SProxy::pushTimerEvent(const TimerCallBackInfo& info)
{
	 //防止线程未启动时造成的coredump(合服启动时遇到)
	if ( m_vecThreadData.size() == 0 ) 
	{
		 return;     
	}

	ThreadData* dataTmp = new ThreadData(NULL, NULL, 0);
	dataTmp->set_type(ThreadData_Process_TimerHandller);
	dataTmp->set_CallBackInfo(info);
	int nIndex = 0;
	if (info.m_nTid >= 0 
		&& info.m_nTid < m_nThreadNum)
	{
	    nIndex = info.m_nTid;
	}
	DO_LOCK(m_vecThreadData[nIndex].m_lockThreadDataList);	
	m_vecThreadData[nIndex].m_pThreadDataList->push_back(dataTmp);
	DO_UNLOCK(m_vecThreadData[nIndex].m_lockThreadDataList);    
}

void SProxy::processSvrCmdHello(const char* data, const int nLength)
{
  	try
  	{
        ProtocolMgr pack;
        pack.decode(data, nLength);
        	 
        msgpack::object obj = pack.m_pUnpackBody->get();
        std::ostringstream  os("");
        os<< obj;
        //m_pRollLog->debug ("SProxy::processSvrCmdHello::processSvrCmdHello body:%s", os.str().c_str());
		std::map< std::string , std::string > mapPacket; 
		obj.convert(&mapPacket);
		//参数检查
		if (mapPacket.find("ADDR") == mapPacket.end())
		{
			m_pRollLog->error("SProxy::processSvrCmdHello lost ADDR field");
			return;
		}
		m_strSvrId = mapPacket["ADDR"];
		m_gstypes = mapPacket["T"];
        //m_pRollLog->debug ("SProxy::processSvrCmdHello,set svrid:%s,gstypes:%s",m_strSvrId.c_str(),m_gstypes.c_str());   
		if (!m_strSvrId.empty())
		{
		  //  m_pIdlProxy->setSvrId(m_strSvrId);
		}
	}
	catch (msgpack::type_error& e)
	{
		m_pRollLog->error("SProxy::processSvrCmdHello:type_error excpt:%d",e.what());
	}
	catch (std::string& e)
	{
		m_pRollLog->error("SProxy::processSvrCmdHello: string  excpt:%s",e.c_str());
	}
	catch (exception& e) 
	{
		m_pRollLog->error("SProxy::processSvrCmdHello : exception=%s" ,e.what());
		return;
	}
	catch (...)
	{
		m_pRollLog->error("SProxy::processSvrCmdHello:unknowed excpt:%d");
	}
}



void  SProxy::init_admin()
{
	ServerAdmin& as = getServerAdmin();

	AdminCmdInfo info;
	info.func_para = this;
	info.desc = "usage:test_admin para1 para2";
	info.func = admin::admin_test;
	as.addCommand("test_admin", info);

	AdminCmdInfo infoReload;
	infoReload.func_para = this;
	infoReload.desc = "usage:reload";
	infoReload.func = admin::reload_conf;
	as.addCommand("reload", infoReload);

	AdminCmdInfo infoStats;
	infoStats.func_para = this;
	infoStats.desc = "usage:stats";
	infoStats.func = admin::stats;
	as.addCommand("stats", infoStats);
}

void SProxy::responseRegisterCmd(Connection *pConn)
{

	ProtocolMgr packSent;
	packSent.m_header.stx = 0x22;
	packSent.m_header.cmd = protosvr::SVR_REGIST;

	protosvr::SvrRegistBodyRsp svrRegRsp;
	svrRegRsp.RES = 0;


    const std::string &msgList = m_confMgr["zeus\\svrInfo\\msgList"];
    int nOpen = base::s2i(m_confMgr["zeus\\svrInfo\\open"]);
    std::vector< std::string >  vecOut;
    common_utils::split_string(msgList, vecOut, ",");
    for(int i = 0; i < vecOut.size(); i++)
    {
        svrRegRsp.MSG_LIST.push_back(base::s2i(vecOut[i]));
    }
    if(nOpen != 1) nOpen = 0;
	svrRegRsp.OPEN = nOpen;
    svrRegRsp.MAX_LOAD = base::s2i(m_confMgr["zeus\\svrInfo\\maxLoad"]);
	packSent.m_pEncoder->pack(svrRegRsp);

	char buf[2048]={'\0'};
	int nLen = 2048;
	packSent.encode(buf,nLen);
	pConn->sendMessage(buf,nLen);
}

void SProxy::procUserStateChange(Connection *pConn, const char *data, int len)
{
	try
	{
		ProtocolMgr pack;

		pack.decode(data, len, ProtocolMgr::client);

		msgpack::object obj = pack.m_pUnpackBody->get();
		protosvr::SvrReportUserStateReq req;
		obj.convert(&req);

		if(req.STATE == 1)
		{
			ThreadData* dataTmp = new ThreadData(pConn, const_cast<char*>(data), len);
			dataTmp->set_type(ThreadData_ONLINE);
			dataTmp->setPUID(req.UID);

			unsigned int nThreadIndex = req.UID % (m_nThreadNum-1);
			DO_LOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);
			m_vecThreadData[nThreadIndex].m_pThreadDataList->push_back(dataTmp);
			DO_UNLOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);

			m_pRollLog->debug("SProxy::dataReceived : gate puid=%d connectionMade", req.UID);
		}
		else if(req.STATE == 2)
		{
			ThreadData* dataTmp = new ThreadData(pConn, NULL, 0);
			dataTmp->setPUID(req.UID);
			dataTmp->set_type(ThreadData_OFFLINE);

			unsigned int nThreadIndex = req.UID % (m_nThreadNum-1);
			DO_LOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);
			m_vecThreadData[nThreadIndex].m_pThreadDataList->push_back(dataTmp);
			DO_UNLOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);
			string userip = common_utils::ipv42s(pack.m_header.ext2).c_str();
			m_pRollLog->debug("SProxy::dataReceived : gate puid=%d,ip=%s connectionLost", req.UID,userip.c_str());
		}
	}
	catch(...)
	{
	}
}

void SProxy::procConnMake(Connection *pConn, const char *data, int len)
{
	try
	{
		ProtocolMgr pack;

		pack.decode(data, len, ProtocolMgr::client);

		msgpack::object obj = pack.m_pUnpackBody->get();
		protosvr::SvrConnectionMake req;
		obj.convert(&req);

		std::ostringstream  os("");
        os<< obj;
        m_pRollLog->debug("SProxy::procConnMake cmd:%d,body:%s",pack.m_header.cmd, os.str().c_str());

		for(int i = 0; i < req.USERLIST.size(); i++)
		{
			int nUid = req.USERLIST[i];
			if(nUid <= 0)
			{
				continue;
			}
			ThreadData* dataTmp = new ThreadData(pConn, const_cast<char*>(data), len);
			dataTmp->set_type(ThreadData_ONLINE);
			dataTmp->setPUID(nUid);

			unsigned int nThreadIndex = nUid % (m_nThreadNum-1);
			DO_LOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);
			m_vecThreadData[nThreadIndex].m_pThreadDataList->push_back(dataTmp);
			DO_UNLOCK(m_vecThreadData[nThreadIndex].m_lockThreadDataList);

			//m_pRollLog->debug("SProxy::dataReceived : gate puid=%d connectionMade", nUid);
		}

	}
	catch(...)
	{
		m_pRollLog->error("SProxy::procConnMake : exp err!");
	}
}

/*
//这个方法由定时器线程中调用
void SProxy::onTimeout(void* proxy)
{
	SProxy* sproxy = static_cast<SProxy*>(proxy);
    //定时器线程，直接调进python里面，python耗时超时放这个线程	
    Cpp2PythonContext context;
    context.puid = 0;
    context.userid = 0;
    context.connection = NULL;	
    context.type = Cpp2PythonData_Type_TIMERHANDLER;  
    sproxy->m_pPythonEngine->callPython_pythonHandler(context);
*/

void SProxy::reportLoad(Connection* pConn)
{
	protosvr::SvrUpdateLoadReq svrLoad;
	svrLoad.SVRID = m_nSvrId;
	svrLoad.LOAD = m_userMgr.size();
	ProtocolMgr protoMgr;
	protoMgr.m_header.stx = 0x22;
    protoMgr.m_header.ext = 2;
	protoMgr.m_header.cmd = protosvr::SVR_LOAD;
    protoMgr.m_pEncoder->pack(svrLoad);
    char buf[512]={'\0'};
	int nLen = 512;
	protoMgr.encode(buf,nLen,ProtocolMgr::server);
	pConn->sendMessage(buf,nLen);
	m_pRollLog->debug("SProxy::reportLoad LOAD:%d", svrLoad.LOAD);
}
