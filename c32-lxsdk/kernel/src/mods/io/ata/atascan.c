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
@plugin "client.pl","symbols.pl"
client "timing":wakeup as tiw;
client "sys.iobroker":manager as io;
using "dev.disk":block as hdd;

#include <sys/io.h>
#include <sys/naming.h>
#include <sys/interrpt.h>
#include <sys/process.h>
#include <sys/thread.h>
#include <resource.h>

#include "noexport.h"

extern int fastClock;

#define ATA_STATUS_WAITTIME 50*(fastClock?:1)
#define DEFAULT_CPUSPEED 10*(fastClock?:1)

//#define __ALTERNATE_STATUS_ATA_CONTROLLER_DETECTION
#define __MOBIUS_ATA_CONTROLLER_DETECTION

kdsNamer *ioFeatures;
ioOwner ioAtaModule;
ioBusNfo *ataBus;


group "system.io" {
  group "port" {
    ioResource objexp("IDE0") ide0Port=
      IO_PORTS_DEF(REG_BASE0, REG_BASE0+15, &ioAtaModule);
    ioResource objexp("IDE0ctrl") ide0Ctrl=
      IO_PORTS_DEF(REG_BASE0+REG_CTL, REG_BASE0+REG_CTL,&ioAtaModule);
    ioResource objexp("IDE1")  ide1Port=
      IO_PORTS_DEF(REG_BASE1, REG_BASE1+15, &ioAtaModule);
    ioResource objexp("IDE1ctrl") ide1Ctrl=
      IO_PORTS_DEF(REG_BASE1+REG_CTL, REG_BASE1+REG_CTL,&ioAtaModule);
  }
  group "irq" {
    ioResource objexp("IDE0") ide0Irq=IO_IRQ_DEF(AT_IRQ0,&ioAtaModule);
    ioResource objexp("IDE1") ide1Irq=IO_IRQ_DEF(AT_IRQ1,&ioAtaModule);
  }
}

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
static diskHandleStatus _identified(void *c, ioDiskRequest *rq, byte stat)
{
  //  ioAtaController *ctrl=c;
  ioAtaNoticeRequest *r=(ioAtaNoticeRequest*) rq;
  enter(DBIO|DBSYNC,"atascan::identified");
#ifdef __USING_EVENTS__
  if (r->header.requestor) 
    eSend(r->header.requestor->pnfo, r->event, r->command, stat);  
#else
  {
    struct _Msg m={r->event, {r->command, stat}};
    kpSend(r->header.replyport, &m);
  }
#endif
  return intleave(FAIL);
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

#ifdef __USIHG_EVENTS__
  kThread *tthis=getSysGlocals()->thread;
  enum eId e,restore=tthis->events.UID;
  enum eId TimeOut=eCUSTOM(tthis->id,restore+1);
  enum eId CtrlComplete=eCUSTOM(tthis->id,restore+2);
#else
  kport_id port=kpDefault();
  struct _Msg msg;
#endif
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
      next:NULL, 
      block: DISKBLK_NONE,
      issue:NULL, 
      handle:_identified, 
#ifdef __USING_EVENTS__
      requestor:tthis, 
#else
      replyport:port,
#endif

    },
    command:ATA_IDENTIFY,
#ifdef __USING_EVENTS__
    event:CtrlComplete,
#endif
  };
  ctrl->status=STATUS_BSY;
  
  kSysLock(&ctrl->lock);
  // XXX: a bit hackish because we know the service isn't running yet.
  ctrl->pending.request=(ioDiskRequest*)rq;
  outb(ATA_IDENTIFY,ctrl->base+REG_COMMAND);
  
  log(KLOG_DEBUG,0,"sent ATA_IDENTIFY command to %s %s(%i)",ctrl->pname,
      drive_name[drive],drive);

#ifdef __USING_EVENTS__
  notifier=tiwSetAfter(ATA_STATUS_WAITTIME,TimeOut);

  sign("waiting for event");
  e=eWait(TimeOut,CtrlComplete,NULL);
  ctrl->pending.request=NULL;
#else
  notifier=tiwSetAfter(ATA_STATUS_WAITTIME,port);
  sign("waiting for a message");
  kpReceive(port,&msg);
#endif  
  kSysUnlock(&ctrl->lock);
  tiwCancel(notifier);
#ifdef __USING_EVENTS__
  if (e==TimeOut) {
    errlog(KLOG_LOG,KERR_HARDWARE,"ATA: operation timed out");
  }
  else if(e==CtrlComplete)
#else
  if (!msg.code) {
    errlog(KLOG_LOG,KERR_HARDWARE,"ATA: operation timed out");
  } else if(msg.code==HDD_COMPLETED)
#endif
  {
    short *ptr=(short*) info;
    int i;

    byte status=inb(ctrl->base+REG_STATUS);

    log(KLOG_DEBUG,0,"ATA_IDENTIFY completed with status %1x",status);

    if ((status&STATUS_BSY) || !(status&STATUS_RDY) || (status&STATUS_ERR))
      errlog(KLOG_LOG,KERR_HARDWARE,"ATA has bad status (no controller ?)");

    sign("extracting data from disk ...");
    // XXX: can we rely this? what if another command was issued ?
    for (i=0;i<256;i++) ptr[i]=inw(ctrl->base+REG_DATA);
    sign("done\n");
    anykey();
    return intleave(SUCCESS);
  } else {
#ifdef __USING_EVENTS__
    log(KLOG_WARNING,0,"ATA_IDENTIFY interrupted by unexpected event %x (err=%i)",e,errno);
#else
    log(KLOG_WARNING,0,"ATA_IDENTIFY FAILED with message %i (err=%i)",
	msg.code, errno);
#endif
  }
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
  kdsNamer *kdset=NULL;
  int i;

  enter(DBIO|DBINIT,"ataCtrl::init");
  sign("initializing controller at %x:\n",ctrl->base);
  
  sign("- checking for controller ...");
  ataReset(ctrl);
  log(KLOG_LOG,0,"detecting drives on %s",ctrl->pname);
  _nanosleep(400);
  anykey();
#ifdef __MOBIUS_ATA_CONTROLLER_DETECTION
  /** here, we use a small trick: if a controller is present, we should
   *  be able to read and write its registers. So we just pick up a register
   *  that does nothing unless a command is sent (for instance, one of the
   *  registers that carry the address of the next operation), we get its
   *  actual content, and we see if we can write and re-read the *negation*
   *  of this actual content (no controller  --> port is read as a constant)
   */
  {
    byte r;
    r=inb(ctrl->base + REG_CYL_LO);
    outb((~r),ctrl->base + REG_CYL_LO);
    _nanosleep(100);
    sign("read out %i,",r);
    if (inb(ctrl->base + REG_CYL_LO) == r)  {
      sign("(%i) not found, sorry.\n",inb(ctrl->base +REG_CYL_LO));
      errlog(KLOG_LOG,KERR_HARDWARE,"controller not found (mobius %i==%i)",r,
	     inb(ctrl->base + REG_CYL_LO));
    } else sign("ok.\n");
  }
#endif
#ifdef __ALTERNATE_STATUS_ATA_CONTROLLER_DETECTION
  {
    byte r;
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
  }
#endif

#ifndef __ALTERNATE_STATUS_ATA_CONTROLLER_DETECTION
#ifndef __MOBIUS_ATA_CONTROLLER_DETECTION
  log(KLOG_WARNING,0,"ATA: assuming controller %s is present",ctrl->pname);
#endif
#endif

  sign("- adding controller to KDS...");
  anykey();

  kdset=ioTellWhere("disk",ctrl->pname);
  //  kdset=(kdsNamer*)kdsRegister(kdsDisks, ctrl->pname, KMKSET(0,0));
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
    ataQueueSetup(nfo,ctrl);
  }
  sign("- all done\n");
  anykey();
  return intleave(SUCCESS);
}

extern ioAtaController ataPrimary;
extern ioAtaController ataSecondary;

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

  sign("installing IRQ handlers for controller operations...\n");
  anykey();

  ioFeatures=ataRegisterFeatures();
  ataBus=ioCreateBus("ata");

  ataQueueInit();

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
