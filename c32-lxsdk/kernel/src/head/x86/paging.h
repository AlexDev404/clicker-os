/**********************************************************************
 ** Part of the paging system definition that is specific to IA32    **
 ** microprocessors.                                                 **
 **------------------------------------------------------------------**
 ** Defines the format of an entry in a page table, the architecture **
 ** dependant constants (like size of the table, the amount of entries*
 ** it can hold, the PAGE FAULT INTERRUPT identifier, etc.           **
 **------------------------------------------------------------------**
 ** Initial release : pype - 4.3.1                                   **
 ** Last change: pype - 2.8.1 - write access modifiers.              **
 ** pype - 1.10.3 : more comments and virtual address macros         **
 ** pype - 22.4.4 : use x86/cpu.h for accessing cr* registers        **
 ** pype - 31.8.4 : thanks to TimRobinson for the pgflushtlb fix     **
 *********************************************************************/


#ifndef __X86_PAGING_H
#define __X86_PAGING_H

#ifndef __IA32__
#error "Wrong Architecture"
#endif

#include <x86/cpu.h>

// Architecture dependent constants.
//! size in bytes of a page
#define PG_SIZE 4096
//! amount of entries in a page table
#define PG_TBL_ENTRIES 1024
//! amount of entries in the page directory
#define PG_DIR_ENTRIES 1024

//! should be defined if the paging system must install an exception handler
#define PG_HAS_EXCEPTION
//! the exception number that corresponds to the page fault
#define PG_FAULT_EXC CPU_PAGE_FAULT

#define PG_VADDR(dir,tbl,offset) (((dir)<<22)|((tbl)<<12)|offset)

//! given a virtual address x, what's the directory entry that maps it ?
#define PG_DIRIDX(x) ((x)>>22)

//! given a virtual address, what's the entry in its page table that maps it ?
#define PG_TBLIDX(x) (((x)&0x003FF000)>>12)

//! given a virtual address x, what's the lowest address in the same page ?
/*! this only makes sense in virtual addresses. No pointer here.
 */
#define PG_ALNDN(x) ((x)&~(PG_SIZE-1))

//! what's the start address of the page that is just after (x-1)'s page ?
#define PG_ALNUP(x) (!((x)&(PG_SIZE-1))?(x):(PG_ALNDN(x)+PG_SIZE))


typedef enum pgUsageTags {
  PG_ORDINARY,
  PG_UNUSED1,
  PG_UNUSED2,
  PG_REPLACE,
  PG_USEMASK=PG_REPLACE,

  PG_SPECIAL=4,
  PG_IO=4,
} pgUsageTags;



//! Intel Page Table Entry
typedef struct IA_pte {
  unsigned int flags:9;
  unsigned int avl:3;
  unsigned int frame_addr:20;
} IA_pte;

//! masks for IA_pte.flags (if PG_PRESENT is set)
/*! the position and semantic of these status bits are
 *  Intel-defined. see the system programming user manual
 *  if you need more explainations. . .
 */
typedef enum IA_pteFlags {
  PG_PRESENT=1,    //!< the page is present ?
  PG_WRITABLE=2,   //!< is the page writable at DPL 3 ?
  PG_USER=4,       //!< is the page readable at DPL 3 ?
  PG_ACCESSED=32,  //!< has the page been accessed ?
  PG_DIRTY=64,     //!< has the page been modified ?
#ifdef __IA32_PAGE_SIZE_EXTENSION__
  PG_PAGESIZE=128,
#endif
#ifdef __IA32_GLOBAL_PAGE_EXTENSION__
  PG_GLOBAL=256,
#endif
  PG_AVL0=512,PG_AVL1=1024,PG_AVL2=2048,
} IA_pteFlags;

//! masks used when the page is NOT present.
/*! PG_FREE | PG_HEAD | PG_TAIL allows detection of 'isolated' pages.
 *  PG_PRESENT=0 and PG_FREE=0 allows detection of "reserved" pages 
 *  (swapped-out page, uninitialised page, etc. )
 */
typedef enum pteFlags {
  PG_FREE=2,       //!< is the page free (unused) ?
  PG_HEAD=4,       //!< starts a free zone (only meaningful for free pages) ?
  PG_TAIL=8,       //!< ends a free zone (only meaningful for free pages) ?
  PG_DISK=4,       //!< is this a swapped-out page (for used pages only) ?
  PG_ZERO=8,       //!< is this an uninitialised page (for used pages only) ?
} pteFlags;

//! a list of zone "magnitudes".
typedef enum pteMagn {
  PG_4K=12,PG_8K,PG_16K,PG_32K,PG_64K,PG_128K,
  PG_256K,PG_512K,PG_1M,PG_2M,PG_4M,PG_HUGE=32,
} pteMagn;


//! structure of a free page entry 
/*! this structure follows the pteZone Header when you have a multi-pages
 *  free zone and hold additionnal informations.
 */
typedef struct pteZoneExtra {
  unsigned int flags:4; //!< should be just set "FREE"
  unsigned int size:12;  //!< full size of the free zone (in amount of pages)
  unsigned int bigger:11; //!< if classhead, what is the next class ?
} pteZoneExtra;

//------------------------------------------------------------------------
//! structure of a free entry (free zone header or isolated free page)
/*! free entries are grouped by magnitude (log2(size_in_pages)) in double-
 *  -linked circular lists.
 *///---------------------------------------------------------------------
typedef struct pteZoneHeader {
  unsigned int flags:4; //!< what kind of place does it have in the free zone
  unsigned int next:10; //!< next zone in the same magnitude list
  unsigned int prev:10; //!< previous zone in the magnitude list
  unsigned int magn:7;  //!< magnitude = (log size)
  int classhead:1; //!< entry point on the class circular list ?
  pteZoneExtra extra[0]; //!< for storing more information about big zones
} pteZoneHeader;

#define PG_NIL 0x7ff

//!  structure of a free entry (end of zone)
/*! note that current implementation does not support zones that 
 *  covers many tables.
 */
typedef struct pteZoneTail {
  unsigned int flags:4;
  unsigned int head:10;  //!< where do the header of the zone reside ?
  unsigned int sametable:1;  //!< is the header within this table ?
  unsigned int table:10;  //!< if not, where table does it reside ?
} pteZoneTail;

//!< all the possible formats of a page table entry.
typedef union pgEntry {
  IA_pte ia;       //!< unused entry (Intel-defined)
  pteZoneHeader h;//!< free zone header
  pteZoneExtra x; //!< free zone header extension
  pteZoneTail t;  //!< end-of-zone 
  dword raw;         //!< no specific structure - raw bits.
} pgEntry;

//! clear the whole address translation cache
/*! that cache is something in hardware. We should flush it or invalidate
 *  entries everytime we change some page tables so that the change in 
 *  main memory is reflected in the paging unit of the processor.
 */
static __inline__
void pgFlushTlbs()
{
  asm volatile("push %eax;mov %cr3,%eax;mov %eax,%cr3;pop %eax");
}


//! remove entries of the translation cache for address m
/*! m is a USS-relative address (not absolute). \sa pgFlushTlbs
 */
static __inline__
void pgFlushOneTlb(void *m)
{
  asm volatile("invlpg %0"::"m" (*(dword*)m));
}


static __inline__
//! get back the absolute address that led to PAGEFAULT exception
vaddr_t pgGetPageFaultAddress()
{
  //  dword ret;

  //  asm volatile("mov %%cr2,%0":"=r"(ret));
  return rcr2();
}

static __inline__
//! get the page directory address (physical)
dword pgGetDirectoryAddress()
{
  //  dword ret;
  //  asm volatile("mov %%cr3,%0":"=r"(ret));
  return rcr3(); //ret;
}

static __inline__
void pgSetDirectoryAddress(dword pdbr)
{
  wcr3(pdbr);
  //  asm volatile("mov %0,%%cr3"::"r"(pdbr));
}

//=====================================================================
// macros used for PTE structure abstraction.
//=====================================================================
#define pgIsPresent(x) (((x).ia.flags & PG_PRESENT)==PG_PRESENT)
#define pgIsFree(x) (((x).h.flags & (PG_PRESENT|PG_FREE))==PG_FREE)
#define pgIsOnDisk(x) (((x).h.flags & (PG_PRESENT|PG_FREE|PG_DISK))==PG_DISK)
#define pgIsZero(x) (((x).h.flags & (PG_PRESENT|PG_FREE|PG_DISK|PG_ZERO))==PG_ZERO)
#define pgIsWritable(x) (((x).raw & PG_WRITABLE)==PG_WRITABLE)
#define pgZoneFlags(x) (pgIsFree(x)?((x).h.flags & (PG_HEAD|PG_TAIL)):(x).h.flags)
#define pgAddress(x) (void*)(pgIsPresent(x)?((x).ia.frame_addr<<12):0)
#define pgFrameNo(x) ((x).ia.frame_addr)
#define pgMkEntry(flags,extra,vaddr) (pgEntry) {ia:{flags,extra,(vaddr)>>12}}
#define pgMake(flags,extra,mmaddr) (pgEntry) {ia:{flags,extra,mmaddr}}
#define pgWriteDisable(x) (x).raw&=(~PG_WRITABLE)
#define pgWriteEnable(x) (x).raw|=PG_WRITABLE
#define pgWriteProtect(x) (x).raw=((x).raw & (~PG_WRITABLE))|PG_MIRROR
#define pgZoneSize(x) (extra(x).size)
#define extra(x) (x).h.extra[0]
#endif
