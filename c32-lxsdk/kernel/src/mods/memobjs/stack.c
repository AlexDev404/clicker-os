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
#include <einstein.h>
#include <api/paging.h>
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
kStatus stkKill(stkClass* class,stkObject *myMo);
kStatus stkFind(stkClass* class,void *addr, stkObject **res);
kStatus stkMan(stkClass* class,stkObject *it, moMessage msg);

#ifdef __OBSOLETE__
//! Class variables 
/*! These vars are same for every stack object within a given address
 *  space (a new moClass structure is built when cloning the address
 *  space, remember ? ;)
 */
struct stkVtable sysVtable;

/*! \addtogroup modmemobjs 
 *  @{
 */

//! Class descritpor, ready to be inserted in moClasses tree.

moClass stkClass=(moClass){
	id:{name:"STAK"},
	ver:mkVersion(0,1),
	flags:MO_NORMAL,
	new:(moCreate*)stkCreate,
	kill:/*(moKill*)*/stkKill,
	find:stkFind,
	handler:(moHandler*)stkMan,
	ipsize:sizeof(stkInit),
	vtable:&sysVtable
};
#else
stkClass stkCoreClass={
  _: {
    pname:"stack",
    size:sizeof(stkClass),
    ipsize:sizeof(stkInit),
    mode:MOCLASS_KREFERENCE,
    super:&moDefaultClass,
    handler:stkHandler,
    create:stkCreate,
    destroy:stkDestroy,
    implements: {
    },
  }
};
#endif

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

  sign("o allocating memory for descriptor...");
  me=(stkObject*)kalloc(KMEM_USER,sizeof(stkObject));
  //  alias=(moAlias*)kalloc(KMEM_USER,sizeof(moAlias));
  sign("got %x\n",me);
  if (me /*&& alias*/) {
    // the base address for our segment
    /* the base address *MUST* be identical to the base address for the data
     * segment if we want to build C-compliant stacks.
     */
    void *base; 
    dword stacklowest;

    // asize: how much pages we should allocate.
    int asize=(params->size>>12)+((params->size & 0xfff)?3:2);
    sign("requested size was %x, alloc-size will be %x\n",params->size,asize);
    sign("segSelect = %x\n",*segSelect);
    sign("o acquiring a selector for the stack (ldt=%x)...",params->ldt);
    if (!(sel=segSelect(params->ldt))) goto fail;
    sign("got %x\n",sel);

    base=(void*)segGetBase(params->dataseg);
    sign("o segment will start at %x\n",base);
    sign("o allocating %x pages...",asize);
    /*  if ((stacklowest=pgClusterGet(params->cluster?:stkCluster(class),asize))==-1)
	goto fail;
    */
    area=pgaAlloc(NULL,asize*PG_SIZE,NULL,me);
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
      dword toload=stacklowest+(asize<<12)-(params->minsize<<12);
      pgTable pt;
      pgTake((void*)toload,params->minsize,
//	     ((params->dpl&IATYPE_DPLMASK)==IATYPE_DPL3)?
	     PG_USER|PG_WRITABLE//:0
	     );
      if (pgMapTable(pgCurrSpace(),stacklowest>>22,&pt)) {
	pt.datas[(stacklowest>>12)&0x3ff].h.flags=0;
	pgUnmapTable(&pt);
      }
    }
    sign("storing results in stkObject...\n");
    anykey();
    *me=(stkObject){
      area:area,
      selector:sel,
      base:(void*)stacklowest,
      size:(asize<<12),
    };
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
//! Kills a stack
//---------------------------------------------------------------
/*! release every used resources (covered addresses, memory used
 *  in controlers, etc)
 *///============================================================
kStatus stkKill(stkClass *class,stkObject *myMo)
{
  
  enter(DBMEM,"stack::~stack");
  sign("killing stack @ %x",myMo);
  sign("o deleting selector(s)...\n");
  {
    segFree(NULL,myMo->sel);
  }
  sign("o freeing pages...\n");
  //  pgClusterFree(stkCluster(class),(dword)myMo->base,(myMo->size>>12));
  pgaSetup(NULL,myMo->area->ad.k.base,myMo->area->ad.k.limit,NULL);
  leave();
  return SUCCESS;
}

//! retreives a memory object from an address it covers
kStatus stkFind(stkClass *class,void *addr, stkObject **res)
{
  moKey k={addr,0};
  enter(DBMEM|DBMISC,"stack::find");
  *res=(stkObject*)moFindObject(&stkCoreClass,&k);
  return intleave(res!=NULL);
}

//! messages handler, NYI
kStatus stkMan(stkClass *class,stkObject *it, moMessage msg)
{
  return FAIL;
}

kStatus stkDoInit()
{
  enter(DBINIT,"STAK::init");
  sign("creating an objects tree...\n");
  anykey();
  stkCoreClass.objects=(avlTree)setEmptySet(&setAvlClass,sizeof(stkObject),
					2*sizeof(dword),moCompare);
  sign("creating a cluster for STAK moClass...\n");
  anykey();
  sysVtable.cluster=pgClusterCreate(&stkCoreClass);
  sign("registering the class...\n");
  anykey();
  moRegisterClass(&stkCoreClass);
  sign("all done!\n");
  leave();
}

/*! @} */

kStatus stkTest()
{
  stkClass *class;
  kid32 id={name:"STAK"};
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
  class=moFindClass(id.id);
  sign("%x\n",class);
  sign("allocating a stack...");
  if(ret=class->new(class,&params)) {
	sign("ok (%x)\n",ret);
	sign(" base = %x\n size= %x\n table=%x\n selector=%x\n",
		ret->base,ret->size,ret->alist->table,ret->alist->selector);
	class->kill(class,ret);
  } else sign("fail :(");
  class->new(class,&params);
  class->new(class,&params);
  class->new(class,&params);
  return intleave((ret!=NULL));
}
