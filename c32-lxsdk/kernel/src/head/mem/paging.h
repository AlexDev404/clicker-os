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

//#include <mem/memobj.h>
#include <mem/moclass.h>
#include <glocals.h>
#include <sys/thread.h>
#include <koLib/avlnode.h>

typedef struct pgSpace pgSpace;

//! available basic 'modes' for pages.
typedef enum pgAttributes {

  PGMAP_UNMAPPED,        //!< unmapped addresses. Any access (both k&u) is illegal
  PGMAP_UNCHANGED,       //!< keep the current attributes.
  PGMAP_SYSTEM,          //!< system pages. Any user access is illegal.
  PGMAP_READONLY,        //!<  Write and execution are prohibited from user.
  PGMAP_READWRITE,       //!< Read and writes are granted. Execution is not.
  PGMAP_EXECUTE,         //!< Read and executes are granted, writing denied.
  PGMAP_AUTOZERO,        //!< virtual pages. Any access will call MOCMD_ZERO.
  PGMAP_COPYONWRITE,     //!< shared pages. User writes lead to page duplication.
  PGMAP_SYSCOPYONWRITE,  //!< system readonly page.
  PGMAP_ALLOWRITES,      //!< allow writes, keeping other bits untouched.
  
  PGMAP_IOLOCK,          //!< lock for IO operations
  PGMAP_IOUNLOCK,        //!< resume to normal operations.

  PGMAP_ATTRIBUTES_COUNTER,
} pgAttributes;



//! informations about an address space.
/*! the current space is a glocal that can be obtained with pgCurrSpace macro.
 *
 *  *** WARNING*** do not change the place where 'pdbr_copy' stands without
 *                 changing core/head/einstein.ash aswell. This should be 
 *                 updated for cleaner design ASAP.
 */
struct pgSpace {
  struct avlNode pointers;
  ulong pdbr_copy;  //!< copy of Page Directory Base Register
  /*! used for identification purposes, but also useful when trying to access
   *  a process's address space from another process.
   */
  kOwnedSem *lock;   //!< just to make sure allocation is consistent.
   /*!< the pgSpace.lock must be acquired before modifying the directory or
    *   creating new virtual regions.
    */

  pgEntry *directory; //!< just for convenience ... 
  /*!< or in case of a unusual space structure. 
   */
 
  struct kProcess *owner; //!< which process is responsible for this address spce.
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

#include <mem/memmap.h>
#include <mem/pglist.h>

//! sets page mapping.
/*! from & to should be both page-aligned
 *  if frames are used (depends on attr), the amount of frames provided
 *  in the list should at least be (to-from)/PG_SIZE
 */
kStatus pgSetMap(vaddr_t from, vaddr_t to, pgfList *frames, pgAttributes attr);
mmAddr_t* pgGetMap(vaddr_t from, vaddr_t to, mmAddr_t *frames);
vaddr_t pgFilter(vaddr_t *from, vaddr_t to,pgAttributes attr, unsigned max);

static __inline__ void pgLockMap()
{
  kownWait(pgCurrSpace()->lock);
}

static __inline__ void pgUnlockMap()
{
  kownSignal(pgCurrSpace()->lock);
}


typedef struct pgTable {
  //  pgSpace *space; -- no longer used
  pgEntry *datas; // massively used.
  ushort free;    // massively used
  ushort idx;     // for printing purpose *only*
  ushort single;  // mainly used in _*_single() helper functions.

} pgTable;


//--------------------------------------------------------------------
//! allocates a zone of _size_ pages
/*! returns the number of the zone's first page or -1 if no zone is 
 *  available
 *///-----------------------------------------------------------------
dword pgGetZone(pgTable* tbl, mmPages_t size);

//------------------------------------------------------------------
//! frees a memory zone
/*! physical pages are freed. If some page have been swapped, the 
 *  memory object has to declare them free to the swapper before
 *  calling this function.
 *  If some pages have physical memory attached but marked as 
 *  not-present, they'll be ignored by this funcion (and thus 
 *  physical memory got lost :(
 *///---------------------------------------------------------------
kStatus pgFreeZone(pgTable *tbl, dword idx, mmPages_t size);


#endif
