/**********************************************************************
 ** Kernel DynamiX System                                            **
 ** Interfaces management                                            **
 **------------------------------------------------------------------**
 ** This module allows building and consulting interfaces.           **
 ** An interface stores a table of methods (and gives each method    **
 ** a number in addition to its symbolic name), but it also controls **
 ** the access of its actors                                         **
 ** - free access for looking up the methods table                   **
 ** - "reader" access to call a method of an implementation/send a   **
 **   message to the server                                          **
 ** - "writer" access to add/remove implementations                  **
 **                                                                  **
 ** The key idea is to avoid implementation replacement while it     **
 ** could be in use                                                  **
 **------------------------------------------------------------------**
 ** Interface::Interface(Interface extends)         kdsInterfaceCtor **
 ** Interface::~Interface()                         kdsInterfaceDtor **
 ** Interface::getMethod(String)                        kdsGetMethod **
 ** Interface::addMethod(String)                        kdsAddMethod **
 ** Interface::addImplement(Implement)               kdsAddImplement **
 ** Interface::delImplement(Implement)               kdsDelImplement **
 **------------------------------------------------------------------**
 ** Implement::Implement(Interface,n,defMethod)     kdsImplementCtor **
 ** Implement::~Implement()                         kdsImplementDtor **
 ** Implement::register(Client)                    kdsRegisterClient **
 ** Implement::unregister(Client)                kdsUnregisterClient **
 **------------------------------------------------------------------**
 ** Initial Release: Pype 27/11/00                                   **
 ** Last Changes: Pype 4/12/00: Supports services policy & sharing   **
 **                    9/12/00: Interface Extension for add/del imps **
 ** Pype - 09.07.01 - new implements has a NULL message queue        **
 **********************************************************************/

//#define __NO_DEBUG__
#define __INSIDE_KDS__
#include <sys/global.h>
#include <sys/kds.h>
#include <mem/cellman.h>
#include <koLib/setBtree.h>
#include <sys/error.h>

//! provides cells allocation for interfaces
cmControl *cProvider;

//! allocates a "cell"
#define new() (kdsInterface*)kalloc(KMEM_KDS,sizeof(kdsInterface))

//! free a "cell"
#define delete(x) kfree(x);

int kdsNextSize(int currsize);
int kdsCompareKeys(kdsBinding *k1, kdsBinding *k2);
void* _kds_alloc(int);

setBtInfos kdsMethodsNodeNfo={
  16,sizeof(kdsMethod),0,(comparer*)kdsCompareKeys,_kds_alloc
};

struct btXinit kdsMethodsBtInit={
	&kdsMethodsNodeNfo,
	&kdsMethodsNodeNfo,
	_kds_alloc
};

vset_class kdsMethodsClass={
  (xset_class*) &setBtreeClass,  &kdsMethodsBtInit,  0xffffffff
};

vset_class *kdsItfVsetClass=&kdsMethodsClass;

//#########################################################################
//  INTERFACES DEFINITION
//#########################################################################

//-------------------------------------------------------------------------
//! Builds an empty interface
/*! \param nbMethods : minimum amount of methods expected (used to size the set)
 *  \param extends   : base interface if we build a derivated interface
 *  Remark: we cannot extend an interface if its status is not "IREADY"
 *///----------------------------------------------------------------------
kdsInterface* kdsInterfaceCtor(int nbMethods, kdsInterface *extends)
{
  kdsInterface* me;
  enter(DBKDS,"interface::interface");
  sign("checking base interface's readyness...\n");
  if (extends && extends->stat<KDS_IREADY) 
    return xleave(kdsInterface*,NULL);
  sign("allocating...\n");
  me=new();
  sign("initializing...\n");
  *me=(kdsInterface){
    stat:KDS_IEMPTY,
    nbmethods:extends?extends->nbmethods:0,
    extends:extends,
    implist:NULL
  };
  vsetInit(&(me->methods),kdsItfVsetClass,nbMethods,kdsNextSize,
	   sizeof(kdsMethod),sizeof(kdsMethod),(comparer*)kdsCompareKeys);

  sign("sharing...\n");
  krwInit(&(me->sharer));

  sign("ready.\n");
  leave();
  return me;
}

//------------------------------------------------------------------------
//! destroys an interface.
/*! WARNING: This destruction assumes no more implementation uses the
 *  interface ;) and that it won't be used when being deleted
 *///---------------------------------------------------------------------
void kdsInterfaceDtor(kdsInterface *me)
{
  enter(DBKDS,"interface::~interface");  
  kAccessWrite(&(me->sharer));
  sign("releasing methods\n");
  vsetUninit(&(me->methods));
  delete(me);
  leave();
}

//-----------------------------------------------------------------------
//! returns the code (number) of a given method
/*! if the 'itf' interface does not have a method corresponding to the 
 *  given name, the query will be propagated to the parent interface,
 *  until we find a "root" interface (that has no parents)
 *///--------------------------------------------------------------------
int kdsGetMethod(kdsInterface *itf, char *method)
{
  kStatus found=FAIL;
  kdsMethod m;
  
  enter(DBKDS,"interface::getMethod");
  m=(kdsMethod) {hash: kdsHash(method), name: method};
  sign("looking up for %s",method);
  while (!found && itf) {
    sign(".");
    found=vsetFind(&(itf->methods),&m,&m);
    if (!found) itf=itf->extends;
  }
  return intleave(found?m.no:0);
}

//-------------------------------------------------------------------------
//! adss a method to the interface
/*! Adding a method is only allowed if the interface has not been activated
 *  (i.e. not yet registered as an interface on a service)
 *///----------------------------------------------------------------------
int kdsAddMethod(kdsInterface *itf, char *method)
{
  int n;
  kStatus ok;
  enter(DBKDS,"interface::addMethod");
  if (n=kdsGetMethod(itf,method)) return intleave(n);
  else if (itf->stat<KDS_IREADY) {
    kdsMethod m={++itf->nbmethods,kdsHash(method),method};
    sign("trying to insert new method\n");
    ok=vsetAdd(&(itf->methods),&m);
    n=ok?m.no:0;
    itf->stat=KDS_IBUILDING;
  }
  return intleave(n);
}
 
//#########################################################################
//   REGISTERING AND USING IMPLEMENTATIONS
//#########################################################################


//------------------------------------------------------------------------
//! Adds a new implementation for this interface
/*! once we get a write access to the interface, we call the service policy
 *  that should know what to do to insert the interface
 *  Note that the implementation is also added to every interfaces which 
 *  "itf" is an extension of.
 *///---------------------------------------------------------------------
kStatus kdsAddImplement(kdsInterface *itf,kdsImplement *imp)
{
  enter(DBKDS,"interface::Implement");
  sign("adding to list...\n");
  if (itf->stat==KDS_IREADY) {
    kAccessWrite(&(itf->sharer));
    if (itf->extends) kdsAddImplement(itf->extends,imp);
    sign("signaling new interface to higher level...\n");
    itf->implist=itf->svc->policy->insert(itf->implist,imp);
    kReleaseWrite(&(itf->sharer));
  }
  leave();
  return (itf->stat==KDS_IREADY);
}

// "undocumented" version of AddImplement.
/* Adds without using locks. This is ONLY for use of kdsAddServer 
 * wich already owns a lock at this moment ;)
 */
kStatus __kdsAddImplement(kdsInterface *itf,kdsImplement *imp)
{
  enter(DBKDS,"interface::Implement(secret!)");
  if (itf->stat==KDS_IREADY) {
    if (itf->extends) kdsAddImplement(itf->extends,imp);
    sign("signaling new interface to higher level...\n");
    itf->implist=itf->svc->policy->insert(itf->implist,imp);
  }
  leave();
  return (itf->stat==KDS_IREADY);
}
//--------------------------------------------------------------------
//! removes an implementation of an interface
/*! This operation calls the "remove" method of the service policy
 *  Note that the implementation will also be removed from every 'base'
 *  interfaces (but not derived ones). So it could be wise to call it
 *  from the same interface than the one that has been used in
 *  kdsAddImplement
 *///-----------------------------------------------------------------
kdsDelImplement(kdsInterface *itf, kdsImplement *imp)
{
  enter(DBKDS,"interface::Unimplement");
  kAccessWrite(&(itf->sharer));
  if (itf->extends) kdsDelImplement(itf->extends,imp);
  itf->implist=itf->svc->policy->remove(itf->implist,imp);
  if (!itf->implist) {
    log(KLOG_WARNING,0,"interface should be removed");
  }
  kReleaseWrite(&(itf->sharer));
  leave();
}


//---------------------------------------------------------------------
//! Builds a new implementation
/*! \param nb: number of implemented methods
 *  \param mth: array describing those methods
 *  The server and its private datas will be defined when the implementation
 *  gets registered on the server
 *///------------------------------------------------------------------
kdsImplement *kdsImplementCtor(kdsInterface *itf,int nb, kdefMethod mth[])
{
  int i,j;
  kdsImplement *me=(kdsImplement*)kalloc(KMEM_KDS,sizeof(kdsImplement)+(nb+1)*4);
  enter(DBKDS,"implement::implement");
  me->itf=itf;
  me->clients=NULL;
  me->messages=NULL;
  sign("reordering table");
  for (i=0;i<nb;i++)
    me->methods[mth[i].id.no]=mth[i].proc;
  leave();  
  return me;
}

void kdsImplementDtor(kdsImplement *me)
{
  enter(DBKDS,"implement::~implement");
  kfree(me);
  leave();
}


//---------------------------------------------------------------
//! registers a client of the interface
/*! Registering make the client to be added in the implementation's
 *  list
 *///------------------------------------------------------------
void kdsRegisterClient(kdsImplement *me, kdsClient *client)
{
  enter(DBKDS,"implement::register");
  client->next=me->clients;
  me->clients=client;
  leave();
}


//-------------------------------------------------------------------------
//! removes a client
/*! Removing the clients requires a "read" access to the interface so that
 *  no implementation "disapears" while performing the operation
 *  "disparaisse" pendant le retrait. If the client is in the "UPDATE" moden
 *  there are no used implementation, so nothing special is needed
 *///-----------------------------------------------------------------------
void kdsUnregisterClient(kdsClient *me)
{
  enter(DBKDS,"client::unregister");
  kAccessRead(&(me->itf->sharer)); 
  if (me->stat!=KDSC_UPDATE) {
    if (me==me->imp->clients) me->imp->clients=me->next;
    else {
      kdsClient *p,*q;
      sign("retrieving predecessor");
      for (p=me->imp->clients,q=NULL;p && p!=me; q=p,p=p->next)
	sign(".");
      sign("client %x\n",q);
      q->next=p;
    }
  }
  kReleaseRead(&(me->itf->sharer));
  me->imp=NULL; me->stat=KDSC_BUILDING;
  leave();
}
