/*****************************************************************
 ** This modules adds the user-level support to the microkernel **
 **-------------------------------------------------------------**
 ** UserLevel is provided by the way of a program loader for the**
 ** default program class and a set of memory objects to support**
 ** it.                                                         **
 **-------------------------------------------------------------**
 ** Initial release: 18.08.01 - second reality                  **
 *****************************************************************/
@plugin "client.pl","symbols.pl"
symbols "process";
client "sys.error":log as log;
client "sys.process":pidTable as pid=KDS_LOCAL_LINK;

#include <sys/args.h>
#include <sys/interrpt.h>
#include <sys/process.h>
//#include <api/kpaging.api>
//#include <sys/syscall.h>

#include "noexport.h"

typedef enum syscodes{
  SC_PROC_EXIT,SC_PROC_OPEN,SC_PROC_CLOSE,SC_PROC_FORK,SC_PROC_THREAD,
  SC_PROC_EXEC,SC_PROC_GETPID
} syscodes;

#define WORD(a,b,c,d) a+b*256+c*65536+d*256*65536

kdsClient *pidClient;
void processSyscall();

kStatus init()
{
  kStatus ok=FAIL;
  //  int f;

  enter(DBINIT,"userlevel::init");
  sign("performing internal initialisations ...");
  anykey();
  ok=kresInit() && execDoInit();
  sign(ok?"ok\n":"failed!\n");
  /* should no longer be needed.
     sign("linking as a client of myself...\n");
     anykey();
     pidClient=kdsAddClient((kdsService*)_kds("services.sys.process").ptr,
     "pidTable",(char*[]){NULL},NULL);
  */

  if (irqInstallHandler) {
	sign("installing SYSCALL handler...\n");
	anykey();
	irqInstallHandler(0x31,processSyscall,3);
	return intleave(ok);
  }
  log(KLOG_ERROR,KERR_NOENT,"cannot find irqInstallHandler");
  return intleave(FAIL);

}

