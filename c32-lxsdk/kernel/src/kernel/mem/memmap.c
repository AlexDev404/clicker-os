/* -- slang -- */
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

#define __MEMMAP_C
#include <sys/global.h>
#include <sys/sos.h>
#include <koLib/share.h>
#include <mem/memmap.h>
#include <mem/pglist.h>
#include <slang.h>

//#define MM_NOTFOUND -1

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
  sign("%s\n",(i!=regions.nb)?/*regions.datas[i].man->pname*/"ok":"not found");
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
  /*
    for(i=start;i<regions.nb;i++) {
    if ((regions.datas[i].attr==attr) && (regions.datas[i].free>=pages)) break;
    sign("%s (attr=%i, free=%i)",regions.datas[i].pname,
    regions.datas[i].attr,regions.datas[i].free);
    }
  */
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

  /*
    for(i=start;i<regions.nb;i++) {
    if ((regions.datas[i].attr==attr) && (regions.datas[i].free>=pages)) break;
    sign("%s (attr=%i, free=%i)",regions.datas[i].pname,
    regions.datas[i].attr,regions.datas[i].free);
    }
  */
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

symbols group ("ksyms.memregion")

     export("register")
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
kStatus mmRegionRegister(mmRegion *toRegister, mmManager *man)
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
  
export("lookup")
/*! returns properties of the region holding a given address.
 */
kStatus mmRegionLookup(mmAddr_t where, mmRegion *result)
{
  int index;
  enter(DBMEM|DBALLOC,"mmRegion::lookup");
  
  sign("looking the regions table:");
  if ((index=_find(where,where))!=MM_NOTFOUND) {
    *result=regions.datas[index];
  }
  return intleave(index!=MM_NOTFOUND);
}
end


group("ksyms")
     //----------------------------------------------------------------
     //! selects the usage of a memory page.
     /*! if this command changes the usage of the given page, then the 
      *  manager will reflect it on its free pages counter.
      *
      *  \warning: this locks the whole memmap while processing the call.
      *///---------------------------------------------------------------
     export("mmPage")
void mmPage(mmAddr_t pos, mmUsage_t used, mmAttribute attr)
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
export("mmArea")
void mmArea(mmAddr_t from, mmPages_t size, mmUsage_t used, mmAttribute attr)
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

export("mmList")
     //-----------------------------------------------------------------
     //! sets up the usage of a list of frames.
     /*! we expect the list of frames to be compatible with the pgfList
      *  conventions. The list is left as before (neither modified nor
      *  discarded).
      *  \todo: implement this such that we don't need to discover the
      *         owner at *each* page.
      */
void mmList(pgfList *frames, mmUsage_t used, mmAttribute attr)
{
  mmAddr_t which;

  enter(DBMEM/*|DBALLOC*/,"mm::list");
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

export("mmAlloc")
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
mmAddr_t mmAlloc(mmAttribute attr)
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

export("mmAllocM")
//! allocates a collection of pages
/*! so far, all of the pages come from the same manager, but we
 *  do not necessarily require that they're consecutive.
 *  The returned list is built by pgListPush'ing successively
 *  obtained pages...
 */
pgfList *mmAllocMulti(mmAttribute attr, mmPages_t count)
{
  int rg=MM_NOTFOUND;
  mmManager* man=NULL;
  pgfList *list=NULL;
  mmAddr_t pg=MM_NOTFOUND;

  enter(DBMEM,"mm::malloc");
  sign("request for %i pages",count);
  if (count<=0) return xleave(pgfList*,NULL);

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
  return xleave(pgfList*,list);
}


export("mmChunked")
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
kStatus mmChunked(mmAttribute attr, mmPages_t count, dword *pages, dword mask)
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

export("mmLock")
//! locks a manager for exclusive use.
/*! this can be very useful when you have a single manager that does all the 
 *  on-demand paged memory management and you just want *this* one to be used.
 *  you don't really worry about the regions table, you just want fast responses.
 *
 *  We simply add the "MM_LOCKED" attribute to make the region unavailable for
 *  other purpose.
 *  \param min : the minimal amount of pages we'd like to get.
 */
mmManager* mmLock(mmAttribute attr, mmPages_t min) 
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
  return xleave(mmManager*, man);

}

export("mmUnlock")
void mmUnlock(mmManager* man) 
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
end //group
end //symbols

/*! @} */

extern mmManager bitMemMan;

#ifdef __IA32__
//! region that holds the BIOS and HOST systems (including SOS)
mmRegion mmBiosRegion = {
  pname:"BIOS",
  base : 0,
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
  base  : 0x0a0000>>MM_PAGESIZE,
  limit : 0x100000>>MM_PAGESIZE,
  attr  : MM_RESERVED,
};

//! system heap extension
mmRegion mmKextRegion = {
  pname : "mk extension",
  attr  : MM_MICROKERNEL,
};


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
   sign("manager : %s (page@%x, area@%x, alloc@%x)\n",
		m->pname,m->page,m->area,m->alloc);

   if (r->limit > r->base) {
	anykey();
	ok=mmRegionRegister(r,m);

	sign("manager : %s (page@%x, area@%x, alloc@%x)\n",
		m->pname,m->page,m->area,m->alloc);
	anykey();
	if (ok && allfree==MM_FREE) {
	  sign("freedom, ");
	  mmArea(r->base,r->limit-r->base,MM_FREE,r->attr);
	}
	sign("ok=%i\n",ok);

   }
   return ok;
}

//! Memory Map initialisation.
/*! looks in the SOS memory structure (as described in docs) and creates
 *  the corresponding memory map.
 */


/**** modinit_h ****/
kStatus mmInit()
{
  kStatus ok;
  struct SOSptr *sos = &Sptr;
  enter(DBINIT,"memmap::init");

  kprint("mem report:\nlow : [%x .. %x]\nhi : [%x .. %x]\n",
	 sos->kernelbase+(dword)sos->lomembase, 
	 sos->kernelbase+(dword)sos->lomemtop,
	 sos->kernelbase+(dword)sos->himembase, 
	 sos->kernelbase+(dword)sos->himemtop);

  if (sos->himemtop - sos->himembase<0x00400000) 
    fatal("+4MB required");
  if (l2a(sos->himembase) > 0x00400000) {
    fatal("not enough memory in 1-4MB range");
  }

  mmKernelRegion.state=&mmKstate;
  mmKstate.lock=(kSemaphore)ksemInit(1);
  sign("mmKstate.lock=[%ac]\n",sizeof(kSemaphore),&(mmKstate.lock));
  mmKstate.bits=mmKmap;
  mmKextRegion.state=&mmKXstate;
  mmKXstate.bits= mmKXmap;
  mmKXstate.lock=(kSemaphore)ksemInit(1);
  sign("mmKXstate.lock=[%ac]\n",sizeof(kSemaphore),&(mmKXstate.lock));

  sign("reading config file ...\n");
  _setup(&mmKernelRegion,&bitMemMan,
	 (vaddr_t)sos->kernelbase,
	 (vaddr_t)sos->kernelbase + (dword)sos->lomemtop,
	 MM_USED);
  {
    mmAddr_t start=mm_abs2mm((vaddr_t)sos->kernelbase + (dword)sos->lomembase)+
      ((((dword)sos->lomembase)%4096)?1:0);
    sign("defining free area [%x .. %x]: ",start,mmKernelRegion.limit);
    anykey();
    
    mmArea(start,mmKernelRegion.limit-start,MM_FREE,MM_MICROKERNEL);
    sign("ok\n");
  }


  _setup(&mmKextRegion,&bitMemMan,
	 (vaddr_t)sos->kernelbase+(dword)sos->himembase,
	 ((dword)sos->kernelbase+(dword)sos->himemtop > 0x00400000)?
	 (vaddr_t)0x400000:(vaddr_t)sos->kernelbase+(dword)sos->himemtop,MM_FREE);

  _setup(&mmBiosRegion,NULL,(vaddr_t)0,
	 (vaddr_t)sos->kernelbase,MM_USED);

  _setup(&mmRomRegion,NULL,(vaddr_t)0,(vaddr_t)0,MM_USED);


  return intleave(SUCCESS);
}



/**** modinit ****
      {"MemoryMap",INIT_STAGE1,mmInit},
******************/
