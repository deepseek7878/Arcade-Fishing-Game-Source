#include "pythonengine.h"
#include "config.h"
#include <Python.h>

using namespace std;


PythonEngine::PythonEngine(AsyncSysLogger* logger)
{
    m_pLogger = logger;
	Py_Initialize();
	m_pLogger->normal("PythonEngine addr:%x", this);
}

PythonEngine::~PythonEngine()
{
    PyEval_ReleaseThread(PyThreadState_Get());
}

bool PythonEngine::loadPythonClass4Cpp()
{
      
    
	  PyRun_SimpleString("import sys");
	  
	  std::string path;
	  path.append("sys.path.append('");
	  path.append(m_path_root);
	  path.append(PATH_PYTHON_SCRIPT);
	  path.append("')");
	  m_pLogger->debug("PythonEngine::loadPython4Cpp:script path==%s",path.c_str());
	  PyRun_SimpleString(path.c_str());

      std::string path1;
	  path1.append("sys.path.append('");
	  path1.append(m_path_root);
	  path1.append(PATH_CONF);
	  path1.append("')");
	  m_pLogger->debug("PythonEngine::loadPython4Cpp:script path1==%s",path1.c_str());
	  PyRun_SimpleString(path1.c_str());


      std::string path2;
	  path2.append("sys.path.append('");
	  path2.append(m_path_root);
	  path2.append(PATH_LUA_SCRIPT);
	  path2.append("')");
	  m_pLogger->debug("PythonEngine::loadPython4Cpp:script path2==%s",path2.c_str());
	  PyRun_SimpleString(path2.c_str());


	  
	  PyObject *pName = PyString_FromString(PYTHON_ENTRY_MOUDLE_NAME);
	  if(pName==NULL)
	  {
		  return false;
	  }
	  m_PyModule = PyImport_Import(pName);
	  Py_DECREF(pName);
	  if(m_PyModule==NULL) 
	  {
		  PyErr_Print();
		  return false;
	  }

	  //python handller ,统一的所有的c++调用python入口
	  m_pPyPythonHandller = PyObject_GetAttrString(m_PyModule,PYTHON_HANDLER);
	  if(!m_pPyPythonHandller)
	  {
		  PyErr_Print();
		  return false;
	  }
      //init,统一的所有的c++调用python初始化入口
	  m_pPyInit = PyObject_GetAttrString(m_PyModule,PYTHON_INIT);
	  if(!m_pPyInit)
	  {
		  PyErr_Print();
		  return false;
	  }

/*
	 m_pPyCmdRegister = PyObject_GetAttrString(m_PyModule,PYTHON_CMDREGISTER);
	 if(!m_pPyCmdRegister)
	 {
		  PyErr_Print();
		  return false;
	 }
	 

     //user
	 m_pPyUserLoad = PyObject_GetAttrString(m_PyModule,PYTHON_USERLOAD);
	 if(!m_pPyUserLoad)
	 {
		 PyErr_Print();
		 return false;
	 }
	 m_pPyUserLogin = PyObject_GetAttrString(m_PyModule,PYTHON_USERLOGIN);
	 if(!m_pPyUserLogin)
	 {
		  PyErr_Print();
		  return false;
	 }
	 m_pPyUserOffline = PyObject_GetAttrString(m_PyModule,PYTHON_USEROFFLINE);
	 if(!m_pPyUserOffline)
	 {
		  PyErr_Print();
		  return false;
	 }

*/

	  
	 /* PyGILState_STATE gstate;
	  gstate = PyGILState_Ensure();
	  PyObject *arg = Py_BuildValue("(i)",this);
	  PyObject *pyResult = PyEval_CallObject(m_PyInit,arg);
	  Py_DECREF(arg);
	  if(!pyResult)
	  {
		  PyErr_Print();
	  }
	  if(pyResult)
		  Py_DECREF(pyResult);
	  PyGILState_Release(gstate);*/
	  return true;

}
	

//定义c侧模块方法供python调用
bool PythonEngine::regClass4Python()
{
   Py_InitModule(PYTHON_SPROXY,SproxyMethods);
   return true;
}



bool PythonEngine::init()
{
	//char buf[1024]={0};
	//get_running_path(buf,1024);
	//m_path_running.append(buf);
	//m_path_root.append(get_root_path(buf,1024));

	PyEval_InitThreads();

	m_path_root = get_exec_base_path();

    regClass4Python();
	loadPythonClass4Cpp();
    m_pLogger->debug("PythonEngine::init:init python ENV succ");

	
	
	callPython_pythonInit();

	int nInit = PyEval_ThreadsInitialized();  //检测线程支持是否开启成功  
    if ( nInit )  
    {  
       PyEval_SaveThread();  //因为调用PyEval_InitThreads成功后，当前线程就拥有了GIL，释放当前线程的GIL，  
    } 

}





	std::string PythonEngine::get_exec_file_path()
	{
#ifdef _WIN32
		char szFile[MAX_PATH + 1];
		::GetModuleFileNameA(NULL, szFile, MAX_PATH);
		return szFile;
#else
		char strdest[_POSIX_PATH_MAX + 1];
		strdest[_POSIX_PATH_MAX] = '\0';
		if(::readlink("/proc/self/exe", strdest, _POSIX_PATH_MAX) < 0){
			if(::readlink("/proc/self/file", strdest, _POSIX_PATH_MAX) < 0)
				return "";
		}
		return strdest;
#endif
	}

	std::string PythonEngine::get_exec_base_path()
	{
		std::string exe_path = get_exec_file_path();
		std::string::size_type pos = exe_path.rfind("/");
		std::string base_path;
		if(pos != std::string::npos){
			if(pos > 0)
				pos = exe_path.rfind("/", pos - 1);
			else
				return "";
			base_path = exe_path.substr(0, pos);
		}else
			base_path = "";
		return base_path;
	}


	void PythonEngine::callPython_pythonHandler(Cpp2PythonContext& context)
	{
		if(!m_pPyPythonHandller)
		{
			m_pLogger->error("PythonEngine::callPython_pythonHandler python handller is empty!!!");
			return;
		}
		PyGILState_STATE gstate;
		gstate = PyGILState_Ensure();
		PyObject *arg = Py_BuildValue("(illis#)",context.type,context.pack,context.connection,context.puid,context.pData,context.dataLen); 
		PyObject *pyResult = PyEval_CallObject(m_pPyPythonHandller,arg);
		Py_DECREF(arg);
		if(!pyResult)
		{
			PyErr_Print();
		}
		if(pyResult)
			Py_DECREF(pyResult);
		PyGILState_Release(gstate);
	}



/*
	void PythonEngine::callPython_registercmd(int cmd)
	{
	  	if(!m_pPyCmdRegister)
		{
			return;
		}
		PyGILState_STATE gstate;
		gstate = PyGILState_Ensure();
		PyObject *arg = Py_BuildValue("i",cmd); 
		PyObject *pyResult = PyEval_CallObject(m_pPyCmdRegister,arg);
		Py_DECREF(arg);
		if(!pyResult)
		{
			PyErr_Print();
		}
		if(pyResult)
			Py_DECREF(pyResult);
		PyGILState_Release(gstate);  
	}
*/


	  //init
   void PythonEngine::callPython_pythonInit()
   {
   	  	if(!m_pPyInit)
		{
			return;
		}
		PyGILState_STATE gstate;
		gstate = PyGILState_Ensure();
		//PyObject *arg = Py_BuildValue("(i)",this); 
		//PyObject *pyResult = PyEval_CallObject(m_pPyInit,arg);
        //test by dingzw
		//char aa[32]="dd\0dd";
        char* pTmp =NULL;
		PyObject *arg = Py_BuildValue("(s#)",pTmp,0); 
		PyObject *pyResult = PyEval_CallObject(m_pPyInit,arg);
		Py_DECREF(arg);
		if(!pyResult)
		{
			PyErr_Print();
		}
		if(pyResult)
		{
			Py_DECREF(pyResult);
		}
		PyGILState_Release(gstate);    
   }
	


