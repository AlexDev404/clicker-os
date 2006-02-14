/******************************************************************
 ** Input/Output subsystem ...                                   **
 ** Ata drivers scanning                                         **
 **--------------------------------------------------------------**
 ** Initial release : Pype - 10.02.03                            **
 **    massively inspired from ATA.C driver of The Mobius        **
 **    Id: ata.c,v 1.16 2002/04/12 01:23:47 pavlovskii Exp       **
 *  - known bug: on QEMU, waits too long for non-existing devices**
 ** Last Debug :                                                 **
 ** Pype - 11.03.03 -- badly behaved list when similar deadlines **
 ** Pype - 14.02.06 -- ATAPI and others, thanks to Hale.         **
 ******************************************************************/
@plugin "client.pl","symbols.pl","driver.pl","error.pl"
  client "timing":wakeup as tiw;
client "sys.iobroker":manager as io;
using "dev.disk":block as hdd;

#include <sys/io.h>
#include <sys/naming.h>
#include <sys/interrpt.h>
#include <sys/process.h>
#include <sys/thread.h>
#include <resource.h>
#include <sys/tracking.h>

#include "noexport.h"



kdsNamer *ioFeatures;
ioOwner ioAtaModule;
ioBusNfo *ataBus;

@driver {
 bus: "bus"; int x;
 request: "BOOTLOAD"(0x20); int y;
 support: "atascan"; int z;
}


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

typedef enum ataDriveType 
  {
    ATADEV_NODEVICE,
    ATADEV_PATA,
    ATADEV_SATA,
    ATADEV_PATAPI,
    ATADEV_SATAPI,
    ATADEV_UNKNOWN,
  }
ataDriveType;
   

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
  ioAtaNoticeRequest *r=(ioAtaNoticeRequest*) rq;
  enter(DBIO|DBSYNC,"atascan::identified");
  kpSend2(r->header.replyport,HDD_COMPLETED,r->command, stat);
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
			 int drive, struct ataIdentify *info, int isPacket)
{
  timeID notifier;

  kPort port=kpDefault();
  struct _Msg msg;

  ioAtaNoticeRequest *rq=kalloc(KMEM_KERNEL,sizeof(ioAtaNoticeRequest));

  enter(DBIO,"ataCtrl::identify");
  if (!rq) return intleave(FAIL);

  ctrl->handler->info.flags|=IRQ_ACTIVE;
   
  sign("sending the command byte.\n");
  anykey();

  *rq=(ioAtaNoticeRequest) {
    header:{
      next:NULL, 
      block: DISKBLK_NONE,
      issue:NULL, 
      handle:_identified, 
      replyport:port,

    },
    command:ATA_IDENTIFY,
  };
  ctrl->status=STATUS_BSY;
  
  kSysLock(&ctrl->lock);
  // XXX: a bit hackish because we know the service isn't running yet.
  ctrl->pending.request=(ioDiskRequest*)rq;
  if (!isPacket) {
    outb(ctrl->base+REG_COMMAND,ATA_IDENTIFY);
    kaStep("sent ATA_IDENTIFY command to %s %s",ctrl->pname,drive_name[drive]);
  } else {
    outb(ctrl->base+REG_COMMAND,ATAPI_IDENTIFY);
    kaStep("sent ATAPI_IDENTIFY cmd to %s %s",ctrl->pname,drive_name[drive]);
  }

  notifier=tiwSetAfter(ATA_STATUS_WAITTIME,port);
  sign("waiting for a message");
  kpReceive(port,&msg);

  ctrl->pending.request=NULL;
  kSysUnlock(&ctrl->lock);
  tiwCancel(notifier);
  if (!msg.code) {
    errka(KERR_HARDWARE,"ATA: operation timed out");
  } else if(msg.code==HDD_COMPLETED) {
    short *ptr=(short*) info;
    int i;

    byte status=inb(ctrl->base+REG_STATUS);

    kaStep("IDENTIFY completed with status %1x",status);

    if ((status&STATUS_BSY) || !(status&STATUS_RDY) || (status&STATUS_ERR))
      errka(KERR_HARDWARE,"ATA has bad status (no controller ?)");

    sign("extracting data from disk ...");
    // XXX: can we rely this? what if another command was issued ?
    for (i=0;i<256;i++) ptr[i]=inw(ctrl->base+REG_DATA);
    sign("done\n");
    anykey();
    return intleave(SUCCESS);
  } else {
    errka(KERR_HARDWARE,"IDENTIFY FAILED with message %i (err=%i)",
	  msg.code, errno);
  }
  return intleave(FAIL);
  @error {
    if (rq) kfree(rq);
  }
    
}
/* this will scan the ports of one disk and tell whether it is present
 * or not -- technique comes from Hale's ATADRV.
 * 55/AA/55 patterns make sure there are no 'floating wires' here and
 * that both registers were working properly (e.g. reading two different
 * registers with opposite patterns read two different values).
 * 
 * This can be performed before ataReset() is called on the controller,
 * but should be executed on both drives of the channel.
 */
kStatus _testIfDrive(ioAtaController *ctrl, unsigned drive)
{
  outb(ctrl->base+REG_LDH,ldh_init(drive));
  nanosleep(400);
   
  outb(ctrl->base + REG_COUNT,0x55);
  outb(ctrl->base + REG_SECTOR,0xAA);
  outb(ctrl->base + REG_COUNT,0xAA);
  outb(ctrl->base + REG_SECTOR,0x55);
  outb(ctrl->base + REG_COUNT,0x55);
  outb(ctrl->base + REG_SECTOR,0xAA);
  if (inb(ctrl->base + REG_COUNT) != 0x55 ||
      inb(ctrl->base + REG_SECTOR) != 0xAA) return FAIL;
  else return SUCCESS;
}

/* test the state of the controller after reset to tell what kind of 
 * device we have. 'magic' numbers comes from Hale's driver.
 */
ataDriveType _tellType(ioAtaController* ctrl, unsigned drive)
{
  unsigned sc,sn;
  sc = inb(ctrl->base + REG_COUNT);
  sn = inb(ctrl->base + REG_SECTOR);
  
  if (sc==1 && sn==1) {
    unsigned st=inb(ctrl->base + REG_STATUS);
    unsigned cl=inb(ctrl->base + REG_CYL_LO);
    unsigned ch=inb(ctrl->base + REG_CYL_HI);
    
    /* now let's differentiate ATA, ATAPI, SATA and SATAPI */
    if (cl==0x14 && ch==0xEB) return ATADEV_PATAPI;
    if (cl==0x69 && ch==0x96) return ATADEV_SATAPI;
    if (cl==0 && ch == 0) return ATADEV_PATA;
    if (cl==0x3c && ch==0xc3) return ATADEV_SATA;
    /* vv for weird QEMU devices */
    if (cl==0xff && ch==0xff) return ATADEV_NODEVICE;
  } else return ATADEV_NODEVICE;
  
  return ATADEV_UNKNOWN;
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
  int devices=0;

  enter(DBIO|DBINIT,"ataCtrl::init");
  sign("initializing controller at %x:\n",ctrl->base);

  if (!_testIfDrive(ctrl,0)) log(KLOG_LOG,0,"no device on %s master",ctrl->pname);
  else devices|=1;
  if (!_testIfDrive(ctrl,1)) log(KLOG_LOG,0,"no device on %s slave",ctrl->pname);
  else devices|=2;
   
  sign("- checking for controller ...");
  ataReset(ctrl);
  log(KLOG_LOG,0,"detecting drives on %s",ctrl->pname);
  {
    kPort port=kpDefault();
    struct _Msg msg;
    /** detection success is sensible to this value. 20 seems not to be 
     *   enough. 200 seems a nice value.
     */
    tiwSetAfter(200,port);
    sign("waiting for a message");
    kpReceive(port,&msg);
  }

   
  /* mobius trick never gave exceptionnally good results, but it works.
   * the 'testIfDrive()' before resetting (and we might not even reset
   * if no drive at all is present) might still give good results.
   */
#ifdef __USE_MOBIUS_TRICK__
  /** here, we use a small trick: if a controller is present, we should
   *  be able to read and write its registers. So we just pick up a register
   *  that does nothing unless a command is sent (for instance, one of the
   *  registers that carry the address of the next operation), we get its
   *  actual content, and we see if we can write and re-read the *negation*
   *  of this actual content (no controller  --> port is read as a constant)
   */
  {
    byte r,r2;
    r=inb(ctrl->base + REG_CYL_LO);
    outb(ctrl->base + REG_CYL_LO,(~r));
    for (i=0;i<3;i++) {
      sign("read out %i,",r);
      r2=inb(ctrl->base + REG_CYL_LO);
      if (r2 == r)  {
	sign("(%i) not found, sorry.\n",r2);
	log(KLOG_LOG,KERR_HARDWARE,"%s@%x not found (m0bius %i==%i)",ctrl->pname,ctrl->base,r,r2);
      } else {
	log(KLOG_LOG,0,"ctrl->%s found. (mobius %i!=%i)",ctrl->pname,r,r2);
	break;
      }
    }
    outb(ctrl->base + REG_CYL_LO,r);
	
  }
  if (i==3) 
    errlog(KLOG_LOG,KERR_HARDWARE,"still no success with %s. giving up.",ctrl->pname);   
#endif   
  sign("- adding controller to KDS...");
  anykey();
   
  kdset=ioTellWhere("disk",ctrl->pname);
  if (!kdset) errlog(KLOG_ERROR,0,"cannot register disk.%s.*",ctrl->pname);
  kdsRegister(kdset,"controller",KPTR(ctrl));

  sign("done\n");

  for (i=0;i<DRIVES_PER_CONTROLLER;i++) {
    ioAtaDeviceNfo *nfo=NULL;
    struct ataIdentify info;

    if (!(devices & (1<<i))) continue;
      
    log(KLOG_LOG,0,"- scanning %s drive on %s...",drive_name[i],ctrl->pname);
    sign("selecting driver:");
    anykey();
    if (!ataWaitFor(ctrl, STATUS_BSY,0)) errka(KERR_HARDWARE,"controller not ready");
    outb(ctrl->base+REG_LDH,ldh_init(i));
    if (!ataWaitFor(ctrl, STATUS_BSY,0)) errka(KERR_HARDWARE,"drive not ready");
    anykey();
      
    switch(_tellType(ctrl,i)) {
    case ATADEV_NODEVICE:
      /* silently ignore if no device present */
      kaStep("seems to be no device.",ctrl->pname,drive_name[i]);
      continue;
      //      
    case ATADEV_SATA:
      log(KLOG_WARNING,0,"SATA drive detected on %s:%s",ctrl->pname,drive_name[i]);
    case ATADEV_PATA:
      if (!ataIdentifyDrive(ctrl,i,&info,0)) {
	if (errno==KERR_HARDWARE) log(KLOG_LOG,0,"no such drive ?");
	nfo=NULL;
      } else {
	sign("- creating device info ...\n");
	anykey();
	if (!(nfo=ataCreateDeviceNfo(&info,ctrl,i))) 
	  errsign(0,"can't create info structure");
	break;
      }
      
    case ATADEV_SATAPI:
    case ATADEV_PATAPI:
      log(KLOG_WARNING,0,"(xp) ATAPI drive detected on %s:%s",ctrl->pname,drive_name[i]);
      if (!ataIdentifyDrive(ctrl,i,&info,1))
	log(KLOG_LOG,0,"errno = %x - ATAPI identify failed");
      else {
	nfo=atapiCreateDeviceNfo(&info,ctrl,i);
      }
      break;
    default:
      log(KLOG_DEBUG,0,"ignoring unknown device on %s:%s (%2x.%2x)",ctrl->pname,drive_name[i],  inb(ctrl->base + REG_CYL_LO), inb(ctrl->base + REG_CYL_HI));
    }
    if (nfo) {
      ataRegister(kdset,drive_name[i],nfo);
      ataQueueSetup(nfo,ctrl);
    }
    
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
  kStatus ok=FAIL;
  enter(DBIO|DBINIT,"ATA::scan");

  sign("installing IRQ handlers for controller operations...\n");
  anykey();

  ioFeatures=ataRegisterFeatures();
  ataBus=ioCreateBus("ata");

  ataQueueInit();
  ataGetBusMaster(&ataPrimary, &ataSecondary);

  log(KLOG_DEBUG,0,"detecting ATA drives");
  sign("initializing...\n");
  anykey();
  ok|=ataInitController(&ataPrimary);
  sign("initializing again...\n");
  anykey();
  ok|=ataInitController(&ataSecondary);
  


  sign("all done\n");
  anykey();
  return intleave(ok);
}
