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
