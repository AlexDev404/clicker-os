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

// -- todo : add KDS linkages.
//#define __PARANOIA__
//#define __MEMOBJ_H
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


#ifdef __MORE_PARANOIA__
#define parano_dump(x) __parano_dump(x,__FUNCTION__)

void SpaceSizeDump(struct paranoia_sz *node)
{
  if (!node) kprint("<nil>");
  else {
    kprint("%x=[#%x,%x,%x](",node,node->k.size, node->k.best,node->k.uid);
    SpaceSizeDump(node->head.son[0]);
    kprint("|");
    SpaceSizeDump(node->head.son[1]);
    kprint(")");
  };
}

void SpaceAddrDump(struct paranoia_ad *node)
{
  if (!node) kprint("<nil>");
  else {
    kprint("%x=[%x..%x,%x](",node,node->k.base, node->k.limit,node->k.uid);
    SpaceAddrDump(node->head.son[0]);
    kprint("|");
    SpaceAddrDump(node->head.son[1]);
    kprint(")");
  };
}

void inline __parano_dump(pgAreaSet *set, char *line)
{
  kprint("pgareas dump @%s",line);
  SpaceSizeDump((struct paranoia_sz*)set->bySize->root);
  SpaceAddrDump((struct paranoia_ad*)set->byAddr->root);
  kprint("\n");
  skiplevel=-1;
  anykey();
}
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

  if ((int)k1->uid && (int)k1->uid!=&null_area) { // find by ID
    if (l1==l2 && h1==h2) return ((int)k1->uid) - ((int)k2->uid);
  } else {
    if (h1<l2) return -1;
    if (h2<l1) return 1;
    return 0;
  }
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
  if (!(me=kalloc(KMEM_USER,sizeof(pgAreaSet))))
    errlog(KLOG_ERROR,KERR_NOMEM,"cannot create area object");
  sign("* creating sub-objects ...\n");
  
 *me=(pgAreaSet) {
   bySize:avlNew(sizeof(nfo.sz),sizeof(pgAreaSKey),pgaLocateSizeUID),
   byAddr:avlNew(sizeof(nfo.ad),sizeof(pgAreaAKey),pgaCompareByAddr),
   
   lock:ksemNew(1),
   alloc:cmReuseBySize(sizeof(pgAreaInfo)),
 };
 if (!me->alloc) errlog(KLOG_ERROR,0,"cannot get a region allocator");
 if (!me->bySize || !me->byAddr) errlog(KLOG_ERROR,0,"cannot create tree");


 parano_dump(me);

 
 return xleave(pgAreaSet*, me);
 
 error:
 // if (i) ksemSignal(space->lock);
 if (me->byAddr) avlKill(me->byAddr);
 if (me->bySize) avlKill(me->bySize);
 if (me->lock) ksemKill(me->lock);
 if (me) kfree(me);
 return NULL;
}

export("areaAlloc")

#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto error;} //#!error
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(pgAreaInfo*,x) //#
pgAreaInfo* //#!type
pgaAlloc(pgAreaSet *set, dword size, moObject *pool, moObject *requestor)
{
  pgAreaInfo search;
  pgAreaInfo *found=NULL;
  pgAreaInfo *created=NULL;
 
  enter(DBPAGING,"pga::alloc");

  if (!set) set=pgCurrSpace()->areas;
  if (!requestor || !requestor->_class) {
    log(KLOG_SEVERE,KERR_PARAM,
	"cannot allocate %x from %x for %x (class%x)",
	size,pool,requestor, requestor?requestor->_class:-1);
    fatal("invalid moObject");
  }
  if (!pool) pool=&moDefaultPool;

  search.owner=pool;
  search.sz.k=(pgAreaSKey){size:size, best:0, uid:&search};

  ksemWait(set->lock);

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

      sign("- initialized @%x = [%x..%x]\n",created,created->ad.k.base,
	   created->ad.k.limit);
      
      avlDel(set->byAddr,&(found->ad.k));
      avlDel(set->bySize,&(found->sz.k));
      
      sign("- removed @%x = [%x..%x]\n",found,found->ad.k.base,found->ad.k.limit);
      
      found->sz.k.size-=size;
      found->ad.k.base+=size;

      sign("- resized @%x = [%x..%x]\n",found,found->ad.k.base,found->ad.k.limit);
      
      avlAdd(set->byAddr,&(found->ad),NULL);
      avlAdd(set->bySize,&(found->sz),NULL);
      sign("- inserting @%x = [%x..%x]\n",created,created->ad.k.base, created->ad.k.limit);
      avlAdd(set->byAddr,&(created->ad),NULL);
      if (requestor->_class->mode==MOCLASS_POOL)
	avlAdd(set->bySize,&(created->sz),NULL);
      
      sign("- changes commit\n");
    } else errsign(KERR_NOMEM,"failed to create new descriptor. abort");
  }
  ksemSignal(set->lock);
  sign("returning area [%x..%x]\n",created->ad.k.base, created->ad.k.limit);

  parano_dump(set);

  return xleave(pgAreaInfo*,created);
 error:
  ksemSignal(set->lock);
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
    ksemWait(set->lock);
    area=(pgAreaInfo*)avlFind(set->byAddr,&key);
    ksemSignal(set->lock);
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
  ksemWait(set->lock); // readProlog

  if (!owner || !set || limit<=base) errsign(KERR_PARAM,"check parameters");

  sign("setting up [%x..%x]=>%s@%x on %x\n",base,limit,owner->_class->pname,
       owner,set);
  anykey();

  sign("- allocating using %x",set->alloc);
  if (!(nfo=cmNew(set->alloc)))
    errsign(KERR_NOMEM,"cannot allocate memory for the new area info");
  
  sign("initializing info structure @%x",nfo);
  *nfo=(pgAreaInfo){
    sz:{k:(pgAreaSKey){size:(limit-base)+1,best:0}},
    ad:{k:(pgAreaAKey){base:base,limit:limit}},
    owner:owner,
  };

  nfo->sz.k.uid=nfo;
  nfo->ad.k.uid=nfo;
  

  sign("inserting in the byAddr tree @%x",set->byAddr);
  anykey();
  if (!avlAdd(set->byAddr,&(nfo->ad),NULL)) 
    errlog(KLOG_ERROR,KERR_INUSE,
	   "PGA: trying to insert an area [%x..%x]=>%s@%x" 
	   "overlaps with existing areas", base,limit, owner->_class->pname,
	   owner);

  if (owner->_class->mode==MOCLASS_POOL) {
    sign("inserting in the bySize tree @%x",set->bySize);
    if (!avlAdd(set->bySize,&(nfo->sz),NULL)) {
      avlDel(set->byAddr,nfo);
      errlog(KLOG_WARNING,KERR_INUSE,
	     "PGA: unexpected insertion failure of [%x..%x]=>%s@%x",
	     base,limit, owner->_class->pname,owner);
    }
  }
  ksemSignal(set->lock);

  parano_dump(set);

  return xleave(pgAreaInfo*,nfo);

 error:
  if (nfo) cmFree(set->alloc,nfo);
  ksemSignal(set->lock);
  return NULL;
}
end //group
end //symbols
