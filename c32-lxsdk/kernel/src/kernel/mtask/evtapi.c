/* -- slang -- */

#include <api/process.h>


client("sys.process","pidTable") pidClient;

symbols group("ksyms")
     group("events")
     export ("send")

     //! sends the event "ID" to the process "pid", carrying D1 and D2.
     /*! In order to do that operation, we will look up for the 
      */
kStatus eSend(kPid pid, eId id, dword d1, dword d2)
{
  kProcess *proc=NULL;
  kThread* th=NULL;
  eQueue * q=NULL;
  enter(DBEVENT,"events::send");

  sign("lookup process %i",pid);
  if (!(proc=pidLookup(pid))) {
    errlog(KLOG_DEBUG,PERR_BADPID,
	   "cannot find process %i to deliver %x(%x,%x)", pid, id, d1, d2);
  }

  if (id & EID_TYPEMASK==EID_CUSTOM) {
    sign("enqueueing custom event %x:",id);
    th=procFindThread(proc,(id & EIDC_TSSMASK)>>16);
    if (!th) errlog(KLOG_DEBUG,KTE_EVENT_DROPPED,
		    "cannot deliver event %x(%x,%x): no thread",id,d1,d2);
    q=th->events.custom;
  } else {
    int clss=(id&EIDW_CLASSMASK)>>28;
    sign("enqueueing well-known event %x(%i):",id,clss);
    if (!proc->events || !proc->events->queues[clss])
      errlog(KLOG_DEBUG,KTE_EVENT_DROPPED,
	     "cannot deliver event %x(%x,%x): no queue",id,d1,d2);
    q=proc->events->queues[clss];
    th=q->owner;
    
  }
  sign(" [thread @%x]",th);
  sign(" [queue @%x]",q);

  eEnqueue(q,id,d1,d2);
  return intleave(SUCCESS);
}

export("setQueue")

     //! installs a new queue that will receive events for a given owner.
     /*! this call will create a new queue, owned by "owner" and install
      *  it as queue[clss] for owner->process.
      *
      *  The "custom per-thread" queues are created when the first event
      *  description is registered by a thread.
      */
 
kStatus eSetQueue(kThread* owner, int clss)
{
  eQueue *q;
  kProcess *proc;
  kStatus ok=FAIL;
  enter(DBEVENT|DBSTORE,"event::setQueue");

  if (!owner) owner=getSysGlocals()->thread;
  proc=owner->pnfo;
  kSysLock(&(proc->lock));
  if (!proc->events) {
    sign("allocating 'events' extension for process %i\n",proc->pid);
    proc->events=kalloc(KMEM_KERNEL,sizeof(struct eProcVars));
  }
  if (proc->events->queues[clss]) {
    sign("proc %i has a queue for class %i!",proc->pid, clss);
    seterrno(KERR_PARAM);
  } else {
    q=_newQueue(owner);
    sign("installing queue %x for proc %i[%i]",q,proc->pid, clss);
    proc->events->queues[clss]=q;
    ok=SUCCESS;
  }
  kSysUnlock(&(proc->lock));
  return intleave(ok);
}

export("register")
     kStatus eRegister()
{

}

end
end
end

