#include "pyutil.h"
#include "nskernel/server.h"
#include "sproxy.h"
#include "usermgr.h"
#include "rb_ctrl.h"
#include "rb_info.h"
#include "win_ctrl.h"
#include "bombctrl.h"
#include "wctrlbrniu.h"
#include "wctrlbaoshi.h"
#include "wctrl35.h"
#include "common_def.h"
#include "win_ctrl_machine.h"
#include "win_ctrl_fp.h"


AsyncSysLogger *PyUtils::m_pLogger = NULL;
SProxy* PyUtils::m_pSproxy = NULL;
DBMgr*  PyUtils::m_pDbMgr = NULL;
ProtocolMgr* PyUtils::m_pProtoMgr = NULL;
int PyUtils::m_nLenTotal = 32*1024;
char PyUtils::m_bufOut[32*1024] = {'\0'};

void PyUtils::init(SProxy *pProxy)
{
	m_pSproxy = pProxy;
	// m_pLogger = pProxy->getRollLog();
	m_pLogger = pProxy->getAsyncLog();
	m_pDbMgr  = &(pProxy->m_ar_dbMgr);
    RBInfoMgr::getInstance().init(m_pDbMgr);
	m_pProtoMgr = new ProtocolMgr(false);
}

void PyUtils::putDictString(PyObject *dict,const char *key,const char *value)
{
    PyObject *obj = NULL;
    obj = PyString_FromString(value);
    PyDict_SetItemString(dict,key,obj);
    Py_DECREF(obj);
}

void PyUtils::putDictInt(PyObject *dict,const char *key,int value)
{
    PyObject *obj = NULL;
    obj = PyInt_FromLong(value);
    PyDict_SetItemString(dict,key,obj);
    Py_DECREF(obj);
}

PyObject * PyUtils::pyGetPackHeader(PyObject *obj,PyObject *args)
{
  long packInt = 0;
  ProtocolMgr *pack=NULL;
  PacketHeader *header =NULL;
  PyObject *resultArg =NULL;
	resultArg=PyDict_New();
  if(args)
  {
		PyArg_ParseTuple(args,"l",&packInt);
		//m_pLogger->debug("PyUtils::pyGetPackHeader:packInt =%d",packInt);
		pack = (ProtocolMgr*)packInt;
		if (pack == NULL)
		{
			m_pLogger->error("PyUtils::pyGetPackHeader:pack =NULL");
			return resultArg;
		}
		header = &(pack->m_header);
		if (header)
		{
	    putDictInt(resultArg,"stx",header->stx);
	    putDictInt(resultArg,"len",header->len);
	    putDictInt(resultArg,"ver",header->ver);
	    putDictInt(resultArg,"cmd",header->cmd);
	    putDictInt(resultArg,"seqno",header->seqno);
	    putDictInt(resultArg,"ext",header->ext);
		}

  }
	return resultArg;
}

PyObject * PyUtils::sendDataToServer(PyObject *obj,PyObject *args)
{
	try
	{
		char *pBuffer= NULL;
	  int  length = -1;
	  PyArg_ParseTuple(args, "s#", &pBuffer, &length);
	  if ((!pBuffer) || (length <= 0))
	  {
	  	m_pLogger->error("PyUtils::sendDataToServer buffer is empty!!");
	  	return PyBool_FromLong(0);
	  }
	  //m_pLogger->debug("PyUtils::sendDataToServer buffer:%s",base::b2s(pBuffer,length).c_str());
	  Connection *pConn = m_pSproxy->m_userMgr.getValidConn();
	  if (pConn)
	  {
	  	m_pSproxy->pushResponse2Processor(0, pConn, pBuffer, length);
	  }
	  else
	  {
	  	m_pLogger->error("PyUtils::sendDataToServer connection empty!!");
	  	return PyBool_FromLong(0);
	  }
	  return PyBool_FromLong(1);
	}
	catch(...)
	{
		m_pLogger->error("PyUtils::sendDataToServer exception!!");
		return PyBool_FromLong(0);
	}
}

PyObject* PyUtils::sendDataToClient(PyObject *obj,PyObject *args)
{
  char *buff = NULL;
  long connInt = 0;
  int length = -1;
  PyArg_ParseTuple(args,"ls#",&connInt,&buff,&length);

  Connection* conn = NULL;
	conn = (Connection*)connInt;
	if (conn == NULL)
	{
	  m_pLogger->error("PyUtils::sendDataToClient:conn null,connInt:%d",connInt);
		return PyBool_FromLong(0);
	}

	if (buff == NULL || length <= 0)
	{
	 	m_pLogger->error("PyUtils::sendDataToClient:length is 0 or buff is null,no data need to send");
		return PyBool_FromLong(0);  
	}

	m_pSproxy->pushResponse2Processor(0, conn, buff, length);


/*
	
	try
	{
	    conn->sendMessage(buff,length);
	}
	catch (...)
	{
	    m_pLogger->error("PyUtils::sendDataToClient:unknowed except");
	}*/
    return PyBool_FromLong(1);
}

PyObject * PyUtils::broadcastDataToUser(PyObject *obj,PyObject *args)
{
	char *buffer = NULL;
	int uid = 0;
	int length = -1;
	PyArg_ParseTuple(args, "is#", &uid, &buffer, &length);
	if (uid <= 0)
	{
		m_pLogger->error("PyUtils::broadcastDataToUser: uid is invaild:%d", uid);
		return PyBool_FromLong(0);
	}
	if (buffer == NULL || length <= 0)
	{
		m_pLogger->error("PyUtils::broadcastDataToUser:length is zero or buff is null,no data need to send");
		return PyBool_FromLong(0);  
	}
	try
	{
		//向所有在线用户广播
		if (uid == 1) 
		{
			GameUserMap mapTmp = m_pSproxy->m_userMgr.getUidMap();
			GameUserMap::iterator iter = mapTmp.begin();
			for (; iter != mapTmp.end(); ++iter)
			{
				if(iter->second->pCon)
				{
					//iter->second->pCon->sendMessage(buffer,length);
					m_pSproxy->pushResponse2Processor(iter->first, iter->second->pCon, buffer, length);
				}
			}
			return PyBool_FromLong(1);
		}

		//向指定的用户广播
		GameUserInfo* pUsrInfo = m_pSproxy->m_userMgr.getUserInfoByUid(uid);
		if (pUsrInfo == NULL)
		{	
			m_pLogger->error("PyUtils::broadcastDataToUser: user information don't exist(uid:%d)!!", uid);
			return PyBool_FromLong(0);
		}

		GameUser* pGameUser = pUsrInfo->pGameuser;
		if ( NULL == pGameUser)
		{
			m_pLogger->error("PyUtils::broadcastDataToUser: user connection don't exist(uid:%d)!!", uid);
			return PyBool_FromLong(0);
		}

		if(pGameUser->m_pConn)
		{
			//pGameUser->m_pConn->sendMessage(buffer,length);
			m_pSproxy->pushResponse2Processor(pGameUser->get_puid(), pGameUser->m_pConn, buffer, length);
			//m_pLogger->debug("PyUtils::broadcastDataToUser success to send user(%d)........", uid);
		}
		else 
		{
		    m_pLogger->error("PyUtils::broadcastDataToUser:connection don't exist(uid:%d)!!", uid);
			return PyBool_FromLong(0);
		}
		
	}
	
	catch(...)
	{
		m_pLogger->error("PyUtils::broadcastDataToUser:unknowed except");
		return PyBool_FromLong(0);
	}

	return PyBool_FromLong(1);
}

PyObject*  PyUtils::pyEncodeByBody(PyObject *obj,PyObject *args)
{
    int iType = -1;
	int cmd = 0;
	int puid = 0;
	int ext2 = 0;
    char *buff=NULL;
    int length = -1;
	int seqno = 0;
	int stx = 0x09;
    PyArg_ParseTuple(args,"iiiiiis#",&iType,&cmd,&puid,&ext2, &seqno, &stx, &buff,&length);
	if (iType == -1)
	{
		m_pLogger->error("PyUtils::pyEncodeByBody:iType == -1");
		return PyString_FromString("");
	}
	
	if (buff == NULL || length <= 0)
	{
	  	m_pLogger->error("PyUtils::pyEncodeByBody:length is 0 or buff is null,no data need to send");
		return PyString_FromString(""); 
	}
    //cout <<"pyEncodeByBody: reecive type:"<<iType<<",length:"<<length<<",cmd"<<cmd<<",puid"<<puid<<",buff"<<buff<<endl;
    try
	{
	    //ProtocolMgr mgr(false);
		
	    m_pProtoMgr->m_header.cmd = cmd;
		m_pProtoMgr->m_header.stx = stx;
	    m_pProtoMgr->m_header.ext = puid;
		m_pProtoMgr->m_header.ext2 = ext2;
		m_pProtoMgr->m_header.seqno = seqno;
//		m_pLogger->debug("PyUtils::pyEncodeByBody:cmd:%d,stx:%d,ext:%d,ext2:%d,seqno:%d",mgr.m_header.cmd,mgr.m_header.stx,mgr.m_header.ext,mgr.m_header.ext2,mgr.m_header.seqno);
	    //char bufOut[32*1024]={'\0'};
	    m_nLenTotal = 32*1024;
	    m_pProtoMgr->encodeByBody(buff,length,m_bufOut,m_nLenTotal,(ProtocolMgr::PackType)iType);
        return PyString_FromStringAndSize(m_bufOut,m_nLenTotal);  
    }

	catch (std::string& e)
	{
	    m_pLogger->error("PyUtils::pyEncodeByBody:string except:%s",e.c_str());
	}
	catch (...)
	{
	     m_pLogger->error("PyUtils::pyEncodeByBody:unkonwed except:%s");
	}
	return PyString_FromString(""); 
}

PyObject* PyUtils::dbmgr_set(PyObject *obj,PyObject *args)
{
	char *pTableName = NULL;
	char *pUseridFieldName = NULL;
	int userid = 0;
	char *pKeyField = NULL;
	int key = 0;
	int insert = 0;
	char *pCacheData = NULL;
	int cacheLen = 0;
	PyArg_ParseTuple(args, "ssisiis#", &pTableName, &pUseridFieldName, &userid, &pKeyField, &key, &insert, &pCacheData, &cacheLen);
	if (NULL == pTableName)
	{
		m_pLogger->error("PyUtils::dbmgr_set error, param is null");
		return PyBool_FromLong(0);
	}
//	m_pLogger->debug("PyUtils::dbmgr_set(tablename:%s, useridfiledname:%s, userid:%d, keyfieldname:%s, key:%d, cache:%s, insert:%d)", \
		pTableName, pUseridFieldName, userid, pKeyField, key, pCacheData, insert);

	QueryParam param;
	param.tableName = pTableName;
	param.userIdFiledName = pUseridFieldName;
	param.userid = userid;
	param.keyFieldName = pKeyField;
	param.key = key;
	if (!m_pDbMgr->set(param, string(pCacheData, cacheLen), insert))
	{
		return PyBool_FromLong(0);
	}
	return PyBool_FromLong(1);
}
	
PyObject* PyUtils::dbmgr_get(PyObject *obj,PyObject *args)
{
	PyObject *pResult = NULL;
	char *pTableName = NULL;
	char *pUseridFieldName = NULL;
	int userid = 0;
	char *pKeyField = NULL;
	int key = 0;
	PyArg_ParseTuple(args, "ssisi", &pTableName, &pUseridFieldName, &userid, &pKeyField, &key);
	if (NULL == pTableName)
	{
		m_pLogger->error("PyUtils::dbmgr_get error, param is null");
		return pResult;
	}
	// m_pLogger->debug("PyUtils::dbmgr_get(tablename:%s, useridfiledname:%s, userid:%d, keyfieldname:%s, key:%d)", \
		pTableName, pUseridFieldName, userid, pKeyField, key);
	
	DataVector vecRes;
	QueryParam param;
	param.tableName = pTableName;
	param.userIdFiledName = pUseridFieldName;
	param.userid = userid;
	param.keyFieldName = pKeyField;
	param.key = key;
	m_pDbMgr->get(param, vecRes);
	if (!vecRes.empty())
	{
		pResult = PyList_New(vecRes.size());
		for (int i = 0; i < vecRes.size(); i++)
		{
			PyList_SetItem(pResult, i, Py_BuildValue("s#", vecRes[i].data(), vecRes[i].size()));
			//PyList_Append(pResult, Py_BuildValue("s", vecRes[i]));
//			m_pLogger->debug("PyUtils::dbmgr_get data:%s", vecRes[i].c_str());
		}
	}
	else
	{
		pResult = PyList_New(0);
	}

	return pResult;
}

PyObject* PyUtils::dbmgr_remove(PyObject *obj,PyObject *args)
{
	char *pTableName = NULL;
	char *pUseridFieldName = NULL;
	int userid = 0;
	char *pKeyField = NULL;
	int key = 0;
	PyArg_ParseTuple(args, "ssisi", &pTableName, &pUseridFieldName, &userid, &pKeyField, &key);
	if (NULL == pTableName)
	{
		m_pLogger->error("PyUtils::dbmgr_remove error, param is null");
		return PyBool_FromLong(0);
	}
	// m_pLogger->debug("PyUtils::dbmgr_remove(tablename:%s, useridfiledname:%s, userid:%d, keyfieldname:%s, key:%d)", \
		pTableName, pUseridFieldName, userid, pKeyField, key);
	
	QueryParam param;
	param.tableName = pTableName;
	param.userIdFiledName = pUseridFieldName;
	param.userid = userid;
	param.keyFieldName = pKeyField;
	param.key = key;
	if (!m_pDbMgr->remove(param))
	{
		return PyBool_FromLong(0);
	}
	return PyBool_FromLong(1);
}

PyObject* PyUtils::dbmgr_set_cache(PyObject *obj,PyObject *args)
{
	char *pTableName = NULL;
	char *pUseridFieldName = NULL;
	int userid = 0;
	char *pKeyField = NULL;
	int key = 0;
	char *pCacheData = NULL;
	int cacheLen = 0;
	PyArg_ParseTuple(args, "ssisis#", &pTableName, &pUseridFieldName, &userid, &pKeyField, &key, &pCacheData, &cacheLen);
	if (NULL == pTableName)
	{
		m_pLogger->error("PyUtils::dbmgr_set_cache error, param is null");
		return PyBool_FromLong(0);
	}
//	m_pLogger->debug("PyUtils::dbmgr_set_cache(tablename:%s, useridfiledname:%s, userid:%d, keyfieldname:%s, key:%d, cache:%s)", \
		pTableName, pUseridFieldName, userid, pKeyField, key, pCacheData);

	QueryParam param;
	param.tableName = pTableName;
	param.userIdFiledName = pUseridFieldName;
	param.userid = userid;
	param.keyFieldName = pKeyField;
	param.key = key;
	if (!m_pDbMgr->set_cache_redis(param, string(pCacheData, cacheLen)))
	{
		return PyBool_FromLong(0);
	}
	return PyBool_FromLong(1);
}

PyObject* PyUtils::dbmgr_get_cache(PyObject *obj,PyObject *args)
{
	PyObject *pResult = NULL;
	char *pTableName = NULL;
	char *pUseridFieldName = NULL;
	int userid = 0;
	char *pKeyField = NULL;
	int key = 0;
	PyArg_ParseTuple(args, "ssisi", &pTableName, &pUseridFieldName, &userid, &pKeyField, &key);
	if (NULL == pTableName)
	{
		m_pLogger->error("PyUtils::dbmgr_get_cache error, param is null");
		return pResult;
	}
	// m_pLogger->debug("PyUtils::dbmgr_get_cache(tablename:%s, useridfiledname:%s, userid:%d, keyfieldname:%s, key:%d)", \
		pTableName, pUseridFieldName, userid, pKeyField, key);
	
	DataVector vecRes;
	QueryParam param;
	param.tableName = pTableName;
	param.userIdFiledName = pUseridFieldName;
	param.userid = userid;
	param.keyFieldName = pKeyField;
	param.key = key;
	m_pDbMgr->get_cache_redis(param, vecRes);
	if (!vecRes.empty())
	{
		pResult = PyList_New(vecRes.size());
		for (int i = 0; i < vecRes.size(); i++)
		{
			PyList_SetItem(pResult, i, Py_BuildValue("s#", vecRes[i].data(), vecRes[i].size()));
			//PyList_Append(pResult, Py_BuildValue("s", vecRes[i]));
			//m_pLogger->debug("PyUtils::dbmgr_get_cache data:%s", vecRes[i].c_str());
		}
	}
	else
	{
		pResult = PyList_New(0);
	}

	return pResult;
}
	
PyObject* PyUtils::dbmgr_getPlatformThriftIpPortByUid(PyObject *obj,PyObject *args)
{
	PyObject *pResult = NULL;
	int userid = 0;
	PyArg_ParseTuple(args, "i", &userid);
	if (userid < 0)
	{
		m_pLogger->error("PyUtils::dbmgr_getPlatformThriftIpPortByUid userid:%d",userid);
		return pResult;
	}
//	m_pLogger->debug("PyUtils::dbmgr_getPlatformThriftIpPortByUid(userid:%d)", userid);
	
	std::string strPfIpPort = m_pSproxy->m_pUserSvrCache->getPlatformThriftIpPortByUid(userid);
//	m_pLogger->debug("PyUtils::dbmgr_getPlatformThriftIpPortByUid(strPfIpPort:%s)", strPfIpPort.c_str());

	return PyString_FromString(strPfIpPort.c_str());
}
	
PyObject* PyUtils::dbmgr_remove_cache(PyObject *obj,PyObject *args)
{
	char *pTableName = NULL;
	char *pUseridFieldName = NULL;
	int userid = 0;
	char *pKeyField = NULL;
	int key = 0;
	PyArg_ParseTuple(args, "ssisi", &pTableName, &pUseridFieldName, &userid, &pKeyField, &key);
	if (NULL == pTableName)
	{
		m_pLogger->error("PyUtils::dbmgr_remove_cache error, param is null");
		return PyBool_FromLong(0);
	}
	// m_pLogger->debug("PyUtils::dbmgr_remove_cache(tablename:%s, useridfiledname:%s, userid:%d, keyfieldname:%s, key:%d)",\
	 pTableName, pUseridFieldName, userid, pKeyField, key);
	
	QueryParam param;
	param.tableName = pTableName;
	param.userIdFiledName = pUseridFieldName;
	param.userid = userid;
	param.keyFieldName = pKeyField;
	param.key = key;
	if (!m_pDbMgr->remove_cache_redis(param))
	{
		return PyBool_FromLong(0);
	}
	return PyBool_FromLong(1);
}	

PyObject* PyUtils::getUserBankruptGrant4Ctrl(PyObject *obj,PyObject *args)
{
	PyObject *pResult = NULL;
	int userid = 0;
	PyArg_ParseTuple(args, "i", &userid);
	if (userid < 0)
	{
		m_pLogger->error("PyUtils::getUserBankruptGrant4Ctrl userid:%d",userid);
		return pResult;
	}
	// m_pLogger->debug("PyUtils::getUserBankruptGrant4Ctrl(userid:%d)", userid);
	
	std::string strBankrupTimes = m_pSproxy->m_pUserSvrCache->getUserBankruptGrant4Ctrl(userid);
//	m_pLogger->debug("PyUtils::getUserBankruptGrant4Ctrl(strBankrupTimes:%s)", strBankrupTimes.c_str());

	return PyString_FromString(strBankrupTimes.c_str());
}

PyObject* PyUtils::removeUserBankruptGrant4Ctrl(PyObject *obj,PyObject *args)
{
	PyObject *pResult = NULL;
	int userid = 0;
	int nBankrupTimes = 0;
	PyArg_ParseTuple(args, "ii", &userid, &nBankrupTimes);
	if (userid < 0)
	{
		m_pLogger->error("PyUtils::removeUserBankruptGrant4Ctrl userid:%d",userid);
		return pResult;
	}
// 	m_pLogger->debug("PyUtils::removeUserBankruptGrant4Ctrl(userid:%d,nBankrupTimes:%d)", userid,nBankrupTimes);
	
	m_pSproxy->m_pUserSvrCache->removeUserBankruptGrant4Ctrl(userid, nBankrupTimes);

	return PyBool_FromLong(1);
}

PyObject* PyUtils::getUserRecharge4Ctrl(PyObject *obj,PyObject *args)
{
	PyObject *pResult = NULL;
	int userid = 0;
	PyArg_ParseTuple(args, "i", &userid);
	if (userid < 0)
	{
		m_pLogger->error("PyUtils::getUserRecharge4Ctrl userid:%d",userid);
		return pResult;
	}
	// m_pLogger->debug("PyUtils::getUserRecharge4Ctrl(userid:%d)", userid);
	
	std::string strRecharge = m_pSproxy->m_pUserSvrCache->getUserRecharge4Ctrl(userid);
	// m_pLogger->debug("PyUtils::getUserRecharge4Ctrl(strRecharge:%s)", strRecharge.c_str());

	return PyString_FromString(strRecharge.c_str());
}

PyObject *PyUtils::hhOpenCard(PyObject *obj, PyObject *args)
{
	PyObject *pResult = PyDict_New();
  
    int bet[3] = {0, 0, 0}; // 0 红的总押分；1 黑的总押分；2 特殊牌型的总押分
    int roomId = 0;
    PyArg_ParseTuple(args, "iiii", &roomId, &bet[0], &bet[1], &bet[2]);

//    m_pLogger->debug("[%s:%d] PyUtils::hhOpenCard [roomId]:%d [Red]:%d, [Black]:%d, [Lucky]:%d", __FILE__, __LINE__, roomId, bet[0], bet[1], bet[2]);

    const std::vector<long long> &info = RBInfoMgr::getInstance().getCtlInfo(roomId);

    long long ctlInfo[20] = {0};

    int j = 0;

    std::stringstream ss;
    for(std::vector<long long>::const_iterator i = info.begin(); i != info.end() && j < 20; ++i, ++j)
    {
        ctlInfo[j] = *i;
        ss<<*i<<",";
    }

//    m_pLogger->debug("[%s:%d] PyUtils::hhOpenCard player_info roomId[%d] %s", __FILE__, __LINE__, roomId, ss.str().c_str());

    int game_result[6] = {0};
    int win_type[4] = {0};

    int ret = RedBlueGameResult(bet, ctlInfo, game_result, win_type);

    std::vector<long long> vInfo(ctlInfo, ctlInfo + 20);
    RBInfoMgr::getInstance().updateCtlInfo(roomId, vInfo);

    std::vector<int> cards(game_result, game_result + 6);

    std::vector<int> ids;

    common_utils::convert2CardId(cards, ids, 0);

    ss.str("");
    for(int i = 0; i < 20; ++i)
    {
        ss<<ctlInfo[i]<<",";
    }
    //m_pLogger->debug("[%s:%d] PyUtils::hhOpenCard player_info roomId[%d] %s", __FILE__, __LINE__, roomId, ss.str().c_str());

    ss.str("");
    for(int i = 0; i < 6; ++i)
    {
        ss<<game_result[i]<<",";
    }
    //m_pLogger->debug("[%s:%d] PyUtils::hhOpenCard game_result roomId[%d] %s", __FILE__, __LINE__, roomId, ss.str().c_str());

    ss.str("");
    for(std::vector<int>::iterator i = ids.begin(); i != ids.end(); ++i)
    {
        ss<<*i<<",";
    }
    std::string strGameResult(ss.str().c_str(), ss.str().length() - 1);
    putDictString(pResult, "game_result", strGameResult.c_str());
//    m_pLogger->debug("[%s:%d] PyUtils::hhOpenCard card_id roomId[%d] %s", __FILE__, __LINE__, roomId, ss.str().c_str());

    putDictInt(pResult, "ret", win_type[0]);

    ss.str("");
    for(int i = 1; i < 3; ++i)
    {
        ss<<win_type[i]<<",";
    }

    putDictInt(pResult, "lucky", win_type[3]);

    //m_pLogger->debug("[%s:%d] PyUtils::hhOpenCard win_type roomId[%d] %s", __FILE__, __LINE__, roomId, ss.str().c_str());

    std::string strWinType(ss.str().c_str(), ss.str().length() - 1);
    putDictString(pResult, "win_type", strWinType.c_str());


    return pResult;
}

PyObject* PyUtils::removeUserRecharge4Ctrl(PyObject *obj,PyObject *args)
{
	PyObject *pResult = NULL;
	int userid = 0;
	int nOrderId = 0;
	PyArg_ParseTuple(args, "ii", &userid, &nOrderId);
	if (userid < 0)
	{
		m_pLogger->error("PyUtils::removeUserRecharge4Ctrl userid:%d",userid);
		return pResult;
	}
	// m_pLogger->debug("PyUtils::removeUserRecharge4Ctrl(userid:%d,nOrderId:%d)", userid,nOrderId);
	
	m_pSproxy->m_pUserSvrCache->removeUserRecharge4Ctrl(userid, nOrderId);

	return PyBool_FromLong(1);
}

PyObject * PyUtils::recordDayLog(PyObject *obj,PyObject *args)
{
	char *logBuffer = NULL;
	int logType = 0;
	int length = -1;
	PyArg_ParseTuple(args, "is#", &logType, &logBuffer, &length);
	if (logBuffer == NULL || length <= 0)
	{
		m_pLogger->error("PyUtils::recordDayLog:length is zero or buff is null");
		return PyBool_FromLong(0);  
	}
	try
	{
        //m_pSproxy->m_dayLogMgr.trace_reduce(logType, logBuffer, length);
	//	m_pSproxy->m_pDayLog[logType]->trace_reduce("%s", logBuffer);
	}
	
	catch(...)
	{
		m_pLogger->error("PyUtils::recordDayLog:unknowed except");
		return PyBool_FromLong(0);
	}

	return PyBool_FromLong(1);
}

PyObject * PyUtils::recordSdkDayLog(PyObject *obj,PyObject *args)
{
	char *logBuffer = NULL;
	int logType = 0;
	int length = -1;
	PyArg_ParseTuple(args, "is#", &logType, &logBuffer, &length);
	m_pLogger->debug("PyUtils::recordSdkDayLog:%d-%s",logType, logBuffer);
	if (logBuffer == NULL || length <= 0)
	{
		m_pLogger->error("PyUtils::recordSdkDayLog:length is zero or buff is null");
		return PyBool_FromLong(0);  
    }
    try
    {
      //  m_pSproxy->m_pSdkDayLog[logType]->trace_reduce("%s", logBuffer);
        m_pSproxy->m_sdkLogMgr.trace_reduce(logType, logBuffer, length);
    }

    catch(...)
    {
        m_pLogger->error("PyUtils::recordDayLog:unknowed except");
        return PyBool_FromLong(0);
    }
	return PyBool_FromLong(1);
}


PyObject * PyUtils::initDaylog(PyObject *obj,PyObject *args)
{
	int  log_define = 0;
	char * plog_dir = NULL;
	char * plog_name = NULL;
	long log_size = 0;
	int  log_level = 4;
	int  log_time = 300;

	PyArg_ParseTuple(args, "isslii", &log_define, &plog_dir, &plog_name, &log_size, &log_level, &log_time);
	if ((plog_dir == NULL) || (plog_name == NULL))
	{
		m_pLogger->error("PyUtils::initDaylog error, the log dir or name is null");
		return PyBool_FromLong(0);
	}
	m_pLogger->debug("PyUtils::initDaylog(define:%d, dir:%s, name:%s, size:%ld, level:%d, time:%d)",\
	 log_define, plog_dir, plog_name, log_size, log_level, log_time);

	m_pSproxy->init_daylog(log_define, plog_dir, plog_name, log_size, log_level, log_time);

	return PyBool_FromLong(1);
}

PyObject * PyUtils::initSdkDaylog(PyObject *obj,PyObject *args)
{
	int  log_define = 0;
	char * plog_dir = NULL;
	char * plog_name = NULL;
	long log_size = 0;
	int  log_level = 4;
	int  log_time = 300;

	PyArg_ParseTuple(args, "isslii", &log_define, &plog_dir, &plog_name, &log_size, &log_level, &log_time);
	if ((plog_dir == NULL) || (plog_name == NULL))
	{
		m_pLogger->error("PyUtils::initSdkDaylog error, the log dir or name is null");
		return PyBool_FromLong(0);
	}
	m_pLogger->debug("PyUtils::initSdkDaylog(define:%d, dir:%s, name:%s, size:%ld, level:%d, time:%d)",\
	 log_define, plog_dir, plog_name, log_size, log_level, log_time);

	m_pSproxy->init_sdk_daylog(log_define, plog_dir, plog_name, log_size, log_level, log_time);

	return PyBool_FromLong(1);
}

PyObject * PyUtils::recordSyslog(PyObject *obj,PyObject *args)
{
	int record_level = DEBUG_LOG;
	char * record_buffer = NULL;
    int length = 0;
	PyArg_ParseTuple(args, "is#", &record_level, &record_buffer, &length);
	if (record_buffer == NULL)
	{
		m_pLogger->error("PyUtils::recordSyslog error, the log buffer is null");
        return PyBool_FromLong(0);
    }
    switch(record_level)
    {
        case NORMAL_LOG:
            {
                m_pLogger->normal("%s", record_buffer);
                break;
            }

        case DEBUG_LOG:
            {
                m_pLogger->debug("%s", record_buffer);
                break;
            }

        case ERROR_LOG:
            {
                m_pLogger->error("%s", record_buffer);
                break;
            }

        default:
            {
                m_pLogger->debug("%s", record_buffer);
                break;
            }
    }
    return PyBool_FromLong(1);
}

PyObject *PyUtils::setSysLogLevel(PyObject *obj,PyObject *args)
{
    int sysLog_level = DEBUG_LOG;
    PyArg_ParseTuple(args, "i", &sysLog_level);
    if (sysLog_level != NO_LOG && \
            sysLog_level != FATAL_LOG && \
		sysLog_level != ERROR_LOG && \
		sysLog_level != NORMAL_LOG && \
		sysLog_level != DEBUG_LOG)
	{
		m_pLogger->error("PyUtils::setSysLogLevel error, log level error(%d)", sysLog_level);
		return PyBool_FromLong(0);
	}
	m_pLogger->set_log_level(sysLog_level);
	return PyBool_FromLong(1);
}

PyObject *PyUtils::byWinCtrl(PyObject *obj, PyObject *args)
{
	PyObject *pResult = NULL;
	int callType = 0;
	char *strWinCtrl = NULL;
	char *strOtherCtrl = NULL;
	PyArg_ParseTuple(args, "iss", &callType, &strWinCtrl, &strOtherCtrl);

	if (strWinCtrl == NULL ||  callType <= 0)
	{
		m_pLogger->error("PyUtils::byWinCtrl error, the strWinCtrl or callType  is null");
		return pResult;
	}
	
  	std::vector<std::string> vecWinCtrl;
	std::vector<std::string> vecOtherCtrl;
	int aWinCtrl[XMCTRL_FALSECOIN + 1] = {0};
	int aOtherCtrl[ID_XMCTRL_FALSERATE + 1] = {0};
	int aFishOutRate[2] = {0};
	int iRet = 0;
	
	common_utils::split_string(strWinCtrl, vecWinCtrl, ",");
	if (vecOtherCtrl.size() <= XMCTRL_BASEGUN + 1)
	{
	    for(int i = 0; i < vecWinCtrl.size(); i++)
	    {
			aWinCtrl[i] = base::s2i(vecWinCtrl[i]);
			//m_pLogger->debug("PyUtils::aWinCtrl[i]:%d",aWinCtrl[i]);
		}
	}
	
	common_utils::split_string(strOtherCtrl, vecOtherCtrl, ",");
	if (vecOtherCtrl.size() <= ID_XMCTRL_FALSERATE + 1)
	{
	    for(int i = 0; i < vecOtherCtrl.size(); i++)
	    {
				aOtherCtrl[i] = base::s2i(vecOtherCtrl[i]);
				//m_pLogger->debug("PyUtils::aOtherCtrl[i]:%d",aOtherCtrl[i]);
	    }
	}

	//m_pLogger->debug("PyUtils::byWinCtrl(callType:%d, strWinCtrl:%s, strOtherCtrl:%s)", callType, strWinCtrl, strOtherCtrl);
	switch (callType)
	{
		case SETBETIN:
		{
			//void BYSSSetBetin(int player_info[], int betin_coin);
			BYSSSetBetin(aWinCtrl, aOtherCtrl[0]);
			break;
		}
		case SETBETOUT:
		{
			//void BYSSSetBetout(int player_info[], int betout_coin, int game_rate, int qf_rate, int other_rate);
			BYSSSetBetout(aWinCtrl, aOtherCtrl[0], aOtherCtrl[1], aOtherCtrl[2], aOtherCtrl[3]);
			break;
		}
		case CHECKFISHDEAD:
		{
			//void int BYSSCheckFishDead(int player_info[], int max_gun, int now_gun, int fish_score, int fish_type, int bomb_fish_type, int total_fire_times, int bullet_type, int fishrealscore);
			iRet = BYSSCheckFishDead(aWinCtrl, aOtherCtrl[0], aOtherCtrl[1], aOtherCtrl[2], aOtherCtrl[3], aOtherCtrl[4], aOtherCtrl[5], aOtherCtrl[6], aOtherCtrl[7], aFishOutRate, aOtherCtrl[8]);
			break;
		}
		case RESETDAYBETOUT:
		{
			//void BYSSResetDayBetout(int player_info[]);
			BYSSResetDayBetout(aWinCtrl);
			break;
		}
		case SETCTRLVALUE:
		{
			//void BYSSSetCtrlValue(int set_array[]);
			BYSSSetCtrlValue(aOtherCtrl);
			break;
		}
		case ADDQFBASECOIN:
		{
			//void BYSSAddQFBasecoin(int player_info[],int qiangfa_num);
			BYSSAddQFBasecoin(aWinCtrl, aOtherCtrl[0]);
			break;
		}
		case DEALWITHEXTRALOTTERY:
		{
			//void BYSSDealwithExtraLottery(int player_info[], int extra_lottery);
			BYSSDealwithExtraLottery(aWinCtrl, aOtherCtrl[0]);
			break;
		}
		case DEALWITHCHARGE:
		{
			//void BYSSDealwithCharge(int player_info[], int money);
			BYSSDealwithCharge(aWinCtrl, aOtherCtrl[0]);
			break;
		}
		case DEALWITHRELIEF:
		{
			//void BYSSDealwithRelief(int player_info[], int coin);
			BYSSDealwithRelief(aWinCtrl, aOtherCtrl[0]);
			break;
		}
		case ADDTEMPQF:
		{
			//void BYSSAddTempQF(int player_info[], int temp_qf_num);
			BYSSAddTempQF(aWinCtrl, aOtherCtrl[0]);
			break;
		}
		 
	}

	std::string retStr = "";
	for(int i = 0; i < XMCTRL_FALSECOIN + 1; i++)
	{
		retStr += base::i2s(aWinCtrl[i]);
		retStr += ",";
	}
	retStr += base::i2s(iRet);
	retStr += ",";
	int fishOutRate = aFishOutRate[0];
	retStr += base::i2s(fishOutRate);

	return PyString_FromString(retStr.c_str());
}


PyObject * PyUtils::addPlayerPartFalseCoin(PyObject *obj, PyObject *args)
{
	PyObject *pResult = NULL;
	char *pPlayerCtrl = NULL;
	int nTureCoin = 0;
	PyArg_ParseTuple(args, "si", &pPlayerCtrl, &nTureCoin);

	if (pPlayerCtrl == NULL || nTureCoin <=0 )
	{
		m_pLogger->error("PyUtils::addPlayerPartFalseCoin error, parameter is empty(%s-%d)", pPlayerCtrl, nTureCoin);
		return pResult;
	}
	m_pLogger->debug("PyUtils::addPlayerPartFalseCoin parameter:%s-%d", pPlayerCtrl, nTureCoin);
	std::vector<std::string> vecPlayerCtrl;
	int aPlayerCtrl[XMCTRL_FALSECOIN + 1] = {0};
	common_utils::split_string(pPlayerCtrl, vecPlayerCtrl, ",");
	if (vecPlayerCtrl.size() >= (XMCTRL_FALSECOIN + 1))
	{
		for (int i = 0; i < vecPlayerCtrl.size(); i++)
		{
			aPlayerCtrl[i] = base::s2i(vecPlayerCtrl[i]);
		}
	}

	BYSSAddPartFalsecoin(aPlayerCtrl, nTureCoin);
	
	string strRes = "";
	for (int i = 0; i < (XMCTRL_FALSECOIN+1); i++)
	{
		strRes += base::i2s(aPlayerCtrl[i]) + ",";
	}
	strRes.erase(strRes.end() - 1); //去除最后一个逗号
	m_pLogger->debug("PyUtils::addPlayerPartFalseCoin result:%s", strRes.c_str());
	return PyString_FromString(strRes.c_str());	
}

PyObject * PyUtils::getBigWarHeadMultiple(PyObject *obj,PyObject *args)
{
	int nType = 0;
	PyArg_ParseTuple(args, "i", &nType);
	m_pLogger->debug("PyUtils::getBigWarHeadMultiple type:%d", nType);
	return PyInt_FromLong(GetBigbombfishFourNum(nType));
}

PyObject * PyUtils::getJadeBossMultiple(PyObject *obj,PyObject *args)
{
	int nType = 0;
	PyArg_ParseTuple(args, "i", &nType);
	m_pLogger->debug("PyUtils::getJadeBossMultiple type:%d", nType);
	return PyInt_FromLong(JXGetBigbombfishFourNum(nType));
}

PyObject * PyUtils::getBombFishRewards(PyObject *obj,PyObject *args)
{
	string strRes     = "";
	char *pUserCtrl   = NULL;
	int nOtherNum     = 0;
	int nBombCoin     = 0;
	PyArg_ParseTuple(args, "sii", &pUserCtrl, &nOtherNum, &nBombCoin);
	if ((!pUserCtrl) || (nBombCoin <= 0))
	{
		m_pLogger->error("PyUtils::getBombFishRewards error, param is empty(%s-%d-%d)", pUserCtrl, nOtherNum, nBombCoin);
		return PyString_FromString(strRes.c_str());
	}

	vector<string> vecUserCtrl;

	common_utils::split_string(pUserCtrl, vecUserCtrl, ",");

	int aUserCtrl[XMCTRL_BASEGUN + 1] = {0};
	int aOtherCtrl[1] = {0};
	aOtherCtrl[0] = nOtherNum;

	for (int i = 0; i < (XMCTRL_BASEGUN + 1); i++)
	{
		aUserCtrl[i] = base::s2i(vecUserCtrl[i]);
	}

	int rBombCoin = BYSSGetBombScore(aUserCtrl, aOtherCtrl, nBombCoin);

	for (int i = 0; i < (XMCTRL_BASEGUN + 1); i++)
	{
		strRes += base::i2s(aUserCtrl[i]);
		strRes += ",";
	}
	strRes += "|";
	strRes += base::i2s(aOtherCtrl[0]);
	strRes += "|";
	strRes += base::i2s(rBombCoin);
	m_pLogger->debug("PyUtils::getBombFishRewards result:%s", strRes.c_str());
	return PyString_FromString(strRes.c_str());
}

PyObject * PyUtils::getConnIpAddr(PyObject *obj,PyObject *args)
{
  int uid = 0;
  PyArg_ParseTuple(args,"i",&uid);
  PyObject *resultArg =NULL;
  resultArg=PyDict_New();
   
	if (m_pSproxy->m_userMgr.isOnlineByUid(uid))
	{
		GameUserInfo* pUser = m_pSproxy->m_userMgr.getUserInfo(uid);
		if (pUser != NULL)
		{
			string strIp = pUser->pGameuser->getstrIP();
			putDictString(resultArg,"ip",strIp.c_str());
		}
	}
	
	return resultArg;
}

PyObject * PyUtils::userIsOnline(PyObject *obj,PyObject *args)
{
    int uid = 0;
    PyArg_ParseTuple(args,"i",&uid);
  	if (m_pSproxy->m_userMgr.isOnlineByUid(uid))
	{
		return PyBool_FromLong(1);
	}
	return PyBool_FromLong(0); 
}

PyObject * PyUtils::bombCtrl(PyObject *obj,PyObject *args)
{
	
	int call_type  = 0;
	int change_num = 0;
	char * player_info_str = NULL;
	PyArg_ParseTuple(args, "isi", &call_type, &player_info_str, &change_num);
	if ((call_type <= 0) || (player_info_str == NULL))
	{
		m_pLogger->error("PyUtils::bombCtrl error, call type:%d, player info:%s", call_type, player_info_str);
		return PyString_FromString("-1");
	}
	m_pLogger->debug("PyUtils::bombCtrl param:%d,%s,%d", call_type, player_info_str, change_num);
	
	std::vector<string> split_array;
	common_utils::split_string(player_info_str, split_array, ",");

	long long play_info_long[split_array.size()];
	int bomb_conf[split_array.size()];
	int result = 0;

	if (call_type == BOMB_INIT_CONF) //配置
	{
		for(int i = 0; i < split_array.size(); i++)
		{
			bomb_conf[i] = base::s2i(split_array[i]);
		}
		
		/*string print_str = "";
		for(int i = 0; i < split_array.size(); i++)
		{
			print_str += base::i2s(bomb_conf[i]) + ",";
		}
		m_pLogger->debug("PyUtils::bombCtrl conf:%s", print_str.c_str());*/
	}
	else //其他
	{ 
		for(int i = 0; i < split_array.size(); i++)
		{
			stringstream str_in;
    		str_in << split_array[i];
			str_in >> play_info_long[i];
		}
		/*string print_str = "";
		for(int i = 0; i < split_array.size(); i++)
		{
			string r_str = "";
    		stringstream ss;
    		ss <<  play_info_long[i];
    		ss >> r_str;
    		print_str += r_str + ",";
		} 
		m_pLogger->debug("PyUtils::bombCtrl player info:%s", print_str.c_str());*/
	}

	switch(call_type)
	{
		case BOMB_GET: //弹头获取时
		{
			result = BYSSBombGetBomb(play_info_long, change_num);
			break;
		}

		case BOMB_DROP://弹头掉落时
		{
			result = BYSSBombCannotGetBomb(play_info_long, change_num);
			break;
		}

		case BOMB_BETOUT: //消耗金币时
		{
			result = BYSSBombBetout(play_info_long, change_num);
			break;
		}

		case BOMB_INIT_CONF://配置改变时
		{
			BombSetGameInfo(bomb_conf);
			break;
		}
	}
	string result_str = "1";
	if (call_type != BOMB_INIT_CONF)
	{
		result_str = "";
		for(int i = 0; i < split_array.size(); i++)
		{
			string t_str = "";
			stringstream ss;
			ss <<  play_info_long[i];
			ss >> t_str;
			result_str += t_str + ",";
		} 
		result_str += base::i2s(result);
	}
	m_pLogger->debug("PyUtils::bombCtrl result:%s", result_str.c_str());
	return PyString_FromString(result_str.c_str());

}

PyObject * PyUtils::lxGetResult(PyObject *obj, PyObject *args)
{
    PyObject *pResult = PyDict_New();
    char *pPlayerInfo = NULL;
    char *pCtrlInfo = NULL;
    int game_type = 0;
    int bet = 0;
    long long int contribution = 0;
    PyArg_ParseTuple(args, "issil", &game_type, &pPlayerInfo, &pCtrlInfo, &bet, &contribution);
    if(pPlayerInfo == NULL || pCtrlInfo == NULL)
    {
        putDictInt(pResult, "ret", -1);
        return pResult;
    }
    std::vector<std::string> vPlayerInfo;
    std::vector<std::string> vCtrlInfo;
    long long PlayerInfoArr[20] = {0};
    int CtrlInfoArr[4] = {0};
    long long ContributionArr[1] = {0};
    ContributionArr[0] = contribution;
    common_utils::split_string(pPlayerInfo, vPlayerInfo, ",");
    common_utils::split_string(pCtrlInfo, vCtrlInfo, ",");
    for(size_t i = 0; i < vPlayerInfo.size(); ++i)
    {
        PlayerInfoArr[i] = base::s2l(vPlayerInfo[i]);
    }
    for(size_t i = 0; i < vCtrlInfo.size(); ++i)
    {
        CtrlInfoArr[i] = base::s2i(vCtrlInfo[i]);
    }
    int IconArr[15] = {0};
    WC35GameResult(PlayerInfoArr, ContributionArr, bet, IconArr, CtrlInfoArr);
    std::string strPlayerInfo = common_utils::join(PlayerInfoArr, 20, ",");
    std::string strIcons = common_utils::join(IconArr, 15, ",");
    putDictInt(pResult, "ret", 0);
    putDictString(pResult, "playerInfo", strPlayerInfo.c_str());
    putDictString(pResult, "icons", strIcons.c_str());
    putDictInt(pResult, "contribution", ContributionArr[0]);
    return pResult;
}

PyObject * PyUtils::nnOpenCard(PyObject * obj, PyObject * args)
{
	PyObject *pResult = PyDict_New();
	char *pBetInfo = NULL;
	char *pPlayerInfo = NULL;
	int roomId;
	PyArg_ParseTuple(args, "iss", &roomId, &pPlayerInfo, &pBetInfo);
	if (NULL == pPlayerInfo || NULL == pBetInfo)
	{
		putDictInt(pResult, "ret", -1);
		return pResult;
	}

	std::vector<std::string> vPlayerInfo;
	common_utils::split_string(pPlayerInfo, vPlayerInfo, ",");
    long long int PlayerInfoArr[20] = {0};
	int k = 0;
	for (std::vector<std::string>::iterator i = vPlayerInfo.begin(); i != vPlayerInfo.end(); ++i, ++k)
	{
		PlayerInfoArr[k] = base::s2l(*i);
	}

	std::vector<std::string> vBetInfo;
	common_utils::split_string(pBetInfo, vBetInfo, ",");
	long long int BetArr[10] = {0};
	k = 0;
	for (std::vector<std::string>::iterator i = vBetInfo.begin(); i != vBetInfo.end(); ++i, ++k)
	{
		BetArr[k] = base::s2l(*i);
	}

	int cardresult[25] = { 0 };
	int gameresult[5] = { 0 };
	int paybackrate[4] = { 0 };
	m_pLogger->normal("[%s:%d] PyUtils::nnOpenCard bet info:%s\n", __FILE__, __LINE__, pBetInfo);
	BRNiuGameResult(BetArr, PlayerInfoArr, cardresult, gameresult, paybackrate);
	
	std::string strCardResult = common_utils::join(cardresult, 25, ",");

	//int cards_id[25] = { 0 };

 //   common_utils::convert2CardId(cardresult, 25, cards_id, 0);

	std::string strCardsId = common_utils::join(cardresult, 25, ",");
	std::string strGameResult = common_utils::join(gameresult, 5, ",");
	std::string strPayBackRate = common_utils::join(paybackrate, 4, ",");
	std::string strPlayerInfo = common_utils::join(PlayerInfoArr, 20, ",");
	
	m_pLogger->normal("[%s:%d] PyUtils::nnOpenCard result roomId[%d] CardResult:%s, CardsId:%s, GameResult:%s, PayBackRate:%s, PlayerInfo:%s", __FILE__, __LINE__, roomId, strCardResult.c_str(), strCardsId.c_str(), strGameResult.c_str(), strPayBackRate.c_str(), strPlayerInfo.c_str());

	putDictInt(pResult, "ret", 0);
	putDictString(pResult, "cards", strCardsId.c_str());
	putDictString(pResult, "game_result", strGameResult.c_str());
	putDictString(pResult, "pay_back_rate", strPayBackRate.c_str());
	putDictString(pResult, "player_info", strPlayerInfo.c_str());
	return pResult;
}


PyObject * PyUtils::nnOpenCardTest(PyObject * obj, PyObject * args)
{
	PyObject *pResult = PyDict_New();
	char *pBetInfo = NULL;
	char *pPlayerInfo = NULL;
	char *pCardType = NULL;
	int roomId;
	PyArg_ParseTuple(args, "isss", &roomId, &pPlayerInfo, &pBetInfo, &pCardType);
	if (NULL == pPlayerInfo || NULL == pBetInfo)
	{
		putDictInt(pResult, "ret", -1);
		return pResult;
	}

	int card_type[5] = { -1, -1, -1, -1, -1 };

	std::vector<std::string> vPlayerInfo;
	common_utils::split_string(pPlayerInfo, vPlayerInfo, ",");
    long long int PlayerInfoArr[20] = {0};
	int k = 0;
	for (std::vector<std::string>::iterator i = vPlayerInfo.begin(); i != vPlayerInfo.end(); ++i, ++k)
	{
		PlayerInfoArr[k] = base::s2l(*i);
	}

	std::vector<std::string> vBetInfo;
	common_utils::split_string(pBetInfo, vBetInfo, ",");
	long long int BetArr[10] = {0};
	k = 0;
	for (std::vector<std::string>::iterator i = vBetInfo.begin(); i != vBetInfo.end(); ++i, ++k)
	{
		BetArr[k] = base::s2l(*i);
	}

	if (pCardType != NULL)
	{
		std::vector<std::string> vCardType;
		common_utils::split_string(pCardType, vCardType, ",");
		k = 0;
		for (std::vector<std::string>::iterator i = vCardType.begin(); i != vCardType.end(); ++i, ++k)
		{
			card_type[k] = base::s2i(*i);
		}
	}

	int cardresult[25] = { 0 };
	int gameresult[5] = { 0 };
	int paybackrate[4] = { 0 };


	BRNiuGameResultTest(BetArr, PlayerInfoArr, cardresult, gameresult, paybackrate, card_type);
	
	std::string strCardResult = common_utils::join(cardresult, 25, ",");

	int cards_id[25] = { 0 };

    common_utils::convert2CardId(cardresult, 25, cards_id, 0);

	std::string strCardsId = common_utils::join(cards_id, 25, ",");
	std::string strGameResult = common_utils::join(gameresult, 5, ",");
	std::string strPayBackRate = common_utils::join(paybackrate, 4, ",");
	std::string strPlayerInfo = common_utils::join(PlayerInfoArr, 20, ",");

	m_pLogger->debug("[%s:%d] PyUtils::nnOpenCard result roomId[%d] CardResult:%s, CardsId:%s, GameResult:%s, PayBackRate:%s, PlayerInfo:%s", __FILE__, __LINE__, roomId, strCardResult.c_str(), strCardsId.c_str(), strGameResult.c_str(), strPayBackRate.c_str(), strPlayerInfo.c_str());

	putDictInt(pResult, "ret", 0);
	putDictString(pResult, "cards", strCardsId.c_str());
	putDictString(pResult, "game_result", strGameResult.c_str());
	putDictString(pResult, "pay_back_rate", strPayBackRate.c_str());
	putDictString(pResult, "player_info", strPlayerInfo.c_str());
	return pResult;
}

PyObject * PyUtils::nnBetOut(PyObject * obj, PyObject * args)
{
	PyObject *pResult = PyDict_New();
	char *pPlayerInfo = NULL;
	long long gamewin = 0;
	long long playerwin = 0;
	int roomId = 0;
	PyArg_ParseTuple(args, "isll", &roomId, &pPlayerInfo, &gamewin, &playerwin);
	if (NULL == pPlayerInfo)
	{
		putDictInt(pResult, "ret", -1);
		return pResult;
	}
	std::vector<std::string> vPlayerInfo;
	common_utils::split_string(pPlayerInfo, vPlayerInfo, ",");
	long long int PlayerInfoArr[20] = { 0 };
	int k = 0;
	for (std::vector<std::string>::iterator i = vPlayerInfo.begin(); i != vPlayerInfo.end(); ++i, ++k)
	{
		PlayerInfoArr[k] = base::s2l(*i);
	}
	BRBetOut(PlayerInfoArr, gamewin, playerwin);
	std::string strPlayerInfo = common_utils::join(PlayerInfoArr, 20, ",");
	putDictInt(pResult, "ret", 0);
	putDictString(pResult, "player_info", strPlayerInfo.c_str());
	m_pLogger->normal("[%s:%d] PyUtils::nnBetOut result roomId[%d] PlayerInfo:%s", __FILE__, __LINE__, roomId, strPlayerInfo.c_str());
	return pResult;
}

PyObject * PyUtils::nnResetResult(PyObject * obj, PyObject * args)
{
	PyObject *pResult = PyDict_New();
	char *pPlayerInfo = NULL;
	char *pCardResult = NULL;
	char *pGameResult = NULL;
	char *pPayBackRate = NULL;
	long long int gamewin = 0;
	bool bReset = true;
	int roomId;
	PyArg_ParseTuple(args, "issssli", &roomId, &pPlayerInfo, &pCardResult, &pGameResult, &pPayBackRate, &gamewin, &bReset);
	if (NULL == pPlayerInfo || NULL == pCardResult || NULL == pGameResult || NULL == pPayBackRate)
	{
		putDictInt(pResult, "ret", -1);
		return pResult;
	}
	m_pLogger->normal("[%s:%d] PyUtils::nnResetResult gamewin:%lld, reset:%d\n", __FILE__, __LINE__, gamewin, bReset);
	std::vector<std::string> vPlayerInfo;
	common_utils::split_string(pPlayerInfo, vPlayerInfo, ",");
	std::vector<std::string> vCardResult;
	common_utils::split_string(pCardResult, vCardResult, ",");
	std::vector<std::string> vGameResult;
	common_utils::split_string(pGameResult, vGameResult, ",");
	std::vector<std::string> vPayBackRate;
	common_utils::split_string(pPayBackRate, vPayBackRate, ",");

	long long int PlayerInfoArr[20] = { 0 };
	int CardResultArr[25] = { 0 };
	int GameResultArr[5] = { 0 };
	int PayBackRateArr[4] = { 0 };
	int k = 0;
	for (std::vector<std::string>::iterator i = vPlayerInfo.begin(); i != vPlayerInfo.end(); ++i, ++k)
	{
		PlayerInfoArr[k] = base::s2l(*i);
	}
	k = 0;
	for (std::vector<std::string>::iterator i = vCardResult.begin(); i != vCardResult.end(); ++i, ++k)
	{
		CardResultArr[k] = base::s2i(*i);
	}
	k = 0;
	for (std::vector<std::string>::iterator i = vGameResult.begin(); i != vGameResult.end(); ++i, ++k)
	{
		GameResultArr[k] = base::s2i(*i);
	}
	k = 0;
	for (std::vector<std::string>::iterator i = vPayBackRate.begin(); i != vPayBackRate.end(); ++i, ++k)
	{
		PayBackRateArr[k] = base::s2i(*i);
	}


	BRResetNiuGameResult(PlayerInfoArr, CardResultArr, GameResultArr, PayBackRateArr, gamewin, bReset);

	std::string strCardResult = common_utils::join(CardResultArr, 25, ",");

	int cards_id[25] = { 0 };

	common_utils::convert2CardId(CardResultArr, 25, cards_id, 0);

	std::string strCardsId = common_utils::join(cards_id, 25, ",");
	std::string strGameResult = common_utils::join(GameResultArr, 5, ",");
	std::string strPayBackRate = common_utils::join(PayBackRateArr, 4, ",");
	std::string strPlayerInfo = common_utils::join(PlayerInfoArr, 20, ",");

	m_pLogger->normal("[%s:%d] PyUtils::nnResetResult result roomId[%d] CardResult:%s, CardsId:%s, GameResult:%s, PayBackRate:%s, PlayerInfo:%s", __FILE__, __LINE__, roomId, strCardResult.c_str(), strCardsId.c_str(), strGameResult.c_str(), strPayBackRate.c_str(), strPlayerInfo.c_str());

	putDictInt(pResult, "ret", 0);
	putDictString(pResult, "cards", strCardsId.c_str());
	putDictString(pResult, "game_result", strGameResult.c_str());
	putDictString(pResult, "pay_back_rate", strPayBackRate.c_str());
	putDictString(pResult, "player_info", strPlayerInfo.c_str());
	return pResult;
}


PyObject * PyUtils::nnSetParam(PyObject * obj, PyObject * args)
{
	char *data = NULL;
	PyArg_ParseTuple(args, "s", &data);
	if (NULL == data)
	{
		m_pLogger->error("PyUtils::BRNiuGameResult error, param is null");
		return PyBool_FromLong(0);
	}
	std::vector<std::string> vec;
	common_utils::split_string(data, vec, ",");
	int *arr = (int *)malloc(sizeof(int) * vec.size());
	int k = 0;
	for (std::vector<std::string>::iterator i = vec.begin(); i != vec.end(); ++i, ++k)
	{
		arr[k] = base::s2i(*i);
	}
	NiuSetGameinfo(arr);
	free(arr);
	return PyBool_FromLong(0);
}

PyObject * PyUtils::BSGameResultProxy(PyObject * obj, PyObject * args)
{
	PyObject *pResult = PyDict_New();
	
	try
	{	
		long long bsplayerinfo[16] = {0};
		int bsplayerinfoLen = 16;

		long long czgongxian[1] = {0};
		int bet = 0;
		int level = 0;
		bool isNewPlayer = false;
		int iNewPlayer = 0;
		int useCZGXFlag = 1;

		int bsresult[512] = {0};
		int bsresultLen = 512;

		char *szPlayerInfo = NULL;
		int iGongXian = 0;
		std::vector<std::string> vecPlayerInfo;

		PyArg_ParseTuple(args, "siii", &szPlayerInfo, &iGongXian, &bet, &level);

		//m_pLogger->debug("PyUtils::BSGameResult iGongXian:%d, bet:%d, level:%d ", iGongXian, bet, level);
		//m_pLogger->debug("PyUtils::BSGameResult bsresultLen:%d, bsplayerinfoLen:%d ", bsresultLen, bsplayerinfoLen);

		// 玩家参数信息
		if(szPlayerInfo != NULL)
		{
			//m_pLogger->debug("PyUtils::BSGameResult szPlayerInfo=%s ", szPlayerInfo);
			common_utils::split_string(szPlayerInfo, vecPlayerInfo, ",");
			for(int i = 0; i < vecPlayerInfo.size(); ++i)
			{
				bsplayerinfo[i] = base::s2i(vecPlayerInfo[i].c_str());
				//m_pLogger->debug("PyUtils::BSGameResult bsplayerinfo[%d]=%d ", i, bsplayerinfo[i]);
			}
		}
		else
		{
			m_pLogger->debug("PyUtils::BSGameResult szPlayerInfo == NULL ");
		}

		//m_pLogger->debug("PyUtils::BSGameResult iGongXian=%d ", iGongXian);

		// 玩家贡献度信息
		czgongxian[0] = iGongXian;
		
		BSGameResult(bsplayerinfo, czgongxian, bet, level, bsresult);

		std::string retPlayerInfo = common_utils::join(bsplayerinfo, bsplayerinfoLen, ",");
		std::string retResult;
		for(int i = 0; i < bsresultLen; ++i)
		{
			if(bsresult[i] >= 1 and bsresult[i] <= 6)
			{
				retResult += base::i2s(bsresult[i]);
				retResult += ',';
			}
		}

		// 去掉最后一个逗号
		if(retPlayerInfo.size() > 1)
		{
			retPlayerInfo = retPlayerInfo.substr(0, retPlayerInfo.size() -1);
		}
		if(retResult.size() > 1)
		{
			retResult = retResult.substr(0, retResult.size() -1);
		}
		
		putDictInt(pResult, "ret", 0);
		putDictInt(pResult, "gongXian", czgongxian[0]);
		putDictString(pResult, "playerInfo", retPlayerInfo.c_str());
		putDictString(pResult, "gemData", retResult.c_str());
	}
	catch(...)
	{
		putDictInt(pResult, "ret", -1);
		m_pLogger->error("PyUtils::BSGameResult exception...");
	}

	return pResult;
}

PyObject * PyUtils::BSGetMoreResultProxy(PyObject * obj, PyObject * args)
{
	PyObject *pResult = PyDict_New();
	try
	{
		long long bsplayerinfo[16] = {0};
		int bsplayerinfoLen = 16;
		char *szPlayerInfo = NULL;
		std::vector<std::string> vecPlayerInfo;

		int level = 0;

		PyArg_ParseTuple(args, "si", &szPlayerInfo, &level);

		//m_pLogger->debug("PyUtils::BSGetMoreResultProxy level:%d ", level);

		if(szPlayerInfo != NULL)
		{
			//m_pLogger->debug("PyUtils::BSGetMoreResultProxy szPlayerInfo=%s ", szPlayerInfo);
			common_utils::split_string(szPlayerInfo, vecPlayerInfo, ",");
			for(int i = 0; i < vecPlayerInfo.size(); ++i)
			{
				bsplayerinfo[i] = base::s2i(vecPlayerInfo[i].c_str());
				//m_pLogger->debug("PyUtils::BSGetMoreResultProxy bsplayerinfo[%d]=%d ", i, bsplayerinfo[i]);
			}
		}
		else
		{
			m_pLogger->debug("PyUtils::BSGetMoreResultProxy szPlayerInfo == NULL ");
		}


		int moreresult[1] = {0};
		BSGetMoreResult(bsplayerinfo, level, moreresult, 1);

		std::string retPlayerInfo = common_utils::join(bsplayerinfo, bsplayerinfoLen, ",");
		
		// 去掉最后一个逗号
		if(retPlayerInfo.size() > 1)
		{
			retPlayerInfo = retPlayerInfo.substr(0, retPlayerInfo.size() -1);
		}

		putDictInt(pResult, "ret", 0);
		putDictInt(pResult, "gem", moreresult[0]);
		putDictString(pResult, "playerInfo", retPlayerInfo.c_str());
	}
	catch(...)
	{
		putDictInt(pResult, "ret", -1);
		m_pLogger->error("PyUtils::BSGetMoreResult exception...");
	}
	return pResult;
}

PyObject * PyUtils::BSAddBetoutProxy(PyObject * obj, PyObject * args)
{
	PyObject *pResult = PyDict_New();
	try
	{
		long long bsplayerinfo[16] = {0};
		int bsplayerinfoLen = 16;
		char *szPlayerInfo = NULL;
		std::vector<std::string> vecPlayerInfo;

		int outcoin = 0;

		PyArg_ParseTuple(args, "si", &szPlayerInfo, &outcoin);
		
		if(szPlayerInfo != NULL)
		{
			common_utils::split_string(szPlayerInfo, vecPlayerInfo, ",");
			for(int i = 0; i < vecPlayerInfo.size(); ++i)
			{
				bsplayerinfo[i] = base::s2i(vecPlayerInfo[i].c_str());
			}
		}
		else
		{
			m_pLogger->debug("PyUtils::BSAddBetoutProxy szPlayerInfo == NULL ");
		}

		m_pLogger->debug("PyUtils::BSAddBetoutProxy outcoin:%d", outcoin);

		BSAddBetout(bsplayerinfo, outcoin);

		std::string retPlayerInfo = common_utils::join(bsplayerinfo, bsplayerinfoLen, ",");

		// 去掉最后一个逗号
		if(retPlayerInfo.size() > 1)
		{
			retPlayerInfo = retPlayerInfo.substr(0, retPlayerInfo.size() -1);
		}

		putDictInt(pResult, "ret", 0);
		putDictString(pResult, "playerInfo", retPlayerInfo.c_str());
	}
	catch(...)
	{
		putDictInt(pResult, "ret", -1);
		m_pLogger->error("PyUtils::BSAddBetoutProxy exception...");
	}
	return pResult;
}

PyObject * PyUtils::BSGetFinalBonusProxy(PyObject * obj, PyObject * args)
{
	PyObject *pResult = PyDict_New();
	try
	{
		long long bsplayerinfo[16] = {0};
		int bsplayerinfoLen = 16;
		char *szPlayerInfo = NULL;
		std::vector<std::string> vecPlayerInfo;

		PyArg_ParseTuple(args, "s", &szPlayerInfo);
		
		if(szPlayerInfo != NULL)
		{
			common_utils::split_string(szPlayerInfo, vecPlayerInfo, ",");
			for(int i = 0; i < vecPlayerInfo.size(); ++i)
			{
				bsplayerinfo[i] = base::s2i(vecPlayerInfo[i].c_str());
			}
		}
		else
		{
			m_pLogger->debug("PyUtils::BSGetFinalBonusProxy szPlayerInfo == NULL ");
		}

		int bonuschoice[5] = {0};
		int bonuschoiceLen = 5;
		int rewardIndex = BSGetFinalBonus(bsplayerinfo, bonuschoice);

		// 这个留给py脚本处理吧，有什么修改，可以热更
		/*
		for(int i = 0; i < bonuschoiceLen; ++i)
		{
			bonuschoice[i] = bonuschoice[i] / 1000;
		}
		*/

		std::string retPlayerInfo = common_utils::join(bsplayerinfo, bsplayerinfoLen, ",");
		std::string retBonusChoice = common_utils::join(bonuschoice, bonuschoiceLen, ",");
		
		// 去掉最后一个逗号
		if(retBonusChoice.size() > 1)
		{
			retBonusChoice = retBonusChoice.substr(0, retBonusChoice.size() -1);
		}

		if(retPlayerInfo.size() > 1)
		{
			retPlayerInfo = retPlayerInfo.substr(0, retPlayerInfo.size() -1);
		}

		putDictInt(pResult, "ret", 0);
		putDictInt(pResult, "rewardIndex", rewardIndex);
		putDictString(pResult, "bonusChoice", retBonusChoice.c_str());
		putDictString(pResult, "playerInfo", retPlayerInfo.c_str());
	}
	catch(...)
	{
		putDictInt(pResult, "ret", -1);
		m_pLogger->error("PyUtils::BSGetFinalBonusProxy exception...");
	}
	return pResult;
}

PyObject * PyUtils::BSSetGameInfoProxy(PyObject * obj, PyObject * args)
{
	PyObject *pResult = PyDict_New();
	try
	{
		int setarray[16] = {0};
		int setarrayLen = 16;
		char *szConfig = NULL;
		std::vector<std::string> vecConfig;

		PyArg_ParseTuple(args, "s", &szConfig);
		
		if(szConfig != NULL)
		{
			m_pLogger->debug("PyUtils::BSSetGameInfoProxy szConfig:%s", szConfig);
			common_utils::split_string(szConfig, vecConfig, ",");
			for(int i = 0; i < vecConfig.size(); ++i)
			{
				if(i >= setarrayLen)
				{
					break;
				}
				setarray[i] = base::s2i(vecConfig[i].c_str());
			}

			BSSetGameInfo(setarray);
		}
		else
		{
			m_pLogger->debug("PyUtils::BSSetGameInfoProxy szConfig == NULL ");
		}

		for(int i = 0; i < setarrayLen; ++i)
		{
			m_pLogger->debug("PyUtils::BSSetGameInfoProxy setarray[%d]:%d", i, setarray[i]);
		}

		putDictInt(pResult, "ret", 0);
	}
	catch(...)
	{
		putDictInt(pResult, "ret", -1);
		m_pLogger->error("PyUtils::BSSetGameInfoProxy exception...");
	}
	return pResult;
}


PyObject * PyUtils::JadeFieldShootFishResult(PyObject *obj, PyObject *args)
{
	PyObject *pResult = NULL;
	char *pPlayerCtrl = NULL;
	char *pOtherCtrl = NULL;
	PyArg_ParseTuple(args, "ss", &pPlayerCtrl, &pOtherCtrl);

	if ((pPlayerCtrl == NULL) || (pOtherCtrl == NULL ))
	{
		m_pLogger->error("PyUtils::JadeFieldShootFishResult error, parameter is empty(%s-%s)", pPlayerCtrl, pOtherCtrl);
		return pResult;
	}
	m_pLogger->debug("PyUtils::JadeFieldShootFishResult parameter:%s-%s", pPlayerCtrl, pOtherCtrl);
	
	std::vector<std::string> vecPlayerCtrl;
	std::vector<std::string> vecOtherCtrl;
	long long aPlayerCtrl[XMCTRL_FALSECOIN + 1] = {0};
	int aOtherCtrl[XMCTRL_FALSECOIN] = {0};
	
	common_utils::split_string(pPlayerCtrl, vecPlayerCtrl, ",");
	common_utils::split_string(pOtherCtrl, vecOtherCtrl, ",");

	if (vecPlayerCtrl.size() >= (XMCTRL_FALSECOIN + 1))
	{
		for (int i = 0; i < vecPlayerCtrl.size(); i++)
		{
			aPlayerCtrl[i] = base::s2l(vecPlayerCtrl[i]);
		}
	}

	for (int i = 0; i < vecOtherCtrl.size(); i++)
	{
		aOtherCtrl[i] = base::s2i(vecOtherCtrl[i]);
	}


	int nResult = JXCheckFishDead(aPlayerCtrl, aOtherCtrl[0], aOtherCtrl[1], aOtherCtrl[2], aOtherCtrl[3]);
	
	string strRes = "";
	for (int i = 0; i < (XMCTRL_FALSECOIN+1); i++)
	{
		strRes += base::l2s(aPlayerCtrl[i]) + ",";
	}
	strRes += base::i2s(nResult);

	m_pLogger->debug("PyUtils::JadeFieldShootFishResult result:%s", strRes.c_str());
	return PyString_FromString(strRes.c_str());	
}


PyObject * PyUtils::JadeFieldInitCtrl(PyObject *obj, PyObject *args)
{
	char *pConfig = NULL;
	PyArg_ParseTuple(args, "s", &pConfig);

	if (pConfig == NULL)
	{
		m_pLogger->error("PyUtils::JadeFieldInitCtrl error, parameter is empty(%s)", pConfig);
		return PyBool_FromLong(0);
	}
	m_pLogger->debug("PyUtils::JadeFieldInitCtrl parameter:%s", pConfig);

	std::vector<std::string> vecConfig;
	common_utils::split_string(pConfig, vecConfig, ",");
	const int nVecLen = vecConfig.size();
	int aConfig[nVecLen];

	for (int i = 0; i < nVecLen; i++)
	{
		aConfig[i] = base::s2i(vecConfig[i]);
	}
	JXSetCtrlValue(aConfig);
	return PyBool_FromLong(1);
}



PyObject * PyUtils::JadeFieldSetCtrlBetIn(PyObject *obj, PyObject *args)
{
	PyObject *pResult = NULL;
	char *pPlayerCtrl = NULL;
	int nBetinCoin = 0;
	PyArg_ParseTuple(args, "si", &pPlayerCtrl, &nBetinCoin);

	if ((pPlayerCtrl == NULL) || (nBetinCoin <= 0))
	{
		m_pLogger->error("PyUtils::JadeFieldSetCtrlBetIn error, parameter is empty(%s-%d)", pPlayerCtrl, nBetinCoin);
		return pResult;
	}
	m_pLogger->debug("PyUtils::JadeFieldSetCtrlBetIn parameter:%s-%d", pPlayerCtrl, nBetinCoin);

	std::vector<std::string> vecPlarerCtrl;
	common_utils::split_string(pPlayerCtrl, vecPlarerCtrl, ",");
	const int nVecLen = vecPlarerCtrl.size();
	long long aPlayerCtrl[nVecLen];

	for (int i = 0; i < nVecLen; i++)
	{
		aPlayerCtrl[i] = base::s2l(vecPlarerCtrl[i]);
	}
	JXSetBetin(aPlayerCtrl, nBetinCoin);

	string strRes = "";

	for (int i = 0; i < nVecLen; i++)
	{
		strRes += base::l2s(aPlayerCtrl[i]);
		if (i < (nVecLen - 1))
		{
			strRes += ",";
		}
	}

	m_pLogger->debug("PyUtils::JadeFieldSetCtrlBetIn result:%s", strRes.c_str());
	return PyString_FromString(strRes.c_str());	
}



PyObject * PyUtils::skillShootFishResult(PyObject *obj,PyObject *args)
{
	PyObject *pResult = NULL;
	char *pPlayerCtrl = NULL;
	char *pOtherCtrl = NULL;
	char *pConfig = NULL;
	PyArg_ParseTuple(args, "sss", &pPlayerCtrl, &pOtherCtrl, &pConfig);

	if ((pPlayerCtrl == NULL) || (pOtherCtrl == NULL ) || (pConfig == NULL))
	{
		m_pLogger->error("PyUtils::skillShootFishResult error, parameter is empty(%s-%s-%s)", pPlayerCtrl, pOtherCtrl, pConfig);
		return pResult;
	}
	m_pLogger->debug("PyUtils::skillShootFishResult parameter[user ctrl:%s, other ctrl:%s, config:%s", pPlayerCtrl, pOtherCtrl, pConfig);
	
	std::vector<std::string> vecPlayerCtrl;
	std::vector<std::string> vecOtherCtrl;
	std::vector<std::string> vecConfig;
	common_utils::split_string(pPlayerCtrl, vecPlayerCtrl, ",");
	common_utils::split_string(pOtherCtrl, vecOtherCtrl, ",");
	common_utils::split_string(pConfig, vecConfig, ",");

	long long aPlayerCtrl[XMCTRL_FALSECOIN] = {0};
	int aOtherCtrl[XMCTRL_FALSECOIN] = {0};
	int aConfig[XMCTRL_FALSECOIN] = {0};

	int nPlayerCtrlLen = vecPlayerCtrl.size();
	int nOtherLen = vecOtherCtrl.size();
	int nConfigLen = vecConfig.size();

	if (!vecPlayerCtrl.empty())
	{
		for (int i = 0; i < nPlayerCtrlLen; i++)
		{
			aPlayerCtrl[i] = base::s2l(vecPlayerCtrl[i]);
		}
	}

	for (int i = 0; i < nOtherLen; i++)
	{
		aOtherCtrl[i] = base::s2i(vecOtherCtrl[i]);
	}

	for (int i = 0; i < nConfigLen; i++)
	{
		aConfig[i] = base::s2i(vecConfig[i]);
	}


    int nResult = FPCheckFishDead(aPlayerCtrl, aOtherCtrl[0], aOtherCtrl[1], aOtherCtrl[2], aOtherCtrl[3], aConfig);

    string strRes = "";
    for (int i = 0; i < nPlayerCtrlLen; i++)
    {
        strRes += base::l2s(aPlayerCtrl[i]) + ",";
    }
    strRes += base::i2s(nResult);

    m_pLogger->debug("PyUtils::skillShootFishResult result:%s", strRes.c_str());
    return PyString_FromString(strRes.c_str());	
}

PyObject * PyUtils::getSkillShootFishMultiple(PyObject *obj,PyObject *args)
{
    int nType = 0;
    PyArg_ParseTuple(args, "i", &nType);
    m_pLogger->debug("PyUtils::getSkillShootFishMultiple type:%d", nType);
    return PyInt_FromLong(FPGetBigbombfishFourNum(nType));
}



PyObject * PyUtils::setSkillShootFishBetIn(PyObject *obj,PyObject *args)
{
    PyObject *pResult = NULL;
    char *pPlayerCtrl = NULL;
    int nBetinCoin = 0;
    PyArg_ParseTuple(args, "si", &pPlayerCtrl, &nBetinCoin);

    if ((pPlayerCtrl == NULL) || (nBetinCoin <= 0))
    {
        m_pLogger->error("PyUtils::setSkillShootFishBetIn error, parameter is empty(%s-%d)", pPlayerCtrl, nBetinCoin);
        return pResult;
    }
    m_pLogger->debug("PyUtils::setSkillShootFishBetIn parameter:%s-%d", pPlayerCtrl, nBetinCoin);

    std::vector<std::string> vecPlarerCtrl;
    common_utils::split_string(pPlayerCtrl, vecPlarerCtrl, ",");
    const int nVecLen = vecPlarerCtrl.size();
    long long aPlayerCtrl[nVecLen];

    for (int i = 0; i < nVecLen; i++)
    {
        aPlayerCtrl[i] = base::s2l(vecPlarerCtrl[i]);
    }
    FPSetBetin(aPlayerCtrl, nBetinCoin);

    string strRes = "";

    for (int i = 0; i < nVecLen; i++)
    {
        strRes += base::l2s(aPlayerCtrl[i]);
        if (i < (nVecLen - 1))
        {
            strRes += ",";
        }
    }

    m_pLogger->debug("PyUtils::setSkillShootFishBetIn result:%s", strRes.c_str());
    return PyString_FromString(strRes.c_str()); 
}
 PyObject * PyUtils::prepareHotFix(PyObject *obj,PyObject *args)
 {
	 m_pSproxy->prepare_reload();
	 return PyBool_FromLong(1);
 }

PyObject * PyUtils::hotFixDone(PyObject *obj,PyObject *args)
{
	 m_pSproxy->reload_done();
	 return PyBool_FromLong(1);
}

PyObject * PyUtils::getServerId(PyObject *obj, PyObject *args)
{
    int svrId = base::s2i(m_pSproxy->m_confMgr["zeus\\svrInfo\\svrid"]);
    return PyInt_FromLong(svrId);
}


//获取毫秒时间戳
PyObject * PyUtils::getMillTimeStamp(PyObject *obj, PyObject *args)
{
	struct timeval tv;
	gettimeofday(&tv,NULL);
	long lCurTime = tv.tv_sec*1000 + tv.tv_usec/1000;
	return PyInt_FromLong(lCurTime);
}
