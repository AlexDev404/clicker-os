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
#include <koLib/setavl.h>
#include <slang.h>

#define POLICY_CACHE_SIZE 4
#define DBIOSTORE DBIO

typedef unsigned ioDevID;

typedef struct ioDriver {
  ioDevID id;
} ioDriver;

typedef struct ioMessage {
   ioDevID id;
} ioMessage;

struct ioPolicyEntry {
   avlNode *pointers;
   ioDevID id;
   kdsImplement *imp;
   ioDriver *drv;
};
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
   avlTree *tree;
   struct ioPolicyEntry *cache[POLICY_CACHE_SIZE];
   koList *implements;
   kSemaphore *lock;
} ioPolicyInfo;

/*#ifdef __DEVPOLICY_USES_METHOD0
#define getinfo(list) (ioPolicyInfo*)(list?((kdsImplement*)(list->data))->methods[0]:NULL)
#define getinfo(list) (ioPolicyInfo*)list
#endif*/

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
   ok=avlAdd(pol->tree, p, NULL);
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
   p=avlFind(pol->tree,&(instance->id));
   sign("found entry (%i -> %x, %x)", p->id, p->drv, p->imp);
   if (p && p->drv == instance
       && avlDel(pol->tree, &(instance->id))) {
      p->imp->methods[0]++;
      kfree(p);
   } else ok=FAIL;
   ksemSignal(pol->lock);
   sign("[UNLK]\n");
   return intleave(ok);
}
end
end


static void cache_flush(ioPolicyInfo *pol)
{
   int i;
   for (i=0;i<POLICY_CACHE_SIZE;i++) pol->cache[i]=NULL;
}

static void cache_update(struct ioPolicyEntry *cache[], 
			 struct ioPolicyEntry *nw, int from)
{
   if (from) {
      int j;
      for (j=from-1;j>0;j--) cache[j+1]=cache[j];
      cache[0]=nw;
   }
}

static struct ioPolicyEntry* cache_lookup(ioPolicyInfo *pol, ioDevID id)
{
   struct ioPolicyEntry *p;
   int i;
   sign("looking up the cache for device #%i...\n",id);
   for (i=0;i<POLICY_CACHE_SIZE && pol->cache[i];i++) {
      if (id==pol->cache[i]->id) {
         p=pol->cache[i];
         cache_update(pol->cache,p,i);
         return p;
      }
   }
   sign("looking up the tree %x",pol->tree);
   if (p=avlFind(pol->tree,&(id))) {
      cache_update(pol->cache,p,POLICY_CACHE_SIZE-1);
      return p;
   }
}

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
      tree:avlCtor(sizeof(struct ioPolicyEntry),sizeof(ioDevID), setIntCompare),
      cache:{},
      implements:NULL,
      lock: ksemNew(1),
   };
   cache_flush(pol);
   if (!pol->tree) {
      if (pol->lock) ksemKill(pol->lock);
      kfree(pol);
      errsign(KERR_NOMEM,"cannot create tree");
   }
   return xleave(ioPolicyInfo*,pol);
}

#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(kdsImplement*,x)
    
/**
 * select an implementation in the ilist to send message msg.
 * in policy.device, we assume that the message is an extend of
 * ioMessage structure, and that it has a device identifier
 *
 * \param ilist: in this case, we replace the koList by a ioPolicyInfo :)
 * \param tgt: the target receives the driver info (instance)
 */
static kdsImplement* _devSendMsg(koList *ilist, void *msg, int no, void** tgt)
{
   ioPolicyInfo *pol=(ioPolicyInfo*)ilist;  
   struct ioPolicyEntry *p;
   ioMessage *m=msg;
   enter(DBIOSTORE,"policy.device::send");

   if (pol) {
     struct ioPolicyEntry* p;
     p=cache_lookup(pol,m->id);
     sign("selected implementation %x",p->imp);
     if (tgt) *tgt=p->drv;
     return xleave(kdsImplement*, p->imp);
   }
   errlog(KLOG_WARNING,KDSE_NOSERVER,
	  "no driver to handle request to device %i",m->id);
}

static kdsImplement* _devSelect(koList* ilist, kdsClient *clnt)
{
   ioPolicyInfo *pol=(ioPolicyInfo*)ilist;  
   enter(DBIOSTORE,"policy.device::select");
   
   if (pol) {
     struct ioPolicyEntry* p;
     p=cache_lookup(pol,(ioDevID)clnt->preferences);
     sign("selected implementation %x",p->imp);
     if (tgt) *tgt=p->drv;
     return xleave(kdsImplement*, p->imp);
   }
   
   errlog(KLOG_WARNING,KDSE_NOSERVER,
	  "no driver to handle request to device %i",m->id);
}

#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(koList*,x)

/*!
 * in the case of device policy, we don't want to add the implementation
 * as soon as the server registers, but only when a new device is added.
 */
static koList * _devInsert(koList *ilist, kdsImplement *imp)
{
   ioPolicyInfo *pol=(ioPolicyInfo*)ilist;
   enter(DBIOSTORE,"policy.device::insert");
   sign("using policy info @%x\n",pol);
   if (!pol && !(pol=newPolInfo)) errlog(KLOG_WARNING,0,"cannot create policy");
   
   sign("waking up <imp@%x> and making it use <pol@%x>\n",imp,pol);
   imp->server->wake(imp,pol);
   pol->implements=lCons(imp, pol->implements);
   return xleave(koList*, pol);
}

/*!
 * removes the server. 
 * the "sleep" method for the server is called first.
 * we want to make sure that the server has no more "instances" active,
 * so we check if its instances count has reached 0
 */
static koList * _devRemove(koList *ilist, kdsImplement *imp)
{
   ioPolicyInfo *pol=(ioPolicyInfo*)ilist;
   koList *itm,prev;
   enter(DBIOSTORE,"policy.device::remove");
   if (pol) {
      imp->server->sleep(imp,pol);
      if (imp->methods[0]) 
         errlog(KLOG_WARNING,0, "cannot remove server: %i remaining devices",
                imp->methods[0]);
      cache_flush(pol);
      for (itm=pol->implements,prev=NULL;itm && itm->data!=imp;
           prev=itm,itm=lCdr(itm));
      if (itm && prev) prev->next=itm->next;
      if (itm) { itm->next=NULL; lDiscard(itm); }
   }
   return xleave(koList*, pol);
}

#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)


symbols
group("system.policy")
     export("device") kdsPolicy devicePolicy={
       _devSendMsg,_devInsert,_devRemove,_devSelect
     };
end
end
