/* -- slang -- */
/**************************************************************
 ** Process Manager                                          **
 **----------------------------------------------------------**
 ** The so-called "process manager" is a system thread that  **
 ** can move in any address space to perform some actions .  **
 ** You ask it to do some actions by putting some messages in**
 ** its messages queue and it'll process them asap.          **
 **                                                          **
 ** New types of job can be registered dynamicly.            **
 **----------------------------------------------------------**
 ** Initial release : Pype - somewhere around xx.04.01       **
 **************************************************************/
#include <sys/global.h>
#include <sys/kds.h>
#include <sys/process.h>
#include <sys/thread.h>
#include <koLib/share.h>
#include <mem/paging.h>
#include <mem/stack.h>
#include <sys/display.h>
#include <x86/descrtbl.h>

#include <slang.h>
kQueue *procManagerJobList;
kdsNamer *procManagerJobs;

pmJob* procManagerDynamicRegistered[PROC_MAXDYNJOBS];

symbols group("ksyms")
     export("procRegisterJob")
int procRegisterJob(char *name,pmJob *job)
{
  int i=0;
  enter(DBPROC,"procManager::registerJob");
  sign("system.procman.jobs = %x\n",procManagerJobs);
  if (!procManagerJobs) {
    log(KLOG_ERROR,KERR_NOENT,"Registering a procman job %s too early!",name);
  } else {
    i=kdsRegister(procManagerJobs,name,KDS_SERIAL,kdsNil);
    if (!i) i=kdsLookup(procManagerJobs,name,NULL).i;
    log(KLOG_LOG,0,"%s registered as job %i\n",name,i);
    if (i && i<PROC_MAXDYNJOBS) procManagerDynamicRegistered[i]=job;
    else i=0;
  }
  return intleave(i);
}

export("procPostJob")
     //! post a job for PROCMAN. 
     /*! The operation defined by this job will be performed once procman
      *  will be done with its previous tasks. If the caller set the
      *  notify bit for the called code, then the notify semaphore of the
      *  calling thread is added in the external data queue.
      *
      *  Notification semaphores are allocated on demand (i.e. by the first
      *  time the thread calls a job and asks for a notification.
      */
procPostJob(int code, void* d0, void* d1, void* d2)
{
  struct kMsg m={code,{d0,d1,d2}};
  sysGlocals *sg=getSysGlocals();
  int notify=bitGet(sg->pending_ops_mask,code&PROC_MESSAGE);
  kSemaphore *notifier=NULL;
  if (notify) {
    m.code|=PROC_SIGNALWHENDONE;
    notifier = sg->pending_ops;
    if (!notifier) { 
      notifier=ksemNew(0);
      sg->pending_ops=notifier;
      sg->pending_ops_count++;
    }
  }
  kmsgPut(procManagerJobList,&m,notifier);
}

export("procWaitJobs")
     //! wait for asynchronous jobs to complete.
void procWaitJobs()
{
  sysGlocals *sg=getSysGlocals();
  enter(DBSYNC,"procman::waitJobs");
  while(sg->pending_ops_count) {
    log(KLOG_DEBUG,0,"%i pending operations on %x...",
	sg->pending_ops_count, sg->pending_ops);
    ksemWait(sg->pending_ops);
    sg->pending_ops_count--;
  } 
  leave();
}

export("procUnregisterJob")
procUnregisterJob(char *name)
{
  int i;
  i=kdsLookup(procManagerJobs,name,NULL).i;
  if (i) {
    procManagerDynamicRegistered[i]=NULL;
    kdsUnregister(procManagerJobs,name);
  }
}
end
end

procSaveContext(struct pcontext *pctx)
{
   pctx->pnfoptr=getSysGlocals()->thread->pnfo;
   pctx->pnfo=*(getSysGlocals()->thread->pnfo);
}

procRestoreContext(struct pcontext *pctx)
{
   getSysGlocals()->thread->pnfo=pctx->pnfoptr;
   *(getSysGlocals()->thread->pnfo)=pctx->pnfo;
   setCurrTable(pctx->pnfo.ldt);
   getSysGlocals()->thread->ptrTss->ldt.raw=pctx->pnfo.ldt;

}


//---------------------------------------------------------------------------
//! process manager main loop
/*! The process manager is a microkernel thread that can move to any
 *  address space to execute specific operations
 *///------------------------------------------------------------------------
void procManager()
{
  struct kMsg job;
  kSemaphore *notify;
  log(KLOG_LOG,0,"Process Manager %Cready%C",CON_COLOR(15,0),CON_COLOR(7,0));
  while (1) {
    kmsgGet(procManagerJobList,&job,&notify);
    enter(DBPROC,"procman::loop");
    sign("procman received job %x\n",job.code);
    switch(job.code&PROC_MESSAGE) {
    case PROC_KILLTHREAD:
      sign("procManager: killing thread %x in space %x",
	  job.data[1],job.data[0]);
      pgSwitchSpace((pgSpace*)(job.data[0]));

      log(KLOG_LOG,0,"terminating thread %x",((kThread*)(job.data[1]))->TSS_ID);
      threadTerminate((kThread*)(job.data[1]));
      break;
    default: {
      struct pcontext pctx;
      procSaveContext(&pctx);
      if (procManagerDynamicRegistered[job.code&PROC_MESSAGE]) {
	sign("transmitting request to dynamic register handler %x\n",
		procManagerDynamicRegistered[job.code&PROC_MESSAGE]);
	procManagerDynamicRegistered[job.code&PROC_MESSAGE](&job);
      } else {
	log(KLOG_WARNING,0,"unknown command %x to proc manager",job.code);
      }
      procRestoreContext(&pctx);
      break;
    }
      if (job.code&PROC_SIGNALWHENDONE) {
	log(KLOG_DEBUG,0,"sending a completion notification to %x",notify);
	ksemSignal(notify);
      }
    leave();
  }
  }
}

/**** modinit_h ****/

kStatus procInitJobs()
{
  enter(DBINIT,"process manager::init(jobs)");

  sign("registering well-known jobs...");
  kdsRegister(NULL,"system.procman",KDS_SET,kdsNil);
  kdsRegister(_kds("system.procman").set,"job-codes", KDS_SET, kdsNil);
  procManagerJobs=kdsLookup(NULL,"system.procman.job-codes",NULL).set;
  if (!procManagerJobs) {
    log(KLOG_SEVERE,0,"Cannot create system.procman.job-codes");
    error("process manager initialisation failure!");
  }
  
  
  if (kdsRegister(procManagerJobs,"newProcess",KDS_SERIAL,kdsNil)
      !=PROC_NEWPROCESS ||
      kdsRegister(procManagerJobs,"killProcess",KDS_SERIAL,kdsNil)
      !=PROC_KILLPROCESS
      || kdsRegister(procManagerJobs,"killThread",KDS_SERIAL,kdsNil)
      !=PROC_KILLTHREAD)
    return intleave(FAIL);
  else return intleave(SUCCESS);
}

//! the external queue of notifiers.
kSemaphore* notifiers[16];

/**** modinit_h ****/
kStatus procInit()
{
  stkInit stakInit={size:8192,minsize:2,0x10,0,
		    dpl:0,flags:STAK_MICROKERNEL};
  moClass *sysStak=moFindClass(((kid32){name:"SSTK"}).id);
  ktInit managerInit;
  kThread *manager;

  enter(DBINIT,"process::init");
  sign("joblist for process manager :");
  
  procManagerJobList=kmsgNew(16,notifiers,sizeof(kSemaphore*));
  sign("got %x\n",procManagerJobList);

  sign("stack for process manager...");
  if (managerInit.stack=sysStak->new(sysStak,&stakInit)) {
    sign("got %x\n",managerInit.stack);
    sign("creating manager Thread");
    if (manager=threadCreate(NULL,procManager,
			     KT_STACK|KT_MAKECPUSTATE,&managerInit)) {
      manager->sg->dsp_buffer=(char*)kalloc(KMEM_KERNEL,257);
      threadActivate(manager);
    }
    log(KLOG_LOG,0,"Process manager task is %4x",manager->TSS_ID);
  }
  kdsRegister(NULL,"system.procman.queue",KDS_ATOMIC|KDSA_POINTER,
	      (kdsValue){ptr:procManagerJobList});
  
  return intleave(SUCCESS);
}



/**** modinit ****
 {"process manager jobs",INIT_STAGE3|INIT_USES,procInitJobs},
 {"process manager",INIT_STAGE4|INIT_MISC,procInit},
*****************/

