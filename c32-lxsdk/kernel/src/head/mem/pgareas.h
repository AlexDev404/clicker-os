#ifndef __PG_AREAS_H
#define __PG_AREAS_H

#include <koLib/setavl.h>
#include <koLib/share.h>
#include <mem/cellman.h>
#include <mem/memobj.h>


//! structure for an area controller.
/*! the AreaSet collects AreaInfos in order to know which one are free
 *  and which are used by a given object.
 * 
 *  access is controlled at the pgSpace object, which means as long as
 *  we're manipulating the pgAreas, page faults cannot be received.
 */
typedef struct pgAreaSet {
  kSemaphore *lock; //!< access to the area set.
  avlTree *bySize; //!< a tree to sort regions by size
  avlTree *byAddr; //!< another tree to sort regions by base address
  cmControl *alloc; //!< cell manager to create new regions descriptors
} pgAreaSet;

//! a key for pgAreaSets:bySize
typedef struct pgAreaSKey {
  unsigned size; //!< the area's size
  unsigned best; //!< for 'search' keys, the best object found so far
  struct pgAreaInfo *uid; //!< the complete information
} pgAreaKey;

//! a key for pgAreaSets:byAddr
typedef struct pgAreaAKey {
  vaddr_t base,limit;
  struct pgAreaInfo *uid; //!< the complete information
} pgAreaKey;


/*! each area info is stored in 2 trees (one that sort areas by size
 *  and the other that sorts them by address range), for the purpose
 *  of efficient allocation/delocation algorithms. 
 *  Free regions should have a NULL obj field, and used regions should
 *  have a zero size, so that they're ignored by the search-for-free-area
 *  function.
 */
typedef struct pgAreaInfo {
  struct {
    avlNode head;
    struct pgAreaSKey k;
  } sz; //!< pointers for storing the area 'by size'.
  struct {
    avlNode head;
    struct pgAreaAKey k;
  } ad; //!< pointers for storing it 'by address'.
  moObject *owner;
} pgAreaInfo;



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

//! get a cursor on the 'per address' tree.
setcursor_object *pgaMap(pgaAreaSet* set);


static inline vaddr_t pgakBase(pgAreaKey *key) {return key->k[0];}
static inline vaddr_t pgakLimit(pgAreaKey *key) {return key->k[1];}
static inline dword pgakSize(pgAreaKey *key) {return key->k[0];}
static inline dword pgakBest(pgAreaKey *key) {return key->k[1];}
#define PGAK_FIND_BY_ID -1

#define __field(name, access) \
static inline dword pga##name(pgAreaInfo *nfo) {return nfo->access;}\
static inline void pgaSet##name(pgAreaInfo *nfo, dword v) {nfo->access=v;}

__field(Base,ad.k.k[0])
__field(Limit,ad.k.k[1])
__field(Size,sz.k.k[0])
__field(Best,sz.k.k[1])

#undef __field(name, access)
#endif
