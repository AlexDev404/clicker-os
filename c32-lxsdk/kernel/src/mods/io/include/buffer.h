/**************************************************
 ** Buffer memory management                     **
 **----------------------------------------------**
 ** This declares the function of iomanager that **
 ** are responsible for locking areas for device **
 ** access, mapping locked areas through page    **
 ** frame viewer, etc.                           **
 **************************************************/


#ifndef __IO_BUFFER_H
#define __IO_BUFFER_H

// for L2A definition.


static inline void *l2a(void *p)
{
  return p+(int)code32a;
}

static inline void *a2l(void *p)
{
  return (void *)((int)p - (int)code32a);
}

//! a virtual memory location.
typedef void* ioMemory;


//! describes a list of pages that cover some memory
/*! the ioPagesList is a snapshot of the page tables in a given 
 *  address space at a given time, that will be locked as long
 *  as this structure exists.
 *
 *  it is a variable-sized structure, as there is one extra dword
 *  per npages.
 */
typedef struct ioPagesList {
  dword npages;
  dword offset;
  dword frames[0];
} ioPagesList;


//! locks a list of pages for IO buffering.
/*! we create a ioPagesList with enough entries and record the page frames
 *  we found in it. Every page we read receives the "PG_IO" attribute, so
 *  that any VM manager may learn it is actually locked and shouldn't be
 *  swapped out or whatever.
 *
 *  if for any reason, the lock fails, we call unlock to restore a clean state.
 *  \param absolute: the unsegmented address of the buffer
 *  \param size: the amount of bytes to be locked. Note that we will protect
 *     full pages that cover the absolute..absolute+size-1 area.
 */
ioPagesList * ioBufferLock(dword absolute, dword size);
kStatus ioBufferUnlock(struct ioPagesList*, dword logical, dword size);

void* ioBufferMap(struct ioPagesList*, dword from, dword to);
void ioBufferUnMap(struct ioPagesList*, void* at, dword size);


#endif
