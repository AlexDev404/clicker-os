/********************************************************************
 ** Structures and objects related to the events processing engine **
 **----------------------------------------------------------------**
 ** Declarations needed to *use* the EPE should be in sys/events.h **
 **----------------------------------------------------------------**
 ** Initial release: Pype@dec02                                    **
 ** Last change : Pype@16.06.03 : add "blocking events" filter     **
 ********************************************************************/

#include <sys/events.h>
#include <sys/mutex.h>

#ifndef __ECLASS_H
#define __ECLASS_H

#ifdef __OPTIMIZE__
#define private static __inline__
#else
#define private static
#endif

//! describe events priority
/*! events from a given priority class will only be handled when
 *  no more events from another class are available.
 */
typedef enum ePriority {
  EPRIO_KERNEL,
  EPRIO_SERVER,
  EPRIO_NORMAL,
  EPRIO_NICEST,
  EPRIO_NCLASSES,
  EPRIO_NOTHING_RUNNING=EPRIO_NCLASSES,
  EPRIO_MASK=7,
} ePriority;

//! additionnal options for eRegister.
typedef enum eOptions {
  EOPT_RESERVED=EPRIO_MASK+1, //!< EOPT_RESERVED < EPRIO_NCLASS
  EOPT_MASK=~(EOPT_RESERVED-1),
  EOPT_CREATE=EOPT_RESERVED*2, 
  /*!< if set, a missing key will be interpreted as a request for 
   *   creation of a new store with that key.
   */

  EOPT_OVERRIDE=EOPT_CREATE*2,
  /*!< if set, the handler will replace a older one if conflict occurs
   *   the principle of overriding is to split the old[ol,oh] into 
   *   old [ol,nl-1], new [nl,nh], old [nh+1,oh].
   */
} eOptions;
  

typedef struct eMsg {
  eId id; //!< the identification code for the event
  /*!< by looking up the identifier within the local event store,
   *   we will be able to find out the handler informations for
   *   the given event.
   */
  struct eMsg *next; //!< for events chaining
  dword data[2]; //!< a few bits for data inlining.
  /*! the purpose is to allow quick exchange of datas between programs.
   *  it could be (<x>,<y>,<clicked_object>), (<aspace>,<vaddr>) ... 
   *  or whatever we wish. 
   */
  union {
    kProcess *sender; //!< identifier of the sender process.
    /*!< beware this field! It will not be available once the event is
     *   dispatched by the thread. It is just used internally by the
     *   microkernel to enforce some access-rights.
     */
    struct eDefinition* def; //!< handler for this message
    /*!< once the event has been resolved, we could have to chain it
     *   and wait for the thread priority to get low enough to handle
     *   it. Therefore, we will keep track of the resolve result and
     *   keep camping until a dispatch is feasible.
     */
  } info;
} eMsg;

#define EQUEUE_EMERGENCY_SIZE 2
//#define EPRIO_CLASSES 4

typedef enum eQueueState{
  EQUEUE_ACTIVITY_MASK=0xff,
  EQUEUE_EMPTY=0,
  EQUEUE_ACTIVE=1,
  EQUEUE_EMERGENCY=2,

  EQUEUE_OPTIONS_MASK=0xff00,  
  EQUEUE_BYTHREAD=0x100, //!< the queue is thread-dedicated
  EQUEUE_BYCLASS=0x200,  //!< the queue is event class-dedicated
  EQUEUE_ALLOW_SPECIAL_SCHEDULING=0x400, 
  //!< the thread can be pushed in urgent queue by the scheduler.
} eQueueState;

//! every eMsg will be stored in an eQueue until a thread read them.
/*! eMsg should be stored in a cell-allocated microkernel area.
 *  Because we want the system to be as reliable as possible, 
 *  we want to ensure that it will always be possible to emit 
 *  kernel events, and we also wish that kernel events never
 *  get lost.
 */
typedef struct eQueue {
  kThread *owner; //!< the thread to be waken up when a message is added.
  struct eQueue *next; //!< the "active queues" list.
  eQueueState state;
  eMsg emergency[EQUEUE_EMERGENCY_SIZE]; 
  //!< a pre-allocated storage for kernel message
  /*!< this is used in case of "NOMEM" only. 
   *   the kernel message will then be added to the emergency[] array
   *   and the thread will be waken up.
   */
  
  //! counts emergency messages that are present.
  int ecount;
  eMsg *messages; //!< other "normal" message are here.
  /*! those message will be allocated through eventsCellProvider.
   */
  eMsg *tail; //!< where to push messages in the queue.
  kMutex lock;
} eQueue;



typedef enum eType {
  EVT_DROP=0, //!< if that event is received, it will just be dropped
  EVT_KERNEL, //!< the event will be processed by a callback kernel function
  EVT_OWNSTACK, //!< the event is delivered on a specific stack
  EVT_USERSTACK, //!< steals some place on the default user stack
  EVT_TYPEMASK=7,
  EVT_CHECKFIRST=8, //!< test the value of *active before calling ...
  EVT_NOCOPY=16, //!< discard copy of the message into the user space.
  /*!< this will boost up some message, but it can also lead the system
   *   to lack memory due to insane threads that don't check their messages.
   */
  EVT_PIDFILTER=32, //!< perform the PID filtering operation.
  /*!< Some events aren't welcome from the whole world. This flag informs
   *   the event processing engine that the "sender" field from the event
   *   message is to be checked with the 
   */
} eType;

typedef void (eFunction)(eId id, dword d1, dword d2);

//! informations needed to dispatch the event
typedef struct eHandler {
  eType type; //!< how should the event be processed ?
    
  eFunction* code; //!< the code to be called for the handler
  
  dword spointer; //!< if needed, the starting stack pointer
  word stackSeg;  //!< if needed too, the stack to be used.
  word dataSeg;
  word codeSeg;   //!< if needed, the code selector ...
} eHandler;



typedef struct eKey {
   eId from,to;  //!< event identifier
} eKey;

//! Informations stored for a registered event.
/*! These informations are grouped into a SET (avl) available from the
 *  process structure and located in the process' private memory. They're
 *  used for the decoding of the event by ePreprocess.
 */
typedef struct eDefinition{
  struct avlNode pointers;
  struct eKey key;
  word tss; //!< target thread
  eHandler handler; //!< handler address (code+segment)

  kPid senders; //!< defines which processes are allowed to send that event.
  /*!< note that it can be a group or a single process. If the pid appears
   *   to be a Group ID, then the event is allowed if its sender is a member
   *   of the /senders/ group.
   */


  byte *active; //!< where is the "active" flag
  /*!< for events which can be masked/unmasked frequently, the process
   *   can provide a pointer to a user-mode byte that will be used to
   *   signal whether the event should be blocked or handled. 
   *   User code just have to change that local variable to toggle the
   *   event handling status.
   */
 
  ePriority priority;
  

  word stack; //!< the stack that will handle the call.
  // todo: possibily miss a selector for the stack segment.
} eDefinition;

//! enqueue a message to a queue.
/*! special care should be taken for the return value if reliable 
 *  delivery is wished. Among others, a thread wakeup should be 
 *  enforced if the function returns E_EVT_EMERGENCY and a retry
 *  should be performed in case E_EVT_DROPPED.
 */
kError eEnqueue(eQueue *q, eId, dword, dword);


//! check for a emergency message and store it into target
/*! if there is no ememrgency message, the target is left 
 *  unmodified and the call returns "FAIL".
 */
kStatus eEmergency(eQueue *q, eMsg *target);

eMsg* eDequeue(eQueue *q);

#ifdef __LOG_EVENT_DROPS__
#define eDropped() getSysGlocals->thread->drops++
#else
#define eDropped() sign("dropping event");
#endif


//! The event store
/*! This is a set of [EID..EID] -> eDefinition that knows what should
 *  be done when an event is received.
 */

typedef struct eStore {
  struct kProcess *owner;
  struct avl_object *store;
  char *pname; //!< a small string describing why the store exists.
  eId mask;
  /*!< the mask can be used to quickly discard some events, classes, etc.
   */
  struct eStore *more;
  /*!< Event stores can be chained so that an event that can't be resolved
   *   using the head-store can be tested with further stores. This gives
   *   a facility to fall back to the default behaviour when a system 
   *   event were hooked and is now restored.
   */
  kMutex lock;
} eStore;


//! looks up the given event store and get the eDefinition that matches it.
/*! if the event eId hasn't been set up in that store or if it correspond to
 *  a handler that has not been activated (EVT_DROP or EVT_CHECKFLAG with the
 *  check byte left to 0), then NULL is returned.
 */
eDefinition* eResolve(eStore *,eMsg*);




#ifdef __EVENTS_MEMCPY__
/*! a resolved and pending event.
 *  This is for a 
 */
typedef struct eTask {
  struct eTask *next; //!< next pending event in the same priority class
  struct eDefinition* def; //!< the resolved definition for the event.
  eId id;
  dword data[2];
} eTask;
#endif

//! knows whether an id is blocked or not.
/*! blocking is performed as an INCLUDING interval.
 */
#define eBlockedId(block,id) (((block).from<=(id)) && ((block).to >= (id)))

#define eBlockedMsg(suffix, block, id) "blocked event %x [%x..%x]" suffix,(id), (block).from, (block).to

#define eBlockedSetup(block, f, t) do {(block).from=f; (block).to=t;} while(0)

#define eBlockedClear(block) eBlockedSetup(block,0,0);

typedef struct glocalEvents {
  dword magic; //!< just for the sake of debugging. Should be 'EVNT'

  /*  //< the controller to allocate events definition in this address space.
      struct cmControl* defs_allocator;
      struct eStore* store;
  */
  eProcVars *proc; //!< link to process-wide informations



  /*! allows blocking of event delivery if eBlockedId() is true.
   */
  struct {
    eId from, to;
    kMutex lock;    
  } block;
  eMsg *blocklist;    



  int pending_count; //!< how many events in the pending queues
  int nested; //!< how many events being processed
  dword *waitNotified; //!< the last event received while in eWait().
  ePriority curr_priority; //!< the priority of the current processed event if any
  /*!< must be initialized to EPRIO_NOTHING_RUNNING */
  eMsg* pending[EPRIO_NCLASSES*2];
  //!< stores pending messages for a given thread.
  /*! this has 2 pointer per priority class P : pending[P*2] is for
   *  the head of the list and pending[P*2+1] is for its tail ...
   */
  dword *saved_esp0; //!< saves the kernel stack pointer while processing a user-level event.
} glocalEvents;


kStatus eRegister(eId from, eId to, 
		  enum ePriority prio, 
		  struct eHandler *hndlr, char* key);

kStatus eSetQueue(struct kThread* owner, int clss);
kStatus eSend(struct kProcess *proc, eId id, dword d1, dword d2);
eId eWait(eId from, eId to,dword *data);

#endif
