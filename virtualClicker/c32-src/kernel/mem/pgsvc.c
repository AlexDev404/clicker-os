/* -- slang -- */
/***************************************************************
 ** Services provided by PAGER 1                              **
 **-----------------------------------------------------------**
 ** zone <extends blocman> : allocates space in a page table. **
 **    this allocation is done first through a logical reser- **
 **    -vation followed by physical filling, either automatic **
 **    (by pageFaults on auto-zero pages), or explicit        **
 **    (through check/take calls)                             **
 **                                                           **
 ** table : isolated page tables reservations                 **
 **-----------------------------------------------------------**
 ** Last Change: pype - 28.04.01 - "init table"               **
 ** pype - 24.2.2 - conversion to new memmap structure.       **
 ** pype - 19.03.02 - Adapted to C version of lostzone        **
 ***************************************************************/

//#define __NO_DEBUG__

#define __NO_METHODS_IMPORT__

#include <sys/global.h>
#include <sys/svcstruc.h>
#include <sys/kds.h>
#include <mem/memmap.h>
#include <api/paging.h>
#include <slang.h>
#include <sys/error.h>
#include <mem/paging.h>
#include <einstein.h>

pgEntry *_mapEntry(register void* apos)
{
  return (pgEntry*)a2l(((pgEntry*)0xff800000)+(((dword)apos)>>12));
}

pgEntry *_mapEntryNo(register mmAddr_t pos)
{
  return (pgEntry*)a2l((((pgEntry*)0xff800000)+pos));
}
int _getPage(dword page,void *d);
symbols group("services-var.sys.paging")
     /*! Define the position of a callback used to define page fault 
      *  handler extensions
      *  \ingroup pager
      *  \see kds://services-var.sys.paging.extraHandler
      */
     export("extraHandler") pgExtraHandlerType* pgExtraHandler=NULL;
     export("pgGetFrame") dword pgGetFrame() {
       dword page;
       page=mmAlloc(MM_PAGED);
       return page;
     }
     export("pgReleaseFrame") void pgReleaseFrame(dword no) {
       mmPage(no,MM_FREE,MM_PAGED);
     }
end
end


server("pager1","sys.paging") implements("zone")
     method("check")
     //----------------------------------------------------------
     //! checks the page m->pos is present
     /*! If it was in AUTO-ZERO mode, we allocate it
      *  Checking a free (non-allocated) page is an error
      *///-------------------------------------------------------
pg_check(void *s, register pgCheckMessage *m)
{
  pgEntry *pte=_mapEntryNo(m->pos);

  enter(DBPAGING|DBMISC|DBMEM|DBALLOC,"sys.paging:zone.check");
  sign("checking %x...",m->pos);
  if (pgIsPresent(*pte)) return intleave(KDSE_OK);
  sign("zero-check (raw=%x)...",pte->raw);
  if (pgIsZero(*pte)) {
    pgZeroPage(pte,mm_mm2abs(m->pos));
  }
  leave();
}


method("give")
     //-----------------------------------------------------------
     //! frees physical memory group of pages
     /*! These pages goes into a mode defined by m->attr.
      *  Physical pages will go back in mmUSERFREE or mmSYSFREE
      *  according to the PGBLOC_SYSTEM bit of m->attr
      *///--------------------------------------------------------
pg_give(void *s, register pgGiveMessage *m)
{
  pgEntry *pte;
  int size=m->size;
  enter(DBPAGING|DBMISC|DBMEM|DBALLOC,"sys.paging:zone.give");
  if (m->size<=0) {
#ifdef __PARANOIA__
    log(KLOG_WARNING,0,"ignored request for a 0 page area");
#endif
    return intleave(KDSE_REJECTED);
  }
  sign("releasing");

  for (pte=_mapEntryNo(m->pos);size;size--,pte++){
    if (pgIsPresent(*pte)) {
      sign("(%x)",pgAddress(*pte));
      mmPage(pgFrameNo(*pte),MM_FREE,MM_PAGED);
      anykey();
    }
    pte->raw=(pte->raw&~PGBLOC_ATTRMASK)|/*(m->attr & PGBLOC_ATTRMASK)*/
      PG_ZERO;
  }
  leave();
}

method("take")
pg_take(void *s,register pgTakeMessage *m)
{
  pgEntry *pte;
  pgTable pt;

  int size=m->size;
  enter(DBPAGING|DBMISC|DBMEM|DBALLOC,"sys.paging:zone.take");
  sign("taking %i pages from %x\n",m->size,m->pos);
  if (m->size<=0) {
#ifdef __PARANOIA__
    log(KLOG_WARNING,0,"ignored request for a 0 page area");
#endif
    return intleave(KDSE_REJECTED);
  }
  sign("zeroing pages and setting attributes...\n");
  {
    int ia_flags=m->attr&(PG_WRITABLE|PG_USER);
    int ia_avl=(m->attr&(PG_AVL0|PG_AVL1|PG_AVL2))/PG_AVL0;
  for (pte=_mapEntryNo(m->pos);size;size--,pte++){
    pgZeroPage(pte,mm_mm2abs(m->pos));
    pte->ia.flags|=ia_flags;
    pte->ia.avl|=ia_avl;
    m->pos++;
  }
  }
  leave();
}

method("get")
  _pgGetZone(void *s, register pgGZMsg *m)
{
  m->ret=pgGetZone(m->table,m->size);
  return KDSE_OK;
}

method("free")
     _pgFreeZone(void *s, register pgFZMsg *m)
{
  return pgFreeZone(m->table,m->idx,m->size)?KDSE_OK:KERR_PARAM;
}

method("big")
     _pgBigZone(void *s,register pgBZMsg *m)
{
  m->ret=pgBigZone(m->table);
  return KDSE_OK;
}
end // implements("zone")

implements("table")
method("new") _pgNewTable(void *s,register pgNTMsg *m)
{
  m->ret=pgNewTable(m->space,m->_class);
  return KDSE_OK;
}

method("free") _pgFreeTable(void *s,register pgFTMsg *m)
{
  m->ok=pgFreeTable(m->space,m->entry);
  return KDSE_OK;
}

method("map") _pgMapTable(void *s, register pgMTMsg *m)
{
  m->ok=pgMapTable(m->space,m->idx,m->target);
  return KDSE_OK;
}

method("unmap") _pgUnmapTable(void *s,register struct pgTable *m)
{
   pgUnmapTable(m);
   return KDSE_OK;
}

method("init") _pgInitTable(void *s, register void *m)
{
  _init_table(_mapTable((int)m));
  return KDSE_OK;
}
end // implements("table")

end // server pager1

