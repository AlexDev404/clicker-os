/* -- slang -- */
/******************************************************************
 ** Input/Output subsystem ...                                   **
 ** Ata drivers scanning                                         **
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

symbols 
/*! should be the amount of cycles required for 1 microsecond. 1GHz assumed
 *  if the system doesn't know it ;)
 */
import("system.hardware.cpuspeed") unsigned cpuspeed=1000;
end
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


//! send a "reset" command to the controller.
/*! that command is just a pulse with "RESET|INT_DISABLE" on the control
 *  port for 400ns.
 */
void ataReset(ioAtaController *ctrl)
{
  enter(DBIO,"ataCtrl::reset");
  sign("/~~");
  outb(ctrl->base+REG_CTL,CTL_RESET|CTL_INTDISABLE);
  /** here should come a small delay, 400ns according to Mobius */
  _nanosleep(400);

  outb(ctrl->base+REG_CTL,0);
  sign("\__");
  leave();
}

//! identifies drives on a given controller within KDS.
/*! the ioAtaDeviceNfo for primary slave will be in
 *  kds://system.device.disk.ide0.slave
 */
char drive_names[]={"master","slave"};


kStatus ataInitController(ioAtaController *ctrl)
{
  byte r;
  kdsNamer *kdset=NULL;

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
  r=inb(ctrl->base + REG_CYL_LO);
  out(ctrl->base + REG_CYL_LO, ~r);
  if (in(ctrl->base + REG_CYL_LO) == r)  {
    sign("not found, sorry.\n");
    return intleave(FAIL);
  } else sign("ok.\n");

  kdset=(kdsNamer*)kdsRegister(_kds("system.device.disk"),ctrl->pname,KSET(NULL));
  if (!kdset) errsign(0,"cannot register disk.%s.*",ctrl->pname);
  kdsRegister(kdset,"controller",KPTR(ctrl));

  for (i=0;i<DRIVES_PER_CONTROLLER;i++) {
    ioAtaDeviceNfo *nfo=kalloc(KMEM_USER,sizeof(ioAtaDeviceNfo)+
			       sizeof(ioAtaGeometry)+ATA_NFO_MODEL_SIZE
			       ATA_NFO_SERIAl_SIZE+ATA_NFO_FIRMWARE_SIZE);
    if (!nfo) errsign(0,"can't create info structure");
    *nfo=(ioAtaDevice){
      ID:0, mode:ATA_PHYSICAL_DEVICE,
      info:{
	physical:{
	  serial=(nfo+1),
	  firmware=(nfo+1)+ATA_NFO_SERIAL_SIZE,
	  model=(nfo+1)+ATA_NFO_SERIAL_SIZE+ATA_NFO_FIRMWARE_SIZE,
	}
      },
      geo:(nfo+1)+ATA_NFO_SERIAL_SIZE+ATA_NFO_FIRMWARE_SIZE+ATA_NFO_MODEL_SIZE,
    };
    

}



/**
 * This module will create ioDeviceInfo's for every device we find.
 * (for instance: system.io.devices.block.atapm, system.io.device.block.atasm)
 * Once the recognition is made, we will update the services.dev.block policy
 * so that a request to access one of the device will probe the best driver.
 */

kStatus init()
{
  enter(DBIO|DBINIT,"ATA::scan");

  
  
  leave();
}
