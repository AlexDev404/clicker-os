/* -- slang -- */
/*********************************************************
 ** Manage memory                                       **
 **-----------------------------------------------------**
 ** Needs to be ported to the new Paging infrastructure **
 *********************************************************/
#include <api/kernel.api>
#include <sys/global.h>

#define __SYS__PAGING_MULTIFRAMEVIEWER_PREFIX(x) pfv##x
#include <api/kpaging.api>
#include <sys/kds.h>
#include <buffer.h>
#include <ioerror.h>
#include <slang.h>


/*symbols
  import("koLib.cellProvider")
  struct cmObject *kolistCellProvider=NULL;
  end
*/
//client("sys.paging","table") pgTableClient;
// hum. actually, table access needs a zone client ... hum hum. just for locking.
//client("sys.paging","zone") pgZoneClient;
client("sys.paging","multiFrameViewer") pfvClient;



symbols
group ("ksyms.io")
     group("buffer")
     export("lock")
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(ioPagesList*,x) //#
ioPagesList* //#!type
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto fail;} //#!error
//! locks a list of pages for IO buffering.
/*! we create a ioPagesList with enough entries and record the page frames
 *  we found in it. Every page we read receives the "PG_IO" attribute, so
 *  that any VM manager may learn it is actually locked and shouldn't be
 *  swapped out or whatever.
 *
 *  if for any reason, the lock fails, we call unlock to restore a clean state.
 *  \param logical : the memory address to be locked.
 *  \param size: the byte size of the target memory
 */
ioBufferLock(void *logical, dword size)
{
  ioPagesList *pl=NULL;
  vaddr_t absolute=l2a(logical);
  int nbpages=0;

  //  pgSpace *space=pgCurrSpace();

  enter(DBSUB,"io::buffer::lock");

  sign("allocating the pagelist structure for [%x..%x]\n",
       absolute, absolute+size);
  
  nbpages=((PG_ALNUP(absolute+size-1)-PG_ALNDN(absolute)))/PG_SIZE;

  if (!(pl=kalloc(KMEM_KERNEL,sizeof(ioPagesList)+nbpages*sizeof(dword))))
    errsign(KERR_NOMEM,"no more memory for the page list :'(");
  
  pl->offset=absolute%PG_SIZE;
  pl->npages=nbpages;


#ifdef __OBSOLETE__
  //  vaddr_t lo,hi,i,n;

  /**
   * here, we sweep the page table and mark pages as "PG_IO".
   * 'lo' and 'hi' will be on the *same* page table.
   */
  for (lo=absolute,n=0;lo<=absolute+size;lo=(lo & 0xFFC00000)+0x00400000) {
    //    pgTable tbl;

    hi=MIN(absolute+size-1,(absolute & 0xFFC00000)|0x003FF000);
    sign("[%x:%x]",lo,hi);
    /*
    if (!pgMapTable(space,PG_DIRIDX(lo),&tbl)) 
      errlog(KLOG_WARNING,KERR_IO_LOCKING,"cannot map table for locking");
    */
    sign("mapped:(");
    for (i=PG_TBLIDX(lo);i<=PG_TBLIDX(hi);i++,n++) {
      if (!pgIsPresent(tbl.datas[i]) || tbl.datas[i].ia.avl==PG_IO) {
	pgUnmapTable(&tbl);
	errlog(KLOG_WARNING,KERR_IO_LOCKING,"page is already locked by another"
	       "operation.");
      }
	
      tbl.datas[i].ia.avl=PG_IO;
      pl->frames[n]=pgFrameNo(tbl.datas[i]);
      sign("#");
    }
    pgUnmapTable(&tbl);
    sign(")\n");
  }
#else
  pgLockMap();
  sign("checking if no page is locked in [%x..%x]\n",absolute,
       absolute+size);
  {
    vaddr_t from=absolute;
    vaddr_t locked=pgFilter(&from,absolute+size,PGMAP_IOLOCK,(unsigned)-1);
    if (locked<absolute+size) {
      pgUnlockMap();
      errlog(KLOG_WARNING,KERR_IO_LOCKING,
	     "page %x..%x are already locked",locked, from);
    }
  }

  /** TODO : if there's something like COW or auto-zero on this sub-region
   **  we should ask the memory object to make it plain usable memory.
   **/

  sign("filling the list...\n");
  pgGetMap(absolute, absolute+size, pl->frames);

  sign("locking the region...\n");
  pgSetMap(absolute, absolute+size, NULL, PGMAP_IOLOCK);

  pgUnlockMap();
#endif
  return xleave(ioPagesList*, pl);

 fail:
  if (pl) kfree(pl);
  return NULL;
}
//#!!
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) return x  //#
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x) //#

export("unlock")
kStatus ioBufferUnlock(ioPagesList* pl, void* logical, dword size)
{
  //  dword lo,hi,i,n;
  vaddr_t absolute = l2a(logical);
  //  pgSpace *space=pgCurrSpace();

  enter(DBIO,"io::buffer::unlock");

#ifdef __OBSOLETE__
  /**
   * here, we sweep the page table and mark pages as "PG_IO".
   * 'lo' and 'hi' will be on the *same* page table.
   */
  for (lo=absolute,n=0;n<pl->npages;lo=(lo & 0xFFC00000)+0x00400000) {
    pgTable tbl;
    hi=MIN(absolute+size-1,(absolute & 0xFFC00000)|0x003FF000);
    sign("[%x:%x]",lo,hi);

    if (!pgMapTable(space,PG_DIRIDX(lo),&tbl)) 
      errlog(KLOG_WARNING,KERR_IO_MAPPING,"cannot map table for locking");
    
    sign("mapped:(");
    for (i=PG_TBLIDX(lo);i<=PG_TBLIDX(hi);i++,n++) {
      if (!pgIsPresent(tbl.datas[i]) || tbl.datas[i].ia.avl!=PG_IO) {
	pgUnmapTable(&tbl);
	errlog(KLOG_WARNING,KERR_IO_MAPPING,"page is already locked by another"
	       "operation.");
      }
	
      tbl.datas[i].ia.avl=PG_ORDINARY;
      sign("-");
    }
    pgUnmapTable(&tbl);
    sign(")\n");
  }
#endif
  pgLockMap();
  
  {
    vaddr_t from=absolute;
    vaddr_t locked=pgFilter(&from,absolute+size,PGMAP_IOUNLOCK,(unsigned)-1);
    if (locked<absolute+size) {
      pgUnlockMap();
      errlog(KLOG_WARNING,KERR_IO_LOCKING,
	     "page %x..%x are already locked",locked, from);
    }
  }

  sign("locking the region...\n");
  pgSetMap(absolute, absolute+size, NULL, PGMAP_IOUNLOCK);
  
  pgUnlockMap();
  return intleave(SUCCESS);
}


export("map")
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(void*,x) //#
void* //#!type
//! creates a temporary buffer to access pages of PagesList.
/*! only pages between between [offset .. offset+size-1] are actually mapped.
 */
ioBufferMap(ioPagesList *pl, dword offset, dword size)
{
  dword strt=offset+pl->offset;
  dword stop=offset+pl->offset+size-1;
  void* buf=NULL;
  int sframe=strt/PG_SIZE, eframe=stop/PG_SIZE;
  pgfList *frames;
  koList *pages=NULL;

  enter(DBIO,"io::buffer::map");
  if (eframe>pl->npages) errsign(KERR_PARAM,"out of pages list");
  
  /** TODO : find a solution that do not require temporary 
   **  alloc/free 
   **/

  sign("mapping [%i..%i]",sframe,eframe);
  for (;eframe>=sframe;eframe--) {
    sign("(%x)",pl->frames[eframe]);
    pages=lCons((void*)pl->frames[eframe],pages);
  }
#ifdef __OBSOLETE__
  buf=(void*)pgMapList(pages);
  if (buf) buf+=offset+pl->offset;
  lDiscard(pages);
#else
  frames=pgListPackTbl(NULL,pages);
  buf=a2l(pfvListMap(frames));
  sign("->%x\n",buf);
  if (buf) buf+=offset+pl->offset;
  
#endif
  return xleave(void*, buf);
}
//#!!

export("unmap")
void ioBufferUnmap(ioPagesList *pl, void* at, dword size)
{
  void* buf=at-pl->offset;
  int n=(pl->offset+size)/PG_SIZE + ((pl->offset + size)%PG_SIZE)?1:0;

  koList *pages=NULL;

  enter(DBIO,"io::buffer::map");
  
  sign("unmapping [%x..%x](#%i pages)",at,at+size,n);
  pfvMunmap(l2a(buf),n);
  leave();
}


end
end
end
