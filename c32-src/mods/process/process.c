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
#include <api/kernel.api>
#include <sys/kvars.h>

#include <sys/global.h>
#include <sys/args.h>
#include <sys/interrpt.h>
#include <sys/process.h>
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
#ifdef __OLD_MODSTYLE__
  _init();
#endif
  sign("performing internal initialisations ...");
  anykey();
  ok=kresInit() && execDoInit();
  sign(ok?"ok\n":"failed!\n");

  sign("linking as a client of myself...\n");
  anykey();
  pidClient=kdsAddClient((kdsService*)_kds("services.sys.process").ptr,
			 "pidTable",(char*[]){NULL},NULL);


  if (irqInstallHandler) {
	sign("installing SYSCALL handler...\n");
	anykey();
	irqInstallHandler(0x31,processSyscall,3);

	sign("testing SYSCALL handler...\n");
	syscall0(0,SC_PROC_FORK);
	f=syscall2(0,SC_PROC_OPEN,WORD('F','I','L','E'),(int)"Hello.World");
	if (f) syscall1(0,SC_PROC_CLOSE,f);

	return intleave(ok);
  }
  log(KLOG_ERROR,KERR_NOENT,"cannot find irqInstallHandler");
  return intleave(FAIL);

}

client("sys.error","log") logClient;
client("sys.paging","cluster") clusterClient;
kdsClient* pidClient;

// note: we should define another policy than "default" for this service!
service("sys.binterpreter","default")
	interface("program",{"check","init"});
end

#include <sys/svcstruc.h>
// the client stub...
void log(kErrlevel lvl, kError code,char *format,...)
{
  va_list args;
  logLogMsg m;
  va_start(args,format);
  m=(logLogMsg){lvl,code,format,args};
  kdsInvoque(logClient,1,&m);
}


