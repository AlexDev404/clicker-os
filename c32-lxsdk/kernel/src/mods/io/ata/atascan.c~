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
