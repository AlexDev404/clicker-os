/*******************************************************************/
/*! \file
 ** \brief Kolib.share.*                                          **/
/**---------------------------------------------------------------**
 ** Components library to guarantee shared access at kernel level **
 **---------------------------------------------------------------**
 ** Initial Release : 24.04.01 - by pype.                         **
 ** last change : 2.09.02 - external datas in message queues      **
 *******************************************************************/

#ifndef __KOLIB_SHARE_H
#define __KOLIB_SHARE_H

#define __QUEUE_EXTENSION__

#include <sys/mutex.h>

//! kernel semaphore
typedef struct kSemaphore{
  struct kMutex lock; //!< 'spinlock' enforcing semaphore'datas integrity
  int count;          //!< semaphore value
  struct kThread *waiters;   //!< wait queue for threads
} kSemaphore;

#define ksemInit(cnt) {count: cnt, waiters: NULL}
/*#ifndef __KOLIB_NO_KSEM_OWNER__
  #define ksemSET_OWNER(sem,thr) sem->owner=thr
  #define ksemOWNER(sem) sem->owner
  #define ksemIS_OWNER(sem) (ksemOwner(sem)==getSysGlocals()->thread)
  struct kThread* ksemOwner(kSemaphore*);
  #else
  #define ksemSET_OWNER(sem,thr)
  #define ksemOWNER(sem)
  #define ksemIS_OWNER(sem) 0
  #endif
*/

//! owned reentrant semaphore
/*! this is a custom synchronization tool that allow us to have
 *  a resource to be 'taken' multiple time by a single thread.
 *  when another thread tries to take it, it is blocked just as
 *  a normal semaphore would do.
 */
typedef struct kOnwedSem {
  struct kThread *owner; //!< who has the resource
  int deep;       //!< how much reentrant lock did we take
  struct kThread *waiters; //!< wait queue for other threads.
} kOwnedSem;

kOwnedSem *kownNew(void);
void kownKill(kOwnedSem* me);
void kownWait(kOwnedSem* me);
void kownSignal(kOwnedSem* me);


// cheat with exports.c
#ifndef __SEM_H
#define __SEM_H
#ifndef __MODULE__
void ksemWait(kSemaphore *s);
kStatus ksemTry(kSemaphore *s);
void ksemSignal(kSemaphore *s);
kSemaphore* ksemNew(int count);
void ksemKill(kSemaphore *me);
#endif
#endif

#ifndef __MSGQ_H
#define __MSGQ_H
//! structure of a message in a MessageQueue.
struct kMsg {
  int code;   //!< message identifying code
  void *data[3]; //!< auxiliary datas
};

//! behavior of the system when writing in a full queue
typedef enum kmsgMode{
  KMSG_LOCKWRITER,  //!< make the process sleep
  KMSG_DROPTAIL,    //!< forget about the last message
  KMSG_DROPNLOG,    //!< forget the last message and log a warning
} kmsgMode;


//! Message Queue
/*! The message queue is managed as a circular buffer with two access 
 *  pointers (one for reading out, the other for writing in).
 *  It is managed in a FIFO fashion, threads that attempt to read out of
 *  an empty queue or writing to a full queue are turned in wait state.
 */
typedef struct kQueue {
  struct kMutex lock;  //!< lock for data integrity
  kSemaphore *msg;     //!< number of messages / process waiting for a read
  kSemaphore *left;    //!< amount of left entries / process waiting for a write
  struct kMsg *dat; //!< array for data holding
  int readnext;     //!< next item to be read
  int writenext;    //!< next slot to be written
  int places;       //!< total amount of available slots
  kmsgMode mode;    //!< overflow behaviour
#ifdef __QUEUE_EXTENSION__
  int xsize;
  void *xbase;
#endif
} kQueue;

#ifndef __MODULE__
#ifdef __QUEUE_EXTENSION__
kQueue* kmsgNew(int places, void *xbase, int size);
void kmsgKill(kQueue *q);
void kmsgGet(kQueue *q,struct kMsg *target, void* xitem);
void kmsgPut(kQueue *q,struct kMsg *message, void* xitem);
#else
kQueue* kmsgNew(int places);
void kmsgKill(kQueue *q);
void kmsgGet(kQueue *q,struct kMsg *target);
void kmsgPut(kQueue *q,struct kMsg *message);
#endif
#endif
#endif

typedef struct kSemaphore kMonitor;
// structure for monitor conditions
struct kmonCondition {
  kSemaphore *sem;
  int cnt;
};
typedef struct kmonCondition kmonCondition;

//===========================================================
// Shared object "readers & writers"
//===========================================================

struct rwStatus{
  struct rwshare_class *_class;
  kMonitor *mon;               //!< monitor 
  kmonCondition okread;        //!< "ready for reading" condition
  kmonCondition okwrite;       //!< "ready for writing" condition
  int readers;                 //!< current amount of readers
  int writing;                 //!< tells if there is a writer 
};

struct rwshare_class {
  void (*readProlog)(struct rwStatus *rws);
  void (*readEpilog)(struct rwStatus *rws);
  void (*writeProlog)(struct rwStatus *rws);
  void (*writeEpilog)(struct rwStatus *rws);
  void (*init)(struct rwStatus *rws);
};


#endif
