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

//! a virtual memory location.
typedef void* ioMemory;


//! describes a list of pages that cover some memory
/*! the ioPagesList is a snapshot of the page tables in a given 
 *  address space at a given time, that will be locked as long
 *  as this structure exists.
 */
typedef struct ioPagesList {
  dword npages;
  dword offset;
  dword frames[0];
} ioPagesList;

struct ioPagesList * ioBufferLock(dword logical, dword size);
kStatus ioBufferUnlock(struct ioPagesList*, dword logical, dword size);

void* ioBufferMap(struct ioPagesList*, dword from, dword to);
void ioBufferUnMap(struct ioPagesList*, void* at, dword size);


#endif
