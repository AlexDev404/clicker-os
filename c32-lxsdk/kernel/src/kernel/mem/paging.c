/***************************************************************
 ** Pager v1.0                                                **
 **-----------------------------------------------------------**
 ** Provides minimal services for paged memory support        **
 ** services.sys.paging:                                      **
 ** - allocate/free a page table                              **
 ** - view any page table                                     **
 ** - allocate a zone within a page table.                    **
 **-----------------------------------------------------------**
 ** If major modifications have to be done, i suggest to put  **
 ** them into a module rather than crazy-patching this file   **
 **-----------------------------------------------------------**
 ** Initial release : pype - about 05.03.01                   **
 ** Last Change : pype - 26.3.1 : pfault handler supports ZERO**
 **      pype - 04.04.01 : bigZone function added             **
 **      pype - 27.04.01 : MO_HANDLEZERO support              **
 **  pype - 24.2.2 : new MEMMAP support                       **
 ***************************************************************/

#define __HANDLER_EXTENSION__

//#define __NO_DEBUG__

#include <sys/global.h>
#include <mem/paging.h>
#include <sys/kalloc.h>
#include <sys/display.h>  // some color changes in pgInit :(
#include <sys/interrpt.h> // for the PageFault handler
//#include <lostzone.h>     // for memory mapping
#include <mem/memmap.h>
#include <einstein.h>     
#include <sys/sos.h>      // for the "paging" flag
#include <mem/memobj.h>

pgSpace sysSpace;
int pgNbFaults;
int pgActivated=0; // set to 1 when paging is activated.
#include "pghelper.c"

#define paging (SOS_env()->flags & KFLG_PAGING)
pgEntry *_mapEntry(void* apos);
extern pgExtraHandlerType* pgExtraHandler;

#ifdef PG_HAS_EXCEPTION
//! interrupt handler descriptor for page faults
irqHandler pageFaultHandler={pname:"paging.c handler"};

/*! \defgroup pager microkernel.pager
 *  Paged memory support 
 */


//! page faults Handler function
/*! \ingroup pager */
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
    if (mc && (mc->flags&MO_HANDLEZERO)) {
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


#ifdef __HANDLER_EXTENSION__
    if (pgExtraHandler && pgExtraHandler(mc,pte,(void*)addr))
      return intleave(SUCCESS);
#endif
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


//----------------------------------------------------------
/*! modify the PTE entry (for address addr) to allocate a
 *  new "clean" physical page
 *  "ACCESSED" and "DIRTY" flags are reset.
 *///-------------------------------------------------------
pgZeroPage(pgEntry *pte,void *addr)
{
  dword page=0;

  enter(DBALLOC|DBPAGING,"paging::zero");
  sign("allocating a page.\n");
  addr=(void*)(((dword)addr)&0xfffff000);
  page=mmAlloc(MM_PAGED);

  if (page!=MM_NOTFOUND) {
    sign("setting page %x frame to %x\n",addr,page);
    pte->raw=(pte->raw&0xfff)|(page<<12)|PG_PRESENT;
    /* pype - 12.7.1 - replaced a a2l((void*)page) by a2l(addr).
     * the page is a page frame and invlpg requires a logical address!
     */
    pgFlushOneTlb(a2l(addr));
    sign("wiping...");
    memset(a2l((void*)addr),0,PG_SIZE);
    pte->raw=(pte->raw&~(PG_ACCESSED|PG_DIRTY));
    sign("done\n");
    return intleave(SUCCESS);
  } else {
    dword ebp;
    log(KLOG_SEVERE,KERR_NOMEM,"no more free page frames for %x",addr);
    asm volatile("movl %%ebp,%0":"=g"(ebp));
    logBackTrace(ebp);
  }
  return intleave(FAIL);
}

extern mmManager bitMemMan;

mmRegion kPagedRegion={
	pname:"system pages pool",
	base: 0x01000000>>MM_PAGESIZE, // leave the first 16Mb unused (for buffers)
	limit:0x02000000>>MM_PAGESIZE, // just take 8Megs for system zone.
	attr: MM_PAGED,
};

//===========================================================
// Initialisation
//===========================================================
#ifdef __TEST_PAGER__
#include "../tests/paging.c"
#endif
//-----------------------------------------------------------------------
//! Initialisation of paging system
/*! Builds the Paging Directory and system tables. If needed, we also
 *  install a handler for page faults.
 * WARNING! the paging activation needs a system heap, so we REQUIRE
 * it to happen at stage 2 of initialisation.
 *///---------------------------------------------------------------------
/**** modinit_h ****/
kStatus pgInit()
{
  enter(DBINIT,"paging::init");
  if (!paging) {
    kprint("not started");
    return intleave(SUCCESS);
  }

  sign("declaring a MM_PAGED region:");
  anykey();
  mmRegionRegister(&kPagedRegion,&bitMemMan);
  mmArea(kPagedRegion.base, kPagedRegion.limit-kPagedRegion.base, 
	 MM_FREE,MM_PAGED);

  sign("allocating memory\n");
  sign("directory...\n");
  sysSpace.directory=_newTbl();
  sign("first table...\n");
  sysSpace.FirstTable=_newTbl();
  sign("use table...\n");
  sysSpace.infos=(pgTableNfo*)
    kalloc(KMEM_KERNEL,PG_TBL_ENTRIES*sizeof(pgTableNfo));
  sign("last table...\n");
  sysSpace.LastTable=_newTbl();

  if (!sysSpace.directory || !sysSpace.FirstTable ||
      !sysSpace.infos || !sysSpace.LastTable)
    errlog(KLOG_SEVERE,KERR_NOMEM,"can't prepare system address space");

  memset(sysSpace.infos,0,PG_TBL_ENTRIES*sizeof(pgTableNfo));

  sign("directory: absolute %x\nfirstTable: absolute %x",
       l2a(sysSpace.directory),l2a(sysSpace.FirstTable));
  anykey();
  sign("preparing table\n");
  {
    int i;
    pgEntry defaultPDE=pgMkEntry(PG_FREE,0,0);
    pgEntry firstPDE=pgMkEntry(PG_PRESENT,0,(dword)l2a(sysSpace.FirstTable));
    pgEntry defaultPTE=pgMkEntry(PG_PRESENT,0,0);

    sign("writing PageDirectory");
    sysSpace.directory[0]=firstPDE;
    sysSpace.directory[PG_TBL_ENTRIES-2]=
      pgMkEntry(PG_PRESENT,0,(dword)l2a(sysSpace.directory));
    sysSpace.directory[PG_TBL_ENTRIES-1]=
      pgMkEntry(PG_PRESENT,0,(dword)l2a(sysSpace.LastTable));
    for (i=1;i<PG_TBL_ENTRIES-2;i++) {
	sysSpace.directory[i]=defaultPDE;
	sign(".");
    }
    sign("done\nwriting First PageTable");
    anykey();
    for (i=0;i<PG_TBL_ENTRIES;i++) {
      defaultPTE.ia.frame_addr=i;
      sysSpace.FirstTable[i]=defaultPTE;
      sign(".");
    }
    sign("done\n");
  }
  anykey();
  sysSpace.pdbr_copy=(dword)l2a(sysSpace.directory);
  sign("pdbr will be @ physical %x",sysSpace.pdbr_copy);
  anykey();
#ifdef PG_HAS_EXCEPTION
  sign("installing a PAGE FAULT handler\n");
  anykey();
  irqSetHandler(exc(PG_FAULT_EXC),&pageFaultHandler,
		irqPageHandler,NULL,
		IRQ_ACTIVE|IRQ_MAYBLOCK|IRQ_LEVELBLOCK|IRQ_EXCEPTION,7);
#endif
#ifndef __NO_PFV__
  sign("initialising last table ...\n");
  anykey();
  _init_table(sysSpace.LastTable);
#endif
  sign("activating paging...");
  anykey();
  enablePaging();
  pgActivated=1;
  kprint("Paging %CEnabled!%C",CON_COLOR(LCEYLAN,BLACK),CON_COLOR(LGREY,BLACK));
  sign("ok\n"); anykey();
  sign("storing address space pointer...\n");
  anykey();
  getSysGlocals()->space=&sysSpace;
  leave();
  return SUCCESS;
}

/*! \addtogroup pager
 *  @{
 */

//----------------------------------------------------------------------------
//! Frees a page table
/*! includes modifying the page directory and freeing physical memory used
 *  for the table. Also free all physical frames allocated within the table
 *///-------------------------------------------------------------------------
kStatus pgFreeTable(pgSpace *s,int entry)
{
  if (!s) s=&sysSpace;
  enter(DBPAGING,"paging::freeTable");
  sign("SpaceId = %x , entry %i\n",s,entry);
  anykey();
  if (!entry) fail("attempt to free system table");
  if (!pgIsPresent(s->directory[entry]))
    fail("attempt to free a unused table");
  _giveBack(_mapTable(entry),0,PG_TBL_ENTRIES);
  mmPage(pgFrameNo(s->directory[entry]),MM_FREE,MM_PAGED);

  s->directory[entry]=pgMkEntry(PG_FREE,0,0);
  pgFlushTlbs();
  return intleave(SUCCESS);
}



//----------------------------------------------------------------------------
//! Creates a new page table for a given memory class
/*! Includes looking for a free entry in directory, allocating physical 
 *  memory for the table itself and building the table.
 *  \return: the modified page directory entry number.
 * \note: we assume no entry was pointing to the new table, so we need no 
 * "flush" of TLB buffers after the modification.
 * \returns: -1 if no page table can be allocated
 *///------------------------------------------------------------------------- 
int pgNewTable(pgSpace *s,moClass *clss)
{
  int i;
  ulong table=0;
  enter(DBPAGING,"newTable");
  if (!s) s=&sysSpace;
  sign("looking up for a free slot (free=%i)",s->nextFree);
  for (i=(s->nextFree+1)%PG_TBL_ENTRIES;
       i!=s->nextFree && !pgIsFree(s->directory[i]);
       i=(i+1)%PG_TBL_ENTRIES) sign(".");
  if (!pgIsFree(s->directory[i])) {
    sign("cannot allocate entry\n");
    return intleave(-1);
  }
  sign("storing free pointer %i for next call\n",i);
  anykey();
  s->nextFree=i;
  sign("allocating a page for holding the table.\n");
  table=mmAlloc(MM_PAGED);

  sign("got %x\n",table);
  anykey();
  if (table!=MM_NOTFOUND) {
    pgEntry toSet=pgMkEntry(PG_PRESENT,0,table<<12);
    sign("changing Page Directory entry\n");
    s->directory[i]=toSet;
    sign("setting informations\n");
    anykey();
    s->infos[i].moClass=clss;
    s->infos[i].free=0;
    s->infos[i].single=PG_NIL;
    sign("initialising the table...\n");
    anykey();
    _init_table(_mapTable(i));
    return intleave(i);
  } else {
    sign("cannot allocate table\n");
    anykey();
    return intleave(-1);
  }
}

//====================================================================
/* PageTables viewing service. 
 * Allow to get a pointer to a page table defined through space[idx]
 * and to perform modifications on this table, then validating all
 * modifications at once
 *///==================================================================

//--------------------------------------------------------------------
//! Get a memory region to view a page table
/*! \param idx: page Directory entry to be mapped
 *  If the table exists, we return SUCCESS and _t_ gets the table 
 *  descriptor
 *///-----------------------------------------------------------------
kStatus pgMapTable(pgSpace *s, int idx, pgTable *t)
{
  enter(DBPAGING|DBALLOC,"paging::mapTable");
  sign("checking range...");
  if (idx<0 || idx>1023) return intleave(FAIL);
  sign("checking present bit...");
  if (pgIsZero(s->directory[idx])) {
    pgEntry x;
    sign("forcing table auto-allocation\n");
    x=*_mapTable(idx);
  }
  if (pgIsPresent(s->directory[idx])) {
    sign("okay.");
    t->space=s;
    t->idx=idx;
    t->datas=_mapTable(idx);
    t->free=s->infos[idx].free;
    t->single=s->infos[idx].single;
    sign("datas @ %x -- FreeList @ %x\n",t->datas,t->free);
    return intleave(SUCCESS);
  }
  return intleave(FAIL);
}

//! frees an alias (and confirms operations performed on the table).
void pgUnmapTable(pgTable *p)
{
  p->space->infos[p->idx].free=p->free;
  p->space->infos[p->idx].single=p->single;
  pgFlushTlbs();
}


//====================================================================
//  Logical memory Allocation / dellocation within a page table
//
//====================================================================
  
//--------------------------------------------------------------------
//! allocates a zone of _size_ pages
/*! returns the number of the zone's first page or -1 if no zone is 
 *  available
 *///-----------------------------------------------------------------
dword pgGetZone(pgTable* tbl, int size)
{
  int magn; // needed "magnitude"
  int t;    // start of allocated zone index
  int w;    // work pointer
  int allocated;
  pgEntry *prev=NULL; // previous "magnitude" class

  enter(DBPAGING|DBALLOC,"paging::getZone");

  if (size<1 || size>1024) 
    log(KLOG_PANIC,KERR_PARAM,"invalid size %x for paging::getZone");

  if (size==1 && tbl->single!=PG_NIL) {
    sign("allocating a single page\n");
    anykey();
    allocated=tbl->single;
    sign("unlinking %x...",allocated);
    _unlink_single(tbl,tbl->datas+allocated);
    sign("done \n");
    return intleave(allocated);
  }

  sign("requested ");
  magn=_magnitude(size);

  sign("looking up for right class...");
  anykey();
  if ((t=_choose_class(tbl,magn,&prev,size))!=-1) {
    pgEntry *e=&(tbl->datas[t]);
    pgEntry wipe={ia:{PG_ZERO}};
    int e_size;
    int e_magn;
    int sz;

    sign("got %x (= PTE@%x[%x %x]).",t,e,*e,size>1?*((int*)(e+1)):-1);
    sign("preparing allocation in table %i(%4x,%4x,%x).\n",
	 tbl->idx,tbl->free,tbl->single,tbl->datas);
    anykey();
    e_size=extra(*e).size;
    e_magn=1<<(e->h.magn-12);

    sign("allocating in zone %4i of size %x\n",t,e_size);
    anykey();
    allocated=t+e_size-size;
    sz=allocated-t; /* remaining size */
    sign("initial: %x, allocated: %x, new size=%x, limit=%x\n",
	t,allocated,sz,(e_magn/2));
    extra(*e).size=sz;
    if (sz>2)
      tbl->datas[allocated-1]=tbl->datas[t+e_size-1];
    else if (sz==1) {
      e->h.flags=PG_FREE|PG_HEAD|PG_TAIL;
      e->h.magn=PG_4K;
    }
    if (sz>(e_magn/2)) {
      sign("no magnitude change needed\n");
      anykey();
    } else {
      int nmag;
      sign("magnitude change required\n");
      anykey();
	_unlink_zone(tbl,e,prev);
      if (sz>1) {
	sign("computing new ");
	nmag=_magnitude(sz);
	e->h.magn=nmag;
	sign("inserting...\n");
	anykey();
	_insert_in_list(tbl,e);
      }
    } // if ("no magnitude change")

    sign("wiping allocated zone...");
    anykey();
    for (w=allocated;w<allocated+size;w++)
      tbl->datas[w]=wipe;
    sign("done\n");
    anykey();
  } else return intleave(-1);
  return intleave(allocated);
}

//------------------------------------------------------------------
//! frees a memory zone
/*! physical pages are freed. If some page have been swapped, the 
 *  memory object has to declare them free to the swapper before
 *  calling this function.
 *  If some pages have physical memory attached but marked as 
 *  not-present, they'll be ignored by this funcion (and thus 
 *  physical memory got lost :(
 *///---------------------------------------------------------------
kStatus pgFreeZone(pgTable *tbl, dword idx, int size)
{
  int i;
  pgEntry wiper={h:{PG_FREE}};
  pgEntry *e;
  enter(DBPAGING|DBALLOC,"paging::freezone");
  sign("table index is %i",tbl->idx);
  anykey();
  if (idx+size-1<PG_TBL_ENTRIES) {
    int sz,mag;

    sign("freeing physical memory used in %i..%i\n",idx,idx+size);
    anykey();
    _giveBack(tbl->datas,idx,idx+size);

    sign("wiping zone...");
    anykey();
    for (i=idx;i<idx+size;i++) {
      if (!pgIsFree(tbl->datas[i]))
	tbl->datas[i]=wiper;
      else return intleave(FAIL);
    }
    sign("ok\n");
    e=&(tbl->datas[idx]);
    sign("merging check (%x,%x)",e,e+size);
    anykey();
    e=_checkAround(tbl,e,size);
    sign("->%x\n",e);
    sign("inserting...");
    anykey();
    _insert_in_list(tbl,e);
  } else {
    errlog(KLOG_ERROR,KERR_PARAM,"pgFreeZone: boundary fault (%4x .. %4x)\n",
		idx,idx+size-1);
  }
  sign("done\n");
  anykey();
  return intleave(SUCCESS);
}

//! returns the biggest magnitude available for this table.
int pgBigZone(pgTable *pt)
{
  int i,j;
  int big=0;
  for(i=pt->free;i!=PG_NIL;i=j) {
    j=pt->datas[i+1].x.bigger;
    if (j==PG_NIL) big=pt->datas[i].h.magn;
  }
  if (!big)
    big=(pt->single!=PG_NIL)?PG_4K:0;
  return big;
}

/*! @} */
/**** modinit ****
      {"Paging",INIT_STAGE2|INIT_MISC,pgInit},
******************/
