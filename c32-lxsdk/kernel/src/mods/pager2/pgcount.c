/* -- slang -- */
/*******************************************************************
 ** Page Reference count                                          **
 **---------------------------------------------------------------**
 ** This component allows a client to know how much               **
 ** aliases to a given page exist.                                **
 **---------------------------------------------------------------**
 ** Initial release : pype - 12.07.01                             **
 *******************************************************************/


#include <api/kernel.api>
#include <sys/global.h>
#define __SYS__PAGING_FRAMEVIEWER_PREFIX(x) pfv##x
#define __SYS__PAGING_COW_PREFIX(x) cow##x
#include <api/kpaging.api>
#include <mem/pgareas.h>
#include <sys/sos.h>

#include <slang.h>

byte *pgCountTable;
#define phys_max_size (dword)_Sptr->maxhimem

client("sys.paging","frameViewer") pfvClient= KDS_DEFER_LINK;

/*! \addtogroup modpager2
 * @{ 
 */


/* we need SOS informations about memory map to be sure
 * we use the 'correct' amount of physical memory
 */
symbols group("ksyms")
     import("SOSapi") struct SOSapi *_Sapi;
     import("SOSptr") struct SOSptr *_Sptr;
end
end



     //! share a range of pages through COW.
     /*! this call will change the attributes of the table entries so
      *  that they become read-only. It should be called when the current
      *  process's address space is locked (i.e. no page fault should occur)
      *  and prior doing the address space cloning. 
      *  Incrementing the page frame's counter will be done only on the
      *  reception of the MO_IMPORT message...
      *
      *  pages that had the 'PGMAP_READWRITE' attributes will be switched
      *  to 'PGMAP_COPYONWRITE', pages that were 'PGMAP_SYSTEM' will be 
      *  switched to 'PGMAP_SYSCOPYONWRITE' and the other pages are kept
      *  untouched.
      */

kdsError _pgCowShare(void *s, register struct cow_share_msg *m)
{
  vaddr_t systart=m->from,start=m->from;
  vaddr_t sys=0,usr=0;
  vaddr_t to=m->to;

  enter(DBPAGING,"cow::share");

  sign("scanning [%x..%x]:\n",m->from,to);
  while (systart<to || start<to) {
    sys=pgFilter(&systart,to,PGMAP_SYSTEM,0xffffffff);
    usr=pgFilter(&start  ,to,PGMAP_READWRITE,0xffffffff);
    sign("SYS: found [%x..%x]...",sys,systart);
    if (sys<to) {
      sign("switching to SYSCOW\n");
      if (!pgSetMap(sys,systart,NULL,PGMAP_SYSCOPYONWRITE))
	errlog(KLOG_SEVERE,0,"cannot toggle [%x..%x] to SYSCOW",sys,systart);
    } else sign("noop\n");
    sign("URW: found [%x..%x]...",usr,start);
    if (usr<to) {
      sign("switching to COW\n");
      if (!pgSetMap(usr,start,NULL,PGMAP_COPYONWRITE)) 
	errlog(KLOG_SEVERE,0,"cannot toggle [%x..%x] to COW",usr,start);
    } else sign("noop\n");
    anykey();
  }
  sign("all done\n");
  anykey();
  return intleave(KDSE_OK);
}

#undef __FAIL_LEAVE(x)
#define __FAIL_LEAVE(x) xleave(kdsError,errno)

//! get an alias for a list of (already mapped as COW) pages.
/*! this is to be called in a new (forked) address space
 *  to inform the system the pages have one more reference.
 *  the caller is expected to have a lock on the address space.
 */
kdsError _pgCowMap(void *s, register struct cow_map_msg *m)
{
  mmAddr_t *pages;
  int i;
  enter(DBPAGING,"pager2.cow::map");
  sign("mapping [%x..%x] one more time\n",m->from,m->to);
  if (m->to<=m->from) 
    errsign(KERR_PARAM,"invalid vaddr range");
  if (!(pages=pgGetMap(m->from, m->to, NULL)))
    errsign(0,"cannot extract pages for this vaddr");

  for (i=0;i<(m->to - m->from);i++) {
    if (pgCountTable[pages[i]]==255)
      errlog(KLOG_PANIC,KERR_PARAM,"page %x has too many references",pages[i]);
    pgCountTable[pages[i]]++;
  }
  return intleave(KDSE_OK);
}

kdsError _pgCowTake(void *s,register struct cow_take_msg *m)
{
  mmAddr_t page=MM_NOTFOUND;
  enter(DBPAGING,"pager2.cow::take");

  sign("reading mapping for vaddr %x...",m->addr);
  pgGetMap(m->addr,m->addr+1,&page);

  if (page==MM_NOTFOUND) 
    errsign(0,"nothing mapped here.");
  
  sign("%x\n",page);

  if (pgCountTable[page]) {
    mmAddr_t newpage=MM_NOTFOUND;
    vaddr_t newmap;

    sign("this page still has %i additionnal reference(s).\n",
	 pgCountTable[page]);

    if ((newpage=mmAlloc(MM_PAGED))==MM_NOTFOUND) 
      errsign(0,"cannot allocate a new page for cloning");
    
    if ((newmap=pfvMap(newpage))==INV_VADDR)
      errsign(0,"cannot map new page for cloning");

    sign("ready to copy pages [%x->%x]...",m->addr,newmap); anykey();
    memcpy(a2l(newmap),a2l(m->addr),PG_SIZE);
    sign("done\n"); anykey();
    
    pfvUnmap(newmap,newpage);
    
    sign("now replacing old frame %x with %x", page, newpage);
    {
      pgfList pl={newpage,newpage+1,NULL};
      pgSetMap(m->addr,m->addr+1,&pl,PGMAP_ALLOWRITES);
    }
  } else {
    sign("this page has no other references. Free for use.\n");
    pgSetMap(m->addr,m->addr+1,NULL,PGMAP_ALLOWRITES);
  }
  return intleave(KDSE_OK);
}


kdsError _pgCowRelease(void *s, register struct cow_release_msg *m)
{
  return KERR_NOTYET;
}


#ifdef __OBSOLETE__
     //     export("pgCount")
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
  if ((pnum*PG_SIZE)<phys_max_size){
    oldCount=pgCountTable[pnum];
    if (oldCount || inc>0) pgCountTable[pnum]+=inc;
    sign("%i aliases for physical address %x\n",oldCount+inc,pnum*PG_SIZE);
  }
  leave();
  return oldCount;
}
#endif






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
      sign("- decrementing reference count for frame %x",oldpage*PG_SIZE);
      if (pgCount(oldpage,-1)) {
	char* from;
	char* to=(char*)l2a((void*)(((dword)addr)&0xfffff000));
	struct pgFVMsg m={nb:1};
	sign("\n- allocating a new pageframe...");
	newpage=pgGetFrame();
	if (!newpage) 
	  errlog(KLOG_SEVERE,KERR_NOMEM,"COW:No more physical pages");
	sign("%x\n",newpage);
	pte->ia.frame_addr=newpage*PG_SIZE;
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

extern moObject pgcounter_object;

moSingletonClass pgCounterClass={
  _: {
    pname:"frameCounter",
    mode: MOCLASS_SINGLETON,
    super: &moSystemClass._,
    handler: NULL,
  },
  obj: &pgcounter_object
};

moObject pgcounter_object={
  _class:&pgCounterClass._,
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

  
  enter(DBPAGING|DBINIT,"pgcount::init");
  
  if (!_Sptr) 
    errlog(KLOG_ERROR,KERR_NOENT,"pgCount: Cannot retrieve ksyms.SOSptr");
  toAlloc=(phys_max_size)>>24;
  if (phys_max_size & 0xffffff) toAlloc++;

  counter_area=pgaSetup(NULL,(vaddr_t)0xfffff000 - toAlloc*PG_SIZE,
			(vaddr_t)0xffffefff, 
			&pgcounter_object);
  if (!counter_area) 
    errlog(KLOG_ERROR,0,"cannot setup %i pages from %x for pgcount",
	   toAlloc, 0xfffff000 - (toAlloc*PG_SIZE));
  if (!pgSetMap(0xfffff000-toAlloc*PG_SIZE, 0xfffff000, NULL, PGMAP_AUTOZERO))
    errlog(KLOG_ERROR,0,"cannot setup mapping for pgcount pages");
  
  pgcount_tbl=a2l(pgaBase(counter_area));

  moRegisterClass(&pgCounterClass._);

  log(KLOG_LOG,0,"pgcount successfully initialized at %x, %iMB -> %i pages",
      pgcount_tbl, phys_max_size>>20, toAlloc);
  return intleave(toAlloc);
}

/*! @} */

