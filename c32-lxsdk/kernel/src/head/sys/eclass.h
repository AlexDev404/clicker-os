#include <sys/events.h>
#include <sys/mutex.h>

#ifdef __OPTIMIZE__
#define private static __inline__
#else
#define private static
#endif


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
   *  or whatever we wish. If a response is expected, it would be
   *  wise to include the emitter's PID around here. There is no
   *  enforced PID field because most events will come from well-known
   *  process (servers)
   */
} eMsg;

#define EQUEUE_EMERGENCY_SIZE 2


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
  EVT_CHECKFLAG=8, //!< test the value of *flag before calling ...
} eType;


typedef struct eHandler {
  eType type; //!< how should the event be processed ?
    
  eFunction* code; //!< the code to be called for the handler
  
  dword spointer; //!< if needed, the starting stack pointer
  word stackSeg;  //!< if needed too, the stack to be used.
  word codeSeg;   //!< if needed, the code selector ...
  
  byte *flag;

} eHandler;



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
  eId mask;
  /*!< the mask can be used to quickly discard some events, classes, etc.
   */
  struct eStore *more;
  /*!< Event stores can be chained so that an event that can't be resolved
   *   using the head-store can be tested with further stores. This gives
   *   a facility to fall back to the default behaviour when a system 
   *   event were hooked and is now restored.
   */
} eStore;


//! looks up the given event store and get the eDefinition that matches it.
/*! if the event eId hasn't been set up in that store or if it correspond to
 *  a handler that has not been activated (EVT_DROP or EVT_CHECKFLAG with the
 *  check byte left to 0), then NULL is returned.
 */
eDefinition* eResolve(eStore *,eId);





/*! a resolved and pending event.
 */
typedef struct eTask {
  struct eTask *next; //!< next pending event in the same priority class
  struct eDefinition* def; //!< the resolved definition for the event.
  eId id;
  dword data[2];
} eTask;
  

//! events-related variables stored at thread level.
typedef struct eThreadVars {
  eQueue *queues; //!< all the active queues for that thread are here.
} eThreadVars;

typedef struct glocalEvents {
  //!< the controller to allocate events definition in this address space.
  struct cmControl* defs_allocator;
  struct eStore* store;
} glocalEvents;
