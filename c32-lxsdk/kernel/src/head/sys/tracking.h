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

//! structure of the thread "lastchance" function.
/*! the resumer is a function that is invoqued by a killer thread to remove
 *  the killed thread from some wait item properly. It allows clean destruction
 *  of a thread even if it's in a KT_SLEEP state.
 */
typedef kStatus (kResumeFct)(void*,struct kThread*);

//! take the recovery point (see kRecovery)
/*! the cancel function will have the same argument convention as the
 *  supposed-to-work function that calls krSetup().
 */
typedef kStatus (kCancelFct)();

//! descriptor for a 'recovery point'
/*! these descriptors are chained each time a new "action" that
 *  can be recovered is initiated.
 *  In case of a failure, kCancel() is called, which will release
 *  all the assigned resource until the 'firstres' is reached and
 *  then call the 'cancel()' code.
 */
typedef struct kRecovery {
  struct kRecovery *prev;
  unsigned firstres;
  void* stackbase;
  kCancelFct *cancel;
} kRecovery;

//! before the cancel() is called, each resumer is invoked.
typedef struct kResumer {
  void* item;
  kResumeFct *resume;
} kResumer;

//! and now the 'real tracker' structure
typedef struct kTracker {
  unsigned free;       //!< the first free slot in the res array
  kRecovery *recovery; //!< the currently set-up recovery point.
  kResumer res[0];
} kTracker;


#ifdef __IA32__
#include <x86/tracking.h>
#endif




//! declares kr as the new recovery point, using cancel.
/*! the recovery point is chained and values filled appropriately
 */
static inline void krSetup(kRecovery* kr, kCancelFct *cancel)
{
  kr->prev =     __kr_get_point();
  kr->firstres=  __kr_get_index();
  kr->stackbase= __kr_get_stack();
  kr->cancel=    cancel;
  __kr_set_point(kr);
}

//! everything went fine. Remove the top recovery point
/*! all resumers installed since this recovery point are
 *  automatically discarded.
 */
static inline void krCommit(void)
{
  kRecovery *kr=__kr_get_point();
  __kr_set_index(kr->firstres);
  __kr_set_point(kr->prev);
}


//! install a resumer for an item.
static inline void* kr(void* item,kResumeFct *fct)
{
  unsigned idx=__kr_get_index();
  __kr_set_resume(idx,item,fct);
  __kr_increment_index();
  return item;
}

#endif
