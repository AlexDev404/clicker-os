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
#include <mem/memobj.h>
#include <mem/stack.h>
#include <einstein.h>
#include <api/paging.h>
#include <mem/paging.h>
#include <x86/descrtbl.h>
#include <mem/pager2.h>


/*********************************************************************
 ** CLASS RESOURCES                                                 **
 **-----------------------------------------------------------------**
 ** Descriptions and methods of the memory class "STACK"            **
 *********************************************************************/

moObject *stkNew(moClass* class,stkInit *params);
kStatus stkKill(moClass* class,moObject *myMo);
kStatus stkFind(moClass* class,void *addr, moObject **res);
kStatus stkMan(moClass* class,moObject *it, moMessage msg);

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
	new:(moNew*)stkNew,
	kill:/*(moKill*)*/stkKill,
	find:stkFind,
	handler:(moHandler*)stkMan,
	ipsize:sizeof(stkInit),
	vtable:&sysVtable
};


//======================================================================
//! STACK builderde pile
// ---------------------------------------------------------------------
/*! Parameters are given through a unique structure *params.
 *  
 *  Useful returns (covered addresses, allocated segments, etc.)  
 *  will be kept the memory object descriptor
 *  If we ask for DPL 3, pre-allocated pages will be set present and
 *  writable at level 3
 *///===================================================================
moObject *stkNew(moClass *class,stkInit *params)
{
  moObject *me=NULL;
  moAlias *alias=NULL;
  word sel=0;

  enter(DBMISC,"stack::stack");

  sign("o allocating memory for descriptor...");
  me=(moObject*)kalloc(KMEM_USER,sizeof(moObject));
  alias=(moAlias*)kalloc(KMEM_USER,sizeof(moAlias));
  sign("got %x\n",me);
  if (me && alias) {
    void *base;
    dword stacklowest;
    int asize=(params->size>>12)+((params->size & 0xfff)?3:2);
    sign("requested size was %x, alloc-size will be %x\n",params->size,asize);
    sign("segSelect = %x\n",*segSelect);
    sign("o acquiring a selector for the stack (ldt=%x)...",params->ldt);
    if (!(sel=segSelect(params->ldt))) goto fail;
    sign("got %x\n",sel);

    base=(void*)segGetBase(params->dataseg);
    sign("o segment will start at %x\n",base);
    sign("o allocating %x pages...",asize);
    if ((stacklowest=pgClusterGet(params->cluster?:stkCluster(class),asize))==-1)
      goto fail;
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
    sign("storing results in moObject...\n");
    anykey();
    *me=(moObject){
      base:(void*)stacklowest,
      size:(asize<<12),
      alist:alias
    };
    *alias=(moAlias){selector:sel,table:params->ldt,next:NULL};
    sign("adding memory object into class'instaces.\n");
    moAddObject(class,me);
  }
  leave();
  return me;
 fail:
  sign("undo!\n");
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
kStatus stkKill(moClass *class,moObject *myMo)
{
  
  enter(DBMEM,"stack::~stack");
  sign("killing stack @ %x",myMo);
  sign("o removing from Blocman class instances set...");
  {
    if (!moDelObject(class,myMo))
      errlog(KLOG_ERROR,KERR_NOENT,"cannot remove memory object %x.",myMo);
    sign("ok.\n");
  }
  sign("o deleting selector(s)...\n");
  {
    moAlias *a;
    for (a=myMo->alist;a;a=a->next) {
      sign("table=%x, selector=%x\n",a->table,a->selector);
      segFree(a->table,a->selector);
    }
  }
  sign("o freeing pages...\n");
  pgClusterFree(stkCluster(class),(dword)myMo->base,(myMo->size>>12));
  leave();
  return SUCCESS;
}

//! retreives a memory object from an address it covers
kStatus stkFind(moClass *class,void *addr, moObject **res)
{
  moKey k={addr,0};
  enter(DBMEM|DBMISC,"stack::find");
  *res=(moObject*)moFindObject(&stkClass,&k);
  return intleave(res!=NULL);
}

//! messages handler, NYI
kStatus stkMan(moClass *class,moObject *it, moMessage msg)
{
  return FAIL;
}

kStatus stkDoInit()
{
  enter(DBINIT,"STAK::init");
  sign("creating an objects tree...\n");
  anykey();
  stkClass.objects=(avlTree)setEmptySet(&setAvlClass,sizeof(moObject),
					2*sizeof(dword),moCompare);
  sign("creating a cluster for STAK moClass...\n");
  anykey();
  sysVtable.cluster=pgClusterNew(&stkClass);
  sign("registering the class...\n");
  anykey();
  moRegisterClass(&stkClass);
  sign("all done!\n");
  leave();
}

/*! @} */

kStatus stkTest()
{
  moClass *class;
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
  moObject *ret;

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
