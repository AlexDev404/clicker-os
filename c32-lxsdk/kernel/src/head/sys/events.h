#ifndef __EVENTS_H
#define __EVENTS_H

#include <koLib/avlnode.h>

typedef enum eId{
  EID_TYPEMASK  =0x80000000, //!< Identify the type of the event
  EID_WELLKNOWN =0,          //!< system-defined event 

 /*!<
  * In case of a well-known event, we need to know its class and its sub-id
  * the class will be used to select the eQueue that will receive the
  * event
  */

  EIDW_CLASSMASK=0x70000000, //!< event class. Class #0 is reserved for kernel.
  EIDW_IDMASK   =0x00ffffff, //!< identifier (16 Mevents)
  

  EID_CUSTOM    =0x80000000, //!< thread-defined event
  /*!<
   * In case of a custom (thread-defined) event, we need to know the ID of the
   * target thread (its TSS value to be resolved in the process' threads tree)
   * and the sub-id (seqno within the thread)
   */
  EIDC_TSSMASK  =0x1fff0000, //!< target thread
  EIDC_IDMASK   =0x0000ffff, //!< local (within a thread) identifier
  EIDC_PRIORITY =0x60000000, //!< event priority

  EID_PRIORITYMASK=0xf0000000, //!< event priority bits.
} eId;

#define eCUSTOM(tss,id) EID_CUSTOM|(((int)tss<<16))|(EIDC_IDMASK&id)
#define eSYSTEM(clss,id) EID_WELLKNOWN|((clss<<24)&EIDW_CLASSMASK)|(id&EIDW_IDMASK)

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
  struct cmControl* defs_allocator; 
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
#endif
