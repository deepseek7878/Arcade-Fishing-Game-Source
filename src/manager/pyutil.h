#ifndef PY_UTIL_H_

#define PY_UTIL_H_

#include <Python.h>
#include "base/logger.h"
#include "dbmgr.h"
#include <sstream>
#include "async_log.h"
#include "protocolmgr.h"
#include <iostream>

#ifdef __cplusplus
    extern "C" {
#endif




enum LOG_LEVEL
{
	NO_LOG    = 0,
	FATAL_LOG = 1,
	ERROR_LOG = 2,
	NORMAL_LOG = 3,
	DEBUG_LOG  = 4,
};

enum WINCTRL_TYPE
{
  SETBETIN        = 1,
  SETBETOUT       = 2,
  CHECKFISHDEAD   = 3,
  RESETDAYBETOUT  = 4,
  SETCTRLVALUE    = 5,
  ADDQFBASECOIN   = 6,
  DEALWITHEXTRALOTTERY= 7,
  DEALWITHCHARGE      = 8,
  DEALWITHRELIEF      = 9,
  ADDTEMPQF           = 10,
};

class SProxy;
class  PyUtils
{
  public:
    static void init(SProxy *pProxy);
    static PyObject * pyGetPackHeader(PyObject *obj,PyObject *args);
    //根据数据包体打包，返回整个数据包的数据
    //按顺序传入参数:打包类型,CMD,PUID,ext2，seqno,stx 数据指针，长度，
    static PyObject *  pyEncodeByBody(PyObject *obj,PyObject *args);

    static PyObject * pyGetString(PyObject *obj,PyObject *args);
    static PyObject * pyGetInt(PyObject *obj,PyObject *args);

    static void  putDictInt(PyObject *dict,const char *key,int value);
    static void putDictString(PyObject *dict,const char *key,const char *value);

    //游戏中根据用户UID广播功能 这里只实现广播一个或广播全体在线玩家
    static PyObject * broadcastDataToUser(PyObject *obj,PyObject *args);
    //根据conn发送数据
    static PyObject * sendDataToClient(PyObject *obj,PyObject *args);
    //服务器之间的协议
    static PyObject * sendDataToServer(PyObject *obj,PyObject *args); 

    //dbmgr 相关==========
    //写数据库和cache 参数先后顺序：tablename, useridfieldname, userid, keyfielfname, key, insert + cache buffer
    static PyObject * dbmgr_set(PyObject *obj,PyObject *args);
    //从cache和db 读数据 参数先后顺序：tablename, useridfieldname, userid, keyfielfname, key
    static PyObject * dbmgr_get(PyObject *obj,PyObject *args);

    //从cache和db 删除数据 参数先后顺序：tablename, useridfieldname, userid, keyfielfname, key
    static PyObject * dbmgr_remove(PyObject *obj,PyObject *args);

    //写cache 参数先后顺序：tablename, useridfieldname, userid, keyfielfname, key, + cache buffer
    static PyObject * dbmgr_set_cache(PyObject *obj,PyObject *args);
    //从cache 读数据 参数先后顺序：tablename, useridfieldname, userid, keyfielfname, key
    static PyObject * dbmgr_get_cache(PyObject *obj,PyObject *args);

    //从cache 删除数据 参数先后顺序：tablename, useridfieldname, userid, keyfielfname, key
    static PyObject * dbmgr_remove_cache(PyObject *obj,PyObject *args);

    //从cache 根据userid,查找Pf的ip,port
    static PyObject * dbmgr_getPlatformThriftIpPortByUid(PyObject *obj,PyObject *args);

    //玩家进入游戏或者收到大厅服指令后，读取redis，获得破产的控制数值
    static PyObject * getUserBankruptGrant4Ctrl(PyObject *obj,PyObject *args);

    //游戏服读取更新了破产控制数值后，要删掉缓存redis
    static PyObject * removeUserBankruptGrant4Ctrl(PyObject *obj,PyObject *args);

    //游戏服，玩家进入游戏或者收到大厅服指令后，读取redis，获得充值的控制数值
    static PyObject * getUserRecharge4Ctrl(PyObject *obj,PyObject *args);

    //游戏服读取更新了破产控制数值后，要删掉缓存redis
    static PyObject * removeUserRecharge4Ctrl(PyObject *obj,PyObject *args);

    // 开牌
    static PyObject * hhOpenCard(PyObject *obj, PyObject *args);

    //初始化C++ daylog变量，方便Python daylog方面有变动时热更
    static PyObject * initDaylog(PyObject *obj,PyObject *args);
    static PyObject * initSdkDaylog(PyObject *obj,PyObject *args);

    //daylog功能
    static PyObject * recordDayLog(PyObject *obj,PyObject *args);
    static PyObject * recordSdkDayLog(PyObject *obj,PyObject *args);


    //调用C++syslog接口功能,参数(1：normal, 2:debug, 3:error)
    static PyObject * recordSyslog(PyObject *obj,PyObject *args);

    //调用C++syslog接口功能，设置syslog等级
    static PyObject * setSysLogLevel(PyObject *obj,PyObject *args);

    //调用C++捕鱼WinCtrl,参数(1：normal, 2:debug, 3:error)
    static PyObject * byWinCtrl(PyObject *obj,PyObject *args);
    //获取大弹头鱼的倍率
    static PyObject * getBigWarHeadMultiple(PyObject *obj,PyObject *args);
    //获取弹头炸鱼奖励
    static PyObject * getBombFishRewards(PyObject *obj,PyObject *args);

    //获取连接的地址
    static PyObject * getConnIpAddr(PyObject *obj,PyObject *args);

    //用户是否在线
    static PyObject * userIsOnline(PyObject *obj,PyObject *args);

    //弹头控制
    static PyObject * bombCtrl(PyObject *obj, PyObject *args);

    // 宝石迷城：获取游戏区宝石
    static PyObject * BSGameResultProxy(PyObject *obj, PyObject *args);

    // 宝石迷城：获取预备区宝石
    static PyObject * BSGetMoreResultProxy(PyObject *obj, PyObject *args);

    // 宝石迷城：玩家宝石中奖结算时调用，每局调用一次
    static PyObject * BSAddBetoutProxy(PyObject *obj, PyObject *args);

    // 宝石迷城：抽奖
    static PyObject * BSGetFinalBonusProxy(PyObject *obj, PyObject *args);

    // 宝石迷城：游戏设置
    static PyObject * BSSetGameInfoProxy(PyObject *obj, PyObject *args);

	// //这个函数初始化控制模块用到的配置，在使用本控制模块前，需要调用这个接口；同时，配置更新时，也需要调用本接口
	static PyObject * nnOpenCard(PyObject *obj, PyObject *args);

	static PyObject * nnSetParam(PyObject *obj, PyObject *args);

	// //这个函数初始化控制模块用到的配置，在使用本控制模块前，需要调用这个接口；同时，配置更新时，也需要调用本接口
	static PyObject * nnOpenCardTest(PyObject *obj, PyObject *args);
	
	static PyObject * nnBetOut(PyObject *obj, PyObject *args);

	static PyObject * nnResetResult(PyObject *obj, PyObject *args);

    static PyObject * lxGetResult(PyObject *obj, PyObject *args);

    //玩家假金币数据控制处理
    static PyObject * addPlayerPartFalseCoin(PyObject *obj, PyObject *args);

    //玉石场击杀鱼数据接口
    static PyObject * JadeFieldShootFishResult(PyObject *obj, PyObject *args);

    //玉石场数值配置初始化
    static PyObject * JadeFieldInitCtrl(PyObject *obj, PyObject *args);

    //玉石场炮打不存在鱼的数值控制
    static PyObject * JadeFieldSetCtrlBetIn(PyObject *obj, PyObject *args);

    //获取大弹头鱼的倍率
    static PyObject * getJadeBossMultiple(PyObject *obj,PyObject *args);

    //宠物技能击杀大鱼接口
    static PyObject * skillShootFishResult(PyObject *obj,PyObject *args);

    //获取宠物击杀鱼的倍率
    static PyObject * getSkillShootFishMultiple(PyObject *obj,PyObject *args);

    //不使用宠物技能时的数据控制
    static PyObject * setSkillShootFishBetIn(PyObject *obj,PyObject *args);

     //py层热更相关
    static PyObject * prepareHotFix(PyObject *obj,PyObject *args);
    static PyObject * hotFixDone(PyObject *obj,PyObject *args);

    static PyObject * getServerId(PyObject *obj, PyObject *args);

    //获取毫秒时间戳
    static PyObject * getMillTimeStamp(PyObject *obj, PyObject *args);

  private:
    static AsyncSysLogger *m_pLogger;
//	static base::Logger* m_pLogger;
	static SProxy* m_pSproxy;
	static DBMgr*  m_pDbMgr;
  static ProtocolMgr* m_pProtoMgr;
  static char m_bufOut[32*1024];
	static int m_nLenTotal;
};
#ifdef __cplusplus
}
#endif



#endif

