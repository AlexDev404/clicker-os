/* -- slang -- */

#include <api/process.h>


client("sys.process","pidTable") pidClient;

symbols group("ksyms")
     export ("eSend")

     //! sends the event "ID" to the process "pid", carrying D1 and D2.
     /*! In order to do that operation, we 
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


end
end

