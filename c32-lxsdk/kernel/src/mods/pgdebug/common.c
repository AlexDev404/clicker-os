
/************************************************************************
 ** Informations display module.                                       **
 **--------------------------------------------------------------------**
 ** Because we experienced very weird crashes when a module is started **
 ** without debug/kalloc functions in KDS system (due to some KDS bug),**
 ** we first check if all "imported" functions are okay ...            **
 ************************************************************************/

#define __SYS__SHOWINFO_BASIC_PREFIX(x) nfo##x

#include <api/kernel.api>
#include <sys/global.h>
#include <api/display.api>
#include <sys/kds.h>

extern int pgPannel1,pgPannel2;
kdsNamer *pannels;
kStatus init()
{
  /*  if (!enter || !sign || !leave || !kprint)
      return FAIL;*/
  enter(DBINIT,"Debugger::init");
  dbpgInit();
  return intleave(SUCCESS);

}


kStatus reset()
{
  nfo_unregister("paging-viewMap",pgPannel1);
  log(KLOG_LOG,0,"all pannels unregistered");
  return SUCCESS;
}
