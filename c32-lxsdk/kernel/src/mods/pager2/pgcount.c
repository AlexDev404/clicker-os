/* -- slang -- */
/*******************************************************************
 ** Page Reference count                                          **
 **---------------------------------------------------------------**
 ** This component allows a client to know how much               **
 ** aliases to a given page exist.                                **
 **---------------------------------------------------------------**
 ** Initial release : pype - 12.07.01                             **
 *******************************************************************/


//#define __PAGER2__
#include <api/kernel.api>
#include <sys/global.h>
#include <api/kpaging.api>
#include <mem/pgareas.h>
#include <sys/sos.h>
//#include <mem/pager2.h>

#include <slang.h>

//extern pgTable FrameViewer;
byte *pgCountTable;

#define phys_max_size (dword)_Sptr->maxhimem

/*! \addtogroup modpager2
 * @{ 
 */

symbols group("ksyms")
     import("SOSapi") struct SOSapi *_Sapi;
     import("SOSptr") struct SOSptr *_Sptr;
     export("pgCount")
     //! adds _inc_ references to the physical page frame _pnum_
     /*! _inc_ might be negative or even zero. 
      *  note that even so, we will never go down from zero.
      *  \return: the number of references before the modification
      */
int pgCount(dword pnum, int inc)
{
  byte oldCount=0;
  enter(DBPAGING,"paging::count");
  sign("testing pnum=%x...\n",pnum);
  if ((pnum<<12)<phys_max_size){
    oldCount=pgCountTable[pnum];
    if (oldCount || inc>0) pgCountTable[pnum]+=inc;
    sign("%i aliases for physical address %x\n",oldCount+inc,pnum<<12);
  }
  leave();
  return oldCount;
}

end
end

//extern pgExtraHandlerType* pgExtraHandler;

#ifdef __OLDIES__
//! Page Faults Handler extension for supporting copy-on-write
/*! Copy on Write technique consist is an alias technique that allow
 *  two (or more) process to share the same physical page for reading
 *  until one of them tries to write in it. Then, the writer process
 *  gets its own copy of the page and can write in it without influencing
 *  other processes' address space content.
 *  It's widely used to FORK efficiently under un*x system.
 *  Since the introduction of CR0.PW on Pentium processor, we should also
 *  be able to use it at kernel level
 *
 * -- NOT YET TESTED --
 */
kStatus pgCopyOnWriteHandler(struct moClass* mc, pgEntry *pte, void* addr)
{
  if ((pte->raw & (PG_PRESENT|PG_WRITABLE|PG_USER) == PG_PRESENT|PG_USER)
      && (pte->raw & PG_MIRROR)==PG_MIRROR) {
    enter(DBPAGING,"paging::copy-on-write");
    if (mc && (mc->flags & MO_HANDLE_COPY))
      return intleave(mc->handler(mc,NULL,MOCMD(COPYPAGE,addr)));
    else {
      dword newpage;
      dword oldpage;
      sign("default handling for copy-on-write:\n");
      oldpage=pte->ia.frame_addr;
      sign("- decrementing reference count for frame %x",oldpage<<12);
      if (pgCount(oldpage,-1)) {
	char* from;
	char* to=(char*)l2a((void*)(((dword)addr)&0xfffff000));
	struct pgFVMsg m={nb:1};
	sign("\n- allocating a new pageframe...");
	newpage=pgGetFrame();
	if (!newpage) 
	  errlog(KLOG_SEVERE,KERR_NOMEM,"COW:No more physical pages");
	sign("%x\n",newpage);
	pte->ia.frame_addr=newpage<<12;
	pte->raw|=PG_WRITABLE;
	pgFlushOneTlb(a2l(addr));
	sign("mapping old page somewhere else...\n");
	m.pages.first=oldpage;
	pfvMap(NULL,&m);
	from=(char*)m.logical;
	sign("copying one page from %x to %x...\n",from,to);
	memcpy(to,from,PG_SIZE);
	sign("unmapping old page...\n");
	pfvUnmap(NULL,&m);
      } else {
	sign("\n this was the last alias: unlocking...");
	pte->raw|=PG_WRITABLE;
	sign("done\n");
      }
      return intleave(SUCCESS);
    }
  } else return FAIL;
}
#endif

moObject pgcounter_object={
  _class:&moDefaultClass,
};

pgAreaInfo *counter_area;
byte *pgcount_tbl;

//! initializes the copy on write support.
/*! we register memory to store one byte count for each physical page frame
 *  within the FrameViewer memory region (top of logical memory).
 *  then we register the new page fault handler.
 *
 *  If successful, returns the amount of pages used by the counters.
 *  Each allocated page will have 4096 bytes, which each encodes the
 *  status of one 4K page, so we should divide the amount of memory
 *  in slices of 16MB to know how much pages are required.
 *  The veryLastPage causes trouble, so we leave it untouched ...
 */
mmPages_t pgCountInit()
{
  mmPages_t toAlloc;
  //  dword pos;
  
  enter(DBPAGING|DBINIT,"pgcount::init");
  
  if (!_Sptr) 
    errlog(KLOG_ERROR,KERR_NOENT,"pgCount: Cannot retrieve ksyms.SOSptr");
  toAlloc=(phys_max_size)>>24;
  if (phys_max_size & 0xffffff) toAlloc++;

  counter_area=pgaSetup(NULL,(vaddr_t)0xfffff000 - (toAlloc<<12),
			(vaddr_t)0xfffff000, 
			&pgcounter_object);
  if (!counter_area) 
    errlog(KLOG_ERROR,0,"cannot setup %i pages from %x for pgcount",
	   toAlloc, 0xfffff000 - (toAlloc<<12));
  if (!pgSetMap(0xfffff000 - (toAlloc<<12),0xfffff000,NULL,PGMAP_AUTOZERO))
    errlog(KLOG_ERROR,0,"cannot setup mapping for pgcount pages");

  pgcount_tbl=a2l(pgaBase(counter_area));

  log(KLOG_LOG,0,"pgcount successfully initialized at %x, %iMB -> %i pages",
      pgcount_tbl,phys_max_size>>20,toAlloc);
  return intleave(toAlloc);
}

/*! @} */
