/***********************************************************************
 ** Threads Management                                                **
 **-------------------------------------------------------------------**
 ** Building/Destroying threads                                       **
 ** Also contains code for building/initialising stacks and glocal    **
 **  variables.                                                       **
 **-------------------------------------------------------------------**
 ** Initial Release : Pype - 09.04.01                                 **
 ** Last Change : Pype - 15.04.01 : use SSTK for kernel stacks.       **
 ** Pype - 18.06.01 : shielding also protects a thread from himself   **
 ** Pype - 27.06.01 : tss selector destruction moved to threadTerminate*
 ** Pype - 28.06.01 : added "system.templates.thread.default"         **
 ** PYpe - 18.03.01 : glocal structure is wiped at allocation         **
 ** Pype - 08.06.02 : turned to XLR8 extension.                       **
 ** Pype - 01.12.03 : memobj --> moclass conversion.                  **
 ** Pype - 26.04.04 : DoubleFault & InvalidTSS -> crashtask           **
 ** Last Debug :                                                      **
 ** Pype - 09.07.01 - thread->glocals really refers to glocal block   **
 ** pype - 03.10.01 - (_segLimit(tss->ss0.raw)- ... ); parenthesed    **
 ** Pype - 23.12.01 - The crash task's stack is now in microkernel    **
 ** pype - 29.09.02 - The deletion was removing GTD entry #thread_id  **
 ** pype - 02.02.04 - procRemoveThread() invoked even when not OWNER  **
 ** pype - 25.03.05 - improving resistance of CrashTask               **
 ***********************************************************************/
@plugin "client.pl","symbols.pl","error.pl"
#include <sys/global.h>
#include <sys/process.h>
#include <mem/paging.h>

client "sys.scheduler":events as thread;

#include <mem/moclass.h>
#include <x86/descrtbl.h>
#include <mem/stack.h>
#include <sys/display.h>
#include <sys/interrpt.h>
#include "noexport.h"

#include <sys/kvars.h>


#ifndef __IA32__
#error "no thread support for this architecture :("
#endif

#undef DBTSS
#define DBTSS DBPROC

int setWordCompare(void* key1, void* key2);


//! default stack size for the different priviledge levels.
int defStackSize[]={8192,16384,65536,65536};

//! this is the initialisation thread. Has pid=1 and tid=1.
kThread sysThread;

//! this is the microkernel's own process.
/*! threads like module manager, log or swap daemon will run in this process
 *  (pid=1). It doesn't stand zombies, though. 
 * \kds: ksyms.sysProcess
 */
extern kProcess sysProcess;



kMutex trashLock; //!< lock for trash task use.
kThread *crashThread;


/**********************************************************************
 **   THREADS MANAGEMENT
 **********************************************************************/

//---------------------------------------------------------------------
//! Builds an empty TSS
/*! Allocates needed memory and wipes it. Ask for a global selector
 *  and links it to the TSS
 *///------------------------------------------------------------------
word _getTss(ia32Tss **target,int extra)
{
  ia32Tss *me;
  word sel;
  enter(DBTSS|DBMISC,"thread::getTss");
  sign("allocating memory... ");
  me=(ia32Tss*)kalloc(KMEM_KERNEL,sizeof(ia32Tss)+extra);
  if (me) {
    memset(me,0,sizeof(ia32Tss)+extra);
    sign("%x\n",me);
    sign("requesting a gdt selector... ");
    if (( sel=segSelect(0) )) {
      sign("got %x...",sel);
      if(segSet(0,sel,IATYPE_TSS,l2a(me),
		sizeof(ia32Tss)+extra,IAFLAG_GRAN1B)) {
	sign("set!\n");
	*target=me;
	sign("unlocking...\n");
	segUnlock(0,sel);
	anykey();
	return intleave(sel);
      } 
      segFree(0,sel);
    }
    kfree(me);
  }
  return intleave(0);
}

//----------------------------------------------------------------------
//! Initializes the TSS structure with given parameters.
/*! This includes:
 *  - copying PDBR (for paging) from the process informations
 *  - segment registers (except stack registers)
 *  - flags
 *  - local descriptor table
 *///-------------------------------------------------------------------
void _prepareTss(ia32Tss *tss, kProcess *pnfo, int present, ktInit *params)
{
  word ds,cs;
  enter(DBTSS|DBMISC,"thread::_prepareTss");
  tss->cr3=pnfo->space->pdbr_copy;
  tss->eflags=IA32_INITFLAGS|IA32_INTERRUPT;
  cs=(present & KT_CODE)?params->codesel:pnfo->defCode;
  ds=(present & KT_DATA)?params->datasel:pnfo->defData;
  tss->cs.raw=cs;
  tss->ds.raw=ds;  tss->es.raw=ds;  tss->fs.raw=ds;  tss->gs.raw=ds;
  tss->ldt.raw=pnfo->ldt;
  anykey();
  leave();
}

//! frees a TSS segment
void _freeTss(word sel, void* ptr)
{
  enter(DBTSS|DBMISC,"thread::_freeTss");
  segFree(0,sel);
  kfree(ptr);
  anykey();
  leave();
}

//! free the stack object (delegated to the memory class).
void _freeStack(stkObject *stack)
{  
  enter(DBTSS|DBMISC,"thread::_freeStack");
  if (stack) {
    moClass *c=(moClass*)moWhichClass(stack);
    sign("killing stack %x (class %x)\n",stack,c);
    if (c) c->destroy(c,(moObject*)stack);
  }
  leave();
}




/**********************************************************************
 **  STACK MANAGEMENT
 **********************************************************************/

//---------------------------------------------------------------------
//! Builds the thread main stack
/*! \param t: TSS structure for that thread
 *  \param params: thread building parameters. We will use the data
 *       segment and stack size
 *  \param pnfo: context informations (the process).
 *  \param stakClass: memory object class for stacks
 *  \param tpl: thread priviledge level (for normal code)
 *
 *  Two approachs are possible for stack building:
 *  - either the stack is already provided as a memory object (params->stack)
 *    and we only have to get the parameters (ss & esp) back
 *  - or we build a new memory object from the process & parameters infos
 *///------------------------------------------------------------------
static stkObject* _makeStack(kCpuCtx *ctx, int present, ktInit *params,
			    kProcess *pnfo, moClass *stakClass,int tpl)
{
  stkObject *ustack;
  enter(DBTSS|DBSUB,"thread::thread.getStacks");
  
  if (present & KT_STACK) {
    sign("using explicit stack mo@%x",params->stack);
    anykey();
    if (!(ustack=(stkObject*)params->stack)) err(KERR_PARAM);
  } else {
    stkInit sp;
    sign("creating a new stack...");
    anykey();
    sp.size=(present & KT_STACKSIZE)?params->stacksize:
      defStackSize[pnfo->flags&KPROC_LEVEL];
    sp.minsize=(present & KT_STACKMINSIZE)?params->minsize:(sp.size>>12);
    sp.dataseg=(present & KT_DATA)?params->datasel:pnfo->defData;
    sp.ldt=pnfo->ldt;
    sp.dpl=tpl*IATYPE_DPL1;
    sp.flags=0;
    sign("params: size=%x, ldt=%x, dpl=%x",sp.size,sp.dataseg,sp.ldt,sp.dpl);
    anykey();
    if (!tpl) stakClass=moFindClass("systack");
    ustack=(stkObject*)stakClass->create(stakClass,&sp);
    sign("%x\n",ustack);
    anykey();
  }
  if (ustack) {
    word ss;

    sign("writing stack parameters into TSS...\n");
    anykey();
    ss=ustack->selector;
    ctx->ss.raw=ss;
    /* note: we could use  _segLimit(ss)&0xfffffffc, but it would not
     * work with expand-down stacks like "kernel" ones
     */
    ctx->esp=(ustack->base-segGetBase(ss))+ustack->size-4;
  } else return xleave(NULL);
  return xleave(ustack);
}

//------------------------------------------------------------------------
//! Builds the kernel stack for this thread
/*! That stack will be used for exception and interrupt management. 
 *  It is stored in ss0:esp0.
 *  It's only necessary if the thread is not at level 0 :)
 *///---------------------------------------------------------------------
static stkObject *_makeSysStack(kCpuCtx *ctx, kProcess *pnfo) 
{
  stkInit sp;
  stkObject *stack;
  moClass *stakClass=moFindClass("systack");
  word ss;

  enter(DBTSS|DBSUB,"thread::make system stack");
  sp=(stkInit){65536,65536,USS,pnfo->ldt,IATYPE_DPL0};
  sign("creating new system stack...");
  anykey();
  stack=(stkObject*)stakClass->create(stakClass,&sp);
  ss=stack->selector;
  sign("ss=%x",ss);
  ctx->ss0.raw=ss;
  ctx->esp0=(dword)a2l(stack->base+stack->size-4);
  sign("limit is %x",ctx->esp0);
  anykey();
  return xleave(stack);
}

#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)

//---------------------------------------------------------------------
//! Allocates space for GLOCAL variables
/*! \param sbot: address of the bottom-of-stack word.
 *  The bottom-of-stack word is kept for architectures that need
 *  address conversion between stack and datas. The next two words
 *  will be used as pointers to "glocals" and "sysGlocals" blocks.
 *///------------------------------------------------------------------
void _stackPrepare(kThread *t, kProcess *pnfo,ktFlags present, ktInit *params)
{
  dword glocals;
  dword offset;
  kCpuCtx *ctx=&(t->cpuState);
  struct kGlocalsPointers *gp;

  enter(DBTSS|DBMISC,"thread::_stackPrepare");
  sign("initialising user-stack... (%x:%x)\n",ctx->ss.raw,ctx->esp);
  anykey();
  glocals=ctx->esp-8-sizeof(kGlocals);
  if (present & KT_GLOCALSIZE) glocals-=params->glocalsize;
  sign("glocals : %x bytes from %x\n",
       sizeof(kGlocals)+((present & KT_GLOCALSIZE)?params->glocalsize:0),
       glocals);
  anykey();
  if (ctx->ss0.raw) {
    sign("two separate stacks!\n");
    poke(ctx->ss.raw,(void*)ctx->esp,0);
    poke(ctx->ss.raw,(void*)ctx->esp-4,glocals);

    ctx->esp=glocals-4;
    sign("new sp = %x\n",ctx->esp);
    /** watch out! stack->base is not the same value as segGetBase !! */
    offset=segGetBase(ctx->ss.raw) - segGetBase(ctx->ss0.raw);
    sign("user stack offset=%x",offset);
    sign("initializing system-stack (%x:%x)...\n",ctx->ss0.raw,ctx->esp0);
    anykey();
    gp=(struct kGlocalsPointers*)
	(_segLimit(ctx->ss0.raw)-sizeof(struct kGlocalsPointers)+1);
	/* added parentheses at line up */
    sign("glocal pointers @ %x",gp);
    gp->__stackAlign=0;
    gp->__gloc=(kGlocals*)(offset+glocals);
    /** gp was buggy 'glocals' before */
    gp->__sys=((sysGlocals*)gp)-1;
    // just make sure it is wiped out ;)
    sysGlocalsInit(gp->__sys,t,pnfo->space);
    
    ctx->esp0-=(12+sizeof(sysGlocals));

    sign("done\n");
    anykey();
  } else {
    sign("single stack.\n");
    sign("setting system glocals on the stack...\n");
    anykey();

    gp=(struct kGlocalsPointers*)
	(_segLimit(ctx->ss.raw)-sizeof(struct kGlocalsPointers)+1);

    sign("glocals pointers @ %x\n",gp);
    gp->__stackAlign=0;
    gp->__gloc=(kGlocals*)glocals;
    gp->__sys=((sysGlocals*)glocals)-1;
    sign("system glocals @ %x\n",gp->__sys);
    // just make sure it is wiped out ;)
    sysGlocalsInit(gp->__sys,t,pnfo->space);

    ctx->esp=glocals-sizeof(sysGlocals)-4;
    ctx->ss0=ctx->ss;
    ctx->esp0=ctx->esp;
    sign("done\n");
    anykey();
  }
    /**/
    t->glocals=gp->__gloc;
    t->sg=gp->__sys;
    /**/
  leave();
}

//---------------------------------------------------------------------
//! computes priority level for the thread
/*! We use the priority level from the code segment
 *///------------------------------------------------------------------
static int _threadLevel(kProcess *pnfo, ktFlags present, ktInit *params)
{
  word code;
  word ar;
  byte ok;
  enter(DBTSS|DBMISC,"thread::level");
  code=(present & KT_CODE)?params->codesel:pnfo->defCode;
  sign("code segment=%x, ldt=%x",code,currtable());
  anykey();
  asm volatile("lar %2,%0;setz %1":"=r"(ar),"=r"(ok):"g"(code));
  sign("ar=%x\n",ar);
  anykey();
  return intleave(ok?((ar>>13)&3):-1);
}

//---------------------------------------------------------------------------
//! Sets up entry point for regular thread. 
/*! Warning, this relies on the structure of control.asm:stack_switch code.
 *  We create a stack frame that fakes the calling of a system call, so that
 *  the first thing the thread will do is leaving the switch interrupt and 
 *  go back to its entry point ...
 *///------------------------------------------------------------------------
static void _threadSetupEntry(kThread *me, void* entry, int tpl,
			 kProcess *pnfo, int present, ktInit *params)
{
  dword* sp=(dword*) me->cpuState.esp;
  int i;
  enter(DBTSS|DBMISC,"thread::setupEntry");
  if (tpl) {
    word ds=(present & KT_DATA)?params->datasel:pnfo->defData;
    sign("preparing kernel->user mode return\n");
    sp=(dword*)me->cpuState.esp0;

    *(--sp)=me->cpuState.ss.raw|tpl;
    *(--sp)=me->cpuState.esp;
    *(--sp)=IA32_INITFLAGS|IA32_INTERRUPT;
    *(--sp)=((present & KT_CODE)?params->codesel:pnfo->defCode)|tpl;
    *(--sp)=(dword)entry;     // iretd
    *(--sp)=0;                // pop ebp
    sp=sp-8;                  // popad
    for (i=0;i<3;i++) *(--sp)=ds|tpl;    // pop ds,es,gs
    entry=processIrqEnd;
    me->cpuState.ss=me->cpuState.ss0;
  }
  /* we assume we have a kernel stack aligned on the datasegment. */
  sign("preparing core->kernel return\n");
  *(--sp)=(dword)entry;   /* sets up the return address to the entry point */
  *(--sp)=0;              /* starts with a nul %ebp value */
  *(--sp)=IA32_INITFLAGS|IA32_INTERRUPT; /* stores the flags */
  *(--sp)=0;              /* FS selector will be null */
  sp=sp-8;        /* skip 8 values for generic registers (should be null). */
  me->cpuState.esp=(dword) sp;
  sign("final esp value = %x\n",me->cpuState.esp);
  anykey();
  leave();
}




/****************************************************************************
 ** SPI THREADS
 ****************************************************************************/
group "ksyms.thread" {

     //-----------------------------------------------------------------------
     //! allows a process to request a new execution context (TSS)
     /*! \param pnfo: the informations about the process
      *  \param to: where to store informations about the allocated process
      *  \param extra: ask for extra space in TSS ?
      *///--------------------------------------------------------------------
     

kStatus export("context") threadContext(kProcess *pnfo, arch_CpuState *to, int extra)
{
  int tpl;
  enter(DBTSS,"thread::context");
  if ((tpl=_threadLevel(pnfo,0,NULL))==-1)
    errsign(KTE_CODE,"cannot retrieve privilege level");
  pnfo->defCode|=tpl;
  pnfo->defData|=tpl;
  if (!(to->sel=_getTss(&(to->ptr),extra))) {
    errsign(KTE_TSS,"cannot allocate TSS selector");
  } else {
    sign("got %x\n",to->sel);
    _prepareTss(to->ptr,pnfo,0,NULL);
  }
  return intleave(SUCCESS);
}

     
//---------------------------------------------------------------------------
//! Builds a new thread
/*! \param pnfo: informations structure from the host process.
 *  \param entry: process entry point
 *  \param present: tells which parameters are present in the params structure
 *
 *  We build a thread descriptor (kThread), and the TSS 
 *  we initialize its esp, ss, eip, cr3 and ldt
 *
 *///-- TODO ----------------------------------------------------------------
 /* Correct the resource free to take effective stack classes in account.
  *------------------------------------------------------------------------*/
kThread* export("create") threadCreate(kProcess *pnfo,void *entry, ktFlags present,
		      ktInit *params)
{
  word tss;
  ia32Tss *tssptr;
  kCpuCtx ctx={};

  int tpl;
  stkObject *ustack=NULL,*sstack=NULL;
  moClass *stakClass=moFindClass("stack");
  kThread *me;

  enter(DBTSS,"thread::thread");
  if (!pnfo) pnfo=getSysGlocals()->thread->pnfo;
  if (!stakClass)
    errlog(KLOG_SEVERE,KERR_NOENT,"no stak memory class present!");

  sign("o detecting thread privilege level...");
  if ((tpl=_threadLevel(pnfo,present,params))==-1)
    errsign(KTE_CODE,"cannot retrieve privilege level");

  sign("%i\no allocating memory for kThread...",tpl);
  if (!(me=kalloc(KMEM_KERNEL,sizeof(kThread)))) err(KERR_NOMEM);
  if (present & KT_MAKECPUSTATE) {
    sign("got %x\no requesting a tss...",me);
    if (!(tss=_getTss(&tssptr,0))) {
      seterrno(KTE_TSS);
      goto fail;
    } else {
      sign("got %x\n",tss);
      _prepareTss(tssptr,pnfo,present,params);
      tssptr->eip=(dword)entry;
    }
  } else {
    tssptr=NULL;
    tss=0;
  }

  sign("o creating main stack...");
  if (!(ustack=_makeStack(&ctx,present,params,pnfo,stakClass,tpl)))
    goto fail;
  sign("ok (%x)\n",ustack);
  if (tpl) {
    sign("o creating system-stack...");
    if (!(sstack=_makeSysStack(&ctx,pnfo))) goto fail;
    me->cpuState.ss.ia.rpl=tpl;
    sign("ok (%x)\n",sstack);
  } else sign("- no system-stack needed ;)\n");

  sign("initialising kThread structure...\n");
  anykey();
  *me=(kThread){
    pid:pnfo->pid,
    id:pnfo->tid_counter++,
    stack:ustack->selector,
    ptrTss:tssptr,
    cpuState:ctx,
    TSS_ID:tss,
    stat:KT_BUILDING,
    ustack:(moObject*)ustack,
    sstack:(moObject*)sstack,
    pnfo:pnfo,
    replyPort:NIL_KPORT,
  };

  sign("preparing stacks...");
  _stackPrepare(me,pnfo,present,params);
  if (!me->sg || !me->sg->space) {
    log(KLOG_ERROR,0,"thread %x without address space (curr=%x)\n"
	"reference process %x has space %x",me, pgCurrSpace(),pnfo,pnfo->space);
    fatal("trying to create a thread without address space!");
  }

  if (present & KT_MAKECPUSTATE) {
    me->stat|=KT_TSSOWNER;
    sign("filling TSS with thread context\n");
    kRestoreCpuCtx(tssptr,&(me->cpuState));

    tssptr->regs.esp=me->cpuState.esp;
    tssptr->ss.raw=me->cpuState.ss.raw;

    sign("adjusting privileges...");
    tssptr->cs.ia.rpl=tpl;
    tssptr->ss.ia.rpl=tpl;
    tssptr->ds.ia.rpl=tpl;
    tssptr->es.ia.rpl=tpl;
    tssptr->fs.ia.rpl=tpl;
    tssptr->gs.ia.rpl=tpl;
  } else {
    _threadSetupEntry(me,entry,tpl,pnfo,present,params);
  }

  if (!me->cpuState.ss0.raw ||
	me->cpuState.ss.raw != me->cpuState.ss0.raw) {
    sign("we should have a stack %x instead of %x",
	 me->cpuState.ss.raw, me->cpuState.ss0.raw);
    fatal("we should have a stack");
  }
  sign("ok\n");
  sign("inserting thread into process...");
  procNewThread(pnfo,me);
  anykey();


  /***
   ** pre-allocate the display buffer to avoid race conditions on
   ** thread initialisation.
   ***/
  me->sg->dsp_buffer=(char *)kalloc(KMEM_USER,257);
  me->sg->dsp_ptr=1;
  sign("allocated display buffer %x",me->sg->dsp_buffer);
  anykey();
  return xleave(me);

 fail:
  sign("undo...");
  anykey();
  _freeStack(ustack);
  _freeStack(sstack);
  if (tss) _freeTss(tss,tssptr);
  if (me) kfree(me);
  leave();
  return NULL;
}


void export("shield") threadShield()
{
  kThread *me=getSysGlocals()->thread;
  me->shield++;
}


void export("unshield") threadUnshield()
{
  kThread *me=getSysGlocals()->thread;
  me->shield--;
  if (me->shield==0) {
   if (me->stat & KT_KILLING) {
      sign("no more shield, stat=%2x: self-kill",me->stat);
      threadKill(0,HYDE_NOWAIT);
   }
  }
}


#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)

static kStatus _kill_other(kThread *th, hydeContext *hc)
{
  kProcess *proc=getSysGlocals()->thread->pnfo;

  enter(DBTSS|DBSUB,"thread::killother");
  sign("current = %x\n",getSysGlocals()->thread->id);
  sign("killing remote thread %x @ %x (stat=%2x) shield=%2x\n",
       th->id,th,th->stat,th->shield);
  anykey();
  
  if (th->shield) {
    /** 'shielded' thread cannot be killed at the moment. we tag them 'killing'
     *   and expect self-destruction as soon as their shield level will reach 0
     */
    threadSetFlag(th,KT_KILLING);
    log(KLOG_DEBUG,0,"deferred kill.(stat=%2x)",th->stat);
    return intleave(SUCCESS);
  } 


  sign("suspending remote thread...\n");
  switch (th->stat & KT_STATEMASK) {
  case KT_URGENT:
  case KT_RUNNING:
    /** thread that are currently running cannot be killed safely either.
     *   we just tag them aswell.
     */
    log(KLOG_DEBUG,0,"cannot interrupt running task %4x (stat=%2x), deferring\n",th->id,th->stat);
    threadSetFlag(th,KT_KILLING);
    anykey();
    return intleave(SUCCESS);
  case KT_READY:
    /** the thread is just scheduled, but not running. We suspend it and then
     *  we'll kill it ;)
     */
    threadSuspendAny(th);
    anykey();
    break;
  case KT_SLEEP:
    /** the thread is asleep on some synchronization object. the 'resume' function
     *   is invoked (so that synchronizer object state is updated) and then we'll kill
     */
    sign("killing suspended task: waitItem=%x resume=%x next=%x prev=%x",
	th->waitItem,th->resume,th->next,th->prev);
    if (th->waitItem) th->resume(th->waitItem,th);
    else {
      log(KLOG_DEBUG,0,"didn't work. Deferring kill.\n");
      threadSetFlag(th,KT_KILLING);
      return intleave(SUCCESS);
    }
    break;
  default: log(KLOG_DEBUG,0,"dunno what to do (state=%2x)\n",th->stat);
    break;
  }
  sign("ready to remove the thread %4x...\n",th->id);
  anykey();
  
  if (th->stat&KT_TSSOWNER) {
    int tss=th->TSS_ID;
    if (procRemoveThread(proc,th->id,0,hc)) {
      sign("freeing gdt entry %x\n",tss);
      anykey();
      segFree(0,tss);
      sign("done.\n");
    } else return intleave(FAIL);
  } else {
    sign("not owner : TSS will remain.\n");
    if (!procRemoveThread(proc,th->id,0,hc)) return intleave(FAIL);
  }
  return intleave(SUCCESS);
}




static kStatus _kill_self(kThread *th, hydeContext *hc)
{
  kProcess *proc=getSysGlocals()->thread->pnfo;

  enter(DBTSS|DBSUB,"thread::killself");

  if (th->shield) {
    threadSetFlag(th,KT_KILLING);
    sign("deferred kill.(stat=%2x)",th->stat);
    return intleave(SUCCESS);
  } else {
    sign("task %x : self-killing", th->id);
    anykey();
    kSysLock(&trashLock);
    if (!(th->stat & KT_TSSOWNER)) {
      ((ia32_descriptor*)_segGet(th->TSS_ID,0))->any.type=IATYPE_TSS;
    } else {
      kUseTrashTask();
    }
    if (procRemoveThread(proc,th->id,1,hc)) {
      
    }
    threadSuspend();
    kSysUnlock(&trashLock);
  }
  return intleave(SUCCESS);
}



     //-----------------------------------------------------------------------
     //! Deletes the thread.
     /*! The thread is put in a zombie list for its process. This list will
      *  be flushed when the process exits or by calling procDiscardZombies.
      *  We can kill another thread that the current thread, but only if they
      *  both belong to the same process.
      *  Note that the latter condition is automatically checked as we use
      *  the process' thread set to retrieve the kThread from tssid (so if
      *  we're in the bad process, we just won't find the thread :)
      *///--------------------------------------------------------------------
kStatus export("kill") threadKill(threadID_t id,hydeContext *hc)
{
  kProcess *proc=getSysGlocals()->thread->pnfo;

  enter(DBTSS,"thread::kill");
  if (!id) return intleave(_kill_self(getSysGlocals()->thread,hc));
  else {
    kThread* th=procFindThread(proc,id);
    if (!(th))
      errlog(KLOG_SEVERE,KERR_NOENT,"Cannot find out thread %4x",id);
    else return intleave(_kill_other(th,hc));
  }

  return intleave(SUCCESS);
}


     //! No-way-back destruction of a thread.
     /*! We release stacks, TSS datas and thread descriptor
      *  remark: we can't call this from the dying thread. 
      */
void export("terminate") threadTerminate(kThread *me)
{
  enter(DBTSS,"thread::~thread");
  if (me->sg->dsp_buffer) kfree(me->sg->dsp_buffer);
  if (me->sg->userSegments) kfree(me->sg->userSegments);

  sign("killing stacks\n");
  _freeStack((stkObject*)me->ustack);
  _freeStack((stkObject*)me->sstack);
  // THIS SHOULD ONLY BE DONE IF THREAD OWNS THE TSS
  if (me->TSS_ID && (me->stat & KT_TSSOWNER)) {
    sign("killing selector %x\n",me->TSS_ID);
    segFree(0,me->TSS_ID);
    kfree(me->ptrTss);
  }
  sign("releasing thread descriptor.\n");
  kfree(me);

  sign("nothing left.\n");
  leave();
}
}

#include <sys/sos.h>
#include <sys/sched.h>
static void _crashTask()
{
  ia32Tss *crashed;
  int i=0;
  unsigned *dump;
  SOS_show(2);
  log(KLOG_PANIC,0,"CRASH TASK ACTIVATED BY %4x",crashThread->ptrTss->back.raw);
  crashed=a2l(segGetBase(crashThread->ptrTss->back.raw));
  dump=(unsigned*) crashed;
  

  log(KLOG_LOG,0,"cr3=%x, ldt=%4x\n",crashed->cr3,crashed->ldt.raw);
  log(KLOG_LOG,0,"cs=%4x, eip = %x, ss=%4x, esp=%x\n"
		 "stack limit = %x",
	crashed->cs.raw,crashed->eip,crashed->ss.raw,crashed->regs.esp,
	segGetSize(crashed->ss.raw));
  //  logBackTrace(crashed->regs.ebp);
  //  SOS_crash();
  kprint("faulty TSS: ");
  for (i=0;i<26;i++) 
    kprint("[%i] %x",i,dump[i]);
  

  /* warning: we need a way to prevent switching to occur again! */
  sysDispatcher.queue=NULL;
  sysDispatcher.quantum=-1;

  asm("sti");
  while(1) {
    asm("hlt");
  }
}

extern int nestedexc;

//! try to recover a system crash
/*! If we see that the crashed process is NOT the kernel process,
 *  then we simply kill the faulty thread and log the event.
 *  else we just can halt the system (SOS-dependent)
 */
void threadCrashRecovery()
{
  threadID_t id = getSysGlocals()->thread->id;
  kPid pid = getSysGlocals()->thread->pid;
//  if uncommented, the system will allow any threadRecoveries. Else
//  it will stop after NESTED_EXCEPTION_THRESHOLD.
//  nestedexc--;

  if(pid) {
	log(KLOG_PANIC,0,"crash-recovery: killing thread %4x (pid %i)",
		id,pid);
	threadSuspend();
  } else {
	SOS_crash();
  }
}

kStatus killThreadJob(struct kMsg *job) {
  pgSpace *spc=(pgSpace*)(job->data[0]);
  kThread *thr=(kThread*)(job->data[1]);
  sign("mrHyde: killing thread %x in space %x",thr,spc);
  if (spc!=pgCurrSpace()) pgSwitchSpace(spc);
  log(KLOG_LOG,0,"terminating thread %4x:%4x",thr->pid,thr->TSS_ID);
  threadTerminate(thr);
  return FAIL; // will *never* return ;)
}

//---------------------------------------------------------------------
//! Initialisation of the threads system.
/*! Prepare the TSS of initilisator thread (0x38), write actual values
 *  of descriptor tables, address spaces, system stacks, and all other
 *  static resources of the TSS
 *  We also initialize thread and process structures
 *///------------------------------------------------------------------

/**** modinit_h ****/
kStatus threadInit()
{

  stkInit stakInit={size:8192,minsize:2,0x10,0,
		    dpl:0,flags:STAK_MICROKERNEL};
  moClass *sysStak=moFindClass("systack");
  ktInit crashInit;

  ia32Tss *t;
  sysGlocals *sg;
  enter(DBINIT,"thread::init");

  if (!sysStak) {
     kprint("found no memory class for systack");
     return intleave(FAIL);
  }
	  
  t=a2l(segGetBase(kCurrentTask()));
  sign("system TSS:%x located @ %x",kCurrentTask(),t);
  t->cr3=pgGetDirectoryAddress();
  t->ldt.raw=currtable();
  t->ss0.raw=currsegment();t->ss1.raw=0;t->ss2.raw=0;
  t->T=0;
  t->iobase=0;
  sign("initialising system glocals...\n");

  sg=getSysGlocals();
  sg->thread=&sysThread;
  sysProcess.tid_counter=1;
  sign("initialising system thread...\n");
  sysThread=(kThread){
	pid:1,
	id:sysProcess.tid_counter++,
	stack:currsegment(),
	ptrTss:t,
	TSS_ID:kCurrentTask(),
	glocals:getGlocals(),
	sg:sg,
	stat:KT_RUNNING,
	pnfo:&sysProcess,
	pname:"init",
  };

  sysThread.cpuState.ss.raw=currsegment();
  sysThread.cpuState.ss0.raw=currsegment();

  sign("initialising system process...\n");

  sysProcess.space=pgCurrSpace();
  sysProcess.cpuState=(arch_CpuState*)
    kalloc(KMEM_KERNEL,sizeof(arch_CpuState)*cpuCount);
  sysProcess.cpuState[0]=(arch_CpuState){ptr:t,sel:kCurrentTask()};

  sysProcess.ldt=currtable();
  sysProcess.threads=avlNew(sizeof(kThread),sizeof(word),setWordCompare);
  sign("inserting systhread %x in sysprocess %x",&sysThread,&sysProcess);
  procNewThread(&sysProcess,&sysThread);

  sign("creating the CrashTask:\n");

  sign("stack for crash task ...");
  if (!(crashInit.stack=sysStak->create(sysStak,&stakInit)))
    return intleave(FAIL);

  sign("got %x\n",crashInit.stack);

  sign("creating crash Thread");
  crashThread=threadCreate(&sysProcess,_crashTask,
			   KT_STACK|KT_MAKECPUSTATE,&crashInit);
  crashThread->sg->dsp_buffer=(char*)kalloc(KMEM_KERNEL,257);
  crashThread->ptrTss->eflags&=(~IA32_INTERRUPT);
  crashThread->pname="krsh";

  irqInstallTask(CPU_STACK_FAULT,crashThread->TSS_ID);
  irqInstallTask(CPU_DOUBLE_FAULT,crashThread->TSS_ID);
  irqInstallTask(CPU_INVALID_TSS,crashThread->TSS_ID);

  log(KLOG_LOG,0,"Kernel-Supervising task %4x activated!",crashThread->TSS_ID);
  return intleave(SUCCESS);
}

group "system.templates" {
  group "thread" {
    kThread* export("kernal") _defaultThreadCtor(void (*entry)()) {
      return threadCreate(NULL,entry,0,NULL);
    }
    kThread* export("self-owned") _selfOwnedThreadCtor(void (*entry)()) {
      return threadCreate(NULL,entry,KT_MAKECPUSTATE,NULL);
    }
  }
  group "queue" {
    kQueue* export("default") _defaultQueueCtor() {
      return kmsgNew(10,NULL,0);
    }
    kQueue* export("nolock") _nolockQueueCtor() {
      kQueue *q=kmsgNew(10,NULL,0);
      if (q) q->mode=KMSG_DROPNLOG;
      return q;
    }
  }
}

/**** modinit ****
 {"system threads",INIT_STAGE4|INIT_CORE,threadInit},
*****************/

