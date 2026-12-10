dependdir := $(shell ls .depend >/dev/null 2>&1)
ifneq ($(dependdir), .depend)
    dependdir := $(shell touch .depend)
endif

CC=g++
GCC=gcc
#COMP_PARA=-g -Wall -c -D__MULITI_THREAD__ -D__DEBUG__ -DNDEBUG -D_LINUX -D_mt  -DMONGO_HAVE_STDINT \
              -DMONGO_HAVE_UNISTD -DMONGO_USE__INT64 -DMONGO_USE_LONG_LONG_INT -DMONGO_BIG_ENDIAN
COMP_PARA=-w -g -Wall -c -D__MULITI_THREAD__ -D__DEBUG__ -DNDEBUG -D_LINUX -D_mt -DMSGPACK_USE_DEFINE_MAP  -Wno-strict-aliasing -Xlinker -export-dynamic #-D_CQ_DEBUG_
CPPFLAGS=-Wno-strict-aliasing -w -Xlinker -export-dynamic
BASE_PATH=/home/share/debug_proxy
LINK_PARA=-Xlinker -export-dynamic #-mt# -pg
INCS=-I/usr/include/mysql/  -I./manager -I../../public2 -I../../public2/proto -I./common/  -I./module -I./protocol -I./protocol/svrcmd/   -I/usr/include/  -I../  -I$(BASE_PATH)/interface/ -I../../engine/ -I/usr/local/include/thrift/ -I/usr/local/include/python2.7/ -I../../public2/csv -I../../by_ctrl/interface/ -I/usr/include/python2.7/
LIBS=-L../../engine/lib -L../../by_ctrl/libs/ -L/usr/local/ssl/lib/  -L/usr/lib64/mysql/  -L/usr/lib64/   -L$(BASE_PATH)/libs -L//usr/local//lib/   -lboost_thread -lboost_filesystem -lboost_program_options  -lboost_system -lboost_wave -lnskernel -lnc -lbase -lmysqlclient -lpthread -lz -lcrypt -lhiredis -lmj_engine -lssl -lmsgpack -lrt -lcrypto -lthrift -lcurl -lpython2.7 -lutil -ljsoncpp -lby_ctrl #-llibboost_filesystem.so.1.52.0 -llibboost_program_options.so.1.52.0 -llibboost_system.so.1.52.0 -lusr/local/lib/libboost_thread.so.1.52.0# -lssl
CSRCS   = $(wildcard common/*.c)  $(wildcard manager/*.c)  $(wildcard module/*.c)  $(wildcard protocol/*.c)  $(wildcard ../../public2/*.c) $(wildcard ../../public2/*.c)  $(wildcard ../../public2/idl/*.c)
CPPSRCS = $(wildcard common/*.cpp)  $(wildcard manager/*.cpp)  $(wildcard module/*.cpp)  $(wildcard protocol/*.cpp) $(wildcard ../../public2/*.cpp) $(wildcard ../../public2/*.cpp)  $(wildcard ../../public2/idl/*.cpp) $(wildcard ../../public2/proto/*.cpp) $(wildcard ../../public2/csv/*.cpp)
COBJS   = $(patsubst %.c, %.o, $(CSRCS))
CPPOBJS = $(patsubst %.cpp, %.o, $(CPPSRCS))
OBJS = $(CPPOBJS)
 
TARGET=../bin/gameserver

all : $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LINK_PARA) -o $@ $^ $(LIBS)

testmongo: testmongo.cpp
	$(CC)  -o $@ $^ $(LIBS) $(INCS)

test: $(TESTOBJS)
	$(CC) $(LINK_PARA) -o test  $^ $(LIBS)
	cp -f $@ ../bin


$(COBJS) : %.o:%.c
	${GCC} ${COMP_PARA} -o $@ $< ${INCS}
	@echo

$(CPPOBJS) : %.o:%.cpp
	${CC} ${COMP_PARA} -o $@ $< $(INCS)
	@echo

#.cpp.o :
#	${CC} ${COMP_PARA} $< ${INCS}

#.c.o :
#	${GCC} ${COMP_PARA} $< ${INCS}

clean:
	@-rm -f $(CPPOBJS) $(COBJS) $(TARGET) $(wildcard ../logs/syslog/*.log)
	@-rm -rf $(wildcard ../logs/daylog/*)
	
cleanlog:
	@-rm -f $(wildcard ../logs/syslog/*.log)
	@-rm -rf $(wildcard ../logs/daylog/*)

depend:
	gcc -E -c $(CFLAGS) $(INCS) -MM *.c >.depend
	g++ -E -c $(CPPFLAGS) $(INCS) -MM *.cpp >>.depend

include .depend





INCS += $(shell pkg-config --cflags jsoncpp)
INCS += -I../../public2/bson
