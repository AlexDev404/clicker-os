/*************************************************************************/
/*! \file pvheap.c                                                       **
 ** \brief private (not in the microkernel region) memory manager        **
 **                                                                      **
 ** The private heap is a kernel-level memory heap which is specific to  **
 ** the current process. It is meant to store things like address space  **
 ** definitions, local process objects, etc. It can be accessed through  **
 ** the KMEM_USER property of kalloc interface.                          **
 **                                                                      **
 ** \sa sysheap.c pvheap.nfo                                             */
/**----------------------------------------------------------------------**
 ** Initial Release : pype - 28.04.01 - Need it for pgCluster management **
 ** Last Changes :                                                       **
 **   pype - 19.07.01 - Added a moClass to define clone response         **
 **   pype - 19.03.02 - Adapted to C version of lostzone                 **
 **   pype - 18.03.04 - Renamed as 'pvheap' and ported to the new moclass**
 **                     infrastructure ...                               **
 **************************************************************************/

#include <sys/global.h>
#include <sys/kalloc.h>
#include <sys/mutex.h>
#include <mem/blocman.h>
#include <mem/momsg.h>
#include <mem/paging.h> 
#include <mem/ppos.h>
#include <api/kpaging.api>

#define PVHEAP_ADDR (vaddr_t)0x00400000
#define PVHEAP_SIZE PG_SIZE * 1024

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

/***
 * IMPLEMENTS moClass
 */
kStatus pvHandler(moClass* class, moObject *it, moMessage msg);


//==================================================================
// Bootstrap allocator (4Kb) for the private heap.
//==================================================================

//! no-op function for the boostrap allocatore.
static void _nope(bmObject *me,void *pos){}

//-------------------------------------------------------------------
//! very simple bottom-up allocator for early stages
/*! As we'd like the PHP descriptor to be located at the same logical
 *  address in every address space (to be supported by kalloc easily)
 *///----------------------------------------------------------------
static void* _btupnew(bmObject *me,int size){
  void *allocated=me->lost;
  me->lost=(lzObject*)(allocated+size);
  if (me && allocated > a2l(me->base+PG_SIZE)) {
	log(KLOG_SEVERE,0,"PPO memory overloaded by request %i",size);
	allocated=NULL;
  }
  return allocated;
}

/** ?? 
 *  Only the "processManager" thread has the ability to call pvHeapCTOR,
 *  so we needn't a share policy for this btup allocator ;)
 */
bmClass btupClass={
  _:{pname:"bootstrap bottom-up allocator"},
  size:NULL,
  new:_btupnew,
  free:_nope,
  alnew:NULL,
};


bmObject *btup=NULL;


/** Persistent Private Objects storage (PPO) **/
#include "private.c"

// extern moObject shMO; extern moObject *uhMO;
extern bmObject sysHeap, *esysHeap;

extern moObject pvHeap;

moSingletonClass phpClass={
  _:{
    pname:"pvheap",
    mode:MOCLASS_SINGLETON,
    super:&moRootClass,
    handler:pvHandler,
    implements: { 
      each: {
	cmd: MOCLASS_UNPACKED(MOCMD_PREPARESPACE,
			      MOCMD_RESTORE,
			      MOCMD_WELCOMESPACE,
			      MOCMD_TERMINATE, 
			      MOCMD_ZEROPAGE),
	qry: MOCLASS_NONE,
	err: MOCLASS_UNPACKED(MOERR_NOWRITE),
      }
    },
  },
  obj:&pvHeap
};

// + pvheap.autozero should allocate *system* pages ...
moObject pvHeap={
  _class:&phpClass._,
};

static
//---------------------------------------------------------------------
//! Builds the private heap in the current address space.
/*! \param idx: the page directory index of the allocated page table. (obsolete)
 *  \param blocman: receive the allocated bloc manager object.
 *  \param blocmanclass: is the memory class to use in order to build
 *           that object.
 * pvHeapCtor performs the page table preparation andthe blocman
 * construxion with help of the BTUP allocator.
 *///------------------------------------------------------------------
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(bmObject*,x) //#
bmObject* //#!type
pvHeapCtor(bmClass *blocmanclass, bmObject *bootstrapper)
{
  bmInit params;
  bmObject *bm;

  enter(DBMEM,"pvHeap::pvHeap");
  sign("preparing paging ...\n");
  {
    pgfList *frames=NULL;

    /** page areas set up must be performed ahead of this.
     *  it makes no sense to have it in the function that 
     *  is called to revive the private heap after a clone,
     *  since the private heap *IS* the place where the 
     *  page areas are stored.
     */
    
    pgSetMap(PVHEAP_ADDR+PG_SIZE,PVHEAP_ADDR+PVHEAP_SIZE,NULL,PGMAP_AUTOZERO);
    sign("allocating first page ...");
    frames=pgListPush(frames,mmAlloc(MM_PAGED),1);
    sign("%x\n",frames->from);
    pgSetMap(PVHEAP_ADDR,PVHEAP_ADDR+PG_SIZE,frames,PGMAP_SYSTEM);
    pgListDrop(frames);
  }

  sign("preparing blocman construxion...");
  anykey();
  params.base=a2l(PVHEAP_ADDR + PG_SIZE);
  params.size=0x3ff000;
  params.bm=bootstrapper;
  params.importer=NULL;

  sign("building...");
  anykey();

  if (!(bm=bmCreate(blocmanclass,&params)))
    errlog(KLOG_SEVERE,0,"Cannot create blocman for PVHEAP");
  sign("%s@%x created\n",bm->_class->_.pname,bm);
  return xleave(bmObject*,bm);
}
//#!!
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x) //#


//! handles system messages for Private HeaP
/*! The private heap implements its own set of method for 
 *  new address space creation (PREPARESPACE & WELCOMESPACE)
 *  which save/restore the PPO objects.
 *  In case of an address space CLONING, the COW-able super
 *  class should take care of CLONEPREPARESPACE and 
 *  CLONEWELCOMESPACE.
 */
kStatus pvHandler(moClass* class, moObject *it, moMessage msg)
{
  moSerialized *mos=msg.io;
  enter(DBMEM|DBMISC,"privateHeap::handler");

  switch (msg.code) {
  case MOMSG_COMMAND|MOCMD_TERMINATE:
    return intleave(SUCCESS);
  case MOMSG_COMMAND|MOCMD_RESTORE:
    return intleave((int)&pvHeap);
  case MOMSG_COMMAND|MOCMD_PREPARESPACE: {
    /** takes a snapshot of PPO objects.
     */
    sign("<prepare>");
    ppoPreClone();
    sign("</prepare>");
    return intleave(SUCCESS);
  }
  case MOMSG_COMMAND|MOCMD_WELCOMESPACE: {
    
    /** make a fresh new private heap and then restore
     *  PPO objects in it.
     */
    bmObject *bm=NULL;
    bmObject fake=(bmObject) {
      _class:&btupClass,
      base: PVHEAP_ADDR,
      size: PG_SIZE,
      up:NULL,
      lost: a2l(PVHEAP_ADDR)+sizeof(bmObject),
    };
    
    sign("> clearing the current page table [1]=%x",pgCurrSpace()->directory[1].raw);
    anykey();
    
    /** no really cleaner way to deal with this :( */
    pgCurrSpace()->directory[1].raw=0;
    /** but still we must not forget to flush TLBs !! */
    pgFlushTlbs();

    
    sign("done\n> re-creating a pvheap instance...");
    anykey();
    if (!(bm=pvHeapCtor(&bmCoreClass,&fake)))
      errlog(KLOG_SEVERE,0,"PVHEAP building aborted");
    
    /* the address of btup didn't change, but we need to move the bootstrap
     * allocator state at that address so that ppo can work again ;)
     */
    *btup=fake;

    sign("<welcome>");
    ppoCloneAll();
    sign("</welcome>");
    return intleave(SUCCESS);
  }
  }
  return intleave(FAIL);
}



/**** modinit_h ****/
kStatus pvHeapInit()
{
  bmObject *bm;

  /* this is a temporary location for the bottom-up
   * bootstrap allocator. Once init is performed, 
   * it will be at a2l(PVHEAP_ADDR)
   */
  bmObject fake;
  int i;

  enter(DBINIT,"privateHeap::init");

  if (!pgaSetup(NULL,PVHEAP_ADDR,PVHEAP_ADDR+PVHEAP_SIZE,&pvHeap))
    errlog(KLOG_SEVERE,0,"page area initialisation failure for PVHEAP");

  fake=(bmObject) {
    _class:&btupClass,
    base: PVHEAP_ADDR,
    size: PG_SIZE,
    up:NULL,
    lost: a2l(PVHEAP_ADDR)+sizeof(bmObject),
  };

  if (!(bm=pvHeapCtor(&bmCoreClass,&fake)))
    errlog(KLOG_SEVERE,0,"PVHEAP building aborted");

  // now the initial page is created. we can move the fake to btup :)
  btup=a2l(PVHEAP_ADDR);
  *btup=fake;

  sign("registering in kalloc system...");
  anykey();

  /* adjust KMEM so that it directs USER request to the newly created
   * heap area.
   */
  kmRegister("private heap",KMEM_USER|KMEM_ALIGNED,
	     a2l(PVHEAP_ADDR),PVHEAP_SIZE,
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
  for (i=0;i<KMEM_NBALLOC;i++) {
    if (strcmp(kmTab[i].name,"system heap")==0) {
      kmemPropTabs[2]&=~(1<<i); // remove the KMEM_KERNEL property.
      kmemPropTabs[4]|=1<<i;    // add the KMEM_ALIGNED property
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

  sign("initializing private objects...");
  anykey();
  
  ppoInit(btup,_btupnew);
  /*     ppoRegister(&p);
	 memcpy(p.reference,&btup,sizeof(bmObject));
	 ppoInit(p.reference,_btupnew);
  */
  sign("done\n");
  anykey();

  moRegisterClass((moClass*)&phpClass);
  sign("all done\n");


  return intleave(SUCCESS);
}


/**** modinit_h ****/
kStatus pvHeapTest()
{
  void *t,*t1,*t2;

  enter(DBINIT,"privateHeap::test");
  anykey();
  t1=kalloc(KMEM_USER,65536);
  sign("(1) got %x\n",t1);
  if (l2a(t1)< PVHEAP_ADDR || 
      l2a(t1)>= PVHEAP_ADDR+PVHEAP_SIZE) errsign(0,"weird address");
  anykey();
  t=kalloc(KMEM_USER,65536);
  sign("(2) got %x\n",t);
  if (l2a(t)< PVHEAP_ADDR || 
      l2a(t)>=PVHEAP_ADDR+PVHEAP_SIZE) errsign(0,"weird address");
  anykey();
  leave();

  return SUCCESS;
}


/**** modinit ****
      {"user heap",INIT_STAGE3|INIT_USES+1,pvHeapInit,pvHeapTest},
*****************/
