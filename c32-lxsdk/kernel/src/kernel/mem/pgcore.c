/*************************************************************
 ** Pager v1.1                                              **
 **---------------------------------------------------------**
 ** re-thinked interface to the paging services.            **
 ** setup things and handle faults.                         **
 **---------------------------------------------------------**
 ** Initial release : pype @ 28.10.03 - C&P from 'paging.c' **
 ** Last Change :                                           **
 ** pype @ 03.05.04 - no longer require ASM for PG enable   **
 ************************************************************/
@plugin "client.pl","symbols.pl"

using "sys.paging":zero as pgz;
using "sys.paging":blocman as pgb;

#include <mem/paging.h>
#include <mem/pgareas.h>
#include <sys/kalloc.h>
#include <sys/interrpt.h> // for the PageFault handler
#include <mem/memmap.h>
#include <sys/sos.h>      // for the "paging" flag & memory report.
#include <mem/momsg.h>
#include <sys/display.h>

#include "noexport.h"

//! the system address space descriptor.
pgSpace sysSpace;

//! counts how many faults have occured.
int pgNbFaults;
int pgActivated=0; // set to 1 when paging is activated.


//! maps intel PTE bits to message codes.
/*!                        present=bit[0]
 *  -------------!present-------  ----------- present --------------
 *           isfree =bit[1]              writable = bit[1]
 *  -----!free----   ---free----         user     = bit[2]
 *  ondisk =bit[2]     xxx
 *  zero   =bit[3]     xxx
 */
moMessageCode pgerrors[]={
  MOMSG_ERROR|MOERR_PAGE,       /*0: P=0, mode==unknown */
  MOMSG_ERROR|MOERR_PROTECTED,  /*1: P=1, U=0, W=0 */
  MOMSG_ERROR|MOERR_PAGE,       /*2: P=0, mode==free */
  MOMSG_ERROR|MOERR_PROTECTED,  /*3: P=1, U=0, W=1 (ignored) */
  MOMSG_COMMAND|MOCMD_SWAPIN,   /*4: P=0, mode==ondisk */
  MOMSG_ERROR|MOERR_NOWRITE,    /*5: P=1, U=1, W=0 */
  MOMSG_ERROR|MOERR_PAGE,       /*6: P=0, mode==free */
  MOMSG_VOID,                   /* P=1, U=1, W=1 : error shouldn't occur */
  MOMSG_COMMAND|MOCMD_ZEROPAGE, /*8: P=0, free=0, zero=1 */
  MOMSG_ERROR|MOERR_PROTECTED,  /*9: P=1, U=0, W=0 */
  MOMSG_ERROR|MOERR_PAGE,       /*a: P=0, mode==free */
  MOMSG_ERROR|MOERR_PROTECTED,  /*b: P=1, U=0, W=1 (ignored) */
  MOMSG_ERROR|MOERR_LOCKED,     /*c: P=0, mode==locked */
  MOMSG_ERROR|MOERR_NOWRITE,    /*d: P=1, U=1, W=0 */
  MOMSG_ERROR|MOERR_PAGE,       /*e: P=0, mode==free */
  MOMSG_VOID,                   /*f: P=1, U=1, W=1 : error shouldn't occur */  
};



#ifdef PG_HAS_EXCEPTION
//! interrupt handler descriptor for page faults
irqHandler pageFaultHandler={pname:"paging.c handler"};

//! page faults Handler function
/*! \ingroup pager 
 *  Just locate the owner memory object, create a report and deliver
 *  it. If the message couldn't be handled by the owner, then fatal().
 *
 *  TODO:
 *  - locate the faulty memory object.
 *  - tell whether it is a PAGE fault or a TABLE fault. Do not 'fatal'
 *    on missing tables: just report it to the memory class.
 *  - map the page attributes to the proper MO_ERROR
 *  - deliver the error to the memory class.
 */
int irqPageHandler (int no, void *data)
{
  pgSpace *sp=pgCurrSpace();
  int pde;
  kStatus ok=FAIL;
  moObject *owner;
  struct moFaultReportMessage fault={
    addr:pgGetPageFaultAddress(),
    pte:NULL,
    pde:NULL
  };
  
  if (!sp || !sp->lock) fatal("invalid address space descriptor");
  if (!sp->areas) {
    log(KLOG_PANIC,0,"page fault while building address space %x[%x]",
	sp,sp->pdbr_copy);
    return intleave(FAIL);
  }
  if (sp->lock->owner==getSysGlocals()->thread) {
    /** if a page fault occurs while we were trying to decode the previous
     *  page fault, we should release the access to the process's directory
     *  and terminate the process.
     */
    log(KLOG_PANIC,0,"recursive page fault decoding %x\n PD[%i]:PT[%i]:OF[%i]",
	fault.addr,PG_DIRIDX(fault.addr),PG_TBLIDX(fault.addr),
	fault.addr&0xfff);
    pgUnlockMap();
    fatal("nested page fault");
  }

  enter(DBMEM|DBPAGING,"pageFault Handler");
  
  pgLockMap();
  pde=fault.addr>>22;
  fault.pde=&(sp->directory[pde]);

  sign("caught %2x",no);
  pgNbFaults++;
  sign("cr3 = %x - cr2 = %x\n",
	pgGetDirectoryAddress(),pgGetPageFaultAddress());

  fault.pte=pgMapEntry(fault.addr);

  if (sp->areas) {
    int access = (PG_PRESENT|PG_WRITABLE|PG_USER|PG_ZERO);
    sign("locating object responsible for %x in %x:",fault.addr,sp->areas);
    pgUnlockMap();
    owner=pgaLookup(sp->areas,fault.addr)->owner;
    sign("%s@%x\n",owner->_class->pname,owner);
    
    sign("checking table %x presence",pde);
    if (!(pgIsPresent(sp->directory[pde]))) {
      sign(" missing page table ...\n");
      ok=moSend(owner,MOERR(TABLE,&fault));
    } else {
      if (pgIsPresent(*fault.pte)) 
	access&=(fault.pde->ia.flags & fault.pte->ia.flags);
      else
	access&=fault.pte->ia.flags;
#ifdef __PARANOIA__
      log(KLOG_DEBUG,0,"%2x&?%2x&%2x -> %2x (%x)",
	  (PG_PRESENT|PG_WRITABLE|PG_USER|PG_ZERO),
	  fault.pde->ia.flags,
	  fault.pte->ia.flags,
	  access,
	  pgerrors[access]
	  );
#endif
	/* the most restrictive of the page directory and page table entry
	 * will win. We simply report the error regardless it addresses the
	 * table or the page.
	 */
	ok=moSend(owner, (moMessage) {code:pgerrors[access],&fault});
      }
  }
  if (!ok) {
    kaDumpLog(kGetAction());
    kCancelAction();
    errlog(KLOG_SEVERE,0,"unresolved page fault at address %x",fault.addr);
    fatal("EXC 0E: page fault");
  }
  return intleave(SUCCESS);
}
#endif


#define paging (SOS_env()->flags & KFLG_PAGING)


group "services-var.sys.paging" {
  pgEntry* export("FirstTable") FirstTable=NULL;
  pgEntry* export("LastTable") LastTable=NULL;
}

//! initializes the core of the paging system
/*! - builds the paging directory
 *  - initialize system pgtables (microkernel and directory mapping)
 *  Note:
 *  - we need an access to the system heap (-> require stage 2)
 *  - we need a physical allocator to be ready (-> mmInit should
 *    have been called first).
 *  - we need the mapper and the area aswell. 
 */

/**** modinit_h ****/
kStatus pgCoreInit()
{
  int i;
  enter(DBINIT,"paging::init");
  if (!paging) {
    kprint("not started");
    return intleave(SUCCESS);
  }

  sign("creating access control\n");
  sysSpace.lock=kownNew();

  sign("allocating memory\n");
  sign("directory...\n");
  sysSpace.directory=kealloc(KMEM_KERNEL|KMEM_ALIGNED,PG_SIZE,PG_SIZE);
  sign("first table...\n");
  FirstTable=kealloc(KMEM_KERNEL|KMEM_ALIGNED,PG_SIZE,PG_SIZE);

  if (!sysSpace.directory || !FirstTable /*|| !LastTable*/)
    errlog(KLOG_SEVERE,KERR_NOMEM,"can't prepare system address space");

  sign("directory: absolute %x\nfirstTable: absolute %x",
       l2a(sysSpace.directory),l2a(FirstTable));
  anykey();
  sysSpace.pdbr_copy=l2a(sysSpace.directory);

  sign("- clearing tables...");
  anykey();
  memset(sysSpace.directory,0,PG_TBL_ENTRIES*sizeof(pgEntry));
  memset(FirstTable,0,PG_TBL_ENTRIES*sizeof(pgEntry));

  sign("done\n- preparing directory...");
  anykey();
  sysSpace.directory[0]=pgMkEntry(PG_PRESENT|PG_USER|PG_WRITABLE,0,l2a(FirstTable));
  sysSpace.directory[PG_TBL_ENTRIES-2]=
    pgMkEntry(PG_PRESENT|PG_WRITABLE,0,l2a(sysSpace.directory));
  
  sign("done\n- preparing first table...");
  anykey();
  {
    pgEntry ref=pgMkEntry(PG_PRESENT|PG_WRITABLE,0,0);
    for (i=0;i<PG_TBL_ENTRIES;i++,pgFrameNo(ref)++) {
      FirstTable[i]=ref;
    }
  }

  if (Sptr.himembase != Sptr.medmembase) {
    unsigned i,n=(l2a(Sptr.himembase)-0x00800000)/(PG_SIZE*PG_SIZE);
    if ((l2a(Sptr.himembase)-0x00800000)%(PG_SIZE*PG_SIZE)) n++;
    
    sign("preparing additionnal %i entries for system process",n);
    for (i=0;i<n;i++) {
      pgEntry *MoreTables=kealloc(KMEM_KERNEL|KMEM_ALIGNED,PG_SIZE,PG_SIZE);
      unsigned j;
      pgEntry ref=pgMkEntry(PG_PRESENT|PG_WRITABLE,0,0x00800000+i*0x00400000);
      for (j=0;j<PG_TBL_ENTRIES;j++,pgFrameNo(ref)++) {
	if (pgFrameNo(ref) <= mm_abs2mm(l2a(Sptr.himembase)))
	  MoreTables[j]=ref;
	else
	  MoreTables[j]=pgMkEntry(0,0,0);
      }
      sysSpace.directory[2+i]=
	pgMkEntry(PG_PRESENT|PG_WRITABLE,0,l2a(MoreTables));
    }
  }

  sign("done\n- installing PAGE FAULT handler...");
  anykey();
  irqSetHandler(exc(PG_FAULT_EXC),&pageFaultHandler,
		irqPageHandler,NULL,
		IRQ_ACTIVE|IRQ_MAYBLOCK|IRQ_LEVELBLOCK|IRQ_EXCEPTION,7);

  sign("done\nactivating paging...");
  anykey();
  wcr3(sysSpace.pdbr_copy);
  scr0(CR0_PG);
  pgActivated=1;
  kprint("Paging %CEnabled!%C",CON_COLOR(LCEYLAN,BLACK),CON_COLOR(LGREY,BLACK));
  sign("ok\n"); anykey();
  sign("storing address space pointer...\n");
  anykey();
  getSysGlocals()->space=&sysSpace;
  
  return intleave(SUCCESS);
}
  
/**** modinit ****
      {"Paging Core",INIT_STAGE2|INIT_MISC,pgCoreInit},
      {"Paging (contd)",INIT_STAGE3|INIT_USES,pgMoreInit},
******************/

group "system.moclass" {

moClass objexp("pool") moPoolClass = {
  pname:"pool",
  size: sizeof(moClass),
  mode: MOCLASS_POOL,
  super: &moRootClass,
};
}

group "ksyms.mo" {
moObject export ("defaultPool") moDefaultPool={
  _class:&moPoolClass
};
}

extern mmManager bitMemMan;

mmRegion kPagedRegion={
  pname:"system pages pool",
  attr: MM_PAGED,
};

/**** modinit_h ****/
kStatus pgMoreInit()
{
  mmAddr_t min = l2mm(Sptr.himembase), max=l2mm(Sptr.himemtop);

  enter(DBPAGING|DBINIT,"pg::moreinit");
  sysSpace.areas=pgAreaSetCreate();
  if (!sysSpace.areas) errlog(KLOG_SEVERE,0,"cannot create root area set");

  sign("created area controller @%x",sysSpace.areas);

  sign("giving [01000000..FF7FFFFF] as free vaddr_t...");
  anykey();
  
  moPackVtable(&moPoolClass);

  pgaSetup(NULL,0x00C00000,0xFF7FFFFF,&moDefaultPool);

  sign("done\nproviding a pool of physical memory for page frames\n");
  anykey();
  
  sign("computing size of MM_PAGED area using [%x..%x]\n",min,max);
  
  if (min<0x00400) min=0x00400;
  if (max<=0x01000) {
    if (max <= 0x00500) {
      log(KLOG_WARNING,0,"system *really* short on RAM. 0MB reserved for buffers\n");
      kPagedRegion.base=min;
    } else {
      log(KLOG_LOG,0,"system is short on RAM. 1MB reserved for buffers\n");
      kPagedRegion.base=min+0x00100;
    }
  } else {
    log(KLOG_LOG,0,"system has plenty of RAM. %iMB reserved for buffers\n",
	 (0x01000-min)/0x00100);
    kPagedRegion.base=0x01000;
  }
  kPagedRegion.limit=max;
  mmRegionRegister(&kPagedRegion,&bitMemMan);
  sign("adding area\n");
  anykey();
  mmArea(kPagedRegion.base, kPagedRegion.limit-kPagedRegion.base, 
	 MM_FREE,MM_PAGED);

  moClassesInit();

  sign("all done\n");


  return intleave(SUCCESS);

}

server "sys.paging" {
  /** the k-pager server provide the basic pgZero interface, but does not
   *  cache nor pre-wipe pages. It just does all the job on demand.
   *  Kernel Is Simple and Stupid :)
   */
  implements zero {
      
//----------------------------------------------------------
/*! modify the PTE entry (for address addr) to allocate a
 *  new "clean" physical page
 *  "ACCESSED" and "DIRTY" flags are reset.
 *  Allocated pages will be system writable. Sue me if that
 *  doesn't fit your need (or better: extend the service ;)
 *///-------------------------------------------------------
    method get(void *srv, message m) {
      pgEntry *pte;
      
      enter(DBALLOC|DBPAGING,"paging::zero");
      m->page=0;
      sign("allocating a m->page.\n");
      m->addr=(m->addr)&0xfffff000;
      pte=pgMapEntry(m->addr);
      m->page=mmAlloc(MM_PAGED);
      
      if (m->page!=MM_NOTFOUND) {
	sign("setting page %x frame to %x\n",m->addr,m->page);
	pte->raw=(pte->raw&0xfff)|(m->page<<12)|PG_PRESENT|PG_WRITABLE;
	/* pype - 12.7.1 - replaced a a2l((void*)page) by a2l(m->addr).
	 * the page is a page frame and invlpg requires a logical address!
	 */
	pgFlushOneTlb(a2l(m->addr));
	sign("wiping...");
	memset(a2l(m->addr),0,PG_SIZE);
	pte->raw=(pte->raw&~(PG_ACCESSED|PG_DIRTY));
	sign("done\n");
	return intleave(KDSE_OK);
      } else {
	dword ebp;
	log(KLOG_SEVERE,KERR_NOMEM,"no more free page frames for %x",m->addr);
	asm volatile("movl %%ebp,%0":"=g"(ebp));
	logBackTrace(ebp);
      }
      return intleave(FAIL);
    }

    method release(void *srv, message msg) {
      pgEntry *pte=pgMapEntry(msg->addr);
      mmPage(pgFrameNo(*pte),MM_FREE,MM_PAGED);
      return KDSE_OK;
    }
  }
  
  implements blocman {

    //----------------------------------------------------------
    //! checks the page m->pos is present
    /*! If it was in AUTO-ZERO mode, we allocate it
     *  Checking a free (non-allocated) page is an error
     *///-------------------------------------------------------
    method check(void *s, message m) {
      kMutex interrupts;
      pgEntry *pte=pgMapEntry(m->pos);
      
      enter(DBPAGING|DBMISC|DBMEM|DBALLOC,"sys.paging:zone.check");
      kSysLock(&interrupts);
      sign("checking %x...",m->pos);
      if (!pgIsPresent(*pte)) {
	sign("zero-check (raw=%x)...",pte->raw);
	if (pgIsZero(*pte)) {
	  pgzGet(m->pos);
	}
      }
      kSysUnlock(&interrupts);
      return intleave(KDSE_OK);
    }


    //-----------------------------------------------------------
    //! frees physical memory group of pages
    /*! These pages goes into a mode defined by m->attr.
     *  Physical pages will go back in mmUSERFREE or mmSYSFREE
     *  according to the PGBLOC_SYSTEM bit of m->attr
     *///--------------------------------------------------------
    method give(void *s, message m) {
      pgEntry *pte;
      int size=m->size;
      kMutex interrupts;
      enter(DBPAGING|DBMISC|DBMEM|DBALLOC,"sys.paging:zone.give");
      if (m->size<=0) {
#ifdef __PARANOIA__
	log(KLOG_DEBUG,0,"ignored request for a 0 page area");
#endif
	return intleave(KDSE_REJECTED);
      }
      sign("releasing");
      
      kSysLock(&interrupts);
      for (pte=pgMapEntry(m->pos);size;size--,pte++){
	if (pgIsPresent(*pte)) {
	  sign("(%x)",pgAddress(*pte));
	  mmPage(pgFrameNo(*pte),MM_FREE,MM_PAGED);
	  anykey();
	}
	pte->raw=(pte->raw&~PGBLOC_ATTRMASK)|/*(m->attr & PGBLOC_ATTRMASK)*/
	  PG_ZERO;
	pgFlushOneTlb(a2l(m->pos));
      }
      kSysUnlock(&interrupts);
      leave();
    }
    
    method take(void *s, message m) {
      pgEntry *pte;
      
      int size=m->size;
      enter(DBPAGING|DBMISC|DBMEM|DBALLOC,"sys.paging:zone.take");
      sign("taking %i pages from %x\n",m->size,m->pos);
      if (m->size<=0) {
#ifdef __PARANOIA__
	log(KLOG_DEBUG,0,"ignored request for a 0 page area");
#endif
	return intleave(KDSE_REJECTED);
      }
      sign("zeroing pages and setting attributes...\n");
      {
	int ia_flags=m->attr&(PG_WRITABLE|PG_USER);
	int ia_avl=(m->attr&(PG_AVL0|PG_AVL1|PG_AVL2))/PG_AVL0;
	for (pte=pgMapEntry(m->pos);size;size--,pte++){
	  pgzGet(m->pos);
	  pte->ia.flags|=ia_flags;
	  pte->ia.avl|=ia_avl;
	  m->pos+=PG_SIZE;
	  
	  pgFlushOneTlb(a2l(m->pos));
	  
	}
      }
      leave();
    }
  } // end of interface 
} // end of server
