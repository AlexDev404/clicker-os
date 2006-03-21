/******************************************************************
 ** Dispatcher                                                   **
 **--------------------------------------------------------------**
 ** The dispatcher's role is to switch from a thread to another  **
 ** responding to some event (nextThread) it receives.           **
 ** This event can come from the scheduler, form the thread itself*
 ** or from a clock interrupt.                                   **
 **--------------------------------------------------------------**
 ** Initial release: Pype -- somewhere about april 2001          **
 ** Last change:                                                 **
 ** pype - 14.06.02 - XLR8 extension.                            **
 ** pype - 11.03.03 - events support.                            **
 ******************************************************************/
@plugin "symbols.pl","client.pl"
extern client "sys.scheduler":events as thread;

#include <sys/global.h>
#include <sys/thread.h>
#include <sys/sched.h>
#include <sys/mutex.h>
#include <sys/interrpt.h>
#include <sys/display.h> // for debug
#include <sys/kvars.h>

#include "noexport.h"

//efine __PARANOIA__

farptr toswitch;

kThread* haltTask;

group "services-var.sys.scheduler" {
  group "dispatchers" {
    kDispatcher export("CPU0") sysDispatcher;
  }
  int export("cpuCount") cpuCount=1;
}

static void dumpDispatcher()
{
  kThread *tc=sysDispatcher.curr;
  kThread *tq=sysDispatcher.queue;
  kThread *tu=sysDispatcher.urg;
  kprintc(&(banners[1]),
	  kCurrentTask()==0xB8?"%CVM86:> c=%4x q=%4x, u=%4x, t=%4x":"%CCPU0:> c=%4x q=%4x, u=%4x, t=%4x"
	  ,CON_GOTO(6,0),
	  (tc)?((tc->stat & KT_TSSOWNER)?tc->TSS_ID:tc->TSS_ID+tc->id):0,
	  (tq)?((tq->stat & KT_TSSOWNER)?tq->TSS_ID:tq->TSS_ID+tq->id):0,
	  (tu)?((tu->stat & KT_TSSOWNER)?tu->TSS_ID:tu->TSS_ID+tu->id):0,
	  sysDispatcher.quantum);
}


int switching;

irqHandler dispatchGpf_handler;
#include <x86/descrtbl.h>
#include <sys/sos.h>

void dumpThread(kThread *t)
{
  if (t!=NULL) {

    kprint("#%4x in process %4x\n",t->id,t->pid);
    kprint("running on stack %4x in TSS %4x\n",t->stack, t->TSS_ID);

    if (t->TSS_ID) {
      int type=segGetType(t->TSS_ID);
      switch(type) {
      case IATYPE_BUSYTSS:
	kprint("BUSY task, backlink = %4x",t->ptrTss->back.raw);
	break;
      case IATYPE_TSS:
	kprint("task, backlink = %4x",t->ptrTss->back.raw);
	break;
      default:
	kprint("unknown type %2x",type);
	break;
      }
      kprint("\n");
    } else kprint("<NO TSS>\n");
  } else {
    kprint("<NULL THREAD>\n");
  }
}

int irqDispatchGpfHandler (int no, void *data)
{
  excCpuState *cpu=(excCpuState*)no;

  enter(DBMAIN,"GPF Handler (while switching task)");
  sign("caught %2x",no);

  if (cpu->eip > (dword) task_switch && cpu->eip < (dword) stack_switch) {
    log(KLOG_PANIC,0,"GPF @ %4x while switching to %4x",
	cpu->eip, cpu->errcode);
    irqDumpState((struct excCpuState*) no);
    kprint("------------------------------\n"
	   "Dispatcher Report for CPU%i\n",sysDispatcher.cpuId);
    kprint("current thread @%x\n",sysDispatcher.curr);
    dumpThread(sysDispatcher.curr);

    kprint("urgent  thread @%x\n",sysDispatcher.urg);
    dumpThread(sysDispatcher.urg);

    kprint("queued  thread @%x\n",sysDispatcher.queue);
    dumpThread(sysDispatcher.queue);

    kprint("last    thread @%x\n",sysDispatcher.old);
    dumpThread(sysDispatcher.old);


    SOS_exit();
  }
  return intleave(FAIL);
}

irqHandler floatContext_handler;
int irqSwitchFloatContextHandler(int no, void *data)
{
  static kThread* floatOwner=NULL;
  if (floatOwner) {
    floatCpuSave(floatOwner->floatState);
  } else {
    log(KLOG_WARNING,0,"no previous FPU owner. state dropped");
  }
  ccr0(CR0_TS);
  floatOwner=getSysGlocals()->thread;
  if (!floatOwner->floatState) {
    log(KLOG_DEBUG,0,"creating initial FPU state for thread %4x.%4x",
	floatOwner->pnfo->pid, floatOwner->id);
    floatOwner->floatState=kalloc(KMEM_KERNEL,sizeof(*floatOwner->floatState));
    floatCpuInit();
  } else {
    floatCpuRestore(floatOwner->floatState);
  }
  return SUCCESS;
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
static void do_switch(kDispatcher *me, kThread *from, kThread* to)
{
  static kThread *checkme;

  checkme=from;
  dumpDispatcher();
  if (from!=to && to!=NULL) {
    switching++;

#ifdef __PARANOIA__
    if (from->TSS_ID!=kCurrentTask()) 
      log(KLOG_WARNING,0,"switching out of %4x, will get back to %4x (%x)",
	  kCurrentTask(),from->TSS_ID,from);
#endif

    kSaveCpuCtx(&(from->cpuState),from->ptrTss);
    kRestoreCpuCtx(to->ptrTss,&(to->cpuState));
    
    if (!(to->stat & KT_TSSOWNER))
      to->ptrTss->eip=(dword)resume_switch;
    
    
    if (from->TSS_ID != to->TSS_ID) {
      sign("task-switch from %4x.%4x(%4x) to %4x.%4x(%4x)\n",
	   from->pid,from->id,from->TSS_ID,to->pid,to->id,to->TSS_ID);
      asm volatile("nop");
      task_switch(0,to->TSS_ID,&(from->cpuState));
    } else {
      sign("stack-switch from %x.%x to %x.%x\n",
	   from->pid,from->id,to->pid,to->id);
      asm volatile ("nop");
      stack_switch(&(from->cpuState),&(to->cpuState));
    }
    switching--;
  }
}

//! Extracts the first 'emergency task' of the queue.
/*! returns SUCCESS if there was some emergency task to extract, 
 *  or FAIL if the emergency list was empty.
 *  The extracted task is set as me->curr.
 *
 *  Nothing will be done as long as the state of the current
 *  thread is "KT_URGENT".
 *  If a emergency thread is found, it will be 
 */
kStatus checkEmergencies(kDispatcher *me)
{
  enter(DBDISPATCH,"dispatch::emergency");

  if ((me->curr->stat&KT_STATEMASK)!=KT_URGENT && me->urg) {
    sign("urgent thread %4x.%4x",me->urg->pnfo->pid, me->urg->id);
    me->curr=me->urg;
    if ((me->urg=me->curr->next)) me->urg->prev=me->curr->prev;
    
    if (me->urg==me->curr) {
      log(KLOG_PANIC,0,"loop on %4x.%4x in urgent queue. halting delivery", 
	  me->curr->pnfo->pid, me->curr->id);
      me->urg=NULL;
      fatal("urgent threads");
    }

    me->curr->prev=NULL;
    me->quantum=me->sched->urg_quantum;
    me->curr->stat=(me->curr->stat&~KT_STATEMASK)|KT_URGENT;
    return intleave(SUCCESS);
  } else sign("no urgent task detected.\n"); 
  return intleave(FAIL);
}



group "ksyms.thread" {

  //-----------------------------------------------------------------------
  //! check the presence of an emergency and dispatch it if any.
  /*! 
   *  This function may be called at various locations in the kernel, 
   *  mostly after an IRQ occured, to give preference to a thread that
   *  has just received an event over the current thread. 
   */
  void public dispatchEmergencies(kDispatcher *me)
  {
    kThread *old=me->curr;
    enter(DBDISPATCH,"dispatch::urgent");

    old->quantum=me->quantum;
    if (checkEmergencies(me)) {
      old->quantum--;
      dumpDispatcher();
      sign("detected emergency %4x.%4x out of dispatch clock",
	   me->curr->pnfo->pid, me->curr->id);
      me->curr->dispatch=me;

      if (old!=me->curr) {
	/** push the current thread at the start of the queue. 
	 *  we need to make sure the time quantum is still decremented
	 *  and that the thread doesn't remain in 'running' state ;)
	 */
	if (old->quantum>0) {
	  old->quantum=old->quantum-me->sched->quantum;
	  old->next=me->queue;
	  old->prev=me->queue?me->queue->prev:old;
	  old->stat=(old->stat&~KT_STATEMASK)|KT_READY;
	  if (me->queue) me->queue->prev=old;
	  me->queue=old;
	} else me->sched->pushBack(old);
	if (me->quantum<0) me->quantum=1;
	do_switch(me,old,me->curr);
      }
    }
    leave();
  }
 
  //-------------------------------------------------------------------
  //! Ask switching to the next task
  /*! backme tells wether it's necessary to put the thread back in the
   *  scheduler waitqueue or if it's already in another (semaphore)
   *  wait queue.
   * \ingroup threads
   *///----------------------------------------------------------------
  void public dispatchNext(kDispatcher *me, int backme)
    {
      kThread *old=me->curr;
      enter(DBDISPATCH,"dispatch::next");
      /** step 1 : pick the current thread and re-schedule it if needed.
       * A re-schedule is usually needed only when the thread is preempted
       * by the clock handler.
       */
      
      if (old && old!=haltTask && backme) {
	sign("pushing back thread %x ",old->TSS_ID);
	me->curr->quantum=me->quantum;
	me->sched->pushBack(old);
	/** it is the responsibility of the scheduler's "pushback" to reset
	 *   the state of me->curr. At least we're now sure its state is *not* 
	 */
      }
      
      me->old=old;
	 
      /** step 2 : select which is the next thread to be executed. It can
       * be either a thread from the "emergency" list (me->urg), a regular
       * thread (from me->queue) or the halt thread for this dispatcher.
       * At the end of this step, me->curr and me->quantum are updated.
       */
      if (!checkEmergencies(me)) {
	if (me->queue) {
	  me->curr=me->queue;
	  sign("normal thread %x selected\n",me->curr->TSS_ID);
	  /*** watch out! 
	   * if "curr" has a non-null next field, we set list tail to 
	   * the actual list tail.
	   * if "curr" has no follower, there's no place to store the
	   * list's tail...
	   */
	  if (( me->queue=me->curr->next ))
	    me->queue->prev=me->curr->prev;
	  sign("quantum : %x + %x = %x",me->sched->quantum,me->curr->quantum,
	       me->sched->quantum+me->curr->quantum);
	  me->quantum=me->sched->quantum+me->curr->quantum;
	  if (me->quantum<0) me->quantum=1;
	} else {
	  me->quantum=1;
	  me->curr=haltTask;
	  sign("oops. no successor !?\n");
#ifdef __PARANOIA__
	  if(old!=haltTask) log(KLOG_DEBUG,0,"entering idle state (%i:%x,%x)",
				old->schedvars[0],me->queue,me->urg);
#endif
	  if(!haltTask) fatal("cannot enter idle state yet (no haltTask defined)");
	}
	me->curr->stat=(me->curr->stat&~KT_STATEMASK)|KT_RUNNING;
      }
      
      /** step 3 : performs the actual switching.
       *  Note that we will only do the switch if the previous and next
       *  threads happen to be different from each others.
       */
      me->curr->dispatch=me;
      
      if (old!=me->curr) {
	do_switch(me,old,me->curr);
      }
      
      old=me->curr;
      
      leave();
    }
  
} // end of group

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
  anykey();

  sysDispatcher.curr=getSysGlocals()->thread;
  sign("done\n");
  anykey();

  sign("setting clock handler\n");
  haltTask=threadCreate(&sysProcess,_haltTask,KT_MAKECPUSTATE,NULL);
  haltTask->pname="Zzzz";

  sign("installing GPF handler\n");
  irqSetHandler(exc(GENERAL_PROTECTION_FAILURE),&dispatchGpf_handler,
		irqDispatchGpfHandler,NULL,
		IRQ_ACTIVE|IRQ_MAYBLOCK|IRQ_EXCEPTION,IRQ_PHIGH);
  dispatchGpf_handler.pname="dispatcher's GPF";

  irqSetHandler(exc(CPU_NO_MATH),&floatContext_handler,
		irqSwitchFloatContextHandler, NULL,
		IRQ_ACTIVE|IRQ_EXCEPTION,IRQ_PNORMAL);
  floatContext_handler.pname="FPU switch support";
  
  

  log(KLOG_LOG,0,"GPF handler installed");


  log(KLOG_LOG,0,"halt task is %4x",haltTask->TSS_ID);
  irqSetHandler(irq(0),&dispatch_handler,
		dispatchHandlerClock,&sysDispatcher,
		IRQ_ACTIVE,IRQ_UNLOCK_PRIORITY-1);
  dispatch_handler.pname="dispatcher clock IRQ";
  return intleave(SUCCESS);
}

#include "../tests/dispatch.c"



/**** modinit ****
	{"dispatcher",INIT_STAGE4|INIT_USES,dispatchInit},
*****************/
