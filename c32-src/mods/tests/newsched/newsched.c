/* -- slang -- */
/**************************************************************
 ** Hot-swapping scheduler demo                              **
 **----------------------------------------------------------**
 ** Overrides the "sys.scheduler" service !! Unique !        **
 **----------------------------------------------------------**
 ** The main feature of this scheduler is that when it       **
 ** activate a thread, the activated thread get the execution**
 ** for a tiny time slice, then the activator is directly    **
 ** returned for the rest of it's quota (and the ativated thr**
 ** will go to the end of wait queue). 
 ** This gives better response to high-interactive threads   **
 ** like the one we used in read/write demos (that calls each**
 ** other in cascade                                         **
 ** ---------------------------------------------------------**
 ** Initial release : Pype - 17.04.01                        **
 ** Don't feel like translating the comments again. See kernel*
 *************************************************************/

//#define __MODULE__
#include <api/kernel.api>

#include <sys/global.h>
#include <sys/kvars.h>
#include <sys/thread.h>
#include <sys/sched.h>
#include <sys/mutex.h>
#include <slang.h>

#define DBSCHED DBPROC

typedef void (dNext)(kDispatcher *me, int backme);
kDispatchParams *oldParameters;
/*
symbols group("services-var.sys.scheduler.dispatchers")
import ("CPU0") kDispatcher *sysDispatcher;
end
group("ksyms.thread")
import ("dispatchNext") dNext *dispatchNext;
end
end
*/

extern kDispatcher sysDispatcher;
kMutex schedulerLock;

//----------------------------------------------------------------
//! fonction interne: replacer un thread dans les files d'attente.
/*! Cette fonction est transmise au dispatcher pour qu'il puisse
 *  traiter les threads sortants.
 *///-------------------------------------------------------------
void _PushBack(kThread *it)
{
  enter(DBSCHED,"scheduler::PushBack");
  kSysLock(&schedulerLock);


  /** XLR8: select the TSS for that thread
   **/
  if (!(it->stat & KT_TSSOWNER)) {
    it->TSS_ID=it->pnfo->cpuState[sysDispatcher.cpuId].sel;
    it->ptrTss=it->pnfo->cpuState[sysDispatcher.cpuId].ptr;
  }

  it->next=NULL;
  it->stat=(it->stat&~KT_STATEMASK)|KT_READY;
  if (sysDispatcher.queue) {
    kThread *tail=sysDispatcher.queue->prev;
    sign("queuing %x after %x",it->id,tail->id);
    tail->next=it;
    it->prev=tail;
    sysDispatcher.queue->prev=it;
  } else {
    sign("starting a new queue for %x...",it);
    it->prev=it;
    sysDispatcher.queue=it;
  }
  kSysUnlock(&schedulerLock);
  leave();
}

int queueLength()
{
  int i;
  kThread *t;

  sign("queue status:");
  for (t=sysDispatcher.queue,i=0;
	t;
	t=t->next,i++) sign("(%x)",t->id);
  sign("\n");
  anykey();
  return i;
}

//! parameters describing the new scheduler...
kDispatchParams _Scheduler={4,32,_PushBack};


server("new-scheduler","sys.scheduler")
     implements("default")
     method("activate")
     //------------------------------------------------------------------
     //! activates a thread again.
     /*! provided the quantum size, we put the new thread in head-of list
      *  followed by the waker thread which quantum is reduced
      *
      *///---------------------------------------------------------------
_activate(void *sdata, void *thread)
{
  register kThread *it=(kThread*)thread;
  kThread *curr=getSysGlocals()->thread;

  enter(DBSCHED,"newsched::Activate");
  if ((it->stat&KT_STATEMASK)==KT_READY)
	errlog(KLOG_ERROR,0,"reactivating ready thread %4x: ignored",it->id);
  if ((it->stat&KT_STATEMASK)==KT_ZOMBIE)
	errlog(KLOG_ERROR,0,"reactivating zombie thread %4x: ignored",it->id);

  kSysLock(&schedulerLock);
  {
     int l=queueLength();
  it->prev=(sysDispatcher.queue)?sysDispatcher.queue->prev:it;
  it->next=sysDispatcher.queue;
  sysDispatcher.quantum-=_Scheduler.urg_quantum;
  if (sysDispatcher.quantum<=0) sysDispatcher.quantum=1;
  it->quantum=_Scheduler.urg_quantum-_Scheduler.quantum;

  sysDispatcher.queue=it;
  if (queueLength()!=l+1)
     log(KLOG_WARNING,0,"threadActivate: weird queue length %i instead of %i",
	 queueLength(),l+1);
  }
  kSysUnlock(&schedulerLock);

/*
*/
  return KDSE_OK;
}


method("suspend")
_suspend(void* Sdata,kThread* t)
{
  enter(DBSCHED,"newsched::suspend");
  if(t) {
    sign("remote-suspend detected. state=%x\n",t->stat&KT_STATEMASK);
    if ((t->stat&KT_STATEMASK)==KT_READY) {
      int l=queueLength();

      kSysLock(&schedulerLock);
      log(KLOG_LOG,0,"unlinking remote thread %4x(%x) (n=%x,p=%x)\n"
	  "sysDispatcher.queue=%x",
	  t->id,t,t->next,t->prev,sysDispatcher.queue);
      if (t->prev==t) sysDispatcher.queue=t->next;
      else {
	if (t->next) t->next->prev=t->prev;
	if(t->prev->next==NULL) {
	  sysDispatcher.queue=t->next;
	} else {
	  t->prev->next=t->next;
	}
      }
      log(KLOG_LOG,0,"we now have p->n=%x , n->p=%x, s->q=%x",
	  t->prev->next,t->next?t->next->prev:(void*)-1,sysDispatcher.queue);

/*      if (t->prev->next==t) t->prev->next=t->next;
      if (t->next) t->next->prev=t->prev;
      else sysDispatcher.queue->prev=t->prev;
      if (sysDispatcher.queue==t)
	sysDispatcher.queue=t->next;
*/
      sign("done.\n");
      if (queueLength()!=l-1)
	log(KLOG_WARNING,0,"threadSuspend: weird queue length %i instead of %i",
	    queueLength(),l-1);

      kSysUnlock(&schedulerLock);
    } else log(KLOG_WARNING,0,"attempt to suspend a non-active thread (%x)\n"
		"this might be due to a bug in a previous resume :(",t->id);
  } else {
    sign("suspending self");
    dispatchNext(sysDispatcher,0);
  }
  return intleave(KDSE_OK);
}

method("resched")

_resched(void *Sdata, void* nope)
{
  enter(DBSCHED,"newsched::resched");
  dispatchNext(sysDispatcher,1);
  return intleave(KDSE_OK);
}
end //implements default

_open_ setDispatcherParams()
{
  log(KLOG_LOG,0,"modifying parameters for dispatcher %x",sysDispatcher);
  oldParameters=sysDispatcher.sched;
  sysDispatcher.sched=&_Scheduler;
}

_close_ restoreDispatcherParams()
{
  kThread *t;

  log(KLOG_LOG,0,"restoring parameters for dispatcher %x",sysDispatcher);
  kSysLock(&schedulerLock);
  sysDispatcher.sched=oldParameters;
  for(t=sysDispatcher.queue;t;t=t->next)
    if (t->quantum+oldParameters->quantum<0) t->quantum=0;
  kSysUnlock(&schedulerLock);
}

end //server


