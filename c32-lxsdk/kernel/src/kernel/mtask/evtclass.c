#include <sys/global.h>
#include <sys/thread.h>
#include <sys/events.h>
#include <sys/eclass.h>
#include <mem/cellman.h>

/*!
 * \class eMsg
 * Events messages. This has code to generate and free message objects.
 * don't forget to call the _initMsgClass function before using _newMsg.
 */



extern moClass cmClass;
cmControl *messages=NULL;
cmInit messagesInit = {
  KMEM_KERNEL,
  KMEM_KERNEL,
  sizeof(eMsg),
  4096,
  16
};
/*!
 * creates a new message carrying an event description. 
 * The memory for that message is allocated in the microkernel space
 * from the messages cell allocator.
 */
private eMsg* _newMsg(eId id, dword data1, dword data2) 
{
  eMsg* msg=NULL;
  enter(DBEVENT|DBALLOC,"eventMsg::eventMsg");
  if (msg=messages->new(messages)) {
    msg->id=id;
    msg->data[0]=data1;
    msg->data[1]=data2;
    sign("created event@%x = {%x(%x,%x)}",msg,id,data1,data2);
  } else seterrno(KTE_EVENT_NOMEM);
  return xleave(eMsg*,msg);
}
    
private void _disposeMsg(eMsg *m)   
{
  enter(DBEVENT|DBALLOC,"eventMsg::~eventMsg");
  if (m)
    messages->free(messages,m);
  leave();
}

private kStatus _initMsgClass() 
{
  moObject *it=NULL;
  if (it=cmClass.new(&cmClass,&messagesInit)) {
    messages = (cmControl*) it->controller;
    return SUCCESS;
  }
  return FAIL;
}


/*!
 * Queues of messages.
 */

cmControl *queues=NULL;
cmInit queuesInit = {
  KMEM_KERNEL,
  KMEM_KERNEL,
  sizeof(eQueue),
  4096,
  16
};

private eQueue* _newQueue(kThread *owner) 
{
  eQueue* queue=NULL;
  enter(DBEVENT|DBALLOC,"eventQueue::eventQueue");
  if (queue=queues->new(queues)) {
    *queue=(eQueue){
      owner: owner,
    };
    sign("created event@%x = {%x(%x,%x)}");
  } else seterrno(KTE_EVENT_NOMEM);
  return xleave(eQueue*,queue);
}
    
private void _disposeQueue(eQueue *m)   
{
  enter(DBEVENT|DBALLOC,"eventQueue::~eventQueue");
  if (m)
    queues->free(queues,m);
  leave();
}

private kStatus _initQueueClass() 
{
  moObject *it=NULL;
  if (it=cmClass.new(&cmClass,&queuesInit)) {
    queues = (cmControl*) it->controller;
    return SUCCESS;
  }
  return FAIL;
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
  enter(DBEVENT|DBSTORE,"eventQueue::enqueue");
  
  kSysLock(queue->lock);

  if (m=_newMsg(id,d1,d2)) {
    if (queue->tail) {
      queue->tail->next=m;
    }
    queue->tail=m;
    if (!queue->messages) queue->messages=m;
    sign("message queued in normal mode\n");
    ok=SUCCESS;
  } else {
    sign("cannot enqueue %x in %x ...",id,queue);
    if (queue->ecount < EQUEUE_EMERGENCY_SIZE && 
	((id & EID_TYPEMASK == EID_WELLKNOWN) && (id&EIDW_CLASSMASK==0))) {
      queue->emergency[queue->ecount]=(eMsg){id:id, next:NULL, data:{d1,d2}};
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
  if (ok) eActivate(queue);
  kSysUnlock(queue->lock);
  return intleave(ok);
}

kStatus eActivate(eQueue *queue)
{
  enter(DBEVENT|DBSTORE,"eventQueue::activate");
  
  if (queue->state & EQUEUE_ACTIVE) errsign(errno,"already activated");
  if (!queue->owner) errsign("no queue owner");

  queue->next=queue->owner->events.queues;
  queue->owner->events.queues=queue;
  queue->state|=EQUEUE_ACTIVE;

  return intleave(SUCCESS);
}


kStatus eEmergency (eQueue *queue, eMsg *target) 
{
  enter(DBEVENT|DBSTORE,"eventQueue::EmergencyCheck");

  if (queue->ecount) {
    sign("%i emergency events awaiting ...",queue->ecount);
    *target = queue->emergency[0];
    sign("event message copied\n");
    if (queue->ecount>1) queue->emergency[0]=queue->emergency[1];
    queue->ecount--;
    return intleave(SUCCESS);
  } return intleave(FAIL);
  
}

eMsg* eDequeue(eQueue *queue) 
{
  eMsg *msg=NULL;
  enter(DBEVENT|DBSTORE,"eventQueue::dequeue");
  
  if (queue->messages) {
    msg=queue->messages;
    if (queue->tail == msg) queue->tail=NULL;
    queue->messages=msg->next;
  }
  
  return xleave(eMsg*,msg);
}



private eStore* _newStore(struct kProcess *owner) 
{
  eStore* store=NULL;
  enter(DBEVENT|DBALLOC,"eventStore::eventStore");
  if (store=kalloc(KMEM_USER,sizeof(eStore))) {
    *store=(eStore) {
      owner:owner,
      store:avlCtor(sizeof(eDefinition),
		    sizeof(eId)*2,
		    eCompare),
    };
    sign("created event store @%x",queue,id,data1,data2);
  } else seterrno(KTE_EVENT_NOMEM);
  return xleave(eQueue*,queue);
}
    
private void _disposeStore(eQueue *m)   
{
  enter(DBEVENT|DBALLOC,"eventQueue::~eventQueue");
  if (m)
    queues->free(queues,m);
  leave();
}
