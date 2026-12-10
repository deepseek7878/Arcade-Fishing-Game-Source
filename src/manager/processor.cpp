#include "sproxy.h"
#include "base/utils.h"
#include "processor.h"
#include "cmdhandler.h"
#include "common_utils.h"
#include "timerhandller.h"
#include "proto_base.h"
#include <sys/syscall.h>


using namespace base;
using namespace std;
using namespace common_utils;

Processor::Processor(SProxy* proxy,int index)
{
	m_nIndex = index;
	m_pProxy = proxy;
	m_pConf  = &(proxy->getCfg());
	m_pLog    = proxy->getAsyncLog();
	//m_pMonLog = proxy->getMonLog();

	m_threadStatus = thread_status_working;
	m_bSupportPython = m_pProxy->m_bSupportPython;
	m_eThread_type = thread_type_normal;
	m_nOpenTime = time(NULL);
}


Processor::~Processor()
{
}


void Processor::init(Thread_Type type) throw(runtime_error)
{
    m_eThread_type = type;
	Protocol::protocolRegist( this );
	m_pLog->normal("Processor::init : tid=%d,type:%d, thread id:%lu", m_nIndex,type, syscall(__NR_gettid));
	struct timeval tv;
	gettimeofday(&tv,NULL);
	m_lLastDoTimeOut = tv.tv_sec*1000 + tv.tv_usec/1000 + 5000; //+5秒是因为线程启动了，主线程的一些变量还未初始化，给点时间
}



void Processor::process(ThreadData* tData)
{
	try 
	{
		if (NULL == tData)
		{
			m_pLog->error("Processor::process :NULL data");
			return ;
		}

		/*********************载入新配置*********************/
		if (m_threadStatus == thread_status_reloading)
		{
			if (tData->get_type() == ThreadData_Reload_done)
			{
				m_pLog->normal("Processor::process:tid:%d reload done",m_nIndex);
				m_threadStatus = thread_status_working; 
			}
			delete tData;
			return ;
		}
		/*********************载入新配置*********************/

		/*********************定时写日志*********************/
		if (tData->get_type() == ThreadData_Process_Monitor)
		{
			//m_pProxy->m_pDayLog[THREAD_MONITOR]->trace_debug("threadindex:%d,status:%d", m_nIndex, m_threadStatus);
            //test dingzw
            	//回调python层通知上线
	/*Cpp2PythonContext context;
	context.puid = 1000;
	context.userid = 1000;
	context.connection = NULL;
	context.type = Cpp2PythonData_Type_EVENT_LOGIN;
	m_pProxy->m_pPythonEngine->callPython_pythonHandler(context);*/

			//m_pLog->debug("Processor::process : Cpp2PythonData_Type_EVENT_TIMEOUT");
           /* Cpp2PythonContext context;
            context.puid = 0;
            context.userid = 0;
            context.connection = NULL;
            context.type = Cpp2PythonData_Type_EVENT_TIMEOUT;
            m_pProxy->m_pPythonEngine->callPython_pythonHandler(context);*/

            delete tData;
			return;
		}

		/*********************特殊命令*********************/
		//热更新请求	
		if (tData->get_type() == ThreadData_Reload_request)
		{
			m_pLog->normal("Processor::process:tid:%d reload begin",m_nIndex);
			m_threadStatus = thread_status_reloading; 
			delete tData;

			//通知python层热更
			Cpp2PythonContext context;
			context.puid = ReloadDataFlag_IDLETHREAD;
		    context.connection = NULL;
		    context.type = Cpp2PythonData_Type_RELOAD;
		    m_pProxy->m_pPythonEngine->callPython_pythonHandler(context);
			return ;
		}

		if (tData->get_type() == ThreadData_Process_TimerHandller)
		{
			try
			{
				TimerCallBackInfo& info = tData->get_CallBackInfo();
			    // m_pProxy->getMonTimerHandllerLog()->trace_normal( "%x|execute in thread |tid:%d",info.m_pEvent.get(),info.m_nTid);
			    info.cbFunc(info.data);
			    if (info.freeFunc)
			    {
			        info.freeFunc(info.data);
			    }
			}
			catch (...)
			{

			}
			delete tData;
			return ; 
		}

		//响应包只在响应线程处理，其他为非法
		if (tData->get_type() == ThreadData_RESONSE)
		{
		    if (m_eThread_type != thread_type_response)
		    {
                m_pLog->error("Processor::process:invalid thread for process response data,tid:%d,puid:%d,len:%d",m_nIndex,tData->getPUID(),tData->len());		    
			    delete tData;
			    return;
		    } 
            //m_pLog->debug("Processor::process: response data,for puid:%d,len:%d, thread id:%lu",tData->getPUID(),tData->len(), pthread_self());
            sendResponse(tData->conn(),tData->data(),tData->len());
			delete tData;
			return;
		}

		
		
		//非响应线程处理一般的逻辑业务
		GameUserInfo* pGameUserInfo = NULL;
		//目前只用于当server 重启时,pipersvr通知当前在线玩家重新加载玩家数据
		if (tData->get_type() == ThreadData_ONLINE)
		{
			//m_pLog->debug ("Processor::process:reload puid:%d for server down", tData->getPUID());
			pGameUserInfo = m_pProxy->m_userMgr.getUserInfoByUid(tData->getPUID());
			//玩家未载入
			if (NULL == pGameUserInfo)
			{
				m_pLog->debug ("Processor::process:ThreadData_ONLINE: puid=%d reload because of servr down", tData->getPUID());
				
				pGameUserInfo = m_pProxy->m_userMgr.newGameUser(tData->getPUID());
                pGameUserInfo->userid = tData->getPUID();
                pGameUserInfo->timestamp = time(NULL);
				if (NULL == pGameUserInfo)
				{
					m_pLog->error("Processor::process:ThreadData_ONLINE can't load puid=%d, too many users", tData->getPUID());
					delete tData;
					return ;
				}
            }
            try 
            {
				ProtocolMgr proMgr(false);
				proMgr.decode_header(tData->data(),tData->len());

                pGameUserInfo->pCon = tData->conn();
                pGameUserInfo->fd = tData->conn()->fd();
               // GameUserInfo userInfo;
               // userInfo.pCon = tData->conn();
               // userInfo.userid = pGameUserInfo->pGameuser->get_userid();
               // userInfo.fd   =  tData->conn()->fd();

                m_pProxy->m_userMgr.linkGameUser(pGameUserInfo);

                string userip = ipv42s(proMgr.m_header.ext2).c_str();
                pGameUserInfo->pGameuser->user_login(tData->getPUID(),userip, tData->conn());

                m_pLog->debug ("Processor::process:ThreadData_ONLINE:load UID=%d :,puid:%d,from ip:%s",pGameUserInfo->pGameuser->get_userid(),tData->getPUID() ,userip.c_str());
            } 
            catch (std::exception& e) 
            {
                /*
                 * 各业务下线处理
                 */
                pGameUserInfo->pGameuser->user_offline();

                m_pProxy->m_userMgr.delGameUser(pGameUserInfo);

                m_pLog->error("Processor::process:ThreadData_ONLINE puid=%d load error=%s", tData->getPUID(), e.what());
                delete tData;
                return ;
            }
            catch (...)
            {
                /*
                 * 各业务下线处理
                 */
                pGameUserInfo->pGameuser->user_offline();

                m_pProxy->m_userMgr.delGameUser(pGameUserInfo);

                m_pLog->error("Processor::process:ThreadData_ONLINE puid=%d load error=%s", tData->getPUID(), "...");
                delete tData;
                return ;
            }
            delete tData;
			return ;
		}
		else if (tData->get_type() == ThreadData_OFFLINE)
		{
            
			m_pLog->debug ("Processor::process:offline puid : %d", tData->getPUID());
			GameUserInfo* pInfo = m_pProxy->m_userMgr.getUserInfoByUid(tData->getPUID());
			if (pInfo != NULL)
			{
				/*
				 * 各业务下线处理
				 */
				pInfo->pGameuser->user_offline();

				/*
				 * 删除映射
				 * 
				 * 回收玩家对象
				 */
				m_pProxy->m_userMgr.delUserInfoByUid(tData->getPUID());
			}
			delete tData;
			return ;
		}
		//from Php Admin
		else if (tData->get_type() == ThreadData_PHP_ADMIN)
		{
			m_pLog->debug ("receive Php_Admin Cmd");
			delete tData;
			return ; 
		}

		/*********************特殊命令*********************/

		/*********************无缝载入玩家数据*********************/
		/*
		 * 网关已验证玩家，命令过来之后玩家可能还未载入，如果已注册但未载入，需要载入该玩家之后，继续处理命令
		 */
		//玩家已注册，需要载入玩家的存档
		if (tData->get_type() != ThreadData_SvrCmd )
		{
			pGameUserInfo = m_pProxy->m_userMgr.getUserInfoByUid(tData->getPUID());
			//玩家未载入
			ProtocolMgr proMgr(false);
			proMgr.decode_header(tData->data(),tData->len());
			if (NULL == pGameUserInfo)
			{
				m_pLog->debug ("Processor::process : puid=%d doesn't load", tData->getPUID());
				GameUserInfo userInfo;
				pGameUserInfo = m_pProxy->m_userMgr.newGameUser(tData->getPUID());
                pGameUserInfo->userid = tData->getPUID();
                pGameUserInfo->timestamp = time(NULL);
				if (NULL == pGameUserInfo)
				{
					m_pLog->error("Processor::process : can't load puid=%d, too many users", tData->getPUID());
					delete tData;
					return ;
				}
				
				try 
				{
					
					string userip = ipv42s(proMgr.m_header.ext2).c_str();
					m_pLog->debug ("Processor::process:load UID=%d :,puid:%d,from ip:%s",pGameUserInfo->pGameuser->get_userid(),tData->getPUID() ,userip.c_str());
                    pGameUserInfo->pCon = tData->conn();
                    pGameUserInfo->fd = tData->conn()->fd();

					if ( proMgr.m_header.stx != 0x22 )
					{
    					m_pProxy->m_userMgr.linkGameUser(pGameUserInfo);
					}

					pGameUserInfo->pGameuser->user_login(tData->getPUID(), userip,tData->conn());
				} 
				catch (std::exception& e) 
				{
					/*
					 * 各业务下线处理
					 */
					pGameUserInfo->pGameuser->user_offline();		
					m_pProxy->m_userMgr.delGameUser(pGameUserInfo);				
					m_pLog->debug ("Processor::process : puid=%d load error=%s", tData->getPUID(), e.what());
					delete tData;
					return ;
				}
				catch (...)
				{
					/*
					 * 各业务下线处理
					 */
					pGameUserInfo->pGameuser->user_offline();
					m_pProxy->m_userMgr.delGameUser(pGameUserInfo);
					m_pLog->debug ("Processor::process : puid=%d load error=%s", tData->getPUID(), "...");
					delete tData;
					return ;
				}
			}
			else
			{
				//m_pLog->debug ("Processor::process : puid=%d has been loaded", tData->getPUID());
			}
		}
		//玩家未注册则忽略
		else
		{
			m_pLog->debug ("Processor::process : puid=%d unregistered.type:%d", tData->getPUID(), tData->get_type());
		}
		/*********************无缝载入玩家数据*********************/
		//struct timezone tz;
		//struct timeval tv_start;
		//struct timeval tv_decode;
		//struct timeval tv_end;
		//gettimeofday(&tv_start,&tz);

		/*********************处理命令*********************/
		ProtocolMgr proMgr(false);
		proMgr.decode_header(tData->data(),tData->len());

		//gettimeofday(&tv_decode,&tz);

		int nCmd = proMgr.m_header.cmd;
		int seq = proMgr.m_header.seqno;
		Cmd* cmdProcessor =  NULL;

		//from svr 
		if (tData->get_type() == ThreadData_SvrCmd)
		{
		    //cmdProcessor = this->getSvrCmd(nCmd);
			//m_pLog->error("Processor::process : puid=%d cmd=%d,not process svrcmd", tData->getPUID(), nCmd);
			proMgr.decode_header(tData->data(),tData->len(),ProtocolMgr::client); //服务器间协议,包头不一样
			m_pLog->debug("Processor::process : puid=%d cmd=%d, recv svrcmd", tData->getPUID(), nCmd);
		}
		else
		{
			if (Cmd::Hello == nCmd)
			{
				m_pLog->debug ("receive hello cmd ");
				delete tData;
				return ;
			}
			
			//m_pLog->debug ("Processor::process : puid=%d cmd=%d", tData->getPUID(), nCmd);

			cmdProcessor = this->getCmd(nCmd);
		}
		/*********************处理命令*********************/
		if (cmdProcessor == NULL)
		{
            //call python 业务侧
			if (m_bSupportPython)
			{
			    //m_pProxy->m_pPythonEngine->callPython_cmdHandler(nCmd);  

			   	Cpp2PythonContext context;
				context.puid = tData->getPUID();
				context.userid = tData->getPUID();
				context.connection = tData->conn();
				//context.pData = tData->data(),
				//context.dataLen = tData->len();
				
				context.pack = &proMgr;
				if(tData->get_type() == ThreadData_SvrCmd)
				{
					//服务器间协议，设置type = SVR_CMD
					context.type = Cpp2PythonData_Type_SVR_CMD;
					context.pData = tData->data() + S2C_PROTO_HEAD_LEN;
					context.dataLen =  tData->len() - S2C_PROTO_HEAD_LEN;
				}
				else
				{
					context.pData = tData->data() + C2S_PROTO_HEAD_LEN;
					context.dataLen =  tData->len() - C2S_PROTO_HEAD_LEN;
				}
				m_pProxy->m_pPythonEngine->callPython_pythonHandler(context);
			}
			else
			{
			    m_pLog->error("receive invalid command that getCmd return NULL:%d", nCmd);   
			}
            delete tData;
            return ;
        }
        Context contex;
        contex.connection = tData->conn();
        contex.pack = &proMgr;
        contex.process = this;
        contex.userid = pGameUserInfo != NULL ? pGameUserInfo->pGameuser->get_userid() : 0;
        contex.puid = tData->getPUID();
        contex.pGameUserInfo = pGameUserInfo;
        //m_pLog->debug ("Processor::process : puid=%d begin to handle cmd=%d", tData->getPUID(), nCmd);
        cmdProcessor->handle(&contex);
        delete tData;
	}
	catch (CmdException& ex)
	{
		m_pLog->error("Processor::process : cmd exception=%s", ex.what());
		delete tData;
	}
	catch (std::string& ex)
	{
		m_pLog->error("Processor::process : string exception=%s", ex.c_str());
		delete tData;
	}
	catch (...)
	{
		m_pLog->error("Processor::process : ... exception");
		delete tData;
	}
}



Cmd* Processor::getCmd(int cmd)
{
	if (m_mapCmds.find(cmd) != m_mapCmds.end())
	{
		return m_mapCmds[cmd];
	}
	return NULL;
}

void Processor::heartBeat()
{
	time_t tNow = time(NULL);
	if (tNow - m_tLastSync > 300)
	{

	}
}

void* Processor::handle()
{
	//cout << "handle:" << m_nIndex << endl;
	for(;;)
	{		
		//this->heartBeat(); 
		try
		{
			//业务线程固定在0号位置,热更过程中不处理业务
			if(m_nIndex == 0 && m_threadStatus != thread_status_reloading) 
			{

				//struct timeval tv;
				//gettimeofday(&tv,NULL);
				//long lCurTime = tv.tv_sec*1000 + tv.tv_usec/1000;
				//if(lCurTime - m_lLastDoTimeOut >= 200) //200毫秒间隔
				//{
				int nNowTime = time(NULL);
				if ((nNowTime - m_nOpenTime) >= 3)
				{
					//m_pLog->debug("Processor::handle time out begining(opentime:%d, nowtime:%d)", m_nOpenTime,nNowTime);
					Cpp2PythonContext context;
					context.puid = 0;
					context.userid = 0;
					context.connection = NULL;
					context.type = Cpp2PythonData_Type_EVENT_TIMEOUT;
					m_pProxy->m_pPythonEngine->callPython_pythonHandler(context);
				}
				//m_lLastDoTimeOut = lCurTime;
				//}
			}
			
			ThreadDataList threadDataList;
			ThreadMsgQueue& threadMsgQueue = (m_pProxy->threadData())[m_nIndex];
			DO_LOCK(threadMsgQueue.m_lockThreadDataList);
			if (NULL == threadMsgQueue.m_pThreadDataList || threadMsgQueue.m_pThreadDataList->empty()) 
			{
				DO_UNLOCK(threadMsgQueue.m_lockThreadDataList);
				usleep(100000);
				continue;
				
			}
			else
			{
				threadMsgQueue.m_pThreadDataList->swap(threadDataList);
				threadMsgQueue.m_pThreadDataList->clear();
				DO_UNLOCK(threadMsgQueue.m_lockThreadDataList);
			}

			for (std::list<ThreadData*>::iterator it = threadDataList.begin(); it != threadDataList.end(); it++)
			{
            	//struct timezone tz1;
            	//struct timeval tv;
            	//gettimeofday(&tv,&tz1);
			    //int puid = (*it)->getPUID();
            	//m_pLog->debug ("puid: %d,process:before process::handle, time:%d:%d begin", puid, tv.tv_sec ,tv.tv_usec);
				this->process(*it);
            	//gettimeofday(&tv,&tz1);
            	//m_pLog->debug ("puid: %d,process:after process::handle, time:%d:%d end", puid, tv.tv_sec ,tv.tv_usec);
			}
			threadDataList.clear();
		}
		catch (const std::runtime_error &ex) 
		{
			cout<<m_nIndex<<"Processor::handle : caught runtime_error exception : " << ex.what() << endl;		
		}
		catch (base::SocketException &ex)
		{
			cerr <<base::now("%Y-%m-%d %H:%M:%S|") << "handle() catch SocketException:" << ex.what() << endl;
		}		
		catch (std::exception& ex) 
		{
			cerr<<base::now("%Y-%m-%d %H:%M:%S|") << "handle() caught  std exception:" << ex.what() << endl;
			//abort();
		} 
		catch (...)
		{			
			cout<<m_nIndex<<"Processor::handle : fatal error" << endl;
			//abort();
		}	
	}	
}


void Processor::sendResponse(Connection* pCon,const char* data,const int nLength)
{
	try
	{
		pCon->sendMessage(data,nLength);
	}
	catch (...)
	{
		m_pLog->error("Processor::sendResponse:sendResp unknowed excp");
	}
}

 
void Processor::regist( int cmd, Cmd* handler )
{
	m_mapCmds[cmd] = handler;
	return;
}

