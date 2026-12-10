#ifndef __AGENT_RANK_MGR_H__
#define __AGENT_RANK_MGR_H__

#include <vector>
#include <map>
#include <time.h>
#include <string>
#include "dbmgr.h"
#include "proto_20000_rank.h"
#include "common_def.h"

class GlobalServer;

struct AgentRankData
{
	AgentRankData()
	{}

	~AgentRankData()
	{
		items.clear();
	}

	long agent_code; //代理码
	int uid;
	int level;
	int vip;
	std::string nick;
	std::string facelook;
	std::string sign;
	time_t tt;
	int start_time;
	int end_time;
	std::map<int, long> items;
	MSGPACK_DEFINE(agent_code, uid, level, vip, nick, facelook, sign, tt, items, start_time, end_time);
};

#define RANK_TYPE_JB 3		 				// 金币榜
#define RANK_TYPE_DT 7		 				// 弹头榜
#define RANK_TYPE_MATERIAL 13     // 材料榜


typedef bool(*AgentCmpFunc)(const AgentRankData &r1, const AgentRankData &r2);

class AgentRank
{
public:
	AgentRank(long lnAgentCode,int type, AgentCmpFunc func, GlobalServer *pServer);

	virtual ~AgentRank();

public:
	virtual int add(const AgentRankData &rd);

	virtual void getRankList(std::vector<proto20rank::proto_rank_data> &v1, std::vector<proto20rank::proto_rank_data> &v2) = 0;

	virtual int filter();

	virtual int fresh(time_t now);

	virtual void init();

	virtual int getRankSize();

public:
	int getType();

    void setType(int type);

	long getAgentCode();

	void setAgentCode(long lnAgentCode);

	void setAgentRankType();

	long getAgentRankType();

	void serialize(std::string &str);

	void unserialize(const std::string &real_data, const std::string &show_data);

	void setInsertFlag(bool flag);

	bool needInsert();

	void sort();
	
	int getNextFreshTime();

	void setRankIndex(const int &nMin, const int &nMax);
	
	int getTopRank();

	void setUid(const int &nUid);

	int getCurRankSize();

	//------------同步圣手排行修改begin，add by mzb 20190605
	void printRank(bool bOnlyReal = true);

	//20190529改成写mysql，每个排行榜自己写
	void saveRank();
	void saveRank(int nType, bool isSaveInDb = false);

	//20190529改成写mysql，每个排行榜自己写
	//发榜的时候把榜单写到历史表，可供查询
	void saveRankHistory();

	void initFromDB();

	//发榜后清除数据库的榜单数据
	void clearRankDB();
	//------------end------------
private:
	void serialize(int type, std::string &data);
	void unserialize(int type, const std::string &data);

	void print();

	//同步圣手排行修改， add by mzb 20190605
	void readFromDb(int nType, int nSortNo);

private:
	int m_type;
	int m_insert;
	AgentCmpFunc m_cmp;
	long m_lnAgentCode;
	long m_lnAgentRankType;
protected:
	int m_nRankMin;
	int m_nRankMax;
	int m_nTopRank;
	int m_uid;
	int m_next_fresh;
	GlobalServer *m_pServer;
	std::vector<AgentRankData> m_real;
	std::vector<AgentRankData> m_show;
	std::map<int, int> m_userRank;
	std::vector<int> m_clientRank;
};

// 金币排行榜
class JBAgentRank : public AgentRank
{
public:
	JBAgentRank(long lnAgentCode,AgentCmpFunc func, GlobalServer *pServer);
	~JBAgentRank();

public:
	int add(const AgentRankData &rd);

	void getRankList(std::vector<proto20rank::proto_rank_data> &v1, std::vector<proto20rank::proto_rank_data> &v2);
};

// 弹头排行榜
class DTAgentRank : public AgentRank
{
public:
	DTAgentRank(long lnAgentCode,AgentCmpFunc func, GlobalServer *pServer);

	~DTAgentRank();

public:
	int add(const AgentRankData &rd);

	void getRankList(std::vector<proto20rank::proto_rank_data> &v1, std::vector<proto20rank::proto_rank_data> &v2);
};


// 材料排行榜
class CLAgentRank : public AgentRank
{
public:
	CLAgentRank(long lnAgentCode,AgentCmpFunc func, GlobalServer *pServer);

	~CLAgentRank();

public:
	int add(const AgentRankData &rd);

	void getRankList(std::vector<proto20rank::proto_rank_data> &v1, std::vector<proto20rank::proto_rank_data> &v2);
};


class AgentRankMgr
{
public:
	AgentRankMgr();

	~AgentRankMgr();

private:
	AgentRankMgr(const AgentRankMgr &rhs);

	AgentRankMgr &operator=(const AgentRankMgr &rhs);

public:
	void init(base::FileConfig &confMgr, base::Logger *pLogger, GlobalServer *pServer);

	void fresh(time_t now);

	void add(const AgentRankData &rd);

	void getRankList(long    lnAgentCode, int type, std::vector<proto20rank::proto_rank_data> &v1, std::vector<proto20rank::proto_rank_data> &v2);

	void reload();

	void setRankIndex(long    lnAgentCode, const int nType, const int &nMin, const int &nMax);

	int getTopRank(long    lnAgentCode, const int nType);

	void setUid(long    lnAgentCode, const int nType, const int &nUid);

	int getRankSize(long    lnAgentCode, const int nType);

private:
	AgentRank *createRank(long    lnAgentCode, int type, AgentCmpFunc func, GlobalServer *pServer);

	AgentRank *getRank(long   lnAgentCode ,int type);

	AgentCmpFunc getAgentCmpFunc(int type);

	void setRank(long   lnAgentCode ,int type, AgentRank * pRank);

	void saveRank(AgentRank *p);

	void printRankInfo();//test

private:
	DBMgr *m_pDbMgr;
	base::Logger *m_pRollLog;
	GlobalServer *m_pServer;
	std::map<long, std::map<int, AgentRank *> > m_ranks; //key是代理码 key2是排行榜类型 value2是排行榜指针

	int m_nSaveDBTime;//排行榜入库时间
};
#endif

