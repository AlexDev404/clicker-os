/*************************************************************************
 ** Class kdsServer & kdsClient                                         **
 **---------------------------------------------------------------------**
 ** Server::Server(nom,module,private,open,close,respawn) kdsServerCtor **
 ** Server::~Server()                                     kdsServerDtor **
 ** Server::provides(Implement)                       kdsServerProvides **
 **---------------------------------------------------------------------**
 ** Client::Client(Interface, noms[],ptr[])               kdsClientCtor **
 ** Client::~Client()                                     kdsClientDtor **
 ** Client::invoque(no, Message)                             kdsInvoque **
 ** Client::refresh()                                  kdsClientRefresh **
 **---------------------------------------------------------------------**
 ** Last changes: pype - 09.07.01 - kdsInvoque queueing support         **
 **     currently, the caller of async service is not suspended at all. **
 *************************************************************************/

//#define __NO_DEBUG__

#define __INSIDE_KDS__
#include <sys/global.h>
#include <sys/kds.h>
#include <sys/error.h>

#define newserver() (kdsServer*)kalloc(KMEM_KDS,sizeof(kdsServer))
#define deleteserver(x) kfree(x)

#define newclient() (kdsClient*)kalloc(KMEM_KDS,sizeof(kdsClient))
#define deleteclient(x) kfree(x)

/*******************************************************
 **  SERVEURS                                         **
 *******************************************************/
kStatus kdsServerNullMethod() { return SUCCESS;}

//----------------------------------------------------------------
//! builds a "server" object
/*! \param name : unique name used for identification
 *  \param from : module that provides this server.
 *  \param sdata: private datas for this server
 *  \param open:  initialisation function
 *  \param close: desinitialisation (resources returner) function
 *  \param respawn: error recovery function (optionnal)
 *///------------------------------------------------------------
kdsServer* kdsServerCtor(char *name, kdsModule *from, void *sdata,
			 kStatus(*opn)(),kStatus(*close)(),kStatus(*respawn)(),
			 kdsActivityCallback *wk,kdsActivityCallback* slp)
{
  kdsServer* me;
  enter(DBKDS,"server::server");
  me=newserver();
  *me=(kdsServer){
    name:kdsValidate(kdsIntern(name)),
    from:from,sdata:sdata,
    open:opn?opn:kdsServerNullMethod,
    close:close?close:kdsServerNullMethod,
    respawn:respawn?respawn:kdsServerNullMethod,
    wakeup:wk?wk:(kdsActivityCallback*)kdsServerNullMethod,
    sleep:slp?slp:(kdsActivityCallback*)kdsServerNullMethod,
    implements:NULL
  };
  return xleave(kdsServer*,me);
}

//--------------------------------------------------------------------
//! destroys the 'server' object
/*!
 *///-----------------------------------------------------------------
void kdsServerDtor(kdsServer *me) {
  enter(DBKDS,"server::~server");
/*  sign("close function : %x",me->close);
  anykey();
  if (me->close) me->close();
  sign("closed\n");
*/
  deleteserver(me);
  sign("deleted\n");
  leave();
}

//! Adds an implementation in the list of imps. provided.
void kdsServerProvides(kdsServer* svr, kdsImplement *imp) 
{
  enter(DBKDS,"server::provide()");
  svr->implements=lCons(imp,svr->implements);
  imp->server=svr;
  imp->methods[0]=(kdsProcPtr*)svr->sdata;
  leave();
}

/***********************************************************************
 **  CLIENT                                                           **
 ***********************************************************************/

//----------------------------------------------------------------------
//! Builds a reference structure for a client.
/*! The descriptor is not directly usable, while it still has no impl.
 *///-------------------------------------------------------------------
kdsClient* kdsClientCtor(kdsInterface *itf, char *names[], kdsProcPtr *ptr[])
{
  kdsClient *me=NULL;
  enter(DBKDS,"client::client");
  me=newclient();
  if(me) *me=(kdsClient){
    stat:KDSC_BUILDING,
    itf:itf,names:names,
    methods:ptr
  };
  leave();
  return me;
}

//! removes the client reference
void kdsClientDtor(kdsClient *me)
{
  enter(DBKDS,"client::~client");
  deleteclient(me);
  leave();
}

//---------------------------------------------------------------------------
//! calls a method through a client reference structure
/*! It's necessary to get a read access on the interface to invoque a method
 *  This ensures we won't have an implementation disappearing.
 *  If the 'update' flag is set, we ask a "refresh" for the client (gets a
 *  new local pointers table)
 * \ingroup kds
 *///------------------------------------------------------------------------
kdsError kdsInvoque(kdsClient *me, int no, void *msg)
{
  kdsError err=KDSE_OK;
  enter(DBKDS|DBSYNC,"client::invoque");
  sign("client = %x | no = %i | msg = %x\n",me,no,msg);
  sign("interface = %x(%s)\n",me->itf,me->itf->name);
  kAccessRead(&(me->itf->sharer));
  sign("access granted %x\n",me->stat);
  switch(me->stat) {
  case KDSC_UPDATE:
    if (!kdsClientRefresh(me)) {
      sign("failure: releasing access.");
      kReleaseRead(&(me->itf->sharer));
      errlog(KLOG_ERROR,KDSE_NOSERVER,
	     "ERROR:cannot use the client %x anymore!\n",me);
      //      return intleave(KDSE_NOSERVER);
    }
  case KDSC_OK:
    sign("invoking : %x[%i] = ",me->methods,no);
    sign("%x",me->methods[no]);
    if (!(me->imp) || !(me->imp->messages))
       err=me->methods[no](me->imp->methods[0],msg);
    else {
     struct kMsg m={0,{me->methods[no],msg,me->imp->methods[0]}};
     sign("queuing call for method %x into %x",me->methods[no],
	   me->imp->messages);
     kmsgPut(me->imp->messages,&m);
    }
    break;
  default:
    err=KDSE_NOTREADY;
  }
  kReleaseRead(&(me->itf->sharer));
  sign("released\n");
  seterrno(err);
  return intleave(err);
}

//! verouille une interface pour une durée indéterminée.
kdsError kdsLock(kdsClient *me)
{
  enter(DBKDS|DBSYNC,"client::lock");
  kAccessRead(&(me->itf->sharer));
#ifndef __OLD_VERSION__
  if (me->stat!=KDSC_OK) {
    if (!kdsClientRefresh(me)) {
      kReleaseRead(&(me->itf->sharer));
      errlog(KLOG_ERROR,KDSE_NOSERVER,
	     "ERROR:cannot use the client %x anymore!\n",me);
    }
  }
#endif
  leave();
}

//! déverouille une interface
void kdsUnlock(kdsClient *me)
{
  enter(DBKDS|DBSYNC,"client::unlock");
  kReleaseRead(&(me->itf->sharer));
  leave();
}


//-------------------------------------------------------------------------
//! rafraîchissement des routines utilisées par le client.
/*! On suppose que l'appelant a obtenu un accès à l'interface (en lecture).
 *  Cette fonction recherche une implémentation pour le client puis
 *  construit la table des méthodes locale.
 *  Le client est également enregistré auprès de sa nouvelle interface.
 *///----------------------------------------------------------------------
kStatus kdsClientRefresh(kdsClient *me)
{
  int i,m;
  enter(DBKDS,"client::refresh");
  sign("selecting an implementation...\n");
//  anykey();
  me->imp=me->itf->svc->policy->select(me->itf->implist);
  if(me->imp) {
    sign("got implementation %x from server %s\n",
	 me->imp,me->imp->server->name);
    if (me->names[0]) {
      sign("building local table");
      for(i=0;me->names[i];i++) {
	sign(".");
	m=kdsGetMethod(me->itf,me->names[i]);
	if (m) me->methods[i]=me->imp->methods[m];
	else err(KDSE_BADMETHOD);   // une des méthodes est invalide.
      }  
      sign("done\n");
    } else {
      sign("copying the whole table");
      for (i=0;i<me->itf->nbmethods;i++) {
	me->methods[i+1]=me->imp->methods[i+1];
	sign("(%x)",me->imp->methods[i+1]);
      }
      sign("done\n");
    }
    sign("registering...\n");
    me->stat=KDSC_OK;
    kdsRegisterClient(me->imp,me);
  } else err(KDSE_NOIMP); // pas d'implémentation :(
  return intleave(SUCCESS);
}

#include <koLib/share.h>
#include <sys/thread.h>

//! boucle de traitement des messages pour un serveur asynchrone.
/*! structure d'un message KDS:
    code = n° du thread émetteur + indication de réveil,
    data[0] = procédure à appeler,
    data[1] = pointeur du message KDS,
    data[2] = server private infos.

    La file de messages du serveur doit être placée dans un environnement
    sécurisé de manière à garantir qu'on y placera que des messages valides.
*/
void kdsAsyncServerLoop() 
{
  struct kMsg m;
  struct kQueue *q;
  q=(struct kQueue*)getGlocals()->__errno;
  log(KLOG_LOG,0,"starting asyncserver loop on thread %4x (gloc=%x), queue=%x",
	getSysGlocals()->thread->id,getGlocals(),q);
  seterrno(0);
  for(;;) {
    kdsProcPtr *f;
    enter(DBKDS|DBPROC,"kds::asynchronous server loop");
    kmsgGet(q,&m);
    sign("processing kds message (%x %x %x)",m.data[0],m.data[1], m.data[2]);
    f=(kdsProcPtr*)m.data[0];
    f(m.data[2],m.data[1]);
    sign("sending response to the caller:");
    if(m.code) {
      sign("reactivating.\n");
      threadActivate((kThread*)m.code);
    } else sign("nothing to do ;)\n");
    leave();
  }
}
