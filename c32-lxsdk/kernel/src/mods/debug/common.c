/* -- slang -- */
/************************************************************************
 ** Informations display module.                                       **
 **--------------------------------------------------------------------**
 ** Because we experienced very weird crashes when a module is started **
 ** without debug/kalloc functions in KDS system (due to some KDS bug),**
 ** we first check if all "imported" functions are okay ...            **
 ************************************************************************/

#include <api/kernel.api>
#include <sys/global.h>
#define __SYS__SHOWINFO_BASIC_PREFIX(x) nfo##x
#include <api/display.api>
#include <slang.h>
#include "noexport.h"

kStatus init()
{
  kStatus ok=SUCCESS;
  enter(DBINIT,"Debugger::init");
  sign("code32a = %x",code32a);
  ok=ok&&(dbDebugInit()!=-1);
  ok=ok&&(dbknInit()!=-1);
  ok=ok&&(dbtblInit()!=-1);
  return intleave(ok);

}


kStatus reset()
{
  nfo_unregister("kds",kdsPannel);
  nfo_unregister("segments",tblPannel);
  nfo_unregister("debug",dbPannel);
  log(KLOG_LOG,0,"all pannels unregistered");
  return intleave(SUCCESS);
}


client("display","box") printClient;
client("sys.showinfo","basic") nfoClient;
client("sys.error","log") logClient;
