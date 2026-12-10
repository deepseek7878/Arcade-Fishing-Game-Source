/*
   所有命令的 基类，所有的处理命令都继承该类
 */
#ifndef __CMD_H__
#define __CMD_H__
#include <string>
#include <map>
#include <stdexcept>
#include <msgpack.hpp>
#include "errorcode.h"

using namespace std;

class Processor;
class Connection;
class ProtocolMgr;

namespace GlobalCmd
{
	enum 
	{
		CDKeyCheck = 3600,
		CDKeyUsed = 3601,
	};
};

class GameUserInfo;

struct Context
{
	Processor* process;
	Connection* connection;
	ProtocolMgr* pack; 
	int   userid;
	int   puid;
	GameUserInfo* pGameUserInfo;
	Context()
	{
		process = NULL;
		connection = NULL;
		pack = NULL;
		userid = -1;
		puid = -1;
		pGameUserInfo = NULL;
	};
};

class CmdException
{
	public:
		CmdException(const char * error_text):m_strError(error_text){}
		~CmdException() throw(){}
		const char * what(void) const throw(){ return m_strError.c_str();}
		const char * getErrMsg() const { return m_strError.c_str(); }
	private:
		string m_strError;
};

struct  SvrCmd
{
	enum SvrCommand
	{
		RegGS = 1,
		Keep ,
	};
	enum ChatSysCommand
	{
		ChatMsg = 101,
		ServerMsg,
		UploadOnLinePlayer,
		UploadOffLinePlayer,
		UploadAllPlayer,
		CheckPuid,
		DispatchUID,
		GetUserInfo = 108,
		SetUserInfo = 109,
		GetStrikeInfo = 110,   
		GetUidByName = 111,
		GetFactionTechAddtion = 112,
		GetFightValue = 113,
		SetItem = 114,
		GetAllOnlineUId = 115,
	};


	enum PackType
	{
		server =0,
		client
	};

};

class Cmd
{
	public:
		enum command 
		{
			Hello = 10000,
			GM = 10001,
			SetBlackList = 20000,  //平台设置黑名单
			SetRedPacketState = 20001, //平台设置红包开关
			SetGameConf = 20002,   //设置

			EnterGame = 3, //进入游戏
			BetOn = 4, //押注
			GetUserResultLog   = 7, //获取用户游戏记录
			GetGameResultLog   = 8, //获取游戏结果记录 

			//小猫钓鱼
			BroadcastBetOnStateC = 1005, //广播押注的情况
			BroadcastGameStateC  = 1006, //广播游戏状态
			
			//好运连连
			BroadcastBetOnStateL = 2005, //广播押注的情况
			BroadcastGameStateL  = 2006, //广播游戏状态

			//夹娃娃
			PrizeClaw = 3001,  //抓娃娃
			BroadcastUserAward = 3002, //广播用户大奖

			//疯狂动物园
			BroadcastNewUser  = 4001, //广播新用户
			BroadcastGameNewData = 4002, //广播新数据及游戏用户状态
			CatchAnimal = 4003,  //捕捉动物

		};

		Cmd(){};
		virtual ~Cmd(){};
		virtual void handle(Context* ct)throw (CmdException)=0;
		virtual int encode(char* dataOut,const int nMaxLen) throw (CmdException)= 0;
		virtual int decode(const char* dataIn,const int nLenIn)throw (CmdException)  = 0;
		void send();
	private:
		char m_error_text[256];
};



#endif

