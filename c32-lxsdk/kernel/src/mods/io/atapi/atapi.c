/*************************************************************
 ** First "real" driver ever for Clicker, will be massively **
 ** inspired from The Mobius driver.                        **
 **---------------------------------------------------------**
 ** This driver implements LBA server for dev.disk:block    **
 ** its role is just to issue requests and send them to the **
 ** queue scheduler for the controller.                     **
 **---------------------------------------------------------**
 ** Initial Release: Pype @ 01.06.03                        **
 ** Last Change: Pype @ 29.06.03 : asynchronous calls need  **
 **    a pre-generated IO buffer.                           **
 *************************************************************/
@plugin "client.pl","symbols.pl","driver.pl","error.pl"

using "dev.disk":blockstream as io;
client "dev.disk":schedule as ioq;

#include <api/atacore.sym>
#include <api/ioman.sym>
#include <sys/io.h>
#include <sys/thread.h>
#include <drivers.h>
#include <buffer.h>
#include <sys/naming.h>
#include <ata.h>

@driver {
 bus: "ata";
 request: "ataLBA";
 provide: "devDISK","ATAPI-12","ataARMD";
}



int buffer_unlock_event;

ioDiskIssueRequestFct _issueRead;
ioDiskProcessIrqFct _handleRead;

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

server "dev.disk" {
  implements blockstream {

//! performs a "read block" 
/*! a new request is constructed from the message parameters.
 *  The request is then transmitted to the list scheduler for submission
 *
 *  to make operations more efficient, we allow the caller to provide a
 *  page list for the memory region he wants to access. 
 *
 *  \param m.dev : the device identifier for the target disk
 *  \param dev : the ataDevice structure registered as the server instance
 *     for the given m.dev identifier.
 *  \param m.id : the first logical block to be transferred.
 *  \param m.sectors : the amount of blocks to be transferred.
 *  \param m.target : the datastream where data should be written to.
 *     if none is provided, we assume that "offset" is an absolute address
 *     at which data should be written and we build a page list.
 *     Note that the pages list created is returned through m.target, but
 *     this means we cannot use this feature from the auto-generated stub.
 *
 *  \param m.offset : the displacement within the buffer where to write to.
 *  \todo add code that check parameters and split large requests 
 *    according to the "burst" capacity of the drive.
 *  
 *  \exception
 *    KERR_IO_LOCKING if two request are issued for the same pages.
 */
    method read(ataDevice *dev, message m) {
      @error=(KERR_IO_UNKNOWN);
      struct ioq_submit_msg mm;
      ioAtapiDataRequest *rq=NULL;
      ksWin *wwin=NULL;
      /* assume blocksize == 2048 */
      mmPages_t pages=(m->sectors/2);
      
      
      enter(DBIO,"atapi::read");
      
      /* we should create a 'window' within kernel for this request.
       * when the command will complete, we could then write data in
       * the stream, optionnally "advancing" to the next page if needed.
       */

      if (m->sectors&1) pages++;

      if (!m->target)
	errka(KERR_NOENT,"missing target");
      // just one page should be enough to send data.
      if (!(wwin=ksCreateWindow(1,KS_KERNELOWNED)) ||
	  ! ksAttachWriter(wwin,m->target, NIL_KPORT))
	errka(0,"failed to create writing window %x for box %x",wwin,m->target);
      if (ksPrepare(m->target,wwin,0,pages)!=pages)
	errka(0,"failed to prepare %i pages for writing window %x",pages,wwin);
      
      
      sign("received a read-request for %i, blocks [%i..%i[ -> %x\n",
	   m->dev,m->id,m->id+m->sectors, m->target);
      /* @@@ there's no reason to use 'kalloc' to allocate/free
       *     data requests (a cell allocator would be preferred here
       */
      if (!(rq=kalloc(KMEM_KERNEL,sizeof(ioAtaDataRequest)))) goto fail;
      sign("pages list@%x. initializing request@%x\n",m->target,rq);
      *rq=(ioAtapiDataRequest) {
	header: {
	  block:m->id,
	  replyport: kpDefault(),
	  issue: _issueRead,
	  handle: _handleRead,
	},
	window: wwin,
	offset: m->offset,
	count: m->sectors,
	dev:dev,
      };

      
      
      sign("preparing queuer request\n");
      mm=(struct ioq_submit_msg){dev:m->dev, rq:&rq->header};
      sign("submitting request to %x\n",dev->queue);
      m->status=geterrno();
      if (kdsInvoque(dev->queue,__DEV__DISK_SCHEDULE_SUBMIT,&mm)==KDSE_OK) {
	struct _Msg reply;
	anykey();
	kpReceive(kpDefault(),&reply);
      }
      m->status=geterrno();
      return intleave(KDSE_OK);
      
    fail:
      log(KLOG_ERROR,0,"[disk#%i]: cannot submit READ request", dev->head.id);
      if (rq) kfree(rq);
      m->status=geterrno();
      return intleave(KDSE_OK);
    }
    

    //! perform a write access.
    /*! \todo  not implemented 
     */
    method write(ataDevice *dev, message m) {
      return KERR_IO_UNKNOWN;
    }


    //! perform a synchronization request
    /*! \todo not implemented 
     */
    method sync(ataDevice* dev, message m) {
      return KERR_IO_UNKNOWN;
    }

  }



  /*! conforming to system.policy.device, our driver catch the policy and
   *  implementation pointers at wake-up
   */
  on wakeup(kdsImplement *imp, ioPolicyInfo *pol) {
    enter(DBIO,"IDE::wakeup");
    policy_ptr=pol;
    server_ptr=imp;
    sign("storing pol=%x, imp=%x",pol,imp);
    anykey();
    leave();
  }
}


group "system.device.disk" {
  ioAtaController* import("ide0.controller") primary=NULL;
  ioAtaController* import("ide1.controller") secondary=NULL;
}

/* send a 'command packet' to the controller. The content of the
 * packet is pointed by 'packet' and is 'size' bytes long.
 */

kStatus atapiSendPacket(ioAtaController* ctrl, size_t size, word* packet)
{
  enter(DBIO,"atapi::spacket");
  /* clear error before we start... */
  outb(ctrl->base + REG_ERROR /*feature & error, 0x1F1*/,0);
  outb(ctrl->base + REG_CYL_LO,size & 0xff);
  outb(ctrl->base + REG_CYL_HI,(size >> 8 ));
  
  /** poll status (CTRL_BSY|DRV_DRQ),0 **/
  /** from BI: poll status checks <port> & <mask> until its value
   *  is logically equivalent to the <onOff> argument.
   */
  if (!ataWaitFor(ctrl,STATUS_BSY|STATUS_DRQ,0))
    errka(KERR_HARDWARE,"ATAPI device %s@%x not ready",ctrl->pname,ctrl);

  kaStep("'ATAPI PACKET'(%i)",size);
  outb(ctrl->base + REG_COMMAND, CMD_PACKET);
  nanosleep(400);

  if (!ataWaitFor(ctrl,STATUS_BSY,0))
    errka(KERR_HARDWARE,"ATAPI timeout before packet could be transmitted");
/*  if (!ataWaitFor(ctrl,STATUS_DRQ,))
    errka(KERR_HARDWARE ,"ATAPI device %s@%x not waiting for data after PACKET cmd",
    ctrl->pname,ctrl);*/
  kaStep("transferring bytes: [%ac]",12,packet);
  {
    byte err, reason, status;
    kMutex interrupts;
    int i=0;
  
    kSysLock(&interrupts);
    for (i=0;i<12/2;i++)
      outw(ctrl->base+REG_DATA,packet[i]);
    err=inb(ctrl->base + REG_ERROR);
    reason=inb(ctrl->base + REG_REASON);
    status=inb(ctrl->base + REG_ALTSTATUS);
    
    kSysUnlock(&interrupts);
    kaStep("ATAPI registers: error=%4x reason=%4x alt=%4x",
	   err,reason,status);
  }
  return intleave(SUCCESS);
}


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
 *  \param r: the request structure. we assume it is an ioAtapiDataRequest.
 */
kStatus _issueRead(void *c, struct ioDiskRequest* r)
{
  @error=(SUCCESS);
  ioAtaController *ctrl=c;
  ioAtapiDataRequest *request=(ioAtapiDataRequest*)r;
  ataDevice *device=request->dev;
  mmPages_t bufspace;

  union ataAddr addr;

  enter(DBIO,"idelba(kdrv)::issueRead");

  /* select device */
  /*  if (!ataWaitFor(ctrl, STATUS_BSY,0)) 
      errka(KERR_HARDWARE,"drive not ready");*/
  if (!ataSelect(ctrl, device)) {
    byte stat = inb(ctrl->base+REG_ALTSTATUS);
    errka(KERR_HARDWARE,"drive not ready (stat=%2x)",stat);
  } else kaStep("device selected");
  anykey();

  /* start device if not yet started */

#define BYTE(x,p) (((x)>>(p*8))&0xff)
  {
    unsigned b = request->header.block;
    unsigned n = request->count;  /* number of 2048-bytes sectors to be read */ 
    /* command packet to read n bytes from r->id logical block.
     * see ATAPI reference document for more info.
     */
    byte pkt[12]={
      ATAPI_CMD_READ12, 0, 
      BYTE(b,3),BYTE(b,2), BYTE(b,1), BYTE(b,0),
      BYTE(n,3), BYTE(n,2), BYTE(n,1), BYTE(n,0),
      0,0
    };
    kaStep("ATAPI: READ12 [%ac]",12,pkt);
    if (!atapiSendPacket(ctrl,8192,pkt))
      errsign(0,"failed to send packet");
    else sign("packet sent. next interrupt will handle read request\n");
    anykey();
  }


  return intleave(SUCCESS);

  @error {
    ctrl->needReset++;
    kaStep("ATAPI status: status=%4x error=%4x reason=%4x alt=%4x",
	   inb(ctrl->base + REG_STATUS),
	   inb(ctrl->base + REG_ERROR),
	   inb(ctrl->base + REG_REASON),
	   inb(ctrl->base + REG_ALTSTATUS));

    kpSend2(request->header.replyport,HDD_FAILED,
	    ctrl->status+request->count*256, request->header.block);
  }
}
/*//#!!
  #undef __FAIL_RETURN(x)  //#
  #define __FAIL_RETURN(x) return x  //#
*/

//! completes a read request.
/*! Check the status of the controller and read the data if everything is 
 *  fine. send either completed or failed event accordingly.
 *
 */
diskHandleStatus _handleRead(void* c, ioDiskRequest *r, byte stat)
{
  ioAtaController *ctrl=c;
  ioAtaDataRequest *rq=(ioAtaDataRequest*)r;
  
  enter(DBIO,"atapi::handle_read");
  if (stat&STATUS_ERR) {

    log(KLOG_LOG,KERR_HARDWARE,"[ATAPI]: read failed %x, %x",rq->header.block,
	rq->count);
    kpSend2(rq->header.replyport, HDD_FAILED, stat+rq->count*256, rq->header.block);
    return intleave(IO_DISK_ERROR);

  } else {

    ataDoRead(ctrl,rq->pages,rq->offset);
    rq->offset+=SECTOR_SIZE;
    rq->header.block++;

    if(--rq->count) return intleave(IO_DISK_CONTINUE);

    log(KLOG_DEBUG,0,"[ATAPI]: read command completed@%x", rq->header.block);
    kpSend2(rq->header.replyport, HDD_COMPLETED,
	    stat+rq->count*256, rq->header.block);
    return intleave(IO_DISK_DONE);
  }
}

#ifndef __ATA_READ_ONLY__

//! callback function for starting a write request.
/*! this function will be called by the controller when it is ready
 *  to issue this request, or by the queue scheduler if the controller
 *  was idle and this request was atop of the list.
 *
 *  \exception
 *     KERR_HARDWARE if the controller cannot be programmed. In this 
 *     case, the 'failed' event for the request is sent to the requestor
 *     thread.
 *
 *  \param c: the controller structure. we assume it is an ioAtaController.
 *  \param r: the request structure. we assume it is an ioAtaDataRequest.
 */
kStatus _issueWrite(void *c, struct ioDiskRequest* r)
{
  ioAtaController *ctrl=c;
  ioAtaDataRequest *request=(ioAtaDataRequest*)r;
  ataDevice *device=request->dev;
  byte err;

  union ataAddr addr;

  enter(DBIO,"idelba(kdrv)::issueWrite");

  addr.lba=request->header.block;
  addr.chs.ldh&=0x0f;
  addr.chs.ldh|=device->nfo->ldhDefault;
  
  sign("sending SCCH=%ac\n",4,&addr);
  
  if (!ataSetup(ctrl, addr, CMD_WRITE, request->count)) errsign(0,"setup failed");
  
  if (!ataWaitFor(ctrl, STATUS_BSY, 0)) 
    errlog(KLOG_ERROR,KERR_HARDWARE,"[%s]: not ready for writing",ctrl->pname);
  
  if ((err=inb(ctrl->base+REG_STATUS)) & STATUS_ERR)
    errlog(KLOG_ERROR,KERR_HARDWARE,"[%s]: drive error %x",ctrl->pname,err);
  
  ataDoWrite(ctrl, request->pages, request->offset);

  log(KLOG_LOG, 0, "issued write command to %s",ctrl->pname);
	   
  return intleave(SUCCESS);
  @error=(SUCCESS);
  @error {
  ctrl->needReset++;
  kpSend2(request->header.replyport,HDD_FAILED,
	    ctrl->status+request->count*256, request->header.block);
  }
}

//! completes a write request.
/*! Check the status of the controller and read the data if everything is 
 *  fine. send either completed or failed event accordingly.
 *
 *  \todo 
 *    in case of a multi-sector request, we should not emit the event 
 *    before we read all the sectors.
 */
diskHandleStatus _handleWrite(void* c, ioDiskRequest *r, byte stat)
{
  ioAtaController *ctrl=c;
  ioAtaDataRequest *rq=(ioAtaDataRequest*)r;
  
  enter(DBIO,"IDE::handle_read");
  if (stat&STATUS_ERR) {

    log(KLOG_LOG,KERR_HARDWARE,"[IDE]: read failed %x, %x",rq->header.block,
	rq->count);
    kpSend2(rq->header.replyport, HDD_FAILED, 
	    stat+rq->count*256, rq->header.block);
    return intleave(IO_DISK_ERROR);

  } else {

    ataDoRead(ctrl,rq->pages,rq->offset);
    rq->offset+=SECTOR_SIZE;
    rq->header.block++;

    if(--rq->count) return intleave(IO_DISK_CONTINUE);

    log(KLOG_DEBUG,0,"[IDE]: read command completed@%x", rq->header.block);
    kpSend2(rq->header.replyport, HDD_FAILED, 
	    stat+rq->count*256, rq->header.block);
    return intleave(IO_DISK_DONE);
  }
}
#endif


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
    ioAddInstance(policy_ptr, (ioDriver*) d, server_ptr);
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

 
