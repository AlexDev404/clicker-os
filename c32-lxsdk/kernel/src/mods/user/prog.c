/*****************************************************************************
 ** Name:	Program        						    **
 ** Class:	Memory Object						    **
 **=========================================================================**
 ** Goal: 	This is the default program environment                     **
 **-------------------------------------------------------------------------**
 ** Initial Release: Pype - 3.4.1 - needed to create threads...             **
 ** Last debug: none							    **
 ** Last Change : Pype - 6.4.1 - bottom page marked "?" to catch errors     **
 ****************************************************************************/

#include <api/kernel.api>

#include <sys/global.h>
#include <sys/kds.h>
#include <api/kpaging.api>
#include <mem/moclass.h>
#include <mem/prog.h>
#include <x86/descrtbl.h>




/*********************************************************************
 ** CLASS RESOURCES                                                 **
 **-----------------------------------------------------------------**
 *********************************************************************/

moObject *progCreate(moClass *class,struct progInit *params);

moDestroy progDestroy;
moHandler progHandler;

progClass progCoreClass={
  _: {
    pname:"prog",
    size:sizeof(progClass),
    ipsize:sizeof(progInit),
    mode: MOCLASS_KREFERENCE,
    super:&moDefaultClass,
    handler:progHandler,
    create: (moCreate*)progCreate,
    destroy: progDestroy,
    implements:{each:{
      cmd:MOCLASS_UNPACKED(MOCMD_INITDONE),
      qry:MOCLASS_NONE,
      err:MOCLASS_NONE,
    }
    }
  }
};

moClass progPoolClass={
  pname:"ufree",
  size:sizeof(moClass),
  mode: MOCLASS_POOL,
  super: NULL,
};


#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto fail;} //#!error
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(moObject*,x) //#
//======================================================================
//! "program" segment builder.
// ---------------------------------------------------------------------
/*! we receive size of 'data' and 'code' section and the required DPL
 *  in the progInit structure. 
 *///===================================================================
moObject* //#!type
progCreate(moClass *class,struct progInit *params)
{
  progObject *me=NULL;
  pgfList *frames=NULL;
  pgAreaInfo *area=NULL;
  
  word csel=0,dsel=0;

  enter(DBMISC,"moProg::moProg");

  sign("params: ldt=%x, base=%x, codesize=%i, dpl=%i\n",params->ldt,
	params->base,params->csize,params->dpl);

  if (!params->ldt) {
	sign("auto-select ldt.\n");
	params->ldt=getSysGlocals()->thread->pnfo->ldt;
  }
  sign("o allocating memory for descriptor...");
  if (!(me=(progObject*)kalloc(KMEM_USER,sizeof(progObject)))) 
    errlog(KLOG_ERROR,KERR_NOMEM,"lacks memory for PROG control structure");
    
  sign("got %x\n",me);
  
  me->_class=(progClass*)moFindClass("prog");
  me->work._class=&progPoolClass;
  
  sign("o acquiring selectors (ldt=%x)...",params->ldt);
  if (!(csel=segSelect(params->ldt))) errsign(KERR_STARVE,"no selectors");
  if (!(dsel=segSelect(params->ldt))) errsign(KERR_STARVE,"no selectors");
  sign("data = %x, code = %x\n",dsel,csel);
  anykey();
  
  /** 
   * 0..CSIZE : this is the 'text' section. should be allocated and set to
   *            EXECUTE rights.
   * CSIZE..PSIZE : this is the 'data&bss' section, which will be used by
   *            the program. It is allocated and set to AUTOZERO rights
   * PSIZE..WSIZE : this is the region where program-specific objects will
   *            go (heap, stacks, etc). It is defined as a pool pointed
   *            by me->work.
   * WSIZE..ASIZE : this is what we want the PROG to have access to. It could
   *            receive message buffers and things alike. we do nothing with
   *            pages for this one (since it's not the responsibility of PROG
   *            per se, but we make sure the DATA segment will be large enough
   *            to contain it.
   */

  if (params->base==PROG_AUTOALLOC) {
    /** we should let the system decide where the object goes */
    sign("o searching a region for %x pages",params->wsize);
    if (!pgaAlloc(NULL,params->wsize<<12,NULL,&(me->work)))
      errlog(KLOG_ERROR,0,"failed to alloc %x pages for MO(PROG)", params->wsize);
    params->base=pgaBase(me->area);
  } else {
    dword wsize=params->wsize<<12;
    pgAreaInfo *area=pgaLookup(NULL,params->base);
    moObject *provider = area->owner;

    vaddr_t b=pgaBase(area), l=pgaLimit(area);

    /** we know where the object should go. Let's make it so
     *  Note that the range may currently be used by a pool.
     *  - 'release' the generic-pool area to our pool.
     *  - 'allocate' from our pool the 'extra-head' for the initial pool
     *  - 'allocate' from our pool the 'extra-tail' for the initial pool
     *  What is left is our zone.
     */
    sign("o creating a pool for [%x..%x]",params->base, params->base+wsize-1);
    anykey();

    if (area->owner->_class->mode != MOCLASS_POOL || pgaSize(area)<wsize)
      errsign(KERR_INUSE,"area %s@%x cannot fit\n",area->owner->_class->pname,
	      area->owner);
	
    pgaRelease(NULL,b,l,provider,&(me->work));
    if (b<params->base) pgaAlloc(NULL,params->base-b,&(me->work),provider);
    if (l>params->base+wsize) 
      pgaAlloc(NULL,(params->base+wsize-l)|PGA_TOPDOWN,&(me->work),provider);
  }

  if (!(area=pgaAlloc(NULL,params->psize<<12,&(me->work),(moObject*)me)))
    errlog(KLOG_ERROR,0,"cannot allocate %x pages in PROG.pool",
	   params->psize<<12);
  
  sign("o allocating %x pages...",params->psize);
  anykey();
  {
    vaddr_t stext=params->base;
    vaddr_t sdata=params->base+(params->csize<<12);
    vaddr_t _end  =params->base+(params->psize<<12);
    
    frames=mmAllocMulti(MM_PAGED,(sdata - stext)>>12);

    pgSetMap(stext, sdata-1,frames,PGMAP_READWRITE);
    pgSetMap(sdata, _end-1, NULL, PGMAP_AUTOZERO);
    anykey();

    pgListDrop(frames);
    me->base    = stext;
    me->codeend = sdata;
    me->limit   = _end;    
  }    
  
  sign("o setting descrtbl entry (asize=%x, csize=%x)...",
       params->asize,params->csize);
  segSetSegment(params->ldt, dsel, params->base, (params->asize<<12),
		IATYPE_DATA|IADATA_RW|(params->dpl*IATYPE_DPL1),
		IAFLAG_GRAN4K|IAFLAG_BIG);
  
  segSetSegment(params->ldt,csel, params->base, (params->csize<<12),
		IATYPE_CODE|IACODE_READABLE|(params->dpl*IATYPE_DPL1),
		IAFLAG_GRAN4K|IAFLAG_BIG);
  
  sign("unlocking...");
  segUnlock(params->ldt,csel);
  segUnlock(params->ldt,dsel);
  sign("ok\n");

  me->codesel=csel; me->datasel=dsel;

  
  log(KLOG_DEBUG,0,"adding memory object PROG (%x).",me);
  
  return xleave(moObject*,me);
 fail:
  if (area) 
    pgaRelease(NULL, pgaBase(area), pgaLimit(area), (moObject*)me, NULL);
  if (me) kfree(me);
  if (csel) segFree(params->ldt,csel);
  if (dsel) segFree(params->ldt,dsel);
  return NULL;
}

//===============================================================
//! kills a program segments
//---------------------------------------------------------------
/*! returns resource and memory used by control structures.
 *  we *must* ensure that no more threads are active in that 
 *  context before destroying it !
 *///============================================================
kStatus progDestroy(moClass *class,moObject *myMo)
{
  
  enter(DBMEM,"prog::~prog");
  sign("killing prog @ %x",myMo);
  leave();
  return SUCCESS;
}

//! PROG memory class messages handler.
/*! It mainly handles the ZEROPAGE message (from the page fault
 *  interrupt) by allocating a page. If it resides in the "code"
 *  part, then the page is marked readonly.
 */
kStatus progHandler(moClass *class, moObject *it, moMessage msg)
{
  progObject *prog=(progObject*) it;
  log(KLOG_DEBUG,0,"PROG messages handler (cr3=%x, cr2=%x, mo=%x)",
      pgGetDirectoryAddress(),pgGetPageFaultAddress(),it);

  switch((unsigned)msg.code) {
  case MOMSG_COMMAND|MOCMD_INITDONE:
    log(KLOG_DEBUG,0,"locking memory object for user-level");
    pgSetMap(prog->base, prog->codeend, NULL, PGMAP_EXECUTE);
    return SUCCESS;
  default:
    log(KLOG_DEBUG,0,"PROG received unexpected message %x",msg.code);
  }
  /*  switch(MOMSG_TYPE(msg)) {
      case MOMSG_COMMAND:
      switch(MOMSG_CODE(msg)) {
      case MOCMD_ZEROPAGE:
      if ((int)msg.io < pc->codeend) {
      log(KLOG_DEBUG,0,"allocating a code page");
      pgTake((void*)((dword)(msg.io)&0xfffff000),1,PG_USER);
      } else {
      log(KLOG_DEBUG,0,"allocating a data page");
      pgTake((void*)((dword)(msg.io)&0xfffff000),1,PG_USER|PG_WRITABLE);
      }
      
      return SUCCESS;
      break;
      }
      }
  */
  return FAIL;
}
/*! @} */
kStatus progDoInit()
{
  enter(DBINIT,"prog::init");

  sign("registering the class...\n");
  anykey();
  if (moRegisterClass((moClass*)&progCoreClass)) {
    sign("all done!\n");
    log(KLOG_LOG,0,"memory class PROG sucessfully registered\n");
    return intleave(SUCCESS);
  }
  return intleave(FAIL);
}

