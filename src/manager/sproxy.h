#ifndef    __SPROXY_H_
#define    __SPROXY_H_

#include "protocolmgr.h"	
#include "nskernel/server.h"
#include "base/logger.h"
#include "base/utils.h"
#include "base/configer.h"
#include "base/lock_common.h"
#include "ncl/conn_manager_factory.h"
#include "cmd.h"
#include "usermgr.h"
#include "checkwordmgr.h"
#include "dbmgr.h"
#include "daytrace.h"
#include "timerhandller.h"
#include "common_def.h"
#include "processor.h"
#include "common_struct.h"
#include "pythonengine.h"
#include <list>
#include "userservercache.h"
#include "async_log.h"


using namespace std;
using namespace base;

struct LogDataHeader
{
    int m_level;
    int m_type;
};

#define LOG_DATA_HEADER_LEN sizeof(LogDataHeader)


class ThreadData
{
	public:
		ThreadData(Connection* pConn,char* dataIn,int lenIn)
		{
			m_pData = NULL;
			m_pGUInfo = NULL;
			m_nLen = 0;
			if (m_pData == NULL)
			{
				if (dataIn != NULL && lenIn > 0)
				{
					m_pData = new char[lenIn];
					memcpy(m_pData,dataIn,lenIn);
					m_nLen = lenIn;
				}
			}

			m_pCon = pConn; 
			m_sType = ThreadData_Normal;
		}

		~ThreadData()
		{
			if (m_pData != NULL)
			{
				delete []m_pData;
				m_pData = NULL;
			}
		}

		void setUserId(int userId)
		{
			m_nUsrId = userId;
		}

		void setPUID(int iPUID)
		{
			m_iPUID = iPUID;
		}

        void setData(char *data)
        {
            m_pData = data;
        }

		int len()
		{
			return m_nLen;
		}

		char* data() const
		{
			return m_pData;
		}

		int userId() const
		{
			return m_nUsrId;
		}

		int getPUID() const
		{
			return m_iPUID;
		}

		Connection* conn()const
		{
			return m_pCon;
		}

		ThreadDataType get_type()
		{
			return m_sType;
		}

		void  set_type(ThreadDataType type)
		{
			m_sType = type;
		}

		void set_gu_info(GameUserInfo* info)
		{
			m_pGUInfo = info;
		}

		GameUserInfo* get_gu_info() 
		{
			return m_pGUInfo;
		}

		void set_CallBackInfo(const TimerCallBackInfo& info){m_sCbInfo = info;}
		TimerCallBackInfo& get_CallBackInfo()
		{
            return m_sCbInfo;
		}

	private:
		ThreadData();
		char* m_pData;
		int    m_nLen;
		int m_nUsrId;
		int m_iPUID;
		
		Connection* m_pCon;
		ThreadDataType m_sType;
		GameUserInfo* m_pGUInfo;
		TimerCallBackInfo  m_sCbInfo;
};

/*
 * 消息队列定义
 */
typedef std::list<ThreadData*>       ThreadDataList;

typedef struct ThreadMsgQueue
{
	ThreadDataList* m_pThreadDataList;
	LOCK            m_lockThreadDataList;

	ThreadMsgQueue()
	{
		m_pThreadDataList = NULL;
	}
}
ThreadMsgQueue;

typedef std::vector<ThreadMsgQueue>  ThreadDataVector;

/*
 * 业务线程
 */
typedef std::vector<Processor*>   ProcessorVector;


class SProxy : public Server
{
	public:
		SProxy();
		~SProxy();
		
	public:
		/* 覆盖父类Server虚函数 */
		virtual void init(const char *conf_file)throw(runtime_error);
		virtual void dataReceived(Connection* pConn,const char* data,unsigned int nLength);
		virtual void connectionMade(Connection* pConn);
		virtual void connectionLost(Connection* pConn);
		virtual void timeoutHandller(time_t now);
		//退出前的操作
		void do_quit();

		void do_reload();
		void prepare_reload();
		void reload_done();
		
		ThreadDataVector& threadData(){return m_vecThreadData;};
		base::FileConfig& getCfg(){return m_confMgr;};
        AsyncSysLogger *getAsyncLog() { return m_pRollLog; }
		// DayTrace* getMonTimerHandllerLog(){return m_pDayLog[TIMERHANDLLER_LOG];};
		void pushTimerEvent(const TimerCallBackInfo& info);
		void stats(std::ostream& os);
		//将数据放到response 队列
		void pushResponse2Processor(const int puidTarget,  Connection* pConn, const char* data, unsigned int nLength);
		void init_syslog(char *pLogPath, unsigned int nLogSize, unsigned int nLogNum, unsigned int nLogLevel);
		//nlogDefine:daylog的枚举，用于区分C++map对应的变量
		void init_daylog(int nlogDefine, char* pLogDir, char *pLogName, long lLogSize, unsigned int nLogLevel, int nLogTime);
		void init_sdk_daylog(int nlogDefine, char* pLogDir, char *pLogName, long lLogSize, unsigned int nLogLevel, int nLogTime);

	public:
		void responseRegisterCmd(Connection *pConn);
		void procUserStateChange(Connection *pConn, const char *data, int nLen);
		void procConnMake(Connection *pConn, const char *data, int len);

	private:
		
		void processSvrCmdHello(const char* data ,const int nLength);
		void do_svr_request(Connection* pConn,const char* data,unsigned int nLength,const ProtocolMgr& packHead);
		void do_php_amdmin_opt(void* thread_opt_data, int target_puid, int over_time);
		//c++层热更，只能完成更新配置文件 so等
		void  do_cppHotFix();
		
	private:
		

		void startProcessor();
		void start_childThread();
		void push2Processor(int iProcessorKey, Connection* pConn, const char* data, unsigned int nLength);

		//业务子线程
		static void* child_thread(void *arg);

		//用于存放业务子线程返回的响应数据，发送数据 让主线程做
		ThreadDataList  m_lstResData;


		void init_admin();

		/***********************************
		 * 函数功能:创建并初始化DayLog对象
		 * 函数返回：空
		 ***********************************/
		void init_daylog();
		void init_sdkdaylog();
		//static void monitorProcessor(void* proxy);
		//static void onTimeout(void *proxy);
		void reportLoad(Connection* pConn);
		
	private:
		base::Logger* m_pSyncLogger;
        AsyncSysLogger *m_pRollLog;
		std::string  m_strConfigFile; 
		//线程id
		unsigned int m_nThreadIndex;
		unsigned int m_nThreadNum;

		ThreadDataVector m_vecThreadData;
		std::string m_strSvrId;
		std::string m_gstypes;
		int m_nLastReportLoadTime; //上次上报负载时间

	public:
		FileConfig  m_confMgr;
		UserMgr  m_userMgr;
		// DayTrace *m_pDayLog[MAXLOGFILE];
		// DayTrace *m_pSdkDayLog[MAXLOGFILE];

//        AsyncDayLogger m_dayLogMgr;
        AsyncDayLogger m_sdkLogMgr;

		ProcessorVector m_vecProcess;
		DBMgr  m_ar_dbMgr; //MySQL 存档数据库
		PythonEngine* m_pPythonEngine;
		bool m_bSupportPython;
		//玩家id 服务id 映射，默认服务id等信息
		UserServerCache* m_pUserSvrCache;
		int m_nSvrId; //游戏服id
		int m_nIsDefaultSvr; //是否默认的游戏服，全服只有一个默认游戏服，一般是第一个 0否 1是
		int m_nCheckTime; //检测的人数的时间
		int m_nLastIdleThreadTime;  //上次停止业务线程的时间
		

};

#endif

