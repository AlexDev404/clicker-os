/* -- slang -- */
/*************************************************************
 ** Pager v1.1                                              **
 **---------------------------------------------------------**
 ** re-thinked interface to the paging services.            **
 ** setup things and handle faults.                         **
 **---------------------------------------------------------**
 ** Initial release : pype @ 28.10.03 - C&P from 'paging.c' **
 ************************************************************/

#include <sys/global.h>
#include <mem/paging.h>
#include <mem/pgareas.h>
#include <sys/kalloc.h>
#include <sys/interrpt.h> // for the PageFault handler
#include <mem/memmap.h>
#include <einstein.h>     
#include <sys/sos.h>      // for the "paging" flag
#include <mem/momsg.h>
#include <slang.h>
#include "noexport.h"

//! the system address space descriptor.
pgSpace sysSpace;

//! counts how many faults have occured.
int pgNbFaults;
int pgActivated=0; // set to 1 when paging is activated.


//! maps intel PTE bits to message codes.
moMessageCode pgerrors[]={
  MOMSG_ERROR|MOERR_PAGE,      /* P=0, mode==free */
  MOMSG_ERROR|MOERR_PROTECTED, /* P=1, U=0, W=0 */
  MOMSG_COMMAND|MOCMD_ZEROPAGE,/* P=0, mode==zero */
  MOMSG_ERROR|MOERR_PROTECTED, /* P=1, U=0, W=1 (ignored) */
  MOMSG_COMMAND|MOCMD_SWAPIN,  /* P=0, mode==ondisk */
  MOMSG_ERROR|MOERR_NOWRITE,   /* P=1, U=1, W=0 */
  MOMSG_ERROR|MOERR_LOCKED,    /* P=0, mode==locked */
  MOMSG_VOID,                  /* P=1, U=1, W=1 : error shouldn't occur */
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
  

  enter(DBMEM|DBPAGING,"pageFault Handler");

  pde=fault.addr>>22;
  fault.pde=&(sp->directory[pde]);

  sign("caught %2x",no);
  pgNbFaults++;
  sign("cr3 = %x - cr2 = %x\n",
	pgGetDirectoryAddress(),pgGetPageFaultAddress());

  fault.pte=pgMapEntry(fault.addr);

  sign("locating object responsible for %x in %x:",fault.addr,sp->areas);
  owner=pgaLookup(sp->areas,fault.addr)->owner;
  sign("%s@%x\n",owner->_class->pname,owner);

  sign("checking table %x presence",pde);
  if (!(pgIsPresent(sp->directory[pde]))) {
    sign(" missing page table ...\n");
    ok=moSend(owner,MOERR(TABLE,&fault));
  } else {
    int access = (PG_PRESENT|PG_WRITABLE|PG_USER) &
      fault.pde->ia.flags & fault.pte->ia.flags;
    /* the most restrictive of the page directory and page table entry
     * will win. We simply report the error regardless it addresses the
     * table or the page.
     */
    ok=moSend(owner, (moMessage) {code:pgerrors[access],&fault});
  }

  if (!ok) {
    errlog(KLOG_SEVERE,0,"unresolved page fault at address %x",fault.addr);
    fatal("EXC 0E: page fault");
  }
}
#endif


#define paging (SOS_env()->flags & KFLG_PAGING)

symbols
group("services-var.sys.paging")
export("FirstTable") pgEntry *FirstTable=NULL;
export("LastTable") pgEntry *LastTable=NULL;
end
end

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
  enter(DBINIT,"paging::init");
  if (!paging) {
    kprint("not started");
    return intleave(SUCCESS);
  }

  sign("creating access control\n");
  sysSpace.lock=ksemNew(1);

  sign("allocating memory\n");
  sign("directory...\n");
  sysSpace.directory=kealloc(KMEM_KERNEL|KMEM_ALIGNED,PG_SIZE,PG_SIZE);
  sign("first table...\n");
  FirstTable=kealloc(KMEM_KERNEL|KMEM_ALIGNED,PG_SIZE,PG_SIZE);
  sign("last table...\n");
  LastTable=kealloc(KMEM_KERNEL|KMEM_ALIGNED,PG_SIZE,PG_SIZE);

  if (!sysSpace.directory || !FirstTable || !LastTable)
    errlog(KLOG_SEVERE,KERR_NOMEM,"can't prepare system address space");

  sign("directory: absolute %x\nfirstTable: absolute %x",
       l2a(sysSpace.directory),l2a(FirstTable));
  anykey();
  sign("preparing table\n");
  
  sysSpace.areas=pgAreaSetCreate(&sysSpace);
  sign("created area controller @%x",sysSpace.areas);
  pgaSetup(sysSpace.areas,0,PG_SIZE*PG_TBL_ENTRIES,NULL);
  sign("attached 0..%x to NULL object",PG_SIZE*PG_TBL_ENTRIES);

  return intleave(SUCCESS);
}
  
/**** modinit ****
      {"Paging Core",INIT_STAGE2|INIT_MISC,pgCoreInit},
******************/
