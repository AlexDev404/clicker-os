/* -- slang -- */
/******************************************************************
 ** Dispatcher                                                   **
 **--------------------------------------------------------------**
 ** The dispatcher's role is to switch from a thread to another  **
 ** responding to some event (nextThread) it receives.           **
 ** This event can come from the scheduler, form the thread itself*
 ** or from a clock interrupt.                                   **
 ******************************************************************/

#include <sys/global.h>
#include <sys/thread.h>
#include <sys/sched.h>
#include <sys/mutex.h>
#include <sys/interrpt.h>
#include <sys/display.h> // for debug
#include <slang.h>

#define __NO_DEFER__

extern int interrupting;
extern int unlocked;
extern int DbPid;
extern kProcess sysProcess;
extern kDispatchParams _defaultScheduler;

farptr toswitch;

word haltTask;
symbols group("services-var.sys.scheduler")
group("dispatchers")
export("CPU0") kDispatcher sysDispatcher;
end
end
end

static void dumpDispatcher()
{
  kprintc(&(banners[1]),"%CCPU0:> c=%4x q=%4x, u=%4x, t=%4x",CON_GOTO(6,0),
	  (sysDispatcher.curr)?sysDispatcher.curr->tss:0,
	  (sysDispatcher.queue)?sysDispatcher.queue->tss:0,
	  (sysDispatcher.urg)?sysDispatcher.urg->tss:0,
	  sysDispatcher.quantum);
}




//-------------------------------------------------------------------
//! Performs the switch to a given task
/*! If an interrupt is pending, we don't perform the switch immediately
 *  but we defer it to the end of the interrupt handling so that we
 *  don't introduces errors in PIC (8259?) management.
 *
 *  Intel processor does not allow to call the current thread, so
 *  if the required TSS is the current one, we skip.
 * --------
 *  Last change: we will put the handler for dispatching below the
 *     priority of the PIC clearance code, so that we're sure there
 *     can be no trouble and that no special deferring code is needed.
 *///----------------------------------------------------------------
static void do_switch(word tss)
{
  dumpDispatcher();
  if (tss!=kCurrentTask()) {
#ifndef __NO_DEFER__
    if (interrupting && !unlocked) {
      sign("deferred switch to %x",tss);
      toswitch.segment=tss;
    } else
#endif
    if (tss) {
      kThread *me;
      sign("switching to %x",tss);
      toswitch.segment=tss;
      farJmp(0,tss);
#ifdef __USE_EVENTS__
      me=getSysGlocals()->thread;
      if (me->e_incoming) ePreprocess();
#endif
    } else asm volatile("hlt");
  }
}

symbols group("ksyms.thread")
     export("dispatchNext")
     //-------------------------------------------------------------------
     //! Ask switching to the next task
     /*! backme tells wether it's necessary to put the thread back in the
      *  scheduler waitqueue or if it's already in another (semaphore)
      *  wait queue.
      * \ingroup threads
      *///----------------------------------------------------------------
void dispatchNext(kDispatcher *me, int backme)
{
  kThread *old=me->curr;
  enter(DBSYNC|DBPROC|DBINT,"dispatch::next");
  if (old && backme) {
    sign("pushing back thread %x",old->tss);
    me->curr->quantum=me->quantum;
    me->sched->pushBack(old);
  }
  if (me->urg) {
#ifdef __USE_EVENTS__
    me->curr=me->urg;
    sign("urgent thread %x selected\n",me->curr->tss);
    if ((me->urg=me->curr->e_next))
      me->urg->e_prev=me->curr->e_prev;
    me->quantum=me->sched->urg_quantum;
#endif
  } else {
    if (me->queue) {
      me->curr=me->queue;
      sign("normal thread %x selected\n",me->curr->tss);
      if (me->queue=me->curr->next)
	me->queue->prev=me->curr->prev;
      sign("quantum : %x + %x = %x",me->sched->quantum,me->curr->quantum,
                    me->sched->quantum+me->curr->quantum);
      me->quantum=me->sched->quantum;
    } else {
      me->quantum=1;
      me->curr=NULL;
      sign("oops. no successor !?\n");
      DbPid=8;
      do_switch(haltTask);
      leave();
      return;
    }
  }
  me->quantum+=me->curr->quantum;
#ifdef __PARANOIA__
/*  if (me->curr->stat & KT_STATEMASK == KT_ZOMBIE) {
    log(KLOG_ERROR,0,"Skipping zombie task %4x (will be dropped)",me->curr->tss);
    dispatchNext(me,0);
  }*/
#endif
  me->curr->stat=(me->curr->stat&~KT_STATEMASK)|KT_RUNNING;
  me->curr->dispatch=me;

  do_switch(me->curr->tss);
  leave();
}
end
end



irqHandler dispatch_handler;
//--------------------------------------------------------------
//! Interrupt Handler for preemptive switch.
/*! Check the remaining time for the current thread. If quota
 *  exceeded, we call "dispatch".
 *  \ingroup threads
 *///-----------------------------------------------------------
kStatus dispatchHandlerClock(int no,void* d)
{
  kDispatcher *disp=(kDispatcher*) d;
  enter(/*DBSYNC|DBPROC|*/DBINT,"dispatcher::clock");
  dumpDispatcher();
  sign("stack=%x, dispatcher=%x, thread=%x, timeleft=%x\n",
       &disp,disp,(disp->curr)?disp->curr->tss:0,disp->quantum);
  if ((--disp->quantum)==0) {
    sign("switching\n");
    dispatchNext(disp,1);
  }
  return intleave(FAIL);
}

#ifndef __NO_DEFER__
irqHandler deferred_handler;
//--------------------------------------------------------------
//! Interrupt Handler for preemptive switch.
/*! Check the remaining time for the current thread. If quota
 *  exceeded, we call "dispatch".
 *  \ingroup threads
 *///-----------------------------------------------------------
kStatus deferredHandlerClock(int no,void* d)
{
  kDispatcher *disp=(kDispatcher*) d;
  word tss=toswitch.segment;
  enter(DBINT|/*DBPROC|DBSYNC*/,"dispatcher-deferred::clock");
  if (tss!=kCurrentTask()) {
      kThread *me;
      sign("switching to %x",tss);
      farJmp(0,tss);
#ifdef __USE_EVENTS__
      me=getSysGlocals()->thread;
      if (me->e_incoming) ePreprocess();
#endif
  }
  return intleave(FAIL);
}
#endif

//------------------------------------------------------------
//! halt task code.
/*! When dispatcher has no more thread to process, it will
 *  give turn to a special task (the wait task) that makes the
 *  processor sleep.
 *///---------------------------------------------------------
static void _haltTask()
{
  while(1) {
    kprintc(&(banners[1]),"%C-Zzz-%i",CON_GOTO(0,0),interrupting);
    asm volatile("sti;hlt");
    kprintc(&(banners[1]),"%C-Zzz-",CON_GOTO(0,0));
    asm volatile("sti;hlt");
    kprintc(&(banners[1]),"%C-zZz-",CON_GOTO(0,0));
    asm volatile("sti;hlt");
    kprintc(&(banners[1]),"%C-zZz-",CON_GOTO(0,0));
    asm volatile("sti;hlt");
    kprintc(&(banners[1]),"%C-zzZ-",CON_GOTO(0,0));
    asm volatile("sti;hlt");
    kprintc(&(banners[1]),"%C-zzZ-",CON_GOTO(0,0));
    asm volatile("sti;hlt");
    kprintc(&(banners[1]),"%C-zzz-",CON_GOTO(0,0));
    asm volatile("sti;hlt");
    kprintc(&(banners[1]),"%C-zzz-",CON_GOTO(0,0));
    asm volatile("sti;hlt");
    
  }
}


//-------------------------------------------------------------------
//! Initialize multitask
/*! Prepares main dispatcher and default scheduler structures.
 *  System thread (created with threadInit) is added in active threads
 *  list. We also install clock handler.
 *  A new thread is created for the HaltTask.
 *///----------------------------------------------------------------

/**** modinit_h ****/
kStatus dispatchInit()
{
  enter(DBINIT,"dispatcher::init");
  sysDispatcher.sched=&_defaultScheduler;
  sysDispatcher.quantum=sysDispatcher.sched->quantum;
  _defaultPushBack(getSysGlocals()->thread);

  sign("setting clock handler\n");
  haltTask=threadCreate(&sysProcess,_haltTask,0,NULL)->tss;
  log(KLOG_LOG,0,"halt task is %4x",haltTask);
  irqSetHandler(irq(0),&dispatch_handler,
		dispatchHandlerClock,&sysDispatcher,
		IRQ_ACTIVE,IRQ_UNLOCK_PRIORITY-1);
#ifndef __NO_DEFER__
  irqSetHandler(irq(0),&deferred_handler,
		deferredHandlerClock,&sysDispatcher,
		IRQ_ACTIVE,IRQ_UNLOCK_PRIORITY-2);
#endif
  return intleave(SUCCESS);
}

#include "../tests/dispatch.c"

client("sys.scheduler","default") SchedulerClient;

/**** modinit ****
	{"dispatcher",INIT_STAGE4|INIT_USES,dispatchInit},
*****************/
