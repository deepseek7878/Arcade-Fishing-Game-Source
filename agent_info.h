#ifndef __AGENT_INFO_H__
#define __AGENT_INFO_H__

#include <vector>
#include <time.h>
#include <string>
#include "dbmgr.h"
#include "common_def.h"


class GlobalServer;


//全局代理邀请码信息


//表结构
struct STAgentInfo
{
	long agent_code;
	int lv;
	string nick;
	long parent_code; 
	int status;
	string first_bind_did; //20160628 此字段暂时无用
	int updated;
	int created;

	STAgentInfo()
	{
		agent_code = 0;
		lv = 0;
		nick = "";
		parent_code  = 0;
		status = 0;
		updated = 0;
		created = 0;
		first_bind_did = "";
	}
};

class AgentInfo
{
public:
	AgentInfo();

	~AgentInfo();


public:
	void init(GlobalServer *pServer);

	void loadAgentCode();
	
	//6位数的代理邀请码，启动时加载未使用过的到内存，乱序
	void loadCodePool();

	long dispatchAgentCode();

	bool isAgentCodeExist(long lAgentCode);

	//新增邀请码
	long newAgentCode(string strName, int nLv, long lParentCode);

	//策划需求只改昵称和上级邀请码
	int updateAgentCode(long lAgentCode, string strName, long lParentCode);

	void saveAgentCode(long lAgentCode, bool bInsert = false);

	//玩家绑定代理，更新数据
	void bindAgentCode(long lAgentCode, string strBindDid);

	long getAgentCodeByDid(string strBindDid);

	int getAgentCodeLevel(long lAgentCode);

	long getAgentCodeParent(long lAgentCode);

	string getAgentCodeDid(long lAgentCode);

	//加载设备号对应的绑定的邀请码
	void loadDidBindAgentCode();
	

private:
	DBMgr *m_pDbMgr;
	base::Logger *m_pRollLog;
	GlobalServer *m_pServer;

	base::Lock m_lock ;
	//base::Lock m_lockPool ;

	std::vector<long> m_vecCodePool; //待分配的代理码池，程序启动时随机乱序，不按顺序分配

public:
	std::map<long, STAgentInfo> m_mapAgentCode2StAgentInfo; //代理邀请码，对应代理信息
	std::map<string, long> m_mapDid2AgentCode; //key是设备号，value是对应绑定的代理码
	
	};
#endif



