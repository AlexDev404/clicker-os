/* -- slang -- */
/*********************************************************************
 ** PAGERII enhances the default services of the microkernel pager: **
 **-----------------------------------------------------------------**
 ** - An enhanced "page fault" handler for zero page & copy on write**
 ** - A references counter for each physical page (up to 256 alias) **
 ** - A new interface for memory objects                            **
 **-----------------------------------------------------------------**
 ** Initial release : pype - 27.04.01 - extracted from microkernel  **
 ** Last debug : error status was not correctly forwarded in CLUSTER**
 ** Last Change : pype - 22.04.04 enabling SYS COW                  **
 **   pype - 09.08.04 - removing obsolete kolist code ...           **
 *********************************************************************/

#define __PAGER2__
#define __CLUSTER_C
#include <api/kernel.api>
#include <sys/global.h>

#define __SYS__PAGING_COW_PREFIX(x) cow##x
#include <api/kpaging.api>

#include <mem/moclass.h>
#include <sys/interrpt.h>
#include <mem/cellman.h>
#include <sys/display.h>
#include <x86/cpu.h>

#include <mem/ppos.h>
#include <slang.h>

#include "noexport.h"


//! module initialisation. 
/*! We create the local cell provider and then calling every sub-module
 *  init function.
 */
kStatus init() 
{
  mmPages_t counters;
  //  moObject *it;
  kStatus ok=FAIL;
  int level;

  enter(DBINIT,"pager2::pager2");

  level=0;
  kprint("enabling system Copy On Write support...");
  scr0(CR0_WP);


  level++;
  kprint("ok\ninitialising page frame viewer...");
  anykey();

  kprint("ok\ninitialising page frame counter...");
  if (!(counters=pgCountInit())) goto out;
  level++;

  if (!(ok=pageFrameViewerInit(counters))) goto out;
  level++;
  kprint("testing...");
  if (!(ok=pageFrameViewerTest())) goto out;
  level++;

  kprint("ok\ninitialising address spaces support...");
  if (!(ok=spaceInit())) goto out;
  level++;
  kprint("ok\n");
  anykey();

 out:
  if (!ok) log(KLOG_ERROR,0,"pager2 init failed at internal level %i",level);
  return intleave(ok);
}


server("pager II","sys.paging")
implements("cow")
     method("share") _pgCowShare();
     method("take") _pgCowTake();
     method("map") _pgCowMap();
     method("release") _pgCowRelease();
end

implements("space")
     method("create") _spaceCtor();
     method("destroy") spaceDtor();
end

implements("multiFrameViewer")
     method("map") pfv_Map();
     method("unmap") pfv_Unmap();
     method("replace") pfv_Replace();
     method("rangeMap") pfv_RangeMap();
     method("listMap") pfv_ListMap();
     method("munmap") pfv_mUnmap();
end

end



client("sys.process","pidTable") pidClient=KDS_DEFER_LINK;
client("sys.error","log") logClient;

service("sys.paging","default")
     interface("frameViewer",{"map","unmap","replace"});
     interface("multiFrameViewer",{"rangeMap","listMap","munmap"})
        extends("frameViewer");
     interface("cow",{"share","take","map","release"});
     interface("space",{"create","destroy"});
end
