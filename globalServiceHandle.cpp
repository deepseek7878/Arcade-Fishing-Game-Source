#include "globalServiceHandle.h"
#include <iostream>
#include "global_server.h"
#include "http_req.h"
#include "global_player.h"

using namespace std;
using namespace  ::gs2global;
using namespace base;

GlobalServiceHandler::GlobalServiceHandler(GlobalServer* svr)
{
    m_pSvr =  svr;
    m_pRollLog = svr->m_pRollLog;
    m_pDbMgr   = svr->m_pDbMgr;
    m_pConf    = &(svr->m_confMgr);            
} 
GlobalServiceHandler::~GlobalServiceHandler(void)
{

}




int32_t GlobalServiceHandler::getNickCnt(const std::string& strNick)
{
    m_pRollLog->debug("GlobalServiceHandler::getNickCnt begining(strNick:%s)", strNick.c_str());
    //GameUserInfo* pGameUserInfo;
    try
    {
        int res = 0;
        //pGameUserInfo = this->_checkUserVaild(nUid, res);
        return res;
    }
    catch(...)
    {
        m_pRollLog->error("GlobalServiceHandler::getNickCnt unknow exception");
        return 0;
    }
}

int32_t GlobalServiceHandler::getIdCntBindPhone(const std::string& strPhone)
{
    m_pRollLog->debug("GlobalServiceHandler::getIdCntBindPhone begining(strPhone:%s)", strPhone.c_str());
    //GameUserInfo* pGameUserInfo;
    try
    {
        int res = 0;
        //pGameUserInfo = this->_checkUserVaild(nUid, res);
        return res;
    }
    catch(...)
    {
        m_pRollLog->error("GlobalServiceHandler::getIdCntBindPhone unknow exception");
        return 0;
    }
}

int32_t GlobalServiceHandler::getIdCntBindOpenid(const std::string& strOpenid)
{
    m_pRollLog->debug("GlobalServiceHandler::getIdCntBindOpenid begining(strOpenid:%s)", strOpenid.c_str());
    //GameUserInfo* pGameUserInfo;
    try
    {
        int res = m_pSvr->m_pGlobalPlayer->getIdCntBindOpenid(strOpenid);
        //pGameUserInfo = this->_checkUserVaild(nUid, res);
        return res;
    }
    catch(...)
    {
        m_pRollLog->error("GlobalServiceHandler::getIdCntBindOpenid unknow exception");
        return 0;
    }
}

void GlobalServiceHandler::commonService(std::string& _return, const int32_t nServerNum, const std::string& jsonData)
{
    m_pRollLog->normal("GlobalServiceHandler::commonService nServerNum:%d, jsonData:%s", nServerNum, jsonData.c_str());
    Json::Value jsRet;
    Json::FastWriter jsWriter;
    Json::Reader jsonReader;
    Json::Value jsonObj;
    try
    {
        jsRet["res"] = ERROR_CODE::EC_Succeed;
        if (!jsonReader.parse(jsonData, jsonObj))
        {
            m_pRollLog->error("GlobalServiceHandler::commonService jsonReader parse error..., nServerNum:%d, jsonData:%s", nServerNum, jsonData.c_str());
            jsRet["res"] = ERROR_CODE::EC_PARAM_ERROR;
            _return = jsWriter.write(jsRet);
            return;
        }

        switch(nServerNum)
        {
			case COMMON_SERVICE_AGENT_EXIST:   //查询代理码是否存在
            {
            	long lAgentCode = common_utils::getJsonLongValue(jsonObj, "agentcode", 0);
				//m_pRollLog->debug("GlobalServiceHandler::commonService nServerNum:%d, lAgentCode:%ld", nServerNum,lAgentCode);
                bool bAgentCodeExist = m_pSvr->m_pAgentInfo->isAgentCodeExist(lAgentCode);
				//m_pRollLog->debug("GlobalServiceHandler::commonService nServerNum:%d, lAgentCode:%ld, bAgentCodeExist:%d", nServerNum,lAgentCode, bAgentCodeExist);
				jsRet["res"] = bAgentCodeExist ? ERROR_CODE::EC_Succeed : ERROR_CODE::EC_Failed;
				jsRet["msg"] = bAgentCodeExist ? "" : "邀请码不存在";
                break;
            }
			case COMMON_SERVICE_ADD_AGENT_CODE:   //新增邀请码
            {
				long lParentCode = common_utils::getJsonLongValue(jsonObj, "parentcode", 0);
				int nLv = common_utils::getJsonIntValue(jsonObj, "level", 0);
				string strName = common_utils::getJsonStrValue(jsonObj, "name", "");
                long lAgentCode = m_pSvr->m_pAgentInfo->newAgentCode(strName, nLv, lParentCode);
				jsRet["res"] = lAgentCode > 0 ? ERROR_CODE::EC_Succeed : ERROR_CODE::EC_Failed;
				jsRet["msg"] = lAgentCode > 0 ? "" : "游戏服务端新增邀请码错误";
				jsRet["agentcode"] = static_cast<Json::Int64>(lAgentCode);
                break;
            }
			case COMMON_SERVICE_ALTER_AGENT_CODE:   //修改邀请码
            {
            	long lAgentCode = common_utils::getJsonLongValue(jsonObj, "agentcode", 0);
                long lParentCode = common_utils::getJsonLongValue(jsonObj, "parentcode", 0);
				string strName = common_utils::getJsonStrValue(jsonObj, "name", "");
                int nRet = m_pSvr->m_pAgentInfo->updateAgentCode(lAgentCode, strName, lParentCode);
				jsRet["res"] = nRet;
				jsRet["msg"] = nRet == ERROR_CODE::EC_Succeed ? "" : "游戏服务端修改邀请码错误";
                break;
            }
			case COMMON_SERVICE_GET_DID_BIND_AGENT:   //查询设备号绑定的代理码
            {
            	string strDid = common_utils::getJsonStrValue(jsonObj, "did", "");
                long lAgentCode = 0;
				if(strDid != "")
				{
					lAgentCode = m_pSvr->m_pAgentInfo->getAgentCodeByDid(strDid);
				}
				jsRet["res"] = ERROR_CODE::EC_Succeed;
				jsRet["msg"] = "";
				jsRet["agent_code"] = static_cast<Json::Int64>(lAgentCode);
				jsRet["level"] = m_pSvr->m_pAgentInfo->getAgentCodeLevel(lAgentCode);
				jsRet["parent_code"] = static_cast<Json::Int64>(m_pSvr->m_pAgentInfo->getAgentCodeParent(lAgentCode));
				jsRet["did"] = strDid;
                break;
            }
            default:
            {
                break;
            }
        }

		//m_pRollLog->debug("GlobalServiceHandler::commonService nServerNum:%d, write", nServerNum);
        _return = jsWriter.write(jsRet);
		m_pRollLog->normal("GlobalServiceHandler::commonService nServerNum:%d, _return:%s", nServerNum, _return.c_str());
    }
    catch(...)
    {
        m_pRollLog->error("GlobalServiceHandler::commonService exception......");
        jsRet["res"] = ERROR_CODE::EC_UNKNOWED_ERROR;
        _return = jsWriter.write(jsRet);
    }
}