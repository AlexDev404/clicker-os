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
 ** pype -- 07.02.03 - using kdsDomain for allocation.                  **
 ** Last debug : pype - 26.06.03 - deny invokes with null client        **
 *************************************************************************/

//#define __NO_DEBUG__

#define __INSIDE_KDS__
#include <sys/global.h>
#include <sys/kds.h>
#include <sys/error.h>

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
kdsServer* kdsServerCtor(kdsDomain* dom, char *name, kdsModule *from, 
#ifndef __KDS_SERVER_INSTANCE__
			 void *sdata,
#endif
			 kStatus(*opn)(),kStatus(*close)(),kStatus(*respawn)(),
			 kdsActivityCallback *wk,kdsActivityCallback* slp)
{
  kdsServer* me;
  enter(DBKDS,"server::server");
  me=dom->alloc(sizeof(kdsServer));
  *me=(kdsServer){
    name:kdsValidate(dom,kdsIntern(dom,name)),
    from:from,
#ifndef __KDS_SERVER_INSTANCE__
    sdata:sdata,
#endif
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
void kdsServerDtor(kdsDomain* dom, kdsServer *me) {
  enter(DBKDS,"server::~server");
  dom->free(me);
  sign("deleted\n");
  leave();
}

//! Adds an implementation in the list of imps. provided.
void kdsServerProvides(kdsServer* svr, kdsImplement *imp) 
{
  enter(DBKDS,"server::provide()");
  svr->implements=lCons(imp,svr->implements);
  imp->srvr=svr;
#ifndef __KDS_SERVER_INSTANCE__
  imp->methods[0]=(kdsProcPtr*)svr->sdata;
#endif
  leave();
}

/***********************************************************************
 **  CLIENT                                                           **
 ***********************************************************************/

//----------------------------------------------------------------------
//! Builds a reference structure for a client.
/*! The descriptor is not directly usable, while it still has no impl.
 *///-------------------------------------------------------------------
kdsClient* kdsClientCtor(kdsDomain *dom, kdsInterface *itf, 
			 char *names[], kdsProcPtr *ptr[])
{
  kdsClient *me=NULL;
  enter(DBKDS,"client::client");
  me=dom->alloc(sizeof(kdsClient));
  if(me) *me=(kdsClient){
    preferences: NULL,
    stat:KDSC_BUILDING,
    itf:itf,names:names,
    methods:ptr
  };
  leave();
  return me;
}

//! removes the client reference
void kdsClientDtor(kdsDomain *dom, kdsClient *me)
{
  enter(DBKDS,"client::~client");
  dom->free(me);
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
  if (!me || !me->itf) 
    errsign(KERR_PARAM,"cowardly refusing to operate on %x", me);
  sign("interface = %x\n",me->itf);
  kAccessRead(&(me->itf->sharer));
  sign("access granted %x\n",me->stat);
  switch(me->stat) {
  case KDSC_UPDATE:
  case KDSC_DEFERRED:
    if (!kdsClientRefresh(me)) {
      sign("failure: releasing access.");
      kReleaseRead(&(me->itf->sharer));
      errlog(KLOG_ERROR,KDSE_NOSERVER,
	  "ERROR:cannot use the client %x anymore!\n",me);
    }
  case KDSC_OK:
    sign("invoking : %x[%i] = ",me->methods,no);
    sign("%x",me->methods[no]);

    if (me->methods[no]) {
      if (!(me->imp) || !(me->imp->messages))
	err=me->methods[no](me->selected,msg);
      else {
	struct kMsg m={0, {
	  me->methods[no],
	  msg,
	  me->selected,
	}
	};
	sign("queuing call for method %x into %x",me->methods[no],
	     me->imp->messages);
	kmsgPut(me->imp->messages,&m,NULL);
      }
    } else {
      kprint("missing implementation of method %i(%s) on %s:%s",
	   no, me->names[no], me->itf->svc->name, me->itf->pname);
      /*      anykey();
	      errlog(KLOG_SEVERE,KDSE_NOSERVER,
	      "missing implementation of method %i(%s) on %s:%s",
	      no, me->names[no], me->itf->svc->name, me->itf->pname);
      */
      fatal("missing implementation");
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

//! lock the interface.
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

//! unlocks the interface.
void kdsUnlock(kdsClient *me)
{
  enter(DBKDS|DBSYNC,"client::unlock");
  kReleaseRead(&(me->itf->sharer));
  leave();
}


//-------------------------------------------------------------------------
//! Refreshes the function pointers that the client uses
/*! Assumes that the caller got a read-access to the interface.
 *  This function looks for an implementation that will meet the client's
 *  needs (using policy::select()) and builds the local method table for it
 *  the client also get registered at the new implementation.
 * --- NOTE ---
 *  it is unclear of where the server's instance (a.k.a. method[0]) will
 *  be stored, especially in the case of a client ordered function table!
 *///----------------------------------------------------------------------
kStatus kdsClientRefresh(kdsClient *me)
{
  int i,m;
  enter(DBKDS,"client::refresh");
  sign("selecting an implementation...\n");
//  anykey();
  me->imp=me->itf->svc->policy->select(me->itf,me);
  if(me->imp==KDS_DEFER_LINK) {
    sign("deferred linkage\n");
    me->imp=NULL;
    me->stat=KDSC_DEFERRED;
    return intleave(FAIL);
  }
  if(me->imp) {
    sign("got implementation %x from server %s\n",
	 me->imp,me->imp->srvr->name);
    if (me->names && me->names[0]) {
      sign("building local table from %x:",me->names);
      for(i=0;me->names[i];i++) {
	sign("%x",me->names[i]);
	m=kdsGetMethod(me->itf,me->names[i]);
	if (m) me->methods[i]=me->imp->methods[m];
	else err(KDSE_BADMETHOD);  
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
  } else err(KDSE_NOIMP);
  return intleave(SUCCESS);
}

#include <koLib/share.h>
#define __SYS__SCHEDULER_DEFAULT_PREFIX(x) thread##x
#include <api/kthread.api>

//! message processing loop for asynchronous servers.
/*! structure of a message for KDS-queue:
    code = emitter thread identifier + info about wake-up
    data[0] = server procedure to be called
    data[1] = KDS message pointer
    data[2] = server "private" information

    The message queue of the server must be located in some 
    safe environment so that one can guarantee only "valid"
    messages are written to it.

    exposing the queue to malicious progs. may lead to execution of
    arbitrary code with kernel priviledges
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
    kmsgGet(q,&m,NULL);
    sign("processing kds message (%x %x %x)",m.data[0],m.data[1], m.data[2]);
    f=(kdsProcPtr*)m.data[0];
    if (f) {
      f(m.data[2],m.data[1]);
      sign("sending response to the caller:");
      if(m.code) {
	sign("reactivating.\n");
	threadActivate((kThread*)m.code);
      } else sign("nothing to do ;)\n");
    } else log(KLOG_WARNING,KERR_NOENT,"[KDS server] request to call a null procedure");
    leave();
  }
}
