/*****************************************************************
 ** Pager II : Cluster Extension                                **
 **-------------------------------------------------------------**
 ** The cluster service is used to group independant page tables**
 ** into a larger logical area. You still can't get a block lar-**
 ** -ger than 4Mo, but you can get several of them.             **
 ** The two "flavours" of clusters are:                         **
 ** - auto-expand (get new tables when memory lacks)            **
 ** - fiwed-region (only use a set of tables defined a priori)  **
 **-------------------------------------------------------------**
 ** NOTE that current extension does not fully support BOTTOM-UP**
 ** and TOP_DOWN allocations, even if it's possible to set the  **
 ** mode of operations already...                               **
 **-------------------------------------------------------------**
 ** Initial release : pype - 27.04.01 - moduled out of the kernel*
 ** Last Debug:                                                 **
 ** pype - 16.02.02 - errors in "undo" of pgClusterRegion       **
 *****************************************************************/
#define __CLUSTER_C
#define __MODULE__
#define __PAGER2__

//#define __DEBUG__

#include <sys/global.h>
#include <sys/kalloc.h>
#include <koLib/list.h>
#include <sys/error.h>
#include <usemod.h>
#include <mem/pager2.h>
#include <api/paging.h>

int _magnitude(register int size)
{
  int magn,w;
  sign("magnitude");
  anykey();
  for(magn=PG_4K,w=size-1;w>0;w=w>>1,magn++)sign(".");
  sign("%i\n",magn);
  return magn;
}

/*! \addtogroup modpager2
 * @{ 
 */

//----------------------------------------------------------------------------
//! performs the allocation in a table of a cluster
/*! In addition to the allocation itself, this function also deal with table
 *  locking/unlocking and changes the entry pointer of the cluster to advance
 *  in the available tables list.
 * \param c: cluster where the allocation occurs
 * \param e: selected table for allocation, MUST come from the cluster
 * \param size: amount of pages to be allocated
 *///-------------------------------------------------------------------------
static dword _allocInCluster(pgCluster *c, struct pgClusterEntry *e,int size)
{
  pgTable pt;
  dword zone=-1;
  enter(DBPAGING|DBMISC|DBALLOC,"pgCluster::alloc");
  if (pgMapTable(pgCurrSpace(),e->index,&pt)) {
    zone=pgGetZone(&pt,size);
    if (zone!=-1) {
      zone=(e->index<<22)|(zone<<12);
      e->big=pgBigZone(&pt);
    }
    pgUnmapTable(&pt);
  }
  c->first=e->next;
  return intleave(zone);
}


//--------------------------------------------------------------
//! allocates a bunch of pages from the lowest possible zone.
/*! Note that i absolutely not promise this is efficient. It
 *  simply is available !
 *  Note also that it does NOT support single pages: only zones.
 *///--dirty----------------------------------------------------
static dword _allocBottomUp(pgCluster *c, struct pgClusterEntry *e,int size)
{
  pgTable pt;
  dword zone=-1;
  enter(DBPAGING|DBMISC|DBALLOC,"pgCluster::alloc");
  if (pgMapTable(pgCurrSpace(),e->index,&pt)) {
    int i;
    int sz;

    sign("retreiving lowest zone");
    for(i=0;i<PG_TBL_ENTRIES;) {
      if (!pgIsFree(pt.datas[i])) i++;
      else if (pgZoneFlags(pt.datas[i])!=PG_HEAD) i++;
	else {
	  sz=pgZoneSize(pt.datas[i]);
	  if (sz>=size) break;
	  else i+=sz;
	}
      sign(".");
    }
    sign("ends on %i\n",i);

    if (i==PG_TBL_ENTRIES) return intleave(-1);

    if (pt.datas[i].h.classhead) {
      int replacer=pt.datas[i].h.next;
      int prev;
      sign("need to change class head pointer");
      if (replacer==i) replacer=pt.datas[i+1].x.bigger;

      sign("looking for previous class");
      for (prev=pt.free;prev!=PG_NIL && pt.datas[prev+1].x.bigger!=i;
	   prev=pt.datas[prev+1].x.bigger) sign(".");
      sign("found %i\n",prev);

      if (prev!=PG_NIL) {
	pt.datas[prev+1].x.bigger=replacer;
      } else {
	pt.free=replacer;
      }
      sign("class structure updated!\n");
    }

    if (pt.datas[i].h.next!=i) {
      int prev;
      int next=pt.datas[i].h.next;
      sign("need to change list pointers");
      for (prev=next;pt.datas[prev].h.next!=i;
		prev=pt.datas[prev].h.next) sign(".");
      sign("found\n");
      pt.datas[prev].h.next=next;
    }

    zone=i;
    sign("zone=%i, sz=%i, requested size = %i\n",zone,sz,size);
    anykey();
    for (i=zone;i<zone+sz;i++) pt.datas[i]=pgMkEntry(PG_ZERO,0,0);
    sign("pages marked.\n");
    anykey();
    if (sz>size) {
	sign("releasing excess (%i) from %i...\n",sz-size,zone+size);
	pgFreeZone(&pt,zone+size,sz-size);
    }
    if (zone!=-1) {
      zone=(e->index<<22)|(zone<<12);
      e->big=pgBigZone(&pt);
    }
    pgUnmapTable(&pt);
  }
  return intleave(zone);
}

//---------------------------------------------------------------------
//! Extracts a table from the pool and put it in the list.
/*! if PREV is not NULL, then expect prev is the entry before x in the
 *  pool list and re-link prev->next.
 *///------------------------------------------------------------------
static void _outOfPool(pgCluster *c,struct pgClusterEntry *x,
			struct pgClusterEntry *prev)
{
    enter(DBPAGING|DBMISC|DBALLOC,"pgCluster::outOfPool");

    if (prev) prev->next=x->next;
    else c->pool=x->next;

    x->next=(c->first)?c->first->next:x;
    x->big=PG_4M;
    if (c->first) c->first->next=x;
    else c->first=x;
    c->nbtables++;
    sign("now %i tables in the cluster.\n",c->nbtables);
/*    if (c->mode & PGCLUSTER_USERLEVEL) {
      pgCurrSpace()->directory[x->index].ia.avl|=;
      sign("page table set in user mode");
    }*/
    leave();
}

//-------------------------------------------------------------------------
//! Gives a memory region to a cluster.
/*! The region is fixed by "base" (absolute address) and "size" params.
 *  we allocate the smallest region multiple of 4MO that covers the
 *  requested zone.
 * WARNING. A base of -1 is reserved for further extension (auto-selection)
 *///----------------------------------------------------------------------
kStatus pgClusterRegion(pgCluster* me,dword base, dword size)
{
  pgSpace *s=pgCurrSpace();
  int start=base>>22;
  int end=base+size-1;
  int i;
  struct pgClusterEntry *allocated=NULL;
  enter(DBPAGING|DBMISC|DBALLOC,"pgCluster::pgCluster(REGION)");

  if(me->mode==PGC_FIXEDREGION) return intleave(FAIL);
  end=(end>>22)+1;
  log(KLOG_LOG,0,"cluster request: [%x .. %x], alloc: [%x .. %x]\n",
       base,base+size,start<<22,(end<<22)-1);
  sign("cluster request: [%x .. %x], alloc: [%x .. %x]\n",
       base,base+size,start<<22,(end<<22)-1);
  sign("checking");
  anykey();
  for (i=start;i<end;i++) {
    sign("(%i)",i);
    anykey();
    if (!pgIsFree(s->directory[i])) goto fail;
    s->directory[i].h.flags=PG_ZERO;
    s->infos[i].moClass=me->_class;
    allocated=(struct pgClusterEntry*)lCons(NULL,(koList*)allocated);
    allocated->index=i;allocated->big=0;
    sign(".");
  }
  sign("okay!");
  me->mode=PGC_FIXEDREGION;
  me->pool=allocated;
  return intleave(SUCCESS);
 fail:
  sign("failed.\nundo");
  i--; // we don't want to free the page that was not free before !
  for (;i>=start;i--) {
    sign("(%i)");
    anykey();
    s->directory[i].h.flags=PG_FREE;
  }
  lDiscard((koList*)allocated);
  return intleave(FAIL);
}

//------------------------------------------------------------------------
//! builds a new cluster for a memory object class.
/*! ATTENTION: the cluster is initially empty (no page table attributed)
 *  and is in "auto-expand" mode. 
 *  \param class: the memory object class which will be affected to tables
 *///---------------------------------------------------------------------
pgCluster *pgClusterNew(moClass *class)
{
  pgCluster *me;
  enter(DBPAGING|DBMISC,"pgCluster::pgCluster");
  if (me=(pgCluster*)kalloc(KMEM_USER,sizeof(pgCluster))) {
    me->mode=PGC_AUTOEXPAND;
    me->_class=class;
    me->first=NULL;
    me->nbtables=0;
  } else log(KLOG_ERROR,KERR_NOMEM,"cannot create a table cluster!");
  leave();
  return me;
}

void pgClusterKill(pgCluster *me)
{
  struct pgClusterEntry *e;
  pgSpace *space=pgCurrSpace();
  enter(DBPAGING|DBMISC,"pgCluster::~pgCluster");
  sign("releasing tables");
  for (e=me->first;me->nbtables;me->nbtables--,e=e->next) {
    pgFreeTable(space,e->index);
    sign("(%x)",e->index);
    if (e->next==me->first) e->next=NULL;
  }
  sign("done\n");
  if (me->first) {
    sign("discarding list...");
    lDiscard((koList *)me->first);
  }
  sign("done\n");
  kfree(me);
  leave();
}

//! Allocates memory in a cluster with bottom/up strategy
dword pgClusterBottomGet(pgCluster *c, int size)
{
  struct pgClusterEntry dumb={index:65535};
  struct pgClusterEntry *min=&dumb,*minprev=NULL;
  struct pgClusterEntry *x=NULL,*prev=NULL;
  int pool; // the table comes from the pool ?

  enter(DBPAGING,"pgCluster::get(bottom)");

//---[1]
  sign("locating lowest available page table...\n");

  sign("looking the used list");
  for (x=c->first;x;x=(x->next==c->first)?NULL:x->next) {
	if (x->index < min->index) min=x;
	sign(".");
  }
  sign("done\nnow looking the pool");
  for (x=c->pool;x;prev=x,x=x->next) {
	if (x->index < min->index) {
		min=x;
		minprev=prev;
		pool=1;
	}
	sign(".");
  }
  sign("done\n");

  if (!min) errsign(KERR_NOMEM,"unexpected empty cluster");
  if(pool) {
	sign("extracting table %i out of the pool\n",min->index);
	_outOfPool(c,min,minprev);
  }
  sign("minimum table found @ index %i",min->index);

//---[2]
  return intleave(_allocBottomUp(c,min,size));
}


#define PGC_ALLOCMODE (PGC_FIXEDREGION|PGCLUSTER_PREFS)

//--------------------------------------------------------------------
//! allocates a zone in a cluster of pagetables
/*! The cluster is made of a set of tables grouped in a cirular list
 *
 *  \return: absolute address of the first allocated page (low bits =0)
 *  or -1 if we can't find such a zone
 *  \param size: the amount of pages to be allocated
 *///-----------------------------------------------------------------
dword pgClusterGet(pgCluster *c,int size)
{
  struct pgClusterEntry* x; // access pointer
  int req; // magnitude required
  int ret=0;
  enter(DBPAGING|DBALLOC,"pgCluster::get");

  if (size>(0x00400000>>12)) {
    seterrno(KERR_PARAM);
    return intleave(-1);
  } else {
    req=_magnitude(size);
  }

  if ((c->mode & PGC_FIXEDREGION) &&
      ((c->mode & PGCLUSTER_PREFS) == PGCLUSTER_BOTTOM))
    return intleave(pgClusterBottomGet(c,size));

  sign("looking for a bigmatch");
  for (x=c->first;x;x=(x->next==c->first)?NULL:x->next)
    if (x->big>req) return intleave(_allocInCluster(c,x,size));
    else sign(".");
  sign("not found.\n");

  sign("looking for a match");
  for (x=c->first;x;x=(x->next==c->first)?NULL:x->next)
    if (x->big==req && (ret=_allocInCluster(c,x,size)))
      return intleave(ret);
    else sign(".");
  if (c->mode==PGC_AUTOEXPAND) {
    sign("not found.\ncreating a new table in cluster (klCP=%x)...",
	 kolistCellProvider);
    if ((x=(struct pgClusterEntry*)lCons(NULL,NULL))) {
      int i;
      sign("allocating the new table to cell %x...",x);
      i=pgNewTable(pgCurrSpace(),c->_class);
      sign("got %i\n",i);
      if (i!=-1) x->index=i;
      else {
	sign("failed, discarding cell...");
	lDiscard((koList *)x);
	x=NULL;
	sign("done\n");
      }
    }
    sign("failed!");
  } else { /* mode == PGC_FIXEDREGION */
    sign("not found.\n");
    if (x=c->pool) {
      sign("including a new table from pool...");
    } else x=NULL;
  }
  if (x) {
    sign("finally found a table.\n");
    _outOfPool(c,x,NULL);
    return intleave(_allocInCluster(c,x,size));
  } else sign("sorry, no table");
  return intleave(-1);
}

static _removeTableFromCluster(pgCluster *c,struct pgClusterEntry *e)
{
  struct pgClusterEntry *prev=NULL;
  enter(DBPAGING|DBALLOC|DBMISC,"pgCluster::removeTableFromCluster");
  for (prev=c->first;prev && prev->next!=e;prev=prev->next) {
    if (prev!=e) {
      sign("unlinking %x | %x | %x\n",prev,e,e->next);
      prev->next=e->next;
      pgFreeTable(pgCurrSpace(),e->index);
      c->nbtables--;
      if (c->first==e) c->first=e->next;
      e->next=NULL;
      sign("releasing memory");
      lDiscard((koList *)e);
    }
  }
  leave();
}


void pgClusterFree(pgCluster *c, dword base, int size)
{
  int table, page;
  struct pgClusterEntry *x;
  pgTable pt;

  enter(DBPAGING|DBALLOC,"pgCluster::free");
  table=base>>22;
  page=(base>>12)&0x3ff;
  sign("retrieving table %x in cluster",table);
  for (x=c->first;x;x=(x->next==c->first)?NULL:x->next)
    if (x->index==table && pgMapTable(pgCurrSpace(),table,&pt)) {
      sign("freeing [%x..%x[\n",page,page+size);
      pgFreeZone(&pt,page,size);
      if ((x->big=pgBigZone(&pt))==PG_4M && 
	  c->mode==PGC_AUTOEXPAND && (c->nbtables>1)) {
	sign("going to remove table %x from cluster %x...\n",table,c);
	_removeTableFromCluster(c,x);
	log(KLOG_LOG,0,"table %x removed from cluster %x",x->index,c);
      }
      sign("new biggest zone = %x",x->big);
      pgUnmapTable(&pt);
      anykey();
      break;
    } else sign(".");
  leave();
}

//---------------------------------------------------------------------------
//! changes cluster mode.
/*! note that changing mode must come/go to NORMAL. cross changes might block
 *  acces until mode is reset to NORMAL or return FAIL.
 *  Changing mode of an auto-expand cluster is meaningless and will always
 *  return FAIL.
 *///------------------------------------------------------------------------
kStatus pgClusterSetMode(pgCluster *c, enum pgClusterMode mode)
{
  enter(DBPAGING|DBMISC,"pgCluster::setMode");
  sign("trying to change the mode...\n");
  c->mode|=(mode & PGCLUSTER_USERLEVEL);
  if (c->mode & PGC_FIXEDREGION) {
    if (mode!=PGCLUSTER_NORMAL && (c->mode&PGCLUSTER_PREFS)!=PGCLUSTER_NORMAL)
      return intleave(FAIL);
    c->mode=PGC_FIXEDREGION|mode;
    sign("cluster mode is now %i",c->mode);
  }
  return intleave(SUCCESS);
}
    
/*! @} */
