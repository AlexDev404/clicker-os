/* -- slang -- */
/*****************************************************************
 * GEneral allocator KALLOC                                     **
 * No index techniques to find addresses                        **
 *--------------------------------------------------------------**
 * Initial release: Pype - 6.10.00                              **
 * Last Debug: Pype - 10.10.00 : bad shifts in loops            **
 * Last Change: Pype- 10.10.00 : added bmSetFull to enhance prg.**
 *              Pype- xx.03.01 : kalnalloc replaced by kealloc  **
 *              Pype- 18.03.01 : LogFile Support                **
 *              Pype- 17.04.01 : sysLocks to protect datas      **
 *****************************************************************/
//#define __NO_DEBUG__
#include <sys/global.h>
#include <koLib/bitfield.h>
#include <sys/kalloc.h>
#include "../core/head/einstein.h"
#include <slang.h>
#include <sys/error.h>
#include <sys/mutex.h>

#define __KALLOC_SEM__

//================================================================
// private data structures
//================================================================

//! which manager is "full" ?
dword kmFull;

//! properties for each manager
dword kmemPropTabs[KMEM_NBPROPS]; 

//! the managers themselves
kmemManInfo kmTab[KMEM_NBALLOC];

#ifdef __KALLOC_MUTEX__
//! lock for memory operations
kMutex kallock;
#define KLOCK() kSysLock(&kallock)
#define KUNLOCK() kSysUnlock(&kallock)
#endif
#ifdef __KALLOC_SEM__
kSemaphore kallock=ksemInit(1);
#define KLOCK() ksemWait(&kallock);
#define KUNLOCK() ksemSignal(&kallock);
#endif

//! lock for managers modifications 
kMutex kmemLock;

//================================================================
// Main functions
//================================================================

/*! \addtogroup KPI
 * @{
 */

symbols
group ("ksyms")
//----------------------------------------------------------------
//! Allocates a block of memory that meets some properties.
/*! We build a bitvector that tells which manager can process this
 *  kind of request. they are then called one by one until one of
 *  them can allocate the requested memory
 *///-------------------------------------------------------------
export("kalloc")
void* kalloc(kmemProp p,int size)
{
  dword t;//=~0;
  int i;//=KMEM_NBPROPS;
  kmemProp q;
  void *ret=NULL;

  enter(DBMEM|DBALLOC,"kmem::alloc");

  KLOCK();

  sign("masking...");
  p|=KMEM_USED;
  sign("checking for properties %x,",p);

  for (i=0,t=~0,q=p;t && i<KMEM_NBPROPS; i++,q=q>>1)
    if (q%2) t&=kmemPropTabs[i];
  sign("masking full managers\n");
  t&=~kmFull;

  sign("mask %x\n",t);

  for(i=0;t && !ret;i++,t=t>>1) {
    if (t%2)
      ret=kmTab[i].alloc(kmTab[i].manager,size,p,PAGEGRAN);
  }
  sign("got %x\n",ret);

  KUNLOCK();

  return xleave(void*,ret);
}

export("kealloc")
//----------------------------------------------------------------
//! Extended KALLOC
/*! This extension make it possible to use memory properties that
 *  require one additionnal parameter like aligned memory
 *///-------------------------------------------------------------
/*! APPLICATIONS:
 *
 * - get a block of aligned memory (the absolute address is an
 *   integer multiple of a given number _align_)
 *   _align_ must be a power of 2
 * - get a block at a fixed address (KMEM_PINNED)
 *///-------------------------------------------------------------
void* kealloc(kmemProp p,int size,int extra)
{
  dword t;
  int i;
  kmemProp q;
  void *ret=NULL;

  enter(DBMEM|DBALLOC,"kmem::ealloc");

  KLOCK();

  sign("masking...");
  p|=KMEM_USED;
  sign("checking for properties %x",p);

  for (i=0,t=~0,q=p;t && i<KMEM_NBPROPS; i++,q=q>>1)
    if (q%2) t&=kmemPropTabs[i];
  sign("masking full managers\n");
  t&=~kmFull;

  sign("mask %x\n",t);

  for(i=0;t && !ret;i++,t=t>>1) {
    if (t%2)
      ret=kmTab[i].alloc(kmTab[i].manager,size,p,extra);
  }
  sign("got %x\n",ret);

  KUNLOCK();

  return xleave(void*,ret);
}




export("kfree")
//------------------------------------------------------------
//! frees a memory block
//------------------------------------------------------------
kStatus kfree(void *ptr)
{
  kmemManInfo *man;
  enter(DBMEM|DBALLOC,"kmem::free");
  if (man=kmFindA(ptr)) {
    KLOCK();

    sign("%s will free %x\n",man->name,ptr);
    man->free(man->manager,ptr);

    KUNLOCK();
    return intleave(SUCCESS);
  }
  log(KLOG_WARNING,-1,"kfree got a pointer he couldn't release (%x):(",
	 ptr);
  {
    dword ebp;
    asm volatile("movl %%ebp,%0":"=g"(ebp));
    logBackTrace(ebp);
  }
  return intleave(FAIL);
}


/*! @} */


/*! \defgroup einstein microkernel.einstein
 * Memory management */

export("kmRegister")
//! registers a new memory manager
/*! \ingroup einstein */
kStatus kmRegister(char *name, kmemProp p, 
		   void* base, dword size, void *manager,
		   kmem_allocFct *alloc, kmem_freeFct *free)
{
  dword t=kmemPropTabs[0];
  int i,j;

  kSysLock(&kmemLock);

  enter(DBMEM,"kmem::register");
  p|=KMEM_USED;
  sign("looking for a free slot\n");
  sign("mask for KMEM_USED was %x...\n",t);
  for (i=0; i<KMEM_NBALLOC && t%2; i++,t=t>>1)    
    sign(".");


  /*  if (i==KMEM_NBALLOC) 
      return intleave(FAIL);*/
  if (i<KMEM_NBALLOC) {
    sign("found empty slot %i\n",i);
    for (j=0,t=1;j<KMEM_NBPROPS;j++,t=t<<1)
      setSetBits(kmemPropTabs+j,i,1,(p&t)?1:0);
    
    sign("mask now set to %x\n",kmemPropTabs[0]);
    
    sign("creating kmTab entry for %s",name);
    kmTab[i].name=name;
    kmTab[i].lo=(dword)base;
    kmTab[i].hi=kmTab[i].lo+size;
    kmTab[i].alloc=alloc;
    kmTab[i].free=free;
    kmTab[i].manager=manager;
  }
  kSysUnlock(&kmemLock);
  sign(" done\n");
  leave();
  return (i!=KMEM_NBALLOC);
}



export("kmSetFull")
//! change a manager's "FULL" state
/*! \ingroup einstein */
void kmSetFull(void *man,int full)
{
  int i;
  enter(DBMEM,"kmem::setfull");
  sign("looking for manager.");
  for (i=0;i<KMEM_NBALLOC;i++)
    if (kmTab[i].manager==man) break;
  if (i!=KMEM_NBALLOC) {
    sign("manager %i (@%x) declared %b\n",i,man,full,"full","ready");
    kSysLock(&kmemLock);
    setSetBits(&kmFull,i,1,full);
    kSysUnlock(&kmemLock);
  } else sign("not found");
  leave();
}
end //group system.call
end //symbols


//! Find a manager for a given address
kmemManInfo *kmFindA(void* addr)
{
  int i;
  dword a=(dword)addr;
  enter(DBMEM|DBALLOC,"kmem::findAddress");
  for(i=0;i<KMEM_NBALLOC;i++) {
    sign(".");
    if (a>=kmTab[i].lo && a<kmTab[i].hi) break;
  }
  if (i==KMEM_NBALLOC) return xleave(kmemManInfo *,NULL);
  sign("found\n");
  leave();
  return kmTab+i;
}


//! Find a manager that has some properties
kmemManInfo *kmFindP(kmemProp p)
{
  dword t=~0;
  int i=KMEM_NBPROPS;
  enter(DBMEM|DBALLOC,"kmem::findProp");
  sign("sweeping...");
  while (t && i)
    t&=kmemPropTabs[i--];
  if (t) {
    sign("found.\n");
    for (i=0;i<KMEM_NBALLOC;i++)
      if(t>>1%2) break;
    return xleave(kmemManInfo*,kmTab+i);
  }
  sign("no match :(\n");
  leave();
  return NULL;
}
