
/************************************************************************
 ** Informations display module.                                       **
 **--------------------------------------------------------------------**
 ** Because we experienced very weird crashes when a module is started **
 ** without debug/kalloc functions in KDS system (due to some KDS bug),**
 ** we first check if all "imported" functions are okay ...            **
 ************************************************************************/


#define __MODULE__
#include <sys/global.h>
#include <sys/showinfo.h>
#include <usemod.h>

extern int kdsPannel,tblPannel,dbPannel;
kdsNamer *pannels;
init()
{
  if (!enter || !sign || !leave || !kprint)
	return FAIL;
  enter(DBINIT,"Debugger::init");

  dbDebugInit();
  dbknInit();

  if (!kalloc || !kfree) {
	sign("kalloc=%x, kfree=%x",kalloc,kfree);
  } else {
	  dbtblInit();
  }
  return intleave(SUCCESS);

}


reset()
{
  nfoUnregister("kds",kdsPannel);
  nfoUnregister("segments",tblPannel);
  nfoUnregister("debug",dbPannel);
  log(KLOG_LOG,0,"all pannels unregistered");
}
