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

typedef kStatus (kResumeFct)(void* item);


//! internal representation of data passed to kaPushUndo()
/*! we hijack the cell allocator for this purpose, this is 
 *  why we have a union with a koList...
 */
typedef union operation {
  koList l;
  struct {
    void *item;
    kResumeFct *fct;
  } d;
} kOperation;


//! describes the running action
/*! each action collects informations about what has to be undone
 *  in case of failure, especially for procedures that involve plugins
 *  that need 'custom' undo actions.
 */
typedef struct kAction {
  struct kAction *prev; //!< if existing, the action that triggered this one
  char *pname;          //!< a pretty name if we need to say 'cancelled'
  koList *undo;         //!< the list of kResumer's to be called if cancelled
  void *object;         //!< the 'master object' for the action.
  char *_class;         //!< a pointer that identifies the 'type' of object
  /*!< the _class is usually a structure/function name or whatever the
   *   push_undo can consult to see if the top object is what it expect
   *   to be so that it can consult/alter the object's state in some way
   */
  void* log[2]; //!< these pointers are for the log system.
  /*!< the log[] pointers are opaque to kAction itself, it just helps the
   *   logger to keep track of log entries related to the action. We 
   *   simply guarantee that they'll be NULL for a new SetAction and
   *   that the log will be notified on Discard/Cancel if the log[]
   *   pointers are no longer NULL.
   */
} kAction;

//! this defines a new 'current action' descriptor.
/*! the current action has no 'undo' operation and chains back to
 *  the former current action.
 */
static inline void kSetAction(struct kAction *action, char *pname) {
  struct sysGlocals *sg=getSysGlocals();
  action->prev=sg->action;
  action->pname=pname;
  action->undo=NULL;
  action->_class=NULL;
  action->log[0]=NULL; action->log[1]=NULL;
#ifdef __PARANOIA__
  log(KLOG_DEBUG,0,"starting action %s as %x in thread %x",pname, action, sg->thread);
#endif
  sg->action=action;
}

#include <sys/thread.h>

//! attach a master object to the current action
/*! you should only call this if an action has been defined.
 */
static inline void kaSetObject(void *object, char *_class) {
  struct sysGlocals *sg=getSysGlocals();
  sg->action->object=object;
  sg->action->_class=_class;
#ifdef __PARANOIA__
  log(KLOG_DEBUG,0,"attach object %x of class '%s' to action %s", 
      object, _class, sg->action->pname);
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

//! adds an error message to the list. The message will simply
/*! be logged if the action is cancelled. the message is not
 *  disposed (assuming static string or stringbuffer is used)
 *  
 *  Due to co-hosting with undo actions, only 4095 first 
 *  error codes are available.
 */
static inline void kaPushError(int erno, char *message) {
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
#ifdef __PARANOIA__
  log(KLOG_DEBUG,0,"action %s (%x) completed",act?act->pname:"<noaction>",act);
#endif
  if (act) sg->action=act->prev;
  return act;
}

//! removes the current action and discards the whole undo list
/*! notice that 'discarding' the list does *not* call any of the
 *  'undo' operations. It does, however, free memory used by the
 *  list.
 */
void kDiscardAction(void);


//! removes the current action after having undone all actions.
/*! actions are undone in reverse order (last inserted, first
 *  called.
 */
void kCancelAction(void);

#endif
