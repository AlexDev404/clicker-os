#ifndef __EVENTS_H
#define __EVENTS_H
/****************************************************************
 ** declaratins needed to call the EVENTS api.                 **
 **------------------------------------------------------------**
 ** eRegister(from,to, priority, handler, [key])               **
 ** eSetQueue(kThread owner, class)                            **
 ** eSend(kProcess target, id, data1, data2)                   **
 ** eWait(from, to, data[2])                                   **
 ** eBlock(from, to)                                           **
 **------------------------------------------------------------**
 ** initial release : pype@somewhere around january'2003       **
 ** last change : pype@06.08.03 -- importing API functions     **
 ***************************************************************/
#include <koLib/avlnode.h>
#include <sys/process.h>

#error "this code is using deprectated EVENTS kpi. please update to <sys/ports.h>"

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

#define E_NO_PREPROCESS FAIL
#define E_DO_PREPROCESS SUCCESS

typedef enum eId{
  EID_NOEVENT   =0, //!< the null event id is kept for "no event" purpose.
  EID_TYPEMASK  =0x80000000, //!< Identify the type of the event
  EID_WELLKNOWN =0,          //!< system-defined event 

 /*!<
  * In case of a well-known event, we need to know its class and its sub-id
  * the class will be used to select the eQueue that will receive the
  * event
  */

  EIDW_CLASSMASK=  0x70000000, //!< event class. 0 is reserved for kernel.
  EIDW_IDMASK   =  0x00ffffff, //!< identifier (16 Mevents)
  

  EID_CUSTOM    =  0x80000000, //!< thread-targetted event
  /*!<
   * In case of a custom (thread-defined) event, we need to know the ID of the
   * target thread (its TSS value to be resolved in the process' threads tree)
   * and the sub-id (seqno within the thread)
   */
  EIDC_TSSMASK  =  0x1fff0000, //!< target thread
  EIDC_IDMASK   =  0x0000ffff, //!< local (within a thread) identifier
  EIDC_GLOBAL   =  0x40000000, //!< globally allocated thread targetted event
  EIDC_TLOCAL   =  0x00000000, //!< thread allocated and targetted event.

  EID_PRIORITYMASK=0xf0000000, //!< event priority bits.
} eId;

#define eCUSTOM(tss,id) EID_CUSTOM|(((int)tss<<16))|(EIDC_IDMASK&(id))
#define eSYSTEM(clss,id) EID_WELLKNOWN|((clss<<24)&EIDW_CLASSMASK)|((id)&EIDW_IDMASK)

//! events-related variables stored at thread level.
typedef struct eThreadVars {
  struct eQueue *queues; //!< all the active queues for that thread are here.
  struct eQueue *custom; //!< queue for the custom events that thread generates
  short UID; //!< used for internal events allocation.
} eThreadVars;

typedef struct eProcVars {
  //! the controller to allocate events definition in this address space.
  /*! this field will be cached by every glocalEvents structure in the 
   *  threads.
   */
  struct cmObject* defs_allocator; 
  //! events definition store.
  /*! this field will be cached by every glocalEvents structure in the 
   *  threads.
   */
  struct eStore* store;


  //! class-based queues for the process.
  /*! every queue may be owned by a separate thread, if we wish so.
   */
  struct eQueue* queues[8];
} eProcVars; 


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

  EOPT_REUSE=EOPT_OVERRIDE*2,
  /*!< if set, an already registered event is not an error, we just
   *   reuse its definition.
   */
} eOptions;

kStatus eRegister(eId from, eId to, 
		  enum eOptions opts, 
		  struct eHandler *hndlr, char* key);

kStatus eSetQueue(struct kThread* owner, int clss);
kStatus eSend(struct kProcess *proc, eId id, dword d1, dword d2);
eId eWait(eId from, eId to,dword *data);
void eBlock(eId from, eId to);
 
#endif
