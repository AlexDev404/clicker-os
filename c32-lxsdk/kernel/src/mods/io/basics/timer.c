/* -- slang -- */
/******************************************************************
 ** Input/Output subsystem ...                                   **
 ** Timing management.                                           **
 **--------------------------------------------------------------**
 ** Initial release : Pype - 10.02.03                            **
 ** Last Debug :                                                 **
 ** Pype - 11.03.03 -- badly behaved list when similar deadlines **
 ******************************************************************/

#include <sys/global.h>

#define __TIMING_WAKEUP_PREFIX(x) ti##x
#define __TIMING_CLOCK_PREFIX(x) ti##x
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
    event: id,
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
  leave();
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
      eSend(queue->proc,queue->event,queue->id,0);
      rq=queue; queue=queue->next;
      free(rq);
    }
  }
  leave();
}


kStatus init()
{
  enter(DBIO|DBINIT,"timer::init");
  sign("installing IRQ0 handler\n");
  irqSetHandler(irq(0),&timeHandler,_handler,NULL,
		IRQ_ACTIVE|IRQ_LEVELBLOCK,2);
  sign("creating semaphore for uid_sync");
  uid_sync=ksemNew(1);

  return intleave(SUCCESS);
}

server("iobasics","timing")
implements("wakeup")
method("setAfter") _setafter(void *nul, register struct ti_setAfter_msg* m) 
{
  m->id=_setup(m->event,getSysGlocals()->thread->pnfo,
	       m->delay,TIME_ONE_SHOT);
  return KDSE_OK;
}

method("setAt") _setat(void *nul, register struct ti_setAt_msg* m)
{
  m->id=_setup(m->event,getSysGlocals()->thread->pnfo,
	       m->when - *uptime,TIME_ONE_SHOT);
  return KDSE_OK;
}
end
end


service("timing","default")
     interface("wakeup",{"setAfter","setAt"});
     interface("clock",{"getUptime","getSystime"});
end
