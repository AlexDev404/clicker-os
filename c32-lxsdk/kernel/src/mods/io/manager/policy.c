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
#include <sys/drivers.h>
#include <koLib/list.h>
#include <koLib/share.h>
#include <slang.h>

#define __DEV_POLICY_CACHED_AVL


typedef unsigned ioDevID;

typedef struct ioDriver {
  ioDevID id;
} ioDriver;

typedef struct ioMessage {
   ioDevID id;
} ioMessage;

#define __DECLARATIONS
#include "polset.h"
#undef  __DECLARATIONS

//! stores and manage ID->(driver, implement) relationship. 
/*! as the KDS framework has no place to give specific data
 *  for a policy, 
 *  -- option 1 : we just enforce the ioPolicy Info will be
 *  available through the 'method[0]' pointer of every server
 *  that registers to the service.
 *  -- option 2 : we won't have a "koList" as the implementation
 *  list but instead the ioPolicyInfo :)
 */
typedef struct ioPolicyInfo {
#ifdef __DEVPOL_VIRTUAL_METHODS
  /*! function used by the servers to add instance of driver to
   *  the service.
   */
  void (addInstance*)(ioPolicyInfo *pol,
		      ioDriver *instance, kdsImplement *srvr);
  void (delInstance*)(ioPolicyInfo *pol, ioDriver instance);
#endif
  //! a tree helping to find the active server for a given device
  koList *implst;
  kSemaphore *lock;
  __PS_DECL;
} ioPolicyInfo;

#include "polset.h"

symbols
group("ksyms.io")
export("addInstance")
/*! installs a new driver instance on the service.
 *  the driver instance is a kdsImplement/ioDriver pair that is 
 *  accessed through the device's ID.
 *  -- note : we should make sure that there won't be attemps to
 *     use this code from several threads at a time.
 *  -- note : the method[0] of the server is used as a server instance count.
 *  -- note : only one driver at a time is allowed for a given device.
 */
kStatus ioAddInstance(ioPolicyInfo *pol, ioDriver *instance, kdsImplement *srv)
{
   kStatus ok=SUCCESS;
   struct ioPolicyEntry *p=kalloc(KMEM_KERNEL,sizeof(struct ioPolicyEntry));
   enter(DBIOSTORE,"policy.device::addInstance"); 
   if (p) { 
      p->id=instance->id;
      p->drv=instance;
      p->imp=srv;
      sign("created (%i -> %x, %x)\n",p->id, p->drv, p->imp);
   };
   ksemWait(pol->lock);
   ok=__PS_ADD(pol,p);
   ksemSignal(pol->lock);
   if(!ok) kfree(p);
   else srv->methods[0]++;
   return intleave(ok);   
}

export("delInstance")
static kStatus ioDelInstance(ioPolicyInfo *pol, ioDriver *instance)
{
   struct ioPolicyEntry *p=NULL;
   kStatus ok=SUCCESS;
   
   enter(DBIOSTORE,"policy.device::delInstance");
   sign("[LOCK]");
   ksemWait(pol->lock);
   sign("looking for (%i-> %x, *), ",instance->id, instance);
   p=__PS_CHECK(pol,instance);
   sign("found entry (%i -> %x, %x)", p->id, p->drv, p->imp);
   if (p && p->drv == instance && 
       __PS_REMOVE(pol, instance)) {
      p->imp->methods[0]++;
      kfree(p);
   } else ok=FAIL;
   ksemSignal(pol->lock);
   sign("[UNLK]\n");
   return intleave(ok);
}
end
end



#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(ioPolicyInfo*,x)
static ioPolicyInfo* newPolInfo()
{
   ioPolicyInfo *pol=kalloc(KMEM_KERNEL,sizeof(struct ioPolicyInfo));
   if (!pol) errsign(KERR_NOMEM,"cannot create policy");
   enter(DBIOSTORE,"policy.device::<ctor>");
   *pol=(ioPolicyInfo) {
#ifdef __DEVPOL_VIRTUAL_METHODS
      addInstance:ioAddInstance,
      delInstance:ioDelInstance,
#endif
      implst:NULL,
      lock: ksemNew(1),
   };
   __PS_INIT(pol);
   if (!__PS_INITCHECK(pol)) {
      if (pol->lock) ksemKill(pol->lock);
      kfree(pol);
      errsign(KERR_NOMEM,"cannot create tree");
   }
   return xleave(ioPolicyInfo*,pol);
}


/**
 * select an implementation in the ilist to send message msg.
 * in policy.device, we assume that the message is an extend of
 * ioMessage structure, and that it has a device identifier
 *
 * \param ilist: in this case, we replace the koList by a ioPolicyInfo :)
 * \param tgt: the target receives the driver info (instance)
 */
static
#undef __FCT_TYPE 		//#
#define __FCT_TYPE kdsImplement* 		//#!type
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) xleave(__FCT_TYPE,x)		//#
kdsImplement*		//#
_devSendMsg(koList *ilist, void *msg, int no, void** tgt)
{
   ioPolicyInfo *pol=(ioPolicyInfo*)ilist;  
   struct ioPolicyEntry *p;
   ioMessage *m=msg;
   enter(DBIOSTORE,"policy.device::send");

   if (pol) {
     struct ioPolicyEntry* p;
     p=__PS_LOOKUP(pol,m->id);
     sign("selected implementation %x",p->imp);
     if (tgt) *tgt=p->drv;
     return xleave(kdsImplement*, p->imp);
   }
   errlog(KLOG_WARNING,KDSE_NOSERVER,
	  "no driver to handle request to device %i",m->id);
}
		//#!<command>
#undef KOLIST_ITEM_TYPE 		//#
#undef __FCT_TYPE 		//#
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)		//#
#undef __ERRVAR 		//#
#define __ERRVAR 		//#
#undef __FAIL_RETURN(x) 		//#
#define __FAIL_RETURN(x) return x
static 
#undef __FCT_TYPE 		//#
#define __FCT_TYPE kdsImplement* 		//#!type
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) xleave(__FCT_TYPE,x)		//#
kdsImplement*		//#
_devSelect(koList* ilist, kdsClient *clnt)
{
   ioPolicyInfo *pol=(ioPolicyInfo*)ilist;  
   enter(DBIOSTORE,"policy.device::select");
   
   if (pol) {
     struct ioPolicyEntry* p;
     p=__PS_LOOKUP(pol,(ioDevID)clnt->preferences);
     sign("selected implementation %x",p->imp);
     clnt->selected=p->drv;
     return xleave(kdsImplement*, p->imp);
   }
   
   errlog(KLOG_WARNING,KDSE_NOSERVER,
	  "no driver to handle request to device %i",(ioDevID)clnt->preferences
	  );
}
		//#!<command>
#undef KOLIST_ITEM_TYPE 		//#
#undef __FCT_TYPE 		//#
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)		//#
#undef __ERRVAR 		//#
#define __ERRVAR 		//#
#undef __FAIL_RETURN(x) 		//#
#define __FAIL_RETURN(x) return x
/*!
 * in the case of device policy, we don't want to add the implementation
 * as soon as the server registers, but only when a new device is added.
 */
static 
#undef __FCT_TYPE 		//#
#define __FCT_TYPE koList* 		//#!type
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) xleave(__FCT_TYPE,x)		//#
koList*		//#
_devInsert(koList *ilist, kdsImplement *imp)
{
   ioPolicyInfo *pol=(ioPolicyInfo*)ilist;
   enter(DBIOSTORE,"policy.device::insert");
   sign("using policy info @%x\n",pol);
   if (!pol && !(pol=newPolInfo())) 
     errlog(KLOG_WARNING,0,"cannot create policy");
   
   sign("waking up <imp@%x> and making it use <pol@%x>\n",imp,pol);
   imp->server->wakeup(imp,pol);
   pol->implst=lCons(imp, pol->implst);
   return xleave(koList*, pol);
}
		//#!<command>
#undef KOLIST_ITEM_TYPE 		//#
#undef __FCT_TYPE 		//#
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)		//#
#undef __ERRVAR 		//#
#define __ERRVAR 		//#
#undef __FAIL_RETURN(x) 		//#
#define __FAIL_RETURN(x) return x

/*!
 * removes the server. 
 * the "sleep" method for the server is called first.
 * we want to make sure that the server has no more "instances" active,
 * so we check if its instances count has reached 0
 */
static 
#undef __FCT_TYPE 		//#
#define __FCT_TYPE koList* 		//#!type
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) xleave(__FCT_TYPE,x)		//#
koList*		//#
_devRemove(koList *ilist, kdsImplement *imp)
{
   ioPolicyInfo *pol=(ioPolicyInfo*)ilist;
   koList *itm,*prev;
   enter(DBIOSTORE,"policy.device::remove");
   if (pol) {
      imp->server->sleep(imp,pol);
      if (imp->methods[0]) 
         errlog(KLOG_WARNING,0, "cannot remove server: %i remaining devices",
                imp->methods[0]);
      cache_flush(pol);
      for (itm=pol->implst,prev=NULL;(itm!=NULL) && (itm->data!=imp);
           prev=itm,itm=lCdr(itm));
      if (itm && prev) prev->next=itm->next;
      if (itm) { itm->next=NULL; lDiscard(itm); }
   }
   return xleave(koList*, pol);
}
		//#!<command>
#undef KOLIST_ITEM_TYPE 		//#
#undef __FCT_TYPE 		//#
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)		//#
#undef __ERRVAR 		//#
#define __ERRVAR 		//#
#undef __FAIL_RETURN(x) 		//#
#define __FAIL_RETURN(x) return x
symbols
group("system.policy")
     export("device") kdsPolicy devicePolicy={
       _devSendMsg,_devInsert,_devRemove,_devSelect
     };
end
end
