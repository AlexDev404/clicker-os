#define MAX_KPORTS 32768
#define MAX_KHOLDERS 4096

@plugin "symbols.pl"

#include <sys/global.h>
#include <sys/ports.h>


//! the ports mutex
/*! any attempt to modify the content of kpPorts[] or
 *  kpHolders[] tables should be synchronized using 
 *  this mutex.
 */
kMutex kpMutex;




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
  
  if (it=freeHolder) {
    freeHolder=it->next;
  }
  kSysUnlock(&kpMutex);
  if (it) {
    it->next=NULL;
  } else {
    errlog(KLOG_SEVERE,KERR_NOMEM,"cannot allocate tmp. holder");
  }
  return id;
}

static void _releaseHolder(kHolder* it) {
  kSysLock(&kpMutex);
  it->next=freeHolder;
  freeHolder=it;
  kSysLock(&kpMutex);
}

/***********************************************************
 ** the ports pool                                        **
 **-------------------------------------------------------**
 ** we could be using a Cellman aswell ..                 **
 **********************************************************/
kPort *kpPorts;
kport_id free;

group "ksyms.events" {
kport_id public createPort(void) 
{
  kport_id id;
  
  kSysLock(&kpMutex);
  
  id=free;
  if (id!=NIL_KPORT)
    free=kpPorts[id].next;
  kSysUnlock(&kpMutex);
  

  if (id!=NIL_KPORT) {
    kpPorts[id]=(struct kPort) {
      state: BUSY,
      owner: getSysGlocals()->thread;
    };
  }
  return id;
}

kStatus public releasePort(kport_id) 
{
  if (kpPorts[id].owner!=getSysGlocals()->thread)
    return FAIL; // NOT OWNER
  kSysLock(&kpMutex);
  kpPorts[id].next=free;
  free=id;
  kpPorts[id].state=KPORTS_INVALID;
  kSysLock(&kpMutex);
  return SUCCESS;
}
}

/**** modinit ****
	{"message ports",INIT_STAGE3|INIT_CORE,initPorts},
******************/

/****** modinit_h ******/
kStatus initPorts() 
{
  kport_id id;
  
  kpPorts=kalloc(KMEM_KERNEL,sizeof(kPort)*MAX_KPORTS);
  kpHolders=kalloc(KMEM_KERNEL,sizeof(kHolder)*MAX_KHOLDERS);
  
  if (!kpPorts || !kpHolders) 
    return FAIL;
 
  for(id=0;id<MAX_KPORTS;id++)
    kpPorts[id]=id+1;
  kpPorts[MAX_KPORTS-1]=NIL_KPORT;
  
  for (id=0;id<MAXKHOLDERS;id++)
    kpHolders[id]=kpHolders+id+1;
  kpPorts[MAX_KHOLDERS-1]=NULL;
  
  return SUCCESS;
}


/*************************************************************
 ** mailbox operations                                      **
 ************************************************************/

// the message is written to the receiver's box.
static kStatus _direct_deposit(kPort *kp, kMsg *msg) 
{
  kp->owner->mbox.msg=*msg;
  kp->state&=~KPORT_LISTENING;
  threadActivate(kp->owner);
  return SUCCESS;
}

// the message is left in the emitter's mbox and then the emitter is suspended
static kStatus _sender_deposit(kPort *kp, kMsg *msg)
{
  kThread *th=getSysGlocals()->thread;
  th->mbox=(kHolder) {
    msg:*msg,
    next:kp->pending,
  };
  kp->pending=th;
  
  threadSuspend(th);
  if (th->mbox.type!=KHOLDER_MESSAGEDROPPED)
    return SUCCESS;
  th->mbox.type=KHOLDER_SELFOWNED;
  return FAIL;
}

// the message is stored in a temp holding place.
static kStatus _temp_deposit(kPort *kp, kMsg *msg)
{
  kHolder *hdr=_allocHolder();
  if (hdr) {
    *hdr=(kHolder) {
      msg:*msg,
      next:kp->pending,
    };
    kp->pending=hdr;
    return SUCCESS;
  } else return FAIL;
}

group "ksyms.events" {
//! send an event message to a port
kStatus public kpSend(kPort *kp, kMsg *msg)
{
  kStatus ok=FAIL;
  kSysLock(&kpMutex);
  switch(kp->state) {
  case KPORT_LISTENING:
    ok=_direct_deposit(kp,msg);
    break;
  case KPORT_GROUPLISTEN:
    if (kp->owner->mbox.type==KHOLDER_GROUPLISTEN) {
      // we actually can post our message. Let's notify further
      // emitters that a message has been posted already.
      kp->owner->mbox.type=KHOLDER_GROUPRECEIVED;
      ok=_direct_deposit(kp,msg);
      break;
    } else {
      // oops. We thought the thread was listening but it
      // simply didn't acknowledged the message yet...
      kp->type=KPORTS_BUSY;
    }
    // continuing.
  case KPORTS_BUSY:
    ok=_temp_deposit(kp, msg);
    break;
  }
  kSysUnlock(&kpMutex);    
  return ok;
}


//! submit an event message to a port
/*! this also may fail, if state is invalid, etc.
 */
kStatus public kpSubmit(kPort* kp, kMsg *msg)
{
  kStatus ok;
  kSysLock(&kpMutex);
  switch(kp->state) {
  case KPORT_LISTENING:
    ok=_direct_deposit(kp,msg);
    break;
  case KPORT_GROUPLISTEN:
    if (kp->owner->mbox.type==KHOLDER_GROUPLISTEN) {
      ok=_direct_deposit(kp,msg);
      break;
    } else kp->type=KPORTS_BUSY;
    // continuing.
  case KPORTS_BUSY:
    ok=_sender_deposit(kp, msg);
    break;
  }
  kSysUnlock(&kpMutex);
  return ok;
}

// get a single message from a single port.
// we do not care about group-listen in this case.
kport_id public kpReceive(kPort *kp, kMsg *msg)
{
   kport_id replyto=KPORT_NIL;
   kSysLock(&kpMutex);
   if (kp->state!=KPORTS_INVALID)   {
      if (kp->pending) {
	 kHolder *h=kp->pending;
	 // there is a message available. Just pick it :)
	 *msg=h->msg;
	 kp->pending=h->next;
	 switch(h->type) {
	  case KHOLDER_FREEHOLDER:
	    _releaseHolder(h);
	    break;
	  case KHOLDER_SELFOWNED:
	    threadActivate(_holdOwner(h));
	    break;
	  case KHOLDER_PLEASEREPLY:
	    replyto=_holdOwner(h)->replyPort;
	    kpPorts[replyto].state=KPORT_LISTENING;
	    break;
	 }
      } else {
	 // we should wait until a message comes.
	 kp->state=KPORT_LISTENING;
	 threadSuspend(NULL);
	 // port state is updated by the sender.
	 *msg=getSysGlocals()->thread->mbox.msg;
	 replyto=getSysGlocals()->thread->replyPort;
      }
   } 
   kSysUnlock(&kpMutex);
   return replyto;
}

//! sorry folks, we're no longer listen on that port :(
/*! it may be necessary to release hodlers and to NAK 
 *  syncrhonous-waiting threads. NAKing is performed
 *  by changing the holder's status from "SELFOWNED"
 *  or "PLEASEREPLY" to "MESSAGEDROPPED"
 */
void public kpDiscardAll(kPort *kp)
{
  kpHolder *h;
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
      h->type=KHOLDER_MESSAGEDROPPED;
      threadActivate(h->owner);
    }
    // we're done: kp->pending==NULL and noone can enqueue.    
}
}
