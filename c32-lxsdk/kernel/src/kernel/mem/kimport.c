
@plugin "moclass.pl"

struct pgTablesCacheEntry {
  mmAddr_t key;
  pgEntry *tbl;
};

//! this internal structures contains a cache of remote page tables
struct pgTablesCache {
  //! area of KIMPORT_CACHE_SIZE*PG_SIZE for extern tables mapping.
  pgEntry *externs;

  unsigned size;

  struct pgTableCacheEntry cache[0];
};

//! returns the mapping for a given page table.
/*! the page table's physical address will be used as a key within the
 *  cache. If the key cannot be found, a new entry is inserted. 
 */
pgEntry* pgcacheMap(struct pgTableCache *pgc, mmAddr_t table)
{
  int idx=(table/PG_SIZE)%pgc->size;
  
  if (pgc->cache[idx].key==table) return pgc->cache[idx].tbl;

  pgc->cache[idx]={table,pgc->externs+idx*PG_TBL_ENTRIES};
  {
    pgfList lst={table, table, NULL};
    vaddr_t vad=l2a(pgc->externs)+idx*PG_SIZE;
    pgSetMap(vad,vad+PG_SIZE,&lst,PGMAP_SYSTEM);
  }

  return pgc->cache[idx].tbl;
}


//! releases resources of a pgTableCache.
void pgcacheDestroy(struct pgTableCache* pgc, moObject *owner) {
  vaddr_t vad=l2a(pgc->externs+idx*PG_TBL_ENTRIES);
  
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
struct pgTableCache* pgcacheCreate(mmPages_t size, moObject *owner) {

  struct pgTableCache *pgc = 
    kalloc(KMEM_USER, sizeof(pgTablesCache)+size*sizeof(pgTablesCacheEntry));

  pgAreaInfo *area=NULL;

  if (!pgc) goto fail;
  
  pgc->size=size;
  pgc->nextfree=0;
  for (i=0; i<size; i++) {
    pgc->cache[i]={MM_NOTFOUND,NULL};
  }
  
  if (!(area=pgaAlloc(NULL,size*PG_SIZE,NULL, owner))) goto fail;

  pgc->externs=a2l(pgaBase(area));

  return pgc;
 fail:
  if (area) pgaRelease(NULL, pgaBase(area), pgaLimit(area), owner, NULL);
  if (pgc) kfree(pgc);
  return NULL;
}


struct moImportObject {
  moObject obj;

  struct pgTablesCache *cache;
  
  //! where are the page table for the mapper ? (do we really need it ?)
  pgEntry *entries;

  //! this is our "zone" control object.
  pgTable table;

  //! the base address of the area we allocated.
  vaddr_t base;

  //! the mapping attributes for the pages we insert this way.
  pgAttributes attr;
};

void _add_ref(moImportObject *import, mmAddr_t frame, unsigned slot)
{

}

void _unref(moImportObject *import, unsigned slot)
{

}



//! simply allocates a new region and map a 'message' on it.
/*! \todo: write frames to a hash table as they're inserted so that 
 *  later maps can check if a mapping for that page is alredy available.
 */
void* _map(moImportObject *import, mmAddr_t exporter, 
	   unsigned nbpages, unsigned from)
{
  pgEntry *remote_tbl=pgcacheMap(import->cache, exporter);
  //  unsigned nbpages=REMOTE_NBPAGES(msg);
  
  dword zone=pgGetZone(import->table, nbpages);

  if (remote_tbl && zone!=-1) {
    mmAddr_t frames[nbpages];
    pgfList *lst;
    int i; //, from=REMOTE_START(msg);
    for (i=0;i<nbpages;i++) {
      frames[i]=pgFrameNo(remote[from+i]);
      _add_ref(import, frames[i],i);
    }
    
    lst=pgListPushTbl(NULL,frames,nbpages);

    pgSetMap(import->base+zone*PG_SIZE,
	     import->base+(zone+nbpages)*PG_SIZE, lst, import->attr);
    
    pgListDrop(lst);
    return a2l(import->base)+zone*PG_SIZE;
  } else return NULL;
}



void release(moImportObject *import, void* mapping, int nbpages)
{
  
}
