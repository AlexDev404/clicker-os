/* -- slang -- */
/*! \file events.c ********************************************
 ** \brief Events handling and management                    **
 **                                                          **
 ** The events subsystem is planned to dispatch events through*
 ** the different threads that are running on the system.    **
 *//*--------------------------------------------------------**
 ** Initial release : pype - 28.04.01                        **
 ** Last debug : pype@15.07.03 : make discardAll support no- **
 **    events threads                                        **
 *************************************************************/
#define __DEBUG__
#include <sys/global.h>
#include <sys/kalloc.h>
#include <sys/thread.h>
#include <slang.h>

#include <sys/events.h>
#include <sys/eclass.h>
#include <sys/naming.h>

#include "noexport.h"



#include "evtclass.c"
#include "evtapi.c"


/*********************************************************************
 ** Add code for events management:
 ** - eSetup(handler, eid_range, requested priority, kernel/user mode.
 ** - eCancel(eid) : removes the handler for the given id.

 ** xxx there should be possible to restore the old handler (kernel)
 *********************************************************************/

//! push a resolved event into one of the thread's queues.
/*! the thread queue is selected based on the definition's priority
 *  code.
 *
 *  eDoEventProcessing --> [ePreprocess]:ep -->^"*[every event]eResolve" [eStore]
 *  :ep:-/>^"[non-emergency]eDefer" [ pending:eQueue ]
 */
kStatus eDefer(eMsg** q,eMsg *m)
{
  ePriority p;
  enter(DBESTORE,"event::defer");

  sign("deferring event %x using definition %x\n",m,m->info.def);
  p=m->info.def->priority;
  sign("queues starting at %x, current priority is %i\n",q,p);
  if (p>=EPRIO_NCLASSES)
    errlog(KLOG_SEVERE,0,"dropped event %x (def=%x): invalid priority %i",
	   m->id,m->info.def,p);
  m->next=NULL;
  if (q[p*2+1]) {
    sign("%x queued in class[%i]\n",m->id,p);
    q[p*2+1]->next=m;
  } else {
    sign("%x queued as start of class[%i]\n",m->id,p);
    q[p*2]=m;
  }
  q[p*2+1]=m;

  return intleave(SUCCESS);
}



//--------------------------------------------------------------
//! execute the handler for a given event.
/*! this will return SUCCESS if the handler have been called
 *  and processed or FAIL if a call back has been set up but
 *  no code has been called already.
 *///-----------------------------------------------------------
kStatus eDispatch(eMsg* m)
{
  eDefinition *def = m->info.def;
  glocalEvents* events=getSysGlocals()->events;
  kThread *th=getSysGlocals()->thread;
  ePriority old_p;

  char *evt_types_tag="0KSU----";

  enter(DBEVENT,"event::dispatch");
  
  th->stat|=KT_PROCESSINGEVENT;
  events->nested++;
  old_p=events->curr_priority;
  events->curr_priority=def->priority;
  sign("dispatching %x (def=%x,type=%c)\n",m,m->info.def,
       evt_types_tag[def->handler.type&EVT_TYPEMASK]);
  anykey();
  switch(def->handler.type&EVT_TYPEMASK) {
  case EVT_KERNEL:
    sign("kernel dispatching of %x(%x,%x) (code=%x)\n",
	m->id,m->data[0],m->data[1],def->handler.code);
    anykey();
    def->handler.code(m->id,m->data[0],m->data[1]);
    break;

  case EVT_OWNSTACK: {
    eHandler *hnd=&(def->handler);
    kThread *th=getSysGlocals()->thread;
    sign("own stack dispatching of %x(%x,%x)\n",m->id,m->data[0],m->data[1]);
    anykey();

    log(KLOG_WARNING,0,"starting experimental feature: event user callback");

    events->saved_esp0=(void*)th->ptrTss->esp0;
    user_callback(&(th->ptrTss->esp0),(dword) hnd->code,
		  hnd->codeSeg,IA32_INITFLAGS|IA32_INTERRUPT,
		  hnd->spointer, hnd->stackSeg, hnd->dataSeg);
    break;
  }

  case EVT_USERSTACK:
    sign("userstack dispatching of %x(%x,%x)\n",m->id,m->data[0],m->data[1]);
    break;

  default:
    log(KLOG_WARNING,0,"event %x(%x,%x) has wrong type %i in handler@%x",
	m->id,m->data[0],m->data[1],def->handler.code,
	def->handler.type&EVT_TYPEMASK,def->handler);

  }
  events->curr_priority=old_p;
  events->nested--;
  th->stat&=(~KT_PROCESSINGEVENT);

  return intleave(SUCCESS);
}



//----------------------------------------------------------------------
//! Decodes event request for the current thread.
/*! For every event message we find in the active queues, we will resolve
 *  it into an event task (find back the descriptor) and defer it.
 *
 *  "Emergency" Messages are processed immediately after decoding.
 *
 *  kMutex kThread.e_lock is locked during the preprocessing so that no
 *  queue can be activated while we're working on them.
 *
 *  The state of the
 *///-------------------------------------------------------------------
int ePreprocess(glocalEvents* events)
{
  eStore *store=events->proc->store;
  eQueue *q;

  kThread *th=getSysGlocals()->thread;


  enter(DBEVENT|DBINT,"events::preprocess");

  sign("decoding events with %x",store);
  kSysLock(&(th->e_lock));

  sign("checking emergency messages");
  for(q=th->events.queues; q; q=q->next) {
    eMsg m;
    // resolve m and dispatch it.
    kSysLock(&(q->lock));
    while (eEmergency(q,&m)) {
      if (eResolve(events->proc->store,&m))
	eDispatch(&m);
    }
    kSysUnlock(&(q->lock));
  }

  kSysLock(&events->block.lock);

  sign("decoding events");
  for (q=th->events.queues; q; q=q->next) {
    eMsg *m;
    eDefinition* def;
    kSysLock(&(q->lock));
    while ( (m=eDequeue(q)) ) {
      sign("[%x]",m->id);
      //#ifdef __EVENTS_BLOCKING__

      if (eBlockedId(events->block,m->id)) {
	sign(eBlockedMsg("\n",events->block,m->id));
	log(KLOG_DEBUG,0,"blocked event, list=%x, m=%x",events->blocklist,m);
	m->next=events->blocklist;
	events->blocklist=m;
	continue;
      }
      //#endif
      if ( (def=eResolve(events->proc->store,m)) ) {
	events->pending_count++;
	eDefer(events->pending,m);
      } else {
	_disposeMsg(m);
      }
    }
    
    kSysUnlock(&(q->lock));
  }

  kSysUnlock(&events->block.loc);
  if (events->pending_count) {
    th->stat=(th->stat&~KT_EVENTMASK)|KT_PENDINGEVENT;
    sign("left %i pending events for later dispatching\n",
	 events->pending_count);
  } else {
    th->stat=(th->stat&~KT_EVENTMASK)|KT_NOEVENT;
    sign("no more events to process. Resuming to normal state");
  }

  // now we shouldn't have active queues anymore ...
  th->events.queues=NULL;


  kSysUnlock(&(th->e_lock));
  sign("done\n");

  return intleave(events->pending_count);
}


//! execute the current list of blocked events.
/*! this code can be called prior to suspend a thread for a given event,
 *  to make sure the expected event hasn't been blocked and is waiting 
 *  for processing. 
 *  Events blocking allow deferred processing of early interrupts.
 */


void eKickBlocked(glocalEvents *events) 
{
  eMsg *m,*next;
  eDefinition *def;

  enter(DBEVENT|DBMISC,"events::kickBlocked");
  
  sign("glocals->events(@%x), ->proc(@%x),",events,events->proc);
  sign("list starting at %x:\n",events->blocklist);
  for (m=events->blocklist; m; m=next) {
    sign("<%x:",m);
    next=m->next;
    if ( (def=eResolve(events->proc->store,m)) ) {
      sign("q>");
      events->pending_count++;
      eDefer(events->pending,m);
      log(KLOG_DEBUG,0,"Kicking blocked %x. (state=%2x)",m->id,
	  getSysGlocals()->thread->stat);
    } else {
      sign("d>");
      _disposeMsg(m);
    }
  }
  sign("done\n");
  events->blocklist=NULL;

  leave();
}




/*!
 *  Note that we will not process any event whose priority is higher or
 *  equal to the current event priority.
 *  For instance, if the thread has been interrupted while processing
 *  EPRIO_SERVER, only EPRIO_KERNEL events can
 *  be dispatched.
 *
 *  \param preprocess: when this flag is cleared (E_NO_PREPROCESS),
 *    we avoid extracting new events from the queues and leave the
 *    status of the thread unchanged. This is meant to make sure that
 *    if we call it to kick blocked events, it will *not* affect its
 *    status while being in the 'urgent' queue of a dispatcher.
 *
 *  XXX: shouldn't we lock something to prevent bad accesses ?
 */
kStatus eDoEventsProcessing(kStatus preprocess)
{
  glocalEvents* events=getSysGlocals()->events;
  unsigned i=0;
  kStatus goon=SUCCESS;

  enter(DBEVENT|DBINT,"events::main");

  if (!events) {
    sign("no events glocal structure. Nothing can be done.\n");
    return intleave(SUCCESS);
  }
  // flush the queues and do the decoding job.
  sign("pre-processing events using %x...",events);
  anykey();
  if (preprocess) ePreprocess(events);
  sign("done\n");

  sign("curr prior=%i, %i evt pending\n",
	events->curr_priority, events->pending_count);
  for (;events->pending_count && i<EPRIO_NCLASSES &&
	 i<events->curr_priority && goon;i++) {
    eMsg *m,*nxt;

    sign("dispatching [class %i]:",i);
    for (m=events->pending[i*2],nxt=NULL;m && goon;m=nxt) {
      sign("[%x]",m->id);
      nxt=m->next;
      events->pending_count--;
      goon=eDispatch(m);
      _disposeMsg(m);
    }

    sign("pending[%i].head=%x",i,nxt);
    events->pending[i*2]=nxt;
    if (!events->pending[i*2]) {
      sign("done(%i)\n",i);
      events->pending[i*2+1]=NULL;
    } else sign("suspended\n");
  }
  if (goon && preprocess) {
    kThread *th=getSysGlocals()->thread;
    sign("all events processed. Turning thread back in normal state\n");
    th->stat=(th->stat&~KT_EVENTMASK)|KT_NOEVENT;
  }
  return intleave(SUCCESS);
}

//! remove every events related to the thread
/*! both incoming and pending event messages are dropped.
 */
void eDiscardAll(kThread *t)
{
  eQueue *q;
  glocalEvents* events=getSysGlocals()->events;
  int i;
  
  enter(DBEVENT,"events::discardAll");
  
  for (q=t->events.queues; q; q=q->next) {
    sign("flushing queue %x\n");
    eFlush(q);
  }
  if (events) {
    for (i=0;i<EPRIO_NCLASSES;i++) {
      eMsg *m,*nxt=NULL;
      sign("dropping pending events from class %i:",i);
      for (m=events->pending[i];m ;m=nxt) {
	sign("[%x]",m->id);
	nxt=m->next;
	_disposeMsg(m);
	events->pending_count--;
      }
      events->pending[i]=nxt;
    }
  }
  
  leave();
}

#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(eDefinition*,x)

//! get the eDefinition that matches a given message.
/*! if a eDefinition is returned, we know that:
 *  - a handler exists and is not of EVT_DROP type.
 *  - either !CHECKFIRST or [active]==true.
 *  - either !PIDFILTER or m.sender E def.senders
 */
eDefinition* eResolve(eStore* s,eMsg *m)
{
  eDefinition *def=NULL;
  struct {
    eId from,to;
  } key={m->id,m->id};
  enter(DBESTORE,"event::resolve");
  
  sign("scanning stores for %x:\n",m->id);
  for (;!def && s;s=s->more) {
    sign("[%s]",s->pname);
//    if (!(s->mask&m->id)) continue;
    def=(eDefinition*) avlFind(s->store,&key);
  }

  if (def) {
    m->info.def=def;
    sign("definition found.");
    if ((def->handler.type & EVT_TYPEMASK) == EVT_DROP) 
      errlog(KLOG_WARNING,0,"event %i received by DROP handler" 
	     "%s:[%i..%i]", m->id,s->pname,def->key.from, def->key.to);

    if ((def->handler.type & EVT_CHECKFIRST) && ! *(def->active))
      errlog(KLOG_DEBUG,0,"event %i received by inactive handler"
    	     "%s:[%i..%i]",m->id,s->pname,def->key.from, def->key.to);

    if ((def->handler.type & EVT_PIDFILTER) && 
	!procCheckGroup(m->info.sender->pid,def->senders))
      errlog(KLOG_WARNING,0,"event %i coming from unwanted PID %i at handler"
	     "%s:[%i..%i](senders=%i)", m->id,m->info.sender,s->pname,
	     def->key.from, def->key.to,def->senders);

  } else sign("invalid ID");
  return xleave(eDefinition*,def);
}
#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)



//! check if there are some pending events.
/*! returns the total number of running (nested) events.
 *  this code is called by the ASM 'end-of-event' system call to check
 *  the user code actually may end an event (and prevent kernel stack underflow).
 */
 
int eNested()
{
  if (!getSysGlocals()->events->nested)
    log(KLOG_SEVERE,KTE_EVENT_NOEVENT,
	"attemp to terminate an inexistent event callback session");
  return getSysGlocals()->events->nested;
}

kdsNamer* wellknown_events=NULL;

symbols group("ksyms.events") export("ignore")
//! the default "ignore" handler. Used by the kernel to drop some requests.
void eHandlerIgnore(eId id, dword d1, dword d2) 
{
  char *pname;
  log(KLOG_LOG,0,"kernel received event #%i",id);
  pname = kdsRLookup(wellknown_events,"*",id,NULL);
  log(KLOG_LOG,0,"ignoring event %x (%s)",id,pname);
}
end
end



/**** modinit_h ****/
kStatus eInit()
{
  enter(DBINIT,"events::init");
  
  sign("creating memory allocators...\n");
  anykey();
  getSysGlocals()->events=NULL;
  if (!_initEventClass()) return intleave(FAIL);
  sign("creating system.events.*\n");
  anykey();
  wellknown_events=(kdsNamer*)
    kdsRegister(NULL,"system.events",KDS_SET,
		(kdsValue){i:KDS_HAS_REVERSE_INDEX|KDS_COMMON_SERIALS});
  kdsRegister(wellknown_events,"system.events-kernel",KDS_SET,
	      (kdsValue){i:KDS_HAS_REVERSE_INDEX|KDS_COMMON_SERIALS});
  if (!wellknown_events) return intleave(FAIL);


  return intleave(SUCCESS);
}

/**** modinit_h ****/
kStatus eTest()
{
  int welcome;
  eDefinition *w=NULL;
  eStore *st=NULL;
  eQueue *q=NULL;
  enter(DBINIT,"events::test");
  
  sign("registering system.events.welcome");
  anykey();
  welcome=kdsRegister(wellknown_events,"welcome",KDS_SERIAL,kdsNil);
  sign("creating definition for event #%i",welcome);
  anykey();
  if (!(w=_newDefinition(welcome,welcome))) return intleave(FAIL);
    
  w->handler=(eHandler){type:EVT_KERNEL,code:eHandlerIgnore};
  w->priority=EPRIO_KERNEL;
  log(KLOG_LOG,0,"definition set up at %x\n",w);

  sign("creating an events store\n");
  anykey();
  if (!(st=_newStore(&sysProcess,NULL,0))) return intleave(FAIL);
  getSysGlocals()->events->proc->store=st;
  sign("adding the event definition to the store\n");
  anykey();
  avlAdd(st->store,w,NULL);

  sign("creating a receiver queue");
  anykey();
  if (!(q=_newQueue(getSysGlocals()->thread))) return intleave(FAIL);
  eEnqueue(q,welcome,0,0);
  return intleave(SUCCESS);
}

/**** modinit ****
 {"events processing engine",INIT_STAGE4|INIT_MISC,eInit,eTest},
*****************/
