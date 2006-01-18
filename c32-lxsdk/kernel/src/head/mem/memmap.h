/****************************************************************
 ** GOAL : define some "attributes" for physical memory region **
 **        defines which physical page is free and which is used*
 **
 ** We want efficient modification of the "usage" bit for each **
 ** single page. We'd like efficient allocation of contiguous  **
 **------------------------------------------------------------**
 ** Previous (assembly) version of the Memory MAP was working  **
 ** with a 2bits structure (one bit for each page telling if   **
 ** it's used or not, another bit telling if the page is for   **
 ** microkernel or is free for loading.                        **
 **------------------------------------------------------------**
 ** In this implementation, we will use a separate structure   **
 ** for memory attributes and keep a bitmap for usage          **
 **------------------------------------------------------------**
 ** Initial release : 23.01.02 - Pype                          **
 ** Last Change :                                              **
 **  pype - 1.3.2 - region state moved out of manager structure**
 ****************************************************************/
#ifndef __MEMMAP_H
#define __MEMMAP_H
//! how much regions can we define ?
#define MM_MAX_REGIONS 32
//! what's memory map granularity ?
#define MM_PAGESIZE 12

#define MM_NOTFOUND -1


//! a page frame address as Memory Map use them.
/*! a mmAddr_t is a page frame number - thus the "physical address"
 *  divided by the page granularity (we assume 4096)
 */
typedef dword mmAddr_t;
static inline mmAddr_t mm_abs2mm(vaddr_t a) {
  return (mmAddr_t)(a >> MM_PAGESIZE);
}
static inline vaddr_t mm_mm2abs(mmAddr_t m) {
  return (vaddr_t)(m << MM_PAGESIZE);
}

#define l2mm(x) mm_abs2mm(l2a(x))
#define mm2l(x) a2l(mm_mm2abs(x))

//! an amount of pages.
typedef dword mmPages_t;
static inline mmPages_t mm_Size2Pages(size_t sz) {
  return (sz >> MM_PAGESIZE) + ((sz & ((1<<MM_PAGESIZE)-1))?1:0);
}


typedef void mmRegionState;
typedef enum mmUsage_t {MM_USED=0, MM_FREE=1} mmUsage_t;

//! used to give attributes to memory regions.
typedef enum mmAttribute {
  MM_UNKNOWN=0, //!< caller don't know the memory attributes :(
  MM_RESERVED, //!< this should not be allocated.
  MM_HOST, //!< this region covers host-system memory
  MM_MICROKERNEL, //!< this region covers microkernel memory
  MM_BUFFER, //!< this region covers buffer memory
  MM_PAGED, //!< this region is a pool for paged memory
  MM_TYPE_MASK=15,
  MM_LOCKED=16, //!< oops. the region has been locked 
  MMINIT_DEREFBASE=32, //!< resolve the 'base' field against SOS pointers
  MMINIT_DEREFLIMIT=64, //!< same, but for the 'limit' field.
  MMINIT_SETFREE=128,   //!< initialize the region as free memory
  
  /*! \see mmLock, mmUnlock */
} mmAttribute;

struct mmManager;
struct mmRegion;

typedef mmPages_t (mmPage_fct)(mmRegionState *, mmAddr_t, mmUsage_t);
typedef mmPages_t (mmArea_fct)(mmRegionState *, mmAddr_t from, mmPages_t, mmUsage_t); 
typedef mmAddr_t (mmAlloc_fct)(mmRegionState *); 
typedef mmAddr_t (mmChunk_fct)(mmRegionState *,mmPages_t,dword *target, dword mask);
typedef mmPages_t (mmInit_fct)(mmRegionState *,struct mmRegion*);
typedef mmPages_t (mmCount_fct)(mmRegionState *);

struct mmPatch {
  struct mmRegion* region;
  unsigned base, limit, flags;
};


//! a physical memory manager description.
/*! this is a kind of virtual methods table
*/
typedef struct mmManager {
  char *pname; //!< manager's symbolic name
  mmInit_fct *init;
  mmPage_fct *page;     //!< change page usage bit  
  mmArea_fct *area;     //!< change usage for a set of contiguous pages  
  mmAlloc_fct *alloc;   //!< allocate a new page frame
  mmChunk_fct *chunk;   //!< allocate a contiguous range of page frames.
  mmCount_fct *count;
} mmManager;



//! used to define the content of a mmManager.
#define extendsMemmap(__name,__prefix) \
{\
   pname: __name,\
   (mmInit_fct*) __prefix##Init,\
   (mmPage_fct*) __prefix##Page,\
   (mmArea_fct*) __prefix##Area,\
   (mmAlloc_fct*) __prefix##Alloc,\
   (mmChunk_fct*) __prefix##Chunk,\
   (mmCount_fct*) __prefix##Count,\
}



//! defines a memory region
/*! Each region is an association between a physical addresses range 
 *  [base ... limit[ and a manager that will ensure allocation and 
 *  desallocation of page frames in this region. Each region also receive 
 *  an attribute that describes the region capabilities and the use it's 
 *  reserved for.
 *  \see mmAttribute
 */
typedef struct mmRegion {
  char *pname;         //!< a symbolic name for this region.
  mmAddr_t base;       //!< where does it begin
  mmAddr_t limit;      //!< where does it end
  mmAttribute attr;    //!< what kind of region is this
  mmManager *man;      //!< who desserve this memory region ?
  /*!< this will be initialized by mmRegionRegister */

  int free;             //!< how much free pages remaining ?
  /*!< this field will be initialized by the init() method of mmManager
   *   and can be dynamicly updated by the manager. it's just read by
   *   the memory regions manager.
   */
  mmRegionState *state; //!< region internal state 
  /*!< this structure is manager-dependent 
   */

  struct mmRegion *next;
} mmRegion;

/** registering API **/

//! install a new manager.
kStatus mmRegionRegister(mmRegion *toRegister, mmManager *man);

//! get informations a given region.
kStatus mmRegionLookup  (mmAddr_t where, mmRegion *result);

/** basic API **/
void       mmPage(mmAddr_t pos, mmUsage_t used, mmAttribute attr);
void       mmArea(mmAddr_t from, mmPages_t size, mmUsage_t used, mmAttribute attr);
mmAddr_t   mmAlloc(mmAttribute);

/** multi-frames API **/
kStatus         mmChunked(mmAttribute, mmPages_t size, dword  *pages, dword mask);
struct pgfList* mmAllocMulti(mmAttribute, mmPages_t);
void            mmList(struct pgfList *frames, mmUsage_t used, mmAttribute attr);

#ifdef __MEMMAP_C
#include <sys/mutex.h>
#include <koLib/share.h>
//! as there are few regions, we simply store them in an array.
/*! access will be faster than browsing an AVL tree or something
 *  similar and we can hope we'll keep it in cache easier if it's
 *  more compact.
 */
typedef struct {
  mmRegion datas[MM_MAX_REGIONS];
  int nb;
  kMutex lock; //!< all access are mutually exclusive :)
  /*!< this guarantees we won't ask a running manager with little overhead,
   *   but also introduce larger delays for interrupt processing.
   */
} mmRegionsControl;


typedef struct bitmemState {
  dword *bits;   //!< bitmap for this memory region
  /*!< A bit set means the page is free, 
   *   a bit cleared means the page is used.
   */

  int lo;  //!< the lowest page frame that is still free
  /*!< we're absolutely sure that there are NO free pages below bits[lo] 
   *  this field is an offset within bits[] array, not a page number
   */

  int hi;  //!< the highest page frame that is still free
  /*!< we're absolutely sure that there are NO free pages above bits[hi] 
   *  this field is an offset within bits[] array, not a page number
   */

  int last;//!< the last address we've successfully found.
  /*!< we're sure lo<=last<hi if nb>0.
   *  this field is an offset within bits[] array, not a page number  
   */

  mmAddr_t base; //!< the first address we're managing. used for alignment.
  mmPages_t nb; //!< how much pages do we care ?
  mmPages_t free; //!< how much pages are now free?
  kSemaphore lock; 
  //!< this is to be used for alloc and chunk functions.
  /*!< we should better not use ksemUse because it needs kalloc and kalloc will
   *   not be initialized before memmap :) 
   */
} bitmemState;

typedef struct bufmemState {
  mmAddr_t base; //!< first page belonging to the zone
  mmAddr_t top;  //!< highest page of the zone
  mmAddr_t free; //!< allocation pointer
  struct koList *lost;  //!< for future use: collect unallocated buffers.
  kSemaphore lock;
} bufmemState;


#endif
#endif
