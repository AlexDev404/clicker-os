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

#define __DEV__DISK_BLOCK_PREFIX(x) io##x
#define __DEV__DISK_SCHEDULE_PREFIX(x) ioq##x

#include <api/disk.api>
#include <api/ioman.sym>

#include <sys/io.h>
#include <drivers.h>
#include <sys/naming.h>
#include <ata.h>

#include <slang.h>





/** enqueues a disk read request.
 */
int doRead(ataDevice *dev, register struct io_read_msg *m)
{
  struct ioq_submit_msg mm;
  
  enter(DBIO,"ide::read");

  sign("received a read-request for %i, blocks [%i..%i[ -> %x",
       m->dev,m->id,m->id+m->sectors, m->target);

  

  
  return intleave(KDSE_OK);

}

int doWrite(ataDevice *dev, register struct io_write_msg *m)
{

}

int doSync(ataDevice* dev, register struct io_sync_msg *m)
{

}

ioPolicyInfo *policy_ptr;
kdsImplement *server_ptr;

server("ide-lba","dev.disk")
implements("block")
     method("read") doRead(ataDevice* dev, register struct io_read_msg* m);
     method("write") doWrite(ataDevice* dev, register struct io_write_msg* m);
     method("sync") doSync(ataDevice* dev, register struct io_sync_msg* m);
end
_wake_ _wakeup(kdsImplement *imp, ioPolicyInfo *pol)
{
  policy_ptr=pol;
  server_ptr=imp;
}
end

symbols
group("system.device.disk")
     import("ide0.controller") ioAtaController* primary=NULL;
     import("ide1.controller") ioAtaController* secondary=NULL;
end
end


kdsService *diskService;


kStatus ataAddDevice(ioDeviceNfo *dev) 
{
  ataDevice* d=kalloc(KMEM_KERNEL,sizeof(ataDevice));

  enter(DBIO,"idelba(kdrv)::addDevice");
  d->nfo=(ioAtaDeviceNfo*)(dev->data);
  d->head.id=d->nfo->ID;
  d->queue=kdsAddClient(diskService,"schedule",NULL,NULL);
  d->queue->preferences=(void*)d->head.id;

  ioAddInstance(policy_ptr, d, server_ptr);
  return intleave(SUCCESS);
}

ioDriverControl driver={
  ataAddDevice, 
  NULL, 
  NULL
};


kStatus init()
{
  if (!(diskService=kdsLookup(NULL,"services.dev.disk",NULL).ptr))
    return FAIL;
  return (kStatus) &driver;
}

 
service("disk","device")
  interface("block",{"read","write","sync"});
 interface("schedule",{"submit","cancel"});
end
