/* -- slang -- */
/**************************************************************
 ** Default Scheduler                                        **
 **----------------------------------------------------------**
 ** Provides the "sys.scheduler" service that start, suspend **
 ** (etc) a thread                                           **
 **----------------------------------------------------------**
 ** Initial release : Pype - 17.04.01                        **
 ** Pype - 10.06.02 - updated for XLR8 architecture.         **
 *************************************************************/

#include <sys/global.h>
#include <sys/thread.h>
#include <sys/sched.h>
#include <sys/mutex.h>
#include <slang.h>

#define DBSCHED 16384

extern kDispatcher sysDispatcher;
kMutex schedulerLock;
void resume_switch();

//----------------------------------------------------------------
//! Internal function - put a thread back in wait queues.
/*! This function is given to the dispatcher so that it can 
 *  process outgoing threads itself.
 *///-------------------------------------------------------------
void _defaultPushBack(kThread *it)
{
  enter(DBSCHED|DBINT/*|DBSYNC*/,"dispatcher::defaultPushBack");
  kSysLock(&schedulerLock);

  /** XLR8: select the TSS for that thread 
   **/
  if (!(it->stat & KT_TSSOWNER)) {
    it->TSS_ID=it->pnfo->cpuState[sysDispatcher.cpuId].sel;
    it->ptrTss=it->pnfo->cpuState[sysDispatcher.cpuId].ptr;
  }

  if ((it->stat&~KT_TSSOWNER)!=KT_SLEEP && 
      (it->stat&~KT_TSSOWNER)!=KT_RUNNING)
    log(KLOG_LOG,0,"pushback: target thread has unusual state\n"
	" --> %4x.%4x - state=%x",it->pnfo->pid,it->id,it->stat);
  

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
_activate(void *sdata, void *thread)
{
  kThread *it=thread;
  if ((it->stat&KT_STATEMASK)==KT_READY)
     log(KLOG_WARNING,0,"ignoring attempt to activate a READY thread %4x.%4x",
	 it->pnfo->pid,it->id);
  else _defaultPushBack((kThread*) thread);
  return KDSE_OK;
}

method("event")
     //------------------------------------------------------------------
     //! schedules a thread in the "emergency" queue.
     _evtactivate(void *sdata, void* thread)
{
  kThread* it=thread;
  enter(DBSCHED,"scheduler::event");
   
  kSysLock(&schedulerLock);

  log(KLOG_DEBUG,0,"scheduler.event: event request for thread %4x.%4x",
      it->pnfo->pid,it->id);
    
  /** XLR8: select the TSS for that thread 
   **/
  if (!(it->stat & KT_TSSOWNER)) {
    it->TSS_ID=it->pnfo->cpuState[sysDispatcher.cpuId].sel;
    it->ptrTss=it->pnfo->cpuState[sysDispatcher.cpuId].ptr;
  }
  if ((it->stat&KT_EVENTMASK)!=KT_NOEVENT) {
    log(KLOG_DEBUG,0,"%4x.%4x has already scheduled events.",
	it->pnfo->pid,it->id);
    return intleave(FAIL);
  }

  it->e_next=NULL;
  it->stat=(it->stat&(~KT_EVENTMASK))|KT_PENDINGEVENT;
  if (sysDispatcher.urg) {
    kThread *tail=sysDispatcher.urg->e_prev;
    log(KLOG_DEBUG,0,"queuing %x after %x",it->TSS_ID,tail->TSS_ID);
    tail->e_next=it;
    it->e_prev=tail;
    sign("(current=%x, queue=%x)\n",sysDispatcher.curr, sysDispatcher.urg);
    sysDispatcher.urg->e_prev=it;
  } else {
    log(KLOG_DEBUG,0,"starting a new queue for %x...",it);
    it->e_prev=it;
    sysDispatcher.urg=it;
    sign("(current=%x, queue=%x)\n",sysDispatcher.curr, sysDispatcher.urg);
  }

  log(KLOG_DEBUG,0,"enqueued event thread Q[%4x] %4x<%4x>%4x",
      (sysDispatcher.urg?sysDispatcher.urg->id:0),
      ((it && it->e_prev)?it->e_prev->id:0),
      (it?it->id:0),
      ((it && it->e_next)?it->e_next->id:0));

  kSysUnlock(&schedulerLock);
  leave();
}


method("suspend")
     //-----------------------------------------------------------------
     //! make the thread sleep 
     /*! if t==NULL, we suspend the current thread
      *  if t!=NULL, this call removes a thread from the dispatcher  
      *  wait queue where it lies.
      *///--------------------------------------------------------------
_defaultSuspend(void* Sdata,kThread* t)
{
  enter(DBSCHED,"dispatcher::suspend");
  if(t) {
    sign("remote-suspend detected. state=%x\n",t->stat&KT_STATEMASK);
    if ((t->stat&KT_STATEMASK)==KT_READY) {
      kSysLock(&schedulerLock);
      log(KLOG_LOG,0,"unlinking remote thread %x(n=%x,p=%x)\n"
	  "sysDispatcher.queue=%x",
	  t,t->next,t->prev,sysDispatcher.queue);
      _dumpQueue(&sysDispatcher);
      if (t->prev->next==t) t->prev->next=t->next;
      if (t->next) t->next->prev=t->prev;
      else sysDispatcher.queue->prev=t->prev;
      if (sysDispatcher.queue==t)
	sysDispatcher.queue=t->next;
      _dumpQueue(&sysDispatcher);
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
_defaultResched(void *Sdata, void* nope)
{
  enter(DBSCHED,"dispatcher::resched");
  dispatchNext(&sysDispatcher,1);
  return intleave(KDSE_OK);
}
end //implements default
end //server

/*! @} */

//! parameters for the default scheduler.
kDispatchParams _defaultScheduler={4,32,_defaultPushBack};

