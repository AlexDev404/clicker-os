/***************************************************************
 ** Page Frame viewer:                                        **
 **-----------------------------------------------------------**
 ** This services allow you to get an alias to any set of     **
 ** physical page frames that will be viewable from any process*
 ** logic=pgMap(phys) : view a page frame                     **
 ** pgUnmap(phys)     : free an alias                         **
 **-----------------------------------------------------------**
 ** Initial release : pype - 11.07.01 - need it for aspace    **
 ** Last Change : pype - 4.3.4 - moved to moclass framework   **
 ***************************************************************/

#define __SYS__PAGING_FRAMEVIEWER_PREFIX(x) pfv##x

//#define __NO_DEBUG__
//#define __PAGER2__
#include <api/kernel.api>
#include <sys/global.h>
#include <mem/moclass.h>
#include <api/kpaging.api>
#include <mem/pgareas.h>

//#include <api/paging.h>
//#include <mem/pager2.h>
#include <sys/sos.h>
#include <slang.h>

#define phys_max_size (dword)_Sptr->maxhimem

//! 256 page entries are reserved for larger zones management
#define PFV_RESERVED 0x100

kStatus pfvHandler(moClass *class,moObject *it, moMessage msg);



     //! this is the class for the frame viewer. 
     /*! The 'moRootClass' will provide the appropriated
      * error message for SINGLETON.create and SINGLETON.destroy
      * if needed.
      */

extern moObject frameViewerPagesPool;


symbols
import("ksyms.SOSptr") struct SOSptr *_Sptr;
end

moSingletonClass pfvClass={
  _:{
    pname:"frameViewer",
    mode: MOCLASS_SINGLETON,
    super: (moClass*)&moSystemClass,
    handler: pfvHandler,
  },
  obj:&frameViewerPagesPool,
};


/*! one of the objects for the frameviewer is the pool where frame
 *  viewing window are allocated. Those are linked in a list.
 */

moObject frameViewerPagesPool={
  _class:(moClass*)&pfvClass,
};

/*! entry number in pfvTable of the free list start.
 *  if =PG_NIL, no free pages are left for mapping...
 */
unsigned firstFreePage=PG_NIL;

//! points towards the last page table, used by the frameviewer & friends.
/*! this table is located in the 'directories' area (starting at @ff800000)
 *  in the last 4KB (thus at directories+1023*PG_SIZE).
 */
pgEntry *pfvTable=NULL;

/*! initializes the frameviewer table.
 *  We assume that PFV_RESERVED pages at the start of the table
 *  shouldn't be modified (kept for multi-pages mapper, for instance)
 *  and that the end of the table is for page references counting.
 *  The amount of pages used for references count is passed as argument.
 */
kStatus pfvSetupPagePool(mmPages_t counters)
{
  unsigned i;
  kStatus ok=SUCCESS;
  enter(DBINIT|DBPAGING,"pfv::setupPagePool");

  sign("%i pages used for counters\n",counters);

  pfvTable=a2l((vaddr_t)0xff800000 + PG_SIZE*1023);

  sign("acquiring vaddr ...");
  if (pgaSetup(NULL, 0xffc00000, (vaddr_t)0xfffff000-(counters*PG_SIZE)-1,
		  &frameViewerPagesPool)){
    sign("initializing directory");
    pgLockMap();
    pgSetMap(0xffc00000, (vaddr_t)0xfffff000-(counters*PG_SIZE)-1, 
	     NULL,PGMAP_UNMAPPED);
    // pgSetMap((vaddr_t)-(counters*PG_SIZE),0xfffff000,  NULL,PGMAP_AUTOZERO);
    for (i=PFV_RESERVED;i<1023-counters;i++) {
      pfvTable[i]=(pgEntry) {h:{flags:0,next:firstFreePage}};
      firstFreePage=i;
    }
    pgUnlockMap();
  }
  

  return intleave(ok);
}




//pgTable FrameViewer;
enum mappingMode {MAP_ONE,MAP_GROUP,MAP_LIST};

kStatus pfvHandler(moClass *class,moObject *it, moMessage msg)
{
  enter(DBMEM,"pfv::handler");
  switch(MOMSG_TYPE(msg)) {
  case MOMSG_COMMAND:
    switch(MOMSG_CODE(msg)) {
    case MOCMD_CLONE:
     return intleave(SUCCESS); /* on clone do noop; */
     break;
    case MOCMD_CLEANUP:
    case MOCMD_TERMINATE:
     log(KLOG_LOG,0,"cowardly refusing to terminate PageFrame Viewer");
     return intleave(SUCCESS);
     break;
    }
    break;
  }
#ifdef __PARANOIA__
  log(KLOG_SEVERE,KERR_NOENT,"PageFrame viewer can't handle %i.%i",
	MOMSG_TYPE(msg),MOMSG_CODE(msg));
#endif
  return intleave(FAIL);
}


/*! \addtogroup modpager2
 *  @{
 */

//! get an alias on a physical page frame.
/*! this implementation is limitted to single frame mapping.
 */
kError pfv_Map(void *s, register struct pfv_map_msg *m)
{
  unsigned free;
  pgfList lst={from:m->tomap, to:m->tomap+1, next:NULL};
  vaddr_t mapped;


  enter(DBPAGING,"pfv::map");
  pgLockMap();
  
  free=firstFreePage;
  firstFreePage=pfvTable[free].h.next;

  sign("page[%i] removed from the free list\n",free);
  if (free==PG_NIL) {
    pgUnlockMap();
    m->mapped=INV_VADDR;
    errlog(KLOG_ERROR,KERR_NOMEM,"lacking pages to map %x",m->tomap);
  }
  mapped=(vaddr_t)0xffc00000+free*PG_SIZE;

  m->mapped=mapped;
  sign("mapping frame %x @%x\n",m->tomap, mapped);
  if (!pgSetMap(mapped, mapped+PG_SIZE, &lst, PGMAP_SYSTEM)) {
    sign("failed. returning page to the free list\n");
    m->mapped=INV_VADDR;
    pfvTable[free].h.next=firstFreePage;
    firstFreePage=free;
  
  }
  pgUnlockMap();
  return intleave(KDSE_OK);
}

kError pfv_Unmap(void *s, register struct pfv_unmap_msg *m)
{
  mmAddr_t real=MM_NOTFOUND;
  unsigned tofree;
  enter(DBPAGING,"pfv::unmap");

  if (m->at < 0xffc00000 + PFV_RESERVED) 
    errsign(KERR_PARAM,"invalid 'at' parameter %x",m->at);


  pgLockMap();

  sign("Releasing frame %x mapped at %x\n",m->mapped,m->at);
  if (!pgGetMap(m->at,m->at+PG_SIZE,&real) || real!=m->mapped) {
    pgUnlockMap();
    errlog(KLOG_ERROR,KERR_PARAM,"Physical address mismatch %x should be %x\n",
	   m->mapped, real);
  }
  sign("physical address confirmed: unmapping\n");
  pgSetMap(m->at,m->at+PG_SIZE,NULL,PGMAP_UNMAPPED);
  
  tofree=(m->at - 0xffc00000)/PG_SIZE;

  sign("inserting %x back in the free list\n",tofree);
  
  pfvTable[tofree].h.next=firstFreePage;
  firstFreePage=tofree;

  pgUnlockMap();

  sign("all done\n");
  
  return intleave(KDSE_OK);
}


/*! @} */

//! initializes frame viewer service.
/*! gets the last page table (4G-4M .. 4G-1) for page viewer service
 */
kStatus pageFrameViewerInit(int counters)
{
  //  int i;
  //  pgEntry body=pgMkEntry(PG_FREE,0,0);

  enter(DBINIT|DBPAGING,"pageFrameViewer::init");
  
  pfvSetupPagePool(counters);

  //  pgMapTable(pgCurrSpace(),PG_TBL_ENTRIES-1,&FrameViewer);
  //  pgCurrSpace()->infos[PG_TBL_ENTRIES-1].moClass=&pgFrameViewer;
  //  FrameViewer.single=PG_NIL;
  //  sign("got table mapping @ %x",FrameViewer.datas);
  log(KLOG_LOG,0,"page Frame Viewer successfully installed\n");
  moRegisterClass((moClass*)&pfvClass);
  return intleave(SUCCESS);
}


//! tests the pageFrameViewer functionnality
/*! builds an alias to the page holding 0..4095 addresses and compare them
 *  to the initial values.
 *  The alias is destroyed once the test is done.
 *  This test is performed at module initialisation and will abort the
 *  initialisation process if fails.
 */
kStatus pageFrameViewerTest()
{
  vaddr_t va=(l2a(&pfvClass))&0xFFFFF000;
  mmAddr_t frame;
  dword *alias=NULL;
  struct pfv_map_msg msg={};
  dword* reference=a2l(va);

  enter(DBPAGING,"frameViewer::test");
  pgGetMap(va,va+PG_SIZE,&frame);
  if (frame==MM_NOTFOUND) errlog(KLOG_ERROR,0,"cannot get mapping for logical %x",va);
  msg.tomap=frame;
  if (pfv_Map(NULL,&msg)!=KDSE_OK)
    errlog(KLOG_ERROR,0,"cannot map the page");

  if (( alias=a2l(msg.mapped) )) {
    int i;
    struct pfv_unmap_msg m2={at:msg.mapped,mapped:msg.tomap};
    sign("checking %x vs %x[",reference,alias);
    for (i=0;i<1024;i++) {
      if (*alias!=*reference) 
	errlog(KLOG_ERROR,0,"alias error in page frame viewer test: %x != %x",
	       *alias,*reference);
      sign(".");
    }
    pfv_Unmap(NULL,&m2);
  } else errlog(KLOG_ERROR,0,"impossible to create the alias\n");
  return intleave(SUCCESS);
}
