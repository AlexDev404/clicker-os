/*********************************************************************
 ** Page Areas extensions                                           **
 **-----------------------------------------------------------------**
 ** Page Areas are an alternative to page Zones interface. It works **
 ** on a contiguous list of page tables and requires KMEM_USER allo-**
 ** -cator to be independent from areas.                            **
 **-----------------------------------------------------------------**
 ** Initial Release : Pype 03.09.03                                 **
 *********************************************************************/

#include <api/kernel.api>
#include <sys/global.h>
#include <api/memory.api>
#include <koLib/setavl.h>
#include <koLib/share.h>
#include <mem/cellman.h>
#include <mem/memobj.h>


//! structure for an area controller.
typedef struct pgAreaSet {
  char *pname; //!< the logical name of this area.
  dword base;  //!< where does the area comes from ?
  dword limit; //!< and up to where does it go ?
  avlTree *bySize; //!< a tree to sort regions by size
  avlTree *byAddr; //!< another tree to sort regions by base address
  kSemaphore *lock; //!< make sure operations are atomic
  cmControl *alloc; //!< cell manager to create new regions descriptors
  moClass *owner;   //!< memory class that will ownz the page tables.
} pgAreaSet;

static inline dword pgakBase(pgAreaKey *key) {return key->k[0];}
static inline dword pgakLimit(pgAreaKey *key) {return key->k[1];}
static inline dword pgakSize(pgAreaKey *key) {return key->k[0];}
static inline dword pgakBest(pgAreaKey *key) {return key->k[1];}
#define PGAK_FIND_BY_ID -1

#define __field(name, access) \
static inline dword pga##name(pgAreaInfo *nfo) {return nfo->access;}\
static inline void pgaSet##name(pgaAreaInfo *nfo, dword v) {nfo->access=v;}

__field(Base,ad.k[0])
     __field(Limit,ad.k[1])
     __field(Size,sz.k[0])
     __field(Best,sz.k[1])

#undef __field


typedef struct pgAreaKey {
  dword k[2]; 
  pgAreaInfo *uid;
} pgAreaKey;

/*! each area info is stored in 2 trees (one that sort areas by size
 *  and the other that sorts them by address range), for the purpose
 *  of efficient allocation/delocation algorithms. 
 *  Free regions should have a NULL obj field, and used regions should
 *  have a zero size, so that they're ignored by the search-for-free-area
 *  function.
 */
struct pgAreaInfo {
  struct {
    avlNode head;
    struct pgAreaKey k;
  } sz;
  struct {
    avlNode head;
    struct pgAreaKey k;
  } ad;
  moObject *obj;
}

set_compareFct pgaCompareBySize;
set_compareFct pgaCompareByAddr;

//! search function for 'bysize' tree.
/*! - if key1.best == FIND_BY_ID, locate the zone that has key1.size and key1.id
 *  - otherwise, locate the best zone and store its identifier in 'k1.uid'.
 *
 *  WARNING: this comparer modifies KEY1 and should be used with care.
 *    however, only the "best" field will be altered (which should make no
 *    problems with stored keys.)
 */
int pgaCompareBySize(void *key1, void *key2)
{
  pgAreaKey *k1=key1, *k2=key2;
  
  if (pgakBest(k1)==PGAK_FIND_BY_ID) {
    if (pgakSize(k1)!=pgakSize(k2)) 
      return (int)pgakSize(k1)-(int)pgakSize(k2);
    else return ((int)k1->uid) - ((int)k2->uid);
  } else {
    if (pgakSize(k1)<pgakSize(k2)) return 1;
    else {
      pgakBest(k1)=(int)k2->id;
    }
  }
}


int pgaCompareByAddr(void *key1, void *key2)
{
  pgAreaKey *k1=key1, *k2=key2;
  
  if ((int)k1->uid) { // find by ID
    int l1=pgakBase(k1), l2=pgakBase(k2), h1=pgakLimit(k1), h2=pgakLimit(k2);
    if (l1==l2 && h1==h2) return ((int)k1->uid) - ((int)k2->uid);
  } else {
    if (h1<l2) return -1;
    if (h2<l1) return 1;
    return 0;
  }
}

//! given a page Area controller and an Area Info, insert the area info.
/*! this call will be used to declare available regions.
 *  checks are performed to make sure the area info fits within the covered area.
 */
kStatus _pgaInsert(pgAreaSet* pga, pgAreaInfo *nfo)
{
  kStatus ok=FAIL;
  enter(DBPAGING|DBSTORE|DBALLOC,"pgarea::insert");
  
  if (!pga || !nfo) 
    errlog(KLOG_ERROR,KLOG_NOENT,"missing argument (pga=%x, nfo=%x)", pga,nfo);

  if (pgaBase(nfo)>pga->limit || pgaLimit(nfo)<pga->base)
    errlog(KLOG_ERROR,KERR_PARAMS,
	   "attempt to insert invalid [%x..%x] in area %s [%x..%x]",
	   pgaBase(nfo), pgaLimi(nfo), pga->pname, pga->base, pga->limit);
  
  if (nfo->ad.k.uid!=nfo || nfo->sz.k.uid!=nfo) 
    errlog(KLOG_ERROR,KERR_PARAMS,
	   "malformed area links (nfo@%x, ad->%x, sz->%x)",
	   nfo,nfo->ad.k.uid,nfo->sz.k.uid);

  sign("inserting [%x..%x] into %s [%x..%x]\n",
       pgaBase(nfo), pgaLimi(nfo), pga->pname, pga->base, pga->limit);
  
  ksemWait(pga->lock);

  if (avlAdd(pga->byAddr,&(nfo->ad),NULL)) {
    pgaSetBest(nfo,PGAK_FIND_BY_ID);
    if (avlAdd(pga->bySize,&(nfo->sz),NULL)) {
      sign("both insertion succeeded.\n");
    } else {
      sign("bySize insertion failed. Removing byAddr\n");
      if (!avlDel(pga->byAddr,&(nfo->sz))) {
	ksemSignal(pga->lock);
	errlog(KLOG_PANIC,0,"cannot remove badly inserted area %x",nfo);
      }
    }
  }

  ksemSignal(pga->lock);

  return intleave(ok);
}




#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto error;} //#!error
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(pgAreaSet*,x) //#
pgAreaSet* //#!type
//! builds an area manager.
/*! We declare that the are [base .. limit] is used by memory class 'owner'.
 *  It will then be available to allocate smaller regions in this area.
 *
 *  The "base" and "limit" fields should be multiple of 4Mb so that we can 
 *  tag full page tables with the memory class owner.
 */
pgAreaSetCreate(dword base, dword limit, moClass* owner) 
{
  pgAreaSet *me=NULL;
  
  enter(DBMEM|DBALLOC,"pgAreaSet::pgAreaSet()");
  
  if (!(me=kalloc(KMEM_USER,sizeof(pgAreaSet))))
    errlog(KLOG_ERROR,KERR_NOMEM,"cannot create area object");

  me->base=base;
  me->limit=limit;

  me->lock=ksemNew(1);

  /**-- TODO --
   * we assume that there is a service that can retrieve a cell
   * allocator based on the size of the cells we wish.
   */
  me->alloc=cmReuseBySize(sizeof(pgAreaInfo));



 error:
  if (me->lock) ksem
  if (me) kfree(me);
}  

    
