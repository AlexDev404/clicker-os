#define MAX_KPORTS 32768
#define MAX_KHOLDERS 4096
#define NIL_KPORT  (unsigned)-1

typedef enum kpState {
    KPORT_INVALID,
    KPORT_BUSY,
    KPORT_LISTENING,
    KPORT_GROUPLISTEN,
} kpState;

typedef unsigned kport_id;

typedef struct kPort {
    kpState state;
    kThread *owner;
} kPort;

enum kHolderType {
    KHOLDER_SELFOWNED,
    KHOLDER_WAITINGREPLY,
    KHOLDER_FREEHOLDER,
    KHOLDER_GROUPLISTEN,
    KHOLDER_GROUPRECEIVED,
};

typedef struct kHolder {
    kMsg msg;
    struct kHolder *next;
    enum kHolderType type;
} kHolder;


//! the ports mutex
/*! any attempt to modify the content of kpPorts[] or
 *  kpHolders[] tables should be synchronized using 
 *  this mutex.
 */
kMutex kpMutex;




/**********************/
/** the holders pool **/
/**********************/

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

static void releaseHolder(kHolder* it) {
  kSysLock(&kpMutex);
  it->next=freeHolder;
  freeHolder=it;
  kSysLock(&kpMutex);
}

/********************/
/** the ports pool **/
/********************/
kPort *kpPorts;
kport_id free;

kport_id createPort() 
{
  kport_id id;
  
  kSysLock(&kpMutex);
  
  id=free;
  if (id!=NIL_KPORT)
    free=kpPorts[id].next;
  kSysUnlock(&kpMutex);
  

  if (id!=NIL_KPORT) {
    kpPorts[id]=(struct kPort) {
      state: INACTIVE,
      owner: getSysGlocals()->thread;
    };
  }
  return id;
}

kError releasePort(kport_id) 
{
  if (kpPorts[id].owner!=getSysGlocals()->thread)
    return KERR_NOTOWNER;
  kSysLock(&kpMutex);
  kpPorts[id].next=free;
  free=id;
  kpPorts[id].state=KPORTS_INVALID;
  kSysLock(&kpMutex);
  return KERR_OK;
}

/*******************/
/** prepare pools **/
/*******************/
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

static void _direct_deposit(kPort *kp, kMsg *msg) 
{
  kp->owner->mbox.msg=*msg;
  kp->state=KPORT_INACTIVE;
  threadActivate(kp->owner);
}

// the message is left in the emitter's mbox and then the emitter is suspended
static void _sender_deposit(kPort *kp, kMsg *msg)
{
  kThread *th=getSysGlocals()->thread;
  th->mbox=(kHolder) {
    msg:*msg,
    next:kp->pending,
  };
  kp->pending=th;
  
  threadSuspend(th);
}

// the message is stored in a temp holding place.
// if no such place is avl. we fall back to _sender_deposit
static void _temp_deposit(kPort *kp, kMsg *msg)
{
  kHolder *hdr=_allocHolder();
  if (hdr) {
    *hdr=(kHolder) {
      msg:*msg,
      next:kp->pending,
    };
    kp->pending=hdr;
  } else _sender_deposit(kp, msg);
}

// send an event message to a port
kStatus kpSend(kPort *kp, kMsg *msg)
{
  kSysLock(&kpMutex);
  switch(kp->state) {
  case KPORT_LISTENING:
    _direct_deposit(kp,msg);
    break;
  case KPORT_GROUPLISTEN:
    if (kp->owner->mbox.type==KHOLDER_GROUPLISTEN) {
      _direct_deposit(kp,msg);
      break;
    } else kp->type=KPORTS_BUSY;
    // continuing.
  case KPORTS_BUSY:
    _temp_deposit(kp, msg);
    break;
  }
  kSysUnlock(&kpMutex);    
}


// submit an event message to a port
kStatus kpSubmit(kPort* kp, kMsg *msg)
{
    kSysLock(&kpMutex);
  switch(kp->state) {
  case KPORT_LISTENING:
    _direct_deposit(kp,msg);
    break;
  case KPORT_GROUPLISTEN:
    if (kp->owner->mbox.type==KHOLDER_GROUPLISTEN) {
      _direct_deposit(kp,msg);
      break;
    } else kp->type=KPORTS_BUSY;
    // continuing.
  case KPORTS_BUSY:
    _sender_deposit(kp, msg);
    break;
  }
  kSysUnlock(&kpMutex);
}

// get a single message
kport_id kpReceive(kPort *kp, kMsg *msg)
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
   return ok;
}
