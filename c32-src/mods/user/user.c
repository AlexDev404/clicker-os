/* -- slang -- */
/*****************************************************************
 ** This modules adds the user-level support to the microkernel **
 **-------------------------------------------------------------**
 ** UserLevel is provided by the way of a program loader for the**
 ** default program class and a set of memory objects to support**
 ** it.                                                         **
 **-------------------------------------------------------------**
 ** Initial release: 18.08.01 - second reality                  **
 *****************************************************************/
//#define __MODULE__
#include <api/kernel.api>

#include <sys/global.h>
#include <sys/interrpt.h>
#include <sys/process.h>
//#include <usemod.h>
#include <mem/pager2.h>
#include <syscall.h>
#include <slang.h>
typedef enum syscodes{
  SC_PROC_EXIT,SC_PROC_OPEN,SC_PROC_CLOSE,SC_PROC_FORK,SC_PROC_THREAD,
  SC_PROC_EXEC,SC_PROC_GETPID
} syscodes;

#define WORD(a,b,c,d) a+b*256+c*65536+d*256*65536

void processSyscall();

kdsClient *pidClient;

init()
{
  kStatus ok=FAIL;
  int f;

  enter(DBINIT,"userlevel::init");
  ok=progDoInit() && binDoInit();

  return intleave(ok);

}
    

client("sys.scheduler","default") SchedulerClient;
client("sys.paging","zone") pgZoneClient;
client("sys.paging","cluster") clusterClient;

kdsClient* pidClient;

// note: we should define another policy than "default" for this service!
service("sys.binterpreter","default")
	interface("program",{"check","init"});
end

