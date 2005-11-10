/*****************************************************************
 * Centralised kernel memory allocator
 *---------------------------------------------------------------*
 * initial release : pype @ long time ago
 * last change : pype @ 1.8.3 : KMEM_ENV memory class.
 *    KMEM_TRUEALN deprecated.
 */

#ifndef __KALLOC_H
#define __KALLOC_H

//! number of existing memory properties
#define KMEM_NBPROPS 8
//! available allocators slots
#define KMEM_NBALLOC 32

//-----------------------------------------------------------
//! Available properties for memory regions
/*! the 'USED' property is used to tell if the slot is free 
 * or not in the table
 *///--------------------------------------------------------
typedef enum kmemProp {
  KMEM_USED=1,
  KMEM_USER=2,      //!< allocates process private memory (+)
  KMEM_KERNEL=4,    //!< allocates kernel shared memory
  KMEM_ANY=6,
  KMEM_ENV=8,       //!< allocates execution-environment shared memory.
  KMEM_ALIGNED=16,   //!< support aligned blocks requests
  //  KMEM_TRUEALN=16,  //!< enforce true alignment
  KMEM_BUFFER=32,   //!< buffer class memory (for DMA, etc.)
  KMEM_PINNED=64,   //!< supports given-address allocation
  KMEM_KDS=128,     //!< Kernel Dynamix System memory
  KMEM_DOS=256,     //!< has memory below 1MB :)
  KMEM_DEBUG=32768, //!< enter/leave as 'DBMEM', not DBMEM|DBALLOC ...
} kmemProp;


typedef void* (kmem_allocFct)(void* man,int size,...);
typedef void (kmem_freeFct)(void* man,void* ptr);

//! informations retained about one memory manager
typedef struct kmemManInfo {
  char *name;            //!< symbolic name (printname)
  dword lo,hi;           //!< memory region bounds
  void *manager;         //!< manager object pointer
  kmem_allocFct *alloc;  //!< allocation function
  kmem_freeFct *free;    //!< delocation function
} kmemManInfo;

#ifdef __OBSOLETE__
typedef struct kmemBlocHeader {
  kid32 magic;
  int size;
} kmemBlocHeader;
#endif

//====================================================================
// M,Ai(Bthodes
//====================================================================

#ifndef __MODULE__
void* kalloc(kmemProp p,int size);
void* kealloc(kmemProp p,int size,int extra);
kStatus kfree(void *ptr);
kStatus kmRegister(char *name,kmemProp p, void* base, dword size, void* manager,
		   kmem_allocFct *alloc, kmem_freeFct *free);
kmemManInfo *kmFindA(void* addr);
kmemManInfo *kmFindP(kmemProp p);
void kmSetFull(void *man,int full);
#endif
#endif /* kalloc.h */
