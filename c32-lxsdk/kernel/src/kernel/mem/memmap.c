/*******************************************************************
 ** This is the main part of the Memmory Mapping service.         **
 ** it just holds the memory regions list and defers requests to  **
 ** the appropriate implementor (mmManager structure)             **
 **                                                               **
 ** The mmRegions component provides the same kind of service for **
 ** page frames as kalloc does for the logical memory             **
 **                                                               **
 ** also sets up the initial memory map by registering some regions*
 **---------------------------------------------------------------**
 ** Initial release : pype - 29.1.2 - want to replace memmap.asm  **
 ** Last changes:                                                 **
 **   pype - 4.2.2 - changed the semantic of Chunk().             **
 **   pype - 1.3.2 - region state moved to region structure       **
 **   pype - 10.3.2- using a per-attribute resolver.              **
 *******************************************************************/
@plugin "symbols.pl"

#define __MEMMAP_C
#include <sys/global.h>
#include <sys/sos.h>
#include <koLib/share.h>
#include <mem/memmap.h>
#include <mem/pglist.h>

mmRegionsControl regions;
mmRegion* regionByAttr[MM_TYPE_MASK];

//! lookup the regions structure 
/*! returns the region index that covers a given range of address
 *  we can use "_find(x,x+1)" to find a region covering a single page.
 *  This will sweep the whole regions array and try to find a match 
 *  regardless of the region attribute.
 */
static int _find(mmAddr_t lo, mmAddr_t hi)
{
  int i;
  enter(DBMEM|DBALLOC|DBMISC,"mmRegion::find");
  sign("sweeping for [%x .. %x] (%i regions)",lo,hi,regions.nb);
  anykey();
  for (i=0;i<regions.nb;i++) {
    if((regions.datas[i].base<=lo && regions.datas[i].limit>lo) &&
       (regions.datas[i].base<hi && regions.datas[i].limit>=hi)) break;
    sign("<%x,%x>.",regions.datas[i].base,regions.datas[i].limit);
    anykey();
  }
  sign("%s\n",(i!=regions.nb)?"ok":"not found");
  anykey();
  return intleave(i!=regions.nb?i:MM_NOTFOUND);
}
//! looks up for a manager having the right attributes and that hosts a page.
/*! This is an optimized alternative to _find when the attributes of the 
 *  page are known (for instance, PAGED is the most common ;)
 */
static int _findWithProp(mmAddr_t lo, mmAddr_t hi,mmAttribute attr)
{
  mmRegion *r;

  enter(DBMEM|DBALLOC|DBMISC,"mmRegion::findByAttr");
  attr = attr & MM_TYPE_MASK;
  sign("looking for <%x..%x> with attribute %i:\n",lo,hi,attr);
  for (r=regionByAttr[attr];r;r=r->next) {
    sign("%s (attr=%i, free=%i)\n",r->pname,r->attr,r->free);
    if((r->base<=lo && r->limit>lo) && (r->base<hi && r->limit>=hi)) break;
  }
  
  sign("%s\n",r?r->man->pname:"not found");
  return intleave(r?(r-regions.datas):MM_NOTFOUND);
}  

//! looks up for a manager having the right attributes and enough pages free
/*! this halts on the first match!
 *  Note that we will mask requested attributes first so that noone request
 *  MM_HOST|MM_LOCKED pages :)
 *  \param start: can be used to continue searching the list after we noticed 
 *  that so manager could not provide the request. For a normal (from start) 
 *  search, start should be set to MM_NOTFOUND. Otherwise, start is the #id
 *  returned by the previous _findProp() call (and the search will start with
 *  its next field.
 */
static int _findProp(mmAttribute attr, mmPages_t pages, int start)
{
  mmRegion *r;

  enter(DBMEM|DBALLOC|DBMISC,"mmRegion::findByAttr");
  attr = attr & MM_TYPE_MASK;
  sign("looking for %x pages with attribute %i",pages,attr);

  if (start==MM_NOTFOUND) r=regionByAttr[attr];
  else r=regions.datas[start].next;

  for (;r;r=r->next) {
    sign("%s (attr=%i, free=%i)",r->pname,r->attr,r->free);
    if (r->free>=pages) break;
  }
  
  sign("%s\n",r?r->man->pname:"not found");
  return intleave(r?(r-regions.datas):MM_NOTFOUND);
}  

/*! \addtogroup einstein 
 * @{ */

group "ksyms.memregion" {

     
//-------------------------------------------------------------------------
/*! we will ask the user to give us the region description to be registered
 *  and the manager structure. The mmRegion is copied into a slot of the
 *  internal regions table.
 *
 *  the manager's init() method will be called so that it can bind itself
 *  to its own region.
 *
 *  \error set to KERR_NOMEM if there's no more slot to register the region
 *  \error set to KERR_PARAM if the region overlaps another existing region.
 *  \returns the pointer to the slot or NULL on failure.
 *
 *   We let _find deal with the coverage test.
 *///----------------------------------------------------------------------
kStatus export("register") mmRegionRegister(mmRegion *toRegister, mmManager *man)
{
  int i=MM_NOTFOUND;
  enter(DBMEM|DBALLOC|DBINIT,"mmRegion::register");
  kSysLock(regions.lock);
  if (regions.nb<MM_MAX_REGIONS-1) {
    if (_find(toRegister->base, toRegister->limit)==MM_NOTFOUND) {
      i=regions.nb;
      regions.datas[i]=*toRegister;
      regions.datas[i].man=man;
      regions.datas[i].next=regionByAttr[toRegister->attr];
      regionByAttr[toRegister->attr]=regions.datas+i;
      sign("initialising");
      if (man)
	regions.datas[i].free=man->init(toRegister->state,regions.datas+i);
      regions.nb++;
    } else seterrno(KERR_PARAM);
  } else seterrno(KERR_NOMEM);
  kSysUnlock(regions.lock);
  return intleave(i!=MM_NOTFOUND);
}
  

/*! returns properties of the region holding a given address.
 */
kStatus export("lookup") mmRegionLookup(mmAddr_t where, mmRegion *result)
{
  int index;
  enter(DBMEM|DBALLOC,"mmRegion::lookup");
  
  sign("looking the regions table:");
  if ((index=_find(where,where))!=MM_NOTFOUND) {
    *result=regions.datas[index];
  }
  return intleave(index!=MM_NOTFOUND);
}
}


group "ksyms" {
     //----------------------------------------------------------------
     //! selects the usage of a memory page.
     /*! if this command changes the usage of the given page, then the 
      *  manager will reflect it on its free pages counter.
      *
      *  \warning: this locks the whole memmap while processing the call.
      *///---------------------------------------------------------------
  
void export("mmPage") mmPage(mmAddr_t pos, mmUsage_t used, mmAttribute attr)
{
  int rg;
  mmManager* man=NULL;
  enter(DBMEM|DBALLOC,"mm::page");
  kSysLock(regions.lock);

  if (attr==MM_UNKNOWN) rg=_find(pos,pos+1);
  else rg=_findWithProp(pos,pos+1,attr);

  if (rg!=MM_NOTFOUND && (man=regions.datas[rg].man)) {
    sign("deferred to %s(%s)",regions.datas[rg].pname,man->pname);
    regions.datas[rg].free=man->page(regions.datas[rg].state,pos,used);
  } else {
    log(KLOG_PANIC,0,"failed to handle mmPage(%x,%s,%i)",
	pos,used==MM_FREE?"free":"used",attr);
    fatal("can't handle mmPage request");
  }
  kSysUnlock(regions.lock);
  leave();
}

//-----------------------------------------------------------------------
//! selects the usage of a range of memory pages.
/*! the caller should be sure that all pages of the range have the same 
 *  initial value: this could not be checked by the manager and lead to
 *  "free" pages misanouncement, leading to system instabilities.
 *   However, you still can mark as "free" a range of already free pages
 *  (it will be ignored).
 *
 *  \warning: this locks the whole memmap if during the call.
 *///--------------------------------------------------------------------

void export("mmArea") mmArea(mmAddr_t from, mmPages_t size, mmUsage_t used, mmAttribute attr)
{
  int rg;
  mmManager* man=NULL;
  enter(DBMEM|DBALLOC,"mm::area");
  anykey();
  kSysLock(regions.lock);
  if (attr==MM_UNKNOWN) rg=_find(from,from+size);
  else rg=_findWithProp(from,from+size,attr);
  if (rg!=MM_NOTFOUND && (man=regions.datas[rg].man)) {
    sign("deferred to %x",man);
    anykey();
    sign("(%s:%s)",regions.datas[rg].pname,man->pname);
    anykey();
    regions.datas[rg].free=man->area(regions.datas[rg].state,from,size,used);
  } else {
    log(KLOG_SEVERE,KERR_PARAM,"offending mm::area request (from=%x, size=%x, attr=%i)",
	from,size,attr);
    fatal("can't handle mmArea request");
  }
  kSysUnlock(regions.lock);
  leave();
}


     //-----------------------------------------------------------------
     //! sets up the usage of a list of frames.
     /*! we expect the list of frames to be compatible with the pgfList
      *  conventions. The list is left as before (neither modified nor
      *  discarded).
      *  \todo: implement this such that we don't need to discover the
      *         owner at *each* page.
      */
void export("mmList") mmList(pgfList *frames, mmUsage_t used, mmAttribute attr)
{
  mmAddr_t which;

  enter(DBMEM|DBALLOC,"mm::list");
  sign("committing pages: ");
  while(frames) {
    sign("%i frames in the current item [%x:%x]\n",pgListCount(frames),
	 frames->from,frames->to);
    if (((int)frames->from)>0 && frames->to>frames->from+1) {
      sign("[%x..%x]",frames->from, frames->to);
      mmArea(frames->from,frames->to-frames->from,used,attr);
      frames=frames->next;
    } else {
      which=pgListNext(frames);
      sign("[%x]",which);
      if (which!=MM_NOTFOUND) mmPage(which,used,attr);
      if (!pgListCount(frames)) {
	sign(">>");
	frames=frames->next;
      }
    }
  }
  sign("done\n");
  leave();
}


     //---------------------------------------------------------------------
     //! Allocates a page frame having attribute attr.
     /*! Due to the unpredictible nature of such a call, we can't afford to
      *  lock the whole memory system while we're looking for a page, so
      *  we'll assume the manager will succeed once we've select one.
      *  The free pages count is therefore decremented by mmAlloc and then
      *  the mmLock is released. 
      *  Mutual Exclusion between two mmAlloc in the same manager will have
      *  to be resolved by the manager itself (good luck, fellow).
      *
      *  as we decremented the number of free page in the region BEFORE we
      *  release the lock on the regions list, we're sure we won't have a
      *  concurrent allocator trying to allocate the same last page.
      *///------------------------------------------------------------------
mmAddr_t export("mmAlloc") mmAlloc(mmAttribute attr)
{
  int rg;
  mmManager* man=NULL;
  mmAddr_t ret=MM_NOTFOUND;
  enter(DBMEM|DBALLOC,"mmAlloc");
  kSysLock(regions.lock);
  if ((rg=_findProp(attr,1,MM_NOTFOUND))!=MM_NOTFOUND &&
      (man=regions.datas[rg].man)) {
    sign("deferred to %s(%s)",regions.datas[rg].pname,man->pname);
    anykey();
    /* through findProp, we're sure the call will succeed! */
    regions.datas[rg].free--;
  }
  kSysUnlock(regions.lock);
  if (man) ret=man->alloc(regions.datas[rg].state);
  return intleave(ret);
}


//! allocates a collection of pages
/*! so far, all of the pages come from the same manager, but we
 *  do not necessarily require that they're consecutive.
 *  The returned list is built by pgListPush'ing successively
 *  obtained pages...
 */
pgfList* export("mmAllocM") mmAllocMulti(mmAttribute attr, mmPages_t count)
{
  int rg=MM_NOTFOUND;
  mmManager* man=NULL;
  pgfList *list=NULL;
  mmAddr_t pg=MM_NOTFOUND;

  enter(DBMEM,"mm::malloc");
  sign("request for %i pages",count);
  if (count<=0) return xleave(NULL);

  sign("looking for the right manager...\n");
  anykey();
  kSysLock(regions.lock);
  if ((rg=_findProp(attr,count,rg))!=MM_NOTFOUND && 
      (man=regions.datas[rg].man)) {
    sign("deferred to %s(%s)",regions.datas[rg].pname,man->pname);

    /* we will announce there can be that amount of missing pages */
    regions.datas[rg].free-=count;
  } 
  kSysUnlock(regions.lock);
  anykey();
  if (man) {
    sign("allocating & creating pgfList");
    while(count) {
      pg=man->alloc(regions.datas[rg].state);
      list=pgListPush(list,pg,1);
      sign(".");
      count--;
    }
    sign("done\n");
  }
  anykey();
  return xleave(list);
}



//! Allocates a group of consecutive pages frames.
/*! This will repeat the search until no manager can provide the memory
 *  or until one gives the memory.
 *  Note that the manager will have to provide its own exclusive access
 *  if it really needs it. we just guarantee coherency of regions list.
 *
 *  On some manager (mainly with "buffer" memory), the chunk is made of
 *  contiguous addresses, on others, it's not.
 *
 *  The allocated page frames are used to fill the target[] array.
 *  
 */
kStatus export("mmChunked") mmChunked(mmAttribute attr, mmPages_t count, dword *pages, dword mask)
{
  int rg=MM_NOTFOUND;
  mmManager *man;
  mmAddr_t ret=MM_NOTFOUND;
  enter(DBMEM|DBALLOC,"mmChunked");

  if (count<=0) return intleave(FAIL);
  sign("looking for the right manager...\n");
  while (ret==MM_NOTFOUND) {
    kSysLock(regions.lock); 
    if ((rg=_findProp(attr,count,rg))!=MM_NOTFOUND && 
	(man=regions.datas[rg].man)) {
      sign("deferred to %s(%s)",regions.datas[rg].pname,man->pname);
      /* we will announce there can be that amount of missing pages */
      regions.datas[rg].free-=count;
    } 
    kSysUnlock(regions.lock);
    if (man) {
      ret=man->chunk(regions.datas[rg].state,count,pages,mask);
      if (ret==FAIL) {
	/* the first manager has failed but there may be some other ones. 
	 * Note that failure can occur here because we want CONTIGUOUS pages.
	 */
	sign("failed.\n trying again...");
	kSysLock(regions.lock);
	regions.datas[rg].free+=count;
	//rg++; //we will skip that manager for the next time.
	kSysUnlock(regions.lock);
      } else sign("got it\n");
    } else {
      sign("giving up.");
      break;
    }
  }
  return intleave(ret);
}


//! locks a manager for exclusive use.
/*! this can be very useful when you have a single manager that does all the 
 *  on-demand paged memory management and you just want *this* one to be used.
 *  you don't really worry about the regions table, you just want fast responses.
 *
 *  We simply add the "MM_LOCKED" attribute to make the region unavailable for
 *  other purpose.
 *  \param min : the minimal amount of pages we'd like to get.
 */
mmManager* export("mmLock") mmLock(mmAttribute attr, mmPages_t min) 
{
  int idx;
  mmManager *man=NULL;
  enter(DBMEM|DBALLOC,"memmap::lock");
  kSysLock(regions.lock); 
  idx=_findProp(attr,min,0);

  if (idx!=MM_NOTFOUND) {
    man=regions.datas[idx].man;
    regions.datas[idx].attr|=MM_LOCKED;
  }
  kSysUnlock(regions.lock);
  return xleave(man);

}


void export("mmUnlock") mmUnlock(mmManager* man) 
{
  int idx;
  
  enter(DBMEM|DBALLOC,"memmap::unlock");
  kSysLock(regions.lock); 

  for (idx=0; idx < regions.nb; idx++)
    if (regions.datas[idx].man == man && 
	(regions.datas[idx].attr & MM_LOCKED)) {
      regions.datas[idx].attr&=~MM_LOCKED;
      regions.datas[idx].free=
	regions.datas[idx].man->count(regions.datas[idx].man);
      break;
    }

  kSysUnlock(regions.lock);
  leave();
}
}

/*! @} */

extern mmManager bitMemMan;

#ifdef __IA32__

//! region that holds the BIOS and HOST systems (including SOS)
mmRegion mmBiosRegion = {
  pname:"BIOS",
  attr : MM_HOST,
};

//! the microkernel code&data + disk image + system heap
mmRegion mmKernelRegion = {
  pname : "microkernel",
  attr  : MM_MICROKERNEL,
};

//! architecture-dependent ROM, video ROM, etc.
mmRegion mmRomRegion = {
  pname : "ROM",
  base  : 0x0a0000,
  limit : 0x100000,
  attr  : MM_RESERVED,
};

//! system heap extension
mmRegion mmKextRegion = {
  pname : "mk extension",
  attr  : MM_MICROKERNEL,
};

extern struct mmPatch mmPatchList[];

struct bitmemState mmKstate;
struct bitmemState mmKXstate;
dword mmKmap[1024*1024/(32*4096)];
dword mmKXmap[3*1024*1024/(32*4096)];
#endif
kStatus _setup(mmRegion *r, mmManager *m, vaddr_t from, vaddr_t to, int allfree)
{
   kStatus ok=SUCCESS;
   if (from || to) {
	r->base=mm_abs2mm(from);
	r->limit=mm_abs2mm(to);
   }
   sign("%s region [%x .. %x]: ",r->pname,r->base,r->limit);
   if (m)
     sign("manager : %s (page@%x, area@%x, alloc@%x)\n",
	  m->pname,m->page,m->area,m->alloc);
   else sign("no manager defined.\n");
   anykey();
   if (r->limit > r->base) {
	anykey();
	ok=mmRegionRegister(r,m);
	anykey();
	if (ok && allfree==MM_FREE) {
	  sign("freedom, ");
	  mmArea(r->base,r->limit-r->base,MM_FREE,r->attr);
	}
	sign("ok=%i\n",ok);

   }
   return ok;
}


extern mmRegion *memoryEnvironment[];
extern mmRegion mmKernelRegion,mmKextRegion;
//! Memory Map initialisation.
/*! looks in the SOS memory structure (as described in docs) and creates
 *  the corresponding memory map.
 *  NOTE: we only deal with memory below 4MB here. Remaining memory will be
 *    managed by other folks.
 */

/**** modinit_h ****/
kStatus mmInit()
{
  kStatus ok;
  unsigned i=0;
  struct SOSptr *sos = &Sptr;
  void** sosptr=&Sptr;

  enter(DBINIT,"memmap::init");

  kprint("mem report (med=%x, max=%x):\nlow : [%x .. %x]\nhi : [%x .. %x]\n",
	 l2a(sos->medmembase),l2a(sos->maxhimem),
	 l2a(sos->lomembase), l2a(sos->lomemtop),
	 l2a(sos->himembase), l2a(sos->himemtop));

  mmKernelRegion.state=&mmKstate;
  mmKstate.lock=(kSemaphore)ksemInit(1);
  sign("mmKstate.lock=[%ac]\n",sizeof(kSemaphore),&(mmKstate.lock));
  mmKstate.bits=mmKmap;
  mmKextRegion.state=&mmKXstate;
  mmKXstate.bits= mmKXmap;
  mmKXstate.lock=(kSemaphore)ksemInit(1);
  sign("mmKXstate.lock=[%ac]\n",sizeof(kSemaphore),&(mmKXstate.lock));

  sign("reading config file ...\n");

  while (mmPatchList[i].region) {
    mmRegion *r=mmPatchList[i].region;
    struct mmPatch *p=mmPatchList+i;
    _setup(r, (r->attr&MM_TYPE_MASK)==MM_MICROKERNEL?&bitMemMan:NULL,
	   (p->flags&MMINIT_DEREFBASE)?l2a(sosptr[p->base]):p->base,
	   (p->flags&MMINIT_DEREFLIMIT)?l2a(sosptr[p->limit]):p->limit,
	   (r->attr&MMINIT_SETFREE)?MM_FREE:MM_USED);
    i++;
  }
  {
    mmAddr_t start=mm_abs2mm(l2a(sos->lomembase))+
      ((((dword)sos->lomembase)%4096)?1:0);
    vaddr_t top=l2a(sos->himemtop) > 0x00400000?0x00400000:l2a(sos->himemtop);

    sign("defining free area [%x .. %x]: ",start,mmKernelRegion.limit);
    anykey();
    mmArea(start,mmKernelRegion.limit-start,MM_FREE,MM_MICROKERNEL);

    if (top > l2a(sos->himembase)) {
      /* this is for the 'legacy' behaviour */
      sign("ok\n extra free area [%x .. %x]: ",l2a(sos->himembase), top);
      anykey();
      mmArea(mm_abs2mm(l2a(sos->himembase)), mm_abs2mm(top), MM_FREE,MM_MICROKERNEL);
      if (sos->himemtop - sos->himembase<0x00400000) 
	fatal("+4MB required");
      if (l2a(sos->himembase) > 0x00400000) {
	fatal("not enough memory in 1-4MB range");
      }
    } else {
      /* and this is for kicker memory reporting. We use the last entry
       * to know the area that should be reported as 'free'.
       */
      sign("ok\n extra free area [%x .. %x]: ",l2a(mmPatchList[i].base),
	   l2a(mmPatchList[i].limit));
      anykey();
      
      mmArea(mm_abs2mm(l2a(mmPatchList[i].base)),
	     (mmPatchList[i].limit-mmPatchList[i].base)/PG_SIZE, 
	     MM_FREE, MM_MICROKERNEL);
    }
    sign("ok\n");
  }

  /*
    _setup(&mmKextRegion,&bitMemMan,
    (vaddr_t)sos->kernelbase+(dword)sos->himembase,
    ((dword)sos->kernelbase+(dword)sos->himemtop > 0x00400000)?
    (vaddr_t)0x400000:(vaddr_t)sos->kernelbase+(dword)sos->himemtop,MM_FREE);
    
    _setup(&mmBiosRegion,NULL,(vaddr_t)0,
    (vaddr_t)sos->kernelbase,MM_USED);
    
    _setup(&mmRomRegion,NULL,(vaddr_t)0,(vaddr_t)0,MM_USED);
  */

  return intleave(SUCCESS);
}



/**** modinit ****
      {"MemoryMap",INIT_STAGE1,mmInit},
******************/
