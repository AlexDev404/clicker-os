/* -- slang -- */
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

#include <mem/blocman.h>
#include <mem/ppos.h>
#include <slang.h>


struct ppoEntry ppoTable[PPOS_ENTRIES];
int ppoLast;
bmControl *ppoCtrl;
typedef void* (newfct)(bmControl *,int);
newfct *ppoNew;
kMutex ppoMutex;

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
  if (ppoLast<PPOS_ENTRIES) {
    if (me->size && ! me->reference) {
	  if (!(me->reference=ppoNew(ppoCtrl,me->size))) goto fail;
      log(KLOG_LOG,0,"allocated %i bytes of private memory for slot %i @%x",
	   me->size,ppoLast,me->reference);
      if (me->temp==(void*)-1) me->size=0;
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



kStatus ppoInit(bmControl *ctrl,void* (*nw)(bmControl *,int))
{
  ppoCtrl=ctrl;
  ppoNew=nw;
  log(KLOG_LOG,0,"Private Objects memory initialized: new @ %x",ppoNew);
}

ppoPreClone()
{
  int i;
  enter(DBMEM,"ppo::preclone");
  for (i=0;i<ppoLast;i++)
    if (ppoTable[i].size) {
      ppoTable[i].temp=kalloc(KMEM_KERNEL,ppoTable[i].size);
      sign("assigned temporary location %x to reference %x\n",ppoTable[i].temp,
	   ppoTable[i].reference);
      memcpy(ppoTable[i].temp,ppoTable[i].reference,ppoTable[i].size);
    }
  leave();
}

ppoCloneAll()
{
  int i;
  enter(DBMEM,"ppo::clone");
  for (i=0;i<ppoLast;i++) {
    sign("applying cloner %x\n",ppoTable[i].clone);
    if (ppoTable[i].clone) ppoTable[i].clone(ppoTable+i);
  }
  leave();
}
