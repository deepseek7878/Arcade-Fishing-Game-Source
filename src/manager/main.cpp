
#include "svc.h"
#include "base/utils.h"
#include <string.h>
#include <iostream>
#include "zlib.h"

using namespace std;
using namespace base;

GHANDLE * _p = NULL;

//处理热更新
void sigusr1_handle( int iSigVal )
{
	svc_reload(_p);
	signal(SIGUSR1, sigusr1_handle);
}


void sigterm_handle( int iSigVal )
{
	svc_quit(_p); 
	//signal(SIGTERM, sigterm_handle);
}


void test_compress()
{
	int err;
	Byte compr[200], uncompr[200];	  // big enough
	uLong comprLen, uncomprLen = 200;
	const char* hello = "12345678901234567890123456789012345678901234567890";	
	uLong len = strlen(hello) + 1;
	comprLen  = sizeof(compr) / sizeof(compr[0]);
	err = compress(compr, &comprLen, (const Bytef*)hello, len);
	if (err != Z_OK) 
	{
		cerr << "compess error: " << err << '\n';
		exit(1);
	}
	cout << "orignal size: " << len << " , compressed size : " << comprLen << '\n';
	err = uncompress(uncompr, &uncomprLen, compr, comprLen);
	if (err != Z_OK)
	{
		cerr << "uncompess error: " << err << '\n';
		exit(1);
	}
	cout << "orignal size: " << len << " , uncompressed size : " << uncomprLen << '\n';
	if (strcmp((char*)uncompr, hello)) 
	{
		cerr << "BAD uncompress!!!\n";
		exit(1);
	} 
	else 
	{
		cout << "uncompress() succeed: \n" << (char *)uncompr;
	}
}

/*
------------------
可以使用信号进行热更和退出程序
热更：kill -SIGUSR1 pid   或者 kill -10 pid （kill -s 查看SIGUSR1对应的数字，具体根据操作系统而定)
优雅退出：即保存所有数据之后再踢出用户  kill pid 
-----------------
*/
int main(int argc, char **argv)
{
	char version[128];
	unsigned versionsize = sizeof(version);
	char errormsg[4096];
	unsigned msgsize = sizeof(errormsg);
	svc_version(version, versionsize);
	if(argc<2 || strcasecmp(argv[1],"HELP")==0)
	{
		cout << "Usage: " << argv[0] << " configfile" << endl;
		exit(1);
	} 
	if(argc<3 || strcasecmp(argv[2],"debug")!=0) 
	{
		Daemon();
	}
  
    //热更新事件reload
	signal(SIGUSR1, sigusr1_handle);
	//该信号会优雅退出：即保存所有数据之后再踢出用户
	signal(SIGTERM, sigterm_handle);

	_p = svc_create(argv[1], errormsg, msgsize);
	if(_p == NULL)
	{
		cerr << errormsg << endl;
		exit(-1);
	}

	svc_run(_p);
	svc_destory(_p);
	_p = NULL;
	return 0;
}


