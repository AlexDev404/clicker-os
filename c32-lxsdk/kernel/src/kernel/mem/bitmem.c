/*********************************************************************
 ** This is an implementation of Memmap interface for "normal" use. **
 **-----------------------------------------------------------------**
 ** As in the Asm version, we keep a bitmap of the memory usage for **
 ** our region. this ensure us a quick "page" and "area" implement. **
 ** It's convenient for microkernel region because we never need    **
 ** "alloc" overthere.                                              **
 **-----------------------------------------------------------------**
 ** Note: noone should call functions of this file directly. refer  **
 ** to memmap general interface instead!                            **
 ** WARNING : this is full of BitsNbYte$                            **
 **-----------------------------------------------------------------**
 ** Initial Release : pype - 4.2.2 - memmap.asm replacement         **
 ** Last Debug: pype - 20.1.4 - make sure *_state initializes fine. **
 *********************************************************************/ 

#include <sys/global.h>
#define __MEMMAP_C
#include <sys/kalloc.h>
#include <mem/memmap.h>
#include <koLib/bitfield.h>

//! Bit map memory region state structure.
/*! we lookup for a region by sweeping the bitmap from the last used 
 * position until we find what we're looking for.
 *
 * To avoid silly browsing of empty regions, we maintain a "search interval"
 * where we expect some free pages to exist.
 *
 * As the mmRegion is not transmitted through the arguments of the call,
 * we have to repeat some informations here.
 */


/*
  bitmemState _kermemState={lock:ksemInit(1)};
*/

//! the manager structure.

#define _state ((bitmemState*)(state))

/*! if no state is given within the manager, we first build one.
 * By default, the region is completely used. If this is not what you 
 * want, just call mmArea after.
 * \return: the amount of free pages now available. 
 */
mmPages_t bitmemInit(mmRegionState* state, mmRegion *r) {
  int bitsize;
  void* bits=NULL;
  enter(DBMEM,"bitmem::init");

  sign("computing requested memory to manage [%x..%x]...",
       r->base,r->limit);
  anykey();
  bitsize=(r->limit-r->base);
  bitsize=(bitsize%8)?((bitsize/8)+1):(bitsize/8);
  sign("%i bytes needed\n",bitsize);

  if (!_state) {
    sign("allocating memory for state & bitmap\n");
    anykey();
    _state=kalloc(KMEM_KERNEL,sizeof(bitmemState));
    bits=kalloc(KMEM_KERNEL,bitsize);
  } else {
    bits=_state->bits;
  }
  if (!_state || !bits) 
    errlog(KLOG_SEVERE,0,"cannot prepare bitmem region");
  sign("filling state\n");
  *_state=(bitmemState){
    bits:kalloc(KMEM_KERNEL,bitsize),
    lo:r->limit-r->base, // watch out! we want a empty search interval !
    hi:0,  // so we invert the "natural" bounds .
    last:0,
    base:r->base,
    nb:r->limit-r->base,
    free:0,
    lock:(kSemaphore)ksemInit(1),
  };

  r->state=_state;
  sign("clearing bitmap\n");
  anykey();
  memset(_state->bits,0,bitsize);
  return intleave(0);
}

//! sets the given page free or used.  
/*! as required, we return the new amount of free pages.
 * search bounds are checked for "expansion" if we add a new
 * free page, but we cannot guess the new bound in case we
 * 'allocated' a page, so we leave them unchanged.
 */
mmPages_t bitmemPage(mmRegionState *state, mmAddr_t where, mmUsage_t free)
{
  register bitmemState* st=_state;
  mmUsage_t current=setGetBits(st->bits,(where-st->base),1);
  int w=where-st->base;


  enter(DBMEM|DBALLOC,"bitmem::page");
  anykey();
  ksemWait(&(st->lock));
  if (current!=free) {
    sign("actually changing page #%x status\n",where);
    setSetBits(st->bits,(where-st->base),1,free);
    if (free) {
      sign("checking for bound updates\n");
      if(w > st->hi) st->hi=w+1;
      if(w < st->lo) st->lo=w;
      st->free++;
    } else {
      st->free--;
    }
    
  }
  ksemSignal(&(st->lock));
  anykey();
  return intleave(st->free);

}

//! changes the usage of a whole set of pages.
/*! this is mainly used for defining the initial structure of the region.
 *  We assume all the pages in the given interval have the very same 
 *  usage (either all free, or all used). So don't overlap calls or you'll
 *  fool the manager.
 *
 *  We try to be efficient by using masks rather than repeating bitSet :)
 *
 */


mmPages_t bitmemArea(mmRegionState *state, mmAddr_t from, mmPages_t n, mmUsage_t free)
{
  register bitmemState* st=_state;

  mmUsage_t current;
  dword *b=st->bits;

  enter(DBMEM|DBALLOC,"bitmem::area");
  anykey();
  ksemWait(&(st->lock));

  current==setGetBits(st->bits,(from-st->base),1);
  sign("turning %x pages from %x to %i (current=%i)\n",
	n,from,free,current);
  if (current==free) {
    sign("nothing to do :)");
  } else {
    mmAddr_t sidx=from-st->base;
    dword sstart=(sidx%dword_width);
    mmAddr_t eidx=sidx+n;
    dword eend=(eidx%dword_width);
    sidx=sidx/dword_width;
    eidx=eidx/dword_width;

    sign("turning area [%x .. %x] to %s\n",from,from+n,free?"free":"used");
    if (sidx == eidx) {
      /* degenerated : the whole area is on a single dword. */
      dword mask1=(0xffffffff)<<sstart;
      dword mask2=(0xffffffff)>>(dword_width - eend);

      sign("using mask [%x] on dword %i\n",mask1&mask2,sidx);
      if (free) b[sidx]|=(mask1&mask2);
      else b[sidx]&=(~(mask1&mask2));
      
    } else {
      dword filler=(free)?0xffffffff:0x00000000;

      if (sstart) {
	dword premask=(0xffffffff)<<sstart;
	sign("we need a premask [%x] on dword %i\n",premask,sidx);
	if (free) b[sidx]|=premask;
	else b[sidx]&=(~premask);
	sidx++;
      }
      if (eend) {
	dword postmask=(0xffffffff)>>(dword_width - eend);
	sign("we need a postmask [%x] on dword %i\n",postmask,eidx);
	if (free) b[eidx]|=postmask;
	else b[eidx]&=(~postmask);
      }
      sign("filling dwords [%x .. %x[ with %x\n",sidx,eidx,filler);
      while (sidx<eidx) b[sidx++]=filler;
    }
    
    sign("old search interval: [%x .. %x[\n",st->lo, st->hi);
    if (free) {
      st->free+=n;
      if (from-st->base < st->lo) st->lo=from-st->base;
      if (from+n-st->base > st->hi) st->hi=from+n-st->base;
    } else {
      st->free-=n;
      if (from-st->base < st->lo && from-st->base+n > st->lo) 
	st->lo=from-st->base+n;
      if (from-st->base < st->hi && from-st->base+n > st->hi) 
	st->hi=from-st->base;
    }
    sign("new search interval: [%x .. %x[\n",st->lo, st->hi);    
  }
  ksemSignal(&(st->lock));
  anykey();
  return intleave(st->free);
}


static mmAddr_t __bitmem_alloc_internal(bitmemState *st)
{
  int i = st->last;
  int idx=i/dword_width;
  mmAddr_t stop=st->last;
  mmAddr_t found=MM_NOTFOUND;

  sign("looking for a free page from %i: [",st->last);
  while (found == -1) {
    if (i>=st->hi) {
      /** if we reach this point, it means we did not find any free page
       * between last and hi, so we can set Hi:=Last
       */
      sign("/%i->%i/",st->hi,st->lo);
      st->hi=st->last;
      i=st->lo;
    }


    if ((i%32)== 0 && st->bits[idx]==0) {
      /** nothing can be found in that dword. advance 32 pages. */
      sign(">");
      idx++;
      i+=32;
      continue;
    }
    if ((i%32)==0) {
      /** something can be found in this dword, test all bits. 
       */
      dword b=st->bits[idx];
      sign("looking within bits[%i]=%x",idx,b);
      for (;(b&1)==0;b=b>>1) i++;
      found=i;
      sign("allocating %i\n",i+st->base);
      break;
    }
    if (setGetBits(st->bits,i,1)) {
      sign("allocating %i\n",i+st->base); 
      found=i;
      break;
    }
    i++;
    /** the next case should never occur if we checked that there was at
     * least 1 free page before entering this function, but still, in very
     * weird situation, it can prevent us from dead looping with interrupts
     * disabled :)
     */
    if (i==stop) break;
    sign(".");
    if ((i%32)==0) {
      sign("][");
      idx++;
    }
  }
  if (found!=MM_NOTFOUND) {
    sign("allocating bit (@%x)\n",found);
    setSetBits(st->bits,found,1,MM_USED);
    sign("post-allocation checks\n");
    st->last=found+1;
    st->free--;

    if (found<stop) {
      /** we had to loop back and there was no free pages between
       *  lo and found. 
       */
      st->lo=found+1;
    }
    found=found+st->base;
    sign("returning frame #%x\n",found);
  }
  return found;
}

//-----------------------------------------------------------------------------
/*! we will simply sweep the "free interval", looking for a free page, starting
 *  at the last position we was.
 *  For efficiency purpose, we try to make dword-steps every times it seems
 *  to be possible and to avoid use of setGetBits everytime it's possible.
 *
 * \warning: this function must _not_ be called if _state->nb == 0 !
 */ //-------------------------------------------------------------------------
mmAddr_t bitmemAlloc(mmRegionState *state) {
  register bitmemState* st=_state;

  mmAddr_t found=-1;

  enter(DBMEM|DBALLOC,"bitmem::alloc");
  anykey();
  ksemWait(&(st->lock));

  found = __bitmem_alloc_internal(st);

  ksemSignal(&(st->lock));
  anykey();
  return intleave(found);
 
}

//! allocate a bunch of 
/*! we don't guarantee that the memory pages we find are contiguous !!
 *  we also assume that - if we've been called - this means we've enough 
 *  memory to provide.
 */
kStatus bitmemChunk(mmRegionState *state, mmPages_t n, dword *pages, dword mask) {
  dword d;

  register bitmemState* st=_state;
  enter(DBMEM|DBALLOC,"bitmem::chunk");

  ksemWait(&(st->lock));
  if (st->free >= n) {
    for (;n>0;n--) {
      d=__bitmem_alloc_internal(st);
      if (d==-1) break;
      *pages=(d<<MM_PAGESIZE)|mask;
      pages++;
    }
  }
  
  ksemSignal(&(st->lock));
  
  return intleave(n==0);
}

//! tells how much free page we have.
mmPages_t bitmemCount(mmRegionState *state) {
  return ((bitmemState*) state)->free;
}


//! defines the bitmem manager .
mmManager bitMemMan= extendsMemmap("bitmem.c",bitmem);
