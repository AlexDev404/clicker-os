/* -- slang -- */
/*******************************************************************
 ** Address Space management                                      **
 **---------------------------------------------------------------**
 ** This component allow the kernel to build up new address spaces**
 ** in order to extend the system to multiprocess.                **
 ** Because of complexity for direct construction of tables, this **
 ** code intensively uses the 'process manager' thread and its    **
 ** ability to move to any address space to execute strategical   **
 ** actions.                                                      **
 **---------------------------------------------------------------**
 ** virtualCopyTable - discardTable : helpers for moClasses       **
 ** spaceCtor - spaceDtor - spaceSearch : address space API       **
 ** newProcessJob - killProcessJob : back-end for spaceCtor/Dtor  **
 **   those jobs are registered dynamically into the procman syst.**
 **---------------------------------------------------------------**
 ** Initial release : pype - 12.07.01                             **
 ** Last debug :                                                  **
 **   pype - 1.4.2 - inserting use of memory classes IDs for clone**
 *******************************************************************/

#define __MODULE__
#define __PAGER2__
#include <sys/global.h>
#include <sys/sos.h>
#include <sys/process.h>
#include <sys/thread.h>
#include <x86/descrtbl.h>
#include <usemod.h>
#include <mem/pager2.h>
#include <api/paging.h>
#include <api/process.h>
#include <koLib/setavl.h>
#include <slang.h>

extern pgGetFrameType* pgGetFrame;
extern pgReleaseFrameType* pgReleaseFrame;
typedef void (postjobType)(int,void*,void*,void*);
typedef int (regjobType)(char*,pmJob*);

/*! \addtogroup modpager2
 * @{ 
 */

//! tree holding every address space descriptor
avlTree *addressSpaces;

symbols
group("ksyms")
import("procPostJob") postjobType *procPostJob;
import("procRegisterJob") regjobType* procRegisterJob;

export("pgVirtualCopyTable")
     //------------------------------------------------------------------
     //! Virtually copy (using Copy-on-write protection) a table
     /*! Builds a new page table (on a new physical page) and set present
      *  pages as being in "copy-on-write" mode (meaning unwritable plus
      *  a system-specific bit (called MIRROR))
      *  \TODO: choose to use copy on write at system level too or not.
      *  \sa pgCopyOnWriteHandler()
      *///---------------------------------------------------------------
kStatus virtualCopyTable(pgEntry *e, pgTableNfo* n)
{
  pgEntry *oldTable;
  pgEntry *newTable;
  dword newFrame;

  enter(DBMISC|DBPAGING,"space::virtualCopyTable");
  if (pgIsPresent(*e)) {
    if (!(newFrame=pgGetFrame()))
      errlog(KLOG_SEVERE,KERR_NOMEM,"cannot allocate new frame for vCopy");
    sign("got frame %x for pagetable copy.\n",newFrame);
    anykey();
    oldTable=a2l((void*)((PG_TBL_ENTRIES-2)<<22)+
		 ((e-pgCurrSpace()->directory)*PG_SIZE));
    {
      int i;
      struct pgFVMsg m={nb:1, pages:{first:newFrame}};
      if (pfvMap(NULL,&m)!=KERR_OK)
	errlog(KLOG_SEVERE,errno,"cannot map vCopy");
      newTable=(pgEntry*)m.logical;
      sign("old table mapped @%x, ",oldTable);
      sign("new table mapped @%x\n",newTable);
      anykey();
      sign("copying old->new: done\n");
      memcpy(newTable,oldTable,PG_SIZE);
      anykey();
      sign("write-protecting");
      for (i=0;i<PG_TBL_ENTRIES;i++) {
	if (pgIsPresent(oldTable[i]) && pgIsWritable(oldTable[i])) {
	  sign("p");
	  pgWriteProtect(oldTable[i]);
	  pgWriteProtect(newTable[i]);
	  pgCount(pgFrameNo(oldTable[i]),1);
	} else sign(".");
      }
      pfvUnmap(NULL,&m);
    }
    e->ia.frame_addr=newFrame;
    pgFlushTlbs();
  }
  return intleave(SUCCESS);
}

export("pgDiscardTable")
     //! Destroys a page table.
     /*! We do not free the physical page of the table (as pgFreeTable would
      *  have done) because it's still used in the old process' address space.
      *  To be used as primitive for CLONE response from memory classes
      */
discardTable(pgEntry *e, pgTableNfo* n)
{
  *e=pgMkEntry(PG_FREE,0,0);
  *n=(pgTableNfo){NULL,0,0};
  return SUCCESS;
}
end
end

//-------------------------------------------------------------------
//! Builds a new address space
/*! Needs a copy mode (hint for class about how "clean" the new space
 *  would be)
 *  \sa pgSpaceCopyMode, _newProcessJob()
 *  Also needs the pointer of a function that will perform process
 *  initialisation within the new address space once it's created
 *  (for instance create some threads, etc...)
 * The end of the job is delegated to a ProcessManager Job that we
 * have registered at init stage.
 *  This part mainly clone the address space descriptor and page
 *  directory.
 *
 *  This code is so kill that i should make some UML diagrams out of it :)
 *///----------------------------------------------------------------
kError spaceCtor(void* s, register struct pgSNMsg* m)
{
  pgEntry* newtbl=NULL;
  struct pgFVMsg mapping={nb:1,logical:0,pages:{first:0}};
  pgSpace *me;

  enter(DBPAGING,"space::space");
  sign("creating a new page directory...");
  anykey();
  mapping.pages.first=pgGetFrame();
  if (!mapping.pages.first) goto fail;
  pfvMap(NULL,&mapping);
  if (!(newtbl=(pgEntry*)mapping.logical)) goto fail;
  sign("%x\n",newtbl);

  sign("copying existing directory...");
  memcpy(newtbl,pgCurrSpace()->directory,PG_SIZE);
  newtbl[PG_TBL_ENTRIES-2].ia.frame_addr=mapping.pages.first;
  sign("done\n");
  anykey();

  sign("creating an address space descriptor...\n");
  me=(pgSpace*)kalloc(KMEM_KERNEL,sizeof(pgSpace));
  *me=*pgCurrSpace();
  me->pdbr_copy=mapping.pages.first<<12;
  me->directory=a2l((void*)((PG_TBL_ENTRIES-2)<<22)+((PG_TBL_ENTRIES-2)<<12));
  me->FirstTable=a2l((void*)((PG_TBL_ENTRIES-2)<<22));
  me->LastTable=a2l((void*)((PG_TBL_ENTRIES-2)<<22)+((PG_TBL_ENTRIES-1)<<12));
  sign("pdbr=%x - ldir@%x - tbl1@%x - tblN@%x",me->pdbr_copy,me->directory,
	me->FirstTable,me->LastTable);
  sign("infos @ %x",me->infos);


  sign("delegating address space init to process manager...\n");
  anykey();
  procPostJob(PROC_NEWPROCESS|PROC_EXTRA(m->copyMode),
	      me,getSysGlocals()->thread->pnfo,m->init);
  pfvUnmap(NULL,&mapping);
  avlAdd(addressSpaces,me,NULL);
  if (!avlFind(addressSpaces,&(me->pdbr_copy)))
     log(KLOG_ERROR,0,"failed to register address space %x",me->pdbr_copy);
  return intleave(SUCCESS);
 fail:
  log(KLOG_ERROR,KERR_NOMEM,"cannot create new address space");
  if (mapping.pages.first) pgReleaseFrame(mapping.pages.first);
  return intleave(FAIL);
}


//! kills an address space
/*! the destruction is deferred to the ProcessManager. LastChance is
 *  a function to be called before the destruction of memory space
 *  begins. It can - for instance - kill all threads of the memory
 *  space or free the remaining resources.
 *
 *  Note that we CAN'T keep activable threads for an address space
 *  that has been destroyed, so all threads in the target space *must*
 *  be terminated either before calling spaceDtor, or in LastChance().
 *
 *  If some threads are "shielded" at the moment of LastChance, then
 *  the killing should be re-triggered when the last one finally dies.
 */
spaceDtor(void *s, struct pgSKMsg *m)
{
  kProcess *tokill=m->process;
  void *lastchance=m->lastchance;

  enter(DBPROC,"space::dtor");
  if (m->pid==1) {
    log(KLOG_LOG,0,"get a request to kill system address space");
    SOS_exit();
  }
  m->process->stat=KPROC_KILLED;
  procPostJob(PROC_KILLPROCESS,tokill,lastchance,(void*)m->pid);
  leave();

}

//! recursive mapper of the memory classes' tree.
/*! this code shouldn't be kept once the system debugged.
*/
_showClasses(moClass *cl)
{
#ifdef __DEBUG__
  if (cl) {
    sign("%x: [%ac] l=%x, r=%x, bal=%i (up=%x)\n",
	cl,4,cl->id.name,cl->ptrs.son[0],cl->ptrs.son[1],
	cl->ptrs.bal,cl->ptrs.up);
    _showClasses((moClass*)cl->ptrs.son[0]);
    _showClasses((moClass*)cl->ptrs.son[1]);
  }
#endif
}


//! end-of-initialisation for spaceCtor
/*! This will sweep the page directory and send a CLONE command to
 *  every memory class (except for those which delegated that task
 *  to the newProcessJob itself :)
 */
kStatus newProcessJob(struct kMsg *job)
{
#undef __FAIL_RETURN
#define __FAIL_RETURN(x) {x; goto fail;}
  pgTableNfo* temp=NULL,*old_infos;
  int *moClasses=NULL;
  int *moFlags=NULL;

  pgSpace *newSpace=(pgSpace*)job->data[0];
  kProcess *parent=(kProcess*)job->data[1];
  processInitType* init=(processInitType*)job->data[2];
  enum pgSpaceCopyMode copyMode=job->code>>16;


  enter(DBPAGING,"pager2::newprocess(job)");

  /**
   * Okay . first of all, let's recover all the informations we might
   * want from the old address space:
   * temp[i] : a copy of the table informations.
   * moClasses[i] : 32bits identifier of all the memory classes
   * moFlags[i] : flags of each mo class.
   * extracting moFlags is not required, but it will help avoiding
   * useless memory class importation.
   */
  {
    int i;
    moClasses=(int*)kalloc(KMEM_KERNEL,sizeof(int)*PG_TBL_ENTRIES);
    moFlags=(int*)kalloc(KMEM_KERNEL,sizeof(int)*PG_TBL_ENTRIES);

    sign("creating a temporary info table...\n");
    anykey();
    if (!(temp=(pgTableNfo*)kalloc(KMEM_KERNEL, sizeof(pgTableNfo)*PG_TBL_ENTRIES)))
      errlog(KLOG_SEVERE,KERR_NOMEM,"newProcess: not enough kernel memory for info table");
    memcpy(temp,newSpace->infos,sizeof(pgTableNfo)*PG_TBL_ENTRIES);

    sign("extracting moClass identifiers from pgTblNfo[]");
    for (i=0;i<PG_TBL_ENTRIES;i++)
      if (temp[i].moClass) {
	moClasses[i]=temp[i].moClass->id.id;
	sign("(%i:%x)",i,moClasses[i]);
	moFlags[i]=temp[i].moClass->flags;
      } else moClasses[i]=moFlags[i]=0;
      sign("done\n");
  }
  anykey();


  /**
   * now, let's switch to our new address space
   */
  log(KLOG_DEBUG,0,"Space Initialisation: mode %i, descriptor@%x, pnfo@%x",
      copyMode,newSpace,parent);
  sign("moving into the new address space (pdbr=%x)...\n",newSpace->pdbr_copy);
  pgSwitchSpace(newSpace);

  sign("PDBR is now %x\n",pgGetDirectoryAddress());
  sign("checking address space %x, directory @ %x : effective pdbr=%x\n",
	pgCurrSpace(),pgCurrSpace()->directory,
	pgAddress(pgCurrSpace()->directory[PG_TBL_ENTRIES-2]));

  anykey();

  /**
   * and now the funny part: let's clone all these memory classes
   * and turn the copy of the old address space into a brand new
   * address space which will only keeps what's relevant.
   */

  {
    int i;

    old_infos=newSpace->infos;
    newSpace->infos=temp;
    newSpace->moClasses=NULL;

    sign("processing page tables: ");
    anykey();
    for (i=1;i<PG_TBL_ENTRIES;i++) {
      if (!(moClasses[i])) {
	sign(".");
	discardTable(newSpace->directory+i,temp+i);
	temp[i].moClass=NULL;
	continue;
      } else {
	moClass *mc;
	temp[i].moClass=NULL;
	switch(moFlags[i] & MO_CLONE_MASK) {

	case MO_CLONE_CUSTOM: {
	  struct moCloneMessage cm={newSpace->directory+i,temp+i,
				    newSpace,copyMode};
	  if (( mc=moFindClass(moClasses[i]) )) {
	    sign("H(%x)",mc->handler);
	    anykey();
	    if (!mc->handler ||
		!mc->handler(mc,NULL,MOCMD(CLONE,&cm))) {
	      log(KLOG_WARNING,0,
		  "newProcess: moClass %i (%s@%x-hnd=%x) cannot handle CLONE command.",
		  i,mc->id.name,mc,mc->handler);
	      discardTable(newSpace->directory+i,temp+i);
	      if (i<2) fail("custom cloning error");
	    }
	  }else log(KLOG_ERROR,0,"newProcess: moClass %i has CLONE without a handler",i);
	  break;
	}

	case MO_CLONE_SHARE:
	  sign("s");
	  mc=moFindClass(moClasses[i]);
	  break;
	case MO_CLONE_COPY:
	  sign("c");
	  if (copyMode==PG_CLONESPACE) {
	    mc=moFindClass(moClasses[i]);
	    virtualCopyTable(newSpace->directory+i,temp+i);
	  } else {
	    discardTable(newSpace->directory+i,temp+i);
	    mc=NULL;
	  }
	  break;
	case MO_CLONE_NEVER:
	  sign("x");
	  mc=NULL;
	  discardTable(newSpace->directory+i,temp+i);
	  break;
	}
	/** give a custom cloner the ability to set up it's own mc value */
	if (!temp[i].moClass) temp[i].moClass=mc;
      }
      sign("memory classes tree :\n");
      if (i) _showClasses((moClass*)newSpace->moClasses->root);
      anykey();
    }
    sign("done\n");

    /**
     * There is NO USERHEAP when we're cloning class [0] (system). It's
     * descriptor's copy can't therefore happen immediatly
     * We will postpone it here by "lying" on i's value.
     * -- do we really need a clone for that descriptor ? can't reuse ? --
     **/
    temp[0].moClass=moFindClass(moClasses[0]);

    sign("moving infos table to its definitive location...\n");
    anykey();

    /**
     * do all the clean up
     */
    if (copyMode==PG_CLONESPACE) kfree(old_infos);
    newSpace->infos=(pgTableNfo*)kalloc(KMEM_USER, sizeof(pgTableNfo)*PG_TBL_ENTRIES);
    if (!newSpace->infos)
      errlog(KLOG_SEVERE,KERR_NOMEM,"newProcess: not enough user memory for info table");
    memcpy(newSpace->infos,temp,sizeof(pgTableNfo)*PG_TBL_ENTRIES);

    sign("free: (temp@%x)",temp);
    anykey();
    kfree(temp);
    sign("(moClasses[]@%x)",moClasses);
    anykey();
    kfree(moClasses);
    sign("(moFlags[]@%x",moFlags);
    anykey();
    kfree(moFlags);
    sign("done\n");

    sign("launching init function %x",init);
    anykey();
    log(KLOG_DEBUG,0,"newProcess: launching init function %x",init);
    if (init) init(job);
  }
  return intleave(SUCCESS);

 fail:
  if (moFlags) kfree(moFlags);
  if (moClasses) kfree(moClasses);
  if (temp) kfree(temp);
}

#undef __FAIL_RETURN
#define __FAIL_RETURN(x) return x


//! Do the real job of killing a process.
/*! We first move to the killed process' address space, then we call the
 *  lastchance() function. If it fails, then the process kill is simply
 *  aborted, BUT the process will remain in "dying" state, which allows
 *  some other function to re-trigger the kill later.
 */

kStatus killProcessJob(struct kMsg *job)
{
  kProcess *proc=job->data[0];
  procKillLastChanceFct *lastchance=(procKillLastChanceFct*)job->data[1];
  kPid pid=(kPid)job->data[2];

  enter(DBPROC,"killProcessJob");
  {
    kProcess* trueproc;

    sign("checking process coherency:");
    trueproc=pidLookup(pid);
    if (proc!=trueproc) {
      log(KLOG_WARNING,0,"Get a incoherent process %x (pid[%i]=%x)",
	proc,pid,trueproc);
      return intleave(FAIL);
    }

    if (!avlFind(addressSpaces,(void*)&(proc->space->pdbr_copy)))
      log(KLOG_WARNING,0,"Address space %x isn't registered!",
	  proc->space->pdbr_copy);

  }
  sign("moving into the new address space (pdbr=%x)...\n",proc->space->pdbr_copy);
  pgSwitchSpace(proc->space);
  sign("PDBR is now %x\n",pgGetDirectoryAddress());

  if (lastchance && lastchance(proc)) {
    pgSpace *space=proc->space;
    int i;

    sign("cleaning up address space:\n");
    for (i=PG_TBL_ENTRIES-1;i>0;i--) {
	moClass *mc=space->infos[i].moClass;
	if (mc) {
	  sign("memory class detected for table #%i\n",i);
	  anykey();
	}
	if (mc && mc->handler) {
	  sign("sending the CLEANUP command to %ac\n",4,mc->id.name);
	  mc->handler(mc,NULL,MOCMD(CLEANUP,space->directory+i));
	}
	if (mc && mc->handler && (mc->flags&MO_HANDLETERMINATE)) {
	  sign("sending the TERMINATE command\n");
	  mc->handler(mc,NULL,MOCMD(TERMINATE,space->directory+i));
	} else if (pgIsPresent(space->directory[i])) {
	  sign("[DANGEROUS] default termination for page table #%i:\n",i);
	  // as classes and objects are allocated in KMEM_USER memory,
	  // we just don't need to worry about them :-)
	  anykey();
	  pgFreeTable(space,i);
	}
    }



    // okay, now nearly everything is done, let's just turn back to a 'safe'
    // place.

    sign("finalizing termination.\n");
    anykey();
    {
      kProcess *sysP;
      pgSpace* deleted;

      sign("looking up for process having PID 1 (pidLookup=%x):",pidLookup);
      sysP=pidLookup(1);
      sign("%x\n",sysP);

      // the LDT memory is allocated in KMEM_USER, so we just have to free
      // the LDT selector in GDT and all will be done ;)

      if (!sysP) fatal("no system process found\n");

      if (sysP->ldt!=proc->ldt) {
	sign("releasing LDT (segFree=%x)\n",segFree);
	segFree(0,proc->ldt);
      } else sign("cowardly refusing to release system LDT\n");

      sign("switching back to address space %x",sysP->space);
      anykey();
      pgSwitchSpace(sysP->space);
      deleted=(pgSpace*)avlDel(addressSpaces,(void*)&(proc->space->pdbr_copy));
      if (deleted!=proc->space) {
	log(KLOG_SEVERE,0,"incoherent spaces : delete(%x) returned %x",
		proc->space,deleted);
	fatal("incoherent address spaces tree");
      }
      log(KLOG_LOG,0,"successfully deleted address space %x",deleted);

      sign("releasing page directory frame %x\n",proc->space->pdbr_copy);
      sign("pgReleaseFrame = %x\n",pgReleaseFrame);
      anykey();
      pgReleaseFrame(proc->space->pdbr_copy/PG_SIZE);

      sign("releasing space descriptor %x and process descriptor %x\n",
	   proc->space,proc);
      kfree(proc->space);

      sign("releasing PID\n");
      anykey();
      pidStore(proc->pid,NULL);

      sign("releasing proc descriptor\n");
      anykey();
      kfree(proc);

      sign("all done\n");
    }
  }


  leave();
}



//! retrieve an address space from it's CR3 value.
kError spaceSearch(void *s, register struct pgASMsg *m)
{
  enter(DBPAGING|DBSUB,"space::search");
  if (m->descriptor=avlFind(addressSpaces,&m->key))
    return intleave(KERR_OK);
  else return intleave(KERR_NOENT);
}

/* compare method for numeric keys */
int setIntCompare(void* key1, void* key2)
{
  return (*(int*)key1) - (*(int*)key2);
}

//! initializes the address spaces management.
/*! we mainly register a new job for Process Manager.
 *  \sa procRegisterJob()
 */
kStatus spaceInit()
{
  kStatus ok;
  enter(DBINIT,"space::init");
  sign("registering newProcess job for ProcessManager...\n");
  if (!procRegisterJob) errlog(KLOG_ERROR,KERR_NOENT,"NULL procRegisterJob!");
  ok=procRegisterJob("newProcess",newProcessJob);
  ok=ok && procRegisterJob("killProcess",killProcessJob);

  sign("creating a new AVL tree for address spaces (avlCtor=%x)...\n",
	avlCtor);
  if (ok) {
    addressSpaces=avlCtor(sizeof(pgSpace),sizeof(dword),setIntCompare);
    if (addressSpaces) avlAdd(addressSpaces,pgCurrSpace(),NULL);
  }
  sign("all done\n");
  return intleave(ok && addressSpaces);
}

/*! @} */
