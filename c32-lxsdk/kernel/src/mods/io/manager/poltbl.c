/* -- slang -- */
/**********************************************************
 ** device control policy.                               **
 ** This policy is intended to help the use of services  **
 ** to connect to device drivers, by the mean of a driver**
 ** selection through the Device UniqueID.               **
 *********************************************************/

#include <sys/global.h>
#include <api/kernel.api>
#include <sys/kds.h>
#include <drivers.h>
#include <resource.h>
#include <koLib/list.h>
#include <koLib/share.h>
#include <slang.h>
#include <sys/io.h>
#include "policy.h"

#ifdef DEVPOL_ARRAYS

/*! installs a new driver instance on the service.
 *  the driver instance is a kdsImplement/ioDriver pair that is 
 *  accessed through the device's ID.
 *  -- note : we should make sure that there won't be attemps to
 *     use this code from several threads at a time.
 *  -- note : the method[0] of the server is used as a server instance count.
 *       unlike client[0], server[0] is *never* used as a valid method :)
 *  -- note : only one driver at a time is allowed for a given device.
 */
kStatus ioAddInstance(ioPolicyInfo *pol, ioDriver *instance, kdsImplement *srv)
{
   kStatus ok=SUCCESS;
   struct ioPolicyEntry *p=kalloc(KMEM_KERNEL,sizeof(struct ioPolicyEntry));
   enter(DBIOSTORE,"policy.device::addInstance"); 
   if (!p) errsign(KERR_NOMEM,"cannot allocate ioPolicyEntry");
   
   p->id=instance->id;
   p->drv=instance;
   p->imp=srv;
   sign("created (%i -> %x, %x)\n",p->id, p->drv, p->imp);

   ksemWait(pol->lock);
   p->backup=krtLookup(&(pol->tbl),instance->id);
   krtReplace(&(pol->tbl),&(p->id),p->id);

   ksemSignal(pol->lock);
   if(!ok) kfree(p);
   else srv->methods[0]++;
   return intleave(ok);   
}

kStatus ioDelInstance(ioPolicyInfo *pol, ioDriver *instance)
{
   struct ioPolicyEntry *p=NULL;
   kStatus ok=SUCCESS;
   
   enter(DBIOSTORE,"policy.device::delInstance");
   sign("[LOCK]");
   ksemWait(pol->lock);
   p=krtLookup(&(pol->tbl),instance->id);
   if (p && p->drv == instance) {
     krtReplace(&(pol->tbl), &(p->backup->id), p->id);
     sign("found entry (%i -> %x, %x)", p->id, p->drv, p->imp);
     p->imp->methods[0]--;
     kfree(p);
   } else ok=FAIL;
   ksemSignal(pol->lock);
   sign("[UNLK]\n");
   return intleave(ok);
}


//! builds up a new "policy info" structure.
/*! as there is nothing like policy initialisation in KDS framework, 
 *  we just check whether the so-called "implementation list" pointer
 *  is null or not before using it. If it's null, this means no policy
 *  setup has been done before and we set the "implementation list"
 *  to a new ioPolicyInfo structure.
 */
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(ioPolicyInfo*,x) //#
ioPolicyInfo* //#!type
newPolInfo()
{
   ioPolicyInfo *pol=kalloc(KMEM_KERNEL,sizeof(struct ioPolicyInfo));
   if (!pol) errsign(KERR_NOMEM,"cannot create policy");
   enter(DBIOSTORE,"policy.device::<ctor>");
   *pol=(ioPolicyInfo) {
      implst:NULL,
      lock: ksemNew(1),
   };
   if (!krt_new(&(pol->tbl))) {
     if (pol->lock) ksemKill(pol->lock);
     kfree(pol);
     errsign(KERR_NOMEM,"cannot create device table");
   }
   return xleave(ioPolicyInfo*,pol);
}
//#!!
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x) //#

/**
 * select an implementation in the ilist to send message msg.
 * in policy.device, we assume that the message is an extend of
 * ioMessage structure, and that it has a device identifier
 *
 * \param ilist: in this case, we replace the koList by a ioPolicyInfo :)
 * \param tgt: the target receives the driver info (instance)
 */
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(kdsImplement*,x) //#
kdsImplement* //#!type
_devSendMsg(koList *ilist, void *msg, void** tgt, void **next)
{
  ioPolicyInfo *pol=(ioPolicyInfo*)ilist;
  struct ioPolicyEntry *p;
  ioMessage *m=msg;
  enter(DBIOSTORE,"policy.device::send");
  
  if (pol) {
    struct ioPolicyEntry* p;
    p=krtLookup(&(pol->tbl),m->id);
    if (p) {
      sign("selected implementation %x",p->imp);
      if (tgt) *tgt=p->drv;
      if (next) *next=NULL;
      return xleave(kdsImplement*, p->imp);
    } else sign("no implementation found\n");
  }
  errlog(KLOG_WARNING,KDSE_NOSERVER,
	 "no driver to handle request to device %i",m->id);
}

kdsImplement* _devSelect(koList* ilist, kdsClient *clnt)
{
  ioPolicyInfo *pol=(ioPolicyInfo*)ilist;  
  enter(DBIOSTORE,"policy.device::select");
  
  if (pol) {
    struct ioPolicyEntry* p;
    p=krtLookup(&(pol->tbl),(ioDevID)clnt->preferences);
    if (p) {
      sign("selected implementation %x",p->imp);
      clnt->selected=p->drv;
      return xleave(kdsImplement*, p->imp);
    }
  }
  
  errlog(KLOG_WARNING,KDSE_NOSERVER,
	 "no driver to handle request to device %i",(ioDevID)clnt->preferences
	 );
}
//#!!
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x) //#

/*!
 * in the case of device policy, we don't want to add the implementation
 * as soon as the server registers, but only when a new device is added.
 */

#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(koList*,x) //#
koList* //#!type
_devInsert(koList *ilist, kdsImplement *imp)
{
  ioPolicyInfo *pol=(ioPolicyInfo*)ilist;
  enter(DBIOSTORE,"policy.device::insert");
  sign("using policy info @%x\n",pol);
  if (!pol && !(pol=newPolInfo())) 
    errlog(KLOG_WARNING,0,"cannot create policy");

  /**
   * now that the server has been added, we're waiting for 
   * ioAddInstance from him ...
   */  
  sign("waking up <imp@%x> and making it use <pol@%x>\n",imp,pol);
  imp->server->wakeup(imp,pol);
  pol->implst=lCons(imp, pol->implst);
  return xleave(koList*, pol);
}


/*!
 * removes the server. 
 * the "sleep" method for the server is called first.
 * we want to make sure that the server has no more "instances" active,
 * so we check if its instances count has reached 0
 */
koList* _devRemove(koList *ilist, kdsImplement *imp)
{
   ioPolicyInfo *pol=(ioPolicyInfo*)ilist;
   koList *itm,*prev;
   enter(DBIOSTORE,"policy.device::remove");
   if (pol) {
      imp->server->sleep(imp,pol);
      if (imp->methods[0]) 
         errlog(KLOG_WARNING, KERR_IO_DEVICESLEFT, 
		"cannot remove server: %i remaining devices",
                imp->methods[0]);
      
      sign("looking for %x in implementations list\n",imp);
      for (itm=pol->implst,prev=NULL;(itm!=NULL) && (itm->data!=imp);
           prev=itm,itm=lCdr(itm));
      sign("removing %x->%x",itm,prev);
      if (itm && prev) prev->next=itm->next;
      if (itm) { sign("releasing list entry"); itm->next=NULL; lDiscard(itm); }
   } else errlog(KLOG_DEBUG,KERR_NOENT, "cannot operate on NULL policy object");
   return xleave(koList*, pol);
}
//#!!
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x) //#


kdsPolicy devicePolicy={
  _devSendMsg,_devInsert,_devRemove,_devSelect
};

#endif
