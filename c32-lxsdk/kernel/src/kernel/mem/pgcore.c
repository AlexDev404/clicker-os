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
#include <sys/kalloc.h>
#include <sys/interrpt.h> // for the PageFault handler
#include <mem/memmap.h>
#include <einstein.h>     
#include <sys/sos.h>      // for the "paging" flag
#include <mem/memobj.h>

//! the system address space descriptor.
pgSpace sysSpace;

//! counts how many faults have occured.
int pgNbFaults;
int pgActivated=0; // set to 1 when paging is activated.


//! maps intel bits to message codes.
moMessageCode pgerrors[]={
  MOMSG_ERROR|MOERR_PAGE,      /* P=0, mode==free */
  MOMSG_ERROR|MOERR_PROTECTED, /* P=1, U=0, W=0 */
  MOMSG_COMMAND|MOCMD_ZERO,    /* P=0, mode==zero */
  MOMSG_ERROR|MOERR_PROTECTED, /* P=1, U=0, W=1 (ignored) */
  MOMSG_COMMAND|MOCMD_SWAP,    /* P=0, mode==ondisk */
  MOMSG_ERROR|MOERR_NOWRITE,   /* P=1, U=1, W=0 */
  MOMSG_ERROR|MOERR_LOCKED,    /* P=0, mode==locked */
  MOMSG_VOID,                  /* P=1, U=1, W=1 : error shouldn't occur */
};



#ifdef PG_HAS_EXCEPTION
//! interrupt handler descriptor for page faults
irqHandler pageFaultHandler={pname:"paging.c handler"};

//! page faults Handler function
/*! \ingroup pager 
 *  It is possible for paging extensions to modify the content of 
 *  pgExtraHandler so that it will hook faults (for instance, in
 *  order to implement CopyOnWrite, or things like this.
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
  dword addr=pgGetPageFaultAddress();
  pgSpace *sp=pgCurrSpace();
  pgEntry *pte;
  int pde=addr>>22;
  moClass* mc;

  enter(DBMEM|DBPAGING,"pageFault Handler");


  sign("caught %2x",no);
  pgNbFaults++;
  sign("cr3 = %x - cr2 = %x\n",
	pgGetDirectoryAddress(),pgGetPageFaultAddress());
  pte=_mapEntry((void*)addr);
  sign("checking table %x presence",pde);

  if (!(pgIsPresent(sp->directory[pde]))){
    DbMsk=0;
    log(KLOG_PANIC,0,"non-present table %x!",pde);
    irqDumpState((void*)no);
    //    logBackTrace(((excCpuState*)no)->ebp);
    fatal("invalid page table reference");
    return intleave(FAIL);
  }
  

  sign("pgEntry is @ %x:%x",pte,*pte);
  mc=sp->infos[pde].moClass;
  if (mc && !mc->handler)
       errlog(KLOG_SEVERE,KERR_NOENT,"no handler for memory class %x",mc);

  if (pgIsZero(*pte)) {
    sign("auto-zero page detected...\n");
    if (mc && (mc->flags&MO_HANDLE_ZERO)) {
      moObject *mo;
      if (!mc->find || !mc->find(mc,(void*)addr,&mo)) mo=NULL;
      return intleave(mc->handler(mc,mo,MOCMD(ZEROPAGE,addr)));
    }
    else return intleave(pgZeroPage(pte,(void *)addr));
  } else {
    moObject *mo=NULL;
    /* PAger 1.0 doesn't support copy-on-write protection, but it
       allows definition of a sub-handler for such cases
    */


    if (pgExtraHandler && pgExtraHandler(mc,pte,(void*)addr))
      return intleave(SUCCESS);
    if (mc && (!mc->find || mc->find(mc,(void*)addr,&mo))) {
      kStatus stat=FAIL;
      log(KLOG_LOG,0,"propagating fault %x to moclass %x (h@%x)",
	  addr,mc,mc->handler);
      stat=mc->handler(mc,mo,MOERR(PAGE,addr));
      log(KLOG_LOG,0,"propagated (%i).",stat);
      return intleave(stat);
    }
  }
  return intleave(FAIL);
}
#endif

/**** modinit_h ****/
kStatus pgCoreInit()
{
  enter(DBINIT,"paging::init");
  if (!paging) {
    kprint("not started");
    return intleave(SUCCESS);
  }

  
