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

#include <sys/global.h>
#include <koLib/setavl.h>
#include <koLib/share.h>
#include <mem/cellman.h>
#include <mem/moclass.h>
#include <mem/pgareas.h>


//! search function for 'bysize' tree.
/*! keys in the 'by size' tree are first sorted by owner, then by size
 *  and finally by UID.
 *  locate the best zone and store its identifier in 'k1.uid' and 
 *    its size in 'k1.best'.
 *
 *  WARNING: this comparer modifies KEY1 and should be used with care.
 */
int pgaBestFitBySize(void *searched_key, void *found_key)
{
  pgAreaSKey *k1=searched_key, *k2=found_key;

  if (k1->uid->owner != k2->uid->owner)
    return (int)k1->uid->owner - (int)k2->uid->owner;
  
  if (k1->size < k2->size) 
    return AVL_SEARCH_BIGGER; 
  else {
    if (k2->size < k1->best) {
      k1->best=k2->size;
      k1->uid =k2->uid;
    } else return 0;
}

//! search function for 'bysize' tree.
/*! - if key1.best == FIND_BY_ID(-1), locate the zone that has key1.size and 
 *    key1.id
 */
int pgaLocateSizeUID(void *key1, void *key2)
{
  pgAreaSKey *k1=key1, *k2=key2;
  
  if (k1->size!=k2->size) 
    return (k1->size > k2->size)?1:-1;
  else return ((int)k1->uid - (int) k2->uid);
}




int pgaCompareByAddr(void *key1, void *key2)
{
  pgAreaKey *k1=key1, *k2=key2;
  vaddr_t l1=k1->base, l2=k2->base, h1=k1->limit, h2=k2->limit;
  
  if ((int)k1->uid) { // find by ID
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
    errlog(KLOG_ERROR,KERR_PARAM,"missing argument (pga=%x, nfo=%x)", pga,nfo);

  if (pgaBase(nfo)>pga->limit || pgaLimit(nfo)<pga->base)
    errlog(KLOG_ERROR,KERR_PARAM,
	   "attempt to insert invalid [%x..%x] in area %s [%x..%x]",
	   pgaBase(nfo), pgaLimit(nfo), pga->pname, pga->base, pga->limit);
  
  if (nfo->ad.k.uid!=nfo || nfo->sz.k.uid!=nfo) 
    errlog(KLOG_ERROR,KERR_PARAM,
	   "malformed area links (nfo@%x, ad->%x, sz->%x)",
	   nfo,nfo->ad.k.uid,nfo->sz.k.uid);

  sign("inserting [%x..%x] into %s [%x..%x]\n",
       pgaBase(nfo), pgaLimit(nfo), pga->pname, pga->base, pga->limit);
  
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
