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

symbols
import("ksyms.SOSptr") struct SOSptr *_Sptr;
export("system.moclass.frameViewer")
moClass pfvClass={
  pname:"frameViewer",
  mode: MOCLASS_SINGLETON,
  super: &moRootClass,
  handler: pfvHandler,
};
end

/*! one of the objects for the frameviewer is the pool where frame
 *  viewing window are allocated. Those are linked in a list.
 */

moObject frameViewerPagesPool={
  _class:&pfvClass,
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

#ifdef __OBSOLETE__
moClass pgFrameViewer=(moClass){
	id:{name:"PFV-"},
	ver:mkVersion(0,1),
	flags:MO_NORMAL|MO_KERNEL|MO_CLONE_SHARE|MO_HANDLE_TERMINATE,
	handler:pfvHandler,
};
#endif



/*! \addtogroup modpager2
 *  @{
 */

//! get an alias on a physical page frame.
/*! this implementation is limitted to single frame mapping.
 */
kError pfvMap(void *s, register struct pfv_map_msg *m)
{
  unsigned free;
  pgfList lst={from:m->tomap, to:m->tomap, next:NULL};
  vaddr_t mapped;


  enter(DBPAGING,"pfv::map");
  pgLockMap();
  
  free=firstFreePage;
  firstFreePage=pfvTable[free].h.next;

  sign("page[%i] removed from the free list\n",free);
  if (free==PG_NIL) {
    pgUnlockMap();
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

kError pfvUnmap(void *s, register struct pfv_unmap_msg *m)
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


#ifdef __PORTED__

//! Get an alias on physical page frames
/*! if nb==0, physical frames to view are given as a koList of pages number
 *  (highest 20 bits of physical addresses).
 * if nb==1, the number of the page frame to view is given directly
 * if nb>1, the pageFrames to be viewed are contiguous and we give the first.
 *
 */

kError pfvMap(void *s, register struct pgFVMsg *m)
{
  dword got;
  enum mappingMode mm=MAP_GROUP;
  
  enter(DBPAGING,"frameViewer::map");
  sign("* detecting arguments mode...");
  if (m->nb==0) {
    sign("list@%x...",m->pages.all);
    m->nb=lLength(m->pages.all); mm=MAP_LIST;
    sign(" %i entries",m->nb);
  } else {
    if (m->nb==1) mm=MAP_ONE;
    sign("bloc\n");
  }
  sign("* allocating logical zone...");
  got=pgGetZone(&FrameViewer,m->nb);
  sign("%x\n",got);
  if (got!=-1) {
    int log;
    m->logical=(dword)a2l((void*)((FrameViewer.idx<<22)+(got<<12)));
    log=m->logical;
    
    if (mm==MAP_LIST) {
#define KOLIST_ITEM_TYPE int
      int i;
      koList *lst=m->pages.all;

      sign("* mapping list to logical zone");
      for (i=got;i<got+m->nb;i++,lst=lCdr(lst)) {
	FrameViewer.datas[i].ia=
	  (IA_pte){flags:PG_PRESENT, frame_addr:lCar(lst)};
	sign(".");
	pgFlushOneTlb((void*)log);
	log+=PG_SIZE;
      }
      sign("done\n");
#undef KOLIST_ITEM_TYPE
    } else {
      int frame,n,i;
      sign("* mapping bloc [%x .. %x] to logical zone",m->pages.first,
	   m->pages.first+m->nb-1);
      for(frame=m->pages.first,n=m->nb,i=got;n;frame++,n--,i++) {
	FrameViewer.datas[i].ia=
	  (IA_pte){flags:PG_PRESENT, frame_addr:frame};
	sign(".");
	pgFlushOneTlb((void*)log);
	log+=PG_SIZE;
      }
      sign("done\n");
    }

    sign("* returning logical position %x",m->logical);
    return intleave(KERR_OK);
  } else {
    sign("X cannot allocate requested zone\n");
    return intleave(KERR_NOMEM);
  }
}

//! removes a PFV alias
/*! this will make the logical pages used for the alias free again and
 *  will break the alias.
 */
kError pfvUnmap(void *s, register struct pgFVMsg *m)
{
  dword first=(dword)l2a((void*)m->logical);
  int i;
  dword fe;
  enter(DBPAGING,"frameViewer::unmap");

  fe=(first & 0x3fffff)>>12;
  sign("checking region...");
  if ((first>>22)==PG_TBL_ENTRIES-1 &&
      (fe+m->nb<=PG_TBL_ENTRIES)) {
    sign("ok\n");
    sign("marking those pages as no more present...");
    for (i=fe;i<fe+m->nb;i++)
      FrameViewer.datas[i].raw&=(~PG_PRESENT);
    sign("freeing...");
    pgFreeZone(&FrameViewer,fe,m->nb);
    sign("done\n");
    return intleave(KERR_OK);
  } else {
    log(KLOG_ERROR,KERR_PARAM,
	"attemp to unmap a region not covered by frameViewer [%x .. %x]",
		first,first+(m->nb<<12));
    return intleave(KERR_PARAM);
  }
}
#endif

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
  //  moRegisterClass(&pgFrameViewer);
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
#ifdef __PORTED__
  dword *alias;
  dword phy;
  //  pgTable sys;
  struct pgFVMsg msg;

  dword *reference=(dword*)a2l((void*)(((dword)code32a)&0xfffff000));

  enter(DBPAGING,"frameViewer::test");
  pgMapTable(pgCurrSpace(),0,&sys);
  phy=sys.datas[((dword)code32a)>>12].ia.frame_addr;
  pgUnmapTable(&sys);

  msg.nb=1;
  msg.pages.first=phy;
  pfvMap(NULL,&msg);

  if (alias=(dword*)msg.logical) {
    int i;
    for (i=0;i<1024;i++)
      if (*alias!=*reference) 
	errlog(KLOG_ERROR,0,"alias error in page frame viewer test: %x != %x",
	    *alias,*reference);
    pfvUnmap(NULL,&msg);
  } else errlog(KLOG_ERROR,0,"impossible to create the alias\n");
  return intleave(SUCCESS);
#endif
  return intleave(FAIL);
}
