/**************************************************************
 ** Ports management                                         **
 **----------------------------------------------------------**
 ** Contains the kPort programming API                       **
 **----------------------------------------------------------**
 ** Initial release: pype - for 0.9.0                        **
 ** Last Change: pype - march05 -- kpSwap for send&receive   **
 ** Last Debug: pype - 05.04.05 -- pass reply information    **
 **************************************************************/


#define MAX_KPORTS 32768
#define MAX_KHOLDERS 4096

@plugin "symbols.pl","client.pl","error.pl","list.pl"

extern client "sys.scheduler":events as thread;
#include <sys/global.h>
#include <sys/ports.h>
#include "noexport.h"

//! the ports mutex
/*! any attempt to modify the content of kpPorts[] or
 *  kpHolders[] tables should be synchronized using 
 *  this mutex.
 */
kMutex kpMutex;

#define _holdOwner(hp) ((kThread*) ( ((void*)hp) - offsetof(kThread,mbox) ))


/*******************************************************
 ** the holders pool                                  **
 **---------------------------------------------------**
 ** We wish that this pool has constant size, so that **
 ** we're sure allocating a holder will never lead to **
 ** locking the thread that issues it.                **
 ** As a consequence, this allocation may fail        **
 ******************************************************/

kHolder* kpHolders;
kHolder* freeHolder;

static kHolder* _allocateHolder()
{
  kHolder *it;
  kSysLock(&kpMutex);

  if ((it=freeHolder)) {
    freeHolder=it->next;
  }
  kSysUnlock(&kpMutex);
  if (it) {
    it->next=NULL;
    if (it->type!=KHOLDER_FREEHOLDER)
      fatal("invalid holder type");
  } else {
    log(KLOG_SEVERE,KERR_NOMEM,"cannot allocate tmp. holder");
  }
  return it;
}

static void _releaseHolder(kHolder* it) {
  kSysLock(&kpMutex);
  it->next=freeHolder;
  freeHolder=it;
  kSysUnlock(&kpMutex);
}

/***********************************************************
 ** the ports pool                                        **
 **-------------------------------------------------------**
 ** we could be using a Cellman aswell ..                 **
 **********************************************************/
kpPort *kpPorts;
kPort free;

group "ksyms.events" {

  kPort public kpCreate(enum kpState st) 
    {
      kPort id;
      kSysLock(&kpMutex);
  
      id=free;
      if (id!=NIL_KPORT)
	free=kpPorts[id].allowed;
      kSysUnlock(&kpMutex);

      if (id!=NIL_KPORT) {
	kpPorts[id]=(struct kpPort) {
	  state: st,
	  owner: getSysGlocals()->thread,
	};
      }
      return id;
    }

  kStatus public kpRelease(kPort id) 
    {
      if (kpPorts[id].owner!=getSysGlocals()->thread)
	return FAIL; // NOT OWNER
      kSysLock(&kpMutex);
      kpPorts[id].allowed=free;
      kpPorts[id].owner=NULL;
      free=id;
      kpPorts[id].state=KPORT_INVALID;
      kSysUnlock(&kpMutex);
      return SUCCESS;
    }

  kStatus public kpCheck(kPort id) {
    return (kpPorts[id].state!=KPORT_INVALID &&
	    (!kpPorts[id].allowed || 
	     procCheckGroup(getSysGlocals()->thread->pid,kpPorts[id].allowed))
	    );
    
  }

}


/**** modinit_h ****/
kStatus initPorts() 
{
  kPort id;

  enter(DBEVENT,"kp::init");
  kpPorts=kalloc(KMEM_KERNEL,sizeof(kpPort)*MAX_KPORTS);
  kpHolders=kalloc(KMEM_KERNEL,sizeof(kHolder)*MAX_KHOLDERS);
  
  sign("ports and holders tables allocated\n");
  anykey();
  if (!kpPorts || !kpHolders) 
    return FAIL;
 
  for(id=0;id<MAX_KPORTS;id++)
    kpPorts[id]=(kpPort){
      state: KPORT_INVALID, 
      owner:NULL, 
      allowed:id+1,
    };
  kpPorts[MAX_KPORTS-1].allowed=NIL_KPORT;

  for (id=0;id<MAX_KHOLDERS;id++)
    kpHolders[id]=(kHolder){ 
      type: KHOLDER_FREEHOLDER,
      next: kpHolders+id+1 
    };
  kpHolders[MAX_KHOLDERS-1].next=NULL;
  freeHolder=kpHolders;
  
  return intleave(SUCCESS);
}

/**** modinit ****
      {"message ports",INIT_STAGE4|INIT_CORE,initPorts},
******************/


/*************************************************************
 ** mailbox operations                                      **
 ************************************************************/

//! the message is written to the receiver's box.
/*! if the local thread was requesting a reply, the reply 
 *  configuration is transmitted aswell.
 */
static kStatus _direct_deposit(kpPort *kp, struct _Msg *msg) 
{
  kThread *self=getSysGlocals()->thread;
  if (self->mbox.type==KHOLDER_PLEASEREPLY) {
    kp->owner->replyPort=self->replyPort;
    kpPorts[self->replyPort].state=KPORT_ONLYONE;
  }
  kp->owner->mbox.msg=*msg;
  kp->state&=~KPORT_LISTENING;
  kp->flags|=KPORT_DIRECT_DEPOSIT;
  threadActivate(kp->owner);
  return SUCCESS;
}

// the message is left in the emitter's mbox and then the emitter is suspended
static kStatus _sender_deposit(kpPort *kp, struct _Msg *msg)
{
  kThread *th=getSysGlocals()->thread;
  th->mbox=(kHolder) {
    msg:*msg,
    next:kp->pending,
  };
  kp->pending=&th->mbox;
  /** make sure the thread is no longer 'urgent' (since it yields) */
  th->stat=(th->stat&~KT_STATEMASK)|KT_SLEEP;
  threadSuspendAny(th);
  kp->flags|=KPORT_SENDER_DEPOSIT;
  if (th->mbox.type!=KHOLDER_MSGDROPPED)
    return SUCCESS;
  th->mbox.type=KHOLDER_SELFOWNED;

  return FAIL;
}

// the message is stored in a temp holding place.
static kStatus _temp_deposit(kpPort* kp, struct _Msg *msg)
{
  kHolder *hdr=_allocateHolder();
  sign("temp holder %x allocated",hdr);
  kp->flags|=KPORT_TEMP_DEPOSIT;
  if (hdr) {
    hdr->msg=*msg;
    hdr->next=kp->pending,
    kp->pending=hdr;
    return SUCCESS;
  } else return FAIL;
}

static kPort _deliver(kpPort* kp, struct _Msg *msg)
{
    kPort replyto=NIL_KPORT;
    kHolder *h=kp->pending;
    sign("there is a message available. Just pick it");
    *msg=h->msg;
    kp->pending=h->next;
    switch(h->type) {
	case KHOLDER_FREEHOLDER:
	    sign("temp-holder: freeing %x\n",h);
	    _releaseHolder(h);
	    break;
	case KHOLDER_SELFOWNED:
	    sign("thread-owned: waking up %x\n",_holdOwner(h));
	    threadActivate(_holdOwner(h));
	    break;
	case KHOLDER_PLEASEREPLY:
	    replyto=_holdOwner(h)->replyPort;
	    kaStep("message submitter %x requested reply on %i",
		   h,replyto);
	    kpPorts[replyto].state=KPORT_ONLYONE;
	    break;
	default:
	    kaStep("invalid state %i for holder %x",h->type,h);
    }
    return replyto;
}


group "ksyms.events" {
  //! send an event message to a port
  /*! caller need to make sure that it is allowed to send the message
   *  through the port.
   */
  kStatus public kpSend(kPort kpid, struct _Msg *msg)
    {
      kStatus ok=FAIL;
      kpPort* kp=kpPorts+kpid;
      enter(DBEVENT,"kp::send");

      kSysLock(&kpMutex);


      switch (kp->state) {
      case KPORT_ONLYONE:
      case KPORT_LISTENING:
	sign("port %i status = %x: direct deposit ",kpid, kp->state);
	ok=_direct_deposit(kp,msg);
	break;
      case KPORT_GROUPLISTEN:
	sign("port %i status = %x: checking group ",kpid, kp->state);
	if (kp->owner->mbox.type==KHOLDER_GROUPLISTEN) {
	  // we actually can post our message. Let's notify further
	  // emitters that a message has been posted already.
	  kp->owner->mbox.type=KHOLDER_GROUPRECEIVED;
	  ok=_direct_deposit(kp,msg);
	  break;
	} else {
	  // oops. We thought the thread was listening but it
	  // simply didn't acknowledged the message yet...
	  kp->state=KPORT_GROUPBUSY;
	}
	// continuing.
      case KPORT_GROUPBUSY:
      case KPORT_BUSY:
	sign("port %i status = %x: tempbox deposit ",kpid, kp->state);
	ok=_temp_deposit(kp, msg);
	break;
      default:
	seterrno(KERR_BADPORT);
	kaStep("msg not sent: port %i in state %i", kp-kpPorts, kp->state);
	break;
      }
      kSysUnlock(&kpMutex);    
      return intleave(ok);
    }
 
 
  //! submit an event message to a port
  /*! this also may fail, if state is invalid, etc.
   */
  kStatus public kpSubmit(kPort kpid, struct _Msg *msg)
    {
      kStatus ok=FAIL;
      kpPort* kp=kpPorts+kpid;
      enter(DBEVENT,"kport::submit");
      kp->flags&=~KPORT_START_NEW_SUBMIT;
      kSysLock(&kpMutex);
      kp->flags|=KPORT_SUBMITTING;
      switch(kp->state) {
      case KPORT_ONLYONE:
      case KPORT_LISTENING:
	sign("deposit to %x",kp);
	ok=_direct_deposit(kp,msg);
	break;
      case KPORT_GROUPLISTEN:
	if (kp->owner->mbox.type==KHOLDER_GROUPLISTEN) {
	    kp->owner->mbox.type=KHOLDER_GROUPRECEIVED;
	  ok=_direct_deposit(kp,msg);
	  break;
	} else kp->state=KPORT_GROUPBUSY;
	// continuing.
      case KPORT_GROUPBUSY:
      case KPORT_BUSY:
	sign("deferred to %x",kp);
	ok=_sender_deposit(kp, msg);
	break;
      default:
	kp->flags|=KPORT_WERR_SEND_TO_INACTIVE;
	seterrno(KERR_BADPORT);
	kaStep("msg dropped: port %i in state %i", kp-kpPorts, kp->state);
	break;
      }
      kSysUnlock(&kpMutex);
      return intleave(ok);
    }

  //! submit an event message to a port and wait for a reply.
  /*! this also may fail, if state is invalid, etc.
   */
  kPort public kpSwap(kPort sendto, struct _Msg *query,
			kPort recvfrom, struct _Msg *reply)
    {
      kThread *self=getSysGlocals()->thread;
      kPort notused=NIL_KPORT;
      kMutex interrupts;
      (void)interrupts;
      kSysLock(&interrupts);
      if (recvfrom==NIL_KPORT) recvfrom=kpDefault();
      if (self!=kpPorts[recvfrom].owner)
	log(KLOG_SEVERE,0,"thread %x may never wake up (not owner of port %i)",
	    self, recvfrom);
      self->mbox.type=KHOLDER_PLEASEREPLY;
      self->replyPort=recvfrom;
      if (kpSubmit(sendto,query)) {
	kPort notused;
	kaStep("kpSwap: port %i now has status %i", recvfrom, kpPorts[recvfrom].state);
	notused=kpReceive(recvfrom,reply);
	kaStep("kpSwap: response received. port %i status %i",
	       recvfrom, kpPorts[recvfrom].state);
      }
      else notused=recvfrom;
      kSysUnlock(&interrupts);
      return notused;
    }

  //! just a helper function to tell if there's a message pending.
  kStatus public kpProbe(kPort kpid)
    {
      kpPort* kp=kpPorts+kpid;
      return kp->state!=KPORT_INVALID && kp->pending;
    }


  //! get a single message from a single port.
  /*! we do not care about group-listen in this case.
   *  note: you're better to be the port's owner ...
   */
  kPort public kpReceive(kPort kpid, struct _Msg *msg)
  {
    kpPort* kp=kpPorts+kpid;
    kPort replyto=NIL_KPORT;
    kp->flags&=~KPORT_START_NEW_RECV;

    enter(DBEVENT,"kp::receive");
    kSysLock(&kpMutex);
    kp->flags|=KPORT_RECEIVING;
    if (kp->state!=KPORT_INVALID)   {
      if (kp->pending) 
	replyto=_deliver(kp,msg);
      else {
	kThread *th=getSysGlocals()->thread;
	kp->state|=KPORT_LISTENING;
	kp->flags|=KPORT_WAIT4MSG;
	if (th!=kp->owner) kp->flags|=KPORT_RERR_NOT_OWNER;
	sign("waiting for a message on port %i (state=%i)...",kpid,kp->state);
	/** make sure the thread is no longer 'urgent' (since it yields) */
	th->stat=(th->stat&~KT_STATEMASK)|KT_SLEEP;
	threadSuspend();
	sign("retrieving message.");
	*msg=getSysGlocals()->thread->mbox.msg;
	replyto=getSysGlocals()->thread->replyPort;
      }
    } 
    kp->flags=KPORT_RECEIVED;
    kSysUnlock(&kpMutex);
    return intleave(replyto);
  }
  
  //! wait for a message on a collection of ports.
  kpMonitored* public kpRecvAny(@list(kpMonitored*) ports, 
				struct _Msg *msg, kPort *replyto)
    {
      kThread *th=getSysGlocals()->thread;
      kPort localreplyto;
      @list(kpMonitored*) monitored;

      if (!replyto) replyto=&localreplyto;
      kSysLock(&kpMutex);
      th->mbox.type=KHOLDER_GROUPLISTEN;

      for (monitored=ports;monitored;monitored=lCdr(monitored)) {
	kPort id=monitored[0]->id;
	if (kpPorts[id].state!=KPORT_INVALID && kpPorts[id].pending) {
	  *replyto=_deliver(kpPorts+id,msg);
	  th->mbox.type=KHOLDER_GROUPRECEIVED;
	  break;
	} else {
	  kpPorts[id].state=KPORT_GROUPLISTEN;
	}
      }
      if (th->mbox.type==KHOLDER_GROUPLISTEN) {
	/** make sure the thread is no longer 'urgent' (since it yields) */
	th->stat=(th->stat&~KT_STATEMASK)|KT_SLEEP;
	threadSuspend();
	sign("retrieving message.");
	/* i don't see any good reasons to avoid reusing th-> ... */
	*msg=th->mbox.msg;
	*replyto=th->replyPort;
	/** ??? how do we know on which port the message was ? */
	for (monitored=ports;monitored;monitored=lCdr(monitored))
	  if (monitored[0]->id==th->depositPort) break;
	sign("message has been received on port %i",th->depositPort);

      }
      
      kSysUnlock(&kpMutex);
      return xleave(monitored[0]);
    }



  //! sorry folks, we're no longer listen on that port :(
  /*! it may be necessary to release hodlers and to NAK 
   *  syncrhonous-waiting threads. NAKing is performed
   *  by changing the holder's status from "SELFOWNED"
   *  or "PLEASEREPLY" to "MESSAGEDROPPED"
   */
  void public kpDiscardAll(kPort kpid)
    {
      kHolder *h;
      kpPort* kp=kpPorts+kpid;

      kSysLock(&kpMutex);
      kp->state=KPORT_INACTIVE;
      kSysUnlock(&kpMutex);
  
      // now that the port is inactive, noone will try to change its state.
      for (h=kp->pending;h;h=kp->pending) {
	kp->pending=kp->pending->next;
	switch(h->type) {
	case KHOLDER_FREEHOLDER:
	  _releaseHolder(h);
	  break;
	default:
	  h->type=KHOLDER_MSGDROPPED;
	  threadActivate(_holdOwner(h));
	}
	// we're done: kp->pending==NULL and noone can enqueue.    
      }
    }

  //! makes sure the default port is allocated in the thread structure.
  kPort public kpDefault(void)
    {
      kThread *th=getSysGlocals()->thread;
      if (th->replyPort!=NIL_KPORT)
	return th->replyPort;
      th->replyPort=kpCreate(KPORT_INACTIVE);
      sign("default port allocated: %i",th->replyPort);
      return th->replyPort;
    }
  
  //! when this call is completed we can give the port id to some other process
  /*! this call automatically transfer the port's ownership to the caller thread.
   */
  kPort public kpPrepare(kPort kpid, kPid allowed)
    {
      @error=(NIL_KPORT);
      enter(DBEVENT,"kp::prepare");
      if (kpPorts[kpid].owner->pnfo != getSysGlocals()->thread->pnfo)
	errka(KERR_NOTOWNER,"only owner process (%i) can prepare port %x",
	      kpPorts[kpid].owner->pnfo,kpid);
      
      kSysLock(&kpMutex);
      kpPorts[kpid].state=KPORT_BUSY;
      kpPorts[kpid].allowed=allowed;
      kpPorts[kpid].owner=getSysGlocals()->thread;
      kaStep("port %i enters state %i, allow %i",
	     kpid, kpPorts[kpid].state, kpPorts[kpid].allowed);
      kSysUnlock(&kpMutex);
      return intleave(kpid);
    }
}
