/*******************************************************************
 ** Structure For Clicker Threads
 ** 
 ** This is the main part of multithreading definitions :
 **  - kThread : is the structure that actually holds the threads 
 **              variables.
 **  - kThreadState : tells the state in which the thread is.
 **
 **----------------------------------------------------------------**
 ** Initial Release : pype @ a long time ago.                      **
 ** Last Change : Pype @ 21.06.03 : making EVENTS and XLR8 default **
 ** pype - 28.01.04 : transfer hydeContext along threadKill, etc.  **
 *******************************************************************/

#ifndef __THREAD_H
#define __THREAD_H

#ifdef __IA32__
#include <x86/tss.h>
#else
#error "unknown task structure."
#endif

#include <glocals.h>
#include <sys/error.h>
#include <sys/process.h>
#include <sys/mutex.h>
#include <koLib/avlnode.h>
#include <sys/events.h>
#include <sys/ports.h>

#define DBTSS 8192
//! tells the state in which the thread is, i.e. if it's eligible for CPU.
/*! in addition to the "pure state" information (through KT_STATEMASK),
 *  we also have events information and a few extra flags
 *<pre>
 *           8   7   6   5   4   3   2   1   0
 *  +--//--+---+---+---.---v---v---+---v---v---+
 *  |XX  XX|own|KIL|XXX XXX| events|  state    |
 *  +--//--+---+---+-------+-------+-----------+
 *</pre>
 */
typedef enum kThreadState {
  KT_BUILDING, //!< the thread is under construction, it cannot be activated
  KT_READY,    //!< the thread is waiting for a CPU.
  KT_RUNNING,  //!< the thread is running on a CPU.
  KT_SLEEP,    //!< thread waiting for a semaphore, etc.
  KT_ZOMBIE,   //!< thread waiting to be terminated. 
  /*!< that state is used when you want to keep informations about killed 
    thread, for instance for debugging purposes
  */
  KT_STATEMASK=7, //!< mask that only keep the thread state

  KT_NOEVENT=0,          //!< no event is pending
  KT_PENDINGEVENT=8,     //!< some events wait to be processed by the thread
  KT_PROCESSINGEVENT=16, //!< we're processing some events.
  KT_EVENTMASK=24,


  KT_KILLING=128, //!< the thread should kill itself asap.
  /*!< this flag is set when a threadKill() attempt is blocked by the shield
   * mechanism. It's read at each threadUnshield() to re-trigger the kill 
   * attempt when the shield counter reaches 0 again ...
   */

  KT_TSSOWNER=256, //!< the thread owns its TSS.
} kThreadState;

//! the thread identifier within a process.
typedef word threadID_t;

//! structure of the thread "lastchance" function.
/*! the resumer is a function that is invoqued by a killer thread to remove
 *  the killed thread from some wait item properly. It allows clean destruction
 *  of a thread even if it's in a KT_SLEEP state.
 */
typedef kStatus (ktResumer)(void*,struct kThread*);


//----------------------------------------------------------------------------
//! thread descriptor.
/*! 
 * Defines the general structure for a native thread.
 * The thread contains 
 * - identification informations (ID, pointers in the process set of threads)
 * - scheduler informations (queueing, quantum, ...)
 * - events processing informations
 * - pointers to some related resources like process structure, glocals, etc.
 * - a place to store the CPU context (if __XLR8__ defined)
 *///-------------------------------------------------------------------------
typedef struct kThread {
  //! pointers to put the thread in its process' set of threads.
  /*! this _MUST_ be the first field due to AVL organisation.
   */
  struct avlNode _avl_pointers; 

  //! thread identifier. Highest bit is for TSS owner encoding
  /*! it's used as a key in the process' set (and thus offers a TSS-to-kThread
    mapping). Complete thread identifier will be <pid>.<tid>. This offers us
    up to 65536 threads per process.
  */
  threadID_t id; 


  //--- identification ---------
  kPid pid;                     //!< PID of the owner process
  kProcess *pnfo;              //!< infos structure for the owner process.
  struct kGlocals *glocals;    //!< localize user-level glocals, USS-relative
  struct sysGlocals *sg;       //!< localize system glocals.
  //--- resources -------------
  struct moObject *ustack;   //!< memory object controlling the main stack
  struct moObject *sstack;   //!< memory object controlling the system stack
  ia32Tss *ptrTss;           //!< pointer to the actual TSS structure.

  //! segment selector for the "main" stack.
  /*! watch out: the TSS of a thread is likely to be changed everytime a 
   *   stack or task switch occurs, so that it reflects the effective TSS that
   *   actually runs the thread.
   */
  word stack;

  //--- XLR8 additionnal fields.
  kCpuCtx cpuState;           //!< stored cpu state.
  word TSS_ID;               //!< identifier of the actual TSS.

  unsigned sched_stat_save;  //!< we need this in schedAccess :-/


  //--- dispatching ------------
  int quantum;    		//!< remaining time for the thread
  struct kThread *prev, *next;  //!< pointers in the wait queue.
  kThreadState stat;		//!< thread state
  void *waitItem;		//!< item we're waiting on (NULL in ready/run state)
  ktResumer *resume;            //!< function to unlock the thread
  int shield;			//!< protection level against threadKill()s
  struct kDispatcher *dispatch; //!< processor running the thread

  struct eThreadVars events;
  //--- events -------------
  struct kThread *e_prev, *e_next;
  kMutex e_lock; //!< synchronize access to the events list

  unsigned replyPort;
  struct kHolder mbox;

} kThread;


//! these flags defines which field of the ktInit structure are valid.
/*! this allows threadCreate() to know which parameters are set and 
 *  which should use default values. Kind of C implementation of ctor overload
 */
typedef enum ktFlags {
  KT_NONE,
  KT_DATA=1,          //!< we give the data segment
  KT_CODE=2,          //!< we give the code segment 
  KT_STACK=4,         //!< we give the stack segment
  KT_STACKSIZE=8,     //!< we give the size of stack
  KT_GLOCALSIZE=16,   //!< we give the size of addition user-level glocals
  KT_LEVEL=32,        //!< we give the running level of the thread
  KT_STACKMINSIZE=64, //!< we give the amount of physical memory to be allocated.
  KT_MAKECPUSTATE=128,//!< request threadCreate to build a separated TSS for the thread.
} ktFlags;

//! structure used for extra parameters.
/*! only the fields which flag is set are interpreted. 
 */
typedef struct ktInit {
  //! data segment. Default is kProcess.defData

  word datasel,codesel;  //!< code segment. Default is kProcess.defCode
  /*!< note that we don't trust the RPL part of these selectors: they'll
   *  be overridden with the detected priviledge level.
   */
  struct moObject *stack; //!< explicit stack object.
  /*!< we won't use the STAK memory class to create the main stack, but
   *   directly use that stack object. If this parameter is given, then
   *   stacksize and minsize are useless.
   */
  int stacksize; //!< virtual size for the main stack.
  /*!< defines the address range's width to be allocated for the stack.
   *if not provided, we'll use a heuristic size depending on the 
   * level : DPL0 thread get a 8K stack, DPL1 thread get a 16K stack
   * and other thread get a 64K stack
   */
  int minsize; //!< physical size for the stack 
  /*!< define the amount of physical memory to be given to the stack
   *   (expressed in amount of 4K pages).
   *   depending on the memory class used, the rest of the stack will
   *   be in auto-allocation mode.
   *   Note that auto-allocation can't be used for kernel stacks.
   *
   *   Default is to allocate physical memory for the whole stack.
   */ 
  int glocalsize; //!< how much space should be reserved for user-level glocals
  /* we don't count the kernel-known system glocals like errno, but only
   * program-specific glocals.
   * Default is 0.
   */

  byte level; //!< DEPRECATED.
} ktInit;


enum kThreadError {
  KTE_CODE=PERR_THREAD,  //!< code segment is not valid
  KTE_TSS,             //!< no more selectors to make a TSS.
  KTE_EVENT_NOMEM, //!< not enough memory to create an event message :(
  /*!< internal use only */
  KTE_EVENT_EMERGENCY, //!< the event has been tagged "emergency"
  KTE_EVENT_DROPPED, //!< the event has been dropped.
  KTE_EVENT_NOEVENT, //!< there's no event to terminate.
  KTE_EVENT_BADRANGE, //!< the event cannot be registered.
  KTE_EVENT_NOSTORE, //!< no store can be found for registration.
};


#ifndef __MODULE_HELPER__
//extern struct kdsClient* SchedulerClient;
#ifndef __MODULE__
void farCall(dword offset, word segment);
void threadTerminate(kThread *me);
kThread *threadCreate(kProcess *pnfo,void *entry,
		      ktFlags present, ktInit *params);
void threadShield();
void threadUnshield();
kStatus threadKill(threadID_t id,hydeContext *hc);
#endif
#endif
/* -- those are now defined in api/kthread.api
  enum scheduler_methods{
  S_ACTIVATE=1,S_SUSPEND,S_RESCHED,S_EVENT,
  };
  #define threadActivate(kTh) kdsInvoque(SchedulerClient,S_ACTIVATE,kTh)
  #define threadEvent(kTh) kdsInvoque(SchedulerClient,S_EVENT,kTh)

  #define threadSuspendAny(kTh) kdsInvoque(SchedulerClient,S_SUSPEND,kTh)
  #define threadResched() kdsInvoque(SchedulerClient,S_RESCHED,NULL)
*/
#define threadSuspend() __SYS__SCHEDULER_DEFAULT_PREFIX(SuspendAny)(NULL)
typedef void (threadEntryPoint)();
typedef kThread *(threadCtor)(threadEntryPoint *entry);
kStatus threadContext(kProcess *pnfo, arch_CpuState *to, int extra);

#ifdef __KDS_H
#define threadTemplate(str) ((threadCtor*) _kds_("system.templates.thread",str).ptr)
#endif

#ifdef __MULTIPROCESSORS_SUPPORT__
#define threadSetFlag(th,flag) asm volatile("lock; orl %1,%0"::"m"(th->stat),"g"(flag))
#else
#define threadSetFlag(th,flag) (th)->stat|=flag
#endif
#endif
