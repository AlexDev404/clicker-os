/*******************************************************************
 ** Declarations related to the services.dev.disk interfaces      **
 **---------------------------------------------------------------**
 **                                                               **
 **      [device policy]                                          **
 **              |     +------+    |                  +----------+**
 ** (client)---->|     |device|    |   +----+ ------+ |  disk    |**
 **              |---->|driver|--->|-->| Q  |-->[][]|=|controller|**
 ** (client)---->|     +------+    |   +----+ ------+ +----------+**
 **              |                 |                              **
 **      dev.disk:block      dev.disk:schedule                    **
 **                                                               **
 ** Initial release : pype @ 21.6.3                               **
 *******************************************************************/
#ifndef __IO_DISK_H
#define __IO_DISK_H

#include <koLib/share.h>

//! identifies a block on a disk.
typedef unsigned long ioDiskBlock;

#define DISKBLK_NONE 0xffffffffU



//! a number of sectors to be transferred.
typedef unsigned ioDiskCount;

struct ioDiskRequest;

typedef enum diskHandleStatus {
  IO_DISK_CONTINUE,
  IO_DISK_DONE,
  IO_DISK_ERROR,
} diskHandleStatus;

//! starts an IO operation.
/*! should return FALSE if the operation cannot be handled. In that case, 
 *  the request is dropped by the controller.
 */
typedef kStatus (ioDiskIssueRequestFct)(void* controller, 
					struct ioDiskRequest*);

//! completes an IO operation.
/*! should return FALSE if the operation isn't complete. In that case, the
 *  request remains active and further IRQ will be handled by the request
 *  again. Instead, returning TRUE means that the request completed and that
 *  the controller should move to the next request in the queue.
 */
typedef diskHandleStatus (ioDiskProcessIrqFct)(void* controller, 
					       struct ioDiskRequest*, byte);




//! a generic disk I/O request.
/*! this is just a header giving the mandatory information so that
 *  a request can be queued and scheduled. It has function pointers
 *  so that the controller can call the appropriate setup, handle
 *  and terminate code.
 */
typedef struct ioDiskRequest {
  struct ioDiskRequest *next; //!< the requests chain.
  struct ioDiskRequest *prev; //!< doubly linked for more efficient algos.
  ioDiskBlock block; //!< disk address where we should start 
#ifdef __USING_EVENTS__
  struct kThread* requestor; //!< which thread has required the command ?
#else
  kport_id replyport;
#endif

  ioDiskIssueRequestFct *issue; //!< to be called to perform the request
  ioDiskProcessIrqFct  *handle; //!< to be called when the request completes.
} ioDiskRequest;

//! a list of IO requests, as the disk queue scheduler can use it.
/*! the "lock" mutex is used to prevent the controller to access
 *  the list while a scheduler is actually accessing it.
 *  In addition, we have a semaphore that provides mutual exclusion
 *  between schedulers in the case of a shared controller.
 */
typedef struct ioDiskList {
  ioDiskRequest *head;
  ioDiskRequest *tail;
  kMutex lock;
  kSemaphore *write;
  ioDiskRequest *request; //!< request being processed.
} ioDiskList;


//! extracts the request at the head of the list
/*! the extracted request is saved in the "request" field.
 */
static __inline__ ioDiskRequest *ioDiskListGet(ioDiskList *list)
{
  kSysLock(&list->lock);

  if (( list->request=list->head )) {
    if (list->head==list->tail) list->tail=NULL;
    list->head=list->head->next;
  }
  kSysUnlock(&list->lock);
  return list->request;
}

void ioDiskListPut(ioDiskList *list, ioDiskRequest *item);
ioDiskRequest *ioDiskListSteal(ioDiskList *list, ioDiskRequest **tail);
/*ioDiskRequest **/
void ioDiskListRestore(ioDiskList *list, ioDiskRequest *head,
				 ioDiskRequest *tail);


#endif
