/*******************************************************************
 ** Declarations related to the services.dev.disk interfaces      **
 **---------------------------------------------------------------**
 ** Initial release : pype @ 21.6.3                               **
 *******************************************************************/
#ifndef __IO_DISK_H
#define __IO_DISK_H

//! identifies a block on a disk.
typedef unsigned long ioDiskBlock;

#define DISKBLK_NONE 0xffffffffU



//! a number of sectors to be transferred.
typedef unsigned ioDiskCount;

struct ioDiskRequest;


//! starts an IO operation.
/*! should return FALSE if the operation cannot be handled. In that case, 
 *  the request is dropped by the controller.
 */
typedef kStatus (ioDiskIssueRequestFct)(void*, struct ioDiskRequest*);

//! completes an IO operation.
/*! should return FALSE if the operation isn't complete. In that case, the
 *  request remains active and further IRQ will be handled by the request
 *  again. Instead, returning TRUE means that the request completed and that
 *  the controller should move to the next request in the queue.
 */
typedef kStatus (ioDiskProcessIrqFct)(void*, struct ioDiskRequest*, byte);


//! a generic disk I/O request.
/*! this is just a header giving the mandatory information so that
 *  a request can be queued and scheduled. It has function pointers
 *  so that the controller can call the appropriate setup, handle
 *  and terminate code.
 */
typedef struct ioDiskRequest {
  struct ioDiskRequest *next; //!< the requests chain.
  ioDiskBlock block; //!< disk address where we should start 
  struct kThread* requestor; //!< which thread has required the command ?

  ioDiskIssueRequestFct *issue; //!< to be called to perform the request
  ioDiskProcessIrqFct  *handle; //!< to be called when the request completes.
} ioDiskRequest;




#endif
