/*********************************************************************
 ** In-situ allocation of contiguous arrays of pages.               **
 **-----------------------------------------------------------------**
 ** Initial release: pype-26.3.1 as 'kernel/mem/paging.c'           **
 ** Last Change: pype-15.6.4 moving stuff here                      **
 ********************************************************************/

@plugin "symbols.pl"
#include <sys/global.h>
#include <mem/paging.h>
#include <api/kpaging.api>

#include "noexport.h"

//====================================================================
//  Logical memory Allocation / dellocation within a page table
//
//====================================================================

int _magnitude(register int size)
{
  int magn,w;
  sign("magnitude");
  anykey();
  for(magn=PG_4K,w=size-1;w>0;w=w>>1,magn++)sign(".");
  sign("%i\n",magn);
  return magn;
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
//! adds entry _e_ in free zones list of a page table
static void _insert_in_list(pgTable *t, pgEntry *e)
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
    pgEntry *pc=NULL; //classe pr,Ai(Bc,Ai(Bdente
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
      T[t]=(pgEntry){t:{PG_FREE|PG_TAIL,h,1,0}};
  } else {
    sign("- single page detected...\n");
    anykey();
    T[h]=(pgEntry){h:{PG_FREE|PG_TAIL|PG_HEAD,0,0,PG_4K,0}};
  }
  sign("all done...\n");
  return xleave(pgEntry*,&(tbl->datas[h]));
}  


group "ksyms.pg" {
  
//--------------------------------------------------------------------
//! allocates a zone of _size_ pages
/*! returns the number of the zone's first page or -1 if no zone is 
 *  available
 *///-----------------------------------------------------------------
dword export("getzone") pgGetZone(pgTable* tbl, mmPages_t size)
{
  int magn; // needed "magnitude"
  int t;    // start of allocated zone index
  int w;    // work pointer
  int allocated;
  pgEntry *prev=NULL; // previous "magnitude" class

  enter(DBPAGING|DBALLOC,"paging::getZone");

  if (size<1 || size>1024) 
    log(KLOG_PANIC,KERR_PARAM,"invalid size %x for paging::getZone");

  if (size==1 && tbl->single!=PG_NIL) {
    sign("allocating a single page\n");
    anykey();
    allocated=tbl->single;
    sign("unlinking %x...",allocated);
    _unlink_single(tbl,tbl->datas+allocated);
    sign("done \n");
    return intleave(allocated);
  }

  sign("requested ");
  magn=_magnitude(size);

  sign("looking up for right class...");
  anykey();
  if ((t=_choose_class(tbl,magn,&prev,size))!=-1) {
    pgEntry *e=&(tbl->datas[t]);
    pgEntry wipe={ia:{PG_ZERO}};
    int e_size;
    int e_magn;
    int sz;

    sign("got %x (= PTE@%x[%x %x]).",t,e,*e,size>1?*((int*)(e+1)):-1);
    sign("preparing allocation in table %i(%4x,%4x,%x).\n",
	 tbl->idx,tbl->free,tbl->single,tbl->datas);
    anykey();
    e_size=extra(*e).size;
    e_magn=1<<(e->h.magn-12);

    sign("allocating in zone %4i of size %x\n",t,e_size);
    anykey();
    allocated=t+e_size-size;
    sz=allocated-t; /* remaining size */
    sign("initial: %x, allocated: %x, new size=%x, limit=%x\n",
	t,allocated,sz,(e_magn/2));
    extra(*e).size=sz;
    if (sz>2)
      tbl->datas[allocated-1]=tbl->datas[t+e_size-1];
    else if (sz==1) {
      e->h.flags=PG_FREE|PG_HEAD|PG_TAIL;
      e->h.magn=PG_4K;
    }
    if (sz>(e_magn/2)) {
      sign("no magnitude change needed\n");
      anykey();
    } else {
      int nmag;
      sign("magnitude change required\n");
      anykey();
	_unlink_zone(tbl,e,prev);
      if (sz>1) {
	sign("computing new ");
	nmag=_magnitude(sz);
	e->h.magn=nmag;
	sign("inserting...\n");
	anykey();
	_insert_in_list(tbl,e);
      }
    } // if ("no magnitude change")

    sign("wiping allocated zone...");
    anykey();
    for (w=allocated;w<allocated+size;w++)
      tbl->datas[w]=wipe;
    sign("done\n");
    anykey();
  } else return intleave(-1);
  return intleave(allocated);
}

//------------------------------------------------------------------
//! frees a memory zone
/*! physical pages are freed. If some page have been swapped, the 
 *  memory object has to declare them free to the swapper before
 *  calling this function.
 *  If some pages have physical memory attached but marked as 
 *  not-present, they'll be ignored by this funcion (and thus 
 *  physical memory got lost :(
 *///---------------------------------------------------------------
kStatus export("freezone") pgFreeZone(pgTable *tbl, dword idx, mmPages_t size)
  {
    int i;
    pgEntry wiper={h:{PG_FREE}};
    pgEntry *e;
    enter(DBPAGING|DBALLOC,"paging::freezone");
    sign("table index is %i",tbl->idx);
    anykey();
    if (idx+size-1<PG_TBL_ENTRIES) {
      //    int sz,mag;
      
      sign("freeing physical memory used in %i..%i\n",idx,idx+size);
      anykey();
      _giveBack(tbl->datas,idx,idx+size);
      
      sign("wiping zone...");
      anykey();
      for (i=idx;i<idx+size;i++) {
	if (!pgIsFree(tbl->datas[i]))
	  tbl->datas[i]=wiper;
	else return intleave(FAIL);
      }
      sign("ok\n");
      e=&(tbl->datas[idx]);
      sign("merging check (%x,%x)",e,e+size);
      anykey();
      e=_checkAround(tbl,e,size);
      sign("->%x\n",e);
      sign("inserting...");
      anykey();
      _insert_in_list(tbl,e);
    } else {
      errlog(KLOG_ERROR,KERR_PARAM,"pgFreeZone: boundary fault (%4x .. %4x)\n",
	     idx,idx+size-1);
    }
    sign("done\n");
    anykey();
    return intleave(SUCCESS);
  }
}


//! returns the biggest magnitude available for this table.
int pgBigZone(pgTable *pt)
{
  int i,j;
  int big=0;
  for(i=pt->free;i!=PG_NIL;i=j) {
    j=pt->datas[i+1].x.bigger;
    if (j==PG_NIL) big=pt->datas[i].h.magn;
  }
  if (!big)
    big=(pt->single!=PG_NIL)?PG_4K:0;
  return big;
}

