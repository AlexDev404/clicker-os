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

#define eCUSTOM(tss,id) EID_CUSTOM|((tss<<13)&EIDC_TSSMASK)|(EIDC_IDMASK&id)
#define eSYSTEM(clss,id) EID_WELLKNOWN|((clss<<24)&EIDW_CLASSMASK)|(id&EIDW_IDMASK)

enum eFlags {
  EF_NORMAL=0, //!< the event is to be processed by a user-level program
  EF_KERNEL=1, //!< the event is to be processed by the kernel itself.
};

typedef void (eFunction)(eId id, dword d1, dword d2);


//! Informations stored for a registered event.
/*! These informations are grouped into a SET (avl) available from the
 *  process structure and located in the process' private memory. They're
 *  used for the decoding of the event by ePreprocess.
 */
typedef struct eDefinition{
  struct avlNode pointers;
  eId from,to;  //!< event identifier
  word tss; //!< target thread
  byte flags; //!< additionnal flags
  byte priority; //!< event priority
  farptr handler; //!< handler address (code+segment)

  word stack; //!< the stack that will handle the call.
  // todo: possibily miss a selector for the stack segment.
} eDefinition;

//! one entry describing a not-yet-processed event
/*! (as stored in the event queue).
 *  \obsolete: use eMsg instead.
 */
typedef struct eRequest {
  struct eRequest *next; //!< next entry
  eId id; //!< identifier of the requested event
  dword data[2];
  //!< just 64 bits of datas carried with the event id.
  /*!< could be the x/y coordinates of a click + the identifier of the clicked
   * object, the keyboard scan code, the timer identifier, ... whatever you
   * want.
   */
} eRequest;

//! events-related variables stored at thread level.
typedef struct eThreadVars {
  eQueue *queues; //!< all the active queues for that thread are here.
} eThreadVars;


//! structure of a pending event to be stored at the thread
/*! \obsolete: use eTask instead.
 */
typedef struct ePending{
  struct ePending *next;
  //? struct ePending *nextClass; // for quick browsing through classes, if needed
  int class; //!< identifies the event 'priority' on other events.
  struct eDefinition *def; //!< identifies the target handler
  // todo: add 2 dwords of arguments so that an event can carry
  // the x/y coordinates of a click + the identifier of the clicked object.
} ePending;
#endif
