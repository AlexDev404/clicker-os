
/************************************************************************
 ** Informations display module.                                       **
 **--------------------------------------------------------------------**
 ** Because we experienced very weird crashes when a module is started **
 ** without debug/kalloc functions in KDS system (due to some KDS bug),**
 ** we first check if all "imported" functions are okay ...            **
 ************************************************************************/


#include <api/kernel.api>
#include <sys/global.h>
#include <api/shower.h>
#include <sys/kds.h>

extern int pgPannel1,pgPannel2;
kdsNamer *pannels;
init()
{
  /*  if (!enter || !sign || !leave || !kprint)
      return FAIL;*/
  enter(DBINIT,"Debugger::init");
  dbpgInit();
  return intleave(SUCCESS);

}


reset()
{
  nfoUnregister("paging-viewMap",pgPannel1);
  log(KLOG_LOG,0,"all pannels unregistered");
}
