/****************************************************************
 ** Kernel-activity Tracking System.                           **
 **------------------------------------------------------------**
 ** This will allow us to safely restore allocated resources in**
 ** case of failure, exceptions, etc.                          **
 **------------------------------------------------------------**
 ** Initial release : pype@24.08.04                            **
 ***************************************************************/

#ifndef __TRACKING_H
#define __TRACKING_H

#include <koLib/list.h>
#include <koLib/strbuff.h>

#include <x86/tracking.h>

typedef kStatus (kResumeFct)(void* item);

//! internal representation of data passed to kaPushUndo()
/*! we hijack the cell allocator for this purpose, this is 
 *  why we have a union with a koList...
 */
typedef union kOperation {
  koList l;
  struct {
    void *item;
    kResumeFct *fct;
  } d;
} kOperation;

//! how to recieve information while the action is running
typedef void kaLogListener(kError errno, unsigned size, char* msg);

//! describes the running action
/*! each action collects informations about what has to be undone
 *  in case of failure, especially for procedures that involve plugins
 *  that need 'custom' undo actions.
 */
typedef struct kAction {
  struct kAction *prev; //!< if existing, the action that triggered this one
  enum kaFlags {
    KACTION_NESTED=1,   //!< we're re-using the parent's log&listen config.
    KACTION_ABORTSTATE=2, //!< the kAction has 'abort' state defined.
    KACTION_ABORTED=4,
  } flags;
  char *pname;          //!< a pretty name if we need to say 'cancelled'
  unsigned serial;      //!< serial number for the action.
  koList *undo;         //!< the list of kResumer's to be called if cancelled.
  koList *cleaner;      //!< the list of kResumer's to be called when completed.
  void *object;         //!< the 'master object' for the action.
  char *_class;         //!< a pointer that identifies the 'type' of object
  /*!< the _class is usually a structure/function name or whatever the
   *   push_undo can consult to see if the top object is what it expect
   *   to be so that it can consult/alter the object's state in some way
   */

  kStringBuffer *logger; //!< receives all reported steps for later check
  kaLogListener *listen; //!< immediately processes steps messages.
  struct cpuTrackState *abort;
} kAction;

void kSetAction(struct kAction *action, char *pname);
void kaThrow(kAction *toLog);
kStatus kaCatch(kAction *toLog,struct cpuTrackState *cts);

//! removes the current action, execute cleaners and discards the whole undo list
/*! notice that 'completing' the list does *not* call any of the
 *  'undo' operations. It does, however, free memory used by the
 *  list.
 */
void kCompleteAction(void);

//! removes the current action after having undone all actions.
/*! actions are undone in reverse order (last inserted, first
 *  called.
 *  \return the new current action.
 */
kAction* kCancelAction(void);

//! report a step in the action
void kaStep(char* format, ...);

void kaDumpLog(struct kAction*action);


#ifndef __EXPORTS_C
#include <sys/thread.h>

static inline void kaSetListener(kStringBuffer *storage, kaLogListener *fct)
{
  struct sysGlocals *sg=getSysGlocals();
  sg->action->logger=storage;
  sg->action->listen=fct;
}

//! attach a master object to the current action
/*! you should only call this if an action has been defined.
 */
static inline void kaSetObject(void *object, char *_class) {
  struct kAction *act=getSysGlocals()->action;
  act->object=object;
  act->_class=_class;
#ifdef __PARANOIA__
  log(KLOG_DEBUG,0,"attach object %x of class '%s' to action %s", 
      object, _class, act->pname);
#endif
}

//! scans the 'current actions' stack for an object of a given class
static inline void* kaGetObject(void *_class) {
  struct kAction *act=getSysGlocals()->action;
  for (;act;act=act->prev) {
    if (act->_class==_class) return act->object;
  }
  return NULL;
}

//! adds an operation to the 'undo list' of the current action.
/*! you should only call this if an action has been defined.
 *  attempt to push undo regardless of whether an action is
 *  defined will result in NullPointer errors.
 */
static inline void kaPushUndo(void *item, kResumeFct *resume) {
  struct sysGlocals *sg=getSysGlocals();
  koList *operation=lCons(item,(koList*)resume);
  sg->action->undo=lCons(operation,sg->action->undo);
}

//! adds an operation to the 'cleanup list' of the current action.
/*! same restrictions as kaPushUndo
 */
static inline kOperation* kaPushCleaner(void *item, kResumeFct *resume) {
  struct sysGlocals *sg=getSysGlocals();
  kOperation *op=(kOperation*)lCons(0,0);
  op->d.item=item;
  op->d.fct=resume;
  sg->action->cleaner=lCons(op,sg->action->cleaner);
  return (kOperation*)op;
}

//! adds an error message to the list. The message will simply
/*! be logged if the action is cancelled. the message is not
 *  disposed (assuming static string or stringbuffer is used)
 *  
 *  Due to co-hosting with undo actions, only 4095 first 
 *  error codes are available.
 */
static inline void kaPushError(int erno, const char *message) {
  struct sysGlocals *sg=getSysGlocals();
  if (erno<PG_SIZE) {
    koList *operation=lCons((void*)erno,(koList*)message);
    sg->action->undo=lCons(operation,sg->action->undo);
  }
}

//! returns the current action.
static inline struct kAction* kGetAction(void)
{
  return getSysGlocals()->action;
}

//! removes the current action from the stack
/*! WARNING: this does *not* automagically free the undo list nor
 *  does it call any of the 'undo' operations. If the undo list is
 *  not empty, it will simply be lost.
 */
static inline struct kAction* kDropAction(void)
{
  struct sysGlocals *sg=getSysGlocals();
  struct kAction *act=sg->action;
  if (act) sg->action=act->prev;
  return act;
}
#endif

#endif
