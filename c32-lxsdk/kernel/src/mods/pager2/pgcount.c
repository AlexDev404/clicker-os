/*******************************************************************
 ** Page Reference count                                          **
 **---------------------------------------------------------------**
 ** This component allows a client to know how much               **
 ** aliases to a given page exist.                                **
 **---------------------------------------------------------------**
 ** Initial release : pype - 12.07.01                             **
 *******************************************************************/
@plugin "client.pl","symbols.pl"


using "sys.paging":cow as cow;
client "sys.paging":frameViewer as pfv=KDS_DEFER_LINK;

#include <mem/pgareas.h>
#include <sys/sos.h>


byte *pgCountTable;
#define phys_max_size (dword)_Sptr->maxhimem


/*! \addtogroup modpager2
 * @{ 
 */


/* we need SOS informations about memory map to be sure
 * we use the 'correct' amount of physical memory
 */
group "ksyms" {
  struct SOSapi* import("SOSapi") _Sapi;
  struct SOSptr* import("SOSptr") _Sptr;
}


server "sys.paging" {

  implements cow {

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

    method share(void *s, message m) {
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
    method map(void *s, message m) {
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

    method take(void *s, message m) {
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


    method release(void *s, message m) {
      return KERR_NOTYET;
    }
    
  }
}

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

