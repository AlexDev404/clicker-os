/*********************************************************
 ** Manage memory                                       **
 **-----------------------------------------------------**
 ** Needs to be ported to the new Paging infrastructure **
 *********************************************************/
@plugin "client.pl","symbols.pl"
symbols "ioman";
client "sys.paging":multiFrameViewer as pfv;

#include <sys/kds.h>
#include <buffer.h>
#include <ioerror.h>
#include <slang.h>


group "ksyms.io.buffer" {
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
export ("lock") ioBufferLock(void *logical, dword size)
{
  ioPagesList *pl=NULL;
  vaddr_t absolute=l2a(logical);
  vaddr_t from, to;
  int nbpages=0;

  //  pgSpace *space=pgCurrSpace();

  enter(DBIO|DBSUB,"io::buffer::lock");

  sign("allocating the pagelist structure for [%x..%x]\n",
       absolute, absolute+size);
  
  to  =PG_ALNUP(absolute+size-1);
  from=PG_ALNDN(absolute);

  nbpages=(to-from)/PG_SIZE;

  if (!(pl=kalloc(KMEM_KERNEL,sizeof(ioPagesList)+nbpages*sizeof(dword))))
    errsign(KERR_NOMEM,"no more memory for the page list :'(");
  
  pl->offset=absolute%PG_SIZE;
  pl->npages=nbpages;

  pgLockMap();
  sign("checking if no page is locked in [%x..%x]\n",absolute,
       absolute+size);
  {
    vaddr_t strt=from;
    vaddr_t locked=pgFilter(&strt,to,PGMAP_IOLOCK,(unsigned)-1);
    if (locked<to) {
      pgUnlockMap();
      errlog(KLOG_WARNING,KERR_IO_LOCKING,
	     "page %x..%x are already locked",locked, strt);
    }
  }

  /** TODO : if there's something like COW or auto-zero on this sub-region
   **  we should ask the memory object to make it plain usable memory.
   **/

  sign("filling the list...\n");
  anykey();
  pgGetMap(from, to, pl->frames);

  sign("locking the region...\n");
  anykey();
  pgSetMap(from, to, NULL, PGMAP_IOLOCK);

  sign("done\n");

  pgUnlockMap();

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


kStatus export("unlock") ioBufferUnlock(ioPagesList* pl, void* logical, dword size)
{
  vaddr_t absolute = l2a(logical);
  enter(DBIO,"io::buffer::unlock");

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



#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(void*,x) //#
void* //#!type
//! creates a temporary buffer to access pages of PagesList.
/*! only pages between between [offset .. offset+size-1] are actually mapped.
 */
export("map") ioBufferMap(ioPagesList *pl, dword offset, dword size)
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
  frames=pgListPackTbl(NULL,pages);
  buf=a2l(pfvListMap(frames));
  sign("->%x\n",buf);
  if (buf) buf+=offset+pl->offset;
  return xleave(void*, buf);
}
//#!!


void export("unmap") ioBufferUnmap(ioPagesList *pl, void* at, dword size)
{
  void* buf=at-pl->offset;
  int n=(pl->offset+size)/PG_SIZE + ((pl->offset + size)%PG_SIZE)?1:0;

  //  koList *pages=NULL;

  enter(DBIO,"io::buffer::map");
  
  sign("unmapping [%x..%x](#%i pages)",at,at+size,n);
  pfvMunmap(l2a(buf),n);
  leave();
}


}
