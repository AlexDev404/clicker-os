/* -- slang -- */
/************************************************************************
 ** process manipulations functions                                    **
 **--------------------------------------------------------------------**
 ** PID service : for adding / removing / looking for PIDs             **
 ** Proc management : create , destroy , etc. process                  **
 ** As all those services has no meaning without address space (which  **
 ** is a module) and userlevel support (which is another module), we   **
 ** moved the code into a module too .                                 **
 **--------------------------------------------------------------------**
 ** Initial Release : pype - 11.2.2 - took it out of microkernel       **
 ** Last Change :                                                      **
 ***********************************************************************/

#include <api/kernel.api>

#define __IMPLEMENTS_PROCESS
#include <sys/global.h>
#include <sys/kvars.h>
#include <sys/thread.h>
#include <koLib/share.h>
#include <mem/paging.h>
#include <mem/stack.h>
#include <sys/display.h>
#include <x86/descrtbl.h>
#include <koLib/cursor.h>
#include <sys/resource.h>

#define __NO_SYMBOLS__
#define __SYS__PROCESS_PIDTABLE_PREFIX(x) pid##x
#include <api/process.api>
#undef __NO_SYMBOLS__

#include <slang.h>

typedef void (postjobType)(int,void*,void*,void*);

#define avlNew setAvlClass.new
#define avlMap setAvlClass.map


kPid lastpid=1;

kProcess* procTable[MAXPID];


server("silly-pid-provider","sys.process")
implements("pidTable")
//! gives a new PID
     /*! we simply use a counter, when it reaches table size, then it's over:
      *  you can't get more PIDs.
      *  That's silly but that's the way it is ...
      */
method("newPid") _genPid(void *s, struct pid_new_msg *m)
{
  if (lastpid<MAXPID)
    m->pid=lastpid++;
  else {
    seterrno(PERR_NOPID);
    m->pid=0;
  }
  return KDSE_OK;
}

//! insert a process structure in the process table
/*! we expect the PID to be given too. 
 */
method("storeProcess") _storeProc(void *s, struct pid_store_msg *m)
{
  procTable[m->pid]=m->proc;
  return KDSE_OK;
}

//! use to enumerate valid PIDs.
/*! give me a PID and i will return you the next valid PID.
 *  repeated calls will let you sweep the pid table.
 *  for free, we also do give you the kProcess structure that goes
 *  with that PID...
 *
 */
method("enumerate") _enumeratePids(void *s,struct pid_enumerate_msg *m)
{
  kPid i;

  enter(DBPROC|DBMISC,"pid::enum");
  sign("starting enumeration at pid %i",m->pid);
  for (i=m->pid+1;i<MAXPID && procTable[i]==NULL;i++) sign("(%i)",i);
  if (i<MAXPID) {
    sign("found\n valid process %x with pid %i\n",procTable[i],i);
    m->pid=i; m->proc=procTable[i];
  }
  else {
    sign("nope\n");
    m->pid=-1; m->proc=NULL;
  }
  leave();
  return KDSE_OK;
}

//! you give me a PID, i return you a kProcess.
method("lookup") _lookupPid(void *s, struct pid_lookup_msg *m)
{
  m->proc=procTable[m->pid];
  return KDSE_OK;
}
end
_open_ _pidOpen()
{
  procTable[1]=&sysProcess;
  lastpid++;
  return SUCCESS;
}
end


#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(kProcess*,x)
//! creates a new process descriptor.
/*! get a new PID (using the current PID server), initialises all
 *  status fields, select the target address space (NULL means
 *  pgCurrSpace), sets up parent process, start a new (empty)
 *  threads tree and then store the binding (pid, kProcess)
 *  No resource segment is allocated yet, and we copy the LDT, data
 *  and code segments from the parent process.
 *
 *  \param name: the printname for that process. will be truncated to 
 *    16 characters. Need not to be unique.
 *  \param space: the address space on which we're working. If null, 
 *    the current address space is used as default value.
 *  \param flgs: flags telling 
 */
symbols group("ksyms.proc")
export("create")
kProcess *procCreate(struct pgSpace *space, char *name,kProcFlags flgs)
{
  kProcess *newProc;
  int namelen;
  kPid pid;
  enter(DBPROC,"process::process");

  namelen=strlen(name);
  sign("allocating memory for process descriptor:");
  newProc=(kProcess*)kalloc(KMEM_KERNEL,sizeof(kProcess));
  if (!newProc) errsign(KERR_NOMEM,"no more kernel memory");
  memset(newProc,0,sizeof(kProcess));
  sign("kProcess@%x\n",newProc);

  sign("requesting a new PID\n");
  if (!(pid=pidNew())) {
     sign("ooops. no more pids :(");
     kfree(newProc);
     return xleave(kProcess*,NULL);
  }

  sign("initialising kProcess structure...\n");
  *newProc=(kProcess){
	pid:pid,
	tid_counter:1,
	nbthreads:0,
	flags:flgs,
	stat:KPROC_BUILDING,
	space:space?:pgCurrSpace(),
	parent:getSysGlocals()->thread->pnfo,
  };
  newProc->ldt=newProc->parent->ldt;
  newProc->defCode=newProc->parent->defCode;
  newProc->defData=newProc->parent->defData;

  newProc->cpuState=kalloc(KMEM_KERNEL,sizeof(arch_CpuState)*(cpuCount));
  {
    int cpu;
    for (cpu=0;cpu<cpuCount;cpu++) {
      newProc->cpuState[cpu]=(arch_CpuState){NULL,0};
    }
  }

  sign("creating threads tree");
  newProc->threads=avlNew(sizeof(kThread),sizeof(word),setWordCompare);
  memcpy(newProc->progname,name,namelen>16?16:namelen);

  sign("storing PID");
  pidStore(newProc->pid,newProc);

  return xleave(kProcess*,newProc);
}

export("setClass")
//! Defines the credits given by the system to the process
/*! such credits include
 *  - how much slots are allocated in the new LDT
 *  - how much slots will be present in the kResource
 *  - how much CPUs can be used by the process simultaneously
 *  etc.
 */

kStatus procSetClass(kProcess *pnfo, struct kProcessClass *clss)
{
  kresSegment *segres=NULL;
  enter(DBPROC,"process::setclass");

  sign("preparing process structure.\n");
  if (clss->ldt_size)
    pnfo->ldt=createLdt(clss->ldt_size);
  pnfo->flags=clss->flags;

  if (clss->kres_size) {
    sign("creating resources segment");
    anykey();
    segres=kresSegmentCtor(clss->kres_size);
    pnfo->resources=segres;
  }

  {
    int cpu;
    for (cpu=0;cpu<cpuCount &&
	(!clss->max_threads || (cpu<clss->max_threads));cpu++) {
      threadContext(pnfo,pnfo->cpuState+cpu,clss->tss_extension);
    }
  }
  pnfo->stat=KPROC_RUNNING;
  return intleave(SUCCESS);
}



export("lastChance")
//! do the default cleanup for a process.
/*! we let it in ksyms.* so that custom lastchance() function can
 *  call it as a default case.
 *  NOTE: we *know* this function is called *within* mrHyde job, 
 *  so we won't use the HYDE_SYNC but rather HYDE_NESTED to carry
 *  out jobs :-)
 */
kStatus procLastChance(kProcess *tokill)
{
  avlcursor_object *c;
  kThread **t;
  kThread *tt;
  int i;

  enter(DBPROC,"proc::lastchance");

  sign("forcing current process=%x\n",tokill);
  getSysGlocals()->thread->pnfo=tokill;

  sign("forcing no-zombies flag\n");
  tokill->flags|=KPROC_DONTKEEPZOMBIES;

  sign("killing all threads:");
  c=(avlcursor_object*)avlMap(tokill->threads);

  t=(kThread**)kalloc(KMEM_KERNEL,tokill->nbthreads*sizeof(kThread*));

  sign("getting a array of threads");
  for (tt=(kThread *)c->_class->move(c,SET_SEEKBOF),i=0;
	i<tokill->nbthreads;
	tt=(kThread *)c->_class->move(c,SET_SEEKNEXT),i++) {
	t[i]=tt;
	sign(".");
  }
  sign("done\n");
  anykey();

  for(i=0;i<tokill->nbthreads;i++) {

     sign("[%x",t[i]->id);
     anykey();
     threadKill(t[i]->id,HYDE_NESTED);
     sign("]");

  }

  tokill->stat=KPROC_KILLED;

  sign("releasing threads array\n");
  anykey();
  kfree(t);

  sign("%i remaining threads\n",tokill->nbthreads);
  if (tokill->nbthreads) {
    log(KLOG_LOG,0,"%i remaining threads. Process kill cancelled",tokill->nbthreads);
    return intleave(FAIL);
  }

  sign("releasing all resources\n");
  anykey();
  kresSegmentDtor();

  sign("process cleaned\n");
  log(KLOG_LOG,0,"ready to terminate process %i",tokill->pid);

  return intleave(SUCCESS/*FAIL*/);

}

export("kill")
//! destroys a given process.
/*! this function takes care of checking the process and 
 *  releases LDT and kProcess once mrHyde() has completed
 *  the address space creation.
 *  Those last steps will only be taken if no threads are left.
 */
kStatus procKill(kProcess* proc, procKillLastChanceFct *lc)
{
  enter(DBPROC,"proc::kill");
  if (!proc || proc == &sysProcess)
    errlog(KLOG_ERROR,KERR_PARAM,"refusing to kill process %x\n",proc);
  proc->stat=KPROC_KILLING;
  proc->lastchance=lc?lc:procLastChance;
  sign("sending PROC_KILLSPACE back\n");
  hydePostJob(HYDE_KILLSPACE,proc,lc?:procLastChance,(void*)proc->pid,
	      HYDE_SYNC);
  
  if (proc->stat == KPROC_KILLED && proc->nbthreads == 0) {
    if (sysProcess.ldt!=proc->ldt) {
      sign("releasing LDT %x\n",proc->ldt);
      segFree(0,proc->ldt);
    } else sign("cowardly refusing to release system LDT\n");
    
    sign("releasing PID\n");
    anykey();
    pidStore(proc->pid,NULL);
    
    sign("releasing proc descriptor\n");
    anykey();
    kfree(proc);
  }    

  return intleave(SUCCESS);
}

end
end
#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)
