/******************************************************************
 ** Input/Output subsystem ...                                   **
 ** Core functions to access ATA disks.                          **
 ** These are a sort of "bottom up" layer atop of IDE programming**
 **--------------------------------------------------------------**
 ** include:                                                     **
 ** + reset the ATA controller : ksyms.io.ata.reset              **
 ** + wait until a status appears : ksyms.io.ata.waitFor         **
 ** - read and write datas : ksyms.io.ata.(read|write)           **
 ** - program disk and blocks : ksyms.io.ata.set                 **
 **--------------------------------------------------------------**
 ** Initial release : Pype - 10.02.03                            **
 **    massively inspired from ATA.C driver of The Mobius        **
 **    Id: ata.c,v 1.16 2002/04/12 01:23:47 pavlovskii Exp       **
 ** Last Debug :                                                 **
 ** Pype - 11.03.03 -- badly behaved list when similar deadlines **
 ******************************************************************/
@plugin "symbols.pl","client.pl"
symbols "atacore";
client "timing":notify as tin;
client "sys.iobroker":manager as io;

#include <sys/io.h>
#include <sys/naming.h>
#include <sys/interrpt.h>
#include <sys/process.h>
#include <sys/thread.h>
#include <api/ioman.sym>
#include <buffer.h>
#include <drivers.h>
#include <resource.h>
#include <ata.h>
#include "noexport.h"


extern int fastClock;

#define ATA_STATUS_WAITTIME 50*(fastClock?:1)
#define DEFAULT_CPUSPEED 10


group "system" {
  unsigned import("hardware.cpuspeed") cpuspeed=DEFAULT_CPUSPEED;
}

group "ksyms.io" {
  group "ata" {
     

//! waits until a given condition appears on the STATUS register.
/*! this is a busy-waiting loop (assuming the controller will respond
 *  fast enough). As it can wait up to 5000 clock tics, it should be
 *  wise to start re-scheduling or to make it probed by the timer if
 *  it hasn't turned to the proper value after the first IRQ0 fired
 *  up.
 *
 *  WARNING: it might turn to a dead end if interrupts are disabled.
 */
kStatus export("waitFor") ataWaitFor(ioAtaController *ctrl, byte mask, byte value) 
{
  timeID notifier;
  byte status;
  volatile byte *timeout=&ctrl->timeout;

  enter(DBIO,"ata::waitfor");
  *timeout=0;
  if ((inb(ctrl->base+REG_STATUS)& mask)==value) return intleave(SUCCESS);

  sign("programming the time-out (store value @%x): ",timeout);
  anykey();
  notifier=tinSetAfter(ATA_STATUS_WAITTIME,&ctrl->timeout);
  sign("%i ticks to go for %x",ATA_STATUS_WAITTIME,notifier);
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
    tinCancel(notifier);
    sign("wait_for completed succesfully. status=%i",status);
    anykey();
    return intleave(SUCCESS);
  }
}


     //! emits datas to the disk.
     /*! please note that this is *not* enough to write to a sector.
      *  this function is just designed to be called by issue() or
      *  handle() callbacks, and should only be called once the
      *  target block address has been set up.
      */

kStatus export("write") ataDoWrite(ioAtaController *ctrl, ioPagesList* io, dword from)
{
    word *buf;
    unsigned int i;

    enter(DBIO,"ata::doWrite");

    if (!(buf = ioBufferMap(io,from, SECTOR_SIZE)))
      errlog(KLOG_ERROR,0,"cannot map memory for diskwrite");
    
    sign("buffer mapped @%x",buf);
    for (i=0;i<SECTOR_SIZE/2;i++)
      outw(buf[i],ctrl->base + REG_DATA);
    
    ioBufferUnmap(io,buf,SECTOR_SIZE);
    return intleave(SUCCESS);
}


     //! reads datas from the disk.

kStatus export("read") ataDoRead(ioAtaController *ctrl, ioPagesList* io, dword from)
{
  word *buf;
  unsigned int i;
  enter(DBIO,"ata::doRead");

  if (!(buf=ioBufferMap(io, from, SECTOR_SIZE)))
    errlog(KLOG_ERROR,0,"cannot map memory for diskread");

  sign("buffer mapped @%x",buf);
  anykey();
  for (i=0;i<SECTOR_SIZE/2;i++)
    buf[i]=inw(ctrl->base + REG_DATA);
  
  ioBufferUnmap(io,buf, SECTOR_SIZE);
  return intleave(SUCCESS);
}
/*! performs operations required to send 'cmd' to the controller.
 *  also sets up address registers according to addr.
 */

kStatus export("setup") ataSetup(ioAtaController *ctrl, union ataAddr addr, byte cmd,
		      byte count)
{
  enter(DBIO,"ataCtrl::setup");
  
  if (ctrl->needReset) ataReset(ctrl);
  
  if (!ataWaitFor(ctrl, STATUS_BSY,0)) errlog(KLOG_ERROR,KERR_HARDWARE,
					      "controller not ready");
  
  sign("sending head, drive & lba bit");
  outb(addr.chs.ldh,ctrl->base+REG_LDH);
  
  if (!ataWaitFor(ctrl, STATUS_BSY,0)) errlog(KLOG_ERROR,KERR_HARDWARE,
					      "drive not ready");
  if (count) {
    kSysLock(&ctrl->lock);
    outb(CTL_EIGHTHEADS,  ctrl->base+REG_CTL); // ??
    outb(0,               ctrl->base + REG_PRECOMP);
    outb(count,           ctrl->base + REG_COUNT);
    outb(addr.chs.sector, ctrl->base + REG_SECTOR);
    outb(addr.chs.cyl_lo, ctrl->base + REG_CYL_LO);
    outb(addr.chs.cyl_hi, ctrl->base + REG_CYL_HI);
    
    sign("sending command byte");
    
    outb(cmd,             ctrl->base + REG_COMMAND);
    kSysUnlock(&ctrl->lock);
  } else {
    outb(cmd,             ctrl->base + REG_COMMAND);
  }
  return intleave(SUCCESS);

}


//! send a "reset" command to the controller.
/*! that command is just a pulse with "RESET|INT_DISABLE" on the control
 *  port for 400ns.
 */
void export("reset") ataReset(ioAtaController *ctrl)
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
}
}

volatile extern unsigned uptime;


/*! waits for a given amount of nanonsecond
 */
void _nanosleep(unsigned count) 
{
  unsigned usec=((count/1000)*1193)/1000;
  byte lo,hi,lo2,hi2;

  do {
    lo2=lo=inb(0x40);
    hi2=hi=inb(0x40);
    for (;lo==lo2 && hi==hi2;) {
      lo2=inb(0x40);
      hi2=inb(0x40);
    }
  } while (usec--);
}
