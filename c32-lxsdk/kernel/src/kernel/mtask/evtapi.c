/* -- slang -- */
/***********************************************************************
 ** API to the events system.                                         **
 **-------------------------------------------------------------------**
 ** Allows kernel threads to define, send and wait for events.        **
 **-------------------------------------------------------------------**
 ** Initial release : pype, feb.2003                                  **
 ** Last change: added eWait() and eCancel().                         **
 ** Last debug: target=_newStore(...) in eRegister(EOPT_CREATE)       **
 ** pype@27.3.3:   adding _newStore(...) to the stores chain for proc.**
 ** pype@29.6.3:   make eBlock() work and lookup for sg->events       **
 ***********************************************************************/
#define __NO_SYMBOLS__
#include <api/process.api>
#undef __NO_SYMBOLS__
#define __SYS__SCHEDULER_DEFAULT_PREFIX(x) thread##x
#define __SYS__SCHEDULER_EVENTS_PREFIX(x) thread##x
#include <api/kthread.api>

//-----------------------------------------------------------------------------
//! event handler used by eWait()
/*! as it seems dangerous to cancel the handler while handling the event,
 * we simply clear sg->events->waitNotified so that later events are dropped ;)
 *///--------------------------------------------------------------------------
void _notifier(eId id, dword d1, dword d2)
{
  sysGlocals *sg=getSysGlocals();
  if (sg->events->waitNotified) {
    *sg->events->waitNotified=id;
    *(sg->events->waitNotified+1)=d1;
    *(sg->events->waitNotified+2)=d2;
    log(KLOG_DEBUG,0,"notified reception of %x at %x (stat=%2x)",id,
	sg->events->waitNotified, getSysGlocals()->thread->stat);
    sg->events->waitNotified=NULL;
  } else log(KLOG_WARNING,0,"cannot notify event reception: no target");
  threadActivate(sg->thread);
}


symbols group("ksyms")
     group("events")
     export ("send")

//! sends the event "ID" to the process "proc", carrying D1 and D2.
/*! - for thread-targetted events, we will use the TSSMASK part of
 *    the event to find back the thread and use the thread's custom queue.
 *
 *  - for class-based events, we lookup for the queue at the process's
 *    list of queues and then activate the thread that is responsible
 *    for this class
 */
kStatus eSend(kProcess *proc, eId id, dword d1, dword d2)
{
  kThread* th=NULL;
  eQueue * q=NULL;
  enter(DBEVENT,"events::send");

  if (!proc) {
    errlog(KLOG_DEBUG,PERR_BADPID,
	   "cannot find process %x to deliver %x(%x,%x)", proc, id, d1, d2);
  }

  if ((id & EID_TYPEMASK)==EID_CUSTOM) {
    sign("enqueueing custom event %x:",id);

    th=procFindThread(proc,(id & EIDC_TSSMASK)>>16);
    if (!th) errlog(KLOG_DEBUG,KTE_EVENT_DROPPED,
		    "cannot deliver event %x(%x,%x): no thread %4x",id,d1,d2,
		    (id & EIDC_TSSMASK)>>16);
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
  log(KLOG_DEBUG,0,"calling threadEvent, client=%x, ",threadClient);
  threadEvent(th);
  log(KLOG_DEBUG,0,"successfully enqueued %x to thread %4x.%4x",
      id,th->pnfo->pid,th->id);
  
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


export("block")
     //! blocks some priority class.
     /*! prevents all events which match (from <= id <= to) from being
      *  decoded and dispatched.
      *
      *  Only the creation of custom queue (for eCUSTOM events) is handled.
      *  if you try to block a system-defined event, you should setup a 
      *  queue first using eSetQueue().
      */
void eBlock(eId from, eId to)
{
  glocalEvents *sge;
  kThread *th=getSysGlocals()->thread;

  enter(DBEVENT,"event::block()");
  kSysLock(&sge->block.lock);
  
  _checkEventGlocals(getSysGlocals());
  sge=getSysGlocals()->events;
  eBlockedSetup(sge->block,from,to);

  if ((from&EID_TYPEMASK)==EID_CUSTOM) {
    if (!th->events.custom) {
      sign("creating a default queue");
      th->events.custom=_newQueue(th);
    }
  }

  kSysUnlock(&sge->block.lock);
  
  leave();
}


export("cancel")

kStatus eCancel(eId id, char *key) 
{
  eStore *target=NULL;
  eDefinition *def=NULL;
  struct sysGlocals *sg=getSysGlocals();
  eKey k={id,id};
  
  enter(DBEVENT,"event::cancel");
  
  _checkEventGlocals(sg);
  
  sign("looking up for store [%s]",key);  
  anykey();
  for (target=sg->events->proc->store;
       key && target && strcmp(target->pname,key);target=target->more)
    sign(".");
  sign("%s\n",target?"<found>":"<not found>");
  
  if (!target) 
    errlog(KLOG_ERROR,KTE_EVENT_NOSTORE,"cancel cannot find store %s",key);
  
  kSysLock(&(target->lock));
  if ( (def=(eDefinition*)avlDel(target->store,&k)) ) {
    _disposeDefinition(def);
  }
  kSysUnlock(&(target->lock));
  return intleave(SUCCESS);
}

export("register")
     //! set up a new event handler for the current process.
     /*! we will expect the caller to fill in a "handler" structure at a 
      *  good memory location (KMEM_USER), so that all we have to do is
      *  w->handler == handler. Some default parameters filling might
      *  be used, anyway :)
      *
      *  \arg key: identifies the "class" of store we want to address
      *  leave it NULL and you'll be referencing the top store.
      *
      *  if [from..to] conflicts with another handler, the normal behaviour
      *  is to fail the registration. However, if EOPT_OVERRIDE is set in
      *  prio, the new definition will obscure the previous one by splitting
      *  its range. Note that this is a destructive process, and when the
      *  so-registered event handler will be unregistered, the previous
      *  handler will *NOT* be restored. period.
      *
      *  \error KERR_PARAM: if range is misordered, or doesn't belong to 
      *     a single class / task.
      *
      *  \error KTE_EVENTS_BADRANGE: if the range is already busy and can't
      *     be reallocated.
      *
      *  \error KTE_EVENTS_NOSTORE: if no store can be found for registration
      */
kStatus eRegister(eId from, eId to, ePriority prio, eHandler *hndlr, char* key)
{
  eDefinition *def=NULL;
  eStore *target=NULL;
  struct sysGlocals *sg=getSysGlocals();
  kStatus ok=FAIL;

  enter(DBEVENT,"event::register");

  _checkEventGlocals(sg);

  sign("checking range validity");
  if (from>to) errsign(KERR_PARAM,"!order");
  if ((from&EID_TYPEMASK)!=(to&EID_TYPEMASK)) errsign(KERR_PARAM,"!types");
  if ((from&EID_TYPEMASK)==EID_WELLKNOWN && 
      (from&EIDW_CLASSMASK)!=(to&EIDW_CLASSMASK)) errsign(KERR_PARAM,"!classes");
  if ((from&EID_TYPEMASK)==EID_CUSTOM && 
      (from&EIDC_TSSMASK)!=(to&EIDC_TSSMASK)) errsign(KERR_PARAM,"!tasks");


  sign("looking up for store [%s]",key);  
  anykey();
  for (target=sg->events->proc->store;
       key && target && strcmp(target->pname,key);target=target->more)
    sign(".");
  sign("%s\n",target?"<found>":"<not found>");

  if (!target && (prio&EOPT_CREATE)) {
    target=_newStore(sg->thread->pnfo,key,0);
    target->more=sg->events->proc->store;
    sg->events->proc->store=target;
  }

  if (!target) errlog(KLOG_ERROR,KTE_EVENT_NOSTORE,
    "evtapi.c: cannot get a target store to register [%x..%x]",from,to);
  
  sign("creating definition for event [%x..%x]",from,to);
  anykey();
  if ((prio&EOPT_REUSE)) {
    eKey k={from,to};
    sign("checking if the event already exists");
    if (avlFind(target->store,&k)) return intleave(SUCCESS);
  }

  if (!(def=_newDefinition(from,to))) return intleave(FAIL);
  
  def->handler=*hndlr;
  def->priority=prio&EPRIO_MASK;
  sign("definition set up at %x\n",def);
  anykey();

  /** LOCK **/  kSysLock(&(target->lock));

  if (avlAdd(target->store,def,NULL)) 
    ok=SUCCESS;

#ifdef __SUPPORTS_EOPT_OVERRIDE__
  else if (prio&EOPT_OVERRIDE) {
    eDefinition *old=avlFind(target->store,def);
    sign("trying to override %x",old);

    if (old && old->key.from>=def->key.from && old->key.to<=def->key.to) {
      sign("old handler [%x..%x] overriden by new one [%x..%x]",
	   old->key.from, old->key.to, def->key.from, def->key.to);
      _disposeDefinition(def);
      old->handler=hndlr;
      old->priority=prio&EPRIO_MASK;
    } else 
      if (old) {
      avlDel(target->store,old);
      if (old->key.from<def->key.from && old->key.to > def->key.to) {
	eDefinition *third=_newDefinition(def->key.to+1,old->key.to);
	*third=*old;
	third->key.from=def->key.to+1;
	third->key.to=old->key.to;
	old->key.to=def->key.from-1;
	sign("we have a 3rd stuff [%x..%x]\n",third->key.from, third->key.to);
	avlAdd(target->store,third,NULL);
      }
      if (old->key.from<def->key.to) old->key.from=def->key.to+1;
      if (old->key.to>def->key.from) old->key.to=def->key.from-1;
      sign("splitted into old:[%x..%x] - def:[%x..%x]\n",
	   old->key.from,old->key.to,def->key.from, def->key.to);
      anykey();
      avlAdd(target->store,old,NULL);
      avlAdd(target->store,def,NULL);
      sign("success.\n");
      ok=SUCCESS;
    }
  } 
#endif
  else log(KLOG_ERROR,KTE_EVENT_BADRANGE,
	     "evtapi: can't deal with range [%x..%x]",from,to);
  
  /** UNLOCK **/  kSysUnlock(&(target->lock));

  sign("making sure the target thread has a queue");
  if ((from&EID_TYPEMASK)==EID_CUSTOM) {
    if (!sg->thread->events.custom) {
      sign("creating a default queue");
      sg->thread->events.custom=_newQueue(sg->thread);
    }
  }
  return intleave(ok);
   
}


export("wait")

     //! wait for some event to occur.
     /*! this is just a wrapper on eRegister and friends. It will assume
      *  that we don't have more than one thread waiting for a given 
      *  event at a given moment. If this is not the case, the call to 
      *  eWait() will fail to register the event handler, and we're 
      *  doomed.
      *
      *  if data isn't null, it should point to a 2-dwords array where
      *  the arguments of the event are stored.
      *
      *  Note: we must set the WaitNotifier after Register() to make sure
      *   there is an glocal event structure to receive it :)
      *
      *  Note: if any "event blocker" was set before this, we just remove it.
      */
eId eWait(eId from, eId to,dword *data)
{
  volatile dword res[3]={0,0,0};
  glocalEvents *sge;
  eHandler h={EVT_KERNEL,_notifier};

  seterrno(0);
  enter(DBEVENT,"event::wait");

  _checkEventGlocals(getSysGlocals());
  sge=getSysGlocals()->events;

  log(KLOG_DEBUG,0,"@ewait: waitNotif:=%x (state=%2x)",res,
      getSysGlocals()->thread->stat);

  if (!eRegister(from,to,EPRIO_NORMAL|EOPT_CREATE,&h,"wait"))
    errlog(KLOG_WARNING,0,"@ewait: registration failed (%i)",errno);

  kSysLock(&sge->block.lock);
  sge->waitNotified=(dword*)res;
  eBlockedClear(sge->block);
  if (sge->blocklist) {
    sign("kicking blocked events...");
    eKickBlocked(sge);
    eDoEventsProcessing(E_NO_PREPROCESS);
    sign("all kicked.\n");
  }
  if (sge->waitNotified) 
    threadSuspend();

  kSysUnlock(&sge->block.lock);

  log(KLOG_DEBUG,0,"@ewait: event received %x-%x-%x",res[0],res[1],res[2]);
  if (data) {
    *data=res[1];
    *(data+1)=res[2];
  }
  eCancel(from,"wait");
  return intleave(res[0]);

}


end
end
end

