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
#include <slang.h>
#include <sys/io.h>
#include <sys/naming.h>
#include <sys/interrpt.h>
#include <sys/process.h>
#include <sys/thread.h>
#include <sys/drivers.h>


#include "ata.h"

//#define __ALTERNATE_STATUS_ATA_CONTROLLER_DETECTION

kdsNamer *kdsDisks;
kdsNamer *ioFeatures;
ioOwner ioAtaModule;

client("timing","notify") timing_notifyClient;
client("timing","wakeup") tiClient;
client("sys.iobroker","manager") ioClient;

symbols 
import("koLib.cellProvider")
     struct cmControl* kolistCellProvider=NULL;

/*! should be the amount of cycles required for 1 microsecond. 1GHz assumed
 *  if the system doesn't know it ;)
 */
import("system.hardware.cpuspeed") unsigned cpuspeed=1000;
group("system.io")
group("port")
objexp("IDE0") 
     ioResource idePrimaryPort=IO_PORTS_DEF(REG_BASE0, REG_BASE0+15,&ioAtaModule);
objexp("IDE0ctrl")
     ioResource idePrimaryCtrl=IO_PORTS_DEF(REG_BASE0+REG_CTL, REG_BASE0+REG_CTL,&ioAtaModule);
objexp("IDE1") 
     ioResource ideSecondaryPort=IO_PORTS_DEF(REG_BASE1, REG_BASE1+15,&ioAtaModule);
objexp("IDE1ctrl")
     ioResource ideSecondaryCtrl=IO_PORTS_DEF(REG_BASE1+REG_CTL, REG_BASE1+REG_CTL,&ioAtaModule);
end
group("irq")
objexp("IDE0") ioResource idePrimaryIrq=IO_IRQ_DEF(AT_IRQ0,&ioAtaModule);
objexp("IDE1") ioResource ideSecondaryIrq=IO_IRQ_DEF(AT_IRQ1,&ioAtaModule);
end
end
end

//! identifies drives on a given controller within KDS.
/*! the ioAtaDeviceNfo for primary slave will be in
 *  kds://system.device.disk.ide0.slave
 */
char *drive_name[]={"master","slave"};

/*! waits for a given amount of microsecond, assuming the amount of cycles
 *  needed for one microsecond has been stored in cpuspeed.
 */
_nanosleep(unsigned count) 
{
  int i;
  int nc=count/1000; //nc == amount of micro seconds to wait.
  while (nc) {
    // wait one whole microsecond
    for (i=0;i<cpuspeed;i++);
    nc--;
  }

  count=count%1000; // so we just have to wait for the remaining amount.
  count=(cpuspeed*count)/1000;  // btw, let's translate it in cycles to waste
  // this way, we're sure the computation remain accurate up to 4 000 000
  // cycles per microsecond (that's 4THz :)
  for (i=0;i<count;i++);

}

ioFeature _removable={IOF_REQUEST};
ioFeature _hasIORDY={IOF_SUPPORT};
ioFeature _hasLBA={ IOF_SUPPORT};
ioFeature _hasUDMA={ IOF_PROVIDE};

static _strswapb(char *dst, char *src, int size)
{
  int i;
  for (i=0;i<size-1; i+=2) {
    dst[0]=src[1];
    dst[1]=src[0];
    dst+=2;
    src+=2;
  }
}

//! creates the device information structure for the ata drive.
/*! We allocate the structure and fills it from what we read at
 *  the drive during the IDENTIFY command.
 *  note that all the strings and the geometry structure are
 *  allocated together with the deviceNfo memory.
 */
ioAtaDeviceNfo* _createDeviceNfo(struct ataIdentify *info) 
{
  ioAtaDeviceNfo* nfo=NULL;
  char *p;
  enter(DBIO,"ataDeviceNfo::ataDeviceNfo");
  nfo=kalloc(KMEM_USER,sizeof(ioAtaDeviceNfo)+
	     sizeof(ioAtaGeometry)+ATA_NFO_MODEL_SIZE+
	     ATA_NFO_SERIAL_SIZE+ATA_NFO_FIRMWARE_SIZE);
  
  if (!nfo) return xleave(ioAtaDeviceNfo*, NULL);
  sign("- initializing ataDeviceNfo structure @ %x\n",nfo);
  anykey();
  sign("- device info created (empty) @ %x\n",nfo);
  memset(nfo,0,sizeof(ioAtaDeviceNfo));

  *nfo=(ioAtaDeviceNfo){
    ID:0, mode:ATA_PHYSICAL_DEVICE,
    serial:(char*)(nfo+1),
    firmware:((char*)(nfo+1))+ATA_NFO_SERIAL_SIZE,
    model:((char*)(nfo+1))+ATA_NFO_SERIAL_SIZE+ATA_NFO_FIRMWARE_SIZE,
    geo:(ioAtaGeometry*)(((char*)(nfo+1))+ATA_NFO_SERIAL_SIZE+
			 ATA_NFO_FIRMWARE_SIZE+ATA_NFO_MODEL_SIZE),
  };
 sign("- copying ASCII info\n");
  anykey();

  _strswapb(nfo->serial, info->serial, ATA_NFO_SERIAL_SIZE);
  _strswapb(nfo->model, info->model, ATA_NFO_MODEL_SIZE);
  _strswapb(nfo->firmware, info->firmware, ATA_NFO_MODEL_SIZE);
 /* memcpy(nfo->serial,info->serial,ATA_NFO_SERIAL_SIZE);
  memcpy(nfo->model,info->model,ATA_NFO_MODEL_SIZE);
  sign("- characters of the model name needs swapping\n");
  for (p=nfo->model;
       p<nfo->model+ATA_NFO_MODEL_SIZE-1; p+=2) {
    char t=p[0]; p[0]=p[1]; p[1]=t;
  }
  memcpy(nfo->firmware,info->firmware,ATA_NFO_FIRMWARE_SIZE);
 */ 
  sign("- copying geometry CHS=(%i, %i, %i)\n",info->cylinders,info->heads, info->sectors);
  nfo->geo->pcylinders=info->cylinders;
  nfo->geo->psectors=info->sectors;
  nfo->geo->pheads=info->heads;

  if (info->extensions&ATAIDENT_HAS_LOGICAL_GEOMETRY) {
    nfo->geo->lcylinders=info->curr_cyls;
    nfo->geo->lheads=info->curr_heads;
    nfo->geo->lsectors=info->curr_sectors;
  } else {
    nfo->geo->lcylinders=nfo->geo->pcylinders;
    nfo->geo->lheads=nfo->geo->pheads;
    nfo->geo->lsectors=nfo->geo->psectors;
  }
  sign("creating ioDeviceNfo structure...\n");
  anykey();


  {
    koList *features=NULL;

    if (info->config & ATACONFIG_REMOVABLE) 
      features=lCons(&_removable,features);
    if (info->capabilities & ATACAP_IORDY)
      features=lCons(&_hasIORDY,features);
    if (info->capabilities & ATACAP_LBA)
      features=lCons(&_hasLBA,features);
    if ((info->extensions & ATAIDENT_HAS_UDMA_INFO) &&
	info->udma_mode) {
      _hasUDMA.extra=info->udma_mode;
      features=lCons(&_hasUDMA,features);
    }
    sign("features list ready.\n");
    anykey(); 
    io_addDevice("ata","GIMMEANAME",nfo,features);
    sign("done\n");
  }
  sign("device ready");
  anykey();
  return xleave(ioAtaDeviceNfo*, nfo);
}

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


//! waits until a given condition appears on the STATUS register.
/*! this is a busy-waiting loop (assuming the controller will respond
 *  fast enough). As it can wait up to 5000 clock tics, it should be
 *  wise to start re-scheduling or to make it probed by the timer if
 *  it hasn't turned to the proper value after the first IRQ0 fired
 *  up.
 *
 *  WARNING: it might turn to a dead end if interrupts are disabled.
 */
kStatus _waitFor(ioAtaController *ctrl, byte mask, byte value) 
{
  timeID notifier;
  byte status;
  volatile byte *timeout=&(ctrl->timeout);

  enter(DBIO,"ata::waitfor");
  *timeout=0;
  if ((inb(ctrl->base+REG_STATUS)& mask)==value) return intleave(SUCCESS);

  sign("programming the time-out (store value @%x): ",timeout);
  anykey();
  notifier=timing_notify_setAfter(5000,&(ctrl->timeout));
  sign("5000 ticks to go for %x",notifier);
  do {
    status=inb(ctrl->base+REG_STATUS);
  } while (((status & mask)!=value) && !(*timeout));
  
  if (*timeout) {
    char pstatus[9];
    _printable_status(status, pstatus);
    log(KLOG_WARNING,0,"ATA[%s]: timeout (guru meditation %s)",
	ctrl->pname,pstatus);
    ctrl->needReset++;
    return intleave(FAIL);
  } else {
    timing_notify_cancel(notifier);
    sign("wait_for completed succesfully. status=%i",status);
    anykey();
    return intleave(SUCCESS);
  }
}



//! send a "reset" command to the controller.
/*! that command is just a pulse with "RESET|INT_DISABLE" on the control
 *  port for 400ns.
 */
void ataReset(ioAtaController *ctrl)
{
  enter(DBIO,"ataCtrl::reset");
  sign("/--");
  outb(CTL_RESET|CTL_INTDISABLE,ctrl->base+REG_CTL);
  /** here should come a small delay, 400ns according to Mobius */
  _nanosleep(400);

  outb(0,ctrl->base+REG_CTL);
  sign("\\__");
  leave();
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

  enter(DBIO,"ataCtrl::identify");

  ctrl->handler->info.flags|=IRQ_ACTIVE;

  sign("selecting driver:");
  anykey();
  if (!_waitFor(ctrl, STATUS_BSY,0)) 
    errsign(KERR_HARDWARE,"controller not ready");
  outb(ldh_init(drive),ctrl->base+REG_LDH);
  if (!_waitFor(ctrl, STATUS_BSY,0))
    errsign(KERR_HARDWARE,"drive not ready");

  sign("sending the command byte.\n");
  anykey();
  kSysLock(&(ctrl->lock));
  ctrl->command=ATA_IDENTIFY;
  ctrl->status=STATUS_BSY;
  ctrl->requestor=tthis;
  ctrl->event=CtrlComplete;
  outb(ATA_IDENTIFY,ctrl->base+REG_COMMAND);
  
  log(KLOG_DEBUG,0,"sent ATA_IDENTIFY command to %s %s(%i)",ctrl->pname,
      drive_name[drive],drive);

  notifier=ti_setAfter(5000,TimeOut);
  
  sign("waiting for event");
  e=eWait(TimeOut,CtrlComplete,NULL);
  kSysUnlock(&(ctrl->lock));
  ti_cancel(notifier);

  if (e==TimeOut) {
    errlog(KLOG_LOG,KERR_HARDWARE,"ATA: operation timed out");
  }
  else if(e==CtrlComplete) {
    short *ptr=(short*) info;
    int i;
    
    log(KLOG_DEBUG,0,"ATA_IDENTIFY completed");
    sign("extracting data from disk ...");
    for (i=0;i<256;i++) ptr[i]=inw(ctrl->base+REG_DATA);
    /*    log(KLOG_LOG,0,"found model[%s] - firmware[%s] - serial[%s]",
	  info->model, info->firmware, info->serial);*/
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
  kdset=(kdsNamer*)kdsRegister(kdsDisks, ctrl->pname,KSET(NULL));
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
    if (!(nfo=_createDeviceNfo(&info))) 
      errsign(0,"can't create info structure");
    kdsRegister(kdset,drive_name[i],KOBJ(nfo));
  }
  sign("- all done\n");
  anykey();
  return intleave(SUCCESS);
}


kStatus _controllerISR(int no, void *c)
{
  ioAtaController *ctrl=c;

  enter(DBIO|DBINT,"ata::ctrlisr");
  ctrl->status = inb(ctrl->base + REG_STATUS);
  log(KLOG_DEBUG,0,"ATA[%s] : interrupt, status %2x",ctrl->pname, ctrl->status);
  if (ctrl->requestor) 
    eSend(ctrl->requestor->pnfo, ctrl->event, ctrl->command, ctrl->status);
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
  kdsDisks=(kdsNamer*)kdsRegister(n,"device.disk",KSET(NULL));
  ioFeatures=kdsLookup(NULL,"system.io.features",NULL).set;
  /*
    n=(kdsNamer*)kdsRegister(n,"events.io-ata",KSET(NULL));
    ataTimeOutEvent=kdsRegister(n,"timeout",KSERIAL());
    ataCtrlCompleteEvent=kdsRegister(n,"ctrl-complete",KSERIAL());
  */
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

  _removable.serial= kdsRegister(ioFeatures,"ataARMD",KDS_REUSE|KSERIAL());
  _hasIORDY.serial=  kdsRegister(ioFeatures,"ataIORDY",KDS_REUSE|KSERIAL());
  _hasLBA.serial= kdsRegister(ioFeatures,"ataLBA",KDS_REUSE|KSERIAL());
  _hasLBA.extra= 32;
  _hasUDMA.serial=  kdsRegister(ioFeatures,"ataUDMA",KDS_REUSE|KSERIAL());


  /*  ataPrimary.lock=ksemNew(1);
      ataSecondary.lock=ksemNew(1);
  */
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

