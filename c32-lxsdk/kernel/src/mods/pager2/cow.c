/*******************************************************************
 ** Memory class for supporting Copy-on-write                     **
 **---------------------------------------------------------------**
 ** Classes that wish a COW support can declare themselve as sub- **
 ** classes of syscow or usrcow class (depending on whether they  **
 ** wish to be system-level or user-level COWable.                **
 ** The MOCMD_CLONE message will be handled by that class...      **
 ** COW classes actually call paging:cow KDS interface to share/  **
 ** release virtual areas and to take new pages.                  **
 **---------------------------------------------------------------**
 ** Initial Release : Pype @ 16.02.04                             **
 ******************************************************************/

#include <api/kernel.api>
#define __SYS__PAGING_COW_PREFIX(x) pgCow##x
#include <api/kpaging.api>


client("sys.paging","cow") pgCowClient=KDS_DEFER_LINK;


server("pager2","sys.paging")
     implements("cow")

     //! share a range of pages through COW.
     /*! this call will change the attributes of the table entries so
      *  that they become read-only. It should be called when the current
      *  process's address space is locked (i.e. no page fault should occur)
      *  and prior doing the address space cloning. 
      *  Incrementing the page frame's counter will be done only on the
      *  reception of the MO_IMPORT message...
      *
      *  pages that had the 'PGMAP_READWRITE' attributes will be switched
      *  to 'PGMAP_COPYONWRITE', pages that were 'PGMAP_SYSTEM' will be 
      *  switched to 'PGMAP_SYSCOPYONWRITE' and the other pages are kept
      *  untouched.
      */

method("share") _cowshare(void *s, register struct pgCow_share_msg *m)
{
  vaddr_t systart=m->from,start=m->from;
  vaddr_t sys=0,usr=0;
  vaddr_t to=m->to;

  enter(DBPAGING,"cow::share");

  sign("scanning [%x..%x]:\n",m->from,to);
  while (systart<to || start<to) {
    sys=pgFilter(&systart,to,PGMAP_SYSTEM,0xffffffff);
    usr=pgFilter(&start  ,to,PGMAP_READWRITE,0xffffffff);
    sign("SYS: found [%x..%x]...",sys,systart);
    if (sys<to) {
      sign("switching to SYSCOW\n");
      if (!pgSetMap(sys,systart,NULL,PGMAP_SYSCOPYONWRITE))
	errlog(KLOG_SEVERE,0,"cannot toggle [%x..%x] to SYSCOW",sys,systart);
    } else sign("noop\n");
    sign("URW: found [%x..%x]...",usr,start);
    if (usr<to) {
      sign("switching to COW\n");
      if (!pgSetMap(usr,start,NULL,PGMAP_COPYONWRITE)) 
	errlog(KLOG_SEVERE,0,"cannot toggle [%x..%x] to COW",usr,start);
    } else sign("noop\n");
    anykey();
  }
  sign("all done\n");
  anykey();
  return intleave(KDSE_OK);
}

method("take") _cowtake(void *s, register struct pgCow_take_msg *m)
{
  enter(DBPAGING,"cow::take");

  return intleave(KDSE_OK);
}

method("release") _cowrelease(void *s, register struct pgCow_release_msg *m)
{
  enter(DBPAGING,"cow::release");

  return intleave(KDSE_OK);
}


symbols
group("ksyms")

export("pgVirtualCopyTable")
     //------------------------------------------------------------------
     //! Virtually copy (using Copy-on-write protection) a table
     /*! Builds a new page table (on a new physical page) and set present
      *  pages as being in "copy-on-write" mode (meaning unwritable plus
      *  a system-specific bit (called MIRROR))
      *  \TODO: choose to use copy on write at system level too or not.
      *  \sa pgCopyOnWriteHandler()
      *///---------------------------------------------------------------
kStatus virtualCopyTable(pgEntry *e, pgTableNfo* n)
{
  pgEntry *oldTable;
  pgEntry *newTable;
  dword newFrame;

  enter(DBMISC|DBPAGING,"space::virtualCopyTable");
  if (pgIsPresent(*e)) {
    if (!(newFrame=pgGetFrame()))
      errlog(KLOG_SEVERE,KERR_NOMEM,"cannot allocate new frame for vCopy");
    sign("got frame %x for pagetable copy.\n",newFrame);
    anykey();
    oldTable=a2l((void*)((PG_TBL_ENTRIES-2)<<22)+
		 ((e-pgCurrSpace()->directory)*PG_SIZE));
    {
      int i;
      struct pgFVMsg m={nb:1, pages:{first:newFrame}};
      if (pfvMap(NULL,&m)!=KERR_OK)
	errlog(KLOG_SEVERE,errno,"cannot map vCopy");
      newTable=(pgEntry*)m.logical;
      sign("old table mapped @%x, ",oldTable);
      sign("new table mapped @%x\n",newTable);
      anykey();
      sign("copying old->new: done\n");
      memcpy(newTable,oldTable,PG_SIZE);
      anykey();
      sign("write-protecting");
      for (i=0;i<PG_TBL_ENTRIES;i++) {
	if (pgIsPresent(oldTable[i]) && pgIsWritable(oldTable[i])) {
	  sign("p");
	  pgWriteProtect(oldTable[i]);
	  pgWriteProtect(newTable[i]);
	  pgCount(pgFrameNo(oldTable[i]),1);
	} else sign(".");
      }
      pfvUnmap(NULL,&m);
    }
    e->ia.frame_addr=newFrame;
    pgFlushTlbs();
  }
  return intleave(SUCCESS);
}

export("pgDiscardTable")
     //! Destroys a page table.
     /*! We do not free the physical page of the table (as pgFreeTable would
      *  have done) because it's still used in the old process' address space.
      *  To be used as primitive for CLONE response from memory classes
      */
discardTable(pgEntry *e, pgTableNfo* n)
{
  *e=pgMkEntry(PG_FREE,0,0);
  *n=(pgTableNfo){NULL,0,0};
  return SUCCESS;
}
end
end
