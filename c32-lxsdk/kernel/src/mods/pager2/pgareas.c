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

typedef struct pgArea {
  dword base;
  dword limit;
  avlTree *bySize;
  avlTree *byAddr;
  kSemaphore *lock;
  cmControl *alloc;
  moClass *owner;
} pgAreaKey;

#define pgakBase(key) (key).k[0]
#define pgakLimit(key) (key).k[1]
#define pgakSize(key) (key).k[0]
#define pgakBest(key) (key).k[1]
#define PGAK_FIND_BY_ID -1

typedef struct pgAreaKey {
  dword k[2]; 
  pgAreaInfo *uid;
} pgAreaKey;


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


/*! - if key1.best == FIND_BY_ID, locate the zone that has key1.size and key1.id
 *  - otherwise, locate the best zone and store its identifier in 'k1.uid'.
 *  WARNING: this comparer modifies KEY1 and should be used with care.
 *    however, only the "best" field will be altered (which should make no
 *    problems with stored keys.)
 */
int pgaCompareBySize(void *key1, void *key2)
{
  pgAreaKey *k1=key1, *k2=key2;
  
  if (pgakBest(*k1)==PGAK_FIND_BY_ID) {
    if (pgakSize(*k1)!=pgakSize(*k2)) 
      return (int)pgakSize(*k1)-(int)pgakSize(*k2);
    else return ((int)k1->uid) - ((int)k2->uid);
  } else {
    if (pgakSize(*k1)<pgakSize(*k2)) return 1;
    else {
      pgakBest(*k1)=(int)k2->id;
    }
  }
}


int pgaCompareByAddr(void *key1, void *key2)
{
  pgAreaKey *k1=key1, *k2=key2;
  
  if ((int)k1->uid) { // find by ID
    int l1=pgakBase(*k1), l2=pgakBase(*k2), h1=pgakLimit(*k1), h2=pgakLimit(*k2);
    if (l1==l2 && h1==h2) return ((int)k1->uid) - ((int)k2->uid);
  } else {
    if (h1<l2) return -1;
    if (h2<l1) return 1;
    return 0;
  }
}



#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto error;} //#!error
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(pgArea*,x) //#
pgArea* //#!type
pgAreaCreate(dword base, dword limit, moClass* owner) 
{
  pgArea me=NULL;
  
  enter(DBMEM|DBALLOC,"pgArea::pgArea()");
  
  if (!(me=kalloc(KMEM_USER,sizeof(pgArea))))
    errlog(KLOG_ERROR,KERR_NOMEM,"cannot create area object");

  me->base=base;
  me->limit=limit;

  me->lock=ksemNew(1);
  me->alloc=cmReuseBySize(sizeof(pgAreaInfo));



 error:
  if (me) kfree(me);
}  

    
