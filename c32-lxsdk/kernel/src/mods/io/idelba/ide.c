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
@plugin "client.pl","symbols.pl"

using "dev.disk":block as io;
client "dev.disk":schedule as ioq;

#include <api/atacore.sym>
#include <api/ioman.sym>
#include <sys/io.h>
#include <sys/thread.h>
#include <drivers.h>
#include <buffer.h>
#include <sys/naming.h>
#include <ata.h>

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
  implements block {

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
 *  \param m.target : a buffer (page list) where to write to.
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
      struct ioq_submit_msg mm;
      ioAtaDataRequest *rq=NULL;
      //  int count;
      
      
      enter(DBIO,"ide::read");
      
      if (!m->target) {
	sign("creating a buffer (none provided)");
	m->target=ioBufferLock((void*)m->offset, m->sectors*SECTOR_SIZE);
	if (!m->target) {
	  
	  /** ?? what is this good for ? **/
	  ioBufferUnlock(m->target,(void*)m->offset,m->sectors*SECTOR_SIZE);
	  m->offset=0;
	  goto fail;
	}
      }
      
      sign("received a read-request for %i, blocks [%i..%i[ -> %x\n",
	   m->dev,m->id,m->id+m->sectors, m->target);
      
      if (!(rq=kalloc(KMEM_KERNEL,sizeof(ioAtaDataRequest)))) goto fail;
      sign("pages list@%x. initializing request@%x\n",m->target,rq);
      *rq=(ioAtaDataRequest) {
	header: {
	  block:m->id,
#ifdef __USING_EVENTS__
	  requestor: getSysGlocals()->thread,
#else
	  replyport: m->done,
#endif
	  issue: _issueRead,
	  handle: _handleRead,
	},
	pages: m->target,
	offset: m->offset,
	count: m->sectors,
	dev:dev,
	completed: m->done,
	failed: m->done,
      };
      
      sign("preparing queuer request\n");
      mm=(struct ioq_submit_msg){dev:m->dev, rq:&rq->header};
      sign("submitting request to %x\n",dev->queue);
      m->status=geterrno();
      return intleave(kdsInvoque(dev->queue,__DEV__DISK_SCHEDULE_SUBMIT,&mm));
      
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
    policy_ptr=pol;
    server_ptr=imp;
  }
}


group "system.device.disk" {
  ioAtaController* import("ide0.controller") primary=NULL;
  ioAtaController* import("ide1.controller") secondary=NULL;
}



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

  union ataAddr addr;

  enter(DBIO,"idelba(kdrv)::issueRead");

  addr.lba=request->header.block;
  addr.chs.ldh&=0x0f;
  addr.chs.ldh|=device->nfo->ldhDefault;
  
  sign("sending SCCH=%ac\n",4,&addr);
  
  if (!ataSetup(ctrl, addr, CMD_READ, request->count)) errsign(0,"setup failed");
  
  log(KLOG_LOG, 0, "issued read command to %s",ctrl->pname);

  return intleave(SUCCESS);

 fail:
  ctrl->needReset++;
#ifdef __USING_EVENTS__
  eSend(request->header.requestor->pnfo, 
	request->failed, ctrl->status+request->count*256, request->header.block);
#else
  {
    struct _Msg m={code: HDD_FAILED, 
		   {ctrl->status+request->count*256, request->header.block}};
    kpSend(request->header.replyport, &m);
  }
#endif
  return SUCCESS;
}
//#!!
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) return x  //#


//! completes a read request.
/*! Check the status of the controller and read the data if everything is 
 *  fine. send either completed or failed event accordingly.
 *
 */
diskHandleStatus _handleRead(void* c, ioDiskRequest *r, byte stat)
{
  ioAtaController *ctrl=c;
  ioAtaDataRequest *rq=(ioAtaDataRequest*)r;
  
  enter(DBIO,"IDE::handle_read");
  if (stat&STATUS_ERR) {

    log(KLOG_LOG,KERR_HARDWARE,"[IDE]: read failed %x, %x",rq->header.block,
	rq->count);
#ifdef __USING_EVENTS__
    eSend(rq->header.requestor->pnfo, rq->failed, stat+rq->count*256, 
	  rq->header.block);
#else
  {
    struct _Msg m={code: HDD_FAILED, 
		   {stat+rq->count*256, rq->header.block}};
    kpSend(rq->header.replyport, &m);
  }
#endif
    return intleave(IO_DISK_ERROR);

  } else {

    ataDoRead(ctrl,rq->pages,rq->offset);
    rq->offset+=SECTOR_SIZE;
    rq->header.block++;

    if(--rq->count) return intleave(IO_DISK_CONTINUE);

    log(KLOG_DEBUG,0,"[IDE]: read command completed@%x", rq->header.block);
#ifdef __USING_EVENTS__
    eSend(rq->header.requestor->pnfo, rq->completed, stat+rq->count*256, 
	  rq->header.block);
#else
  {
    struct _Msg m={code: HDD_COMPLETED, 
		   {stat+rq->count*256, rq->header.block}};
    kpSend(rq->header.replyport, &m);
  }
#endif
    return intleave(IO_DISK_DONE);
  }
}

#ifndef __ATA_READ_ONLY__

#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto fail;} //#!error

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

 fail:
  ctrl->needReset++;
#ifdef __USING_EVENTS__
  eSend(request->header.requestor->pnfo, 
	request->failed, ctrl->status+request->count*256, request->header.block);
#else
  { 
    struct _Msg m={code: HDD_FAILED,
		   {ctrl->status+request->count*256, request->header.block}};
    kpSend(request->header.replyport,&m);
  }
#endif
  return SUCCESS;
}
//#!!
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) return x  //#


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
#ifdef __USING_EVENTS__
    eSend(rq->header.requestor->pnfo, rq->failed, stat+rq->count*256, 
	  rq->header.block);
#else
    { 
      struct _Msg m={code: HDD_FAILED,
		     {stat+rq->count*256, rq->header.block}};
      kpSend(rq->header.replyport,&m);
    }
#endif

    return intleave(IO_DISK_ERROR);

  } else {

    ataDoRead(ctrl,rq->pages,rq->offset);
    rq->offset+=SECTOR_SIZE;
    rq->header.block++;

    if(--rq->count) return intleave(IO_DISK_CONTINUE);

    log(KLOG_DEBUG,0,"[IDE]: read command completed@%x", rq->header.block);
#ifdef __USING_EVENTS__
    eSend(rq->header.requestor->pnfo, rq->completed, stat+rq->count*256, 
	  rq->header.block);
#else
  { 
    struct _Msg m={code: HDD_FAILED,
		   {stat+rq->count*256, rq->header.block}};
    kpSend(rq->header.replyport,&m);
  }
#endif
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

 
