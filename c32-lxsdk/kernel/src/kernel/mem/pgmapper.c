/****************************************************************************
 ** Page mapper settings subsystem.                                        **
 **------------------------------------------------------------------------**
 ** This component provides two facilities: first it offers the abstraction**
 ** of a 'page frame list', a compact way to transfer a important amount of**
 ** frame ids allowing to operate directly on ranges of addresses rather   **
 ** than repeating the same call many times.                               **
 **                                                                        **
 ** pgListCount(list) and pgListNext(list) may be used to walk those list, **
 ** and obtaining all the ids they're refering.                            **
 ** pgListPush(x,y) and pgListPushTable() helps building those lists by    **
 ** adding ranges or sublist of frames to them.                            **
 ** note that calls to pgListPush() may not keep the order of frames while **
 ** pgListPushTable() always do.                                           **
 ** In addition, a collection of pgSetMap(), pgGetMap() and pgFilter()     **
 ** allow the caller to modify the mapping tables without having to worry  **
 ** about their actual implementation. Please note that architecture-speci **
 ** -fic flags are not exposed to the caller. Instead, this component has  **
 ** internal arrays that will map 'attributes' like PG_READWRITE to a      **
 ** combination of flag settings for this very architecture.               **
 **------------------------------------------------------------------------**
 ** Initial Release:  Pype, not yet released.                              **
 ****************************************************************************/
#include <sys/global.h>
#include <mem/paging.h>
#include <mem/pglist.h>
#include "noexport.h"

// virtual address arguments for address mapper services
struct pgVarg {
  vaddr_t from;
  vaddr_t to;
};

#define PGVA_SINGLE(x) (pgVarg){from:x,to:(x)+1}
#define PGVA_RANGE(x,y) (pgVarg){from:x,to:y}


// inserts a range of page frames to the list. use n=1 for single frames.
pgfList *pgListPush(pgfList *list, mmAddr_t frame, unsigned n)
{
  pgfList *pred,*ptr;

  for (pred=NULL,ptr=list;ptr;pred=ptr,ptr=ptr->next) {
    if (ptr->from>0 && ptr->from==frame+n) {
      // we can extend ptr to [frames]u[ptr]
      ptr->from=frame;
      return list;
    }
    if (ptr->from>0 && ptr->to==frame) {
      // we can extend ptr to [ptr]u[frames]
      ptr->to+=n;
      return list;
    }
    // note that we do not wish to extend tables.
  }
  if (pred) {
    // there's a list, but no suitable items. Add an item
    ptr=kalloc(KMEM_KERNEL,sizeof(struct pgfList));
    ptr->from=frame;
    ptr->to=frame+n;
    pred->next=ptr;
    ptr->next=NULL;
    return list;
  }
  // there's no list yet.
  ptr=kalloc(KMEM_KERNEL,sizeof(struct pgfList));
  ptr->from=frame;
  ptr->to=frame+n;
  ptr->next=NULL;
  return ptr;
}

// insert a table of frames to a list
pgfList *pgListPushTbl(pgfList *list, mmAddr_t *data, unsigned n)
{
  pgfList *pred;
  pgfListTable *ptr;
  ptr=kalloc(KMEM_KERNEL,sizeof(struct pgfList));
  *ptr=(struct pgfListTable){
    nnb:-n,
    frames:data,
    next:NULL,
  };
    
  for (pred=list;pred && pred->next;pred=pred->next);
  if (pred) {
    pred->next=(pgfList*)ptr;
    return list;
  }
  return (pgfList*)ptr;
}

#undef KOLIST_ITEM_TYPE  //#
#define KOLIST_ITEM_TYPE mmAddr_t  //#!list
// creates a compact element with items coming from a koList, which is then discarded.
pgfList *pgListPackTbl(pgfList *list, koList *frames)
{
  koList *item;
  int i;
  mmAddr_t *data=kalloc(KMEM_KERNEL,sizeof(mmAddr_t)*lLength(frames));
  for (i=0,item=frames; item; i++,item=lCdr(item)) {
    data[i]=(mmAddr_t)lCar(item);
  }
  lDiscard(frames);
  return pgListPushTbl(list,data,i);
}

// done with a list of frames. Release it...
void pgListDrop(pgfList *list)
{
  pgfList *item;
  while (list) {
    item=list; list=list->next;
    if (item->from<0) {
      kfree(((pgfListTable*)item)->frames);
    }
    kfree(item);
  }
}



// defines which architecture bits should be cleared to implement attribute mode [i]
dword _clearFlags[PGMAP_ATTRIBUTES_COUNTER]={
  0xffffffff,
  0,
  PG_WRITABLE,
  0,
  PG_WRITABLE,
  PG_PRESENT,
  //  PG_WRITABLE,
};

// defines which architecture bits should be set to implement attribute mode [i].
dword _setFlags[PGMAP_ATTRIBUTES_COUNTER]={
  0,
  PG_PRESENT,
  PG_PRESENT|PG_USER,
  PG_PRESENT|PG_USER|PG_WRITABLE,
  PG_PRESENT|PG_USER,
  PG_ZERO,
  //  PG_PRESENT|PG_USER|PG_MIRROR,
};



//! sets mapping and attributes for pages defining virtual addresses vaddr.
/*! for attributes set that actually require page frame, we will check that
 *  the given amount of frames is sufficient for the declared vaddr range.
 *  When no frames are given, this call simply change the attributes of the
 *  covered page table entries.
 *
 *  Note that this is not allowed to omit frames for page that get their 
 * 'PRESENT' bit turned on in the operation.
 *
 *  the caller must ensure a write lock is taken on pgSpace.lock first.
 */
kStatus pgSetMap(struct pgVarg vaddr, struct pgfList *frames, pgAttributes attr)
{
  pgSpace *spc=pgCurrSpace();
  pgEntry *pte=pgMapEntry(vaddr.from);
  struct pgfList frm;
  vaddr_t va;
  enter(DBMEM|DBPAGING,"pgmap::set");

  if (frames) {
    frm=*frames;
    frames=&frm;
  }

  if (_setFlags[attr]&PG_PRESENT) {
    int covered=(vaddr.to-vaddr.from)/PG_SIZE;
    pgEntry *check=pte;
    pgfList *provided=frames;
    sign("checking for page frames argument availability");
    
    for (provided=frames;provided;provided=provided->next) {
      int count=pgfaCount(provided);
      covered-=count;
      check+=count;
    }

    sign("%i pages will not have frames\n",covered);
    for(;covered;covered--,check++) {
      if (!pgIsPresent(*check)) {
	errlog(KLOG_ERROR,KERR_PARAM,"pgmap: cannot set mode %i on %x..%x: missing %i frames",
	       attr,vaddr.from,vaddr.to,covered);
      }
    }
  }
  
  sign("applying changes for [%x..%x]...\n",vaddr.from,vaddr.to);
  for (va=vaddr.from;va<vaddr.to;va+=PG_SIZE,pte++) {
    pgEntry we=*pte;
    if (frames) {
      pgFrameNo(we)=pgfaNext(frm);
      if (!pgafCount(frm)) {
	if (frames->next) {
	  sign("switching to the next frames range...");
	  frm=*frames->next;
	  sign("[%s..%x]\n",frm.from,frm.to);
	} else frames=NULL;
      }
    }
    we.raw&=~_clearFlags[attr];
    we.raw|=_setFlags[attr];
    *pte=we;
  }
  
  return intleave(SUCCESS);
}


//! extracts the frames value for a range of virtual address.
/*! the frames are recorded into a caller-provided table. If the frames argument
 *  is NULL, a new array of KMEM_KERNEL memory is allocated.
 *  for caller-provided tables, the caller is responsible for giving at least enough
 *  memory for all the pages defined by vaddr.
 */
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(mmAddr_t*,x) //#
mmAddr_t* //#!type
pgGetMap(struct pgVarg vaddr, mmAddr_t *frames)
{
  pgEntry *pte=pgMapEntry(vaddr.from);
  int i;
  enter(DBPAGING,"pgmap::get");

  if(!frames) frames=kalloc(KMEM_KERNEL,sizeof(mmAddr_t)*(vaddr.to-vaddr.from)/PG_SIZE);
  if (!frames) errsign(KERR_NOMEM,"cannot auto-allocate frames table");

  for (i=0;i<(vaddr.to-vaddr.from)/PG_SIZE;i++) {
    if (pgIsPresent(*pte)) frames[i]=pgFrameNo(*pte);
    else frames[i]=-1;
    pte++;
  }

  return xleave(mmAddr_t*,frames);
}
//#!!
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x) //#



//! scans a virtual area for pages having a given property.
/*! we're looking for max pages having the attributes 'attr'. We will be 
 *  returning the first block of contiguous pages that match attr and adjust 
 *  vaddr.from to be the virtual address of the first mismatching page).
 *
 *  The caller can decide to request more blocks by calling pgFilter again, 
 *  using the modified vaddr structure.
 */
vaddr_t pgFilter(struct pgVarg *vaddr,pgAttributes attr, unsigned max)
{
  vaddr_t start,limit;
  pgEntry *pe=pgMapEntry(vaddr->from);
  enter(DBPAGING,"pgmap::filter");

  start=vaddr->from;
  limit=vaddr->to;
  sign("searching for %i in %x..%x",attr,start,limit);

  while (start < limit) {
    if (pe->raw&_setFlags[attr] && (~pe->raw)&_clearFlags[attr]) break;
    pe++; start+=PG_SIZE;
  }
  
  sign("first matching page found at %x",start);
  vaddr->from=start;
  while (vaddr->from < limit && max && 
	 pe->raw&_setFlags[attr] && (~pe->raw)&_clearFlags[attr]) {
    pe++;
    vaddr->from+=PG_SIZE;
    max--;
  }
  return intleave(start);
}
