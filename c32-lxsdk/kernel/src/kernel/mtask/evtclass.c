/***********************************************************************
 ** subclasses for the -events- package.
 **-------------------------------------------------------------------**
 ** eMsg : _newMsg, _disposeMsg
 ** eQueue: _newQueue, _disposeQueue, eFlush, eEnqueue, eActivate, 
 **         eEmergency, eDequeue, 
 ** eDefinition: _newDefinition, _checkEventsGlocal, _disposeDefinition
 ** eStore: _newStore, _disposeStore
 **-------------------------------------------------------------------**
 ** Initial release -- pype - 11.03.03
 ** Last Change : --
 ** Last Debug : --
 ***********************************************************************/

#define __PARANOIA__

#include <sys/global.h>
#include <sys/thread.h>
#include <sys/events.h>
#include <sys/eclass.h>
#include <mem/cellman.h>
#include <koLib/cursor.h>

/*!
 * \class eMsg
 * Events messages. This has code to generate and free message objects.
 * don't forget to call the _initMsgClass function before using _newMsg.
 */

#define EVT_MSG_BLOCKS 16 //still 64Kb of messages allowed :)
#define DBEALLOC DBEVENT|DBMEM
#define DBESTORE DBEVENT

/*! blocks that should be 'released' by the messages pool
 *  are simply moved to a free pool ;)
 */
private void _msgBlockGive(cmObject *cm, cmBlockHead *block)
{
  enter(DBEALLOC,"eMessage::pool.give()");

  cmUnlinkBlock(cm,block);
  krtUnregister(&(cm->auth),&(block->id));
  block->next=cm->block.pool;
  cm->block.pool=block;

  leave();
}

private 
#undef __FAIL_LEAVE  //#
#define __FAIL_LEAVE(x) xleave(cmBlockHead*,x) //#
cmBlockHead* //#!type
_msgBlockGet(cmObject *cm)
{
  cmBlockHead *block;
  enter(DBEALLOC,"eMessage::pool.get()");
  
  if (!cm->block.pool) errlog(KLOG_SEVERE,KERR_NOMEM,
			     "no more blocks to provide event messages");
  block=cm->block.pool;
  cm->block.pool=block->next;
  
  cmPrepareBlock(cm,block);
  block->id=krtRegister(&(cm->auth),&(block->id));
  if (cm->block.list) cm->block.list->prev=block;
  cm->block.list=block;
  
  sign("block %x authentified as #%i",block,block->id);

  log(KLOG_DEBUG,0,"now adding block %x as #%i for e-msg",block, block->id);

  return xleave(cmBlockHead*,block);
}
//#!!
#undef __FAIL_LEAVE  //#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x) //#

extern cmClass cmCoreClass;
cmObject *messages=NULL;
cmInit messagesInit = {
  ctrlp: KMEM_KERNEL,
  blockp: KMEM_KERNEL,
  cellsize: sizeof(eMsg),
  blocksize: 4096,
  threshold: 16,
  
  get: _msgBlockGet,
  give: _msgBlockGive,
};
/*!
 * creates a new message carrying an event description. 
 * The memory for that message is allocated in the microkernel space
 * from the messages cell allocator.
 */
private eMsg* _newMsg(eId id, dword data1, dword data2) 
{
  eMsg* msg=NULL;
  enter(DBEALLOC,"eventMsg::eventMsg");
  sign("allocating a new message using %x\n",messages);
  if ( (msg=cmNew(messages)) ) {
    msg->id=id;
    msg->data[0]=data1;
    msg->data[1]=data2;
    sign("created event@%x = {%x(%x,%x)}",msg,id,data1,data2);
  } else seterrno(KTE_EVENT_NOMEM);
  return xleave(eMsg*,msg);
}

private void _disposeMsg(eMsg *m)
{
  enter(DBEALLOC,"eventMsg::~eventMsg");
  if (m)
    cmFree(messages,m);
  leave();
}


/*!
 * Queues of messages.
 */

cmObject *queues=NULL;
cmInit queuesInit = {
  KMEM_KERNEL,
  KMEM_KERNEL,
  sizeof(eQueue),
  4096,
  16
};

cmInit defsInit = {
  KMEM_USER,
  KMEM_USER,
  sizeof(eDefinition),
  4096,
  16
};

private kStatus _initEventClass()
{
  moObject *it=NULL;
  void *blocks;
  cmBlockHead *b;
  int i;

  sign("creating cells allocator for messages");
  if ( (it=cmCoreClass._.create(&(cmCoreClass._),&messagesInit)) ) {
    messages = (cmObject*) it;
    if (!messages->_class) fatal("events::messages have NULL class !?");
  } else return FAIL;
  sign("pre-allocating blocks for messages");
  
  if (!(blocks=kealloc(KMEM_KERNEL|KMEM_ALIGNED,4096*EVT_MSG_BLOCKS,4096)))
      errlog(KLOG_SEVERE,0,"no more blocks to provide cells");
    
  for(i=0;i<EVT_MSG_BLOCKS;i++,blocks+=4096) {
    b=blocks;
    b->next=messages->block.pool;
    messages->block.pool=b;
    sign(".");
  }
  sign("done\n");
#ifdef __PARANOIA__
  if (messages->auth.nb+messages->auth.free<EVT_MSG_BLOCKS) 
    fatal("not enough slots in eMessages.auth !");
  sign("eMessages : <@%x, >@%x, X@%x\n",messages->block.get,
       messages->block.give, messages->block.kill);
  if (!messages->block.get || !messages->block.give || !messages->block.kill)
    fatal("misinitialized eMessages\n");
  anykey();
  sign("setting HW breakpoint when writing at %x\n",messages->block.get);
  setBreakPoints(&(messages->block.get),NULL);
#endif

  messages->auth.flags=KRT_NORESIZE;

  sign("creating cells allocator for queues");
  if ( (it=cmCoreClass._.create(&(cmCoreClass._),&queuesInit)) ) {
    queues = (cmObject*) it;
    if (!queues->_class) fatal("events::queues have NULL class !?");
    return SUCCESS;
  } else return FAIL;
}


private eQueue* _newQueue(kThread *owner)
{
  eQueue* queue=NULL;
  enter(DBEALLOC,"eventQueue::eventQueue");
  if ( (queue=cmNew(queues)) ) {
    *queue=(eQueue){
      owner: owner,
      next:NULL,
      state:EQUEUE_EMPTY,
      messages:NULL,
      tail:NULL,

    };
    sign("created event@%x = {%x(%x,%x)}");
  } else seterrno(KTE_EVENT_NOMEM);
  return xleave(eQueue*,queue);
}

private void eFlush(eQueue *q) {
  fatal("eFlush not yet implemented");
}

private void _disposeQueue(eQueue *m)
{
  enter(DBEALLOC,"eventQueue::~eventQueue");
  if (m) {
    eFlush(m);
    cmFree(queues,m);
  }
  leave();
}


//! simply set the given queue in the "active queues" list of its owner.
/*! we don't event try to kick the thread or something ...
 */
kStatus eActivate(eQueue *queue)
{
  enter(DBESTORE,"eventQueue::activate");

  if (queue->state & EQUEUE_ACTIVE) errsign(errno,"already activated");
  if (!queue->owner) errsign(KERR_PARAM,"no queue owner");

  queue->next=queue->owner->events.queues;
  queue->owner->events.queues=queue;
  queue->state|=EQUEUE_ACTIVE;

  return intleave(SUCCESS);
}



//! creates an event message for (id,d1,d2) and push it into queue
/*! if no more memory can be allocated for the message, we have 2 options:
 *  either this is a kernel message (using well-known class #0) and we will
 *  try to set it into the "emergency" queue, or it's just a userlevel message
 *  and it will be dropped (errno is then set to KTE_EVENT_DROPPED).
 */

kStatus eEnqueue(eQueue *queue, eId id, dword d1, dword d2)
{
  eMsg *m=NULL;
  kStatus ok=FAIL;
  enter(DBESTORE,"eventQueue::enqueue");

  kSysLock(queue->lock);

  if (!queue) 
    errlog(KLOG_LOG,0,"eQueue :: trying to enqueue %x on a NULL queue",id);

#ifdef __PARANOIA__
  sign("eMessages : <@%x, >@%x, X@%x\n",messages->block.get,
       messages->block.give, messages->block.kill);
  if (!messages->block.get || !messages->block.give || !messages->block.kill)
    fatal("misinitialized eMessages\n");
#endif

  if ( (m=_newMsg(id,d1,d2)) ) {
    m->info.sender=getSysGlocals()->thread->pnfo;
    if (queue->tail) {
      queue->tail->next=m;
    } else queue->messages=m;
    queue->tail=m;

    m->next=NULL;

    sign("message queued in normal mode\n");
    ok=SUCCESS;
  } else {
    sign("cannot enqueue %x in %x ...",id,queue);
    if (queue->ecount < EQUEUE_EMERGENCY_SIZE &&
	(id & EID_TYPEMASK) == EID_WELLKNOWN && (id & EIDW_CLASSMASK)==0) {
      queue->emergency[queue->ecount]=(eMsg){
	id:id, next:NULL, data:{d1,d2}
      };
      sign("enqueued as emergency[%i]\n",queue->ecount);
      queue->ecount++;
      queue->state|=EQUEUE_EMERGENCY;
      seterrno(KTE_EVENT_EMERGENCY);
      ok=SUCCESS;
    } else {
      seterrno(KTE_EVENT_DROPPED);
      sign("dropped");
      eDropped();
    }
  }
  if (ok) {
    sign("%x succesfully queued in %x",id,queue);
    eActivate(queue);
  }
  kSysUnlock(queue->lock);
  return intleave(ok);
}


kStatus eEmergency (eQueue *queue, eMsg *target) 
{
  enter(DBESTORE,"eventQueue::EmergencyCheck");

  if (queue->ecount) {
    sign("%i emergency events awaiting ...",queue->ecount);
    *target = queue->emergency[0];
    sign("event message copied\n");
#if EQUEUE_EMERGENCY_SIZE == 2
    if (queue->ecount>1) queue->emergency[0]=queue->emergency[1];
#else
#error "no code when EQUEUE_EMERGENCY_SIZE >2"
#endif
    else queue->state&=(~EQUEUE_EMERGENCY);
    queue->ecount--;
    return intleave(SUCCESS);
  } return intleave(FAIL);

}

eMsg* eDequeue(eQueue *queue)
{
  eMsg *msg=NULL;
  enter(DBESTORE,"eventQueue::dequeue");
  
  if (queue->messages) {
    msg=queue->messages;
    sign("read message %x --",msg);
    if (!msg->next) {
      queue->tail=NULL;
      queue->state=EQUEUE_EMPTY;
      sign("queue is now empty\n");
    }
    queue->messages=msg->next;
  }
  
  return xleave(eMsg*,msg);
}



//! comparison function for eStores.
/*! Keys for eStore are interval of events that is supported by the
 *  handler. Note that when adding a new event, you might need to
 *  replace a [x..y] with [x..n0[ [n0..n1] ]n1..y]
 */
private int eCompare(void* k1, void* k2)
{
  struct eKey *key1=k1, *key2=k2;
  enter(DBESTORE,"eventDefinition::compare");
  if (key1->from > key2->to) return intleave(1);
  if (key2->from > key1->to) return intleave(-1);
  return intleave(0);
}

kStatus _checkEventGlocals(struct sysGlocals* sg)
{
  sign("sysGlocals @ %x\n",sg);
  anykey();
  if (!sg->events) {
    sign("(!) no event structure present for the current thread!\n");
    if (!sg->thread->pnfo->events) {
      sign(" - allocating an event structure for the current process\n");
      sg->thread->pnfo->events=kalloc(KMEM_KERNEL,sizeof(eProcVars));
      memset(sg->thread->pnfo->events,0,sizeof(eProcVars));
    }
    sign(" - copying to glocals info\n");
    sg->events=kalloc(KMEM_USER,sizeof(glocalEvents));
    if (!sg->events)
      errlog(KERR_NOMEM,KLOG_SEVERE,"unable to allocate glocal events structure");
    memset(sg->events, 0, sizeof(glocalEvents));
    sg->events->magic=0x45564e54;
    sg->events->proc=sg->thread->pnfo->events;
    sg->events->curr_priority=EPRIO_NOTHING_RUNNING;
    /*
     *(sg->events)=(glocalEvents){
     proc:sg->thread->pnfo->events,
     block:{KMUTEX_AVAILABLE,0,0,NULL},
     curr_priority:EPRIO_NOTHING_RUNNING,
      };*/
    log(KLOG_LOG,0,"event@%x init: block@%x, proc@%x",sg->events,
	sg->events->blocklist, sg->events->proc);
    sign("sg->events@%x=[%ac]",sg->events,sizeof(glocalEvents),sg->events);
    anykey();

  } 
  if (sg->events->magic!=0x45564e54) {
    log(KLOG_SEVERE,KERR_NOENT,"invalid magic ID for glocal event structure %x",
	sg->events->magic);
    fatal("invalid magic event tag");
  }
  return SUCCESS;
}


#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(eDefinition*, x)
//! constructor for events definition.
/*! creates a new event definition mapping (from..to)
 *  This will make the process receive a "glocalEvents" structure
 *  if it has none and create a definition allocator that we attach
 *  to that glocalEvents if it has no allocator yet.
 *  \warning: you should not expect any field other than "from" and "to" 
 *     to be initialized.
 */
eDefinition* _newDefinition(int from, int to)
{
  struct sysGlocals* sg=getSysGlocals();
  eDefinition* def=NULL;
  cmObject *cm=NULL;
  enter(DBEALLOC,"eventDefinition::eventDefinition");

  sign("[ ] checking presence for sg->events...\n");
  anykey();
  if (!_checkEventGlocals(sg)) return xleave(eDefinition*,NULL);
  sign("sg->events = %x\n",sg->events);
  cm=sg->events->proc->defs_allocator;
  if (!cm) {
    moObject *it=NULL;

    sign("(!) no definition allocator for the current process\n");
    sign("    building one using CELL<%x>.new=\n",&(cmCoreClass._),cmCoreClass._.create);
    anykey();
    it=cmCoreClass._.create(&(cmCoreClass._),&defsInit);
    if (it) cm=(cmObject*) it;
    else errlog(KERR_NOMEM,KLOG_WARNING,"no memory for event description");
    sg->events->proc->defs_allocator=cm;
    sign("(x) new cell manager created at %x\n",it);
    //    sign("    new=%x, free=%x\n",cm->new,cm->free);
  }
  sign("[-] allocating a new def using %x",cmNew);
  anykey();
  def=cmNew(cm);
  *def=(eDefinition){key:{from, to}};
  return xleave(eDefinition*,def);
}

#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)


/*! drops a given definitin (it should have been removed from any eStore
 *  first ...)
 */
kStatus _disposeDefinition(eDefinition *def)
{
  cmObject *cm=getSysGlocals()->events->proc->defs_allocator;
  enter(DBEVENT|DBALLOC,"eventDefinition::~eventDefinition");
  if (cm==NULL)
    errlog(KERR_PARAM,KLOG_WARNING,"no event definition allocator for that process");
  cmFree(cm,def);
  return intleave(SUCCESS);
}


/*! create a new eStore.
 *  if no name is given, "kernel" will be the store's name.
 *  a mask can be used to filter some events. The default mask accepts
 *  every event.
 *
 *  NOTE: this is not the responsibility of _newStore to add the store
 *   in a chain, it is yours :)
 */
private eStore* _newStore(struct kProcess *owner, char* pname, eId mask) 
{
  struct sysGlocals *sg=getSysGlocals();
  eStore* store=NULL;
  enter(DBEVENT|DBALLOC,"eventStore::eventStore");
  if ((store=kalloc(KMEM_USER,sizeof(eStore))) && _checkEventGlocals(sg)) {

    sign(" - memory allocated. Now building AVL tree.\n");
    anykey();
    *store=(eStore) {
      owner:owner,
      pname:pname?pname:"kernel",
      mask:mask?mask:0xffffffff,
      store:avlNew(sizeof(eDefinition),
		    sizeof(eId)*2,
		    eCompare),
    };
    sign("created event store @%x",store);
    anykey();


  } else seterrno(KTE_EVENT_NOMEM);
  return xleave(eStore*,store);
}

//! discard the current store and returns the next store.
private eStore* _disposeStore(eStore *st)
{
  eStore *next=NULL;
  enter(DBEVENT|DBALLOC,"eventStore::~eventStore");
  

  if (st) {
#ifndef __EVENT_NO_RECURSIVE_DISPOSE__
    avlcursor_object *c=avlMap(st->store);
    eDefinition *item=NULL;
    sign("dispose all events using %x...",c);
    for (item=c->_class->move(c,SET_SEEKBOF);item;
	 item=c->_class->move(c,SET_SEEKNEXT)) {
      avlDel(st->store,item);
      sign("%x [%x..%x]",item,item->key.from,item->key.to);
      _disposeDefinition(item);
    }
#endif
    next=st->more;

    sign("now it's time to delete the store\n");
    anykey();
    avlKill(st->store);
    kfree(st);
  }
  return xleave(eStore*,next);
}

