/************************************************************************
 ** Informations display module.                                       **
 **--------------------------------------------------------------------**
 ** Because we experienced very weird crashes when a module is started **
 ** without debug/kalloc functions in KDS system (due to some KDS bug),**
 ** we first check if all "imported" functions are okay ...            **
 ************************************************************************/
@plugin "client.pl"
client "sys.showinfo":basic as nfo;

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
  nfoUnregister("kds",kdsPannel);
  nfoUnregister("segments",tblPannel);
  nfoUnregister("debug",dbPannel);
  log(KLOG_LOG,0,"all pannels unregistered");
  return intleave(SUCCESS);
}
