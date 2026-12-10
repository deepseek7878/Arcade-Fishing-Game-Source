#ifndef PYTHONENGINE_H_
#define PYTHONENGINE_H_
#include <iostream>
#include "pyutil.h"
#include "pyinterface.h"
#include "base/logger.h"
#include "nskernel/connection.h"
#include "protocolmgr.h"
#include "async_log.h"


/*
python 调用 C++接口
*/

using namespace std;
enum Cpp2PythonContext_Type
{
	Cpp2PythonData_Type_CMD = 0,            // 协议命令
	Cpp2PythonData_Type_EVENT_LOGIN = 1,    //用户登录
	Cpp2PythonData_Type_EVENT_LOGOUT = 2,   //用户登出
	Cpp2PythonData_Type_SVR_CMD = 3,        //服务器之间的协议
    Cpp2PythonData_Type_EVENT_TIMEOUT = 4,   //业务线程定时器
    Cpp2PythonData_Type_RELOAD = 5   //热更reload
};



//C++传到python的协议内容结构体
struct Cpp2PythonContext
{
    Cpp2PythonContext_Type type; //协议类型
	Connection* connection;  
	ProtocolMgr* pack;          //包体内容
	int   userid;
	int   puid;
	char* pData;
	int dataLen;
	Cpp2PythonContext()
	{
        type = Cpp2PythonData_Type_CMD;
		connection = NULL;
		userid = -1;
		puid = -1;
		pData = NULL;
		pack = NULL;
		dataLen = 0;
	};
};


class PythonEngine
{
public:
//	PythonEngine(base::Logger* logger);
    PythonEngine(AsyncSysLogger *logger);
	~PythonEngine();
	bool init();

   void callPython_pythonHandler(Cpp2PythonContext& context);
   void callPython_pythonInit();

	
private:
	bool  loadPythonClass4Cpp();
	
	bool regClass4Python();
	std::string get_exec_file_path();
	std::string get_exec_base_path();
	

private:
//	base::Logger* m_pLogger;
    AsyncSysLogger *m_pLogger;
	PyObject *m_PyModule; 
    PyObject *m_pPyPythonHandller;
	PyObject *m_pPyInit;
    std::string m_path_running;
    std::string m_path_root;
	
};

#endif
