/*************************************************************************
 ** Lost Zone allocators                                                **
 **---------------------------------------------------------------------**
 ** Manages a list of free zones for kernel allocation. used by blocman **
 ** Lost Zones is the core algorithm of dynamic memory management for   **
 ** the microkernel. It support merging of contiguous free zones, but   **
 ** provide no 'realloc' feature. Note that ALL CELLS freed or allocated**
 ** by lostzone MUST have a size that is a multiple of sizeof(LZZONE)(16)*
 **                                                                     **
 ** If you suspect something with lostZone module, turn on the __PARANO-**
 ** -IA__ flag: it will make calls to lzCheck() before and after every  **
 ** operation, checking consistency of internal state.                  **
 **---------------------------------------------------------------------**
 ** Initial release : pype - 24.03.02 - replacement for lostzone.asm    **
 ** Last changes : pype - 26.03.02 - lzCheck() function                 **
 ** Last bug : pype - 24.03.02 - gcc don't understand structured decl.  **
 *************************************************************************/
//#define __PARANOIA__
#define __MEM_LOSTZONE_C

#include <sys/global.h>
#include <mem/lostzone.h>

#ifdef __PARANOIA__
#define ERROR(cause , args...) \
{ log(KLOG_ERROR,0,"lzCheck(%x, %s) [%i: @%x #%x] " cause,\
    me, message, i, me->box[i].first, me->box[i].max, ##args);\
  fatal("assertion failed");\
}
//! internal checker.
/*! Perform extensive checks on the internal state and validate it:
 *  + check each BOX only holds cells of its box (no external memory
 *    reference and no other-box reference
 *  + check we have a true doubly-linked list of zone (z->prev->next=z)
 *  + check every zone has the MAGIC identifier
 *  + check the advertised MAX size of each box matches with reality
 *  - don't check overlaps between zones :(
 */
static void lzCheck(lzObject *me, char* message)
{
   int i;
   enter(DBMEM|DBALLOC|DBMISC,"lostzone::check");
   sign("checking allocator @ %x (%i boxes from %x)",me,
	me->nbBoxes, me->base);
   for (i=0;i<me->nbBoxes;i++) {
	int max=0;
        lzZone *z,*zp;
	sign("[%i: @%x #%x]",i,me->box[i].first,me->box[i].max);
	for(zp=me->box[i].first,z=zp->next;z;zp=z,z=z->next) {
	  sign("<%ac>",sizeof(lzZone), z);
	  if (startBoxOf(z)<i || startBoxOf(z)>me->nbBoxes)
 		ERROR("zone %x not in box[%i]",z,i);
	  if (startBoxOf(z)>i) break;
	  if (z->magic.id!=ZONE_MAGIC)
		ERROR("found [%ac] instead of magic ID",4,&(z->magic.id));
	  if (z->prev!=zp) 
		ERROR("zone %x has bad previous pointer %x (should be %x)",
		    z,z->prev,zp);
	  if (z->size>max) max=z->size;
	  sign(".");
	}
	if (max!=me->box[i].max) 
		ERROR("box[%i] had liar max (%x, real is %x)",
	  	    i, me->box[i].max,max);
	sign("ok\n");
   }
   leave();
}
#endif


//! internal function
/*! merge to contiguous zones into a single one. The upper zone is removed
 *  from list and boxes entry points. The lower zone's size is updated.
 */
lzZone *lzMerge(lzObject *me, lzZone *lower, lzZone *upper)
{
  int i;
  enter(DBMEM|DBALLOC|DBSUB,"lost::merge");
  sign("merge %x:%x - %x:%x\n",lower,lower->size, upper,upper->size);
  sign("removing links to upper zone");
  for (i=0;i<me->nbBoxes;i++) 
    if (me->box[i].first == upper) {
      me->box[i].first=upper->prev;
      sign("[box#%i]",i);
    }
  sign("[zone@%x]",upper->prev);
  upper->prev->next=upper->next;
  if (upper->next) {
    sign("[zone@%x]",upper->next);
    upper->next->prev=upper->prev;
  }
  sign("ok\n");
  
  sign("modifying descriptor for lower zone\n");
  lower->size+=upper->size;
  sign("result: %x:%x\n",lower,lower->size);
  anykey();
  return xleave(lzZone*,lower);
    
}


//---------------------------------------------------------------------------
//! allocates some memory out of the LostZone controller.
/*! we use a kind of 'firstfit' algorithm to find out a box that could grant
 *  our request and then a 'bestfit' within the box.
 *///------------------------------------------------------------------------
void *lzGet(lzObject *me, dword size)
{
  dword i;
  void *ret;
  
  enter(DBMEM|DBALLOC,"lost::get");
#ifdef __PARANOIA__
  lzCheck(me,"before entering lost::get");
#endif
  anykey();
  for (i=0; i<me->nbBoxes; i++) {
    sign("[%i: #%x @%x]",i,me->box[i].max,me->box[i].first->next);
    if (me->box[i].max >= size) break;
  }
  if (i==me->nbBoxes) {
    sign("no box found :(");
    return xleave(void*,NULL);
  } else sign("\n");
  sign("allocating in box #%i (max = %x, req = %x)\n",i,me->box[i].max,size);
  anykey();
  {
    lzBox *box=me->box+i; // the box we're allocating in.
    lzZone *best=NULL; // the best zone we found up to now
    dword bestsize=(dword)-1;
    dword maxsize=1;
    dword sec=0;

    lzZone *z=box->first->next;

    /** loop the list looking for a best match (this is, a zone that is 
     * big enough to grant the request, but still the smallest of those
     * zones.
     * By the same time, we also try to identify if this "best zone" is
     * the largest zone of the box and - if it is - the size of the next
     * largest zone. Doing so, we can update the "maxsize" field of the
     * box whatever happens.
     */
    while (z && zoneInBox(z,i)) {
      sign("[@%x",z);
      anykey();
      if (z->size >= size && z->size < bestsize) {
	/** we found a new zone that is better than the current 'best' one.
	 * so we will keep it.
	 */
	sign("#%x",z->size);
	best=z; bestsize=z->size;
	if (z->size < maxsize) sec=0;
	else { 
	  sec = maxsize; 
	  maxsize=z->size; 
	  sign("M");
	}
      } else {
	/** not better than what we already had :( */
	sign(">");
	if (z->size >= maxsize) {
	  sec=0;
	  maxsize=z->size;
	  sign("M");
	}
	else if (sec!=0 && z->size>=sec) sec=z->size;
      }
      sign("]");
      z=z->next;
    }

    sign("\nstopped with best=[%x@%x], max=%x, sec=%x\n",
	 bestsize,best,maxsize, sec);
    anykey();
    if (best) {
      /** compute the address of the allocated memory. If possible, we
       * allocate from the *end* of the zone, so that no update is needed
       * to control structures such as boxes or free list.
       */
      sign("allocating\n");
      best->size=best->size-size;
      ret=((void*)best)+best->size;
      if (best->size == 0) {
	/** there is no "remainder" of the zone: we completely allocated
	 *  memory available at 'best', so we now have to remove it from
	 *  the list. 
	 */
	sign("removing from the list");
	best->prev->next=best->next;
	if (best->next) best->next->prev = best->prev;
     
	sign("updating boxes");
	/** we need to ensure that the zone we removed was not the entry
	 * point of some box. If this happens, we take the previous zone
	 * and use it as a substitute. we're sure that 'previous' zone 
	 * always exist.
	 */
	for (i=0;i<me->nbBoxes;i++) {
	  if (me->box[i].first==best) {
	    me->box[i].first=best->prev;
	    sign("x");
	  } else sign(".");
	}
	best->magic.id=ZONE_KMAGIC;
      }
      if (sec!=0) box->max=(sec>best->size)?(sec==1?0:sec):best->size;
    } 
    else ret = NULL;
  }
#ifdef __PARANOIA__
  lzCheck(me,"lost::get done");
#endif
  anykey();

  return xleave(void*,ret);
}

//----------------------------------------------------------------------
//! release a zone.
/*! we will include the zone in the proper box of the list and then try
 *  to merge it with some other neighbor zones.
 *///-------------------------------------------------------------------
lzZone* lzAdd(lzObject *me, void* pos, dword size)
{
  lzZone *z=(lzZone*) pos;
  int boxnum;

  enter(DBMEM|DBALLOC,"lost::add");
#ifdef __PARANOIA__
  lzCheck(me,"entering lost::add");
#endif
  anykey();
  z->magic.id=ZONE_MAGIC;
  z->size=size;
  
  boxnum=startBoxOf(pos);
#ifdef __PARANOIA__
  if (boxnum<0 || boxnum>me->nbBoxes) 
    log(KLOG_ERROR,0,"dropping invalid release of %x in lostzone %x",pos,me);
  if (size%sizeof(lzZone))
    log(KLOG_WARNING,0,"illegal zone size %x",size);
  if (((dword)pos)%sizeof(lzZone))
    log(KLOG_WARNING,0,"illegal zone address %x",pos);
#endif
  
  {
    register lzZone *znext;
    {
      /** insert the new zone Z at the head of the box which it belongs to.
       * note that because of the fact that the controller hosts a "fake"
       * zero-sized zone within itself, we're sure that the 'prev' pointer
       * will never be NULL
       */

      lzZone *entry=me->box[boxnum].first;
      
      sign("inserting after %x\n",entry);
      anykey();
      znext=entry->next;
      entry->next=z;
      z->prev=entry;
      if (znext) znext->prev=z;
      z->next=znext;
    }
    {
      int bn=boxnum+1;
      void *startnext=me->base+((boxnum+1)*BOX_SIZE);
      /** if the next zone is in the same box, we don't have to care about 
       *  changing the "first" pointer of every box.
       *  Note that if we found a box which 'first' zone is higer than the
       *  released zone, no update is needed.
       * 
       *  XXX: shouldn't we do this AFTER merging with other zones ??
       *  XXX: the znext condition seems to appear wrong. it should be negated
       */
      if (/*XXX: znext &&*/!znext || ((void*)znext) >= startnext) {
	sign("updating boxes entry points");
	while(bn < me->nbBoxes) {
	  if (me->box[bn].first > z) break;
	  me->box[bn].first=z;
	  bn++;
	}
      }
    }

    /** once we defined which box holds zones that could be merged with
     *  the current released zone, we sweep that box's list and check 
     *  every zones within it.
     *  Note that this operation could result in a new Z.
     */
    sign("trying to merge with lower zones.\n");
    anykey();
    {
      int sbox=startBoxOf(me->box[boxnum].first);
      lzZone *lower;
      if (sbox<0) sbox=0;
      lower=me->box[sbox].first->next;
      sign(" starting with box %i, entry@%x: ",sbox,lower);
      
      while (lower && startBoxOf(lower)<=sbox) {
	sign("[%x:%x]",lower,lower->size);
	if (((void*)lower)+lower->size == (void*) z) {
	  sign("merge with %x",lower);
	  z=lzMerge(me, lower, z);
	  break;
	}
	sign(".");
	lower=lower->next;
      }
      sign("done\n");
    }
  

    /**
     */
    sign("trying to merge with upper zones...\n");
    {
      int ebox = endBoxOf(z);
      int sbox = startBoxOf(z);
      int max=1;
      lzZone *upper;
      if (ebox < me->nbBoxes) {
	upper=me->box[ebox].first->next;
	
	sign("starting with box %i, entry@%x: ",ebox,upper);
	while (upper && startBoxOf(upper)<=ebox) {
	  if (((void*)z)+z->size == (void*) upper) {
	    sign("merge with %x",upper);
	    if (ebox!=sbox && upper->size==me->box[ebox].max) max=0;
	    z=lzMerge(me, z, upper);
	    if (!max) {
	      for (upper=me->box[ebox].first->next;startBoxOf(upper)==ebox;
		   upper=upper->next)
		if (max<upper->size) max=upper->size;
	      me->box[ebox].max=max;
	    }
	    break;
	  }
	  sign(".");
	  upper=upper->next;
	}
	sign("done\n");
      }
    }

    {
      int sbox=startBoxOf(z);
      sign("updating biggest information for box %i",sbox);

      if (me->box[sbox].max<z->size) me->box[sbox].max=z->size;
    }
  }
#ifdef __PARANOIA__
  lzCheck(me,"leaving zone::add");
#endif
  anykey();
  leave();
  return z;
}


//! builds up a new object for Lost Zones management.
/*! Warning! this is not a regular constructor! it can't be because LOST
 *  is the core of memory management. It expect memory to have been allocated
 *  from external source and initializes it.
 *  \ingroup einstein 
 */
lzObject* lzSetup(lzObject *setup, int box, dword base)
{
  int i;

  enter(DBMEM,"lostZone::lostZone");
  sign("initializing lzObject\n");
  *setup=(lzObject){
    first:(lzZone){
      magic:(kid32){id:ZONE_MAGIC},
      size:0,
      next:NULL,
      prev:NULL,
    },
    selector:currsegment(),
    nbBoxes:box,
    base:(void*)base,
  };

  sign("preparing boxes");
  for (i=0;i<box;i++)
    setup->box[i]=(lzBox) {
      first:&(setup->first),
      max:0,
    };

  return xleave(lzObject*, setup);
}


//! destructs the object. 
/*! we have nothing to do because only the caller know which is the upper-level
 *  allocator that has been used to provide memory for lzObject ;)
 *  \ingroup einstein
 */
void lzKill(lzObject *me)
{
  enter(DBMEM,"lostZone::~lostZone");
  leave();
  
}

#ifdef __STRUCTURED_LZSYSTEM__
/** gcc don't support that kind of declaration (lzObject is just skipped :(
 */
struct {
 struct lzObject;
 lzBox b[10];
} lzSystem;
#else
char lzSystem[sizeof(lzObject)+10*sizeof(lzBox)];
#endif

/**** modinit_h ****/
kStatus lzInit()
{
  lzSetup((lzObject*)&lzSystem,10,0);
}

/**** modinit ****
 {"clock",INIT_STAGE1|INIT_CORE,clockInit},
*****************/
