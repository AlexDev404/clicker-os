/***************************************************************
 ** Page Frame viewer:                                        **
 **-----------------------------------------------------------**
 ** This services allow you to get an alias to any set of     **
 ** physical page frames that will be viewable from any process*
 ** logic=pgMap(phys) : view a page frame                     **
 ** pgUnmap(phys)     : free an alias                         **
 **-----------------------------------------------------------**
 ** Initial release : pype - 11.07.01 - need it for aspace    **
 ***************************************************************/

//#define __NO_DEBUG__
#define __MODULE__
#define __PAGER2__
#include <sys/global.h>
#include <usemod.h>
#include <mem/pager2.h>
#include <api/paging.h>

pgTable FrameViewer;
enum mappingMode {MAP_ONE,MAP_GROUP,MAP_LIST};

kStatus pfvHandler(moClass *class,moObject *it, moMessage msg)
{
  log(KLOG_LOG,0,"Page Frame Handler called");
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


moClass pgFrameViewer=(moClass){
	id:{name:"PFV!"},
	ver:mkVersion(0,1),
	flags:MO_NORMAL|MO_KERNEL|MO_CLONE_SHARE|MO_HANDLETERMINATE,
	handler:pfvHandler,
};


/*! \addtogroup modpager2
 *  @{
 */


//! Get an alias on physical page frames
/*! if nb==0, physical frames to view are given as a koList of pages number
 *  (highest 20 bits of physical addresses).
 * if nb==1, the number of the page frame to view is given directly
 * if nb>1, the pageFrames to be viewed are contiguous and we give the first.
 */

kError pfvMap(void *s, register struct pgFVMsg *m)
{
  dword got;
  enum mappingMode mm=MAP_GROUP;
  
  enter(DBPAGING,"frameViewer::map");
  sign("* detecting arguments mode...");
  if (m->nb==0) {
    m->nb=lLength(m->pages.all); mm=MAP_LIST;
    sign("list\n");
  }
  else {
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

/*! @} */

//! initializes frame viewer service.
/*! gets the last page table (4G-4M .. 4G-1) for page viewer service
 */
kStatus pageFrameViewerInit()
{
  int i;
  pgEntry body=pgMkEntry(PG_FREE,0,0);

  enter(DBINIT|DBPAGING,"pageFrameViewer::init");
  pgMapTable(pgCurrSpace(),PG_TBL_ENTRIES-1,&FrameViewer);
  pgCurrSpace()->infos[PG_TBL_ENTRIES-1].moClass=&pgFrameViewer;
  FrameViewer.single=PG_NIL;
  sign("got table mapping @ %x",FrameViewer.datas);
  log(KLOG_LOG,0,"page Frame Viewer successfully installed\n");
  moRegisterClass(&pgFrameViewer);
/*  frameViewerClient=
	kdsAddClient(_kds("services.sys.paging").ptr,"frameViewer",
			NULL,(kdsProcPtr**)&(frameMethods[0]));*/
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
  dword *alias;
  dword phy;
  pgTable sys;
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
}
