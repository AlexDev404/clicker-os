/* -- slang -- */
/******************************************************************
 ** Input/Output subsystem ...                                   **
 ** Ata drivers scanning                                         **
 **--------------------------------------------------------------**
 ** Initial release : Pype - 10.02.03                            **
 **    massively inspired from ATA.C driver of The Mobius        **
 **    Id: ata.c,v 1.16 2002/04/12 01:23:47 pavlovskii Exp       **
 ** Last Debug :                                                 **
 ** Pype - 11.03.03 -- badly behaved list when similar deadlines **
 ******************************************************************/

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

//#define __ALTERNATE_STATUS_ATA_CONTROLLER_DETECTION

kdsNamer *kdsDisks;
kdsNamer *ioFeatures;
ioOwner ioAtaModule;
ioBusNfo *ataBus;

client("timing","notify") timing_notifyClient;
client("timing","wakeup") tiClient;
client("sys.iobroker","manager") ioClient;

symbols 
import("koLib.cellProvider")
     struct cmControl* kolistCellProvider=NULL;

/*! should be the amount of cycles required for 1 microsecond. 1GHz assumed
 *  if the system doesn't know it ;)
 */
group("system.io")
group("port")
objexp("IDE0") 
  ioResource ide0Port=IO_PORTS_DEF(REG_BASE0, REG_BASE0+15, &ioAtaModule);
objexp("IDE0ctrl")
  ioResource ide0Ctrl=IO_PORTS_DEF(REG_BASE0+REG_CTL, 
				      REG_BASE0+REG_CTL,&ioAtaModule);
objexp("IDE1") 
  ioResource ide1Port=IO_PORTS_DEF(REG_BASE1, REG_BASE1+15, &ioAtaModule);
objexp("IDE1ctrl")
  ioResource ide1Ctrl=IO_PORTS_DEF(REG_BASE1+REG_CTL, 
				   REG_BASE1+REG_CTL,&ioAtaModule);
end
group("irq")
objexp("IDE0") ioResource ide0Irq=IO_IRQ_DEF(AT_IRQ0,&ioAtaModule);
objexp("IDE1") ioResource ide1Irq=IO_IRQ_DEF(AT_IRQ1,&ioAtaModule);
end
end
end

//! identifies drives on a given controller within KDS.
/*! the ioAtaDeviceNfo for primary slave will be in
 *  kds://system.device.disk.ide0.slave
 */
char *drive_name[]={"master","slave"};


void _printable_status(byte status, char *target)
{
  char *decoder="EICDSWRB";
  char *t;
  target[8]=0;
  enter(DBIO,"ata::printable_status");
  for (t=target;t<target+8;t++,status=status>>1,decoder++) 
    if (status&1) *t=*decoder;
    else *t='-';
  leave();
}



//! callback when the IDENTIFY command completes.
/*! as we don't want the DISK to issue other commands prior the current
 *  one has been completed (read datas from the caller process), we make
 *  it believe it's still busy. 
 *  TODO: cancel the current request cleanly once the command completed.
 */
static kStatus _identified(ioAtaController* ctrl, ioAtaRequest *rq, byte stat)
{
  ioAtaNoticeRequest *r=(ioAtaNoticeRequest*) rq;
  if (r->header.requestor) 
    eSend(r->header.requestor->pnfo, r->event, r->command, stat);  
  return FAIL;
}


//! Performs drive identification and fills in the ataIdentify structure.
/*! Note that the ataIdentify structure is transient: it will only be used
 *  to fill in the ataDeviceNfo structure. It's still mandatory as it has
 *  the exact format of what the ATA drive will send us :)
 *
 *  1. Waits for the drive to be ready and send it the 'drive select' 
 *     instruction (on Drive & Head port)
 *  2. Set up events for timeout and for command complete. Note that these
 *     events will be re-usable when the function exits.
 *  3. Send the command byte to the drive and wait for one event to occur
 */
kStatus ataIdentifyDrive(ioAtaController *ctrl, 
			 int drive, struct ataIdentify *info)
{
  timeID notifier;
  kThread *tthis=getSysGlocals()->thread;
  enum eId e,restore=tthis->events.UID;
  enum eId TimeOut=eCUSTOM(tthis->id,restore+1);
  enum eId CtrlComplete=eCUSTOM(tthis->id,restore+2);
  ioAtaNoticeRequest *rq=kalloc(KMEM_KERNEL,sizeof(ioAtaNoticeRequest));

  enter(DBIO,"ataCtrl::identify");
  if (!rq) return intleave(FAIL);

  ctrl->handler->info.flags|=IRQ_ACTIVE;

  sign("selecting driver:");
  anykey();
  if (!ataWaitFor(ctrl, STATUS_BSY,0)) 
    errsign(KERR_HARDWARE,"controller not ready");
  outb(ldh_init(drive),ctrl->base+REG_LDH);
  if (!ataWaitFor(ctrl, STATUS_BSY,0))
    errsign(KERR_HARDWARE,"drive not ready");

  sign("sending the command byte.\n");
  anykey();

  *rq=(ioAtaNoticeRequest) {
    header:{
      next:NULL, issue:NULL, handle:_identified, 
      requestor:tthis, block:ATABLK_NONE,
    },
    command:ATA_IDENTIFY,
    event:CtrlComplete,
  };
  ctrl->status=STATUS_BSY;
  
  kSysLock(&ctrl->lock);
  // XXX: a bit hackish because we know the service isn't running yet.
  ctrl->request=(ioAtaRequest*)rq;
  outb(ATA_IDENTIFY,ctrl->base+REG_COMMAND);
  
  log(KLOG_DEBUG,0,"sent ATA_IDENTIFY command to %s %s(%i)",ctrl->pname,
      drive_name[drive],drive);

  notifier=ti_setAfter(5000,TimeOut);

  sign("waiting for event");
  e=eWait(TimeOut,CtrlComplete,NULL);
  ctrl->request=NULL;
  kSysUnlock(&ctrl->lock);
  ti_cancel(notifier);

  if (e==TimeOut) {
    errlog(KLOG_LOG,KERR_HARDWARE,"ATA: operation timed out");
  }
  else if(e==CtrlComplete) {
    short *ptr=(short*) info;
    int i;
    
    log(KLOG_DEBUG,0,"ATA_IDENTIFY completed");
    sign("extracting data from disk ...");
    // XXX: can we rely this? what if another command was issued ?
    for (i=0;i<256;i++) ptr[i]=inw(ctrl->base+REG_DATA);
    sign("done\n");
    anykey();
    return intleave(SUCCESS);
  } else 
    log(KLOG_WARNING,0,"ATA_IDENTIFY interrupted by unexpected event %x (err=%i)",e,errno);
  return intleave(FAIL);
}





//! check whether the controller identified by CTRL is present or not.
/*! if the controller exists, then we register it as 
 *  "kds://system.device.set.(ctrl->pname).controller" and we start
 *  scanning the drives on that controller.
 *
 *  inspiration comes from mobius://src/drivers/ata.c?AtaInitController
 */
kStatus ataInitController(ioAtaController *ctrl)
{
  byte r;
  kdsNamer *kdset=NULL;
  int i;

  enter(DBIO|DBINIT,"ataCtrl::init");
  sign("initializing controller at %x:\n",ctrl->base);
  
  sign("- checking for controller ...");
  /** here, we use a small trick: if a controller is present, we should
   *  be able to read and write its registers. So we just pick up a register
   *  that does nothing unless a command is sent (for instance, one of the
   *  registers that carry the address of the next operation), we get its
   *  actual content, and we see if we can write and re-read the *negation*
   *  of this actual content (no controller  --> port is read as a constant)
   */
  ataReset(ctrl);
  log(KLOG_LOG,0,"detecting drives on %s",ctrl->pname);
  _nanosleep(400);
  anykey();
#ifdef __MOBIUS_ATA_CONTROLLER_DETECTION
  r=inb(ctrl->base + REG_CYL_LO);
  outb((~r),ctrl->base + REG_CYL_LO);
  _nanosleep(100);
  sign("read out %i,",r);
  if (inb(ctrl->base + REG_CYL_LO) == r)  {
    sign("(%i) not found, sorry.\n",inb(ctrl->base +REG_CYL_LO));
    errlog(KLOG_LOG,KERR_HARDWARE,"controller not found (mobius %i==%i)",r,
	inb(ctrl->base + REG_CYL_LO));
  } else sign("ok.\n");
#else
#ifdef __ALTERNATE_STATUS_ATA_CONTROLLER_DETECTION
  outb(ldh_init(0),ctrl->base+ REG_LDH);
  _nanosleep(400);
  r=inb(ctrl->base + REG_DRVADDR);
  sign("read out %i.\n",r);
  if (r==0 || r==0xff ||
      (r&(DRVADDR_SELECT0|DRVADDR_SELECT1))!=DRVADDR_SELECT0){
    sign("(drvaddr=%i) not found, sorry.\n",r);
    errlog(KLOG_LOG,KERR_HARDWARE,"controller not found (altstatus %i)",r);
    //return intleave(FAIL);
  } else sign("ok.\n");
#else 
  log(KLOG_WARNING,0,"ATA: assuming controller %s is present",ctrl->pname);
#endif
#endif

  sign("- adding controller to KDS...");
  anykey();
  kdset=(kdsNamer*)kdsRegister(kdsDisks, ctrl->pname,
			       KMKSET(KDS_HAS_REVERSE_INDEX|KDS_COMMON_SERIALS,0));
  if (!kdset) errsign(0,"cannot register disk.%s.*",ctrl->pname);
  kdsRegister(kdset,"controller",KPTR(ctrl));

  sign("done\n");

  for (i=0;i<DRIVES_PER_CONTROLLER;i++) {
    ioAtaDeviceNfo *nfo=NULL;
    struct ataIdentify info;

    log(KLOG_LOG,0,"- scanning %s drive on %s...\n",drive_name[i],ctrl->pname);
    anykey();
    if (!ataIdentifyDrive(ctrl,i,&info)) 
      continue;
    sign("- creating device info ...\n");
    anykey();
    if (!(nfo=ataCreateDeviceNfo(&info,ctrl,i))) 
      errsign(0,"can't create info structure");
    ataRegister(kdset,drive_name[i],nfo);
  }
  sign("- all done\n");
  anykey();
  return intleave(SUCCESS);
}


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
    sign("request completed: advance\n");
    ctrl->request=NULL;
  }
  while (!ctrl->request && ctrl->pending) {
    ioAtaRequest *rq=ctrl->pending;
    ctrl->pending=ctrl->pending->next;
    sign("now issuing request with %x",rq->issue);
    if (rq->issue && rq->issue(ctrl, rq)) ctrl->request=rq;
  }
  /*
  
  */
  return intleave(SUCCESS);
}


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


/**
 * This module will create ioDeviceInfo's for every device we find.
 * (for instance: system.io.devices.block.atapm, system.io.device.block.atasm)
 * Once the recognition is made, we will update the services.dev.block policy
 * so that a request to access one of the device will probe the best driver.
 */

kStatus init()
{
  kdsNamer *n=kdsLookup(NULL,"system",NULL).set;

  enter(DBIO|DBINIT,"ATA::scan");

  sign("- creating namespace");
  anykey();
  kdsDisks=(kdsNamer*)kdsRegister(n,"device.disk",KSET(KDS_HAS_REVERSE_INDEX|
						       KDS_COMMON_SERIALS));

  sign("installing IRQ handlers for controller operations...\n");
  anykey();
  irqSetHandler(irq(AT_IRQ0),&ataPrimaryCtrlIrq,_controllerISR,
		&ataPrimary, IRQ_LEVELBLOCK|IRQ_ACTIVE,IRQ_PHIGH);

  irqSetHandler(irq(AT_IRQ1),&ataSecondaryCtrlIrq,_controllerISR,
		&ataSecondary,IRQ_LEVELBLOCK|IRQ_ACTIVE,IRQ_PHIGH);
  
  sign("preparing controller structures...\n");
  anykey();
  ataPrimary.handler=&ataPrimaryCtrlIrq;
  ataSecondary.handler=&ataSecondaryCtrlIrq;

  ioFeatures=ataRegisterFeatures();
  ataBus=io_createBus("ata");

  sign("initializing...\n");
  anykey();
  ataInitController(&ataPrimary);
  sign("initializing again...\n");
  anykey();
  ataInitController(&ataSecondary);


  
  sign("all done\n");
  anykey();
  return intleave(SUCCESS);
}

