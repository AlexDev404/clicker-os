/* -- slang -- */
/*****************************************************
 ** I/O subsystem - disk interface                  **
 **-------------------------------------------------**
 ** Manage request queues for ATA devices           **
 **-------------------------------------------------**
 ** Initial release : pype@21.6.3                   **
 *****************************************************/
#include <api/kernel.api>
#include <sys/global.h>

#define __DEV__DISK_SCHEDULE_PREFIX(x) q##x
#define __TIMING_WAKEUP_PREFIX(x) ti##x
#define __TIMING_CLOCK_PREFIX(x) ti##x
#define __SYS__IOBROKER_MANAGER_PREFIX(x) io##x

#include <api/iobasics.api>
#include <api/iobroker.api>
#include <api/ioman.sym>
#include <api/disk.api>
#include <slang.h>
#include <sys/io.h>
#include <sys/naming.h>
#include <sys/interrpt.h>
#include <sys/process.h>
#include <sys/thread.h>
#include <drivers.h>
#include <resource.h>
#include <ata.h>
#include <policy.h>
#include "noexport.h"

extern kdsClient *timing_notifyClient;
extern kdsClient *tiClient;
extern kdsClient *ioClient;

ioPolicyInfo *policy_ptr;
kdsImplement *server_ptr;

symbols
group("ksyms.io")

export("dqPut")

//! add a request at the tail of the list
/*! oh ... btw, this will not be possible as long as some other
 *  queuer is writing to the list.
 */
void ioDiskListPut(ioDiskList *list, ioDiskRequest *item)
{
  enter(DBIO,"iodisklist::put");
  item->next=NULL;  
  sign("<write>");   ksemWait(list->write);
  sign("<lock>");    kSysLock(&list->lock);
  sign("<tail>"); { 

    item->prev=list->tail;
    item->next=NULL;
    if (list->tail) list->tail->next=item;
    list->tail=item;
    if (!list->head) list->head=item;
    
  }; sign("</tail>");
  kSysUnlock(&list->unlock);  sign("</lock>");

  sign("ctrl running request@%x", list->request);
  if (!list->request) {
    while (ioDiskListGet(list)) {
      sign("now issuing request with %x",list->request->issue);
      if (list->request->issue && list->request->issue(list, list->request)) 
	break;
    }
  }

  ksemSignal(list->write);    sign("</write>");
  leave();
}


export("dqSteal")
//! "steal" the whole list so that we can reorder it.
/*! warning: this function keeps a lock on list->reorder.
 *  you'll have to call ioDiskListRestore so that further
 *  operation still work.
 */
ioDiskRequest *ioDiskListSteal(ioDiskList *list, ioDiskRequest **tail)
{
  ioDiskRequest *res=NULL;
  ksemWait(list->write);
  kSysLock(&list->lock);
  
  res=list->head;
  if (tail) *tail=list->tail;
  list->head=NULL;
  list->tail=NULL;

  kSysUnlock(&list->lock);
  return res;
}
  


export("dqRestore")
//! "restores" the whole list we stole earlier.
     /*ioDiskRequest **/
void ioDiskListRestore(ioDiskList *list, ioDiskRequest *head,
				 ioDiskRequest *tail)
{
  kSysLock(&list->lock);

  list->head=head;
  list->tail=tail;

  if (!list->request) {
    while (ioDiskListGet(list)) {
      sign("now issuing request with %x",list->request->issue);
      if (list->request->issue && list->request->issue(list, list->request)) 
	break;
    }
  }


  kSysUnlock(&list->lock);
  ksemSignal(list->write);
}
end
end





/**
 * here comes a very basic queueing policy: FIFO order.
 */
server("FIFOQueuer","dev.disk")
implements("schedule")
method("submit") _submit(void *instance, register struct q_submit_msg *m) 
{
  ataFifoQueue *q=instance;
  
  enter(DBIO,"ataFifo::submit");

  sign("queue@%x, msg={%i,%x}\n",q,m->dev,m->rq);
  m->status=KERR_IO_UNKNOWN;
  if (m->dev!=q->dev->ID) 
    errlog(KLOG_ERROR,0,"I/O request for device %i badly routed to %i",
	   m->dev, q->dev->ID);
  
  sign("adding the request to queue %x...",&q->ctl->pending);

  /** a good scheduler should check the block number isn't bad **/
  ioDiskListPut(&q->ctl->pending,m->rq);

  sign("done\n");
  m->status=KERR_IO_OK;
  return intleave(KDSE_OK);
}


method("cancel") _cancel(void* instance, register struct q_cancel_msg *m) 
{
  ataFifoQueue *q=instance;
  ioDiskRequest *list,*p, *tail;

  enter(DBIO|DBSTORE,"ataFifo::cancel");
  
  m->status=KERR_IO_UNKNOWN;
  if (m->dev!=q->dev->ID) 
    errlog(KLOG_ERROR,0,"I/O request for device %i badly routed to %i",
	   m->dev, q->dev->ID);
  
  sign("accessing the list ...");
  list=ioDiskListSteal(&q->ctl->pending,&tail);
  sign("ok\nsweeping[");
  for (p=list;p && p!=m->rq; p=p->next) sign("-");
  if (p) {
    sign("found\n");
    if (p->next) p->next->prev=p->prev;
    else tail=p->prev;
    if (p->prev) p->prev->next=p->next;
    else list=p->next;
    m->status=KERR_IO_OK;
  } else {
    sign("] no match");
    m->status=KERR_NOENT;
  }
  ioDiskListRestore(&q->ctl->pending,list,tail);
  return intleave(KDSE_OK);
}
end

     /**
      * according to the "device" policy, the wakeup function will be called
      * as soon as the server comes on the service and it will receive a 
      * pointer to the "policy info", which is needed to reclaim devices.
      */
_wake_ _wake(kdsImplement *imp, ioPolicyInfo *pol) 
{
  log(KLOG_DEBUG,0,"ataDefaultQueuer connected to policy %x",pol);
  policy_ptr=pol;
  server_ptr=imp;
}

end

irqHandler ataPrimaryCtrlIrq={pname:"ata primary controller"};
irqHandler ataSecondaryCtrlIrq={pname:"ata secondary controller"};

ioAtaController ataPrimary={
  pname:"ide0",
  base:REG_BASE0,
  irq:AT_IRQ0,
};

ioAtaController ataSecondary={
  pname:"ide1",
  base:REG_BASE1,
  irq:AT_IRQ1,
};


//! interrupt handler for the ATA controllers.
/*! each ata controller has a queue of requests and a current request.
 *  everytime an interrupt arise, the current request's handler is called.
 *
 *  We advance to the next request only if the request handler returned "true".
 */
kStatus _controllerISR(int no, void *c)
{
  ioAtaController *ctrl=c;
  kStatus next;

  enter(DBIO|DBINT,"ata::ctrlisr");
  ctrl->status = inb(ctrl->base + REG_STATUS);
  log(KLOG_DEBUG,0,"ATA[%s] : interrupt, status %2x",ctrl->pname, ctrl->status);

  if (ctrl->pending.request && ctrl->pending.request->handle) {
    sign("deferring handle to %x",ctrl->pending.request->handle);

    next=ctrl->pending.request->handle(ctrl,ctrl->pending.request,ctrl->status);

    if (next) {
      sign("request completed: advance\n");
      while (ioDiskListGet(&ctrl->pending)) {
	sign("now issuing request with %x",ctrl->pending.request->issue);
	if (ctrl->pending.request->issue && 
	    ctrl->pending.request->issue(ctrl, ctrl->pending.request)) break;
      }
    }
    return intleave(SUCCESS);
  } else 
    /* there was no request issued. it must be someone else. */
    return intleave(FAIL);
}

kStatus ataQueueSetup(ioAtaDeviceNfo *dev, ioAtaController *ctl) 
{
  ataFifoQueue *queue;

  enter(DBIO,"ata::queue::setup");

  if (!(  queue=kalloc(KMEM_KERNEL,sizeof(ataFifoQueue)) ))
    errlog(KLOG_ERROR,KERR_NOMEM,"cannot create disk queue scheduler");
  queue->head.id=dev->ID;
  queue->dev=dev;
  queue->ctl=ctl;
  
  ioAddInstance(policy_ptr,&queue->head,server_ptr);

  return intleave(SUCCESS);
}



kStatus ataQueueInit()
{
  enter(DBIO|DBINIT,"ata::queue::init");

  irqSetHandler(irq(AT_IRQ0),&ataPrimaryCtrlIrq,_controllerISR,
		&ataPrimary, IRQ_LEVELBLOCK|IRQ_ACTIVE,IRQ_PHIGH);

  irqSetHandler(irq(AT_IRQ1),&ataSecondaryCtrlIrq,_controllerISR,
		&ataSecondary,IRQ_LEVELBLOCK|IRQ_ACTIVE,IRQ_PHIGH);
  
  sign("preparing controller structures...\n");
  anykey();
  ataPrimary.handler=&ataPrimaryCtrlIrq;
  ataSecondary.handler=&ataSecondaryCtrlIrq;

  sign("creating control semaphores...\n");
  if ( (ataPrimary.pending.write=ksemNew(1)) &&
       (ataSecondary.pending.write=ksemNew(1)))
    return intleave(SUCCESS);
  else return intleave(FAIL);
}
