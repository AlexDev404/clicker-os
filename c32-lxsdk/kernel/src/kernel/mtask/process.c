/************************************************************************
 ** process manipulations functions                                    **
 **--------------------------------------------------------------------**
 ** procNewThread : Add a thread in the process set                    **
 ** procRemoveThread : Removes a thread from this set                  **
 ** procFindThread : finds the thread position from its TSS            **
 **--------------------------------------------------------------------**
 ** the "ProcManager" thread can execute important operations that     **
 ** would not have been possible otherwise. It has the ability to move **
 ** from one address space to another at will... Should name it Q ;)   **
 **--------------------------------------------------------------------**
 ** Initial Release : pype - 04.05.01                                  **
 ** Last Change : pype - 27.06.01 - change the thread state to zombie  **
 **                        in procRemoveThread                         **
 ** pype - 14.11.01 - added a service for managing PIDtable.           **
 ** pype - 11.02.02 - PID management and process operations moved to   **
 **         the "user" module.                                         **
 ** pype - 14.06.02 - keep KT_OWNERTSS flags when killing.             **
 ** pype - 28.01.04 : transfer hydeContext along threadKill, etc.      **
 ** pype - 08.06.04 - reducing the size of syslocked-regions in rmth   **
 ***********************************************************************/
@plugin "symbols.pl","client.pl"
#define __PROCESS_NO_SYMBOLS__
#include <sys/global.h>

using "sys.process":pidTable as pid;

#include <sys/thread.h>
#include <koLib/share.h>
#include <mem/paging.h>
#include <mem/stack.h>
#include <sys/display.h>
#include <koLib/cursor.h>
#include <x86/descrtbl.h>

#include "noexport.h"



//int setWordCompare(void* key1, void* key2);

group "ksyms" {
  kProcess export("sysProcess") sysProcess={
    pid:1,
    progname:"C32 microkernel",
    flags:KPROC_KERNAL|KPROC_DONTKEEPZOMBIES,
    stat:KPROC_RUNNING,
    defData:KERNEL_DATA_SEG,
    defCode:KERNEL_CODE_SEG,
    threads:NULL,
    events:NULL,
  };
}

server "sys.process" {
  implements pidTable {
    method newPid(void* s, message m) {
      return KDSE_NOIMP;
    }
    method storeProcess(void* s, message m) {
      return KDSE_NOIMP;
    }
    method enumerate(void* s, message m) {
      return KDSE_NOIMP;
    }
    method lookup(void* s, message m) {
      return KDSE_NOIMP;
    }
  }
}

kStatus procCheckGroup(kPid pid, kPid grp) 
{
  enter(DBPROC,"process::checkgroup");
  
  if (pid&KPID_MODEMASK) 
    errsign(PERR_BADPID,"procCheckGroup called with complex PID argument");
  switch(grp&KPID_MODEMASK) {
  case KPID_SINGLE:
    return intleave(pid==grp);
  default:
    errlog(KLOG_WARNING,PERR_BADPID,"procCheckGroup cannot handle group %x",grp);
  }
}


//! registers a new thread in the process' threads set
void procNewThread(kProcess *proc ,kThread *thread)
{
  enter(DBPROC,"process::newThread");
  kSysLock(&proc->lock);
  proc->stat=KPROC_BUILDING;
  if (!avlAdd(proc->threads,thread,NULL))
    log(KLOG_ERROR,0,"Cannot register thread %x in process %x!"
	" check %x is not null",thread,proc,proc->threads);
  else proc->nbthreads++;
  proc->stat=KPROC_RUNNING;
  kSysUnlock(&proc->lock);
  leave();
}




//----------------------------------------------------------------
//! removes a thread from the process set
/*! the thread is put in the zombies threads set, except if 
 *  the KPROC_DONTKEEPZOMBIES flag is set.
 *  This function should also give process resources hlod by 
 *  the thread (among others, event handlers)
 *  
 *  \param proc: process that owns the thread
 *  \param id:  dying thread identifier
 *  \param self: 1 if the thread to be killed is the current thread
 *
 *  Note that if the process is currently KPROC_KILLED, the last
 *  thread will trigger a PROC_KILLPROCESS message to ProcMan
 *///-------------------------------------------------------------
kStatus procRemoveThread(kProcess *proc, word id, byte self, hydeContext *hc)
{
  kThread *th;
  enter(DBPROC,"process::removeThread");


  kSysLock(&proc->lock);
  sign("removing thread %x...",id);
  if (( th=(kThread*)avlDel(proc->threads,&id) )) {
    sign("done\n");
    proc->nbthreads--;
  }
  kSysUnlock(&proc->lock);


  if (th) {
    /* insert here thread resources management */

    /* Destroying the TSS and removing the thread from active list
       is delegated to the caller */
    th->stat=KT_ZOMBIE|(th->stat&KT_TSSOWNER);
    if (proc->flags & KPROC_DONTKEEPZOMBIES) {
      if (self) {
	sign("delegating thread %4x termination to process manager.",th->id);
	anykey();
	hydePostJob(HYDE_KILLTHREAD,pgCurrSpace(),th,NULL,hc);
      }
      else threadTerminate(th);
    } else {
      sign("new zombie thread.\n");
      anykey();
      kSysLock(&proc->lock);
      th->next=proc->zombies;
      proc->zombies=th;
      kSysUnlock(&proc->lock);
      /* insert the emission of a "ZOMBIE" event to the process */
    }
    if (proc->stat==KPROC_KILLED && proc->nbthreads==0) {
      sign("sending HYDE_KILLPROCESS back\n");
      anykey();
      hydePostJob(HYDE_KILLSPACE,proc,proc->lastchance,(void*) proc->pid,hc);
    }

  } else errsign(KERR_NOENT,"No such thread !");
  return intleave(SUCCESS);
}


kThread *procFindThread(kProcess *proc, word id)
{
  enter(DBPROC,"process::findThread");
  return xleave(kThread*,avlFind((proc)->threads,&id));
}

//client("sys.process","pidTable") pidClient;

