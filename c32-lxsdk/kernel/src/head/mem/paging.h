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
 *********************************************************************/

#ifndef __IA32__
#error "unable to use Paging in this architecture"
#else
#include <x86/paging.h>
#endif
#include <mem/memobj.h>
#include <glocals.h>
#include <sys/thread.h>
#ifndef __SINGLE_SPACE__
#include <koLib/avlnode.h>
#endif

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
  kSemaphore *lock;   //!< just to make sure allocation is consistent.
   /*!< the pgSpace.lock must be acquired before modifying the directory or
    *   creating new virtual regions.
    * */
  struct avl_object *moClasses; //!< all the classes of this space ?   
#fidef __OBSOLOTE__
   pgEntry *directory; //!< a logical mapping of Page Directory
  /*!< the page directory should not be modified without first 
   *   acquiring the lock for that address space.
   */
  pgEntry *FirstTable; //!< a logical mapping of lowest 4 Mo
  pgEntry *LastTable; //!< a logical mapping of highest 4 Mo
  ushort nextFree;    //!< index of the next potentially free PDE.
  ushort ltNextFree;  //!< index of the next potentially free PTE of LastTable.
  pgTableNfo *infos;  //!< informations sur chaque table.
#endif
#ifndef __NO_PGSPACE_LOCK__

#endif

};

typedef struct pgSwapNfo {
  word from,to;
  dword inmask,inflags,outmask,outflags;
} pgSwapNfo;

#ifndef __MODULE__
#ifndef __API_PAGING_H
kStatus pgFreeTable(pgSpace *s,int entry);
int pgNewTable(pgSpace *s,moClass *clss);
kStatus pgMapTable(pgSpace *s, int idx, pgTable *t);
void pgUnmapTable(pgTable *p);
dword pgGetZone(pgTable* tbl, int size);
kStatus pgFreeZone(pgTable *tbl, dword idx, int size);
#endif
#endif

static __inline__ pgSpace *pgCurrSpace()
{
  sysGlocals *sg=getSysGlocals();
  return sg->space;
}

static __inline__ void pgSwitchSpace(pgSpace* news)
{
  sysGlocals *sg=getSysGlocals();
  sg->space=news;
  pgSetDirectoryAddress(news->pdbr_copy);
  sg->thread->ptrTss->cr3=news->pdbr_copy;
}


static __inline__ 
void pgCopyZone(pgTable *dst, int didx, pgTable *src, int sidx, int nb)
{
  memcpy(&(dst->datas[didx]),&(src->datas[sidx]),nb*sizeof(pgEntry));
}

static __inline__
void pgSwapFlags(pgTable *tbl, pgSwapNfo *nfo)
{
  int i;
  for (i=nfo->from;i<nfo->to;i++) {
    if ((tbl->datas[i].raw & nfo->inmask)==nfo->inflags)
      tbl->datas[i].raw=(tbl->datas[i].raw & nfo->outmask) | nfo->outflags;
  }
}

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


typedef kStatus (pgExtraHandlerType)(struct moClass*, pgEntry *,void*);
typedef void (pgReleaseFrameType)(dword);
typedef dword (pgGetFrameType)();
extern pgExtraHandlerType *pgExtrahandler;

#endif
