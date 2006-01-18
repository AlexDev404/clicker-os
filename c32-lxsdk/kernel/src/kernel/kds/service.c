/*************************************************************************
 ** Manages services                                                    **
 **---------------------------------------------------------------------**
 **--> Building/destroying services <-----------------------------------**
 **   Service::Service(path)                                 kdsSvcCtor **
 **--> Managing the service <-------------------------------------------**
 **   Service::addInterface(name,Interface)             kdsAddInterface **
 **   Service::getInterface(name, sharing mode)         kdsGetInterface **
 **   Service::addServer(Server, Definition)               kdsAddServer **
 **   Service::delServer(name)                          kdsRemoveServer **
 **--> Using the service <----------------------------------------------**
 **   Service::send(method name, data)                          kdsSend **
 **   Service::client(nom d'interface, ...)                kdsAddClient **
 **---------------------------------------------------------------------**
 ** Initial Release: Pype 03.12.00                                      **
 ** Last Debug: Pype 9.12.00: Inserting servers into service's list     **
 ** Last Change: Pype 9.12.0: Added a 'throw' mechanism for ServerAdd   **
 **              Pype 22.2.1: Removed the "open" function from ServerAdd**
 **                           Server memorize their services.           **
 ** pype 07.08.01 : added async support for SEND method                 **
 ** pype 26.06.03 : added "KDS_DEFER_LINK" mechanism for clients        **
 *************************************************************************/
@plugin "error.pl","list.pl"
//#define __NO_DEBUG__

#define __INSIDE_KDS__
#include <sys/global.h>
#include <sys/kds.h>
#include <sys/error.h>
#include <sys/domains.h>
#include "noexport.h"

/**** modinit ****
      {"KDS:Services",INIT_STAGE3|INIT_MEM,kdsSvcInit},
******************/

kdsNamer *kdsServices=NULL;
/**** modinit_h ****/
int kdsSvcInit()
{
  kStatus ok;
  enter(DBKDS,"Initialising Services");
  ok=kdsRegister(NULL,"services",KDS_SET,(kdsValue){i:KDS_USRREAD});
  if (ok) {
    kdsServices=kdsLookup(NULL,"services",NULL).ptr;
    ok=kdsRegister(kdsServices,"sys",KDS_SET,(kdsValue){i:KDS_USRNONE});
    }
  leave();
  return ok;
}


/*******************************************************
 **  MANAGEMENT                                       **
 *******************************************************/

//------------------------------------------------------------------------
//! builds a new service
/*! \param path: the path relative to "services.*" in KDS naming system. 
 *  Each service "x" will be registered in "services.x".
 *  \param p: a service policy,
 *  Service policies are stored in "system.policy.*"
 *///---------------------------------------------------------------------
kdsService *kdsSvcCtor(char *path, kdsPolicy *p) 
{
  kdsService *me=NULL;
  kdsNamer *target;
  char *name;

  enter(DBKDS,"service::service");
  target=kdsFindPath(kdsServices,path,&name,0);
  if (target) {
    sign("initializing\n");
    me=kdsAlloc(target->dom,sizeof(kdsService));
    me->dom=target->dom;
    me->name=name;
    me->servers=NULL;
    vsetInit(&(me->interfaces),target->dom->vset,0,target->dom->sizeup,
	     sizeof(kdsBinding),sizeof(kdsKey),(set_compareFct*)kdsCompareKeys);
    me->policy=p;
    sign("registering\n");
    if (kdsRegister(target,name,KDS_ATOMIC|KDSA_POINTER,(kdsValue){ptr:me}))
      return xleave(me);
    else {
      sign("cannot registering\n");
      vsetUninit(&(me->interfaces));
    }
  } else sign("cannot find a target-namer\n");
  if (target && me) kdsFree(target->dom,me);
  errka(KDSE_NOPATH,"cannot find a target-namer for service %s\n",path);
}

//------------------------------------------------------------------------
//! Adds an interface to a service
/*! Makes the binding between "name" and "itf" in the interfaces set of 
 *  "svc". The interface is then tagged READY, which means we can't add
 *  new methods to the interface, but we can start implement it :)
 *///---------------------------------------------------------------------
kStatus kdsAddInterface(kdsService *svc, char *name, kdsInterface *itf) 
{
  kdsBinding b;
  enter(DBKDS,"service::addInterface");
  itf->stat=KDS_IREADY;
  kdsMakeBinding(name,(dword)itf,KDS_ATOMIC|KDSA_POINTER,&b);
  itf->svc=svc;
  return intleave(vsetAdd(&(svc->interfaces),&b));
}  

//-----------------------------------------------------------------------
//! returns an interface object from its symbolic name.
/*! if "name" does not correspond to any interface of "svc", return NULL.
 *  else "mode" defines the kind of lock we need (read/write access).
 *///--------------------------------------------------------------------
kdsInterface* kdsGetInterface(kdsService *svc, char *name, kdsShare mode)
{
  kdsBinding b;
  kdsInterface *itf=NULL;
  enter(DBKDS,"service::getInterface");

  kdsMakeBinding(name,0,KDS_INVALID,&b);
  if(svc && vsetFind(&(svc->interfaces),&b,&b)) {
    itf=(kdsInterface*)b.value.ptr;
    sign("interface found, waiting for access...\n");
    switch(mode) {
    case KDSS_NONE: break;
    case KDSS_GETREAD: kAccessRead(&(itf->sharer)); break;
    case KDSS_RELEASEREAD: kReleaseRead(&(itf->sharer)); break;
    case KDSS_GETWRITE: 
      /*      log(KLOG_DEBUG,0,"(wr)itf: {okread=%i, okwrite=%i, reading=%i, writing=%i}",
	      itf->sharer.okread.cnt, itf->sharer.okwrite.cnt,
	      itf->sharer.readers, itf->sharer.writing);
      */
      kAccessWrite(&(itf->sharer)); break;
    case KDSS_RELEASEWRITE: kReleaseWrite(&(itf->sharer)); break;
    default: 
      log(KLOG_WARNING,0,"unknown access mode :(\n");
    }
    sign("ok.\n");
    return xleave(itf);
  }
  return xleave(NULL);
}

//------------------------------------------------------------------------
//! Adds a server to a service
/*! The server to be build is defined by the set of implementations it  
 *  provides. Every symbols found in new interfaces descriptions are 
 *  "intern()ed"
 *///---------------------------------------------------------------------
kStatus kdsAddServer(kdsService *svc, kdsServer *me,
		     kdefImplement implementations[],struct kQueue *msgqueue)
{
#define throw(x) {errn=x; goto catch;}
#define KOLIST_ITEM_TYPE char*
  kdefImplement *def=NULL; // the implementation currently defined
  kdefMethod *mth=NULL;    // the current method in interface check
  enum kdsError errn=KDSE_OK; // the error code for throw() & catch:
  koList *newz=NULL;         // list of brand-new interfaces
  koList *names=NULL,*work;  // list of new-interned names
  char *interned=NULL;            // last interned name

  enter(DBKDS,"service::addServer");
#ifdef __PARANOIA__
  if (sizeof(kdefImplement)!=sizeof(kdefMethod))
	fatal("unexpected size mismatch kdefImplements!=kdefMethod");
#endif
  for(def=implementations;def->interface.name;def+=(def->nbmethods+1)) {
    kdsInterface *itf=NULL;
    
    sign("checking interface %s\n",def->interface.name);
    anykey();
    if ( (itf=kdsGetInterface(svc,def->interface.name,KDSS_GETWRITE)) ) {
      int i;
      sign("interface exists, checking methods (%i), ",itf->nbmethods);
      anykey();
      def->interface.ptr=itf;
      if (itf->nbmethods!=def->nbmethods)
	throw(KDSE_METHODSCOUNT);
      for (mth=def->methods,i=0;i<def->nbmethods;i++,mth++) {
	sign("(%s)",mth->id.name);
	anykey();
	if (mth->id.name && (mth->id.no=kdsAddMethod(itf,mth->id.name)))
	  sign(".");
	else throw(KDSE_BADMETHOD);
      }
      sign("ok\n");
      anykey();
    } else {
      int i;
      sign("defining new interface %s\n",def->interface.name);
      anykey();
      itf=kdsInterfaceCtor(def->nbmethods,NULL);
      itf->pname=def->interface.name;
      newz=lCons(itf,newz); 

      /** we build a list of interfaces
       *  so that we can remove them in case of error.
       */
      sign("adding methods, ");
      anykey();
      for (mth=def->methods,i=0;i<def->nbmethods;i++,mth++) {
	interned=kdsIntern(svc->dom,mth->id.name);
	if ( (mth->id.no=kdsAddMethod(itf,interned)) ) {
	  names=lCons(interned,names);
	  sign(".");
	  anykey();
	}
	else throw(KDSE_BADMETHOD);
      }
      sign("ok\nnow adding interface into service");
      anykey();
      interned=kdsIntern(svc->dom,def->interface.name);
      if (!kdsAddInterface(svc,interned,itf))
	throw(KDSE_BUILD);
      def->interface.ptr=itf;
      sign("validating all symbols up to here, ");
      anykey();
      kdsValidate(svc->dom,interned);
      for (work=names;work;work=lCdr(work)) {
	kdsValidate(svc->dom,lCar(work));
	sign(".");
	anykey();
      }
      lDiscard(names);
      sign("ok\n");
      anykey();
    }
  }
 catch:
  //---------------------------------------------------------------------
  // the actions above should not generate an error(...) but rather set an
  // error code that can be looked up here (in order to remove interfaces
  // that have been added so far.
  //---------------------------------------------------------------------
  switch (errn) {
  case KDSE_METHODSCOUNT:
    sign("invalid methods count! ");
    anykey();
    break;
  case KDSE_BUILD:        
    sign("cannot build interface! ");
    anykey();
    break;
  case KDSE_BADMETHOD:    
    sign("unknown method! ");
    anykey();
    break;
  case KDSE_OK: {
    kdsImplement *imp=NULL;
    for (def=implementations;def->interface.ptr;def+=(def->nbmethods+1)) {
      sign("building implementation for %x...",def->interface.ptr);
      anykey();
      imp=kdsImplementCtor(def->interface.ptr,def->nbmethods,def->methods);
      sign("(->server)"); anykey();
      kdsServerProvides(me,imp);
      sign("(->interface)"); anykey();
#ifndef __NO_ASYNC_SERVERS__
      imp->messages=msgqueue;
#endif      
      __kdsAddImplement(def->interface.ptr,imp);
      sign("(releasing)"); anykey();
      kReleaseWrite(&(def->interface.ptr->sharer));
      sign("ok\n"); anykey();
    }
    sign("registering done\n");
    anykey();
    svc->servers=lCons(me,svc->servers);
    lDiscard(newz);
    me->svc=svc;
    anykey();
    return intleave(SUCCESS);
  }
  default:
    sign("unexpected error! ");
    break;
  }
  {
    kdefImplement *k=NULL;
    //    koList *kill;
    sign("releasing write locks...\n");
    for (k=implementations;k->interface.name && k!=def;k+=(k->nbmethods+1))
      kReleaseWrite(&(k->interface.ptr->sharer));
    sign("no way to delete interfaces :(\n");
    lDiscard(newz);
    sign("discarding all symbols up to here ");
    if (interned) kdsDiscard(svc->dom,interned);
    for (work=names;work;work=lCdr(work)) {
      if (lCar(work)) kdsDiscard(svc->dom,lCar(work));
      sign(".");
    }
    lDiscard(names);
    sign("sorry, i'll have to report this error :(\n");
    anykey();
  }
  err(errn);
}
#undef throw


//------------------------------------------------------------------------
//! removes a server.
/*! As side effect, every implementations the server provided are withdrawn
 *  the server object is also destroyed.
 *///---------------------------------------------------------------------
void kdsRemoveServer(kdsService* me, char* server)
{
  kdsServer *srv=NULL;
  koList *p=NULL,*q=NULL;
  enter(DBKDS,"service::removeServer");
  sign("looking up for server %s",server);
  for (p=me->servers,q=NULL; p; p=p->next) {
    sign("(%x:%s",p,((kdsServer*)p->data)->name);
    if (!strcmp( ((kdsServer*)p->data)->name , server )) {
	sign("] ok ");
	break;
    }
    anykey();
    sign(")");
    q=p;
  }
  sign("%s\n",p?"found":"not found");
  anykey();
  if (p) {
    kdsImplement *kill;
    sign("removing from list\n");
    srv=(kdsServer*)p->data;
    if(q) q->next=p->next; else me->servers=p->next;
    sign("removing implements");
    for (p=srv->implements;p;p=p->next) {
      kill=(kdsImplement*)p->data;
      sign("(%x",kill);
      anykey();
      kdsDelImplement(kill->itf,kill);
      kdsImplementDtor(kill);
      sign(")");
    }
    sign("discarding list...\n");
    lDiscard(srv->implements);
    sign("deleting descriptor...\n");
    kdsServerDtor(me->dom,srv);
  }
  leave();
}

/************************************************************
 ** USING ...                                              **
 ***********************************************************/

//---------------------------------------------------------------------------
//! Send a server a message
/*! We assume the message sender is in the SAME ADDRESS SPACE as the receiver
 *  If it's not the case, we should add a 'header' for the microkernel which
 *  will state how much memory should be transferred and where is the buffer
 *  memory 
 *  \ingroup kds
 *///------------------------------------------------------------------------
/*! The policy has the ability of returning several private info/implementations
 *  through the help of the "nxt" pointer.
 */

kdsError kdsSend(kdsService *svc, char *code, void *msg)
{
  kdsInterface *itf=NULL;
  char *mthdname=(char *)_nextToken(code);
  kdsError errn=KDSE_OK;

  enter(DBKDS,"service::send");
  if (*mthdname!=':') { errn=KDSE_SYNTAX; }
  else {
    mthdname++;
    sign("retrieving interface \"%s\"...\n",code);
    if( (itf=kdsGetInterface(svc,code,KDSS_GETREAD)) ) {
      void *prvnfo=NULL;
      void *nxt=NULL;
      int nb=kdsGetMethod(itf,mthdname);
      do {
	kdsImplement *imp=svc->policy->send(itf,msg, &prvnfo, &nxt);
	sign("sending message to interface %x, implementation %x, method %i\n",
	     itf,imp,nb);
	if(nb && imp) {
	  if (!(imp->messages))
	    errn=(imp->methods[nb](prvnfo,msg));
	  else {
	    struct kMsg m={0,{imp->methods[nb],msg,prvnfo}};
	    sign("delegating call to queue %x\n",imp->messages);
	    kmsgPut(imp->messages,&m,NULL);
	  }
	} else errn=KDSE_NOMETHOD;
      } while (nxt);
      sign("releasing access\n");
      kReleaseRead(&(itf->sharer));
    } else errlog(KLOG_WARNING,KDSE_NOENT,"cannot find interface %s",code);
  }
  if (errn!=KDSE_OK)
     log(KLOG_WARNING,errn,"kdsSend error %x processing %s.%s(%x)",
	 errn, svc->name,code, msg);

  seterrno(errn);
  return intleave(errn);
}

//-------------------------------------------------------
//! this is an alternate constructor for clients.
/*! the client is created according to the interface,
 *  but the actual linking (i.e. client::refresh) is
 *  delayed until one of the client's function is called.
 *///----------------------------------------------------
kdsClient *kdsLazyClient(kdsService *svc,char *interface, char **names,
			 kdsProcPtr **tbl)
{
  kdsClient *me=NULL;
  kdsInterface *itf=NULL;
  
  enter(DBKDS,"service::addLazyClient");
 
  sign("retrieving interface...\n");
  if( (itf=kdsGetInterface(svc, interface, KDSS_GETREAD)) ) {
    sign("got interface @%x\n",itf);
    sign("building Client.\n");
    if (!tbl) {
      int nbmth=itf->nbmethods;
      tbl=kalloc(KMEM_KDS,sizeof(void*)*(nbmth+1));
    }
    me=kdsClientCtor(svc->dom,itf,names,tbl);
    if (me) me->stat=KDSC_DEFERRED;
    kReleaseRead(&(itf->sharer));
  }
  return xleave(me);
}


//----------------------------------------------------------------------------
//! Registers a "regular" client
/*! Creates a new client descriptor, selects an implementation of the interface
 *  and then register the client on this implementation...
 *
 *  \param svc : service where we want to be registered (from services.*)
 *  \param interface: target interface symbolic name 
 *  \param names : symbolic description of methods order 
 *  \param tbl : array where the methods pointers are put
 *     if tbl is null, a new array is allocated with one entry for every
 *     method in the interface (regardless of how much methods are asked)
 *     the memory properties used is KMEM_KDS.
 *  \ingroup kds
 *///------------------------------------------------------------------------
kdsClient *kdsAddClient(kdsService *svc,char *interface,char **names,
			kdsProcPtr **tbl)
{
  kdsClient *me=NULL;
  kdsInterface *itf=NULL;
  //  kdsImplement *imp=NULL;
  enter(DBKDS,"service::addClient");

  sign("retrieving interface...\n");
  if( (itf=kdsGetInterface(svc, interface, KDSS_GETREAD)) ) {

    sign("got interface @%x\n",itf);
    sign("building Client.\n");
    if (!tbl) {
      int nbmth=itf->nbmethods;
      tbl=kalloc(KMEM_KDS,sizeof(void*)*(nbmth+1));
    }
    me=kdsClientCtor(svc->dom,itf,names,tbl);

    sign("registering...");
    if (kdsClientRefresh(me) || me->stat==KDSC_DEFERRED)
      sign("ok\n");
    else {
      kdsClientDtor(svc->dom,me);
      me=NULL;
    }
    kReleaseRead(&(itf->sharer));
  }
  return xleave(me);
}

/*--------------------------------------------------------------------
  service management: "system.policy.broadcast"
  the broadcast policy transmits messages from 'kdsSend' to all 
  servers. For other matters, it behaves just like 'default'.
  Servers know whether they're selected by 'connected' clients
  by listening to 'sleep' and 'wakeup' events.
  --------------------------------------------------------------------*/

static kdsImplement* _broadSendMsg(kdsInterface *itf, void *msg,
				   void **tgt, void **next)
{
  @list(kdsImplement*) ilist=itf->implist;
  enter(DBKDS|DBMISC,"DefaultPolicy::sendMessage");
  anykey();
  if (next && *next) {
    /* note, we shouldn't be called with *next=NULL! */
    ilist=*next;
    *next=cdr ilist;
  } else {
    *next=NULL;
  }
  if (tgt) *tgt=NULL;
  
  return xleave((ilist)?ilist[0]:NULL);
}



/*-------------------------------------------------------------------
  service management: "system.policy.default"
  the default policy always uses the last registered server and
  supports no server-private data.
  -------------------------------------------------------------------*/
static kdsImplement* _defSendMsg(kdsInterface *itf, 
				 void *msg, void **tgt, void **next)
{
  koList *ilist=itf->implist;
  enter(DBKDS|DBMISC,"DefaultPolicy::sendMessage");
  anykey();
  if (tgt) *tgt=NULL;
  if (next) *next=NULL;
  return xleave((kdsImplement*)((ilist)?ilist->data:NULL));
}


static koList* _defInsert(koList *ilist, kdsImplement *item)
{
  kdsClient *c;
  enter(DBKDS|DBMISC,"DefaultPolicy::insert");
  anykey();
  if (ilist) {
    kdsImplement *imp=(kdsImplement*)ilist->data;
    sign("sleeping old server\n");
    anykey();
    imp->srvr->sleep(imp);
    sign("sending update to clients");
    for (c=imp->clients;c;c=c->next) {

      c->stat=KDSC_UPDATE;
      sign(".");
    }
    ((kdsImplement*)ilist->data)->clients=NULL;
    sign("done\n");
  }
  return xleave(lCons(item,ilist));
}

static koList* _defRemove(koList *ilist, kdsImplement *item)
{
  koList *p, *q;
  enter(DBKDS|DBMISC,"DefaultPolicy::remove");
  sign("searching");
  for (p=ilist,q=NULL;p && p->data!=item;q=p,p=p->next)
    sign(".");
  sign("done\n");
  anykey();

  if (p) {
    kdsImplement *i=(kdsImplement*)p->data;
    kdsClient *x;
    sign("making server \"%s\"asleep\n",i->srvr->name);
    anykey();
    i->srvr->sleep(i);
    sign("sending update message to clients");
    for (x=i->clients; x; x=x->next) {
      x->stat=KDSC_UPDATE;
      sign(".");
    }
    if (q) q->next=p->next;
    else {
      ilist=p->next;
      if (p->next) {
	i=(kdsImplement*) p->next->data;
	i->srvr->wakeup(i);
      }
    }
  }
  anykey();
  return xleave(ilist);
}

static kdsImplement* _defSelect(kdsInterface *itf, kdsClient *ignored)
{
  koList *ilist=itf->implist;
  kdsImplement *available=(ilist?ilist->data:NULL);
  enter(DBMISC|DBKDS,"DefaultPolicy::select");
  anykey();
  return xleave(available);
}


/*-------------------------------------------------------------------
  service management: "system.policy.update"
  the 'update' policy always uses the last registered server and
  supports no server-private data.
  However, it gives the current implementation table to the new
  server, so that it can update its missing methods.
  -------------------------------------------------------------------*/

static koList* _updInsert(koList *ilist, kdsImplement *item)
{
  kdsClient *c;
  enter(DBKDS|DBMISC,"UpdatePolicy::insert");
  anykey();
  if (ilist) {
    kdsImplement *imp=(kdsImplement*)ilist->data;
    sign("sleeping old server\n");
    anykey();
    if (!((kdsUpdateWakeup*)(item->srvr->wakeup))(item,imp)) 
      return xleave(ilist);

    imp->srvr->sleep(imp);

    sign("sending update to clients");
    for (c=imp->clients;c;c=c->next) {

      c->stat=KDSC_UPDATE;
      sign(".");
    }
    ((kdsImplement*)ilist->data)->clients=NULL;
    sign("done\n");
  } else {
    if (!((kdsUpdateWakeup*)item->srvr->wakeup)(item,NULL))
      return xleave(ilist);
  }
  return xleave(lCons(item,ilist));
}

static koList* _updRemove(koList *ilist, kdsImplement *item)
{
  koList *p, *q;
  enter(DBKDS|DBMISC,"UpdatePolicy::remove");
  sign("searching");
  for (p=ilist,q=NULL;p && p->data!=item;q=p,p=p->next)
    sign(".");
  sign("done\n");
  anykey();

  if (p) {
    kdsImplement *i=(kdsImplement*)p->data;
    kdsClient *x;
    sign("making server \"%s\"asleep\n",i->srvr->name);
    anykey();
    i->srvr->sleep(i);
    sign("sending update message to clients");
    for (x=i->clients; x; x=x->next) {
      x->stat=KDSC_UPDATE;
      sign(".");
    }
    if (q) q->next=p->next;
    else {
      ilist=p->next;
      if (p->next) {
	i=(kdsImplement*) p->next->data;
	i->srvr->wakeup(i,(p->next->next)?p->next->next->data:NULL);
      }
    }
  }
  anykey();
  return xleave(ilist);
}

//! select method for the 'stateful' policy
/*! make sure we call back "setstate" method (if present) to create the state.
 */
static kdsImplement* _stateSelect(kdsInterface *itf, kdsClient *newclient)
{
  koList *ilist=itf->implist;
  kdsImplement *available=(ilist?ilist->data:NULL);
  enter(DBMISC|DBKDS,"StatefulPolicy::select");
  anykey();
  if (available && available->setstate)
    available->setstate(available,newclient,KDSSOP_CREATE);
  return xleave(available);
}

//! insert method for the 'stateful' policy
/*! 
 */
static koList* _stateInsert(koList *ilist, kdsImplement *item)
{
  kdsClient *c;
  enter(DBKDS|DBMISC,"DefaultPolicy::insert");
  anykey();
  item->srvr->wakeup(item, NULL, KDSSOP_INITIALIZE);
  if (ilist) {
    kdsImplement *imp=(kdsImplement*)ilist->data;
    sign("sleeping old server\n");
    anykey();
    imp->srvr->sleep(imp);
    sign("sending update to clients");
    for (c=imp->clients;c;c=c->next) {
    /** hook: call KDSSOP_EXPORT/KDSSOP_IMPORT here if needed */
      c->stat=KDSC_UPDATE;
      sign(".");
    }
    ((kdsImplement*)ilist->data)->clients=NULL;
    sign("done\n");
  }
  return xleave(lCons(item,ilist));
}



kdsPolicy defaultPolicy={
  _defSendMsg,_defInsert,_defRemove,_defSelect
};

kdsPolicy updatePolicy={
  _defSendMsg,_updInsert,_updRemove,_defSelect
};

kdsPolicy broadcastPolicy={
  _broadSendMsg,_defInsert,_defRemove,_defSelect
};

kdsPolicy statefulPolicy={
  _defSendMsg, _stateInsert, _defRemove, _stateSelect
};
