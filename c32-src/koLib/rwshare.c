/* -- slang -- */
/*****************************************************************
 ** READ/WRITE access policer (sharer)                          **
 **-------------------------------------------------------------**
 ** GOAL: solve access conflict when many threads want to access**
 **       the same resource. We allow any number of simultaneous**
 **      "readers" (provided they don't need mutual exclusion   **
 **       between them), but if a thread want to have a "write" **
 **       access (to modify the object), he must be alone!      **
 ** ----------------------------------------------------------- **
 **   This implementation should prevent starvation (i.e. a     **
 **   reader or writer thread will always finally get the access**
 **   it required)                                              **
 **-------------------------------------------------------------**
 ** Initial release: Kris&Pype (Chiffres2000)                   **
 ** Last change : Pype (about april 2001): resume on kill attemp**
 ****************************************************************/
//#define __NO_DEBUG__
#include <sys/global.h>
#include <sys/thread.h>
#include <koLib/share.h>
#include <koLib/monitor.h>
#include <slang.h>


void readEpilog(struct rwStatus *rws);
//! what should we do if an waiting reader is killed ?
/*! If we want the reader thread to be killable, then we should
 *  put this function as the "resume method" for the thread".
 *  Another possible way doing things is to declare the thread 
 *  as "shielded" during the read (kill will be deferred)
 */
rwReadResume(struct rwStatus *rws, struct kThread *th)
{
  kStatus ok=FAIL;
  enter(DBSYNC,"readwait suspended!");
  monEnter(rws->mon);
  if (ksemResume(&(rws->okread.sem),th)) {
	log(KLOG_LOG,0,"a reader (%4x) has been killed!",th->TSS_ID);
	rws->okread.cnt--;
	ok=SUCCESS;
  }
  monLeave(rws->mon);
  leave();
  return ok;
}

//! what should we do if an active reader is killed ?
/*! same problem if the thread has entered the read mode.
 *  see rwReadResume comments for enlightenments.
 */
rwActiveReaderResume(struct rwStatus *rws, struct kThread *th)
{
  kStatus ok=FAIL;
  enter(DBSYNC,"readwait suspended!");
  if (ksemResume(&(rws->okread.sem),th)) {
	log(KLOG_LOG,0,"an active reader (%4x) has been killed!",th->TSS_ID);
  readEpilog(rws);

  ok=SUCCESS;
  } else monLeave(rws->mon);
  leave();
  return ok;
}

//! What should be do if a waiting writer is killed ?
rwWriteResume(struct rwStatus *rws, struct kThread *th)
{
  kStatus ok=FAIL;
  enter(DBSYNC,"writewait suspended!");
  monEnter(rws->mon);
  if (ksemResume(&(rws->okwrite.sem),th)) {
	log(KLOG_LOG,0,"a writer (%4x) has been killed!",th->TSS_ID);
	rws->okwrite.cnt--;
	ok=SUCCESS;
  }
  monLeave(rws->mon);
  leave();
  return ok;
}


//=== READERS/WRITERS ==============================================
//! Get read access to the shared object
//==================================================================
void readProlog(struct rwStatus *rws)
{
  enter(DBSYNC,"want to read");
  if (!rws) {
#ifdef __PARANOIA__
	logBackTrace(NULL);
#endif
  } else {
    monEnter(rws->mon);
    sign("%i readers, %i pending readers, %i writers, %i pending writers\n",
    rws->readers,rws->okread.cnt,rws->writing,rws->okwrite.cnt);
    if (rws->writing || condPending(&(rws->okwrite))) {
	struct kThread *me=getSysGlocals()->thread;
	sign("waiting read-access");
	me->waitItem=rws;
	me->resume=(ktResumer*)rwReadResume;
	condWait(rws->mon,&(rws->okread));
    }
    sign("got it!");
    rws->readers++;
    if (condPending(&(rws->okread)))
	condSignalAndLeave(rws->mon,&(rws->okread));
    else monLeave(rws->mon);
  }
  leave();
}


//! release access to shared object (we had a read lock)

void readEpilog(struct rwStatus *rws)
{
  enter(DBSYNC,"read over");
  if (rws) {
    struct kThread *me=getSysGlocals()->thread;
    me->resume=(ktResumer*)rwActiveReaderResume;
    me->waitItem=rws;
    monEnter(rws->mon);
    rws->readers--;
    if (!rws->readers)
      condSignalAndLeave(rws->mon,&(rws->okwrite));
    else monLeave(rws->mon);
  }
  leave();
}


//! get a write lock on a shared object
void writeProlog(struct rwStatus *rws)
{
  enter (DBSYNC,"want to write");
  if (rws) {
  monEnter(rws->mon);
  sign("%i readers, %i pending readers, %i writers, %i pending writers\n",
	  rws->readers,rws->okread.cnt,rws->writing,rws->okwrite.cnt);
  if (rws->readers || rws->writing) {
    struct kThread *me=getSysGlocals()->thread;
    sign("waiting write acces\n");
    me->waitItem=rws;
    me->resume=(ktResumer*)rwWriteResume;
    condWait(rws->mon,&(rws->okwrite));
  }
  sign("GOT IT!");
  rws->writing=getSysGlocals()->thread->TSS_ID;
  monLeave(rws->mon);
  }
  leave();
}


//! release the write lock we got
void writeEpilog(struct rwStatus *rws)
{
  enter(DBSYNC,"write over");
  if (rws) {
  monEnter(rws->mon);
  rws->writing=0;
  if (condPending(&(rws->okread)))
    condSignalAndLeave(rws->mon,&(rws->okread));
  else condSignalAndLeave(rws->mon,&(rws->okwrite));
  }
  leave();
}

symbols
group("koLib.share")
     export("read-write")
struct rwshare_class rwclass;
end
end



//! initializes the access sharing of an object
/*! note that we can't use "log" here because LOG uses reader/writers
 * to performs its inline kdsInvoque :)
 * Also note that you shouldn't use an uninitialised sharer !!
 *///================================================================
void rwsInit(struct rwStatus *rws)
{
  enter(DBSYNC,"reader-writer status init");
  if (rws) {
  rws->mon=ksemNew(1);
  condInit(&(rws->okread));
  condInit(&(rws->okwrite));
  if (!rws->mon) error("no control semaphore");
  if (!rws->okread.sem) error("no read semaphore");
  if (!rws->okwrite.sem) error("no write semaphore");
  rws->_class=&rwclass;
  rws->readers=0;
  rws->writing=0;
  sign("control: %x, read : %x, write: %x\n",rws->mon,rws->okread.sem,
	rws->okwrite.sem);
  }
  leave();
}

struct rwshare_class rwclass={
       readProlog,readEpilog,writeProlog,writeEpilog,rwsInit
};

