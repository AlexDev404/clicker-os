#ifndef __PG_AREAS_H
#define __PG_AREAS_H

#include <koLib/setavl.h>
#include <koLib/cursor.h>
#include <koLib/share.h>
#include <mem/cellman.h>
#include <mem/moclass.h>





//! structure for an area controller.
/*! the AreaSet collects AreaInfos in order to know which one are free
 *  and which are used by a given object.
 * 
 *  access is controlled at the pgSpace object, which means as long as
 *  we're manipulating the pgAreas, page faults cannot be received.
 */
typedef struct pgAreaSet {
  kOwnedSem *lock; //!< access to the area set.
  avlTree *bySize; //!< a tree to sort regions by size
  avlTree *byAddr; //!< another tree to sort regions by base address
  cmObject *alloc; //!< cell manager to create new regions descriptors
} pgAreaSet;

//! a key for pgAreaSets:bySize
typedef struct pgAreaSKey {
  unsigned size; //!< the area's size
  unsigned best; //!< for 'search' keys, the best object found so far
  struct pgAreaInfo *uid; //!< the complete information
} pgAreaSKey;

//! a key for pgAreaSets:byAddr
typedef struct pgAreaAKey {
  vaddr_t base,limit;
  struct pgAreaInfo *uid; //!< the complete information
} pgAreaAKey;


struct pga_internal_sz {
  avlNode head;
  struct pgAreaSKey k;
};

struct pga_internal_ad {
  avlNode head;
  struct pgAreaAKey k;
};

/*! each area info is stored in 2 trees (one that sort areas by size
 *  and the other that sorts them by address range), for the purpose
 *  of efficient allocation/delocation algorithms. 
 *  Free regions should have a NULL obj field, and used regions should
 *  have a zero size, so that they're ignored by the search-for-free-area
 *  function.
 */
typedef struct pgAreaInfo {
  struct pga_internal_sz sz; //!< pointers & key for storing the area 'by size'.
  struct pga_internal_ad ad; //!< pointers for storing it 'by address'.
  moObject *owner;
} pgAreaInfo;


#ifdef __KERNEL_PG_AREAS_C
/* those macros are expected to provide the proper type checking for operations
 */


static inline
kStatus pgaSzInsert(struct pgAreaSet* set, struct pgAreaInfo* nfo)
{
  return avlAdd(set->bySize,&(nfo->sz),NULL);
}

static inline
kStatus pgaAdInsert(struct pgAreaSet *set, struct pgAreaInfo* nfo)
{
  return avlAdd(set->byAddr,&(nfo->ad),NULL);
}

static inline 
kStatus pgaSzRemove(struct pgAreaSet* set, struct pgAreaSKey *k)
{
  return (kStatus)avlDel(set->bySize,k);
}

static inline 
kStatus pgaAdRemove(struct pgAreaSet* set, struct pgAreaAKey *k)
{
  return (kStatus)avlDel(set->byAddr,k);
}

static inline
pgAreaInfo* pgaAdLookup(struct pgAreaSet *set, struct pgAreaAKey *k)
{
  struct pga_internal_ad *node=NULL;

  node=(struct pga_internal_ad*)avlFind(set->byAddr,k);
  return node?(pgAreaInfo*)node->k.uid:NULL;
}

#endif

#define pgaBase(x) (x->ad.k.base)
#define pgaLimit(x) (x->ad.k.limit)
#define pgaSize(x) (x->sz.k.size)

enum pgaAllocationMode {
  PGA_ALLOCMODE=1,
  PGA_BOTTOMUP=0, //!< default allocation mode
  PGA_TOPDOWN=1,  //!< if we want memory from upside
};

//! build up a new AreaSet.
/*! this should be part of the pgSpaceCreate() procedure
 */
pgAreaSet* pgAreaSetCreate();

//! add an area info into a set.
/*! the caller knows which memory should be used. We check it can be
 *  satisfied and allocate it.
 */
pgAreaInfo *pgaSetup(pgAreaSet* set, vaddr_t base, vaddr_t limit, moObject *owner);

//! allocate vaddr and add an area info into the set
/*! we're looking for an area of a given size that belongs to /old/ in order
 *  to give it to /new/.
 *  /old/ should either be NULL (unassigned space) or a 'pool'-like object.
 */
pgAreaInfo *pgaAlloc(pgAreaSet* set, dword size, moObject *old, moObject *new);


//! locate the area that covers a given address.
/*! this function should always return a valid AreaInfo (substituting
 *  NULL with a fake entry that will be owned by a moRoot instance).
 */
pgAreaInfo *pgaLookup(pgAreaSet* set, vaddr_t at);

kStatus pgaRelease(pgAreaSet *set, vaddr_t base, vaddr_t limit, 
		   moObject *owner, moObject *pool);

//! get a cursor on the 'per address' tree.
setcursor_object *pgaMap(pgAreaSet* set);

#define PGAK_FIND_BY_ID -1 //???


#endif
