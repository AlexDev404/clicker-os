/* -- slang -- */
/*************************************************************
 ** First "real" driver ever for Clicker, will be massively **
 ** inspired from The Mobius driver.                        **
 **---------------------------------------------------------**
 ** This driver implements LBA server for dev.disk:block    **
 ** its role is just to issue requests and send them to the **
 ** queue scheduler for the controller.                     **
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



//! performs a "read block" 
/*! a new request is constructed from the message parameters, and 
 *  the pages that cover the requested buffer are locked and used
 *  to construct an ioPagesList structure.
 *
 *  The request is then transmitted to the list scheduler for submission
 *
 *  \param m.dev : the device identifier for the target disk
 *  \param dev : the ataDevice structure registered as the server instance
 *     for the given m.dev identifier.
 *  \param m.id : the first logical block to be transferred.
 *  \param m.sectors : the amount of blocks to be transferred.
 *  \param m.target : the logical (kernel segment-relative) address where
 *     the data should be moved to.
 *  
 *  \todo add code that check parameters and split large requests 
 *    according to the "burst" capacity of the drive.
 *  
 *  \exception
 *    KERR_IO_LOCKING if two request are issued for the same pages.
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
  
  if (!(pl=ioBufferLock(at, m->sectors*SECTOR_SIZE)) || !rq) goto fail;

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


//! perform a write access.
/*! \todo  not implemented 
 */
int doWrite(ataDevice *dev, register struct io_write_msg *m)
{
  return KERR_IO_UNKNOWN;
}


//! perform a synchronization request
/*! \todo not implemented 
 */
int doSync(ataDevice* dev, register struct io_sync_msg *m)
{
  return KERR_IO_UNKNOWN;
}


/**
 *  This pointer remembers the location of the "policy info structure"
 *  of the service, which is necessary to add/delete instances.
 */
ioPolicyInfo *policy_ptr;

/**
 *  This pointer remembers the location of our own implementation 
 *  structure, which is necessary to add/delete instaces.
 */
kdsImplement *server_ptr;

server("ide-lba","dev.disk")
implements("block")
     method("read") doRead(ataDevice* dev, register struct io_read_msg* m);
     method("write") doWrite(ataDevice* dev, register struct io_write_msg* m);
     method("sync") doSync(ataDevice* dev, register struct io_sync_msg* m);
end

/*! conforming to system.policy.device, our driver catch the policy and
 *  implementation pointers at wake-up
 */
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



#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto fail;} //#!error

//! callback function for starting a read request.
/*! this function will be called by the controller when it is ready
 *  to issue this request, or by the queue scheduler if the controller
 *  was idle and this request was atop of the list.
 *
 *  \note
 *     despites it's unnecessary, interrupts are locked while programming
 *     the controller, so that 'issued command' appears before the interrupt
 *     logs, in case of a veryveryfast drive.
 *
 *  \exception
 *     KERR_HARDWARE if the controller cannot be programmed. In this 
 *     case, the 'failed' event for the request is sent to the requestor
 *     thread.
 *
 *  \param c: the controller structure. we assume it is an ioAtaController.
 *  \param r: the request structure. we assume it is an ioAtaDataRequest.
 */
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
  ctrl->needReset++;
  eSend(request->header.requestor->pnfo, 
	request->failed, ctrl->status+request->count*256, request->header.block);
  return SUCCESS;
}
//#!!
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) return x  //#


//! completes a read request.
/*! Check the status of the controller and read the data if everything is 
 *  fine. send either completed or failed event accordingly.
 *
 *  \todo 
 *    in case of a multi-sector request, we should not emit the event 
 *    before we read all the sectors.
 */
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

//! add a device to the server.
/*! this creates an ataDevice structure based on the ioDeviceNfo and
 *  adds it as an instance of the server for disk:block interface.
 *
 *  we also create a client of disk:schedule that this device will use.
 *
 *  This function is called through the ioDriverControl structure by
 *  the ioBroker component when a new device has been found for this
 *  driver.
 */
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


//! driver control block
/*! this function is returned to the caller of init() and forwared
 *  as the result of modLoad() accordingly to device drivers programming
 *  conventions in Clicker. It can be used by the ioBroker module to
 *  add/remove/list devices to the loaded drivers
 */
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
