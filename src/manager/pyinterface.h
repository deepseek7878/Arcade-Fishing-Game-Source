#ifndef __PY_INTERFACE_HPP__
#define __PY_INTERFACE_HPP__
#include "pyutil.h"


//python调用C++接口名字定义词典
static PyMethodDef SproxyMethods[] = {
    {
        "pyGetPackHeader",PyUtils::pyGetPackHeader,METH_VARARGS,""
    },
    {
        "sendDataToClient",PyUtils::sendDataToClient,METH_VARARGS,""
    },
	{
		"encodeDataByBody",PyUtils::pyEncodeByBody,METH_VARARGS,""
	},
	{
		"broadcastDataToUser", PyUtils::broadcastDataToUser, METH_VARARGS, ""
	},
	{
		"dbmgr_set", PyUtils::dbmgr_set, METH_VARARGS, ""
	},
	{
		"dbmgr_get", PyUtils::dbmgr_get, METH_VARARGS, ""
	},
	{
		"dbmgr_remove", PyUtils::dbmgr_remove, METH_VARARGS, ""
	},
	{
		"dbmgr_set_cache", PyUtils::dbmgr_set_cache, METH_VARARGS, ""
	},
	{
		"dbmgr_get_cache", PyUtils::dbmgr_get_cache, METH_VARARGS, ""
	},
	{
		"dbmgr_remove_cache", PyUtils::dbmgr_remove_cache, METH_VARARGS, ""
	},
	{
		"dbmgr_getPlatformThriftIpPortByUid", PyUtils::dbmgr_getPlatformThriftIpPortByUid, METH_VARARGS, ""
	},
	{
		"getUserBankruptGrant4Ctrl", PyUtils::getUserBankruptGrant4Ctrl, METH_VARARGS, ""
	},
	{
		"removeUserBankruptGrant4Ctrl", PyUtils::removeUserBankruptGrant4Ctrl, METH_VARARGS, ""
	},
	{
		"getUserRecharge4Ctrl", PyUtils::getUserRecharge4Ctrl, METH_VARARGS, ""
	},
	{
		"removeUserRecharge4Ctrl", PyUtils::removeUserRecharge4Ctrl, METH_VARARGS, ""
	},
	{
		"hhOpenCard", PyUtils::hhOpenCard, METH_VARARGS, ""
	},
	{
		"init_daylog", PyUtils::initDaylog, METH_VARARGS, ""
	},
	{
		"init_sdk_daylog", PyUtils::initSdkDaylog, METH_VARARGS, ""
	},
	{
		"record_daylog", PyUtils::recordDayLog, METH_VARARGS, ""
	},
	{
		"record_sdk_daylog", PyUtils::recordSdkDayLog, METH_VARARGS, ""
	},
	{
		"record_syslog", PyUtils::recordSyslog, METH_VARARGS, ""
	},
	{
		"byWinCtrl", PyUtils::byWinCtrl, METH_VARARGS, ""
	},
	{
		"get_warhead_fish_multiple", PyUtils::getBigWarHeadMultiple, METH_VARARGS, ""
	},
	{
		"get_usr_ipaddr", PyUtils::getConnIpAddr, METH_VARARGS, ""
	},
	{
		"user_is_online", PyUtils::userIsOnline, METH_VARARGS, ""
	},
	{
		"set_rolllog_level", PyUtils::setSysLogLevel, METH_VARARGS, ""
	},
	{
		"bomb_ctrl", PyUtils::bombCtrl, METH_VARARGS, ""
	},
	{
		"send_data_to_server", PyUtils::sendDataToServer, METH_VARARGS, ""
	},
	{
		"get_bomb_fish_rewards", PyUtils::getBombFishRewards, METH_VARARGS, ""
	},
	{
		"nn_open_card", PyUtils::nnOpenCard, METH_VARARGS,""
	},
    {
        "lx_get_result", PyUtils::lxGetResult, METH_VARARGS, ""
    },
	{
		"nn_open_card_test", PyUtils::nnOpenCardTest, METH_VARARGS,""
	},
	{
		"BSGameResult", PyUtils::BSGameResultProxy, METH_VARARGS,""
	},
	{
		"BSGetMoreResult", PyUtils::BSGetMoreResultProxy, METH_VARARGS,""
	},
	{
		"BSAddBetout", PyUtils::BSAddBetoutProxy, METH_VARARGS,""
	},
	{
		"BSGetFinalBonus", PyUtils::BSGetFinalBonusProxy, METH_VARARGS,""
	},
	{
		"BSSetGameInfo", PyUtils::BSSetGameInfoProxy, METH_VARARGS,""
	},
	{
		"nn_set_param", PyUtils::nnSetParam, METH_VARARGS,""
	},
	{
		"nn_bet_out", PyUtils::nnBetOut, METH_VARARGS,""
	},
	{
		"nn_reset_result", PyUtils::nnResetResult, METH_VARARGS,""
	},
	{
		"update_player_false_coin_ctrl", PyUtils::addPlayerPartFalseCoin, METH_VARARGS,""
	},
	{
		"jade_field_shoot_fish_result", PyUtils::JadeFieldShootFishResult, METH_VARARGS,
	},
	{
		"jade_field_init_ctrl", PyUtils::JadeFieldInitCtrl, METH_VARARGS,
	},
	{
		"jade_field_set_ctrl_bet_in", PyUtils::JadeFieldSetCtrlBetIn, METH_VARARGS,
	},
	{
		"get_jade_boss_multiple", PyUtils::getJadeBossMultiple, METH_VARARGS,
	},
	{
		"skill_shoot_fish_result", PyUtils::skillShootFishResult, METH_VARARGS,
	},
	{
		"get_skill_shoot_fish_multiple", PyUtils::getSkillShootFishMultiple, METH_VARARGS,
	},
	{
		"set_skill_shoot_fish_betin", PyUtils::setSkillShootFishBetIn, METH_VARARGS,
	},
    {
		"prepare_hotfix", PyUtils::prepareHotFix, METH_VARARGS,
	},
	{
		"hotfix_done", PyUtils::hotFixDone, METH_VARARGS,
	},
    {
        "get_svr_id", PyUtils::getServerId, METH_VARARGS,
    },
	{
        "get_million_timestamp", PyUtils::getMillTimeStamp, METH_VARARGS,
    },
	{
      NULL,NULL,0,NULL
	}
};


#endif
