/*********************************************************************
 ** Messages queues for the kernel (kQueue)                         **
 ** Those queues should be allocated in microkenrel and the datas   **
 ** they refer (messages including) should lay there too.           **
 **                                                                 **
 ** we should always have places = msg.val + left.val               **
 ** read<write => write-read = msg                                  **
 ** read>write => read-write = left                                 **
 **-----------------------------------------------------------------**
 ** Initial release : pype - late for 3rd kind encounters (gee!)    **
 ** Last Changes : pype - 16.06.01 -support for drop policies.      **
 *********************************************************************/

#include <sys/global.h>
#include <sys/thread.h>
#include <koLib/share.h>
#include <sys/kalloc.h>

@plugin "symbols.pl"

//#define __PARANOIA__
#ifndef __QUEUE_EXTENSION__
#error "we require __QUEUE_EXTENSION__"
#endif

#define new() (kQueue*)kalloc(KMEM_KERNEL,sizeof(kQueue))
#define free(x) kfree(x)


static void kmsgCheckInvariant(kQueue *q, char *op)
{
#ifdef __PARANOIA__
  /** invariants should also take the amount of waiting threads into account 
   **/
  kSysLock(&q->lock);
  if (q->left->count + q->msg->count - q->places > 1) {
    log(KLOG_SEVERE,0,"[MSGQ] %s: rule left(%i) + msg(%i) = places(%i) broken for %x",
	op, q->left->count, q->msg->count, q->places, q);
    logBackTrace(NULL);
  }
  if (q->readnext < q->writenext) {
    if (q->writenext - q->readnext != q->msg->count) {
      log(KLOG_SEVERE,0,"[MSGQ] %s: rule write(%i) - read(%i) = msg(%i) broken for %x",
	  op, q->writenext, q->readnext, q->msg->count, q);
      logBackTrace(NULL);
    } else if (q->readnext - q->writenext != q->left->count) {
      log(KLOG_SEVERE,0,"[MSGQ] %s: rule read(%i) - write(%i) = left(%i) broken for %x",
	  op, q->writenext, q->readnext, q->msg->count, q);
      logBackTrace(NULL);
    }
  }
  kSysUnlock(&q->lock);
#endif
}




group "koLib.share.kQueue" {

  //! creates a new message queue with a given amount of slots.
  kQueue* export("NEW") kmsgNew(int places, void *xbase, int xsize)
    {
      kQueue *me=new();
      enter(DBSYNC,"kQueue::kQueue");
      if (me && (me->left=ksemNew(places)) && (me->msg=ksemNew(0)) && 
	  (me->dat=(struct kMsg*)kalloc(KMEM_KERNEL,sizeof(struct kMsg)*places))) {
	me->readnext=0;
	me->writenext=0;
	me->places=places;
#ifdef __QUEUE_EXTENSION__
	me->xbase=xbase;
	me->xsize=xsize;
#endif
	me->mode=KMSG_LOCKWRITER;
      } else {
	if (me) {
	  if (me->left) ksemKill(me->left);
	  if (me->msg) ksemKill(me->msg);
	  kfree(me->dat);
	  free(me);
	}
	return xleave(kQueue*,NULL);
      }
      return xleave(kQueue*,me);
    }
  
  void export("KILL") kmsgKill(kQueue *q)
    {
      enter(DBSYNC,"kQueue::~kQueue");
      ksemKill(q->left);
      ksemKill(q->msg);
      kfree(q->dat);
      free(q);
      leave();
    }

  //! extract a message out of a queue.
  /*! the first available message of q is copied into target and 
   *  its slot is freed in q. If no message is available, then 
   *  the thread will sleep until a message arrives.
   */
  void export("get") kmsgGet(kQueue *q,struct kMsg *target, void *xitem)
    {
      enter(DBSYNC,"kQueue::get");
      sign("waiting a message");
      
      kmsgCheckInvariant(q,"<get>");
      ksemWait(q->msg);
      kSysLock(&(q->lock));
      
      sign("now reading message %i\n",q->readnext);
      *target=q->dat[q->readnext];
#ifdef __QUEUE_EXTENSION__
      if (xitem && q->xbase && q->xsize)
	memcpy(xitem,q->xbase+q->readnext*q->xsize,q->xsize);
#endif
      q->readnext=(q->readnext+1)%q->places;
      
      kSysUnlock(&(q->lock));
      sign("one place left in message queue\n");
      ksemSignal(q->left);
      kmsgCheckInvariant(q,"</get>");
      leave();
    }


  //! writes a message to a queue. 
  /*! The message content is copied into the queue. If no place
   *  is left, then we just wait for some place to be freed.
   *  optionnally, a queue extension can receive xitem at xbase[q]
   */
  void export("put") kmsgPut(kQueue *q,struct kMsg *message, void *xitem)
    {
      enter(DBSYNC,"kQueue::put");
      
      kmsgCheckInvariant(q, "<put>");
      
      sign("waiting an empty slot");
      
      if (q->mode==KMSG_LOCKWRITER) ksemWait(q->left);
      else if (!ksemTry(q->left)) {
	sign("access denied :(");
	seterrno(KERR_NOBLOCK);
	if (q->mode==KMSG_DROPNLOG) 
	  log(KLOG_WARNING,0,"Message for queue %x dropped: no more space in buffers",q);
	leave();
	return;
      }
      
      kSysLock(&(q->lock));
      
      sign("now writing message %i\n",q->writenext);
      q->dat[q->writenext]=*message;
#ifdef __QUEUE_EXTENSION__
      if (xitem && q->xbase && q->xsize)
	memcpy(q->xbase+q->writenext*q->xsize,xitem,q->xsize);
#endif
      q->writenext=(q->writenext+1)%q->places;
      
      kSysUnlock(&(q->lock));
      sign("one message dropped in queue\n");
      ksemSignal(q->msg);
      
      
      leave();
    }
  
}
