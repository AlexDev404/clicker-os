/*********************************************************************
 ** Implements the Memmap service for buffer memory.                **
 **-----------------------------------------------------------------**
 ** This is a 'Quick and Dirty' implementation: it just makes bottom**
 ** up allocation, but it guarantees you get contiguous memory      **
 **-----------------------------------------------------------------**
 ** Initial release : pype - 14.3.2 - contiguous memory ... at last **
 ** Bugs : Q&D                                                      **
 *********************************************************************/

#include <sys/global.h>
#define __MEMMAP_C
#include <sys/kalloc.h>
#include <mem/memmap.h>


//! prepares a new region for buffer memory
/*! declares the whole region as free.
 */
mmPages_t bufmemInit(mmRegionState * st, mmRegion *r) {
  register bufmemState *state=(bufmemState*)st;
  enter(DBMEM,"bufmem::init");

  if (!state) 
    state=kalloc(KMEM_KERNEL,sizeof(bufmemState));
  
  sign("initializing state");
  *state=(bufmemState) {
    base: r->base,
    top  : r->limit,
    free : r->base,
    lost : NULL,
    lock:(kSemaphore)ksemInit(1),
  };
  r->state=state;
  return intleave(r->limit - r->base);
}

mmPages_t bufmemPage(mmRegionState *state, mmAddr_t where, mmUsage_t free)
{
  register bufmemState *st = (bufmemState*) state;

  enter(DBMEM|DBALLOC,"bufmem::page");
  
  if (free!=MM_FREE) 
    fatal("unsuported MM_USED argument");
  ksemWait(&(st->lock));
  if (where==(st->free-1)) st->free--;
  else if (where < st->free) 
    log(KLOG_WARNING,0,"can't handle page free request. memleak incoming");
  ksemSignal(&(st->lock));
  return intleave(st->top - st->free);
}

mmPages_t bufmemArea(mmRegionState *state, mmAddr_t from, mmPages_t n, mmUsage_t free)
{
  register bufmemState *st = (bufmemState*) state;

  enter(DBMEM|DBALLOC,"bufmem::area");
  
  if (free!=MM_FREE) 
    fatal("unsuported MM_USED argument");
  ksemWait(&(st->lock));
  if (from+n==st->free) st->free-=n;
  else if (from < st->free) 
    log(KLOG_WARNING,0,"can't handle page free request. memleak incoming");
  ksemSignal(&(st->lock));
  return intleave(st->top - st->free);
}

mmAddr_t bufmemAlloc(mmRegionState *state)
{
  register bufmemState *st = (bufmemState*) state;
  mmAddr_t found;
  enter(DBMEM|DBALLOC,"bufmem::alloc");
  
  if (st->free==st->top) 
    fatal("no more buffer memory");
  ksemWait(&(st->lock));
  found=st->free++;
  ksemSignal(&(st->lock));
  return intleave(found);
}

kStatus bufmemChunk(mmRegionState *state, mmPages_t n, dword *pages, dword mask)
{
  register bufmemState *st = (bufmemState*) state;
  mmAddr_t found;
  enter(DBMEM|DBALLOC,"bufmem::alloc");
  
  
  if (st->free+n>=st->top) 
    return intleave(FAIL);
  ksemWait(&(st->lock));
  found = st->free;
  st->free+=n;
  ksemSignal(&(st->lock));
  
  for (;n>0;n--) {
    *pages=(found << MM_PAGESIZE)|mask;
    pages++;
    found++;
  }
  return intleave(SUCCESS);
}



//! tells how much free page we have.
mmPages_t bufmemCount(mmRegionState *state) {
  return ((bufmemState*) state)->top - ((bufmemState*) state)->free;
}

mmManager bufMemMan=extendsMemmap("bufmem.c",bufmem);
