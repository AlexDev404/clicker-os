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
 **                                                                        **
 ** In addition, a collection of pgSetMap(), pgGetMap() and pgFilter()     **
 ** allow the caller to modify the mapping tables without having to worry  **
 ** about their actual implementation. Please note that architecture-speci **
 ** -fic flags are not exposed to the caller. Instead, this component has  **
 ** internal arrays that will map 'attributes' like PG_READWRITE to a      **
 ** combination of flag settings for this very architecture.               **
 **                                                                        **
 ** pgSetMap will make sure a page table is available for mapping aswell   **
 **------------------------------------------------------------------------**
 ** Initial Release:  Pype, not yet released.                              **
 ****************************************************************************/
@plugin "client.pl","symbols.pl","error.pl"

#include <sys/global.h>
#include <mem/paging.h>
#include <mem/pglist.h>
#include <sys/kalloc.h>
client "sys.paging":zero as pgZero;

#include "noexport.h"


// defines which architecture bits should be cleared to implement attribute mode [i]
dword _clearFlags[PGMAP_ATTRIBUTES_COUNTER]={
  [PGMAP_UNMAPPED]=        0xffffffff,
  [PGMAP_UNCHANGED]=       0,
  [PGMAP_SYSTEM]=          PG_USER,
  [PGMAP_READONLY]=        PG_WRITABLE,
  [PGMAP_READWRITE]=       0,          
  [PGMAP_EXECUTE]=         PG_WRITABLE,
  [PGMAP_AUTOZERO]=        PG_PRESENT, 
  [PGMAP_COPYONWRITE]=     PG_WRITABLE,
  [PGMAP_SYSCOPYONWRITE]=  PG_USER|PG_WRITABLE,
  [PGMAP_IOLOCK]=          0,
  [PGMAP_IOUNLOCK]=        PG_IO*PG_AVL0,
  [PGMAP_ALLOWRITES]=      0,                  
};

// defines which architecture bits should be set to implement attribute mode [i].
dword _setFlags[PGMAP_ATTRIBUTES_COUNTER]={
  [PGMAP_UNMAPPED]=        0,
  [PGMAP_UNCHANGED]=       0,
  [PGMAP_SYSTEM]=          PG_PRESENT|PG_WRITABLE, 
  [PGMAP_READONLY]=        PG_PRESENT|PG_USER,
  [PGMAP_READWRITE]=       PG_PRESENT|PG_USER|PG_WRITABLE,
  [PGMAP_EXECUTE]=         PG_PRESENT|PG_USER,
  [PGMAP_AUTOZERO]=        PG_ZERO,
  [PGMAP_COPYONWRITE]=     PG_PRESENT|PG_USER,//|PG_MIRROR,
  [PGMAP_SYSCOPYONWRITE]=  PG_PRESENT,
  [PGMAP_IOLOCK]=          PG_IO*PG_AVL0,
  [PGMAP_ALLOWRITES]=      PG_PRESENT|PG_WRITABLE,
};


// defines attributes for page tables.
/*! warning: these applies to the pages of the self-mapped directory _too_
 */
dword _setTable[PGMAP_ATTRIBUTES_COUNTER]={
  [PGMAP_UNMAPPED]=   0,
  [PGMAP_UNCHANGED]=  0,
  [PGMAP_SYSTEM]=     PG_PRESENT|PG_WRITABLE,
  [PGMAP_READONLY]=   PG_PRESENT|PG_USER,
  [PGMAP_READWRITE]=  PG_PRESENT|PG_USER|PG_WRITABLE,
  [PGMAP_EXECUTE]=    PG_PRESENT|PG_USER,
  [PGMAP_AUTOZERO]=   PG_PRESENT|PG_USER|PG_WRITABLE,
};


group "ksyms.pg" {
     
// inserts a range of page frames to the list. use n=1 for single frames.
pgfList* export("listpush") pgListPush(pgfList *list, mmAddr_t frame, unsigned n)
{
  pgfList *pred,*ptr;

  for (pred=NULL,ptr=list;ptr;pred=ptr,ptr=ptr->next) {
    if (((int)ptr->from)>0 && ptr->from==frame+n) {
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
    ptr->from=frame; //ok.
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


//! insert a table of frames to a list
/*! this will allocate a new 'pgfList' entry that will be chained to _list_.
 *  if this is not what you wish, consider using PGHERETABLE instead.
 */
pgfList* export("listpushtbl") pgListPushTbl(pgfList *list, mmAddr_t *data, unsigned n)
{
  pgfList *pred;
  pgfListTable *ptr;
  ptr=kalloc(KMEM_KERNEL,sizeof(struct pgfList));
  *ptr=(struct pgfListTable){
    nnb:n?-n:0x80000000,
    frames:data,
    next:NULL,
    tofree:data,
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
pgfList* export("listpacktbl") pgListPackTbl(pgfList *list, koList *frames)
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
void export("listdrop") pgListDrop(pgfList *list)
{
  pgfList *item;
  while (list) {
    item=list; list=list->next;
    if (((int)item->from)<0) {
      pgfListTable *plt=(pgfListTable*)item;
      if (plt->tofree) kfree(plt->tofree);
    }
    kfree(item);
  }
}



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
kStatus export("mapSet") pgSetMap(vaddr_t from, vaddr_t to, pgfList *frames, pgAttributes attr)
{
  pgSpace *spc=pgCurrSpace();
  pgEntry *pte=pgMapEntry(from);
  struct pgfList frm;
  vaddr_t va;
  enter(DBMEM|DBPAGING,"pgmap::set");

  if (from>to) {
    logBackTrace(NULL);
    errlog(KLOG_ERROR,KERR_PARAM,
	   "cowardly refusing to change mapping in [%x..%x]",from,to);
  }
  if (frames) {
    frm=*frames;
    frames=&frm;
  }

  if (attr!=PGMAP_UNMAPPED && !pgCheckDirectory(spc,from,to,attr)) 
    errsign(0,"failed to access directory");

  if (_setFlags[attr]&PG_PRESENT) {
    int covered=(to-from)/PG_SIZE;
    pgEntry *check=pte;
    pgfList *provided=frames;
    sign("checking for %i page frames argument availability", covered);
    
    for (provided=frames;provided;provided=provided->next) {
      int count=pgListCount(provided);
      covered-=count;
      check+=count;
      sign("(%i provided)",count);
    }

    sign("%i pages will not have frames\n",covered);
    if (covered>0) {
      for(;covered;covered--,check++) {
	if (!pgIsPresent(*check)) {
	  errlog(KLOG_ERROR,KERR_PARAM,
		 "pgmap: cannot set mode %i on %x..%x: missing %i frames",
		 attr,from,to,covered);
	}
      }
    }
  }
  
  sign("applying changes for [%x..%x]...\n",from,to);
  for (va=from;va<to;va+=PG_SIZE,pte++) {
    pgEntry we=*pte;
    if (frames) {
      pgFrameNo(we)=pgListNext(&frm);
      if (!pgListCount(&frm)) {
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
    pgFlushOneTlb(a2l(va));
  }
  
  return intleave(SUCCESS);
}


//! extracts the frames value for a range of virtual address.
/*! the frames are recorded into a caller-provided table. If the frames argument
 *  is NULL, a new array of KMEM_KERNEL memory is allocated.
 *  for caller-provided tables, the caller is responsible for giving at least enough
 *  memory for all the pages defined by vaddr.
 */
mmAddr_t* export("mapGet") pgGetMap(vaddr_t from, vaddr_t to, mmAddr_t *frames)
{
  pgEntry *pte=pgMapEntry(from);
  int i;
  enter(DBPAGING,"pgmap::get");
  sign("reading [%x..%x]: ",from, to);
  if(!frames) frames=kalloc(KMEM_KERNEL,sizeof(mmAddr_t)*(to-from)/PG_SIZE);
  if (!frames) errsign(KERR_NOMEM,"cannot auto-allocate frames table");

  for (i=0;i<(to-from)/PG_SIZE;i++) {
    if (pgIsPresent(*pte)) {
      sign("<%x>",pgFrameNo(*pte));
      frames[i]=pgFrameNo(*pte);
    } else {
      frames[i]=MM_NOTFOUND;
      sign("-");
    }
    pte++;
  }

  return xleave(frames);
}


//! scans a virtual area for pages having a given property.
/*! we're looking for max pages having the attributes 'attr'. We will be 
 *  returning the first block of contiguous pages that match attr and adjust 
 *  from to be the virtual address of the first mismatching page).
 *
 *  The caller can decide to request more blocks by calling pgFilter again, 
 *  using the modified vaddr structure.
 */
vaddr_t export("mapFilter") pgFilter(vaddr_t *from, vaddr_t to,pgAttributes attr, unsigned max)
{
  vaddr_t start;
  pgEntry *pe=pgMapEntry(*from);
  enter(DBPAGING,"pgmap::filter");

  start=*from;
  sign("searching for %i in %x..%x",attr,start,to);

  while (start < to) {
    if (pe->raw&_setFlags[attr] && (~pe->raw)&_clearFlags[attr]) break;
    pe++; start+=PG_SIZE;
  }
  
  sign("first matching page found at %x",start);
  *from=start;
  while (*from < to && max && 
	 pe->raw&_setFlags[attr] && (~pe->raw)&_clearFlags[attr]) {
    pe++;
    *from+=PG_SIZE;
    max--;
  }
  return intleave(start);
}
}

//! makes sure the page table directory is ready for a given attribute set.
kStatus pgCheckDirectory(pgSpace *spc, vaddr_t from, vaddr_t to, pgAttributes attr)
{
  kStatus ok=SUCCESS;
  unsigned i;
  enter(DBPAGING|DBMISC,"pgmap::CheckDirectory");

  sign("checking for tables [%i..%i]:",PG_DIRIDX(from),PG_DIRIDX(to-1));
  for (i=PG_DIRIDX(from);i<=PG_DIRIDX(to-1);i++) {
      anykey();
      if (!spc->directory[i].raw) {
	/* the table is not present. We create one and give it the good attributes. */
	mmAddr_t table=pgZeroGet((vaddr_t)0xff800000+i*PG_SIZE);
	sign("n[%x]",table);
	spc->directory[i]=pgMake(_setTable[attr]|PG_WRITABLE,0,table);
	pgFlushOneTlb(a2l(0xff80000+i*PG_SIZE));
      } else {
	/* only the 'bit set' test here. The "real" protection appears on
	 * the page level, not at the table level.
	 */
	if ((spc->directory[i].raw&_setTable[attr])==_setTable[attr]) {
	  /* the table is present and has the correct attributes. go on. */
	  sign(".");
	} else {
	  sign("x[%x+%x]",spc->directory[i].raw,
	       _setTable[attr]);
	  errlog(KLOG_SEVERE,KERR_DENIED,
		 "cannot change attributes of table %i into mode %i",i,attr);
	}
      }
    }

  return intleave(SUCCESS);
}
