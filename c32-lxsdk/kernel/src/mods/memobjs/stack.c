/*****************************************************************************
 ** Name:	Stack (user-level)					    **
 ** Class:	Memory Object						    **
 **=========================================================================**
 ** Goal: 	Dynamic creation of stacks protected against overflows...   **
 **-------------------------------------------------------------------------**
 ** Initial Release: Pype - 3.4.1 - needed to create threads...             **
 ** Last debug: pype - 29.9.1 - corrected pages count in initialisation     **
 ** Last Change : Pype - 6.4.1 - bottom page marked "?" to catch errors     **
 **  Pype - 9.10.3 - moved to KDS2                                          **
 ****************************************************************************/
#include <api/kernel.api>
#include <sys/global.h>
#include <mem/stack.h>

//#include <api/paging.h>
#include <api/kpaging.api>
#include <mem/paging.h>
#include <x86/descrtbl.h>
//#include <mem/pager2.h>
#include <mem/pgareas.h>


/*********************************************************************
 ** CLASS RESOURCES                                                 **
 **-----------------------------------------------------------------**
 ** Descriptions and methods of the memory class "STACK"            **
 *********************************************************************/

stkObject *stkCreate(stkClass* class,stkInit *params);
kStatus stkDestroy(stkClass* class,stkObject *myMo);
//kStatus stkFind(stkClass* class,void *addr, stkObject **res);
kStatus stkHandler(stkClass* class,stkObject *it, moMessage msg);

stkClass stkCoreClass={
  _: {
    pname:"stack",
    size:sizeof(stkClass),
    ipsize:sizeof(stkInit),
    mode:MOCLASS_KREFERENCE,
    super:&moDefaultClass,
    handler:(moHandler*)stkHandler,
    create:(moCreate*)stkCreate,
    destroy:(moDestroy*)stkDestroy,
    implements: {
    },
  }
};

//======================================================================
//! STACK builder
// ---------------------------------------------------------------------
/*! Parameters are given through a unique structure *params.
 *  
 *  Useful returns (covered addresses, allocated segments, etc.)  
 *  will be kept the memory object descriptor
 *  If we ask for DPL 3, pre-allocated pages will be set present and
 *  writable at level 3
 *///===================================================================
stkObject *stkCreate(stkClass *class,stkInit *params)
{
  stkObject *me=NULL;
  //  moAlias *alias=NULL;
  word sel=0;
  pgAreaInfo *area=NULL;


  enter(DBMISC,"stack::stack");

  skiplevel=-1;

  sign("o allocating memory for descriptor...");
  me=(stkObject*)kalloc(KMEM_USER,sizeof(stkObject));
  //  alias=(moAlias*)kalloc(KMEM_USER,sizeof(moAlias));
  sign("got %x\n",me);
  if (me /*&& alias*/) {
    // the base address for our segment
    /* the base address *MUST* be identical to the base address for the data
     * segment if we want to build C-compliant stacks.
     */
    vaddr_t base; 
    vaddr_t stacklowest;

    // asize: how much pages we should allocate.
    int asize=(params->size>>12)+((params->size & 0xfff)?3:2);

    me->_class=class;

    sign("requested size was %x, alloc-size will be %x\n",params->size,asize);
    sign("segSelect = %x\n",*segSelect);
    sign("o acquiring a selector for the stack (ldt=%x)...",params->ldt);
    anykey();
    if (!(sel=segSelect(params->ldt))) goto fail;
    sign("got %x\n",sel);

    base=segGetBase(params->dataseg);
    sign("o segment will start at %x\n",base);
    sign("o allocating %x pages...",asize);
    /*  if ((stacklowest=pgClusterGet(params->cluster?:stkCluster(class),asize))==-1)
	goto fail;
    */
    area=pgaAlloc(NULL,asize*PG_SIZE,NULL,(moObject*)me);
    stacklowest=area->ad.k.base;
    sign("got %x\n",stacklowest);
    anykey();
    sign("o setting descrtbl entry...");
    segSetSegment(params->ldt,sel,base,
		  (stacklowest-(dword)base)+((asize/*-1*/)<<12),
		  IATYPE_DATA|IADATA_RW|IADATA_EXPUP|
		  (params->dpl*IATYPE_DPL1),
		  IAFLAG_GRAN4K|IAFLAG_BIG);

    sign("unlocking...");
    segUnlock(params->ldt,sel);
    sign("ok\n");
    sign("pre-loading the minimum available size (%x)...\n",params->minsize);
    {
      vaddr_t toload=stacklowest+(asize<<12)-(params->minsize<<12);
      pgfList *frames=NULL;
      // --? isn't this way of doing things obsolete ??
      /*      pgTake(toload,params->minsize, PG_USER|PG_WRITABLE );

      if (pgMapTable(pgCurrSpace(),stacklowest>>22,&pt)) {
      pt.datas[(stacklowest>>12)&0x3ff].h.flags=0;
      pgUnmapTable(&pt);
      }*/

      frames=mmAllocMulti(MM_PAGED,params->minsize);
      sign("frames allocated at %x\n",frames);
      anykey();
      if (!frames) goto fail;
      ksemWait(pgCurrSpace()->lock);
      pgSetMap(stacklowest, toload,NULL,PGMAP_AUTOZERO);
      sign("[%x..%x] set in autozero mode\n",stacklowest,toload);
      anykey();
      pgSetMap(toload, toload+params->minsize*PG_SIZE,frames,PGMAP_READWRITE);
      sign("[%x..%x] loaded with frames\n");
      anykey();
      ksemSignal(pgCurrSpace()->lock);
      pgListDrop(frames);
      sign("dropped frames list\n");
      anykey();

    }
    sign("storing results in stkObject...\n");
    anykey();
    *me=(stkObject){
      _class: class,
      area:area,
      selector:sel,
      ldt:params->ldt,
      base:stacklowest,
      size:(asize<<12),
    };
    sign("all done\n");
  }
  leave();
  return me;
 fail:
  sign("undo!\n");
  if (area) pgaSetup(NULL,area->ad.k.base,area->ad.k.limit,NULL);
  if (me) kfree(me);
  if (sel) segFree(params->ldt,sel);
  seterrno(KERR_NOMEM);
  leave();
  return NULL;
}

//===============================================================
//! Destroys a stack
//---------------------------------------------------------------
/*! release every used resources (covered addresses, memory used
 *  in controlers, etc)
 *///============================================================
kStatus stkDestroy(stkClass *class,stkObject *me)
{
  mmAddr_t* frames;
  int i;

  enter(DBMEM,"stack::~stack");
  sign("destroying stack @ %x",me);
  sign("o deleting selector (%x in %x)...\n",me->selector, me->ldt);
  anykey();
  segFree(me->ldt,me->selector);

  sign("o freeing pages...\n");
  anykey();
  ksemWait(pgCurrSpace()->lock);
  frames=pgGetMap(me->base,me->base+me->size,NULL);
  pgSetMap(me->base,me->base+me->size,NULL,PGMAP_UNMAPPED);
  ksemSignal(pgCurrSpace()->lock);
  for (i=0;i<me->size/PG_SIZE;i++) {
    mmPage(frames[i],MM_FREE,MM_PAGED);
  }

  sign("o releasing addresses...\n");
  //  pgClusterFree(stkCluster(class),(dword)me->base,(me->size>>12));
  pgaSetup(NULL,me->area->ad.k.base,me->area->ad.k.limit,NULL);
  leave();
  return SUCCESS;
}

/* //! retreives a memory object from an address it covers */
/* kStatus stkFind(stkClass *class,void *addr, stkObject **res) */
/* { */
/*   moKey k={addr,0}; */
/*   enter(DBMEM|DBMISC,"stack::find"); */
/*   *res=(stkObject*)moFindObject(&stkCoreClass,&k); */
/*   return intleave(res!=NULL); */
/* } */

//! messages handler, NYI
kStatus stkHandler(stkClass *class,stkObject *it, moMessage msg)
{
  return FAIL;
}

kStatus stkDoInit()
{
  kStatus ok=SUCCESS;
  enter(DBINIT,"STAK::init");
  /*  sign("creating an objects tree...\n");
      anykey();
      stkCoreClass.objects=(avlTree)setEmptySet(&setAvlClass,sizeof(stkObject),
      2*sizeof(dword),moCompare);
  */
  /*  sign("creating a cluster for STAK moClass...\n");
      anykey();
      sysVtable.cluster=pgClusterCreate(&stkCoreClass);
  */
  sign("registering the class...\n");
  anykey();

  ok=ok&&moRegisterClass(&(stkCoreClass._));
  sign("all done!\n");
  return intleave(ok);
}

/*! @} */

kStatus stkTest()
{
  moClass *class;

  /* we'll request a 64K stack, min 16K present, aligned on USS
  */
  stkInit params={
	size:65536,
	minsize:4,
	dataseg:currsegment(),
	ldt:currtable(),
	cluster:NULL,
  };
  stkObject *ret;

  enter(DBINIT,"STAK::test");
  sign("retreiving moClass...");
  class=moFindClass("stack");
  sign("%x\n",class);
  if (!class) errlog(KLOG_ERROR,0,"failed to retrieve moclass.stack");
  sign("allocating a stack...");
  if((ret=(stkObject*)class->create(class,&params))) {
    sign("ok (%x)\n",ret);
    anykey();
    /*    sign(" base = %x\n size= %x\n table=%x\n selector=%x\n",
	  ret->base,ret->size,ret->alist->table,ret->alist->selector);*/
    sign("base=%x, size=%x\nselector=%x\n",ret->base,ret->size,ret->selector);
    anykey();
    sign("area=<size=%x, base=%x, limit=%x>\n",
	 ret->area->sz.k.size, ret->area->ad.k.base, ret->area->ad.k.limit);
    anykey();
    sign("removing object...\n");
    anykey();
    class->destroy(class,(moObject*)ret);
    sign("done\n");
  } else sign("fail :(");
  anykey();
  class->create(class,&params);
  class->create(class,&params);
  class->create(class,&params);
  return intleave((ret!=NULL));
}
