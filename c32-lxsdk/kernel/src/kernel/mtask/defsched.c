/**************************************************************
 ** Default Scheduler                                        **
 **----------------------------------------------------------**
 ** Provides the "sys.scheduler" service that start, suspend **
 ** (etc) a thread                                           **
 **----------------------------------------------------------**
 ** Initial release : Pype - 17.04.01                        **
 ** Pype - 10.06.02 - updated for XLR8 architecture.         **
 ** PYpe - 10.03.03 - added the "event" command.             **
 ** Pype - 04.02.05 - we no longer allow "event" when thread **
 **                    is ready.                             **
 *************************************************************/
@plugin "client.pl"
using "sys.scheduler":events as thread;

#include <sys/sched.h>
#include <sys/mutex.h>

#include "noexport.h"

kMutex schedulerLock;


//----------------------------------------------------------------
//! Internal function - put a thread back in wait queues.
/*! This function is given to the dispatcher so that it can 
 *  process outgoing threads itself.
 *///-------------------------------------------------------------
void _defaultPushBack(kThread *it)
{
  enter(DBSCHED|DBINT/*|DBSYNC*/,"mk-scheduler::defaultPushBack");
  kSysLock(&schedulerLock);

  /* we do not allow time accumulation even for nice threads */
  it->quantum=0;


  /** XLR8: select the TSS for that thread 
   **/
  if (!(it->stat & KT_TSSOWNER)) {
    it->TSS_ID=it->pnfo->cpuState[sysDispatcher.cpuId].sel;
    it->ptrTss=it->pnfo->cpuState[sysDispatcher.cpuId].ptr;
  }

#ifdef __PARANOIA__
  /** detects thread that are activated with 'unusual' states.
   *  among others, it logs the very first use of the thread
   * (state was KT_BUILD) and threads that have something 
   * events-related.
   */
  if ((it->stat&~KT_TSSOWNER)!=KT_SLEEP && 
      (it->stat&~KT_TSSOWNER)!=KT_RUNNING)
    log(KLOG_LOG,0,"pushback: target thread has unusual state\n"
	" --> %4x.%4x - state=%x",it->pnfo->pid,it->id,it->stat);
#endif  

  it->next=NULL;
  it->stat=(it->stat&~KT_STATEMASK)|KT_READY;
  {
    kThread **queue=NULL;
    if (it->schedvars[0]>=2) {
      sign("pushback: thread %4x.%4x is nice enough to get urgent status",
	   it->pnfo->pid,it->id);
      queue=&sysDispatcher.urg;
      it->schedvars[0]=0;
    } else {
      queue=&sysDispatcher.queue;
    }
    if (*queue) {
      kThread *tail=(*queue)->prev;
      sign("queuing %x after %x",it->TSS_ID,tail->TSS_ID);
      tail->next=it;
      it->prev=tail;
      sign("(current=%x, queue=%x)\n",sysDispatcher.curr, *queue);
      (*queue)->prev=it;
    } else {
      sign("starting a new queue for %x...",it);
      it->prev=it;
      *queue=it;
      sign("(current=%x, queue=%x)\n",sysDispatcher.curr, *queue);
    }
  }
  kSysUnlock(&schedulerLock);
  leave();
}

/*! \addtogroup threads
 * \see kds://services.sys.scheduler:default
 * @{
 */

server "sys.scheduler" {
  implements events {
     //------------------------------------------------------------------
     //! reschedules a thread
     /*! the "PushBack" function is normally given by the scheduler
      *  The dispatcher has a default pushback function that is used with
      *  this minimalistic scheduler
      *///---------------------------------------------------------------
    method activate(void *sdata, message m) {

      kThread *it=m->t;
      sign("activating %4x.%4x (nice=%i)",
	   it->pnfo->pid,it->id,it->schedvars[0]);
      if ((it->stat&KT_STATEMASK)==KT_READY)
	log(KLOG_WARNING,0,"ignoring attempt to activate a READY thread %4x.%4x",
	    it->pnfo->pid,it->id);
      else _defaultPushBack(it);
      return KDSE_OK;
    }

     //------------------------------------------------------------------
     //! schedules a thread in the "emergency" queue.
     /*! the state of the thread will be turned to "KT_PENDINGEVENT" and
      *  the e_prev/e_next pointers are used, leaving the "normal" prev/next
      *  pointers free for another usage.
      *  Threads that were already in an 'emergency' queue are dropped
      */
    method event(void *sdata, message m) {
      kStatus ok=FAIL;
      kThread* it=m->t;
      enter(DBSCHED,"scheduler::event");
      
      kSysLock(&schedulerLock);
      
#ifdef __PARANOIA__
      log(KLOG_DEBUG,0,"scheduler.event: event request for thread %4x.%4x",
	  it->pnfo->pid,it->id);
#endif    
      
      /** XLR8: select the TSS for that thread 
       **/
      if (!(it->stat & KT_TSSOWNER)) {
	if (it->TSS_ID!=it->pnfo->cpuState[sysDispatcher.cpuId].sel)
	  log(KLOG_DEBUG,0,"setting TSS_ID to %4x for thread %x",
	      it->pnfo->cpuState[sysDispatcher.cpuId].sel,it);
	it->TSS_ID=it->pnfo->cpuState[sysDispatcher.cpuId].sel;
	it->ptrTss=it->pnfo->cpuState[sysDispatcher.cpuId].ptr;
      }

      if (sysDispatcher.urg) {
	kThread *tail=sysDispatcher.urg->prev;
	sign("queuing %x after %x",it->TSS_ID,tail->TSS_ID);
	tail->next=it;
	it->prev=tail;
	sign("(current=%x, queue=%x)\n",sysDispatcher.curr, sysDispatcher.urg);
	sysDispatcher.urg->prev=it;
      } else {
	sign("starting a new queue for %x...",it);
	it->prev=it;
	sysDispatcher.urg=it;
	sign("(current=%x, queue=%x)\n",sysDispatcher.curr, sysDispatcher.urg);
      }
  
      if (it->next == it) {
	log(KLOG_PANIC,0,"introduced a loop on %4x.%4x (state=%2x)",
	    it->pnfo->pid, it->id, it->stat);
	fatal("urgent threads");
      }
      
      //#ifdef __PARANOIA__
      log(KLOG_DEBUG,0,"enqueued event thread Q[%4x] %4x<%4x>%4x",
	  (sysDispatcher.urg?sysDispatcher.urg->id:0),
	  ((it && it->prev)?it->prev->id:0),
	  (it?it->id:0),
	  ((it && it->next)?it->next->id:0));
      //#endif
      ok=SUCCESS;
    fail:
      kSysUnlock(&schedulerLock);
      return intleave(KDSE_OK);
    }


     //-----------------------------------------------------------------
     //! make the thread sleep 
     /*! if t==NULL, we suspend the current thread
      *  if t!=NULL, this call removes a thread from the dispatcher  
      *  wait queue where it lies.
      *///--------------------------------------------------------------
    method suspendAny(void *Sdata, message m) {
      kThread *t=m->t;
      enter(DBSCHED,"mk-scheduler::suspend");
      if(t) {
	sign("remote-suspend detected. state=%x\n",t->stat&KT_STATEMASK);
	if ((t->stat&KT_STATEMASK)==KT_READY) {
	  kSysLock(&schedulerLock);
#ifdef __PARANOIA__
	  log(KLOG_LOG,0,"unlinking remote thread %x(n=%x,p=%x)\n"
	      "sysDispatcher.queue=%x",
	      t,t->next,t->prev,sysDispatcher.queue);
	  _dumpQueue(&sysDispatcher);
#endif
	  /** a ready thread can be
	   *   - at the end of a queue (t->next == NULL), in which case one
	   *     of dispatch.queue->prev or dispatch.urg->prev is pointing 
	   *     towards it.
	   *   - at the start of the queue (t->prev->next!=t) in which case
	   *     either dispatch.queue or dispatch.urg points towards it
	   *   - in the middle of some queue in which case only prev and 
	   *     next threads points towards it.
	   */
	  if (t->prev->next==t) t->prev->next=t->next;
	  if (t->next) t->next->prev=t->prev;
	  else {
	    /** these commands have no effect if the thread is
	     *  'alone' in the queue.
	     */
	    if (sysDispatcher.queue->prev==t)
	      sysDispatcher.queue->prev=t->prev;
	    else sysDispatcher.urg->prev=t->prev;
	  }
	  if (sysDispatcher.queue==t)
	    sysDispatcher.queue=t->next;
	  if (sysDispatcher.urg==t)
	    sysDispatcher.urg=t->next;
#ifdef __PARANOIA__
	  _dumpQueue(&sysDispatcher);
#endif
	  sign("done.\n");
	  kSysUnlock(&schedulerLock);
	}
      } else {
	t=getSysGlocals()->thread;
	sign("%4x.%4x suspending self (nice=%i)",
	     t->pnfo->pid, t->id, sysDispatcher.quantum);
	/* keep track of thread's nicety */
	t->schedvars[0]=sysDispatcher.quantum;
	dispatchNext(&sysDispatcher,0);
      }
      return intleave(KDSE_OK);
    }

     //-----------------------------------------------------------------
     //! ask for thread switching
     /*! This forces context switching on the dispatcher that handles
      *  the current thread (well, anyway, there's only one dispatcher).
      *///--------------------------------------------------------------
    method resched(void *Sdata, message m) {
      enter(DBSCHED,"mk-scheduler::resched");
      dispatchNext(&sysDispatcher,1);
      return intleave(KDSE_OK);
    }
  }
}

/*! @} */

//! parameters for the default scheduler.
kDispatchParams _defaultScheduler={4,32,_defaultPushBack};

