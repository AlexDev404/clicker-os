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
 **   pype - 19.8.3- using KDS2 require changing types of pgGetFrm**
 **     and pgRlsFrm() from function pointers to pure functions   **
 **   pype - 1.10.3- allocate a semaphore for locking directory   **
 *******************************************************************/

//#define __PAGER2__
#define __SYS__PAGING_SPACE_PREFIX(x) pgSpace##x
#define __SYS__PAGING_FRAMEVIEWER_PREFIX(x) pgViewer##x
#include <api/kernel.api>
#include <sys/global.h>

#include <api/kpaging.api>
#include <sys/process.h>
#include <sys/thread.h>
#include <api/process.h>
#include <koLib/setavl.h>
#include <koLib/cursor.h>
#include <mem/pgareas.h>
#include <slang.h>

/*! \addtogroup modpager2
 * @{ 
 */

//! tree holding every address space descriptor
avlTree *addressSpaces;

#undef __FAIL_RETURN(x)
#define __FAIL_RETURN(x) return x

//! restore singleton classes in the current address space.
/*! those singleton classes may offer memory management required
 *  for storing local clones of memory classes or vaddr areas
 *  descriptors.
 */
static 
kStatus _restoreSingleton(moSerialized *mos, pgSpace *newSpace, int nbmos)
{
  int i;
  moClass *clss=NULL;
  moObject *obj=NULL;
  enter(DBMEM|DBPAGING|DBMISC,"pager2::restore");

  for (i=0;i<nbmos;i++) {
    clss=moFindSystemClass(mos[i].classname);
    if (!clss || clss->mode!=MOCLASS_SINGLETON) continue;
    sign("[%i]: detected singleton class %s",i,clss->pname);
    anykey();    
    /* on a singleton class, 'RESTORE' command simply returns the 
     * singleton object.
     */
    obj=(moObject*)moClassSend(clss,MOCMD(RESTORE,mos+i));
    sign("%s::RESTORE => %x",clss->pname,obj);
    if (!obj) errlog(KLOG_ERROR,0,"cannot re-create singleton object %s",
		     clss->pname);
    /* so we got a singleton memory class. No 'class importation' is
     * actually required nor object rebuilding. All we do is sending
     * a 'WELCOME_SPACE' command.
     */
    
    if (!moSend(obj,MOCMD(WELCOMESPACE,mos+i)))
      errlog(KLOG_ERROR,0,"cannot welcome singleton object %s@%x",
	     clss->pname,obj);
    sign(" done\n");

  }
  
  return intleave(SUCCESS);
}

static 
kStatus _restoreOthers(moSerialized *mos, pgSpace *newSpace, int nbmos)
{  
  int i;
  moClass *moc=NULL;
  moObject *moo=NULL;

  enter(DBMEM|DBPAGING|DBMISC,"pager2::restore");

  for (i=0;i<nbmos;i++) {
    sign("[%i] restoring %s@%x...\n",i,mos[i].classname,mos[i].base);
    anykey();

    /* first we need to make sure the memory class is in the new
     * address space too, possibly creating another CLONED from 
     * the REFERENCE structure.
     */
    if (!(moc=moFindClass(mos[i].classname)))
      errlog(KLOG_ERROR,0,"failed to recover class %s",mos[i].classname);
    sign("- class structure @%x",moc);

    /* we then need the memory object to be reconstructed from the
     * arguments stored in the moSerialized structure. no 'args'
     * means no object restored.
     */
    if (mos[i].args) moo=(moObject*)moClassSend(moc,MOCMD(RESTORE,mos+i));
    if (!moo && mos[i].args) 
      errlog(KLOG_ERROR,0,"failed to recover object %s:%x",mos[i].classname,
	     mos[i].base);
    
    sign("[%i ]adding mo@%x of class@%x [%x#%x]",
	 i,moo,moc,mos[i].base,mos[i].size);
    anykey();
    /* finally, the object is added to the new pgAreas tree and greeted.
     */
    if (!(pgaSetup(newSpace->areas,mos[i].base,mos[i].base+mos[i].size, moo)))
      errlog(KLOG_ERROR,0,"cannot setup %x .. %x for %s@%x",
	     mos[i].base,mos[i].base+mos[i].size, mos[i].classname,moo);

    if (!(moSend(moo,MOCMD(WELCOMESPACE,mos+i))))
      errlog(KLOG_ERROR,0,"cannot send greeting to the memory object");

    sign("done\n");
  }
  return intleave(SUCCESS);
}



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
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(kdsError,x) //#
kdsError //#!type
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto fail;} //#!error
_spaceCtor(void* s, register struct pgSpace_create_msg* m)
{
  pgEntry* newtbl=NULL;
  pgSpace *me=NULL;
  kOwnedSem *lock=NULL;
  mmAddr_t dirframe=MM_NOTFOUND;

  enter(DBPAGING,"space::space");
  sign("creating a new page directory...");
  anykey();
  
  if ((dirframe=mmAlloc(MM_PAGED))==MM_NOTFOUND) 
    errlog(KLOG_ERROR,0,"cannot allocate frame for new page directory");
  sign(" received frame %x",dirframe);

  if (!(me=kalloc(KMEM_KERNEL,sizeof(pgSpace))))
    errlog(KLOG_ERROR,0,"cannot allocate memory for pgSpace descriptor");

  if (!(newtbl=a2l(pgViewer_map(dirframe))))
    errlog(KLOG_ERROR,0,"cannot map %x in virtual memory");
  sign(" mapped@%x\n",newtbl);

  if (!(lock=kownNew())) goto fail;

  sign("copying existing directory...");
  memcpy(newtbl,pgCurrSpace()->directory,PG_SIZE);
  newtbl[PG_TBL_ENTRIES-2].ia.frame_addr=dirframe;
  sign("done\n");
  anykey();

  sign("creating an address space descriptor...\n");
  *me=(pgSpace) { //*pgCurrSpace();
    pdbr_copy:dirframe<<12,
    directory:a2l(((PG_TBL_ENTRIES-2)<<22)+((PG_TBL_ENTRIES-2)<<12)),
    areas:NULL,
    lock:lock,
    owner:NULL,
  };

  sign("pdbr=%x - ldir@%x mapped@%x",me->pdbr_copy,me->directory,newtbl);

  sign("delegating address space init to process manager...\n");
  anykey();
  hydePostJob(HYDE_NEWPROCESS|HYDE_EXTRA(m->mode&PG_SPACEMODE),
	      me,getSysGlocals()->thread->pnfo,m->init,
	      (m->mode&PG_WAIT_NEW_SPACE)?HYDE_SYNC:HYDE_NOWAIT);
  pgViewer_unmap(l2a(newtbl),dirframe);

  avlAdd(addressSpaces,me,NULL);
  if (!avlFind(addressSpaces,&(me->pdbr_copy)))
     log(KLOG_ERROR,0,"failed to register address space %x",me->pdbr_copy);
  return intleave(KDSE_OK);

  //--- failure recovery code
 fail:
  log(KLOG_ERROR,KERR_NOMEM,"cannot create new address space");
  if (lock) kownKill(lock);
  if (dirframe!=MM_NOTFOUND) mmPage(dirframe,MM_FREE,MM_PAGED);
  return intleave(errno);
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
kdsError spaceDtor(void *s, struct pgSpace_destroy_msg *m)
{
  kProcess *tokill=m->process;
  void *lastchance=m->lastchance;

  enter(DBPROC,"space::dtor");
  if (m->pid==1) {
    fatal("get a request to kill system address space");
  }
  m->process->stat=KPROC_KILLED;
  hydePostJob(HYDE_KILLPROCESS,tokill,lastchance,(void*)m->pid,
	      HYDE_SYNC);
  return intleave(KDSE_OK);
  
}


#undef __FAIL_RETURN //#
#define __FAIL_RETURN(x) {x; goto fail;} //#!error

#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(moSerialized *,x) //#

//! prepares the address space to be cloned.
/*! an area of moSerialized structures is built by asking
 *  each memory object bound to the current address space
 *  to store informations required to re-build it using the
 *  PREPARESPACE mocmd.
 *  In addition, the memory object may perform other kind
 *  of preparation like making pages read-only for COW
 *  purposes.
 *  The amount of entries is written in *count.
 */
moSerialized * //#!type
_prepareAddressSpace(pgSpace *from, int copymode, int *count)
{
  moSerialized *mos=NULL;
  struct pga_internal_ad *area=NULL;

  int nbareas;

  /** we assume we already kOwn 'from' **/

  enter(DBPAGING,"space::prepare");

  if ((nbareas=from->areas->byAddr->nbitems)) {
    avlCursor *cur=NULL;
    setcursor_move *move=NULL;
    int i;

    sign("%i areas needs to be serialized", nbareas);
    if (!(mos=kalloc(KMEM_KERNEL,sizeof(moSerialized)*nbareas))) 
      errsign(0,"failed to create room for serialized moObjects");
    sign("mos@%x\n",mos);
    if (!(cur=(avlCursor*)avlMap(from->areas->byAddr)))
      errsign(0,"failed to create a cursor on pgAreas");
    move=cur->_class->move;

    sign("sending 'prepare' messages ...\n");
    for (i=0, area=move(cur,SET_SEEKBOF);area;
	 area=move(cur,SET_SEEKNEXT)) {
      moObject *owner=area->k.uid->owner;
      
      if (!owner) continue;

      mos[i]=(moSerialized){
	owner->_class->pname,area->k.base,area->k.limit,
	(void*)copymode,
      };
      
      sign("%s@%x[%x .. %x]",owner->_class->pname,owner,
	   area->k.base,area->k.limit);
      anykey();
      if (moSend(area->k.uid->owner,MOCMD(PREPARESPACE,&(mos[i])))) {
	sign("@%x\n",mos[i].args);
	i++;
      } else sign("discarded\n");
      
    }
    cur->_class->kill(cur);
    if (count) *count=i;
    sign("address space preparation completed. %i items kept\n",i);
    anykey();
  }    
  
  return xleave(moSerialized*,mos);    

 fail:
  if (mos) kfree(mos);
  return NULL;
}
//#!!
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x) //#



//! end-of-initialisation for spaceCtor
/*! This will sweep the page directory and send a CLONE command to
 *  every memory class (except for those which delegated that task
 *  to the newProcessJob itself :)
 */
kStatus newProcessJob(struct kMsg *job)
{
  //  pgTableNfo* temp=NULL,*old_infos;
  //  int *moClasses=NULL;
  //  int *moFlags=NULL;

  moSerialized *mos=NULL;
  int nbmos,i;

  pgSpace *newSpace=(pgSpace*)job->data[0];
  kProcess *parent=(kProcess*)job->data[1];
  pgSpaceInitFct* pinit=(pgSpaceInitFct*)job->data[2];
  enum pgSpaceCopyMode copyMode=job->code>>16;


  enter(DBPAGING,"pager2::newprocess(job)");

  sign("preparing the address space cloning\n");
  anykey();

  mos=_prepareAddressSpace(pgCurrSpace(),copyMode,&nbmos);

  /**
   * now, let's switch to our new address space
   */
  log(KLOG_DEBUG,0,"Space Initialisation: mode %i, descriptor@%x, pnfo@%x",
      copyMode,newSpace,parent);
  sign("moving into the new address space (pdbr=%x)...\n",newSpace->pdbr_copy);
  anykey();
  pgSwitchSpace(newSpace);

  sign("PDBR is now %x\n",pgGetDirectoryAddress());
  sign("checking address space %x, directory @ %x : effective pdbr=%x\n",
	pgCurrSpace(),pgCurrSpace()->directory,
	pgAddress(pgCurrSpace()->directory[PG_TBL_ENTRIES-2]));

  anykey();

  if (!_restoreSingleton(mos,newSpace,nbmos)) 
    errsign(0,"failed to restore singleton classes\n");


  sign("creating new area set for the new address space");
  if (!(newSpace->areas=pgAreaSetCreate()))
    errlog(KLOG_ERROR,0,"failed to build another area set");

  if (!_restoreOthers(mos,newSpace,nbmos))
    errsign(0,"failed to restore memory classes");

  if (pinit) pinit(job);

    
  return intleave(SUCCESS);


#ifdef __PORTED__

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
#endif
 fail:
  if (mos) kfree(mos);
  if (pgCurrSpace()==newSpace) pgSwitchSpace(parent->space);
  if (newSpace->areas) 
    log(KLOG_WARNING,0,"no function to delete the areas tree");
  return FAIL;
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
#ifdef __OBSOLETE__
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
	if (mc && mc->handler && (mc->flags&MO_HANDLE_TERMINATE)) {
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
      ksemKill(proc->space->lock);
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
#endif
}


#ifdef __OBSOLETE__
//! retrieve an address space from it's CR3 value.
kError spaceSearch(void *s, register struct pgASMsg *m)
{
  enter(DBPAGING|DBSUB,"space::search");
  if (m->descriptor=avlFind(addressSpaces,&m->key))
    return intleave(KERR_OK);
  else return intleave(KERR_NOENT);
}
#endif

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
  if (!hydeRegisterJob) errlog(KLOG_ERROR,KERR_NOENT,"NULL hydeRegisterJob!");
  ok=hydeRegisterJob("newProcess",newProcessJob);
  ok=ok && hydeRegisterJob("killProcess",killProcessJob);

  sign("creating a new AVL tree for address spaces (avlNew=%x)...\n",
	avlNew);
  if (ok) {
    addressSpaces=avlNew(sizeof(pgSpace),sizeof(dword),setIntCompare);
    if (addressSpaces) avlAdd(addressSpaces,pgCurrSpace(),NULL);
  }
  sign("all done\n");
  return intleave(ok && addressSpaces);
}

/*! @} */

client("sys.paging","frameViewer") pgViewerClient=KDS_DEFER_LINK;
