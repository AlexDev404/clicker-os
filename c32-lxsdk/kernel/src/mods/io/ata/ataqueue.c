/* -- slang -- */
/*****************************************************
 ** I/O subsystem - disk interface                  **
 **-------------------------------------------------**
 ** Manage request queues for ATA devices           **
 **-------------------------------------------------**
 ** Initial release : pype@21.6.3                   **
 *****************************************************/
#include <sys/global.h>

#define __TIMING_WAKEUP_PREFIX(x) ti##x
#define __TIMING_CLOCK_PREFIX(x) ti##x
#define __SYS__IOBROKER_MANAGER_PREFIX(x) io##x
#include <api/kernel.api>
#include <api/iobasics.api>
#include <api/iobroker.api>
#include <api/ioman.sym>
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

extern kdsClient *timing_notifyClient;
extern kdsClient *tiClient;
extern kdsClient *ioClient;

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


ioPolicyInfo *policy=NULL;


server("dev.disk","ataDefaultQueuer")
implements("schedule")
method("submit") _submit() {}
method("cancel") _cancel() {}
end

     /**
      * according to the "device" policy, the wakeup function will be called
      * as soon as the server comes on the service and it will receive a 
      * pointer to the "policy info", which is needed to reclaim devices.
      */
_wake_ _wake(kdsImplement *imp, ioPolicyInfo *pol) 
{
  log(KLOG_DEBUG,0,"ataDefaultQueuer connected to policy %x",pol);
  policy=pol;
}

end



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
  if (ctrl->request && ctrl->request->handle) {
    sign("deferring handle to %x",ctrl->request->handle);
    next=ctrl->request->handle(ctrl, ctrl->request, ctrl->status);
  }
  if (next) {
    sign("request completed: advance\n");
    ctrl->request=NULL;
  }
  while (!ctrl->request && ctrl->pending) {
    ioDiskRequest *rq=ctrl->pending;
    ctrl->pending=ctrl->pending->next;
    sign("now issuing request with %x",rq->issue);
    if (rq->issue && rq->issue(ctrl, rq)) ctrl->request=rq;
  }
  return intleave(SUCCESS);
}

kStatus ataQueueSetup(ioAtaDeviceNfo *dev) 
{
  enter(DBIO,"ata::queue::setup");

  ioAddInstance(policy,(ioDriver*)NULL);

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
  return intleave(SUCCESS);
}
