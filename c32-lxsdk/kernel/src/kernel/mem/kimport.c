@plugin "symbols.pl","moclass.pl"

#include <sys/global.h>
#include <mem/moclass.h>
#include <mem/paging.h>
#include <mem/pgareas.h>

#include "noexport.h"
#define EMPTY_SLOT 0xFFFF

struct pgTablesCacheEntry {
  mmAddr_t key;
  pgEntry *tbl;
};

//! this internal structures contains a cache of remote page tables
struct pgTablesCache {
  //! area of KIMPORT_CACHE_SIZE*PG_SIZE for extern tables mapping.
  pgEntry *externs;

  unsigned size;

  struct pgTablesCacheEntry cache[0];
};

//! returns the mapping for a given page table.
/*! the page table's physical address will be used as a key within the
 *  cache. If the key cannot be found, a new entry is inserted. 
 */
pgEntry* pgcacheMap(struct pgTablesCache *pgc, mmAddr_t table)
{
  int idx=(table/PG_SIZE)%pgc->size;
  
  if (pgc->cache[idx].key==table) return pgc->cache[idx].tbl;

  pgc->cache[idx]=(struct pgTablesCacheEntry){
    table,pgc->externs+idx*PG_TBL_ENTRIES
  };
  {
    pgfList lst={table, table, NULL};
    vaddr_t vad=l2a(pgc->externs)+idx*PG_SIZE;
    pgSetMap(vad,vad+PG_SIZE,&lst,PGMAP_SYSTEM);
  }

  return pgc->cache[idx].tbl;
}


//! releases resources of a pgTableCache.
void pgcacheDestroy(struct pgTablesCache* pgc, moObject *owner) {
  vaddr_t vad=l2a(pgc->externs);
  
  pgSetMap(vad, vad+pgc->size*PG_SIZE, NULL, PGMAP_UNMAPPED);

  pgaRelease(NULL, l2a(pgc->externs), l2a(pgc->externs)+pgc->size*PG_SIZE,
	     owner,NULL);
  kfree(pgc);
}

//! sets up a page tables cache
/*! this will allocate a _size_ pages area that will be used for mapping
 *  page tables from external content providers. The cache is initially 
 *  empty
 */
struct pgTablesCache* pgcacheCreate(mmPages_t size, moObject *owner) 
{
  unsigned i;
  struct pgTablesCache *pgc = 
    kalloc(KMEM_USER, sizeof(struct pgTablesCache)+
	   size*sizeof(struct pgTablesCacheEntry));

  pgAreaInfo *area=NULL;

  if (!pgc) goto fail;
  
  pgc->size=size;
  //  pgc->nextfree=0;
  for (i=0; i<size; i++) {
    pgc->cache[i]=(struct pgTablesCacheEntry){MM_NOTFOUND,NULL};
  }
  
  if (!(area=pgaAlloc(NULL,size*PG_SIZE,NULL, owner))) goto fail;

  pgc->externs=a2l(pgaBase(area));

  return pgc;
 fail:
  if (area) pgaRelease(NULL, pgaBase(area), pgaLimit(area), owner, NULL);
  if (pgc) kfree(pgc);
  return NULL;
}

struct pagerefentry {
  word slot; // index in the page table for the entry
  word next; // chain to the next hash - match.
};

struct pagerefs {
  word size;
  word free;
  struct pagerefentry *tbl;
};





typedef struct moImportObject {
  moObject obj;

  struct pgTablesCache *cache;

  //! where are the page table for the mapper ? (do we really need it ?)
  pgEntry *entries;

  //! the mapping attributes for the pages we insert this way.
  pgAttributes attr;

  struct pagerefs hash;

  //! this is our "zone" control object.
  pgTable table;

  //! the base address of the area we allocated.
  vaddr_t base;
  mmPages_t size;
  moObject *pool;
} moImportObject;





static void _addref(struct pagerefs *hash, mmAddr_t frame, unsigned slot)
{
#ifndef __KISS__
  unsigned index=frame%hash->size;
  if (hash->tbl[index].slot == EMPTY_SLOT) {
    hash->tbl[index].slot=slot;
    hash->tbl[index].next=EMPTY_SLOT;
  } else if (hash->free!=EMPTY_SLOT){
    unsigned free=hash->free;
    for (; hash->tbl[index].next!=EMPTY_SLOT; index=hash->tbl[index].next);
    hash->tbl[index].next=free;
    hash->free=hash->tbl[free].next;
    hash->tbl[free]=(struct pagerefentry){slot,EMPTY_SLOT};
  }
#endif
}

void _unref(struct pagerefs *hash, mmAddr_t frame, unsigned slot)
{
#ifndef __KISS__
  unsigned prev=EMPTY_SLOT;
  unsigned index=frame%hash->size;
  
  for (;index != EMPTY_SLOT && hash->tbl[index].slot != slot; 
       index=hash->tbl[index].next) prev=index;
  if (index!=EMPTY_SLOT) {
    if (prev != EMPTY_SLOT) {
      // the entry we found is in the "open area"
      hash->tbl[prev].next=hash->tbl[index].next;
      hash->tbl[index].next=hash->free;
      hash->free=index;
    } else {
      // the entry we found is in the "hash" area ...
      unsigned next=hash->tbl[index].next;
      if (next != EMPTY_SLOT) {
	hash->tbl[index]=hash->tbl[next];
      } else hash->tbl[index].slot=EMPTY_SLOT;
      hash->tbl[next].next=hash->free;
      hash->free=next;
    }
  }
#endif
}

//! try to locate the index within the "page table" of a page mapping "frame"
/*! 'mappings' is the 'import->entries' and 'frame' is the reference page frame
 *  to be searched.
 */
unsigned _findref(struct pagerefs *hash, pgEntry *mappings, mmAddr_t frame) {
#ifndef __KISS__
  unsigned index=frame%hash->size;
  
  if (hash->tbl[index].slot==EMPTY_SLOT) index=EMPTY_SLOT;
  for (;index!=EMPTY_SLOT && 
	 pgFrameNo(mappings[index]) != frame; index=hash->tbl[index].next);
  return index;
#else
  return EMPTY_SLOT;
#endif
}
//! simply allocates a new region and map a 'message' on it.
/*! \todo: write frames to a hash table as they're inserted so that 
 *  later maps can check if a mapping for that page is alredy available.

 if you want to alloc-and-map, just use 
 zone=pgGetZone(import->table, nbpages);
 if (zone!=-1) _map (import, remote, nbpages, from, zone);
 
*/
static void _map(moImportObject *import, pgEntry *remote, 
		 mmPages_t nbpages, unsigned from, unsigned zone)
{
  mmAddr_t frames[nbpages];
  pgfList *lst;
  int i; 

  for (i=0;i<nbpages;i++) {
    frames[i]=pgFrameNo(remote[from+i]);
    _addref(&import->hash, frames[i],from+i);
  }
  
  lst=pgListPushTbl(NULL,frames,nbpages);
  
  pgSetMap(import->base+zone*PG_SIZE,
	   import->base+(zone+nbpages)*PG_SIZE, lst, import->attr);
  
  pgListDrop(lst);
}


static unsigned _findmatch(moImportObject *import, pgEntry *remote,
			   mmPages_t nbpages, unsigned from)
{
#ifndef __KISS__
  dword start, any, end;

  /*************************/
  /** FIND A BOTTOM MATCH **/
  if ((start=_findref(&import->hash,import->entries,
		      pgFrameNo(remote[from])))!=EMPTY_SLOT
      && start+nbpages < PG_TBL_ENTRIES) {
    int i=0;
    pgEntry *ps=&import->entries[start];
    /* we have a map for the first page already, let's see if we can
     *  reuse this for the whole mapping ...
     */
    while (i < nbpages && pgIsPresent(ps[i]) && 
	   pgFrameNo(ps[i]) == pgFrameNo(remote[from+i]))
      i++;
    if (i == nbpages) {
      // the full mapping is there. no additionnal stuff required
      return start;
    } else if (pgIsFree(ps[i]) && 
	       (pgZoneFlags(ps[i])==PG_HEAD) &&
	       pgZoneSize(ps[i]) >= (nbpages-i)) {
      // we should try to "steal" pages from the contiguous zone 
      _unlink_zone(import->table,ps+i,(void*) -1);
      _map(import, remote, nbpages-i, from+i, start+i);
      pgFreeZone(&import->table, start+nbpages, nbpages);
      return start;
    }
  }

  /**********************/
  /** FIND A TOP-MATCH **/
  if ((end = _findref(&import->hash, import->entries,
		      pgFrameNo(remote[from+nbpages-1]))) != EMPTY_SLOT
      && end >= nbpages) {
    int i=0;
    pgEntry *pe=&import->entries[end];
    /* we have a match for the last page already, let's see if we
     *  can extend 
     */
    while (i < nbpages && pgIsPresent(pe[-i]) &&
	   pgFrameNo(pe[-i]) == pgFrameNo(remote[from+nbpages-i]))
      i++;
    if (i == nbpages) {
      return end-nbpages;
    } else if (pgIsFree(pe[-i]) && 
	       pgZoneFlags(pe[-i])==PG_TAIL &&
	       pgZoneSize(pe[pgZoneHead(pe[-i])]) >= (nbpages-i)) {
      unsigned host=pgZoneHead(pe[-i]);
      // we should try to "steal" pages from the previous zone.
      _unlink_zone(&import->table, &import->entries[host], (void*)-1);
      _map(import, remote, nbpages-i, from, end-nbpages);
      pgFreeZone(&import->table,host,(end-nbpages)-host);
      return end-nbpages;
    }
  }
#endif
  return -1;
}




group "ksyms.kds" {
  //! undo a mapping.
  void public kimportRelease(moImportObject *it, void* mapping, 
			     mmPages_t nbpages)
    {
      mmAddr_t frames[nbpages];
      vaddr_t from=l2a(mapping), to=l2a(mapping)+nbpages*PG_SIZE;
      int i;
      dword zone=(from-it->base)/PG_SIZE;

      pgGetMap(from, to, frames);
      pgSetMap(from, to, NULL, PGMAP_UNMAPPED);

      pgFreeZone(&it->table,zone,nbpages);
      for (i=0; i<nbpages; i++) {
	_unref(&it->hash, frames[i], zone+i); 
      }
    }

  //! do a mapping.
  void* public kimportMap(moImportObject *it, mmAddr_t remote, 
			  unsigned from, mmPages_t nbpages) 
    {
      pgEntry *remote_mapped=pgcacheMap(it->cache,remote);
      unsigned zone=_findmatch(it, remote_mapped, nbpages, from);
  
      if (zone==-1) {
	zone=pgGetZone(&it->table, nbpages);
	if (zone==-1) return NULL;
	_map(it, remote_mapped, nbpages, from, zone);
      }
  
      return a2l(it->base+PG_SIZE*zone);
    }
}
/*
  typedef struct moImportInit {
  mmPages_t size;
  moObject *pool;
  pgAttributes attr;
  unsigned hashsize;
  unsigned cachesize;
  } moImportInit;
*/

@moclass import {
  //moImportObject *moImportCreate(moClass* _class, moImportInit *params)
  create(mmPages_t size, moObject *pool=NULL, pgAttributes attr=PGMAP_READONLY,
	 unsigned hashsize=231, unsigned cachesize=7) {
    moImportObject *me=NULL;
    pgAreaInfo *area=NULL;
    
    enter(DBMEM,"kimport::kimport");
    if (!(me=kalloc(KMEM_USER,sizeof(moImportObject)))) goto fail;
    me->obj._class=_class;
    
    if (!(me->cache=pgcacheCreate(cachesize, (moObject*)me))) goto fail;
    
    if (!(area=pgaAlloc(NULL, size*PG_SIZE, pool, (moObject*) me)))
      goto fail;
    
    me->base=pgaBase(area);
    me->attr=attr;
    me->size=size;
    me->table=(pgTable) {
      datas:  pgMapEntry(me->base),
      free:   PG_NIL,
      single: PG_NIL,
      
    };
    me->hash=(struct pagerefs) {
      .size= hashsize,
      tbl:  kalloc(KMEM_USER, sizeof(struct pagerefentry)*size),
    };
    if (!me->hash.tbl) goto fail;
    {
      unsigned i;
      
      for (i=me->hash.size; i<size; i++) {
	me->hash.tbl[i].next=i+1;
      }
    }
    me->hash.tbl[size-1].next=EMPTY_SLOT;
    me->hash.free=me->hash.size;
    
    me->entries=pgMapEntry(me->base);
    return xleave(moImportObject*,me);
    
  fail:
    if (area) pgaRelease(NULL, pgaBase(area), pgaLimit(area), 
			 (moObject*)me, pool);
    if (me) {
      if (me->cache) pgcacheDestroy(me->cache, (moObject*)me);
    }
    if (me) kfree(me);
    return xleave(moImportObject *,NULL);
  }

  //kStatus moImportDestroy(moClass* _class, moImportObject *it)
  destroy() {
    pgcacheDestroy(it->cache, (moObject*)it);
    pgSetMap(it->base, it->base+PG_SIZE*it->size, NULL, PGMAP_UNMAPPED);
    pgaRelease(NULL, it->base, it->base+PG_SIZE*it->size, 
	       (moObject*)it, it->pool);
    kfree(it->hash.tbl);
    kfree(it);
  }
}
/*
  moClass moImportCoreClass={
  pname:"import", 
  size:sizeof(moImportCoreClass), 
  ipsize:sizeof(moImportInit), 
  mode: MOCLASS_KREFERENCE, 
  super: &moDefaultClass, 
  create: (moCreate*) moImportCreate,
  destroy: (moDestroy*) moImportDestroy, 
  };
*/
/**** modinit ****
      {"kds kommunikator (import)",INIT_STAGE6|INIT_MEM, moImportSetup},
******************/

/**** modinit_h ****/
kStatus moImportSetup()
{
  return moRegisterClass(&moImportCoreClass);
}
