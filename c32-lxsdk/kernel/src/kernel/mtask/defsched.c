/* -- slang -- */
/**************************************************************
 ** Default Scheduler                                        **
 **----------------------------------------------------------**
 ** Provides the "sys.scheduler" service that start, suspend **
 ** (etc) a thread                                           **
 **----------------------------------------------------------**
 ** Initial release : Pype - 17.04.01                        **
 ** Pype - 10.06.02 - updated for XLR8 architecture.         **
 ** PYpe - 10.03.03 - added the "event" command.             **
 *************************************************************/

#include <sys/global.h>
#define __SYS__SCHEDULER_DEFAULT_PREFIX(x) thread##x
#define __SYS__SCHEDULER_EVENTS_PREFIX(x) thread##x
#include <api/kthread.api>
#include <sys/sched.h>
#include <sys/mutex.h>
#include <slang.h>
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
  if (sysDispatcher.queue) {
    kThread *tail=sysDispatcher.queue->prev;
    sign("queuing %x after %x",it->TSS_ID,tail->TSS_ID);
    tail->next=it;
    it->prev=tail;
    sign("(current=%x, queue=%x)\n",sysDispatcher.curr, sysDispatcher.queue);
    sysDispatcher.queue->prev=it;
  } else {
    sign("starting a new queue for %x...",it);
    it->prev=it;
    sysDispatcher.queue=it;
    sign("(current=%x, queue=%x)\n",sysDispatcher.curr, sysDispatcher.queue);
  }
  kSysUnlock(&schedulerLock);
  leave();
}

/*! \addtogroup threads
 * \see kds://services.sys.scheduler:default
 * @{
 */

server("default-scheduler","sys.scheduler")
     implements("events")
     method("activate")
     //------------------------------------------------------------------
     //! reschedules a thread
     /*! the "PushBack" function is normally given by the scheduler
      *  The dispatcher has a default pushback function that is used with
      *  this minimalistic scheduler
      *///---------------------------------------------------------------
_activate(void *sdata, struct thread_activate_msg *m)
{
  kThread *it=m->t;
  if ((it->stat&KT_STATEMASK)==KT_READY)
     log(KLOG_WARNING,0,"ignoring attempt to activate a READY thread %4x.%4x",
	 it->pnfo->pid,it->id);
  else _defaultPushBack(it);
  return KDSE_OK;
}

method("event")
     //------------------------------------------------------------------
     //! schedules a thread in the "emergency" queue.
     /*! the state of the thread will be turned to "KT_PENDINGEVENT" and
      *  the e_prev/e_next pointers are used, leaving the "normal" prev/next
      *  pointers free for another usage.
      *  Threads that were already in an 'emergency' queue are dropped
      */
     _evtactivate(void *sdata, struct thread_event_msg *m)
{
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
    it->TSS_ID=it->pnfo->cpuState[sysDispatcher.cpuId].sel;
    it->ptrTss=it->pnfo->cpuState[sysDispatcher.cpuId].ptr;
  }

  if (it->e_prev) {
    log(KLOG_DEBUG,0,"%4x.%4x has already scheduled events.",
	it->pnfo->pid,it->id);
    goto fail;
  }

  it->e_next=NULL;
  it->stat=(it->stat&(~KT_EVENTMASK))|KT_PENDINGEVENT;
  if (sysDispatcher.urg) {
    kThread *tail=sysDispatcher.urg->e_prev;
    sign("queuing %x after %x",it->TSS_ID,tail->TSS_ID);
    tail->e_next=it;
    it->e_prev=tail;
    sign("(current=%x, queue=%x)\n",sysDispatcher.curr, sysDispatcher.urg);
    sysDispatcher.urg->e_prev=it;
  } else {
    sign("starting a new queue for %x...",it);
    it->e_prev=it;
    sysDispatcher.urg=it;
    sign("(current=%x, queue=%x)\n",sysDispatcher.curr, sysDispatcher.urg);
  }
  
  if (it->e_next == it) {
    log(KLOG_PANIC,0,"introduced a loop on %4x.%4x (state=%2x, active=%x)",
	it->pnfo->pid, it->id, it->stat, it->events.queues);
    fatal("urgent threads");
  }

  //#ifdef __PARANOIA__
  log(KLOG_DEBUG,0,"enqueued event thread Q[%4x] %4x<%4x>%4x",
      (sysDispatcher.urg?sysDispatcher.urg->id:0),
      ((it && it->e_prev)?it->e_prev->id:0),
      (it?it->id:0),
      ((it && it->e_next)?it->e_next->id:0));
  //#endif
  ok=SUCCESS;
 fail:
  kSysUnlock(&schedulerLock);
  return intleave(KDSE_OK);
}


method("suspendAny")
     //-----------------------------------------------------------------
     //! make the thread sleep 
     /*! if t==NULL, we suspend the current thread
      *  if t!=NULL, this call removes a thread from the dispatcher  
      *  wait queue where it lies.
      *///--------------------------------------------------------------
_defaultSuspend(void* Sdata, struct thread_suspendAny_msg *m)
{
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
      if (t->prev->next==t) t->prev->next=t->next;
      if (t->next) t->next->prev=t->prev;
      else sysDispatcher.queue->prev=t->prev;
      if (sysDispatcher.queue==t)
	sysDispatcher.queue=t->next;
#ifdef __PARANOIA__
      _dumpQueue(&sysDispatcher);
#endif
      sign("done.\n");
      kSysUnlock(&schedulerLock);
    }
  } else {
    sign("suspending self");
    dispatchNext(&sysDispatcher,0);
  }
  return intleave(KDSE_OK);
}

method("resched")
     //-----------------------------------------------------------------
     //! ask for thread switching
     /*! This forces context switching on the dispatcher that handles
      *  the current thread (well, anyway, there's only one dispatcher).
      *///--------------------------------------------------------------
_defaultResched(void *Sdata, void* noarg)
{
  enter(DBSCHED,"mk-scheduler::resched");
  dispatchNext(&sysDispatcher,1);
  return intleave(KDSE_OK);
}
end //implements default
end //server

/*! @} */

//! parameters for the default scheduler.
kDispatchParams _defaultScheduler={4,32,_defaultPushBack};

