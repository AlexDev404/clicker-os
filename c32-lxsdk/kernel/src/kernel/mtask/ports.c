#define MAX_KPORTS 32768
#define NIL_KPORT  (unsigned)-1

typedef enum kpState {
    KPORT_INVALID,
    KPORT_INACTIVE,
    KPORT_LISTENING,
} kpState;

typedef unsigned kport_id;

typedef struct kPort {
    kpState state;
    kThread *owner;
} kPort;

kPort kpPorts[MAX_KPORTS];
kMutex kpMutex;
kport_id free;

enum kHolderType {
    KHOLDER_SELFOWNED,
    KHOLDER_WAITINGREPLY,
    KHOLDER_FREEHOLDER,
};

typedef struct kHolder {
    kMsg msg;
    struct kHolder *next;
    enum kHolderType type;
} kHolder;

kHolder kpHolders[MAX_KHOLDERS];
unsigned freeHolder;

static unsigned _allocateHolder()
{
    unsigned id;
    kSysLock(&kpMutex);

    id=freeHolder;
    freeHolder=kpHolders[id].next;
    kSysUnlock(&kpMutex);

    kpHolder[id].next=NULL;

    return id;
}

kError releaseHolder(unsigned id) {
    kSysLock(&kpMutex);
    kpHolders[id].next=(kpHolder*)freeHolder;
    freeHolder=id;
    kSysLock(&kpMutex);
    return KERR_OK;
}


kport_id createPort() {
    kport_id id;
    
    kSysLock(&kpMutex);

    id=free;
    free=kpPorts[id].next;
    kSysUnlock(&kpMutex);

    kpPorts[id]=(struct kPort) {
	state: INACTIVE,
	owner: getSysGlocals()->thread;
    };

    return id;
}

kError releasePort(kport_id) {
    if (kpPorts[id].owner!=getSysGlocals()->thread)
	return KERR_NOTOWNER;
    kSysLock(&kpMutex);
    kpPorts[id].next=free;
    free=id;
    kpPorts[id].state=KPORTS_INVALID;
    kSysLock(&kpMutex);
    return KERR_OK;
}

initPorts() {
    kport_id id;
    for(id=0;id<MAX_KPORTS;id++)
	kpPorts[id]=id+1;
    kpPorts[MAX_KPORTS-1]=NIL_KPORT;

    for (id=0;id<MAXKHOLDERS;id++)
	kpHolders[id]=kpHolders+id+1;
    kpPorts[MAX_KHOLDERS-1]=NULL;
    
    return SUCCESS;
}

// send an event message to a port
kStatus kpSend(kPort *kp, kMsg *msg)
{
    kSysLock(&kpMutex);
    if (kp->state!=KPORTS_INVALID) {
	if (kp->state==KPORTS_LISTENING) {
	    // the message is deposited directly to the target mbox
	    kp->owner->mbox.msg=*msg;
	    kp->state=KPORT_INACTIVE;
	    threadActivate(kp->owner);
	} else {
	    // the message is left in the emitter's mbox
	    // and then the emitter is suspended
	    kThread *th=getSysGlocals()->thread;
	    kHolder *hdr=_allocHolder();
	    *hdr=(kHolder) {
		msg:*msg,
		next:kp->pending,
	    };
	    kp->pending=hdr;
	    
	    threadSuspend(th);
	}
    }
    kSysUnlock(&kpMutex);    
}


// submit an event message to a port
kStatus kpSubmit(kPort* kp, kMsg *msg)
{
    kSysLock(&kpMutex);
    if (kp->state!=KPORTS_INVALID) {
	if (kp->state==KPORTS_LISTENING) {
	    // the message is deposited directly to the target mbox
	    kp->owner->mbox.msg=*msg;
	    kp->state=KPORT_INACTIVE;
	    threadActivate(kp->owner);
	} else {
	    // the message is left in the emitter's mbox
	    // and then the emitter is suspended
	    kThread *th=getSysGlocals()->thread;
	    th->mbox=(kHolder) {
		msg:*msg,
		next:kp->pending,
	    };
	    kp->pending=th;
	    
	    threadSuspend(th);
	}
    }
    kSysUnlock(&kpMutex);
}


kpReceive(kPort *kp, kMsg *msg)
