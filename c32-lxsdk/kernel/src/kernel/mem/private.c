/* -- suspended slang -- */
/***************************************************************
 ** Persistent Private Objects System                         **
 **-----------------------------------------------------------**
 ** Allows system to allocate tiny objects in the private heap**
 ** and ensure they'll remain at their right place when space **
 ** build will occur.                                         **
 **-----------------------------------------------------------**
 ** Initial release : pype - 11.08.01 - need it for koListCell**
 **   which must survive the Flush.                           **
 ***************************************************************/
//#include <sys/global.h>
@plugin "error.pl"
//#error "suspended code : cannot compile until ported to moclass"
#include <sys/global.h>
#include <mem/blocman.h>
#include <mem/ppos.h>
#include <slang.h>


//! identifies PPO objects that are alive.
/*! PPO objects exists *everywhere* by design. there's no such thing
 *  like PPO that could exist in P but not in Q. 
 */
struct ppoEntry ppoTable[PPO_ENTRIES];
int ppoLast;


//! the 'bmObject' parameter for ppoNew
bmObject *ppoCtrl;


typedef void* (newfct)(bmObject *,int);
//! this is the function PPO will use to allocate memory
newfct *ppoNew;
kMutex ppoMutex;

kSemaphore *cloning;


symbols group("ksyms")
export("ppoRegister")
//--------------------------------------------------------------------------
//! registers a new bunch of PPO memory.
/*! There are two possible uses:
 *
 *  - you allocate memory (kernal, for instance) and then ask to register
 *    it: just set me->reference to your allocated memory
 *
 *  - you want auto-allocation of PPO memory: let a NULL pointer in me->ref
 *    and tell the size you need in me->size. You'll then get the allocated
 *    pointer returned in your ppoEntry parameter. This is convenient if
 *    you'd like atomic registration/allocation.
 *///-----------------------------------------------------------------------
kStatus ppoRegister(struct ppoEntry *me)
{
  kStatus ok=FAIL;
//  enter(DBMISC,"ppo::register");
  kSysLock(&ppoMutex);
  if (ppoLast<PPO_ENTRIES) {
    if (me->osize && !me->reference) {
      if (!(me->reference=ppoNew(ppoCtrl,me->osize))) goto fail;
      log(KLOG_LOG,0,"allocated %i bytes of private memory for slot %i @%x",
	  me->osize,ppoLast,me->reference);
      // ???
      if (me->temp==PPO_FAILURE) me->osize=0;
    }
    ppoTable[ppoLast]=*me;

    ppoLast++;
    ok=SUCCESS;
  }
fail:
  kSysUnlock(&ppoMutex);
  return ok; //intleave(ok);
}


//----------------------------------------------------------------------
//! Allocate some PPO memory.
export("ppoAlloc")
void* ppoAlloc(int size)
{
  void *got;

  kSysLock(&ppoMutex);
  got=ppoNew(ppoCtrl,size);
  kSysUnlock(&ppoMutex);
  return got;

}

end
end



kStatus ppoInit(bmObject *ctrl,void* (*nw)(bmObject *,int))
{
  ppoCtrl=ctrl;
  ppoNew=nw;
  cloning=ksemNew(1);
  log(KLOG_LOG,0,"Private Objects memory initialized: new @ %x",ppoNew);
}


//! takes a snapshot of the whole PPO table 
/*! for each item in the PPO table, we will either call the 'backup()'
 *  method in the PPO entry and store the result in the snapshot
 *  or we just memcpy the structure.
 */
kStatus ppoPreClone()
{
  struct ppoEntry *pe=NULL;
  int i;
  enter(DBMEM,"ppo::preclone");

  /** only one thread can use the 'temp' part of the ppo table at a time *
   *  this semaphore is released after ppoCloneAll is called.
   */
  ksemWait(cloning);

  for (i=0,pe=ppoTable;i<ppoLast;i++,pe++) {
    sign("[%s]",pe->pname);
    if (pe->backup) {
      sign("using backup@%x",pe->backup);
      pe->temp=pe->backup(pe->reference, pe);
      if (pe->temp==PPO_FAILURE) break;
    } else {
      if (pe->tsize) {
	sign("using plain copy #%i",pe->tsize);
	pe->temp=kalloc(KMEM_KERNEL,pe->tsize);
	sign("assigned temporary location %x to reference %x\n",pe->temp,
	     pe->reference);
	memcpy(pe->temp,pe->reference,pe->tsize);
      }
    }
  }
  if (i!=ppoLast) {
    ksemSignal(cloning);
    return intleave(FAIL);
  } else return intleave(SUCCESS);
}

/*#undef __FAIL_RETURN(x)  //#
  #define __FAIL_RETURN(x) { __ERRVAR x; goto fail;} //#!error*/
//! restores objects from the last clone.
kStatus ppoCloneAll()
{
  int i;
  struct ppoEntry *pe=NULL;
  enter(DBMEM,"ppo::clone");
  for (i=0,pe=ppoTable;i<ppoLast;i++,pe++) {
    void *ptr=ppoAlloc(pe->osize);
    if (ptr!=pe->reference) 
      errlog(KLOG_SEVERE,KERR_NOMEM,
	     "ppo allocation for %s failed. got %x instead of %x\n",
	     pe->pname, ptr, pe->reference);

    if (pe->restore) {
      sign("restoring %s@%x",pe->pname, pe->reference);
      if (pe->restore(pe->temp, pe)==PPO_FAILURE) 
	errlog(KLOG_SEVERE,0,"custom cloner %s@%x failed to restore object",
	       pe->pname, pe->restore);
    } else {
      sign("copying %s@%x",pe->pname, pe->reference);
      memcpy(pe->reference, pe->temp, pe->tsize);
    }
  }
  ksemSignal(cloning);
  return intleave(SUCCESS);
  @error {
    ksemSignal(cloning);
  }
}
/*//#!!
  #undef __FAIL_RETURN(x)  //#
  #define __FAIL_RETURN(x) return x  //#*/
