/**********************************************************
 ** device control policy.                               **
 ** This policy is intended to help the use of services  **
 ** to connect to device drivers, by the mean of a driver**
 ** selection through the Device UniqueID.               **
 *********************************************************/
@plugin "client.pl","symbols.pl","error.pl","list.pl"
extern client "sys.iobroker":ondemand as brk;
symbols "ioman";

#include <sys/kds.h>
#include <drivers.h>
#include <resource.h>
#include <koLib/list.h>
#include <koLib/share.h>
#include <koLib/arrays.h>
#include <sys/io.h>
#include "policy.h"
#include "noexport.h"

#include <sys/interrpt.h>

#ifdef DEVPOL_ARRAYS

extern kdsClient* brkClient;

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
   enter(DBIO,"policy.device::addInstance"); 
   if (!p) errsign(KERR_NOMEM,"cannot allocate ioPolicyEntry");
   
   p->id=instance->id;
   p->drv=instance;
   p->imp=srv;
   sign("created (%i -> %x, %x)\n",p->id, p->drv, p->imp);
   if (!pol) errlog(KLOG_SEVERE,0,"missing policy for service %s:%s",
		    srv?srv->itf->svc->name:"<noimp>",
		    srv?srv->itf->pname:"<noimp>");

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
   
   enter(DBIO,"policy.device::delInstance");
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
ioPolicyInfo* newPolInfo()
{
   ioPolicyInfo *pol=kalloc(KMEM_KERNEL,sizeof(struct ioPolicyInfo));
   enter(DBIOSTORE,"policy.device::<ctor>");
   if (!pol) errsign(KERR_NOMEM,"cannot create policy");
   *pol=(ioPolicyInfo) {
      implst:NULL,
      lock: ksemNew(1),
   };
   if (!krtNew(&(pol->tbl))) {
     if (pol->lock) ksemKill(pol->lock);
     kfree(pol);
     errsign(KERR_NOMEM,"cannot create device table");
   }
   return xleave(pol);
}

/**
 * make sure a given driver implements the specific interface for which
 * we've loaded it.
 */
static kStatus _checkDriver(ioDriverNfo *drv, kdsInterface *itf)
{
  if (drv && drv->loaded->servers) {
    @list(kdsServer*) srv=drv->loaded->servers;
    sign("checking for an implementation of %s in %x:\n",itf->pname,srv);
    for (;srv;srv=lCdr(srv)) {
      @list(kdsImplement*) imp=srv[0]->implements;
      sign("[%s",srv[0]->name);
      for (;imp;imp=lCdr(imp)) {
	if (imp[0]->itf == itf) return SUCCESS;
	sign(".");
      }
      sign("]");
    }
    sign("\n");
  }
  return FAIL;
}
/**
 * select an implementation in the ilist to send message msg.
 * in policy.device, we assume that the message is an extend of
 * ioMessage structure, and that it has a device identifier
 *
 * \param ilist: in this case, we replace the koList by a ioPolicyInfo :)
 * \param tgt: the target receives the driver info (instance)
 */
kdsImplement* _devSendMsg(kdsInterface *itf, void *msg, void** tgt, void **next)
{
  ioPolicyInfo *pol=(ioPolicyInfo*)itf->implist;
  ioMessage *m=msg;
  kStatus ok=FAIL;

  enter(DBIO,"policy.device::send");

  sign("device %i, nfo@%x: ",m->id, pol);
  anykey();
  if (pol) {
    struct ioPolicyEntry* p;
    p=krtLookup(&(pol->tbl),m->id);
    if (p) {
      sign("selected implementation %x",p->imp);
      if (tgt) *tgt=p->drv;
      if (next) *next=NULL;
      return xleave(p->imp);
    } else sign("no implementation found\n");
    anykey();
  } else {
    itf->implist=(void*)(pol=newPolInfo());
    sign("created new polinfo @%x\n",pol);
  }

  /* something was wrong ... */

  kReleaseRead(&itf->sharer);
  log(KLOG_WARNING,KDSE_NOSERVER,
      "send: no driver to handle request to device %i",m->id);

  /* let's try to load a driver, _and_ to find whether that driver is 
     suitable for the interface we're trying to connect to.
  */
  {
    ioDriverNfo *drv= brkLoad(itf->svc->name,m->id);
    if (_checkDriver(drv,itf)) ok=SUCCESS;
  }
  
  kAccessRead(&itf->sharer);
  if (ok) {
    log(KLOG_LOG,0,"driver loaded (@%x) - re-trying message dispatch",ok);
    anykey();
    return xleave(_devSendMsg(itf,msg,tgt,next));
  }
  return xleave(NULL);
}

//! selects the implementation that will provide the service.
/*! we must find a server that has added information for the 
 *  requested device. 
 * --- NOTE ---
 *  devSelect is also called when the client is initially 
 *  built. At this time, its "preferences" field is null, 
 *  so we're not able to handle it. We therefore return 
 *  KDS_DEFER_LINK to let the client built, and let it set
 *  up preferences later.
 */
kdsImplement* _devSelect(kdsInterface* itf, kdsClient *clnt)
{
  ioPolicyInfo *pol=(ioPolicyInfo*)itf->implist;  
  enter(DBIOSTORE,"policy.device::select");

  sign("device %s#%i (from client @%x)", itf->pname, clnt->preferences, clnt);
  anykey();
  if (!clnt->preferences) {
    log(KLOG_DEBUG,0,"no preference set. defer linking");
    return xleave((kdsImplement*)KDS_DEFER_LINK);
  }

  if (!pol) itf->implist=(void*)(pol=newPolInfo());


  sign("client preference set to %i, policy=%x\n",clnt->preferences,pol);
  if (pol) {
    struct ioPolicyEntry* p;
    p=krtLookup(&(pol->tbl),(ioDevID)clnt->preferences);
    if (p) {
      sign("selected implementation %x",p->imp);
      clnt->selected=p->drv;
      return xleave(p->imp);
    }
  }

  // no need to release/take back a 'read' access here: we're not calling
  // a method, just picking an interface ... maybe we should have a lock,
  // btw ...

  log(KLOG_WARNING,KDSE_NOSERVER,
      "select: no driver to handle request to device %i",(ioDevID)clnt->preferences
      );
  
  {
    kStatus ok;
    sign("ask for loading of %s:%i",itf->svc->name,clnt->preferences);
    anykey();
    ok=brkLoad(itf->svc->name,(unsigned)clnt->preferences)!=NULL;
  
    if (ok) {
      log(KLOG_LOG,0,"driver loaded - re-trying message dispatch");
      anykey();
      return xleave((kdsImplement*)_devSelect(itf,clnt));
    } else return xleave(NULL);
    
  }
}

/*!
 * in the case of device policy, we don't want to add the implementation
 * as soon as the server registers, but only when a new device is added.
 */

koList* _devInsert(koList *ilist, kdsImplement *imp)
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
  imp->srvr->wakeup(imp,pol);
  pol->implst=lCons(imp, pol->implst);
  return xleave((koList*) pol);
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
      imp->srvr->sleep(imp,pol);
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
   return xleave((koList*) pol);
}

kdsPolicy devicePolicy={
  _devSendMsg,_devInsert,_devRemove,_devSelect
};

#endif
