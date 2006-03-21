/**************************************************************
 ** Mr Hyde -- the background executor ...                   **
 **----------------------------------------------------------**
 ** The so-called "Mr Hyde" is a system thread that          **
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
@plugin "client.pl","symbols.pl"
#include <sys/global.h>
#include <sys/kds.h>
#include <sys/process.h>

extern client "sys.scheduler":events as thread;

#include <koLib/share.h>
#include <mem/paging.h>
#include <mem/stack.h>
#include <sys/display.h>
#include <x86/descrtbl.h>
#include "noexport.h"


kQueue *mrHydeJobList;
kdsNamer *mrHydeJobs;

hydeJob* mrHydeDynamicRegistered[HYDE_MAXDYNJOBS];

//! semaphore for accessing hyde_internal_notifier :)
//kOwnedSem *hyde_internal_lock;
//! hyde's internal semaphore for notification of HYDE_SYNC jobs
//kSemaphore *hyde_internal_notifier;

kThread *mrHydeThread;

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

static kStatus hydeInvoke(int code, struct kMsg *job)
{
  struct pcontext pctx;
  kStatus ok=FAIL;
  hydeSaveContext(&pctx);
  
  if (mrHydeDynamicRegistered[code&HYDE_MESSAGE]) {
    sign("transmitting request to dynamic register handler %x\n",
	 mrHydeDynamicRegistered[code&HYDE_MESSAGE]);
    ok=mrHydeDynamicRegistered[code&HYDE_MESSAGE](job);
  } else {
    log(KLOG_WARNING,0,"unknown command %x to hyde manager",code);
  }
  
  hydeRestoreContext(&pctx);
  return ok;
}


group "ksyms" {
  
int export("hydeRegisterJob") hydeRegisterJob(char *name,hydeJob *job)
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


     //! post a job for MRHYDE. 
     /*! The operation defined by this job will be performed once mrhyde
      *  will be done with its previous tasks. If the caller set the
      *  notify bit for the called code, then the notify semaphore of the
      *  calling thread is added in the external data queue.
      *
      *  Notification semaphores are allocated on demand (i.e. by the first
      *  time the thread calls a job and asks for a notification.
      */
kStatus export("hydePostJob") hydePostJob(int code, void* d0, void* d1, void* d2, hydeContext *hc)
{
  struct kMsg m={code,{d0,d1,d2}};
  kStatus ok=SUCCESS;

  enter(DBSYNC,"hyde::postJob");
  switch((unsigned)hc) {
  case (unsigned)HYDE_NOWAIT:
    kmsgPut(mrHydeJobList,&m,NULL);
    break;
  case (unsigned)HYDE_SYNC: {
    kThread *th=getSysGlocals()->thread;
    kPort port=kpDefault();
    struct _Msg reply;

    log(KLOG_DEBUG,0,"thread %x calls hyde: SYNC@%i", th->TSS_ID,port);
    if (th==mrHydeThread) {
      logBackTrace(NULL);
      errlog(KLOG_SEVERE,KERR_PARAM,"mrHyde can't submit SYNC jobs to itself");
    }
    m.code|=HYDE_SIGNALWHENDONE;
    kmsgPut(mrHydeJobList,&m,&port);
    kpReceive(port,&reply);
    log(KLOG_DEBUG,0,"thread %x notified of hyde job completion (%i)",getSysGlocals()->thread,reply.data[0]);
    ok=reply.data[0];
    seterrno(reply.data[1]);
    break;
  }
  case (unsigned)HYDE_NESTED: {
    hydeInvoke(code,&m);
    break;
  }
  default:
    m.code|=HYDE_SIGNALWHENDONE;
    hc->pending_ops++;
    kmsgPut(mrHydeJobList,&m,&hc->notifier);
  }
  return intleave(ok);
}


//! wait for asynchronous jobs to complete.
kStatus export("hydeWaitJobs") hydeWaitJobs(hydeContext *hc)
{
  struct _Msg reply;
  enter(DBSYNC,"mrhyde::waitJobs");
  if (getSysGlocals()->thread==mrHydeThread)
    errlog(KLOG_WARNING,KERR_PARAM,"mrHyde cannot wait jobs by itself");
  while(hc->pending_ops) {
    log(KLOG_DEBUG,0,"%i pending operations on %i...",
	hc->pending_ops, hc->notifier);
    kpReceive(hc->notifier,&reply);
    hc->pending_ops--;
  } 
  return intleave(SUCCESS);
}


void export("hydeUnregisterJob") hydeUnregisterJob(char *name)
{
  int i;
  i=kdsLookup(mrHydeJobs,name,NULL).i;
  if (i) {
    mrHydeDynamicRegistered[i]=NULL;
    kdsUnregister(mrHydeJobs,name);
  }
}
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
  kPort notify;
  log(KLOG_LOG,0,"Mr Hyde %Cready%C",CON_COLOR(15,0),CON_COLOR(7,0));
  getSysGlocals()->thread->pname="Hyde";
  while (1) {
    kAction action;
    struct cpuTrackState abort;
    kStatus ok=FAIL;
    kmsgGet(mrHydeJobList,&job,&notify);
    code=job.code;

    enter(DBPROC,"mrhyde::loop");
    kSetAction(&action,"mrhyde job");
    kaStep("mrhyde received job %x {%x %x %x} notifier=%x\n",code,
	job.data[0],job.data[1],job.data[2],notify);
    if (kaCatch(&action, &abort)) {
      log(KLOG_SEVERE,0,"oops .. need to recover mrhyde loop");
    } else {
      ok=hydeInvoke(code, &job);
      
      kaStep("job done (%i). Considering notifying for %x (using %x)",ok,code,notify);
      if (code&HYDE_SIGNALWHENDONE) {
	struct _Msg reply={code:0,data:{ok,geterrno(),job.code}};
	kaStep("sending a completion notification to %x",notify);
	kpSend(notify,&reply);
      }
    }
    kCompleteAction();
    leave();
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
    errsign(0,"error assigning common jobs");
  
  hydeRegisterJob("killThread",killThreadJob);


  return intleave(SUCCESS);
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

  /*
    hyde_internal_lock=kownNew();
    hyde_internal_notifier=ksemNew(0);
    
    if (!hyde_internal_lock || !hyde_internal_notifier) 
    errsign(0,"cannot create internal sems");
  */

  mrHydeJobList=kmsgNew(16,notifiers,sizeof(kPort));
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

