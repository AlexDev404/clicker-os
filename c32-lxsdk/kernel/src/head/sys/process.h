/*******************************************************************
 ** Process structure                                             **
 **---------------------------------------------------------------**
 ** A process store every information related to the thread space **
 ** and is also used for basic communication between user program **
 ** and the running system.                                       **
 **---------------------------------------------------------------**
 *******************************************************************/

#ifndef __PROCESS_H
#define __PROCESS_H

typedef struct kProcess kProcess;

//! a process identifier
/*! This can actually identify either a single process or a group of
 *  processes according to the value of KPID_MODEMASK.
 */
typedef enum kPid{
  KPID_EMPTY=    0x00000000, //!< pid 0 is reserved for void group.
  KPID_PIDMASK = 0x0fffffff,
  KPID_MODEMASK= 0xf0000000, //!< what kind of group is this ?
  KPID_SINGLE  = 0x00000000, //!< mode0 : single proces
  KPID_GROUP   = 0x10000000, //!< legacy group (a set of pid)
  KPID_EXCLUDE = 0x20000000, //!< include all processes but PIDMASK&x
  KPID_FAMILY  = 0x30000000, //!< include PIDMASK&x and all its childs
  KPID_CURSED  = 0x40000000, //!< all but PIDMASK&x and all its childs
} kPid;


#include <sys/mutex.h>
#include <koLib/share.h>
#include <sys/ports.h>



//! Privilege level granted to a process.
/*! The privilege level may be useful in parameters selection when 
 *  building interfaces, memory objects, etc.
 */
typedef enum kProcFlags {
  KPROC_KERNAL=0, //!< system process (first process, pid=1)
  KPROC_SERVER,   //!< server-level process
  KPROC_USER,     //!< ordinary user process
  KPROC_BUGGY,    //!< specially supervised process
  KPROC_LEVEL=3,
  KPROC_DONTKEEPZOMBIES=4, //!< killed thread is immediately destroyed.
} kProcFlags;

//! process state
typedef enum kProcState {
  KPROC_BUILDING='b',  //!< being build (no threads yet)
  KPROC_RUNNING='R',   //!< normal process, threads may be activated
  KPROC_SUSPENDED='s', //!< frozen process, threads may not be activated
  
  KPROC_KILLING='x',   //!< process on its death
  /*! no new threads can be created and we're currently killing existing
   *  threads.
   */

  KPROC_KILLED='X',    //!< "dying" process (actually being destroyed)
  /*! no new threads can be created when the process is dying. All threads
   *  have been tagged 'KILLING' and will suicide themselves as soon as
   *  they'll unshield.   Moreover, if a thread unshields itself and 
   *  detects its the last one of a dying process, it should re-trigger
   *  the process death.
   */
  KPROC_ZOMBIE='z',    //!< dead process, waiting for final destruction
} kProcState;

//! this is the type of function that can be used to terminate a process.
/*! it don't have to care about freeing memory (except kernel-memory).
 */
typedef kStatus (procKillLastChanceFct)(struct kProcess *proc);

typedef struct arch_CpuState {
  struct ia32Tss *ptr;
  word sel;
} arch_CpuState;

//! Here comes the process structure!
/*! The process is an descriptor of the execution context for the threads.
 *  it will also handle resources accounting when needed.
 *  If additionnal management is required, the wise developer should
 *  consider first to store it as kResources rather than in the process
 *  structure, especially when the additionnal informations is box-dependent
 */
struct kProcess {
  /** General fields, identification, etc. **/

  kPid pid;                  //!< process identifier
  char progname[16];        //!< the program that started that process.
  kMutex lock;              //!< exclusive access to the process structure.
  kProcFlags flags;         //!< privilege level, etc.
  kProcState stat;          //!< the process status.
  struct pgSpace *space;    //!< address space descriptor for this process
  struct kProcess *parent;       //!< the parent process which started it

  /** thread-related fields **/

  word tid_counter;         //!< serial number generator for threads.
  struct arch_CpuState* cpuState; //!< cpu states array.
  /*! in order to reduce the cost for cross-process switching, we will use
   *  one TSS for each CPUxProcess. How such TSS are allocated is left to
   *  process implementation.
   */
  int nbthreads;            //!< how much threads in this process?
  struct avl_object *threads; //!< threads set of this process
  /*!< WARNING, even if the threads objects are lying in the microkernel
   *   area, the tree itself is allocated in KMEM_USER memory !
   */
  struct kThread *zombies;       //!< list of "defunc" threads.


  struct kresSegment *resources; //!< the resources segment.
  struct moObject *userSpace;    //!< the 'memory pool' for user-level.
  struct eProcVars *events;     //!< known events, allocator, etc.

  /** probably should be part of a 'process personnality' struct **/

  word defData,defCode;     //!< default code & data segments
  word ldt;                 //!< selector for related local descriptor table

  procKillLastChanceFct *lastchance;
};


//! process class descriptor
/*! the process class gives credits information about the process and
 *  allow the system to distinguish process according to the kind of
 *  program they are running ...
 */
struct kProcessClass {
  kProcFlags flags;
  int ldt_size;      //!< how much memory slots are available in the LDT
  int kres_size;     //!< amount of resources handlers the process can allocate
  int max_threads;   //!< how much cpu states are maintained ?
  int tss_extension; //!< amount of extra memory allocated in each TSS.
};

//! well-known messages that can be sent to the Mr Hyde (through hydePostJob)
enum hydeManagerMessages{
  HYDE_NEWSPACE=1,   //!< create a new address space
  HYDE_KILLSPACE,    //!< destroys an address space
  HYDE_KILLTHREAD,   //!< terminate a thread
  HYDE_MESSAGE=255,  //!< only 255 available message: bits 15..8 are for options
  HYDE_SIGNALWHENDONE=256, //!< Should we signal on the semaphore when done ?
  HYDE_EXTRAFLAGS=0xffff0000,
};

#define HYDE_EXTRA(x) (x<<16)

//! Synchronous call
/*! the job will be enqueued and completed before PostJob returns
 *  mrHyde cannot submit HYDE_SYNC jobs itself
 */
#define HYDE_SYNC NULL

//! Asynchronous call
/*! the job will be enqueued and carried out later. No way to know
 *  if it's done or not
 */
#define HYDE_NOWAIT ((void*) 0xffffffff)

//! Immediate call
/*! We're in mrHyde and still want a 'synchronous' processing, knowing
 *  what we're doing. Actually, we want a function call, not a queueing
 */
#define HYDE_NESTED ((void*) 0xfffffffe)

//! custom call
/*! jobs are enqueued and completed jobs signal the notifier. 
 *  the caller will later call WaitJobs to know if the complete
 *  transaction is done or not ...
 */
typedef struct hydeContext {
  kport_id notifier;
  int pending_ops;
} hydeContext;

static inline struct hydeContext hydeContextInit(void) { 
  return (struct hydeContext) {notifier:kpCreate(KPORT_BUSY), pending_ops:0};
}
static inline void hydeContextRelease(struct hydeContext *hc)
{
  if (hc && hc->notifier!=NIL_KPORT) kpRelease(hc->notifier);
  hc->notifier=NIL_KPORT;
}

typedef kStatus (hydeJob)(struct kMsg *job);

int hydeRegisterJob(char *name,hydeJob *job);
kStatus hydePostJob(int code, void* d0, void* d1, void* d2, hydeContext* hc);
kStatus hydeWaitJobs(hydeContext *hc);
void hydeUnregisterJob(char *name);


#define MAXPID 64

enum procErrors {
  PERR_NOPID=KERR_PROC, //!< no more PID available :(
  PERR_BADPID, //!< this PID has no attached process
  PERR_THREAD, //!< multithreading-related errors.
};

struct pcontext {
  kProcess *pnfoptr;
  kProcess pnfo;
};

extern struct kProcess sysProcess;

#endif
