/*****************************************************************
 ** This modules adds the user-level support to the microkernel **
 **-------------------------------------------------------------**
 ** UserLevel is provided by the way of a program loader for the**
 ** default program class and a set of memory objects to support**
 ** it.                                                         **
 ** This module is actually the 'native Clicker Execution Env.  **
 **-------------------------------------------------------------**
 ** Initial release: 18.08.01 - second reality                  **
 ** Last Changes : 15.02.05 -- adding KDS sysresources          **
 *****************************************************************/

@plugin "client.pl"
using "sys.binterpreter":program as prog;


#include <sys/interrpt.h>
#include <sys/process.h>
#include <syscall.h>
#include "noexport.h"

extern struct kresClass __kr_kdsName_class;
extern struct kresClass __kr_kdsStub_class;

kStatus init()
{
  kStatus ok=FAIL;

  enter(DBINIT,"userlevel::init");
  ok=progDoInit() && binDoInit();

  kresClassRegister("KNAM", &__kr_kdsName_class);
  kresClassRegister("KSRV", &__kr_kdsStub_class);

  return intleave(ok);

}
