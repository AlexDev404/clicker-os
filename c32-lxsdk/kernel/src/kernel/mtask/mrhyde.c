/* -- slang -- */
/**************************************************************
 ** Mr Hyde -- the background executor ...                   **
 **----------------------------------------------------------**
 ** The so-called "Mr Hyde" is a system thread that  **
 ** can move in any address space to perform some actions .  **
 ** You ask it to do some actions by putting some messages in**
 ** its messages queue and it'll process them asap.          **
 **                                                          **
 ** New types of job can be registered dynamicly.            **
 **----------------------------------------------------------**
 ** Initial release : Pype - somewhere around xx.04.01       **
 ** Last change:                                             **
 ** pype - 28.01.04 : rewriten for explicit notification     **
 **************************************************************/
#include <sys/global.h>
#include <sys/kds.h>
#include <sys/process.h>
#define __SYS__SCHEDULER_DEFAULT_PREFIX(x) thread##x
#define __SYS__SCHEDULER_EVENTS_PREFIX(x) thread##x
#include <api/kthread.api>

#include <koLib/share.h>
#include <mem/paging.h>
#include <mem/stack.h>
#include <sys/display.h>
#include <x86/descrtbl.h>
#include "noexport.h"
#include <slang.h>

kQueue *mrHydeJobList;
kdsNamer *mrHydeJobs;

hydeJob* mrHydeDynamicRegistered[HYDE_MAXDYNJOBS];

//! semaphore for accessing hyde_internal_notifier :)
kOwnedSem *hyde_internal_lock;
//! hyde's internal semaphore for notification of HYDE_SYNC jobs
kSemaphore *hyde_internal_notifier;

kThread *mrHydeThread;


symbols group("ksyms")
     export("hydeRegisterJob")
int hydeRegisterJob(char *name,hydeJob *job)
{
  int i=0;
  enter(DBPROC,"mrHyde::registerJob");
  sign("system.mrhyde.jobs = %x\n",mrHydeJobs);
  if (!mrHydeJobs) {
    log(KLOG_ERROR,KERR_NOENT,"Registering a mrhyde job %s too early!",name);
  } else {
    i=kdsRegister(mrHydeJobs,name,KDS_SERIAL,kdsNil);
    if (!i) i=kdsLookup(mrHydeJobs,name,NULL).i;
    log(KLOG_LOG,0,"%s registered as job %i\n",name,i);
    if (i && i<HYDE_MAXDYNJOBS) mrHydeDynamicRegistered[i]=job;
    else i=0;
  }
  return intleave(i);
}

export("hydePostJob")
     //! post a job for MRHYDE. 
     /*! The operation defined by this job will be performed once mrhyde
      *  will be done with its previous tasks. If the caller set the
      *  notify bit for the called code, then the notify semaphore of the
      *  calling thread is added in the external data queue.
      *
      *  Notification semaphores are allocated on demand (i.e. by the first
      *  time the thread calls a job and asks for a notification.
      */
void hydePostJob(int code, void* d0, void* d1, void* d2, hydeContext *hc)
{
  struct kMsg m={code,{d0,d1,d2}};

  enter(DBSYNC,"hyde::postJob");
  switch((unsigned)hc) {
  case (unsigned)HYDE_NOWAIT:
    kmsgPut(mrHydeJobList,&m,NULL);
    break;
  case (unsigned)HYDE_SYNC:
    log(KLOG_DEBUG,0,"thread %x calls hyde in xpSYNC mode (notify=%x)",
	getSysGlocals()->thread->TSS_ID,hyde_internal_notifier);
    if (getSysGlocals()->thread==mrHydeThread) {
      logBackTrace(NULL);
      errlog(KLOG_SEVERE,KERR_PARAM,"mrHyde cannot submit SYNC jobs to itself");
    }
    kownWait(hyde_internal_lock);
    m.code|=HYDE_SIGNALWHENDONE;
    kmsgPut(mrHydeJobList,&m,&hyde_internal_notifier);
    ksemWait(hyde_internal_notifier);
    log(KLOG_DEBUG,0,"thread %x notified of hyde job completion",getSysGlocals()->thread);
    kownSignal(hyde_internal_lock);
    log(KLOG_DEBUG,0,"thread %x release SYNC access to hyde",getSysGlocals()->thread);
    break;
  default:
    m.code|=HYDE_SIGNALWHENDONE;
    hc->pending_ops++;
    kmsgPut(mrHydeJobList,&m,hc->notifier);
  }
  leave();
  return;
}

export("hydeWaitJobs")
     //! wait for asynchronous jobs to complete.
void hydeWaitJobs(hydeContext *hc)
{
  enter(DBSYNC,"mrhyde::waitJobs");
  if (getSysGlocals()->thread==mrHydeThread)
    errlog(KLOG_WARNING,KERR_PARAM,"mrHyde cannot wait jobs by itself");
  while(hc->pending_ops) {
    log(KLOG_DEBUG,0,"%i pending operations on %x...",
	hc->pending_ops, hc->notifier);
    ksemWait(hc->notifier);
    hc->pending_ops--;
  } 
  leave();
}

export("hydeUnregisterJob")
void hydeUnregisterJob(char *name)
{
  int i;
  i=kdsLookup(mrHydeJobs,name,NULL).i;
  if (i) {
    mrHydeDynamicRegistered[i]=NULL;
    kdsUnregister(mrHydeJobs,name);
  }
}
end
end

void hydeSaveContext(struct pcontext *pctx)
{
   pctx->pnfoptr=getSysGlocals()->thread->pnfo;
   pctx->pnfo=*(getSysGlocals()->thread->pnfo);
}

void hydeRestoreContext(struct pcontext *pctx)
{
   getSysGlocals()->thread->pnfo=pctx->pnfoptr;
   *(getSysGlocals()->thread->pnfo)=pctx->pnfo;
   setCurrTable(pctx->pnfo.ldt);
   getSysGlocals()->thread->ptrTss->ldt.raw=pctx->pnfo.ldt;

}


//---------------------------------------------------------------------------
//! hydeess mrHydeThread main loop
/*! The Mr Hyde is a microkernel thread that can move to any
 *  address space to execute specific operations
 *///------------------------------------------------------------------------
void mrHyde()
{
  int code;
  struct kMsg job;
  //  kMutex interrupts;
  kSemaphore *notify;
  log(KLOG_LOG,0,"Mr Hyde %Cready%C",CON_COLOR(15,0),CON_COLOR(7,0));
  while (1) {
    kmsgGet(mrHydeJobList,&job,&notify);
    code=job.code;

    //    kSysLock(&interrupts);
    enter(DBPROC,"mrhyde::loop");
    log(KLOG_DEBUG,0,"mrhyde received job %x {%x %x %x} notifier=%x\n",code,
	job.data[0],job.data[1],job.data[2],notify);
    switch(code&HYDE_MESSAGE) {
    case HYDE_KILLTHREAD:
      sign("mrHyde: killing thread %x in space %x",
	  job.data[1],job.data[0]);
      pgSwitchSpace((pgSpace*)(job.data[0]));

      log(KLOG_LOG,0,"terminating thread %x",((kThread*)(job.data[1]))->TSS_ID);
      threadTerminate((kThread*)(job.data[1]));
      break;

    default: {
      struct pcontext pctx;

      hydeSaveContext(&pctx);

      if (mrHydeDynamicRegistered[code&HYDE_MESSAGE]) {
	sign("transmitting request to dynamic register handler %x\n",
		mrHydeDynamicRegistered[code&HYDE_MESSAGE]);
	mrHydeDynamicRegistered[code&HYDE_MESSAGE](&job);
      } else {
	log(KLOG_WARNING,0,"unknown command %x to hyde manager",code);
      }

      hydeRestoreContext(&pctx);

      break;
    }
    }
    sign("job done. Considering notifying for %x (using %x)",code,notify);
    if (code&HYDE_SIGNALWHENDONE) {
      log(KLOG_DEBUG,0,"sending a completion notification to %x",notify);
      ksemSignal(notify);
    }
    leave();
    //    kSysUnlock(&interrupts);
  }
}


/**** modinit_h ****/

kStatus hydeInitJobs()
{
  enter(DBINIT,"Mr Hyde::init(jobs)");

  sign("registering well-known jobs...");
  kdsRegister(NULL,"system.mrhyde",KDS_SET,kdsNil);
  kdsRegister(_kds("system.mrhyde").set,"job-codes", KDS_SET, kdsNil);
  mrHydeJobs=kdsLookup(NULL,"system.mrhyde.job-codes",NULL).set;
  if (!mrHydeJobs) {
    log(KLOG_SEVERE,0,"Cannot create system.mrhyde.job-codes");
    error("Mr Hyde initialisation failure!");
  }
  
  
  if (kdsRegister(mrHydeJobs,"newSpace",KDS_SERIAL,kdsNil)
      !=HYDE_NEWSPACE ||
      kdsRegister(mrHydeJobs,"killSpace",KDS_SERIAL,kdsNil)
      !=HYDE_KILLSPACE
      || kdsRegister(mrHydeJobs,"killThread",KDS_SERIAL,kdsNil)
      !=HYDE_KILLTHREAD)
    return intleave(FAIL);
  else return intleave(SUCCESS);
}

//! the external queue of notifiers.
kSemaphore* notifiers[16];


/**** modinit_h ****/
kStatus hydeInit()
{
  kStatus ok=FAIL;
  stkInit stakInit={size:8192,minsize:2,0x10,0,
		    dpl:0,flags:STAK_MICROKERNEL};
  moClass *sysStak=moFindClass("systack");
  ktInit managerInit;


  enter(DBINIT,"MrHyde::init");
  sign("joblist for Mr Hyde :");

  hyde_internal_lock=kownNew();
  hyde_internal_notifier=ksemNew(0);

  if (!hyde_internal_lock || !hyde_internal_notifier) 
    errsign(0,"cannot create internal sems");
  
  mrHydeJobList=kmsgNew(16,notifiers,sizeof(kSemaphore*));
  sign("got %x\n",mrHydeJobList);

  sign("stack for Mr Hyde...");
  if (( managerInit.stack=sysStak->create(sysStak,&stakInit) )) {
    sign("got %x\n",managerInit.stack);
    sign("creating mrHydeThread");
    if (( mrHydeThread=threadCreate(NULL,mrHyde,
			       KT_STACK|KT_MAKECPUSTATE,&managerInit) )) {
      mrHydeThread->sg->dsp_buffer=(char*)kalloc(KMEM_KERNEL,257);
      threadActivate(mrHydeThread);
    }
    log(KLOG_LOG,0,"Mr Hyde task is %4x",mrHydeThread->TSS_ID);
    ok=SUCCESS;
  }
  ok=ok && kdsRegister(NULL,"system.mrhyde.queue",KDS_ATOMIC|KDSA_POINTER,
		       (kdsValue){ptr:mrHydeJobList});
  
  return intleave(ok);
}



/**** modinit ****
 {"Mr Hyde jobs",INIT_STAGE3|INIT_USES,hydeInitJobs},
 {"Mr Hyde",INIT_STAGE4|INIT_MISC,hydeInit},
*****************/

