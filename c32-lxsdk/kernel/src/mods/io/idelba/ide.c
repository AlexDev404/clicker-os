/* -- slang -- */
/*************************************************************
 ** First "real" driver ever for Clicker, will be massively **
 ** inspired from The Mobius driver.                        **
 **---------------------------------------------------------**
 ** Initial Release: Pype @ 01.06.03                        **
 *************************************************************/

#include <sys/global.h>
#include <api/kernel.api>


#define __DEV_DISK_BLOCK_PREFIX(x) io##x

#include <slang.h>
#include <sys/io.h>
#include <sys/driver.h>
#include <sys/naming.h>
#include <sys/interrpt.h>

#include "../ata/ata.h"
/** enqueues a disk read request.
 */
kdsError _read(ioAtaDevice *dev, register struct io_read_msg *m)
{
  enter(DBIO,"ide::read");

  
  return intleave(KDSE_OK);

}


server("ide-lba","dev.disk")
implements("block")
     method("read") _read(ioAtaDevice* dev, register struct io_read_msg* m);
     method("write") _write(ioAtaDevice* dev, register struct io_write_msg* m);
     method("sync") _sync(ioAtaDevice* dev, register struct io_sync_msg* m);
end
end

irqHandler ataPIrq={pname:"ide.c primary"};
irqHandler ataSIrq={pname:"ide.c secondary"};

symbols
group("system.device.disk")
     import("ide0.controller") ioAtaController* primary=NULL;
end
end




kStatus init()
{

  return (kStatus) driver;
}
