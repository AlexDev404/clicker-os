/**************************************************************************
/*! \file usrheap.c                                                      **
 ** \brief private (not in the microkernel region) memory manager        **
 ** \sa sysheap.c                                                        */
/**----------------------------------------------------------------------**
 ** Initial Release : pype - 28.04.01 - Need it for pgCluster management **
 ** Last Changes :                                                       **
 **   pype - 19.07.01 - Added a moClass to define clone response         **
 **   pype - 19.03.02 - Adapted to C version of lostzone                 **
 **--- WARNING ---
 ** fakenew can perform no check as long as me->mo is null :(            **
 **************************************************************************/
//#define __NO_DEBUG__
#define __NO_METHODS_IMPORT__
//#define __DONT_USE_CLUSTERS__
//#define __DONT_USE_FRAMEVIEWER__
#include <sys/global.h>
#include <sys/kalloc.h>
#include <sys/mutex.h>
#include <mem/blocman.h>
#include <mem/momsg.h>
#include <mem/paging.h> 
#include <sys/kds.h>
#include <mem/ppos.h>
#include <api/kpaging.api>
//#include <einstein.h>
//#include <mem/pager2.h>

/***
 * IMPORT kalloc.
 * PVHeap has to hack with kalloc memory providers list so that
 * the system heap 'loses' the KMEM_USER property once the PVHeap
 * has been successfully buit.
 */
extern dword kmemPropTabs[KMEM_NBPROPS];
extern kmemManInfo kmTab[KMEM_NBALLOC];
extern kMutex kmemLock;
extern bmClass bmCoreClass;

//kStatus (*pgCopyTable)(union pgEntry*,struct pgTableNfo*);

/***
 * IMPLEMENTS moClass
 */
kStatus phpHandler(moClass* class, moObject *it, moMessage msg);
kStatus phpFind(moClass *class, void *addr, moObject **res);


bmObject *ppoCtrl;




static void _nope(bmObject *me,void *pos){}

//-------------------------------------------------------------------
//! very simple bottom-up allocator for early stages
/*! As we'd like the PHP descriptor to be located at the same logical
 *  address in every address space (to be supported by kalloc easily)
 *///----------------------------------------------------------------
static void* _fakenew(bmObject *me,int size){
  void *allocated=me->lost;
  me->lost=(lzObject*)(allocated+size);
  if (me && allocated > a2l(me->base+PG_SIZE)) {
	log(KLOG_SEVERE,0,"PPO memory overloaded by request %i",size);
	allocated=NULL;
  }
  return allocated;
}




/**
 *  Only the "processManager" thread has the ability to call pvHeapCTOR,
 *  so we needn't a share policy for this fake allocator ;)
 */
bmClass fakeClass={
  _:{},
  size:NULL,
  new:_fakenew,
  free:_nope,
  alnew:NULL,
};


bmObject fake={
  _class:&fakeClass,
  base: 0x00400000,
  size: PG_SIZE,
  up:NULL,
};

void _doCloneFakeController(struct ppoEntry *p)
{
  void *x;

  ppoCtrl=&fake;
  x=ppoAlloc(sizeof(bmObject));
  if (x!=p->reference) log(KLOG_SEVERE,0,"cannot retrieve PPo position\n"
			"got address %x instead of %x",x,p->reference);
  else {
	memcpy(x,&fake,sizeof(bmObject));
	ppoCtrl=p->reference;
  }

}


/** Persistent Private Objects storage (PPO) **/
#include "private.c"

// extern moObject shMO; extern moObject *uhMO;
extern bmObject sysHeap, *esysHeap;

#ifdef __OBSOLETE__
//---------------------------------------------------------------
//! Subroutine used to clone the blocman class.
/*! Its behaviour depends on the memory mode given in mp: 
 *  - if mp==KMEM_KERNEL, we just do the clone and empties the
 *    objects tree of the new class.
 *  - if mp==KMEM_USER, we also register the new memoryclass in 
 *    the current classes tree.
 *///------------------------------------------------------------
static moClass* _cloneMemoryClass(moClass *mc,int mp)
{
  moClass *new_mc;
  char bmid[]="BLOC";
  
  sign("cloning memory class descriptor %x\n",mc);
  anykey();
  if (new_mc=(moClass*)kalloc(mp,sizeof(moClass))) {
    *new_mc=*mc;
    new_mc->ptrs=(struct avlNode){up:NULL};
    if (mp==KMEM_USER) {
      /*?*/    avlDel(pgCurrSpace()->moClasses,bmid); /*?*/
      moRegisterClass(new_mc);
    }
    else 
      new_mc->objects=(avlTree)
	setEmptySet(&setAvlClass,sizeof(moObject),2*sizeof(dword),moCompare);
  }
  return new_mc;
}
#endif

#ifdef __OBSOLETE__
static moObject* _clone(moObject *me)
{
	moObject* copy;
	sign("cloning memory object %x\n",me);
	copy=kalloc(KMEM_USER,sizeof(moObject));
	*copy=*me;
	/* we should insert an aliaslist clone */
	return copy;
}
#endif



// + pvheap.autozero should allocate *system* pages ...
moObject pvHeap;

static
//---------------------------------------------------------------------
//! Builds the private heap in the current address space.
/*! \param idx: the page directory index of the allocated page table. (obsolete)
 *  \param blocman: receive the allocated bloc manager object.
 *  \param blocmanclass: is the memory class to use in order to build
 *           that object.
 * pvHeapCtor performs the page table preparation andthe blocman
 * construxion with help of the FAKE allocator.
 *///------------------------------------------------------------------
kStatus pvHeapCtor(
#ifdef __OBSOLETE__
		   int idx <obsolete>,
#endif
		   bmObject** blocman,bmClass *blocmanclass)
{

  bmInit params;
#ifdef __OBSOLETE__
  pgCheckMessage m;
#endif
  bmObject *bm;

  enter(DBMEM,"pvHeap::pvHeap");
#ifdef __OBSOLETE__
  /* no longer any 'free zone' in the page table. */
  sign("setting whole page to zero...\n");
  {
    pgTable pt;
    sign("accessing table %i of space %x...",idx,pgCurrSpace());
     pgMapTable(pgCurrSpace(),idx,&pt);
     anykey();
     sign("datas starting @ %x\nAlloc full zone (free=%i).",pt.datas,pt.free);
     if (pgGetZone(&pt,PG_TBL_ENTRIES))
	errlog(KLOG_SEVERE,0,"Zone initialisation failure for PVHEAP");
     pgUnmapTable(&pt);
  }
  /* make sure the very first page is allocated. this is required for 'fake',
   * as we had no 'pgZero' at this time ... */
  sign("checking page ...");
  anykey();
  m.pos=mm_abs2mm((void*)(0x400000*idx));
  pg_check(NULL,&m);
  sign("ok\n");

#else
  sign("preparing paging ...\n");
  {
    pgfList *frames=NULL;

    if (!pgaSetup(NULL,(vaddr_t)0x00400000,(vaddr_t)0x00800000,&pvHeap))
      errlog(KLOG_SEVERE,0,"page area initialisation failure for PVHEAP");
    pgSetMap((vaddr_t)0x00400000+PG_SIZE,(vaddr_t)0x00800000,NULL,PGMAP_AUTOZERO);
    sign("allocating first page ...");
    frames=pgListPush(frames,mmAlloc(MM_PAGED),1);
    sign("%x\n",frames->from);
    pgSetMap((vaddr_t)0x00400000,(vaddr_t)0x00400000+PG_SIZE,frames,PGMAP_SYSTEM);
    pgListDrop(frames);
  }
#endif

  sign("preparing blocman construxion...");
  anykey();
#ifdef __OBSOLETE__
  memset(&fake,0,sizeof(bmObject));
  fake.free=_nope;
  fake.new=_fakenew;
  fake.lost=a2l((void*)(0x400000*idx));
  fake.mo=NULL;
#endif
  params.base=a2l((vaddr_t)(0x00400000 + PG_SIZE));
  params.size=0x3ff000;
  params.bm=&fake;
  params.import=NULL;

  sign("building...");
  anykey();

  if (!(bm=bmCreate(blocmanclass,&params)))
    errlog(KLOG_SEVERE,0,"Cannot create blocman for PVHEAP");
  sign("ok\n");
  *blocman=bm;
  return intleave(SUCCESS);
}



static
//---------------------------------------------------------------------
/*! performs the data-flush needed by the private heap when creating a 
 *  new address space. An update of the memory class BLOCMAN is needed.
 *  It will requires some clone-game with classes descriptors while it
 *  must exist BEFORE we have the KMEM_USER class back :)
 *///------------------------------------------------------------------
kStatus phpFlush(moClass *class,struct moCloneMessage *cmsg)
{
  moObject *newObj;
  dword frm;

  enter(DBMEM,"pheap::flush");
  sign("pre-cloning private objects:\n");
  ppoPreClone();
#ifdef __OBSOLETE__
  sign("get a new page for PHP table...");
  anykey();
  frm=pgGetFrame();
  sign("got %x\n",frm);
  if (!frm)
    errlog(KLOG_SEVERE,KERR_NOMEM,"no more memory for php cloning");

  sign("setting direntry %x frame to %x\n",cmsg->direntry,frm);
  anykey();
  cmsg->direntry->ia.frame_addr=frm;
  pgFlushTlbs();
  cmsg->nfoentry->free=0;
  cmsg->nfoentry->single=PG_NIL;
  
  sign("initialising it ...\n");
  anykey();
  _init_table(pgCurrSpace()->FirstTable+PG_TBL_ENTRIES);
  
  {
    moClass* newBmClass,*temp;
    
    newBmClass=_cloneMemoryClass(&bmClass,KMEM_KERNEL);
    
    sign("creating the new user heap...\n");
    if (!(pvHeapCtor(1,&newObj,newBmClass)))
      errsign(KERR_NOMEM,"cannot create a new privateHeap :(");
    
    sign("adaptating blocman memory class...\n");
    temp=newBmClass;
    moCreateClassTree();
    newBmClass=_cloneMemoryClass(newBmClass,KMEM_USER);
    anykey();
    kfree(temp);
    moAddObject(newBmClass,_clone(&shMO));
    moAddObject(newBmClass,_clone(uhMO));
    cmsg->nfoentry->moClass=moCloneClassDescriptor(class);
  }
#else
  fatal("phpFlush not yet reimplemented :(");
#endif
  sign("cloning private objects:\n");
  ppoCloneAll();
  sign("all done\n");
  anykey();
  return intleave(SUCCESS);
}


#ifdef __OBSOLETE__
//! defines the memory class "PRIVATE HEAP"
moClass phpClass=(moClass){
  id:{name:"PHP-"}, ver:mkVersion(0,1),
  flags:MO_NORMAL|MO_KERNEL|MO_HANDLE_CLASS_IMPORT|
	MO_DELEGATE_ZERO|MO_DELEGATE_COPY|MO_CLONE_CUSTOM,
  new:NULL,kill:NULL,find:phpFind,handler:phpHandler,
};

moClass envClass=(moClass){
  id:{name:"ENV-"}, ver:mkVersion(0,1),
  flags: MO_NORMAL|MO_KERNEL|MO_HANDLE_CLASS_IMPORT|
  MO_DELEGATE_ZERO|MO_DELEGATE_COPY|MO_CLONE_CUSTOM,
  new:NULL, kill:NULL, find:phpFind, handler:phpHandler,
};


//! regular memory class "find" method.
kStatus phpFind(moClass *class, void *addr, moObject **res)
{
  moKey k={addr,0};
  enter(DBMEM|DBMISC,"privateHeap::find");
  *res=(moObject*)moFindObject(&phpClass,&k);
  return intleave(res!=NULL);
}
#endif


//! handles system messages for Private HeaP
/*! currently, it just supports MOCMD_IMPORT message.
 */
kStatus phpHandler(moClass* class, moObject *it, moMessage msg)
{
  
  enter(DBMEM|DBMISC,"privateHeap::handler");
  switch(msg.code) {
  case MOMSG_COMMAND|MOCMD_IMPORT: {
    struct moImportMessage *cmsg=(struct moImportMessage*)msg.io;
    sign("cloning command received: entry %x, info %x, space %x\n",
	 cmsg->direntry, cmsg->nfoentry, cmsg->space);
    if (cmsg->copymode==PG_CLONESPACE /*|| 
					(class==&envClass && cmsg->copymode==PG_CLONEENVSPACE)*/) {
      /*      kdsCheck(pgCopyTable,"ksyms.pgCopyTable");
	      pgCopyTable(cmsg->direntry,cmsg->nfoentry);
      */
      fatal("missing a 'copytable' provider");
    } else {
#ifdef __OBSOLETE__      
      if ((cmsg->nfoentry - cmsg->space->infos)!=1)
	log(KLOG_ERROR,0,"unusual direntry (%i)",cmsg->nfoentry-cmsg->space->infos);
      else {
	log(KLOG_LOG,0,"processing direntry %i: private heap",
	    cmsg->nfoentry-cmsg->space->infos);
      }
#endif	

      return intleave(phpFlush(class,cmsg));
      
    }
  }
  }
  return intleave(FAIL);
}



/**** suspended modinit_h ****/
kStatus pvHeapInit()
{
  bmObject *bm;
  int i;

  enter(DBINIT,"privateHeap::init");
#ifdef __OBSOLETE__
  sign("allocating page table #1...");
  idx=pgNewTable(NULL,&phpClass);
  if (idx==-1)
    errlog(KLOG_SEVERE,0,"Cannot request page table #1 for PVHEAP");
#endif

  fake.lost=a2l((vaddr_t)0x400000);


  if (!pvHeapCtor(&bm,&bmCoreClass))
    errlog(KLOG_SEVERE,0,"PVHEAP building aborted");

  sign("registering in kalloc system...");
  anykey();
  kmRegister("user heap",KMEM_USER|KMEM_ALIGNED,
	     a2l(0x400000),0x4000000,
	     bm,
	     (kmem_allocFct*)bm->_class->alnew,
	     (kmem_freeFct*)bm->_class->free);
  sign("done\n");
  anykey();
  sign("removing USER property from ESYSHEAP");
  kSysLock(&kmemLock);
  log(KLOG_LOG,0,"kmemPropTabs[]=%x %x %x %x %x",
	      kmemPropTabs[0],kmemPropTabs[1],kmemPropTabs[2],
	      kmemPropTabs[3],kmemPropTabs[7]);

  for (i=0;i<KMEM_NBALLOC;i++) {
    if (strcmp(kmTab[i].name,"esys heap")==0) {
      kmemPropTabs[1]&=~(1<<i);
      sign("done\n");
      break;
    }
    else sign(".");
  }
  log(KLOG_LOG,0,"kmemPropTabs[]=%x %x %x %x %x",
	      kmemPropTabs[0],kmemPropTabs[1],kmemPropTabs[2],
	      kmemPropTabs[3],kmemPropTabs[7]);

  kSysUnlock(&kmemLock);
  sign("changed!\n");
  anykey();

  {
     struct ppoEntry p={
       reference:NULL,temp:(void*)-1,size:sizeof(bmObject),
       clone:_doCloneFakeController};
     sign("initializing private objects...");
     anykey();
     ppoInit(&fake,_fakenew);
     ppoRegister(&p);
     memcpy(p.reference,&fake,sizeof(bmObject));
     ppoInit(p.reference,_fakenew);
     sign("done\n");
     anykey();
  }

  /*  moRegisterClass(&phpClass);
      moRegisterClass(&envClass);*/
  sign("all done\n");


  return intleave(SUCCESS);
}


/**** suspended modinit_h ****/
kStatus pvHeapTest()
{
  void *t,*t1,*t2;

  enter(DBINIT,"privateHeap::test");
  anykey();
  t1=kalloc(KMEM_USER,65536);
  sign("(1) got %x\n",t1);
  if (l2a(t1)< 0x00400000 || 
      l2a(t1)>=0x00800000) errsign(0,"weird address");
  anykey();
  t=kalloc(KMEM_USER,65536);
  sign("(2) got %x\n",t);
  if (l2a(t)< 0x00400000 || 
      l2a(t)>=0x00800000) errsign(0,"weird address");
  anykey();
  leave();

  return SUCCESS;
}


/**** suspended modinit ****
      {"user heap",INIT_STAGE3|INIT_USES+1,pvHeapInit,pvHeapTest},
*****************/
