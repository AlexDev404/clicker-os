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

/*! \defgroup modpager2 modules.pager2
 *  extensions to the microkernel-embedded paging system.
 *  \see kds://services.sys.paging
 */
#ifdef __OBSOLETE__
#ifdef __PAGER2_REQUIRES_LOCAL_CELL__
//! local cells provider
/*! note that we need one in each address space, but it must be the
 *  very same. But we want a transparent access! aargh! how to do
 *  this ???
 *  Well, clicker introduced the concept of PPO (process private objects?)
 *  that forces a system object to be reallocated at the same address
 *  in each address space, but still residing on a separate physical page.
 *
 *  \see _cellProviderClone
 */
struct cmObject *kolistCellProvider=NULL;

cmInit kolistCmInit={
  KMEM_USER,KMEM_USER,
  sizeof(koList),
  4096,
  16,
};

typedef kStatus (pporeg_fct)(struct ppoEntry *);
typedef void* (ppoalloc_fct)(int);
typedef moClass* (mocln_fct)(moClass*);



//! this is the 'root' (kernel-hosted) CELL memory class, 
/*! it is loaded at module initialization time with the
 *  result of the 'find' command.
 */
moClass *localCellClass;


/*! function used when cloning the address space to keep a
 *  valid pointer into cellProvider. If you really got interrested
 *  by that kind of feature, give a look at the ppoAlloc function.
 *  NOTE that it mught lead to a cloning of the CELLMAN class too!
 */
void _cellProviderClone(struct ppoEntry *pe)
{
  void* x;
  moClass *cellMan;

  enter(DBMEM|DBMISC,"pager2::cellProviderClone");
  sign("allocating private memory...");
  x=ppoAlloc(sizeof(cmObject));
  sign("got %x\n",x);
  if (x!=pe->reference)
    log(KLOG_SEVERE,0,"Cannot recover correct address for cell provider\n"
	"got address %x instead of %x",x,pe->reference);
  else {
    moObject *it;
    sign("cloning CELLMAN memory class...");
    cellMan=moCloneClassDescriptor(localCellClass);
    sign("%x\n",cellMan);
    sign("creating a new cell controler\n");
    it=localCellClass->create(cellMan,&kolistCmInit);
    if (it) {
      sign("copy controller to PPO memory...");
      memcpy(x,it,sizeof(cmObject));
      sign("adjusting pointers...");
      kfree(it);
      sign("done\n");
    }
  }
  leave();
}
#endif
#endif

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
