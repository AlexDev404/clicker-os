/***************************************************************
 ** Pager v1.0 -- helper                                      **
 **-----------------------------------------------------------**
 ** included by kernel/mem/paging.c                           **
 ** base functions for list manipulations, page inits ...     **
 **-----------------------------------------------------------**
 ** last debug: freeZone - 09.04.01 : "size" was written in   **
 **                a "head" structure rather than in the "xtra**
 ***************************************************************/

#include <sys/error.h>

//static
pgEntry* _mapTable(register int idx)
{
  return (pgEntry*)a2l((void*)(0xFF800000+((idx)<<12)));
}

int _magnitude(register int size)
{
  int magn,w;
  sign("magnitude");
  anykey();
  for(magn=PG_4K,w=size-1;w>0;w=w>>1,magn++)sign(".");
  sign("%i\n",magn);
  return magn;
}
//------------------------------------------------------------------------
//! Allocates some memory for a system table.
/*! If the kernel has a component that provides true aligned memory, we 
 *  directly call kealloc. Else, we use the ALIGNED service and we correct
 *  the address if needed.
 *///---------------------------------------------------------------------

#ifdef __PG_USES_TRUEALN
#define _newTbl() (pgEntry*)kealloc(KMEM_KERNEL|KMEM_TRUEALN,PG_SIZE,PG_SIZE)
#else
static
pgEntry* _newTbl() {
  void *x;
  enter(DBPAGING|DBMISC,"paging::newTbl");
  anykey();

  x=(void*)kealloc(KMEM_KERNEL|KMEM_ALIGNED,PG_SIZE,PG_SIZE);
  if (!x) return xleave(void*,x);
  if (((dword)l2a(x) & (PG_SIZE-1))==sizeof(kmemBlocHeader)) {
    sign("Got a non-aligned bloc.");
    x=(void*)a2l((void*)((dword)l2a(x)&(~(PG_SIZE-1))));
    if ((dword)l2a(x) & (PG_SIZE-1))
      error ("impossible to realign the block correctly :(");
  }
  sign("got %x",x);
  return xleave(pgEntry*,x);
}
#endif

//---------------------------------------------------------------------------
//! initializes a page table so that it holds a single free zone of max size
/*! \param mapped: logical mapping of the table
 *  Reset the hardware translation buffers (TLB) for this table.
 *///------------------------------------------------------------------------
 //static
_init_table(pgEntry* mapped)
{
  int i;
  pgEntry body=pgMkEntry(PG_FREE,0,0);
  enter(DBPAGING|DBALLOC|DBSUB,"paging::_init_table");
  sign("mapped address: %x\n",mapped);
  anykey();
  pgFlushOneTlb(mapped);
  anykey();
  mapped[0]=(pgEntry){h:{PG_FREE|PG_HEAD,0,0,_magnitude(PG_TBL_ENTRIES),1}};
  mapped[1]=(pgEntry){x:{PG_FREE,PG_TBL_ENTRIES,0x7ff}};
  sign("zone header written\n");
  anykey();
  for(i=2;i<PG_TBL_ENTRIES-1;i++) {
    mapped[i]=body;
  }
  sign("main written\n");
  anykey();
  mapped[PG_TBL_ENTRIES-1]=(pgEntry){t:{PG_FREE|PG_TAIL,0,1}};
  sign("all done\n");
  leave();
}


//--------------------------------------------------------------------------
//! Selects a class to allocate a zone
/*! \param size: exact size (in pages) for the zone to be allocated or 0
 *  if we just want to find the magn class.
 *///-----------------------------------------------------------------------
static
int _choose_class(register pgTable *tbl,int magn, pgEntry **prev, int size)
{
  int t; // lookup index
  int w;
  enter(DBPAGING|DBALLOC|DBSUB,"paging::choose_class");

  sign("looking in table %x for a sufficient class (size=%i)\n",tbl,size);
  anykey();

  for(t=tbl->free;t!=PG_NIL && tbl->datas[t].h.magn<magn;
      t=extra(tbl->datas[t]).bigger) {
    sign("%4i:(magn=%i flags=%1x)\n",t,tbl->datas[t].h.magn,
	 tbl->datas[t].h.flags);
    *prev=&(tbl->datas[t]);
  }
  sign("seek loop ended, t=%4i\n",t);
  if (t==PG_NIL || (!size && tbl->datas[t].h.magn!=magn)) return intleave(-1);
  sign("selected: %4i:(magn=%i flags=%1x)\n",
	t,tbl->datas[t].h.magn);
  anykey();

  /* if no size is given, we just pick the first class with sufficient magn.*/
  if(size && tbl->datas[t].h.magn==magn) {
    sign("checking if 'better' class available... ");
    if (extra(tbl->datas[t]).bigger!=PG_NIL) {
      *prev=&(tbl->datas[t]);
      t=extra(tbl->datas[t]).bigger;
      sign("found\n");
    } else {
      sign("nope\nlooking for a 'good' zone in matching class...\n");
      for (w=t;w!=t && extra(tbl->datas[w]).size<size;
	   w=tbl->datas[w].h.next)
	sign("%4i: (size=%x flags=%1x)\n",w,extra(tbl->datas[w]).size,
	     tbl->datas[w].h.flags);
      if (extra(tbl->datas[w]).size<size) return intleave(-1);
    }
  } else sign("already in a 'better' class.\n");
  return intleave(t);
}


//-----------------------------------------------------------------------
//! adds the entry _e_ in the free zones list of a page table
/*! standalone free pages are managed as a circular list pointed by
 *  pgTable->single. a PG_NIL value for that field means the list is empty
 *///--------------------------------------------------------------------
static void _insert_single(pgTable *t, pgEntry *e)
{
  word i=e-t->datas;
  enter(DBPAGING|DBALLOC|DBMISC,"paging::single insert in list");
  if (t->single==PG_NIL) {
    sign("creating singlepages list\n");
    e->h.next=i;e->h.prev=i;
  } else {
    pgEntry *f=&(t->datas[t->single]);
    sign("inserting in singlepages list\n");
    e->h.next=t->single;
    e->h.prev=f->h.prev;
    t->datas[f->h.prev].h.next=i;
    f->h.prev=i;
  }
  t->single=i;
  leave();
}

static pgEntry *_unlink_single(pgTable *t,pgEntry *e)
{
  word self=e-t->datas;
  enter(DBPAGING|DBALLOC|DBMISC,"paging::_unlink_single");
  if (e->h.next==self) {
    sign("list becomes empty!\n");
    t->single=PG_NIL;
  } else {
    t->datas[e->h.prev].h.next=e->h.next;
    t->datas[e->h.next].h.prev=e->h.prev;
    if (t->single==self)
      t->single=e->h.next;
  }
  return xleave(pgEntry*,e);
}


//! adds entry _e_ in free zones list of a page table
static _insert_in_list(pgTable *t, pgEntry *e)
{
  int eidx=e-t->datas;
  enter(DBPAGING|DBMISC|DBALLOC,"paging::insert in list");
  sign("table = %x | entry #%i | magn = %i",t,e-t->datas,e->h.magn);
  anykey();
  if (e->h.magn==PG_4K) {
    sign("inserting a single-page zone");
    _insert_single(t,e);
  }
  else {
    int classidx;
    pgEntry *pc=NULL; //classe précédente
    sign("looking for the right class...");
    anykey();
    if ((classidx=_choose_class(t,e->h.magn,&pc,0))==-1) {
      sign("none. \ncreating a new class (free=%x,prev=%x)...",t->free,pc);
      anykey();
      e->h.classhead=1;
      if (pc) {
	sign("inserting before %x\n",pc);
	extra(*e).bigger=extra(*pc).bigger;
	extra(*pc).bigger=eidx;
      } else {
	sign("first class!\n");
	extra(*e).bigger=t->free;
	t->free=eidx;
      }
    } else {
      pgEntry *c=&(t->datas[classidx]);
      sign("found %x\n inserting in that class...\n",c);
      anykey();
      e->h.next=c->h.next;
      e->h.prev=classidx;
      c->h.next=eidx;
      t->datas[e->h.next].h.prev=eidx;
    }
  }
  leave();
}


//--------------------------------------------------------------------
//! removes entry _e_ from the linked list that holds it.
//--------------------------------------------------------------------

static
void _unlink_zone(register pgTable *tbl,register pgEntry *e, pgEntry *prev)
{
  pgEntry *f=&(tbl->datas[e->h.next]);

  enter(DBPAGING|DBALLOC|DBMISC,"unlinking zone");
  sign("tbl = %x | entry #%i | prev %x",tbl,e-tbl->datas,prev);
  anykey();
  if (e->h.magn!=PG_4K) {
    if (e->h.classhead) {
      if (prev==(void*)0xffffffff) {
	  sign("searching previous class...");
	  prev=NULL;
	  _choose_class(tbl,e->h.magn,&prev,0);
      }
      sign("%x \n",prev);
      if (e!=f) {
	sign("- moving the class header to zone %4i...",e->h.next);
	extra(*f).bigger=extra(*e).bigger;
	f->h.classhead=1;
	e->h.classhead=0;
	if (prev) {
	  extra(*prev).bigger=e->h.next;
	  sign("free list %x moved to %x.\n",prev,e->h.next);
	}
	else {
	  tbl->free=e->h.next;
	  sign("free list head moved to %x.\n",tbl->free);
	}
      } else {
	sign("- deleting the class...");
	if (prev) extra(*prev).bigger=extra(*e).bigger;
	else tbl->free=extra(*e).bigger;
	leave();
	return;
      }
      sign(" ok\n");
    }
  } else {
    sign("- unlinking single page\n");
    _unlink_single(tbl,e);
  }
  tbl->datas[e->h.next].h.prev=e->h.prev;
  tbl->datas[e->h.prev].h.next=e->h.next;    
  leave();
}


//! free all pages located within [LO..HI[
/*! _e_ is the page table where we work
 */
static void _giveBack(pgEntry *e,int lo, int hi)
{
  int i;
  enter(DBPAGING|DBALLOC|DBMISC,"paging::giveback");
  for (i=lo;i<hi;i++) {
    if (pgIsPresent(e[i])) {
      sign("(freeing %x)",pgAddress(e[i]));
      mmPage(pgFrameNo(e[i]),MM_FREE,MM_PAGED);
    }
  }
  leave();
}

//! perform zones merging tests
static pgEntry *_checkAround(pgTable* tbl,pgEntry *e,int size)
{
  word h=e-tbl->datas;
  word t=h+size-1;
  word x;
  register pgEntry *T=tbl->datas;

  enter(DBPAGING|DBALLOC|DBMISC,"_checkAround");
  sign("h=%x, t=%x, size=%x",h,t,size);
  if (h>0 && pgIsFree(T[h-1])) {
    sign("left-merge: ");
    anykey();
    switch(pgZoneFlags(T[h-1])) {
    case PG_TAIL:
      sign("merging with a big-zone... ");
      x=h-1;
      h=T[h-1].t.head;
      size+=extra(T[h]).size;
      T[x]=(pgEntry){h:{PG_FREE}};
      sign("done\n");
      break;
    case PG_TAIL|PG_HEAD:
      sign("merging with a single-zone. ");
      h--; size++;
      break;
    case 0:
      sign("merging with a double-zone. ");
      h-=2;size+=2;
      break;
    }
    sign("unlinking...\n");
    _unlink_zone(tbl,T+h,(void*)-1);
  }

  sign("h=%x, t=%x, size=%x\n",h,t,size);
  anykey();
  if (t+1<PG_TBL_ENTRIES && pgIsFree(T[t+1])) {
    sign("right-merge\n");
    anykey();
    _unlink_zone(tbl,T+t+1,(void*)-1);
    switch(pgZoneFlags(T[t+1])) {
    case PG_HEAD:
      sign("merging with a big zone... ");
      size+=extra(T[t+1]).size;
      T[t+1]=(pgEntry){h:{PG_FREE}};
      T[t+2]=(pgEntry){h:{PG_FREE}};
      t=h+size-1;
      sign("done\n");
      break;
    case PG_HEAD|PG_TAIL:
      sign("merging with a single zone. ");
      size++;
      t++;
      break;
    }
  }
  sign("h=%x, t=%x, size=%x \n",h,t,size);
  anykey();
  sign("marking zone boundaries\n");
  if (size>1) {
    sign("- regular (size=%x)...\n",size);
    anykey();
    T[h]=(pgEntry){h:{PG_FREE|PG_HEAD,h,h,_magnitude(size),0}};
    T[h+1]=(pgEntry){x:{PG_FREE,size}};
    anykey();
    if (size>2)
      T[t]=(pgEntry){t:PG_FREE|PG_TAIL,h,1,0};
  } else {
    sign("- single page detected...\n");
    anykey();
    T[h]=(pgEntry){h:{PG_FREE|PG_TAIL|PG_HEAD,0,0,PG_4K,0}};
  }
  sign("all done...\n");
  return xleave(pgEntry*,&(tbl->datas[h]));
}  
