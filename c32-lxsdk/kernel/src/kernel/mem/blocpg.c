/********************************************************************
 ** INTERFACE METHODS                                              **
 **----------------------------------------------------------------**
 ** functions used to interface BLOCMAN with MEMMAP (or PAGER when **
 ** paging is activated)                                           **
 **----------------------------------------------------------------**
 ** positions are expressed in absolute addresses, size are amount **
 ** of pages.                                                      **
 **----------------------------------------------------------------**
 ** Last change :                                                  **
 ** pype *.03.02 : adaptated to new memmap component.              **
 ********************************************************************/

#include <sys/svcstruc.h>
#include <sys/error.h>
//#include <api/paging.h>

//===================================================================
//! check : test if the given page is present or not
//-------------------------------------------------------------------
/*! If the page isn't present, we put a physical frame on this page
 *
 * If MemMap is used, this call is identical to a take(p,1), as 
 * there is no problem using twice the same page.
 *///================================================================
static void _memmap_check(vaddr_t pos)
{
	enter(DBPROC|DBMEM|DBALLOC,"memmap::check(noKDS)");
	sign("checking %x",pos);
	mmPage(mm_abs2mm(pos),MM_USED,MM_MICROKERNEL);
	leave();
}


//======================================================================
//! give: give back one or more pages to MEMMAP (or PAGER)
//----------------------------------------------------------------------
/*! If PAGER is used, given pages will be marked as non-present. A
 * further used of those addresses will lead to a page fault
 *///===================================================================
static void _memmap_give(vaddr_t pos,int size, int attr)
{
  enter(DBMEM|DBPROC|DBMISC,"memmap::give(noKDS)");
  if (size<=0) {
#ifdef __PARANOIA__
    log(KLOG_DEBUG,0,"ignored request for a 0 page area");
#endif
    leave(); return;
  }
  mmArea(mm_abs2mm(pos), size, MM_FREE,MM_MICROKERNEL);
  leave();
}

//=======================================================================
//! take: ask memory to the paging system (MemMap or PAGER).
//-----------------------------------------------------------------------
/*! If Pager is used, this call forces mapping of physical memory on the 
 *  defined logical memory area.
 *  If Memmap is used, then physical and logical memory are sames and this
 *  call simply marks the zone as beeing used with the correct attributes.
 *
 * \param pos: 	must be aligned on a page
 * \param size:	is expressed in amount of pages
 *///====================================================================
static void _memmap_take(vaddr_t pos, int size, int attr)
{
  enter(DBMEM|DBPROC|DBALLOC,"memmap::take(noKDS)");
  sign("taking %i pages from %x\n",size,pos);
  if (size<=0) { 
#ifdef __PARANOIA__
    log(KLOG_DEBUG,0,"ignored request for a 0 page area");
#endif
    leave(); return;
  }
  mmArea(mm_abs2mm(pos),size,MM_USED,MM_MICROKERNEL);
  leave();
}

static void _memmap_lock() {}


static void _pg_lock() {
  kdsLock(blocmanPagingClient);
}

static void _pg_unlock() {
  kdsUnlock(blocmanPagingClient);
}

/*! i expect 'pos' to be an absolute address !!
 *  and that's what it is in blocman's code.
 */
static void _pg_check(vaddr_t pos) {
  pgb_check_(blocmanPagingClient,mm_abs2mm(pos));
  //  pgCheckMessage m={mm_abs2mm(pos)};
  //  blocmanPagingClient->methods[CHECK](blocmanPagingClient->methods[0], &m);
}

/*! pos is an absolute address. i don't see the point of 'attributes with
 *  new Memmap system ...
 */
static void _pg_give(vaddr_t pos,int size, int attr) {
  //  pgGiveMessage m={mm_abs2mm(pos),size,attr};
  //  sign("_pg_give(%x)",blocmanPagingClient->methods[GIVE]);
  if (size > 0)
    //    blocmanPagingClient->methods[GIVE](blocmanPagingClient->methods[0], &m);
    pgb_give_(blocmanPagingClient,mm_abs2mm(pos),size,attr);
}

static void _pg_take(vaddr_t pos,int size, int attr) {
  //  pgTakeMessage m={mm_abs2mm(pos),size,attr};
  if (size >=0)
    pgb_take_(blocmanPagingClient,mm_abs2mm(pos),size,attr);
    //    blocmanPagingClient->methods[TAKE](blocmanPagingClient->methods[0], &m);
}

