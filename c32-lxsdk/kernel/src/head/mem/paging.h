#ifndef __PAGING_H
#define __PAGING_H
/**********************************************************************
 ** Part of the paging system definition that should be generic      **
 **------------------------------------------------------------------**
 ** Defines the structures used to represent an address space, a map **
 ** -ped page table, to create clusters, etc.                        **
 **------------------------------------------------------------------**
 ** Initial release : pype - 4.3.1                                   **
 ** Last change:                                                     **
 ** pype - 1.10.3 : pgSpace.lock for consistent table allocation.    **
 ** pype - 18.11.3: new paging system.                               **
 ********************************************************************/

#ifndef __IA32__
#error "unable to use Paging in this architecture"
#else
#include <x86/paging.h>
#endif

#include <mem/memobj.h>
#include <glocals.h>
#include <sys/thread.h>
#include <koLib/avlnode.h>


typedef struct pgSpace pgSpace;
//! force "copy on write" mode for a page
#define PG_MIRROR PG_AVL0

//! auxiliary information held about page tables
/*! \deprecated */
typedef struct pgTableNfo {
  moClass *moClass; //!< memory class that owns the table
  ushort free;      //!< entry point for free zone linked-lists
  ushort single;    //!< entry point to single free pages list
} pgTableNfo;
  
//! work-copy of a page table (returned by pgMapTable).
/*! deprectated */
typedef struct pgTable {
  pgSpace *space; //!< corresponding address space
  ushort idx;     //!< page directory index for that table
  ushort free;    //!< entry point for free zone linked-lists
  ushort single;  //!< entry point to single free pages list
  pgEntry *datas; //!< mapping of the page table's datas
} pgTable;
  

//! informations about an address space.
/*! the current space is a glocal that can be obtained with pgCurrSpace macro.
 */
struct pgSpace {
  struct avlNode pointers;
  ulong pdbr_copy;  //!< copy of Page Directory Base Register
  /*! used for identification purposes, but also useful when trying to access
   *  a process's address space from another process.
   */
  kSemaphore *lock;   //!< just to make sure allocation is consistent.
   /*!< the pgSpace.lock must be acquired before modifying the directory or
    *   creating new virtual regions.
    */

  pgEntry *directory; //!< just for convenience ... 
  /*!< or in case of a unusual space structure. 
   */

  struct kProcess *owner; //!< which process is responsible for this address spce.
  struct avl_object *moClasses; //!< all the classes of this space ?
  struct pgAreaSet *areas; //!< lists virtual regions.
};


//! returns the pointer to the current pgSpace instance
/*! it just relies on what has been stored in the sysGlocals pointer
 */
static __inline__ pgSpace *pgCurrSpace()
{
  sysGlocals *sg=getSysGlocals();
  return sg->space;
}

//! move to a new address space.
/*! the PDBR register is loaded with the copy in news->pdbr
 *  and the sysGlocals pointer is modified so that future call
 *  to pgCurrSpace() return news. The old value is lost.
 *
 *  note that this is not a part of the 'normal' task switch:
 *  it is used by weird threads that move accross address spaces.
 */
static __inline__ void pgSwitchSpace(pgSpace* news)
{
  sysGlocals *sg=getSysGlocals();
  sg->space=news;
  pgSetDirectoryAddress(news->pdbr_copy);
  sg->thread->ptrTss->cr3=news->pdbr_copy;
}

// potentially obsolete.
static __inline__ 
void pgCopyZone(pgTable *dst, int didx, pgTable *src, int sidx, int nb)
{
  memcpy(&(dst->datas[didx]),&(src->datas[sidx]),nb*sizeof(pgEntry));
}

typedef struct pgSwapNfo {
  word from,to;
  dword inmask,inflags,outmask,outflags;
} pgSwapNfo;


static __inline__
void pgSwapFlags(pgTable *tbl, pgSwapNfo *nfo)
{
  int i;
  for (i=nfo->from;i<nfo->to;i++) {
    if ((tbl->datas[i].raw & nfo->inmask)==nfo->inflags)
      tbl->datas[i].raw=(tbl->datas[i].raw & nfo->outmask) | nfo->outflags;
  }
}


#ifdef __OBSOLETE_MO__
static __inline__
struct moClass* pgGetMoClass(dword x)
{
  pgSpace *s=pgCurrSpace();
  return s->infos[x>>22].moClass;
}

static __inline__ moClass* moWhichClass(moObject *me)
{
  return pgGetMoClass((dword)me->base);
}
#endif

#ifdef __USES_CLUSTERS__
//! cluster compound
struct pgClusterEntry {
  struct pgClusterEntry *next; //!< next compound in circular-linked-list
  word index;  //!< table index in directory
  word big;   //!< biggest zone in this table
};

enum pgClusterMode{
  PGC_AUTOEXPAND=0, //!< cluster will allocate new tables if needed
  PGC_FIXEDREGION=1,//!< cluster is given a fixed set of tables
  PGCLUSTER_PREFS=6,  //!< defines caller's allocations preferences
  PGCLUSTER_NORMAL=0, //!< legacy cluster allocation
  PGCLUSTER_BOTTOM=2, //!< bottom-up allocation (NYS)
  PGCLUSTER_TOP=4, //!< top-down allocation (NYS)
  PGCLUSTER_USERLEVEL=16, //!< force user-accessible region
};
//! Manager for page tables sets
/*! A cluster groups many page tables, occasionnally scattered, in a single
 *  logical entity which can be used for virtual memory allocation/dellocation
 *  There are two work-mode for a cluster
 *  - mode "auto-expand" : the cluster gets a new table when he runs out of
 *    memory to grant a request.
 *  - mode "fixed region": available addresses are definitively set up 
 *    at cluster creation.
 */
typedef struct pgCluster {
  enum pgClusterMode mode;  //!< cluster working mode
  struct pgClusterEntry *first; //!< used tables list
  struct pgClusterEntry *pool;  //!< future-use tables list
  struct moClass *_class; //!< host memory class
  int nbtables; //!< amount of tables in used list
} pgCluster;
#endif

typedef kStatus (pgExtraHandlerType)(struct moClass*, pgEntry *,void*);
typedef void (pgReleaseFrameType)(dword);
typedef dword (pgGetFrameType)();
extern pgExtraHandlerType *pgExtrahandler;

#endif
