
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

#ifdef __DEBUG_MEMMAP__
extern int mmPannel1,mmPannel2;
#endif
extern int lzPannel,pgPannel1,pgPannel2;
kdsNamer *pannels;
init()
{
  if (!enter || !sign || !leave || !kprint)
	return FAIL;
  enter(DBINIT,"Debugger::init");
#ifdef __DEBUG_MEMMAP__
  dbMemmapInit();
#endif
  if (!kalloc || !kfree) {
	sign("kalloc=%x, kfree=%x",kalloc,kfree);
  } else {

	  dbpgInit();
  }
  return intleave(SUCCESS);

}


reset()
{
#ifdef __DEBUG_MEMMAP__
  nfoUnregister("memmap-zoomin",mmPannel1);
  nfoUnregister("memmap-zoomout",mmPannel2);
#endif
  nfoUnregister("paging-viewMap",pgPannel1);
/*  nfoUnregister("paging-viewTable",pgPannel2);*/
  nfoUnregister("lostzone",lzPannel);
  log(KLOG_LOG,0,"all pannels unregistered");
}
