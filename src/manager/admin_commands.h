/* 
 * File:   admin_commands.h
 * Author: Administrator
 *
 * Created on 2012年7月4日, 下午9:13
 */
 

#include <stdio.h>
#include "sproxy.h"
#include "processor.h"
//#include "actor.h"
#include "user.h"
#include "base/utils.h"
#include "dbmgr.h"
#include "encoder.h"


#ifndef ADMIN_COMMANDS_H
#define	ADMIN_COMMANDS_H

using namespace std;

namespace admin 
{
   void admin_test(void* para,int argc, char **argv, std::ostream& os); 

   void reload_conf(void* para,int argc, char **argv, std::ostream& os);
   void stats(void* para, int argc, char**argv, std::ostream& os);


};

#endif	/* ADMIN_COMMANDS_H */

