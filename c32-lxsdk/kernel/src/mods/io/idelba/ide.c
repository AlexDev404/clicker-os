/* -- slang -- */
/*************************************************************
 ** First "real" driver ever for Clicker, will be massively **
 ** inspired from The Mobius driver.                        **
 **---------------------------------------------------------**
 ** Initial Release: Pype @ 01.06.03                        **
 *************************************************************/
#define __DEBUG__
#include <sys/global.h>
#include <api/kernel.api>

#define __DEV_DISK_BLOCK_PREFIX(x) io##x

#include <api/disk.api>

#include <sys/io.h>
#include <drivers.h>
#include <sys/naming.h>
#include <ata.h>

#include <slang.h>
/** enqueues a disk read request.
 */
kdsError _read(ioAtaDevice *dev, register struct io_read_msg *m)
{
  enter(DBIO,"ide::read");

  sign("received a read-request for %i, blocks [%i..%i[ -> %x",
       m->dev,m->id,m->id+m->sectors, m->target);

  

  
  return intleave(KDSE_OK);

}

kdsError _write(ioAtaDevice *dev, register struct io_write_msg *m)
{

}

kdsError _sync(ioAtaDevice* dev, register struct io_sync_msg *m)
{

}


server("ide-lba","dev.disk")
implements("block")
     method("read") _read(ioAtaDevice* dev, register struct io_read_msg* m);
     method("write") _write(ioAtaDevice* dev, register struct io_write_msg* m);
     method("sync") _sync(ioAtaDevice* dev, register struct io_sync_msg* m);
end
end

symbols
group("system.device.disk")
     import("ide0.controller") ioAtaController* primary=NULL;
end
end




kStatus init()
{

  return (kStatus) driver;
}
