/* -- slang -- */
/*********************************************************************
 ** Page Areas Manager                                              **
 **-----------------------------------------------------------------**
 ** Page Areas are an alternative to page Zones interface. It works **
 ** on a contiguous list of page tables and requires KMEM_USER allo-**
 ** -cator to be independent from areas.                            **
 **                                                                 **
 ** Note that the pgArea is not responsible for any kind of check   **
 ** performed to the page tables/directory and that it will not try **
 ** to modify those structures in any way. To commit changes you    **
 ** made into the page tables/directories, use the mapper service.  **
 **-----------------------------------------------------------------**
 ** Initial Release : Pype 03.09.03                                 **
 *********************************************************************/



#define __KERNEL_PG_AREAS_C
#include <sys/global.h>
#include <koLib/setavl.h>
#include <koLib/share.h>
#include <mem/cellman.h>
#include <mem/moclass.h>
#include <mem/pgareas.h>
#include <mem/paging.h>
#include <slang.h>
#include "noexport.h"

/*! can't really remember why this one has been introduced.
 */
pgAreaInfo null_area={
  owner: &moInvalidObject,
};

void SpaceSizeDump(struct pga_internal_sz *node)
{
  if (!node) kprint("<nil>");
  else {
    kprint("%x=[#%x,%x,%x](",node,node->k.size, node->k.best,node->k.uid);
    SpaceSizeDump((struct pga_internal_sz*)node->head.son[0]);
    kprint("|");
    SpaceSizeDump((struct pga_internal_sz*)node->head.son[1]);
    kprint(")");
  };
}

void SpaceAddrDump(struct pga_internal_ad *node)
{
  if (!node) kprint("<nil>");
  else {
    kprint("%x=[%x..%x,%x](",node,node->k.base, node->k.limit,node->k.uid);
    SpaceAddrDump((struct pga_internal_ad *)node->head.son[0]);
    kprint("|");
    SpaceAddrDump((struct pga_internal_ad *)node->head.son[1]);
    kprint(")");
  };
}

void inline __parano_dump(pgAreaSet *set, char *line)
{
  kprint("pgareas dump @%s",line);
  SpaceSizeDump((struct pga_internal_sz*)set->bySize->root);
  SpaceAddrDump((struct pga_internal_ad*)set->byAddr->root);
  kprint("\n");
  skiplevel=-1;
  DbPid=kCurrentTask();
  anykey();
}

#ifdef __MORE_PARANOIA__
#define parano_dump(x) __parano_dump(x,__FUNCTION__)
#else
#define parano_dump(x)
#endif


//! search function for 'bysize' tree.
/*! keys in the 'by size' tree are first sorted by owner, then by size
 *  and finally by UID.
 *
 *  we expect that k1.uid is initialized with something that will have
 *  an "owner" field with the searched group id.  
 *
 *  k1.best is initialized to 0.
 *
 *  locate the best zone and store its identifier in 'k1.uid' and 
 *    its size in 'k1.best'.
 *
 *  WARNING: 
 *  - this comparer modifies KEY1 and should be used with care.
 *  - this comparer never returns 'AVL_FOUND', so all the search will appear
 *    to fail. Just check the 'best' value in the search key to know if the
 *    search was successful (a non-null value is a success) and use the updated
 *    uid field of the search key to locate the item the search has found.
 *
 *  NOTE:
 *    We cannot assume that, because we discovered an area X with the correct
 *    owner, all the future keys will also have the correct owner. This means
 *    the complete check (owner,size,best) must be performed at each comparison
 */
int pgaBestFitBySize(void *searched_key, void *found_key)
{
  pgAreaSKey *k1=searched_key, *k2=found_key;

#ifdef __PARANOIA__
  if (!k1->uid) {
    log(KLOG_WARNING,0,"search area @%x #%x has no UID", k1, k1->size);
    fatal ("PGA tree structure");
  }
  if (!k2->uid){
    log(KLOG_WARNING,0,"intree area @%x #%x has no UID", k2, k2->size);
    fatal("PGA tree structure");
  }
#endif
  // we have no proposed area yet. Do the full search
  if (k1->uid->owner != k2->uid->owner)
    return (k2->uid->owner < k1->uid->owner)?AVL_SEARCH_BIGGER:AVL_SEARCH_SMALLER;
  // we reached a stage where all keys have the correct owner.
  // now, we look for an area which will have at least the requested size.
  if (k2->size < k1->size) 
    return AVL_SEARCH_BIGGER; 

  // the current found key has a fitting size.
  // If we already have a fitting zone referred by k1.uid and which is of size
  // k1.best. Now let's look if we can find a 'smaller' fitting zone.
  if (!k1->best || k2->size < k1->best) {
      k1->best=k2->size;
      k1->uid =k2->uid;
      return AVL_SEARCH_SMALLER;
  } 
  // we have an area that fits (k2->size >= k1->size), but which is not better
  // than the current 'best' area. Let's look if we can find something smaller.
  return AVL_SEARCH_SMALLER;

}

//! search function for 'bysize' tree.
/*! - if key1.best == FIND_BY_ID(-1), locate the zone that has key1.size and 
 *    key1.id
 */
int pgaLocateSizeUID(void *key1, void *key2)
{
  pgAreaSKey *k1=key1, *k2=key2;

#ifdef __PARANOIA__
  if (!k1->uid) {
    log(KLOG_WARNING,0,"search area @%x #%x has no UID", k1, k1->size);
    fatal ("PGA tree structure");
  }
  if (!k2->uid){
    log(KLOG_WARNING,0,"intree area @%x #%x has no UID", k2, k2->size);
    fatal("PGA tree structure");
  }
#endif

  // we have no proposed area yet. Do the full search
  if (k1->uid->owner != k2->uid->owner)
    return (k2->uid->owner < k1->uid->owner)?AVL_SEARCH_BIGGER:AVL_SEARCH_SMALLER;
  
  if (k1->size!=k2->size) 
    return (k1->size > k2->size)?AVL_SEARCH_BIGGER:AVL_SEARCH_SMALLER;
  else return ((int)k1->uid - (int) k2->uid);
}




int pgaCompareByAddr(void *key1, void *key2)
{
  pgAreaAKey *k1=key1, *k2=key2;
  vaddr_t l1=k1->base, l2=k2->base, h1=k1->limit, h2=k2->limit;
#ifdef __PARANOIA__
  /* does it make sense to enforce key1.hasUID ?? 
   * when no UID is set, the search is looking for a cell k2
   * that include k1, which is:
   * k2.low <= k1.low < k1.high <= k2.high
   */
  if (!k1->uid) {
    log(KLOG_WARNING,0,"search area @%x [%x..%x] has no UID",
	k1, k1->base,k1->limit);
    fatal ("PGA tree structure");
  }
  if (!k2->uid){
    log(KLOG_WARNING,0,"intree area @%x [%x..%x] has no UID",
	k2, k2->base,k2->limit);
    fatal("PGA tree structure");
  }
#endif

  sign("k1=(uid:%x, %x..%x) vs k2=(uid:%x, %x..%x)\n",
       k1->uid,l1,h1,k2->uid,l2,h2);
  /*
   * we don't want the same address ranges (or subranges) to be
   * owned by other mo's so we don't care about UIDs or whatever.
   */

  if (k1->uid && k1->uid!=&null_area) { // find by ID
    if (l1==l2 && h1==h2) return ((int)k1->uid) - ((int)k2->uid);
  }/* */

  /**lo      hi lo      hi
   * [ KEY 1 ]  [ KEY 2 ]
   * (searched) (current)
   * --> current zone start at too high address (search for smaller).
   */
  if (h1<l2) return AVL_SEARCH_SMALLER;

  if (h2<l1) return AVL_SEARCH_BIGGER;

    /**
     *-[ KEY 1 ]--- or ---[ KEY 1 ]- or ---[Ky1]---
     *---[ KEY 2 ]-    -[ KEY 2 ]---    -[ KEY 2 ]-
     */

  return 0;
}

symbols
group("ksyms.pg")
     export("areaCreate")
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto error;} //#!error
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(pgAreaSet*,x) //#
pgAreaSet* //#!type
//! builds an area manager.
/*! the area set is ready to be filled with pgaSetup() and has the
 *  correct cell allocator and access synchronizer.
 */
pgAreaSetCreate() {
  pgAreaSet *me=NULL;
  pgAreaInfo nfo; //just to have sizes :)

  enter(DBPAGING,"pgAreaSet::pgAreaSet()");
  
  sign("* allocating memory ...\n");
  if (!(me=kalloc(KMEM_KERNEL,sizeof(pgAreaSet))))
    errlog(KLOG_ERROR,KERR_NOMEM,"cannot create area object");
  sign("* creating sub-objects ...\n");
  
 *me=(pgAreaSet) {
   bySize:avlNew(sizeof(nfo.sz),sizeof(pgAreaSKey),pgaLocateSizeUID),
   byAddr:avlNew(sizeof(nfo.ad),sizeof(pgAreaAKey),pgaCompareByAddr),
   
   lock:kownNew(),
   alloc:cmReuseBySize(sizeof(pgAreaInfo)),
 };
 if (!me->alloc) errlog(KLOG_ERROR,0,"cannot get a region allocator");
 if (!me->bySize || !me->byAddr) errlog(KLOG_ERROR,0,"cannot create tree");
 if (!me->lock) errlog(KLOG_ERROR,0,"cannot create a lock");
 parano_dump(me);

 
 return xleave(pgAreaSet*, me);
 
 error:
 // if (i) kownSignal(space->lock);
 if (me->byAddr) avlKill(me->byAddr);
 if (me->bySize) avlKill(me->bySize);
 if (me->lock) kownKill(me->lock);
 if (me) kfree(me);
 return NULL;
}

export("areaAlloc")

#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto error;} //#!error
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(pgAreaInfo*,x) //#

     //! 'allocates' an area from a given pool and assign it to the requestor
     /*! unlike pgaSetup, we simply request a size here (in bytes) and let the
      *  system decide where it finds a fitting region. 
      *  \param size: how many bytes we'd like. should be a multiple of 
      *     PG_SIZE. lowest bits will tell if we want bottom_up or top_down
      *     allocation.
      *  \param pool: a POOL-classed moObject. If NULL, we use the default
      *     vaddr pool.
      *  \note: if a zone larger than the requested size is found, we allocate
      *         in a bottom-up scheme in that zone.
      */
pgAreaInfo* //#!type
pgaAlloc(pgAreaSet *set, dword size, moObject *pool, moObject *requestor)
{
  pgAreaInfo search;
  pgAreaInfo *found=NULL;
  pgAreaInfo *created=NULL;

  int topdown = size&PGA_ALLOCMODE;
   
  enter(DBPAGING,"pga::alloc");

  size=size&(~PGA_ALLOCMODE);

  if (!set) set=pgCurrSpace()->areas;
  if (!requestor || !requestor->_class) {
    log(KLOG_SEVERE,KERR_PARAM,
	"cannot allocate %x from %x for %x (class%x)",
	size,pool,requestor, requestor?(int)requestor->_class:-1);
    fatal("invalid moObject");
  }
  if (!pool) pool=&moDefaultPool;

  search.owner=pool;
  search.sz.k=(pgAreaSKey){size:size, best:0, uid:&search};

  sign("using pool: %s@%x\n",pool->_class->pname, pool);
  anykey();

  kownWait(set->lock);

  sign("changing compare function to bestfit ;)");
  anykey();
  
  set->bySize->compare=pgaBestFitBySize;
  avlFind(set->bySize,&(search.sz.k));
  set->bySize->compare=pgaLocateSizeUID;
  if (search.sz.k.best) {
    found=search.sz.k.uid;
    sign("- found a matching zone @%x [%x] #%i\n",found, 
	 found->ad.k.base,search.sz.k.best);
    created=cmNew(set->alloc);

    if (created) {

      *created=(pgAreaInfo) {
	sz:{k:{size:size, best:0, uid:created}},
	ad:{k:{base:found->ad.k.base, limit: found->ad.k.base+size-1, uid:created}},
	owner:requestor,
      };
      
      sign("- initialized @%x = [%x..%x] for %s@%x\n",created,created->ad.k.base,
	   created->ad.k.limit, created->owner->_class->pname,created->owner);
      
      pgaSzRemove(set,&(found->sz.k));
      pgaAdRemove(set,&(found->ad.k));
      
      sign("- removed @%x = [%x..%x]\n",found,found->ad.k.base,found->ad.k.limit);
      if (topdown) {
	sign("adjusting for top-down mode\n");
	pgaLimit(created)=pgaLimit(found);
	pgaSize(found)-=size; pgaLimit(found)-=size;
	pgaBase(created)=pgaLimit(found)+1;
      } else {
	pgaSize(found)-=size; pgaBase(found)+=size;
      }
      sign("- resized @%x = [%x..%x]\n",found,found->ad.k.base,found->ad.k.limit);
      pgaSzInsert(set,found);
      pgaAdInsert(set,found);

      sign("- inserting @%x = [%x..%x]\n",created,created->ad.k.base, created->ad.k.limit);
      pgaAdInsert(set,created);
      if (requestor->_class->mode==MOCLASS_POOL)
	pgaSzInsert(set,created);
      
      sign("- changes commit\n");
    } else errsign(KERR_NOMEM,"failed to create new descriptor. abort");
  }
  kownSignal(set->lock);
  if (created) sign("returning area [%x..%x]\n",created->ad.k.base, 
		    created->ad.k.limit);
  else sign("failed.\n");
  anykey();
  parano_dump(set);

  return xleave(pgAreaInfo*,created);
 error:
  kownSignal(set->lock);
  return NULL;
}



export("areaLookup")
pgAreaInfo* pgaLookup(pgAreaSet* set, vaddr_t at)
{
  pgAreaAKey key={
    base:at,
    limit:at,
    uid:&null_area,
  };
  
  pgAreaInfo *area=NULL;
  enter(DBPAGING,"pga::lookup");

  if (!set) set=pgCurrSpace()->areas;
  if (set) {
    sign("operating on set %x...",set);
    kownWait(set->lock);
    area=pgaAdLookup(set,&key);
    kownSignal(set->lock);
    sign("search for %x returned %x\n",at,area);
  } else sign("empty set");
  if (!area) area=&null_area;
  sign("returning [%x..%x] owned by %s@%x",area->ad.k.base,
       area->ad.k.limit,
       area->owner?
       (area->owner->_class?area->owner->_class->pname:"no class")
       :"no owner"
       ,area->owner);
  return xleave(pgAreaInfo*,area);

}


export ("areaRelease")
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(kStatus,x) //#
kStatus //#!type
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto error;} //#!error
     //! returns an area to a pool.

pgaRelease(pgAreaSet *set, vaddr_t base, vaddr_t limit, moObject *owner, moObject *pool)
{
  pgAreaAKey key={
    base:base,
    limit:limit,
    uid:&null_area,
  };
  
  pgAreaInfo *nfo=NULL,*previous=NULL, *next=NULL;
  enter(DBPAGING,"pga::release");
  
  if (!set) set=pgCurrSpace()->areas;
  if (!pool) pool=&moDefaultPool;
  if (!owner || !set || limit<=base) errsign(KERR_PARAM,"check parameters");

  kownWait(set->lock); 
  
  
  sign("releasing [%x..%x] by %s@%x to %x\n",base,limit,owner->_class->pname,
       owner,set);
  anykey();
  
  nfo=pgaAdLookup(set,&key);
  
  if (!nfo || nfo->owner!=owner) {
    __parano_dump(set,__FUNCTION__);

    if (!nfo) 
      errlog(KLOG_WARNING,KERR_PARAM,
	     "%s@%x trying to free [%x..%x] which doesn't belong to anything",
	     owner->_class->pname, owner, base,limit);
    
    log(KLOG_WARNING, KERR_PARAM, "%s@%x trying to free [%x..%x],",
	owner->_class->pname, owner, base,limit);
    errlog(KLOG_WARNING, KERR_PARAM, "while [%x..%x]@%x belongs to %s@%x",
	   pgaBase(nfo), pgaLimit(nfo), nfo,
	   nfo->owner->_class->pname, nfo->owner);
  }	   
  sign("removing from the byAddr tree @%x",set->byAddr);
  anykey();
	   
  if (!pgaAdRemove(set,&key)) 
    fatal("cannot remove node");
  
  if (( nfo->owner=pool )) {
    sign("trying to release range into %s@%x",pool->_class->pname);

    key.base=limit;
    key.limit=limit+1;
    next=pgaAdLookup(set,&key);
  
    if (next && next->owner==pool) {
      sign("merge up [%x..%x] with [%x..%x]\n",
	   pgaBase(nfo), pgaLimit(nfo), pgaBase(next), pgaLimit(next));
      pgaAdRemove(set,&(next->ad.k));
      pgaSzRemove(set,&(next->sz.k));
    
      pgaLimit(nfo)=pgaLimit(next);
      pgaSize(nfo)+=pgaSize(next);
      cmFree(set->alloc,next);
    }
    
    key.base=base-1;
    key.limit=base;
    previous=pgaAdLookup(set,&key);
    if (previous && previous->owner==pool) {
      sign("merge down [%x..%x] with [%x..%x]\n",
	   pgaBase(nfo), pgaLimit(nfo),pgaBase(previous), pgaLimit(previous));
      pgaAdRemove(set,&(previous->ad.k));
      pgaSzRemove(set,&(previous->sz.k));
      
      pgaBase(nfo)=pgaBase(previous);
      pgaSize(nfo)+=pgaSize(previous);
      cmFree(set->alloc,previous);
    }

    if (pgaLimit(nfo)<pgaBase(nfo)) 
      errlog(KLOG_SEVERE,KERR_INTERNAL,
	     "area [%x..%x] merging result in invalid zone [%x..%x]",
	     base, limit, pgaBase(nfo), pgaLimit(nfo));

    pgaAdInsert(set,nfo);
    pgaSzInsert(set,nfo);
  } else {
    sign("dropping [%x..%x] (no pool)\n",pgaBase(nfo), pgaLimit(nfo));
    cmFree(set->alloc,nfo);
  }

  kownSignal(set->lock);

  parano_dump(set);

  return intleave(SUCCESS);
 error:
  kownSignal(set->lock);
  return FAIL;
}






export("areaSetup")
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto error;} //#!error
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(pgAreaInfo *,x) //#
pgAreaInfo * //#!type

//! defines the usage of a given area.
/*! modifies the set->byAddr and set->bySize so that [base..limit] is
 *  now owned by a given memory object.
 *  If [base..limit] overlaps an already existing area in set, then 
 *  the operation is cancelled.
 *
 *  Note that [base..limit] is inserted in the "bySize" tree only if
 *  the owner object is from a MO_POOL class ...
 */

pgaSetup(pgAreaSet* set, vaddr_t base, vaddr_t limit, moObject *owner)
{
  pgAreaInfo *nfo=NULL;
  enter(DBPAGING,"pga::setup");

  if (!set) set=pgCurrSpace()->areas;
  if (!owner) owner=&moDefaultPool;
  kownWait(set->lock); // readProlog

  if (!owner || !set || limit<=base) 
    errlog(KLOG_WARNING,KERR_PARAM,"check parameters (%x, %x, %x,%x)",
	   set,base,limit,owner);

  sign("setting up [%x..%x]=>%s@%x on %x\n",base,limit,owner->_class->pname,
       owner,set);
  anykey();

  sign("- allocating using %x",set->alloc);
  if (!(nfo=cmNew(set->alloc)))
    errlog(KLOG_WARNING,KERR_NOMEM,"cannot allocate memory for the new area info");
  
  sign("initializing info structure @%x",nfo);
  *nfo=(pgAreaInfo){
    sz:{k:(pgAreaSKey){size:(limit-base)+1,best:0}},
    ad:{k:(pgAreaAKey){base:base,limit:limit}},
    owner:owner,
  };

  nfo->sz.k.uid=nfo;
  nfo->ad.k.uid=nfo;
  

  sign("inserting in the byAddr tree @%x, ",set->byAddr);
  anykey();
  if (!avlAdd(set->byAddr,&(nfo->ad),NULL)) {
    pgAreaAKey where={base:base, limit:limit};
    pgAreaInfo *bang=avlFind(set->byAddr,&where);

    errlog(KLOG_ERROR,KERR_INUSE,
	   "PGA: trying to insert an area [%x..%x]=>%s@%x" 
	   "overlaps with existing areas %x:[%x..%x]=>@%x", 
	   base,limit, owner->_class->pname, owner,
	   bang,pgaBase(bang),pgaLimit(bang),bang->owner);
  }
  if (owner->_class->mode==MOCLASS_POOL) {
    sign("inserting in the bySize tree @%x, ",set->bySize);
    if (!avlAdd(set->bySize,&(nfo->sz),NULL)) {
      avlDel(set->byAddr,nfo);
      errlog(KLOG_WARNING,KERR_INUSE,
	     "PGA: unexpected insertion failure of [%x..%x]=>%s@%x",
	     base,limit, owner->_class->pname,owner);
    }
  }
  kownSignal(set->lock);

  parano_dump(set);
  sign("all done\n");
  return xleave(pgAreaInfo*,nfo);

 error:
  sign("failure in pgasetup");
  if (nfo) cmFree(set->alloc,nfo);
  kownSignal(set->lock);
  return NULL;
}
end //group
end //symbols
