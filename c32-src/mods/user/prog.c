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
//#define __MODULE__
#include <api/kernel.api>

#include <sys/global.h>
#include <sys/kds.h>
#include <api/paging.h>
#include <mem/memobj.h>
#include <mem/prog.h>
#include <einstein.h>
//#define __MOD_USE_SEGMENTS__
//#include <usemod.h>
#include <x86/descrtbl.h>
#include <mem/pager2.h>



/*********************************************************************
 ** CLASS RESOURCES                                                 **
 **-----------------------------------------------------------------**
 *********************************************************************/

moObject *progNew(moClass* class,progInit *params);
kStatus progKill(moClass* class,moObject *myMo);
kStatus progFind(moClass* class,void *addr, moObject **res);
kStatus progMan(moClass* class,moObject *it, moMessage msg);

/*! \addtogroup moduser
 * @{
 */
moClass progClass=(moClass){
	id:{name:"PROG"},
	ver:mkVersion(0,1),
	flags:MO_NORMAL|MO_HANDLEZERO,
	new:(moNew*)progNew,
	kill:progKill,
	find:progFind,
	handler:(moHandler*)progMan,
	ipsize:sizeof(progInit),
	vtable:NULL
};


//======================================================================
//! "program" segment builder.
// ---------------------------------------------------------------------
/*! we receive size of 'data' and 'code' section and the required DPL
 *  in the progInit structure. 
 *///===================================================================
moObject *progNew(moClass *class,struct progInit *params)
{
#undef __FAIL_RETURN
#define __FAIL_RETURN(x) { leave(); goto failed;}
  moObject *me=NULL;
  moAlias *alias=NULL;
  moAlias *anext=NULL;
  pgCluster *local=NULL;
  progController *pc=NULL;
  word csel=0,dsel=0;

  enter(DBMISC,"moProg::moProg");

  sign("params: ldt=%x, base=%x, codesize=%i, dpl=%i\n",params->ldt,
	params->base,params->csize,params->dpl);

  if (!params->ldt) {
	sign("auto-select ldt.\n");
	params->ldt=getSysGlocals()->thread->pnfo->ldt;
  }
  sign("o allocating memory for descriptor...");
  me=(moObject*)kalloc(KMEM_USER,sizeof(moObject));
  alias=(moAlias*)kalloc(KMEM_USER,sizeof(moAlias));
  anext=(moAlias*)kalloc(KMEM_USER,sizeof(moAlias));
  pc=(progController*)kalloc(KMEM_USER,sizeof(progController));
  
  sign("got %x\n",me);
  if (!me || !alias || !anext || !pc) {
   errlog(KLOG_ERROR,KERR_NOMEM,"lacks memory for MO(PROG) control structure");
  } else {
    dword base;


    sign("o acquiring selectors (ldt=%x)...",params->ldt);
    if (!(csel=segSelect(params->ldt))) errsign(KERR_STARVE,"no selectors");
    if (!(dsel=segSelect(params->ldt))) errsign(KERR_STARVE,"no selectors");
    sign("data = %x, code = %x\n",dsel,csel);

    sign("o creating a local cluster for %x .. %x",params->base,
	 params->base+(params->wsize<<12)-1);
    local=pgClusterNew(class);
    sign(" defining region ...");
    anykey();
    if (!pgClusterRegion(local,params->base,(params->wsize<<12)-1))
      errlog(KLOG_ERROR,KERR_NOMEM,"cannot create region");
    sign("ok\n");
    anykey();
    sign("o allocating %x pages...",params->psize);
    pgClusterSetMode(local,PGCLUSTER_BOTTOM);
    anykey();

    if ((base=pgClusterGet(local,params->psize))==-1) {
      errlog(KLOG_ERROR,KERR_NOMEM,"cannot allocate %x pages for PROG (reason: %i)",
		params->psize,errno);
    }
    sign("got %x\n",base);
    pgClusterSetMode(local,PGCLUSTER_NORMAL);
    anykey();

    sign("o setting descrtbl entry (asize=%x, csize=%x)...",
	  params->asize,params->csize);
    segSetSegment(params->ldt, dsel, (void*)base, (params->asize<<12),
		  IATYPE_DATA|IADATA_RW|(params->dpl*IATYPE_DPL1),
		  IAFLAG_GRAN4K|IAFLAG_BIG);

    segSetSegment(params->ldt,csel, (void*)base, (params->csize<<12),
		  IATYPE_CODE|IACODE_READABLE|(params->dpl*IATYPE_DPL1),
		  IAFLAG_GRAN4K|IAFLAG_BIG);

    sign("unlocking...");
    segUnlock(params->ldt,csel);
    segUnlock(params->ldt,dsel);
    sign("ok\n");

    *pc=(progController){
      mo: me, codesel: csel, datasel: dsel, work: local, ext: NULL,
      limit: params->asize
    };

    sign("storing results in moObject...\n");
    anykey();
    *me=(moObject){
      base:(void*)base, size:(params->wsize<<12), alist:alias,
      controller:pc,
    };
    *alias=(moAlias){selector:csel, table: params->ldt, next: anext};
    *anext=(moAlias){selector:dsel, table: params->ldt, next:NULL};

    log(KLOG_DEBUG,0,"adding memory object PROG (%x).",me);
    moAddObject(class,me);
  }
  leave();
  return me;
 failed:
  if (local) pgClusterKill(local);
  if (me) kfree(me);
  if (csel) segFree(params->ldt,csel);
  if (dsel) segFree(params->ldt,dsel);
  if (anext) kfree(anext);
  if (alias) kfree(alias);
  return NULL;
}

//===============================================================
//! kills a program segments
//---------------------------------------------------------------
/*! returns resource and memory used by control structures.
 *  we *must* ensure that no more threads are active in that 
 *  context before destroying it !
 *///============================================================
kStatus progKill(moClass *class,moObject *myMo)
{
  
  enter(DBMEM,"prog::~prog");
  sign("killing prog @ %x",myMo);
  leave();
  return SUCCESS;
}

//---------------------------------------------------------------
//! Lookup for a memobj owning a given address
/*! WARNING, you MUST set a size of 1 to handle the limit case
 *  of addr == object.base (check moCompare if u don't trust me)
 *///------------------------------------------------------------
kStatus progFind(moClass *class,void *addr, moObject **res)
{
  moKey k={addr,1};
  enter(DBMEM|DBMISC,"prog::find");
  *res=(moObject*)moFindObject(class,&k);
  log(KLOG_DEBUG,0,"PROG(class %x) finder result on %x: %x",class,addr,*res);
  return intleave(res!=NULL);
}

//! PROG memory class messages handler.
/*! It mainly handles the ZEROPAGE message (from the page fault
 *  interrupt) by allocating a page. If it resides in the "code"
 *  part, then the page is marked readonly.
 */
kStatus progMan(moClass *class,moObject *it, moMessage msg)
{
//  pgSpace *s=pgCurrSpace();
  progController *pc;
  log(KLOG_DEBUG,0,"PROG messages handler (cr3=%x, cr2=%x, mo=%x)",
		pgGetDirectoryAddress(),pgGetPageFaultAddress(),it);

  switch(MOMSG_TYPE(msg)) {
  case MOMSG_COMMAND:
    if (!it) return FAIL;
    pc=(progController*)it->controller;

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
  return FAIL;
}
/*! @} */
kStatus progDoInit()
{
  enter(DBINIT,"prog::init");

  sign("creating an objects tree...\n");
  anykey();
  progClass.objects=(avlTree)setEmptySet(&setAvlClass,sizeof(moObject),
					2*sizeof(dword),moCompare);
  sign("registering the class...\n");
  anykey();
  moRegisterClass(&progClass);

  if (moFindClass(progClass.id.id)==&progClass) {
	  sign("all done!\n");
	  log(KLOG_LOG,0,"memory class PROG sucessfully registered\n");
	  return intleave(SUCCESS);
  }
  return intleave(FAIL);
}

