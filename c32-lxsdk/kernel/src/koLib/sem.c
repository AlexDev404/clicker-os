/************************************************************
 ** Kernel semaphores                                      **
 **--------------------------------------------------------**
 ** A kMutex lock is used to guarantee coherency of the    **
 ** semaphore's internal datas.                            **
 **--------------------------------------------------------**
 ** Initial Release - Pype - 20.04.01                      **
 ** Last Change: Pype - 16.06.01 - non-blocking "wait".    **
 ************************************************************/
//#define __NO_DEBUG__
@plugin "symbols.pl","client.pl"
#include <sys/global.h>
#include <glocals.h>
#include <koLib/share.h>
#include <sys/kds.h>

client "sys.scheduler":default as thread;
//#define __SYS__SCHEDULER_DEFAULT_PREFIX(x) thread##x
//#include <api/kthread.api>


#ifdef __MULTIPROCESSOR_SUPPORT__
#error "not ready for multiprocessor platforms"
#endif

#define new() (kSemaphore*)kalloc(KMEM_KERNEL,sizeof(kSemaphore))
#define free(it) kfree(it)

//! Removes a thread from the semaphore waitqueue
kStatus ksemResume(kSemaphore *s,kThread *t)
{
  kStatus ok=FAIL;
  enter(DBSYNC,"kSemaphore::remove");
  kSysLock(&(s->lock));
  if ((t->stat & KT_STATEMASK) == KT_SLEEP) {
    kThread *p=t->prev,*n=t->next;
    if (n) n->prev=p;
    if (s->waiters==t) s->waiters=n;
    else p->next=n;
    log(KLOG_LOG,0,"killing: semaphore resume successful");
    ok=SUCCESS;
  }
  kSysUnlock(&(s->lock));
  leave();
  return ok;
}
//! Removes a thread from the semaphore waitqueue
kStatus kownResume(kOwnedSem *s,kThread *t)
{
  kStatus ok=FAIL;
  enter(DBSYNC,"kOwnedSem::remove");
  kSysLock(&(s->lock));
  if ((t->stat & KT_STATEMASK) == KT_SLEEP) {
    kThread *p=t->prev,*n=t->next;
    if (n) n->prev=p;
    if (s->waiters==t) s->waiters=n;
    else p->next=n;
    log(KLOG_LOG,0,"killing: ownedsem resume successful");
    ok=SUCCESS;
  }
  kSysUnlock(&(s->lock));
  leave();
  return ok;
}


group "koLib.share" {
  group "kSemaphore" {

  //---------------------------------------------------------------
  //! Wait on a semaphore
  /*! If the semaphore counter is still above 0, we just decrement
   *  it. Otherwise, the thread is put on the sem's waitqueue and 
   *  then we wait through a threadSuspend().
   *///------------------------------------------------------------
  void export("wait") ksemWait(kSemaphore *s)
    {
      enter(DBSYNC,"kSemaphore::wait");
      
      kSysLock(&(s->lock));
      sign("sem %x: count is %i\n",s,s->count);
      if (s->count>0) {
	s->count--;
	sign("sem %x: count is now %i\n",s,s->count);
	sign("thread %x got access ;)",kCurrentTask());
      } else {
	kThread *me=getSysGlocals()->thread;
	sign("waiting for semaphore %x",s);
	if (s->waiters) {
	  kThread *tail=s->waiters->prev;
	  tail->next=me;
	  me->prev=tail;
	  s->waiters->prev=me;
	} else {
	  me->prev=me;
	  s->waiters=me;
	}
	/* Because of the way kSysLock() is implemented on monoprocessor
	 * systems, there is no risk to suspend the task while it has a 
	 * lock if it doesn't use its lock after wake-up, but that it 
	 * still unlocks it. For multiprocessors, we should find something
	 * else.
	 */
	me->next=NULL;
	me->stat=(me->stat&~KT_STATEMASK)|KT_SLEEP;
	if (!me->waitItem) {
	  me->waitItem=s;
	  me->resume=(ktResumer*)ksemResume;
	}
	threadSuspend();
	me->waitItem=NULL;
	sign("thread %x resumed ;)",kCurrentTask());
      }
      kSysUnlock(&(s->lock));
      leave();
    }

  //! Trying to get a semaphore
  /*! If the semaphore reached 0, we don't sleep but rather
   *  return a FAIL.
   */
  kStatus export("try") ksemTry(kSemaphore *s)
    {
      kStatus ok=FAIL;
      enter(DBSYNC,"kSemaphore::try");
      
      kSysLock(&(s->lock));
      if (s->count>0) {
	s->count--;
	sign("sem %x: count is now %i\n",s,s->count);
	sign("thread %x got access ;)",kCurrentTask());
	ok=SUCCESS;
      }
      kSysUnlock(&(s->lock));
      return intleave(ok);
    }


  //--------------------------------------------------------------------------
  //! Releases a semaphore
  /*! If any thread is waiting for the semaphore, the first of them is waken.
   *  If no thread is waiting, we just increment the semaphore count
   *///-----------------------------------------------------------------------
  void export("signal") ksemSignal(kSemaphore *s)
    {
      enter(DBSYNC,"kSemaphore::signal");
      kSysLock(&(s->lock));
      
      if(s->waiters) {
	kThread *waked=s->waiters;
	sign("semaphore %x waking up thread %4x (next=%x)",
	     s,waked->TSS_ID,waked->next);
	s->waiters=waked->next;
	if (s->waiters) s->waiters->prev=waked->prev;
	threadActivate(waked);
	sign("%4x activated!",waked->TSS_ID);
      } else {
	s->count++;
	sign("count is now %i",s->count);
      }
      
      kSysUnlock(&(s->lock));
      leave();
    }
  


  //! builds a new kernel semaphore
  kSemaphore* export("NEW") ksemNew(int count)
    {
#undef __FAIL_LEAVE(x)
#define __FAIL_LEAVE(x) xleave(kSemaphore*,x);
      kSemaphore *me;
      enter(DBSYNC,"kSemaphore::kSemaphore");
      if(( me=new() )) {
	me->count=count;
	me->waiters=NULL;
      } else errsign(KERR_NOMEM,"not enough memory to create a new semaphore");
      return __FAIL_LEAVE(me);
    }


  //-------------------------------------------------------------------
  //! destroys a semaphore 
  /*! If threads are still waiting, they should receive a SYSCALL_ABORT
   *  event (but well, events aren't already implemented :(
   *///----------------------------------------------------------------
  void export("KILL") ksemKill(kSemaphore *me)
    {
      enter(DBSYNC,"kSemaphore::~kSemaphore");
      free(me);
      leave();
    }
  }

  group "kOwnedSem" {

#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(kOwnedSem*,x) //#
    kOwnedSem* //#!type
      export("NEW") kownNew()
      {
	kOwnedSem *me;
	enter(DBSYNC|DBALLOC,"kOwned::kOwned");
	if (( me=kalloc(KMEM_KERNEL,sizeof(kOwnedSem)) )){
	  me->owner=NULL;
	  me->waiters=NULL;
	  me->deep=0;
#ifdef __DEBUG__
	  me->pname=DbNam[getSysGlocals()->_DbTop-1];
	  me->holder=NULL;
#endif
	} else errlog(KLOG_SEVERE,KERR_NOMEM,"cannot create a new kOwned");
	return xleave(kOwnedSem*,me);
	
      }

    void export("KILL") kownKill(kOwnedSem* me)
      {
	enter(DBSYNC|DBALLOC,"kOwned::~kOwned");
	if (me) kfree(me);
	leave();
      }

    
    void export("wait") kownWait(kOwnedSem* s)
      {
	kThread *me=getSysGlocals()->thread;
	enter(DBSYNC,"kOwned::wait");
	
	kSysLock(&(s->lock));
	
	if (s->owner==me)
	  s->deep++;
	else {
	  if (s->owner) {
	    sign("waiting for semaphore %x",s);
#ifdef __DEBUG__
	    log(KLOG_DEBUG,0,"%x@%s will wait for %s hold by %x@%s",
		me,DbNam[getSysGlocals()->_DbTop-1],s->pname,s->owner,s->holder);
	    logBackTrace(NULL);
	    
#endif
	    if (s->waiters) {
	      kThread *tail=s->waiters->prev;
	      tail->next=me;
	      me->prev=tail;
	      s->waiters->prev=me;
	    } else {
	      me->prev=me;
	      s->waiters=me;
	    }
	    /* Because of the way kSysLock() is implemented on monoprocessor
	     * systems, there is no risk to suspend the task while it has a 
	     * lock if it doesn't use its lock after wake-up, but that it 
	     * still unlocks it. For multiprocessors, we should find something
	     * else.
	     */
	    me->next=NULL;
	    me->stat=(me->stat&~KT_STATEMASK)|KT_SLEEP;
	    if (!me->waitItem) {
	      me->waitItem=s;
	      me->resume=(ktResumer*)kownResume;
	    }
	    threadSuspend();
	    me->waitItem=NULL;
	    sign("thread %x resumed ;)",kCurrentTask());
	  }
	  s->owner=me;
#ifdef __DEBUG__
	  s->holder=DbNam[getSysGlocals()->_DbTop-1];
#endif
	  s->deep=0;
	}
	threadShield();
	kSysUnlock(&(s->lock));
	leave();
      }


    void export("signal") kownSignal(kOwnedSem* s)
      {
	
	enter(DBSYNC,"kOwned::signal");
	kSysLock(&(s->lock));
	
	if (s->deep) s->deep--;
	else {
	  if(s->waiters) {
	    kThread *waked=s->waiters;    
	    sign("semaphore %x waking up thread %4x (next=%x)",
		 s,waked->TSS_ID,waked->next);
	    s->waiters=waked->next;
	    if (s->waiters) s->waiters->prev=waked->prev;
	    threadActivate(waked);
	    sign("%4x activated!",waked->TSS_ID);
	  } else s->owner=NULL;
	}
	threadUnshield();
	kSysUnlock(&(s->lock));
	leave();
      }
  }
}
