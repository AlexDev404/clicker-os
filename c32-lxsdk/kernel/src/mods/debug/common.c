/* -- slang -- */
/************************************************************************
 ** Informations display module.                                       **
 **--------------------------------------------------------------------**
 ** Because we experienced very weird crashes when a module is started **
 ** without debug/kalloc functions in KDS system (due to some KDS bug),**
 ** we first check if all "imported" functions are okay ...            **
 ************************************************************************/


//#define __MODULE__
#include <api/kernel.api>
 
#include <sys/global.h>
#include <api/shower.h>
#include <slang.h>
extern int kdsPannel;
extern int tblPannel;
extern int dbPannel;
//kdsNamer *pannels;
init()
{
#ifdef __MODULE__
  if (!enter || !sign || !leave || !kprint)
	return FAIL;
#endif
  enter(DBINIT,"Debugger::init");
  sign("code32a = %x",code32a);
  dbDebugInit();
  dbknInit();
#ifdef __MODULE__
  if (!kalloc || !kfree) {
	sign("kalloc=%x, kfree=%x",kalloc,kfree);
  } else {
#endif
	  dbtblInit();
#ifdef __MODULE__
  }
#endif
  return intleave(SUCCESS);

}


reset()
{
  nfoUnregister("kds",kdsPannel);
  nfoUnregister("segments",tblPannel);
  nfoUnregister("debug",dbPannel);
  log(KLOG_LOG,0,"all pannels unregistered");
}


client("display","box") boxClient;
client("sys.showinfo","basic") nfoClient;
client("sys.error","log") logClient;
