/* -- slang -- */
/******************************************************************
 ** Dispatcher                                                   **
 **--------------------------------------------------------------**
 ** The dispatcher's role is to switch from a thread to another  **
 ** responding to some event (nextThread) it receives.           **
 ** This event can come from the scheduler, form the thread itself*
 ** or from a clock interrupt.                                   **
 **--------------------------------------------------------------**
 ** Initial release: Pype -- somewhere about april 2001          **
 ** Last change: XLR8 extension.                                 **
 ******************************************************************/

#include <sys/global.h>
#include <sys/thread.h>
#include <sys/sched.h>
#include <sys/mutex.h>
#include <sys/interrpt.h>
#include <sys/display.h> // for debug
#include <sys/kvars.h>
#include <slang.h>

#define __NO_DEFER__
//#define __PARANOIA__
//#define __VERBOSE__
#define DBDISPATCH DBINT|DBPROC|DBSYNC

extern kProcess sysProcess;
extern kDispatchParams _defaultScheduler;

farptr toswitch;

kThread* haltTask;
symbols group("services-var.sys.scheduler")
group("dispatchers")
export("CPU0") kDispatcher sysDispatcher;
end
export("cpuCount") int cpuCount=1;
end
end

static void dumpDispatcher()
{
  kThread *tc=sysDispatcher.curr;
  kThread *tq=sysDispatcher.queue;
  kThread *tu=sysDispatcher.urg;
  kprintc(&(banners[1]),"%CCPU0:> c=%4x q=%4x, u=%4x, t=%4x",CON_GOTO(6,0),
	  (tc)?((tc->stat & KT_TSSOWNER)?tc->TSS_ID:tc->TSS_ID+tc->id):0,
	  (tq)?((tq->stat & KT_TSSOWNER)?tq->TSS_ID:tq->TSS_ID+tq->id):0,
	  (tu)?((tu->stat & KT_TSSOWNER)?tu->TSS_ID:tu->TSS_ID+tu->id):0,
	  sysDispatcher.quantum);
}


int switching;
void resume_switch();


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
static void do_switch(kDispatcher *me, kThread *from, kThread* to)
{
  static kThread *checkme;

  checkme=from;
  dumpDispatcher();
  if (from!=to && to!=NULL) {
#ifndef __NO_DEFER__
    fatal("deferred switches not yet re-implemented");
#endif
	switching++;

#ifdef __VERBOSE__
	log(KLOG_WARNING,0,"switch %4x.%4x -> %4x.%4x \n"
	"          (%4x:%x)@%x %4x->%4x(%x)",
		from->pid,from->id,to->pid,to->id,
		to->cpuState.ss.raw, to->cpuState.esp, &(to->cpuState),
		from->TSS_ID,to->TSS_ID,to->ptrTss->eip);
#endif
#ifdef __PARANOIA__
	if (to->cpuState.ss.raw!=to->cpuState.ss0.raw) {
	   log(KLOG_SEVERE,0,"early %4x != %4x",
		to->cpuState.ss.raw,to->cpuState.ss0.raw);
	   fatal("early:stacks don't match");
	}
#endif
	kSaveCpuCtx(&(from->cpuState),from->ptrTss);
	kRestoreCpuCtx(to->ptrTss,&(to->cpuState));

	if (!(to->stat & KT_TSSOWNER))
	    to->ptrTss->eip=(dword)resume_switch;

#ifdef __PARANOIA__
	if (from->cpuState.ss.raw!=from->cpuState.ss0.raw) {
	   log(KLOG_SEVERE,0,"early from %4x != %4x",
		from->cpuState.ss.raw,from->cpuState.ss0.raw);
	   fatal("stacks don't match");
	}
	if (to->cpuState.ss.raw!=to->cpuState.ss0.raw) {
	   log(KLOG_SEVERE,0,"%4x != %4x",
		to->cpuState.ss.raw,to->cpuState.ss0.raw);
	   fatal("stacks don't match");
	}
#endif

      if (from->TSS_ID != to->TSS_ID) {
	sign("task-switch to %x.%x\n",to->pid,to->id);
	asm volatile("nop");
	task_switch(0,to->TSS_ID,&(from->cpuState));
      } else {
	sign("stack-switch to %x.%x\n",to->pid,to->id);
	asm volatile ("nop");
	stack_switch(&(from->cpuState),&(to->cpuState));
      }
      switching--;
#ifdef __PARANOIA__
      if (checkme->cpuState.ss.raw!=checkme->cpuState.ss0.raw) {
	   log(KLOG_SEVERE,0,"from: %4x != %4x",
		checkme->cpuState.ss.raw,checkme->cpuState.ss0.raw);
	   fatal("stacks don't match");
      }
#endif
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
  enter(DBDISPATCH,"dispatch::next");
  if (old && backme) {
    sign("pushing back thread %x ",old->TSS_ID);
    me->curr->quantum=me->quantum;
    me->sched->pushBack(old);
  }
  if (me->urg) {
#ifdef __USE_EVENTS__
    me->curr=me->urg;
    sign("urgent thread %x selected\n",me->curr->TSS_ID);
    if ((me->urg=me->curr->e_next))
      me->urg->e_prev=me->curr->e_prev;
    me->quantum=me->sched->urg_quantum;
#endif
  } else {
    if (me->queue) {
      me->curr=me->queue;
      sign("normal thread %x selected\n",me->curr->TSS_ID);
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
      do_switch(me,old,haltTask);
      leave();
      return;
    }
  }
  me->quantum+=me->curr->quantum;
#ifdef __PARANOIA__
/*  if (me->curr->stat & KT_STATEMASK == KT_ZOMBIE) {
    log(KLOG_ERROR,0,"Skipping zombie task %4x (will be dropped)",me->curr->TSS_ID);
    dispatchNext(me,0);
  }*/
#endif
  me->curr->stat=(me->curr->stat&~KT_STATEMASK)|KT_RUNNING;
  me->curr->dispatch=me;

  do_switch(me,old,me->curr);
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
  enter(DBDISPATCH,"dispatcher::clock");
  dumpDispatcher();
  sign("stack=%x, dispatcher=%x, thread=%x, timeleft=%x\n",
       &disp,disp,(disp->curr)?disp->curr->TSS_ID:0,disp->quantum);
#ifdef __PARANOIA__
  if (!disp->curr) fatal("no current thread ??");
#endif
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
  enter(DBDISPATCH,"dispatcher-deferred::clock");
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
  sign("initialising dispatcher");
  sysDispatcher.cpuId=0;
  cpuCount=1;
  sysDispatcher.sched=&_defaultScheduler;
  sysDispatcher.quantum=sysDispatcher.sched->quantum;
  sign("pushing current thread (%x)...",getSysGlocals()->thread);
  skiplevel=-1;
  anykey();
//  _defaultPushBack(getSysGlocals()->thread);
  sysDispatcher.curr=getSysGlocals()->thread;
  sign("done\n");
  anykey();

  sign("setting clock handler\n");
  haltTask=threadCreate(&sysProcess,_haltTask,KT_MAKECPUSTATE,NULL);
  log(KLOG_LOG,0,"halt task is %4x",haltTask->TSS_ID);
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
	{"dispatcher",INIT_STAGE4|INIT_USES,dispatchInit,dispatchTest},
*****************/
