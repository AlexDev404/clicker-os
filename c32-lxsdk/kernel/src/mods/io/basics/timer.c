/******************************************************************
 ** Input/Output subsystem ...                                   **
 ** Timing management.                                           **
 **--------------------------------------------------------------**
 ** Initial release : Pype - 10.02.03                            **
 ** Last Change:                                                 **
 ** Pype - 05.10.04 -- @plugin ;)                                **
 ** Last Debug :                                                 **
 ** Pype - 11.03.03 -- badly behaved list when similar deadlines **
 ** Pype - 27.03.03 -- missing semSignals in ti_cancel()         **
 ******************************************************************/
@plugin "client.pl","symbols.pl","driver.pl","error.pl"

using "timing":wakeup as ti;
using "timing":clock as ti;
using "timing":notify as tin;

#include <sys/io.h>
#include <sys/naming.h>
#include <sys/interrpt.h>
#include <sys/process.h>
#include <sys/thread.h>
#include <resource.h>
#include "time.h"

@driver {
  bus: "bus";
  request: "BOOTLOAD"(0);
  support: "chipset",".timing";
}

ioOwner ioBasicsModule;
irqHandler timeHandler={pname:"iobasics:timer.c"};

/** exports resources consumptions.
 * we expect iomanager module to be present and handle the request.
 * unfortunately, it seems that loading this module before ioman is
 * presents leads to some inconsistencies.
 */
group "system.io" {
  ioResource objexp("port.PIT") PIT=IO_PORTS_DEF(0x40,0x4f,&ioBasicsModule);
}
group "services-var.sys.timer" {
  timeRequest* export("queue") queue=NULL;
  timeID export("uid") uid=1;
}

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
  timeRequest *rq;
  enter(DBIO|DBALLOC,"timerRequest::alloc");
  if (pool) {
    rq=pool;
    sign("returning free pool head %x\n",pool);
    pool=pool->next;
    poolsize--;
  } else {
    sign("empty pool: allocating a new request\n");
    rq=kalloc(KMEM_KERNEL,sizeof(*rq));
  }
  return xleave(rq);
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
static timeID _setup(kPort port, kProcess *proc, delay_t when, enum timeMode mode)
{
  timeRequest* req, *prev, *ptr;
  enter(DBIO|DBSTORE,"timer::setup");
  ksemWait(uid_sync);
  if (!(req=alloc())) {
    ksemSignal(uid_sync);
    errlog(KLOG_PANIC,KERR_NOMEM,"dropped timer request: %x!%x (ERRNOMEM)",
	   proc->pid,port);
  }

  if (when>100) log(KLOG_DEBUG,0,"requesting sleep for %i",when);
  
  sign("setting up request");
  *req=(timeRequest){
    deadline:when,
    mode: mode,
    signal: {port:port},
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
    if ((queue->deadline & 0xff)==0xff) log(KLOG_DEBUG,0,"*tick* (long delay %i remaining)",queue->deadline);
    queue->deadline--;
    while (queue && !queue->deadline) {
      sign("deadline occured for %x",queue->id);
      switch(queue->mode) {
      case TIME_SINGLE_EVENT:
	//	eSend(queue->proc,queue->signal.event,queue->id,0);
	kpSend1(queue->signal.port,0,queue->id);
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
static int _cancel(void *nul, register struct ti_cancel_msg* m)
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

extern int fastClock;

server "timing" {
  implements wakeup {
    method cancel (void* nul, message m) {
      return _cancel(nul,m);
    }
    method setAfter (void *nul, message m) {
      unsigned delay;
      /* enforces milliseconds even on systems where clock cannot run at 1KHz */
      if (!fastClock) {
	delay=m->delay/55;
	if (m->delay%55) delay++;
      } else delay=m->delay;

      m->id=_setup(m->port,getSysGlocals()->thread->pnfo,
		   delay,TIME_SINGLE_EVENT);
      return KDSE_OK;
    }

    method setAt(void *nul, message m) {
      unsigned delay=m->when - *uptime;
      if (!fastClock) {
	if (delay%55) delay+=55;
	delay=delay/55;
      } 
      m->id=_setup(m->port,getSysGlocals()->thread->pnfo,
		   delay,TIME_SINGLE_EVENT);
      return KDSE_OK;
    }
  }
  implements notify {
    method cancel(void* nul, message m) {
      return _cancel(nul,m);
    }
    method setAfter(void *nul, message m) {
      unsigned delay;
      /* enforces milliseconds even on systems where clock cannot run at 1KHz */
      if (!fastClock) {
	delay=m->delay/55;
	if (m->delay%55) delay++;
      } else delay=m->delay;

      m->id=_setup(m->notify,getSysGlocals()->thread->pnfo,
		   delay, TIME_NOTIFY);
      return KDSE_OK;
    }
    method setAt(void *nul, message m) {
      unsigned delay=m->when - *uptime;
      if (!fastClock) {
	if (delay%55) delay+=55;
	delay=delay/55;
      } 
      m->id=_setup(m->notify, getSysGlocals()->thread->pnfo,
		   delay, TIME_NOTIFY);
      return KDSE_OK;
    }
  }
}
