/* -- slang -- */
/******************************************************************
 ** Input/Output subsystem ...                                   **
 ** Timing management.                                           **
 **--------------------------------------------------------------**
 ** Initial release : Pype - 10.02.03                            **
 ** Last Debug :                                                 **
 ** Pype - 11.03.03 -- badly behaved list when similar deadlines **
 ** Pype - 27.03.03 -- missing semSignals in ti_cancel()         **
 ******************************************************************/

#include <sys/global.h>

#define __TIMING_WAKEUP_PREFIX(x) ti##x
#define __TIMING_CLOCK_PREFIX(x) ti##x
#define __TIMING_NOTIFY_PREFIX(x) tin##x
#include <api/kernel.api>
#include <api/iobasics.api>
#include <slang.h>
#include <sys/io.h>
#include <sys/naming.h>
#include <sys/interrpt.h>
#include <sys/process.h>
#include <sys/thread.h>
#include "time.h"

ioOwner ioBasicsModule;
irqHandler timeHandler={pname:"iobasics:timer.c"};

/** exports resources consumptions.
 * we expect iomanager module to be present and handle the request.
 * unfortunately, it seems that loading this module before ioman is
 * presents leads to some inconsistencies.
 */
symbols group("system.io")
 objexp("port.PIT")
     ioResource PIT=IO_PORTS_DEF(0x40,0x4f,&ioBasicsModule);
     end
     group("services-var.sys.timer")
     export("queue") timeRequest *queue=NULL;
     export("uid") timeID uid=1;
  end
end

  /** import system.uptime */
extern int* uptime;

//! prevent threads to mess the pool or the timing UID feature.
kSemaphore *uid_sync;
timeRequest* pool;
int poolsize;
#define MAX_POOL_SIZE 16


//! time request allocation/free system.
/*! this is something intermediary between the block and cell allocator.
 *  a pool of freeblocks is maintained to speed up allocation/free requests
 */
timeRequest* alloc()
{
  enter(DBIO|DBALLOC,"timerRequest::alloc");
  if (pool) {
    timeRequest *rq=pool;
    sign("returning free pool head %x\n",pool);
    pool=pool->next;
    poolsize--;
    return xleave(timeRequest*,rq);
  } else {
    sign("empty pool: allocating a new request\n");
    return xleave(timeRequest*,kalloc(KMEM_KERNEL,sizeof(struct timeRequest)));
  }
}

//! timer allocation/free system.
/*! \see alloc
 */
void free(timeRequest* rq)
{
  enter(DBIO|DBALLOC,"timerRequest::free");
  ksemWait(uid_sync);
  if (poolsize < MAX_POOL_SIZE) {
    sign("adding %x to free pool");
    rq->next=pool;
    pool=rq;
    poolsize++;
  } else {
    kfree(rq);
  }
  ksemSignal(uid_sync);
  leave();
}

//! defines a new time-out request. 
/*! this methods takes care of the UID, the request handle allocation,
 *  and inserts the request descriptor at its proper location in the 
 *  request list.
 */
static timeID _setup(eId id, kProcess *proc, delay_t when, enum timeMode mode)
{
  timeRequest* req, *prev, *ptr;
  enter(DBIO|DBSTORE,"timer::setup");
  ksemWait(uid_sync);
  if (!(req=alloc())) {
    ksemSignal(uid_sync);
    errlog(KLOG_PANIC,KERR_NOMEM,"dropped timer request: %x!%x (ERRNOMEM)",
	   proc->pid,id);
  }
  sign("setting up request");
  *req=(timeRequest){
    deadline:when,
    mode: mode,
    signal: {event: id},
    id: uid++,
    proc:proc,
  };
  
  sign("looking for the target place:\n"); 
  for (prev=NULL,ptr=queue; ptr&&ptr->deadline<=req->deadline; ptr=ptr->next) {
    sign("[%i]",req->deadline);
    req->deadline-=ptr->deadline;
    prev=ptr;
  }

  sign("\ninstalling after %x...",prev?prev->id:0);
  if (prev) {
    req->next=prev->next;
    prev->next=req;
    sign("done\n");
  } else {
    req->next=queue;
    queue=req;
    sign("first deadline changed\n");
  }

  ksemSignal(uid_sync);
  return intleave(req->id);
}

//! clock handler. 
/*! checks whether a request deadline has been met and fire the event
 *  for that request. The request descriptor is freed.
 *  TODO : handle other request policies.
 */
static int _handler(int no, void *data)
{
  timeRequest *rq;
  enter(DBINT|DBIO,"timer.c:handler");
  
  if (queue) {
    queue->deadline--;
    while (queue && !queue->deadline) {
      sign("deadline occured for %x",queue->id);
      switch(queue->mode) {
      case TIME_SINGLE_EVENT:
	eSend(queue->proc,queue->signal.event,queue->id,0);
	rq=queue; queue=queue->next;
	free(rq);
	break;
      case TIME_NOTIFY:
	(*(queue->signal.byte))++;
	log(KLOG_DEBUG,0,"time::notify [%x]=%2x",queue->signal.byte,
		*(queue->signal.byte));
	rq=queue; queue=queue->next;
	free(rq);
	break;
      default:
	rq=queue; queue=queue->next;
	free(rq);
	break;
      }
    }
  }
  return intleave(FAIL);
}


kStatus init()
{
  enter(DBIO|DBINIT,"timer::init");
  sign("installing IRQ0 handler\n");
  irqSetHandler(irq(0),&timeHandler,_handler,NULL,
		IRQ_ACTIVE|IRQ_LEVELBLOCK,IRQ_PNORMAL);
  sign("creating semaphore for uid_sync");
  uid_sync=ksemNew(1);

  return intleave(SUCCESS);
}


//! cancels a request.
int _cancel(void *nul, register struct ti_cancel_msg* m)
{
  timeRequest *rq=NULL,*prev=NULL;
  enter(DBIO,"timer::cancel");
  ksemWait(uid_sync);
  
  sign("sweeping");
  for (rq=queue;rq && rq->id!=m->id;prev=rq,rq=rq->next) sign(".");

  if (!rq) {
    log(KLOG_DEBUG,0,"cannot cancel timing request %i",m->id);
    ksemSignal(uid_sync);
    return intleave(KERR_NOENT);
  }

  if (rq->next) {
    rq->next->deadline+=rq->deadline;
  }
  if (prev) prev->next=rq->next;
  else queue=rq->next;
  log(KLOG_DEBUG,0,"successfully deleted %x(id=%i)",rq,rq->id);
  ksemSignal(uid_sync);
  free(rq);
  return intleave(KDSE_OK);
}

server("iobasics","timing")
implements("wakeup")
method("cancel") _cancel(void* nul, register struct ti_cancel_msg* m);
method("setAfter") _setafter(void *nul, register struct ti_setAfter_msg* m) 
{
  m->id=_setup(m->event,getSysGlocals()->thread->pnfo,
	       m->delay,TIME_SINGLE_EVENT);
  return KDSE_OK;
}

method("setAt") _setat(void *nul, register struct ti_setAt_msg* m)
{
  m->id=_setup(m->event,getSysGlocals()->thread->pnfo,
	       m->when - *uptime,TIME_SINGLE_EVENT);
  return KDSE_OK;
}
end
implements("notify")
method("cancel") _cancel(void* nul, register struct ti_cancel_msg* m);
method("setAfter") _setafter2(void *nul, register struct tin_setAfter_msg* m)
{
  m->id=_setup((eId)m->notify,getSysGlocals()->thread->pnfo,
	       m->delay, TIME_NOTIFY);
  return KDSE_OK;
}
method("setAt") _setat2(void *nul, register struct tin_setAt_msg* m)
{
  m->id=_setup((eId)m->notify, getSysGlocals()->thread->pnfo,
	       m->when - *uptime, TIME_NOTIFY);
  return KDSE_OK;
}
end

end


service("timing","default")
     interface("wakeup",{"cancel","setAfter","setAt"});
     interface("notify",{"cancel","setAfter","setAt"});
     interface("clock",{"getUptime","getSystime"});
end
