#ifndef __API_PAGING_H
#define __API_PAGING_H
#ifdef __OBSOLETE__
/*******************************************************************
 ** Basic paging system API.
 ** All these services are guaranteed to be offered by microkernel
 **-----------------------------------------------------------------
 ** services.sys.paging {
 **   interface blocman {
 **      void pgCheck(void *pos);
 **      void pgGive(void *pos, mmPages_t size, mmAttribute attr);
 **      void pgTake(void *pos, mmPages_t size, mmAttribute attr);
 **   }
 **   interface table (pgTableClient) {
 **      kStatus pgFreeTable(pgSpace *s,int entry);
 **      int pgNewTable(pgSpace *s,moClass *clss);
 **      kStatus pgMapTable(pgSpace *s, int idx, pgTable *t);
 **      void pgUnmapTable(pgTable *p);
 **      void pgInitTable(int index);
 **   }
 **   interface zone (pgZoneClient) {
 **      dword pgGetZone(pgTable *tbl, int size);
 **      kStatus pgFreeZone(pgTable *tbl, word idx, int size);
 **      int pgBigZone(pgTable *tbl);
 **   }
 ** }
 ** NOTE : the "zone" interface is locked by the creation of a new
 **      table mapping (pgMapTable) and unlocked by pgUnmapTable,
 **      which allows for fast call (bypassing kdsInvoque) of the 
 **      "zone" methods ...
 **------------------------------------------------------------------
 ** Initial release : a long time ago
 ** Last change : pype@06.08.03: added this comment.
 *********************************************************************/

#include <sys/kds.h>
#include <mem/paging.h>
#include <mem/memmap.h>

#define PGBLOC_ATTRMASK 0xf
#define PGBLOC_SYSTEM 0x10


enum pgMethods {
  PG_NEWTABLE=1,PG_FREETABLE,PG_MAPTABLE,PG_UNMAPTABLE,PG_INITTABLE,
  PG_CHECK=1,PG_GIVE,PG_TAKE,PG_GETZONE,PG_FREEZONE,PG_BIGZONE,
  PG_CLUSTERNEW=1,PG_CLUSTERKILL,PG_CLUSTERGET,PG_CLUSTERFREE,
};



//----------------------------------------------------------
// "services.sys.paging:blocman"
//----------------------------------------------------------
extern kdsClient *pgZoneClient;

//! check that a page is present - make it present if needed.
/*! \see pgCheck
 */
typedef struct pgCheckMessage {
  //  void* pos; //!< position of the page to be tested.
  mmAddr_t pos; //!< position to be tested.
} pgCheckMessage;

typedef struct pgGiveMessage {
  //  void* pos;   //!< linear address of the first page to be given back
  mmAddr_t pos;
  mmPages_t size;    //!< how much pages are concerned
  mmAttribute attr;    //!< new page attributes
} pgGiveMessage;

typedef struct pgGiveMessage pgTakeMessage;

#ifndef __NO_METHODS_IMPORT__
static __inline__ 
void pgCheck(void *pos) {
  pgCheckMessage m={mm_abs2mm(pos)};
  pgZoneClient->methods[PG_CHECK](pgZoneClient->methods[0], &m);
}

static __inline__
void pgGive(void* pos, mmPages_t size, mmAttribute attr) {
  pgGiveMessage m={mm_abs2mm(pos),size,attr};
  pgZoneClient->methods[PG_GIVE](pgZoneClient->methods[0], &m);
}

static __inline__ 
void pgTake(void * pos,mmPages_t size, mmAttribute attr) {
  pgTakeMessage m={mm_abs2mm(pos),size,attr};
  pgZoneClient->methods[PG_TAKE](pgZoneClient->methods[0], &m);
}
#endif


//-------------------------------------------------------------------------
// Messages structures for "services.sys.paging:table"
//-------------------------------------------------------------------------
#ifndef __NO_SYS_PAGING_TABLE
//! paging - new table (space,class) -> index
typedef struct pgNTMsg {
  struct pgSpace *space;
  struct moClass *_class;
  int ret;
} pgNTMsg;

//! paging - free table (space,index)
typedef struct pgFTMsg {
  struct pgSpace *space;
  int entry;
  kStatus ok;
} pgFTMsg;

//! paging - map table (space,index,&target)
typedef struct pgMTMsg {
  struct pgSpace *space;
  int idx;
  struct pgTable *target;
  kStatus ok;
} pgMTMsg;

//---------------------------------------------------------------------
#endif

#ifndef __NO_SYS_PAGING_ZONE
//! paging - get zone (table, size) -> ret
typedef struct pgGZMsg {
  struct pgTable *table;
  int size;
  dword ret;
} pgGZMsg;

//! paging - big zone (table) -> ret
typedef struct pgBZMsg {
  struct pgTable *table;
  dword ret;
} pgBZMsg;

//! paging - free zone (table, idx, size)
typedef struct pgFZMsg {
  struct pgTable *table;
  word idx;
  int size;
} pgFZMsg;
#endif



extern kdsClient *pgTableClient;


#ifndef __CLUSTER_C
extern kdsClient *pgClusterClient;
#endif
#ifndef __NO_METHODS_IMPORT__
#ifndef __NO_SYS_PAGING_TABLE
static __inline__ kStatus pgFreeTable(pgSpace *s,int entry)
{
  pgFTMsg m={s,entry};
  if (kdsInvoque(pgTableClient,PG_FREETABLE,&m)==KDSE_OK)
    return m.ok;
}

static __inline__ int pgNewTable(pgSpace *s,moClass *clss)
{
  pgNTMsg m={s,clss};
  if (kdsInvoque(pgTableClient,PG_NEWTABLE,&m)==KDSE_OK)
    return m.ret;
}

static __inline__ kStatus pgMapTable(pgSpace *s, int idx, pgTable *t)
{
  pgMTMsg m={s,idx,t};
  if (kdsInvoque(pgTableClient,PG_MAPTABLE,&m)==KDSE_OK) {
    kdsLock(pgZoneClient);
    return m.ok;
  }
}

static __inline__ void pgUnmapTable(pgTable *p)
{
  kdsUnlock(pgZoneClient);
  kdsInvoque(pgTableClient,PG_UNMAPTABLE,p);
}

static __inline__ void pgInitTable(int index)
{
  kdsInvoque(pgTableClient,PG_INITTABLE,(void*)index);
}
#endif
#ifndef __NO_SYS_PAGING_ZONE
static __inline__ dword pgGetZone(pgTable *tbl, int size)
{
  pgGZMsg m={tbl,size};
  pgZoneClient->methods[PG_GETZONE](pgZoneClient->methods[0], &m);
  return m.ret;
}

static __inline__ kStatus pgFreeZone(pgTable *tbl, word idx, int size)
{
  pgFZMsg m={tbl,idx,size};
  return (pgZoneClient->methods[PG_FREEZONE](pgZoneClient->methods[0], &m)
	   ==KDSE_OK);
}

static __inline__ int pgBigZone(pgTable *tbl)
{ 
  pgBZMsg m={table:tbl};
  pgZoneClient->methods[PG_BIGZONE](pgZoneClient->methods[0], &m);
  return m.ret;
}
#endif
#endif
#else
#error "using obsolete API kernel/src/head/api/paging.h"
#endif // defined __OBSOLETE__
#endif // defined __API_PAGING_H
