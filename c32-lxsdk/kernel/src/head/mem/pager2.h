#ifndef __PAGER2_H
#define __PAGER2_H
/*****************************************************************
 ** WARNING: you should load PAGER-II module if you want to use **
 **   these services                                            **
 **-------------------------------------------------------------**
 ** modifiers:                                                  **
 ** __DONT_USE_CLUSTERS__ : avoid sys.paging:clusters interface **
 ** __DONT_USE_SPACES : avoid :space interface                  **
 ** __DONT_USE_FRAMEVIEWER__ : avoid :frameviewer interface     **
 *****************************************************************/
#ifndef __KDS_H
#include <sys/kds.h>
#endif


#include <koLib/list.h>
#include <koLib/share.h>
#include <mem/paging.h>

//! message for pageFrameViewer::map/unmap
/*! \sa pfvMap(), pfvUnmap() */
struct pgFVMsg {
  int nb;  //!< logical pages to get
  union {
    dword first; //!< physical pages are contiguous (nb=>1)
    koList *all; //!< physical pages are given explicitly (nb==0)
  } pages;
  dword logical; //!< logical block we got
};

//! pgcluster - new cluster(class) -> cluster / kill cluster(cluster)
struct pgCNMsg {
  struct pgCluster *cluster;
  struct moClass *_class;
};

//! pgCluster - get zone(cluster,size) -> base / free zone(cluster,base,size)
struct pgCGMsg {
  struct pgCluster *cluster;
  dword base;
  int size;
};

//! pgCluster - new Region(class,base,size) -> cluster
struct pgCRMsg {
  struct pgCluster *cluster;
  struct moClass *moClass;
  dword base;
  dword size;
};

//#ifdef __MODULE__
#ifndef __EINSTEIN_H
// macros de conversion d'adresse logique/absolue.
#ifdef __MODULE__
extern void *code32a;
#endif
static inline void *l2a(void *p)
{
  return p+(int)code32a;
}

static inline void *a2l(void *p)
{
  return (void *)((int)p - (int)code32a);
}
#endif // EINSTEIN.H
//#endif // MODULE

#ifndef __DONT_USE_SPACES__

enum pgSpaceCopyMode {
  PG_CLEANSPACE, //!< create a whole new space, nothing left but microkernel
  PG_CLONESPACE, //!< create a duplicata of the current space
  PG_CLONEENVSPACE, //!< create a clone of the current environment
  /*!< the process-specific area will be cleaned. */
};

typedef kStatus (processInitType)(struct kMsg*);

//! message structure for "sys.paging:spaces.new"
/*! \sa spaceCtor() */
struct pgSNMsg {
  enum pgSpaceCopyMode copyMode; //!< duplication mode for address space
  processInitType *init;         //!< routine to be run once the space is set
};

//! message structure for "sys.paging:spaces.kill"
/*! \sa spaceDtor
 *  this message is sent to the process Manager thread to make it
 *  go to an address space and destroy it.
 */
struct pgSKMsg {
  struct kProcess *process;
  procKillLastChanceFct *lastchance;
  kPid pid;
};

//! message for AddressSpaces::search()
struct pgASMsg {
  dword key; //!< the PDBR_COPY field
  struct pgSpace* descriptor; //!< the returned descriptor
};

extern kStatus (*pgDiscardTable)(union pgEntry*,struct pgTableNfo*);
extern kStatus (*pgCopyTable)(union pgEntry*,struct pgTableNfo*);
extern kStatus (*pgVirtualCopyTable)(union pgEntry*,struct pgTableNfo*);

#endif

#ifndef __PAGER2__

#ifndef __DONT_USE_CLUSTERS__

extern kdsClient *clusterClient;

static inline pgCluster* pgClusterNew(moClass *cls)
{
  struct pgCNMsg m={_class:cls};
  if (kdsInvoque(clusterClient,1,&m)==KDSE_OK) return m.cluster;
  else return NULL;
}

static inline void pgClusterKill(pgCluster *cl)
{
  struct pgCNMsg m={cluster:cl};
  kdsInvoque(clusterClient,2,&m);
}

static inline dword pgClusterGet(pgCluster *cl, int size)
{
  struct pgCGMsg m={cluster:cl,size:size};
  if (kdsInvoque(clusterClient,3,&m)==KDSE_OK) return m.base;
  else return 0;
}

static inline void pgClusterFree(pgCluster *cl, dword base, int size)
{
  struct pgCGMsg m={cluster:cl, base:base, size:size};
  kdsInvoque(clusterClient,4,&m);
}

static inline kStatus pgClusterRegion(pgCluster *cl, dword b, int s)
{
  struct pgCGMsg m={cluster:cl, base:b, size:s};
  return (kdsInvoque(clusterClient,5,&m)==KDSE_OK);
}

static inline kStatus pgClusterSetMode(pgCluster *cl, int mode)
{
  struct pgCGMsg m={cluster:cl, size:mode};
  return (kdsInvoque(clusterClient,6,&m)==KDSE_OK);
}
#endif // __DONT_USE_CLUSTER__

#ifndef __DONT_USE_FRAMEVIEWER__
  
//! Page table dedicated to viewing physical pages
extern pgTable FrameViewer;
//! Client used by both pgMap & pgUnmap.
/*! If one of those functions is used, we need the declaration
 *  client("sys.paging","frameViewer") frameViewerClient;
 */
extern struct kdsClient* frameViewerClient;

//! builds a temporary alias to a given page (or set of pages)
/*! \sa pfvMap
 */
static inline dword pgMap(int n, dword first)
{
  struct pgFVMsg m={nb:n, pages:{first:first}};
  if (kdsInvoque(frameViewerClient,1,&m)==KERR_OK)
    return m.logical;
  else return 0;
}

#define pgMapList(l) pgMap(0,(dword)l)

//! removes a temporary alias
/*! the alias begins at _logical_ address and is _n_ pages large.
 *  \sa pfvUnmap
 */
static inline void pgUnmap(int n,dword logical)
{
  struct pgFVMsg m={nb:n,logical:logical};
  kdsInvoque(frameViewerClient,2,&m);
}


#endif // __DONT_USE_FRAMEVIEWER__

#ifndef __DONT_USE_SPACES__

extern kdsClient *spaceClient;

static inline void spaceCtor(enum pgSpaceCopyMode md,processInitType *init)
{
  struct pgSNMsg m={copyMode:md, init:init};
  kdsInvoque(spaceClient,1,&m);
};

static inline pgSpace* spaceSearch(dword pdbr)
{
  struct pgASMsg m={key:pdbr};
  
  if (kdsInvoque(spaceClient,3,&m)==KDSE_OK) return m.descriptor;
  else return NULL;
}
#endif // __DONT_USE_SPACE__
#endif // ! __PAGER2__
#endif // __PAGER2_H
