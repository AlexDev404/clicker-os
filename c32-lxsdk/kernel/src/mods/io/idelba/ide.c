/* -- slang -- */
/*************************************************************
 ** First "real" driver ever for Clicker, will be massively **
 ** inspired from The Mobius driver.                        **
 **---------------------------------------------------------**
 ** Initial Release: Pype @ 01.06.03                        **
 *************************************************************/
#define __DEBUG__
#include <api/kernel.api>
#include <sys/global.h>


#define __DEV__DISK_BLOCK_PREFIX(x) io##x
#define __DEV__DISK_SCHEDULE_PREFIX(x) ioq##x

#include <api/disk.api>
#include <api/ioman.sym>
#include <api/atacore.sym>
#include <sys/io.h>
#include <sys/thread.h>
#include <drivers.h>
#include <buffer.h>
#include <sys/naming.h>
#include <ata.h>

#include <slang.h>


ioDiskIssueRequestFct _issueRead;
ioDiskProcessIrqFct _handleRead;



/** enqueues a disk read request.
 *
 * -- todo -- 
 * add code that check parameters and split large requests 
 * according to the "burst" capacity of the drive.
 */
int doRead(ataDevice *dev, register struct io_read_msg *m)
{
  struct ioq_submit_msg mm;
  ioAtaDataRequest *rq=kalloc(KMEM_KERNEL,sizeof(ioAtaDataRequest));
  ioPagesList *pl=NULL;
  dword at=(dword)l2a(m->target);

  enter(DBIO,"ide::read");

  sign("received a read-request for %i, blocks [%i..%i[ -> %x\n",
       m->dev,m->id,m->id+m->sectors, m->target);
  
  if (!(pl=ioBufferLock(at, m->sectors*SECTOR_SIZE))) goto fail;

  sign("pages list@%x. initializing request@%x\n",pl,rq);
  *rq=(ioAtaDataRequest) {
    header: {
      block:m->id,
      requestor: getSysGlocals()->thread,
      issue: _issueRead,
      handle: _handleRead,
    },
    pages: pl,
    count: m->sectors,
    dev:dev,
    completed: m->done,
    failed: m->done,
  };
  
  sign("preparing queuer request\n");
  mm=(struct ioq_submit_msg){dev:m->dev, rq:&rq->header};
  sign("submitting request to %x\n",dev->queue);
  return intleave(kdsInvoque(dev->queue,__DEV__DISK_SCHEDULE_SUBMIT,&mm));

 fail:
  if (pl) ioBufferUnlock(pl,at,m->sectors*SECTOR_SIZE);
  if (rq) kfree(rq);
  m->status=geterrno();
  return intleave(KDSE_OK);
}

int doWrite(ataDevice *dev, register struct io_write_msg *m)
{
  return KERR_IO_UNKNOWN;
}

int doSync(ataDevice* dev, register struct io_sync_msg *m)
{
  return KERR_IO_UNKNOWN;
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


//! callback function for starting a read request.
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto fail;} //#!error
kStatus _issueRead(void *c, struct ioDiskRequest* r)
{
  ioAtaController *ctrl=c;
  ioAtaDataRequest *request=(ioAtaDataRequest*)r;
  ataDevice *device=request->dev;

  union {
    ioDiskBlock lba;
    struct {
      unsigned sector:8;
      unsigned cyl_lo:8;
      unsigned cyl_hi:8;
      unsigned ldh:8;
    } chs;
  } addr;

  enter(DBIO,"idelba(kdrv)::issueRead");

  addr.lba=request->header.block;
  addr.chs.ldh&=0x0f;
  addr.chs.ldh|=device->nfo->ldhDefault;
  
  sign("sending SCCH=%ac\n",4,&addr);
  
  if (ctrl->needReset) ataReset(ctrl);

  if (!ataWaitFor(ctrl, STATUS_BSY,0)) errlog(KLOG_ERROR,KERR_HARDWARE,
					      "controller not ready");

  sign("sending head, drive & lba bit");
  outb(addr.chs.ldh,ctrl->base+REG_LDH);

  if (!ataWaitFor(ctrl, STATUS_BSY,0)) errlog(KLOG_ERROR,KERR_HARDWARE,
					      "drive not ready");

  kSysLock(&ctrl->lock);
  outb(CTL_EIGHTHEADS,  ctrl->base+REG_CTL); // ??
  outb(0,               ctrl->base + REG_PRECOMP);
  outb(request->count,  ctrl->base + REG_COUNT);
  outb(addr.chs.sector, ctrl->base + REG_SECTOR);
  outb(addr.chs.cyl_lo, ctrl->base + REG_CYL_LO);
  outb(addr.chs.cyl_hi, ctrl->base + REG_CYL_HI);

  sign("sending read command");
  anykey();
  outb(CMD_READ,        ctrl->base + REG_COMMAND);

  log(KLOG_LOG, 0, "issued read command to %s",ctrl->pname);
  kSysUnlock(&ctrl->lock);

  return intleave(SUCCESS);

 fail:
  eSend(request->header.requestor->pnfo, 
	request->failed, ctrl->status+request->count*256, request->header.block);
  return SUCCESS;
}
//#!!
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) return x  //#


kStatus _handleRead(void* c, ioDiskRequest *r, byte stat)
{
  ioAtaController *ctrl=c;
  ioAtaDataRequest *rq=(ioAtaDataRequest*)r;
  
  enter(DBIO,"IDE::handle_read");
  if (stat&STATUS_ERR) {
    log(KLOG_LOG,KERR_HARDWARE,"[IDE]: read failed %x, %x",rq->header.block,
	rq->count);
    eSend(rq->header.requestor->pnfo, rq->failed, stat+rq->count*256, 
	  rq->header.block);
  } else {
    log(KLOG_DEBUG,0,"[IDE]: read completed %x, %x",rq->header.block, rq->count);
    ataDoRead(ctrl,rq->pages,0);
    eSend(rq->header.requestor->pnfo, rq->completed, stat+rq->count*256, 
	  rq->header.block);
  }
  return intleave(SUCCESS);
}



kdsService *diskService;


kStatus ataAddDevice(ioDeviceNfo *dev) 
{
  ataDevice* d=kalloc(KMEM_KERNEL,sizeof(ataDevice));

  enter(DBIO,"idelba(kdrv)::addDevice");
  d->nfo=(ioAtaDeviceNfo*)(dev->data);
  d->head.id=d->nfo->ID;
  d->queue=kdsAddClient(diskService,"schedule",NULL,NULL);
  if (d->queue) {
    d->queue->preferences=(void*)d->head.id;
    ioAddInstance(policy_ptr, d, server_ptr);
    return intleave(SUCCESS);
  } else errlog(KLOG_ERROR,KERR_NOENT,"cannot build client");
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
