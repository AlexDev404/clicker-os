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
 ** newSpaceJob - killProcessJob : back-end for spaceCtor/Dtor    **
 **   those jobs are registered dynamically into the procman syst.**
 **---------------------------------------------------------------**
 ** I M P O R T A N T   N O T E                                   **
 ** ---------------------------                                   **
 ** Since the 'newSpace' job is executed by mrHyde, it may have   **
 ** only one address space creation running at any time, which    **
 ** allow simplifications for some access controls.               **
 **---------------------------------------------------------------**
 ** Initial release : pype - 12.07.01                             **
 ** Last debug :                                                  **
 **   pype - 1.4.2 - inserting use of memory classes IDs for clone**
 **   pype - 19.8.3- using KDS2 require changing types of pgGetFrm**
 **     and pgRlsFrm() from function pointers to pure functions   **
 **   pype - 1.10.3- allocate a semaphore for locking directory   **
 *******************************************************************/

#define __SYS__PAGING_SPACE_PREFIX(x) pgSpace##x
#define __SYS__PAGING_FRAMEVIEWER_PREFIX(x) pgViewer##x
#include <api/kernel.api>
#include <sys/global.h>

#include <api/kpaging.api>
#include <sys/process.h>
//#include <sys/thread.h>
#include <koLib/setavl.h>
#include <koLib/cursor.h>
#include <mem/pgareas.h>
#include <slang.h>

#include "noexport.h"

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
 *
 *  /!\ singleton naturally share their tables accross address
 *      spaces. If one doesn't wish that property, it will have
 *      to patch the directory on its own ...
 *  
 *      Once the WELCOME message has returned successfully, the
 *      range of tables defined by the mos entry will be tagged
 *      as 'fresh' automatically...
 */
static 
kStatus _restoreSingleton(moSerialized *mos, pgSpace *newSpace, int nbmos,
			  bits tables[])
{
  int i;
  moClass *clss=NULL;
  moObject *obj=NULL;
  enter(DBMEM|DBPAGING|DBMISC,"pager2::restore(singleton)");

  for (i=0;i<nbmos;i++) {
    if (!mos[i].classname || mos[i].classname == MO_DISCARDED_MAGIC) continue;
    clss=moFindSystemClass(mos[i].classname);
    if (!clss || clss->mode!=MOCLASS_SINGLETON) continue;
    sign("[%i]: detected singleton class %s",i,clss->pname);
    anykey();    

    /* on a singleton class, 'RESTORE' command simply returns the 
     * singleton object.
     */

    
      /*      kMutex interrupts;
	      kSysLock(&interrupts);*/
      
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
      mos[i].classname=MO_DESERIALIZED_SINGLETON_MAGIC;
      mos[i].args=obj;
      
      sign("marking tables %i .. %i refreshed\n",PG_DIRIDX(mos[i].base),
	   PG_DIRIDX(mos[i].base+mos[i].size));
      setRangeBits(tables, PG_DIRIDX(mos[i].base), 
		   PG_DIRIDX(mos[i].base+mos[i].size), 1);
      //      kSysUnlock(&interrupts);
  }
  anykey();
  return intleave(SUCCESS);
}

extern moClass moPoolClass;

/*!
 *  /!\ before sending the 'restore' command to the object, we 
 *      will check if any of the table that is covered by an  
 *      object has been 'refreshed' or not and create a local 
 *      copy of that table
 */
static 
kStatus _restoreOthers(moSerialized *mos, pgSpace *newSpace, int nbmos, 
		       bits tables[])
{  
  int i;
  moClass *moc=NULL;
  moObject *moo=NULL;

  enter(DBMEM|DBPAGING|DBMISC,"pager2::restore");

  for (i=0;i<nbmos;i++) {
    if (mos[i].classname == MO_DISCARDED_MAGIC) {
      /** discarded object will be inserted as POOL space. 
       *  The only way to have the area 'merged' with other available
       *  areas is to 'release' it, but this implies that it must first
       *  belong to the tree under an object.
       **/
      static moClass tmpc={pname:"tmp" __FUNCTION__ };
      static moObject tmpo={_class:&tmpc};

      if (!(pgaSetup(newSpace->areas,mos[i].base,mos[i].base+mos[i].size, &tmpo))
	  || !(pgaRelease(newSpace->areas,mos[i].base,mos[i].base+mos[i].size,
			  &tmpo, NULL)))
	errlog(KLOG_ERROR,0,"cannot release %x .. %x for <discarded>@%x",
	       mos[i].base,mos[i].base+mos[i].size, mos[i].classname,moo);
    } else {
      if (mos[i].classname != MO_DESERIALIZED_SINGLETON_MAGIC) {
	int t;
	/* make sure any page table has been properly cloned before
	 * attempting to hack on the pages.
	 */
	for (t=PG_DIRIDX(mos[i].base);t<=PG_DIRIDX(mos[i].base+mos[i].size);t++) {
	  if (bitGet(tables,t)) {
	    if (!pgViewerReplace(PG_VADDR(PG_TBL_ENTRIES-2,t,0))==MM_NOTFOUND)
	      errlog(KLOG_ERROR,0,"failed to check table %i for class %s\n",t,
		     mos[i].classname);
	    sign("marking table [%i] refreshed\n",t);
	    bitSet(tables,t,1);
	    pgFlushTlbs();
	  }
	}
	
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
      } else {
	/** singleton objects have already been restored. **/
	moo=mos[i].args;
	moc=moo->_class;
      }
      /** singletons and 'regular' objects. no 'discarded' here... **/


      sign("[%i ]adding mo@%x of class@%x [%x#%x]",
	   i,moo,moc,mos[i].base,mos[i].size);
      anykey();
      /* finally, the object is added to the new pgAreas tree and greeted.
       */
      if (!(pgaSetup(newSpace->areas,mos[i].base,mos[i].base+mos[i].size, moo)))
	errlog(KLOG_ERROR,0,"cannot setup %x .. %x for %s@%x",
	       mos[i].base,mos[i].base+mos[i].size, mos[i].classname,moo);
      if (mos[i].classname != MO_DESERIALIZED_SINGLETON_MAGIC) {
	if (!(moSend(moo,MOCMD(WELCOMESPACE,mos+i))))
	  errlog(KLOG_ERROR,0,"cannot send greeting to the memory object");
      }      
      sign("done\n");
    }
  }
  return intleave(SUCCESS);
}



//-------------------------------------------------------------------
//! Builds a new address space
/*! Needs a copy mode (hint for class about how "clean" the new space
 *  would be)
 *  \sa pgSpaceCopyMode, _newSpaceJob()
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

  if (!(newtbl=a2l(pgViewerMap(dirframe))))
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
  hydePostJob(HYDE_NEWSPACE|HYDE_EXTRA(m->mode&PG_SPACEMODE),
	      me,getSysGlocals()->thread->pnfo,m->init,
	      (m->mode&PG_WAIT_NEW_SPACE)?HYDE_SYNC:HYDE_NOWAIT);
  pgViewerUnmap(l2a(newtbl),dirframe);

  log(KLOG_LOG,0,"hyde's job completed. pgSpace ready.");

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
  hydePostJob(HYDE_KILLSPACE,tokill,lastchance,(void*)m->pid,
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
	 area=move(cur,SET_SEEKNEXT),i++) {
      moObject *owner=area->k.uid->owner;
      
      if (!owner) continue;

      mos[i]=(moSerialized){
	classname:owner->_class->pname,
	base:area->k.base,
	size:area->k.limit-area->k.base,
	(void*)copymode,
      };
      
      sign("%s@%x[%x .. %x]",owner->_class->pname,owner,
	   area->k.base,area->k.limit);
      anykey();
      if (moSend(area->k.uid->owner,MOCMD(PREPARESPACE,&(mos[i])))) {
	sign("@%x\n",mos[i].args);
      } else {
	mos[i].classname=MO_DISCARDED_MAGIC;
	sign("discarded\n");
      }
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


static inline pgEntry *pgMapEntry(register vaddr_t apos)
{
  return (pgEntry*)a2l((vaddr_t)0xff800000+(apos>>12)*sizeof(pgEntry));
}

#define chck_mapping(why)   log(KLOG_LOG,0, why " PDE[1]=%x, PTE[1023]=%x, %x", newSpace->directory[1], pgMapEntry(0x7FF000)->raw, *((dword*)a2l(0x7FF000)))

#define check_mapping(why) chck_mapping(why); pgFlushTlbs(); chck_mapping("-" why)


//! end-of-initialisation for spaceCtor
/*! This will sweep the page directory and send a CLONE command to
 *  every memory class (except for those which delegated that task
 *  to the newSpaceJob itself :)
 */
kStatus newSpaceJob(struct kMsg *job)
{
  moSerialized *mos=NULL;
  int nbmos,i;

  pgSpace *newSpace=(pgSpace*)job->data[0];
  kProcess *parent=(kProcess*)job->data[1];
  pgSpaceInitFct* pinit=(pgSpaceInitFct*)job->data[2];
  enum pgSpaceCopyMode copyMode=job->code>>16;

  bits tables[bitarray(PG_TBL_ENTRIES,1)];
  memset(tables,0,bitarray(PG_TBL_ENTRIES,1)*sizeof(bits));
  /* protect system areas */
  bitSet(tables,0,1);
  bitSet(tables,PG_TBL_ENTRIES-2,1);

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

  {
    kStatus ok=FAIL;

    pgSwitchSpace(newSpace);

    sign("PDBR is now %x\n",pgGetDirectoryAddress());
    sign("checking address space %x, directory @ %x : effective pdbr=%x\n",
	 pgCurrSpace(),pgCurrSpace()->directory,
	 pgAddress(pgCurrSpace()->directory[PG_TBL_ENTRIES-2]));
    
    anykey();
    
    ok=_restoreSingleton(mos,newSpace,nbmos,tables);
    sign("creating new area set for the new address space");
    pgFlushTlbs();
    //check_mapping("(before)");
    //    kalloc(KMEM_USER,4000);
    //check_mapping("(after) ");

    if (ok)
      ok=(newSpace->areas=pgAreaSetCreate()) && (newSpace->areas->lock) && 
	(newSpace->areas->byAddr) && (newSpace->areas->bySize);
    //    check_mapping("(areas) ");


    if (ok)
      ok=_restoreOthers(mos,newSpace,nbmos,tables);
    //    check_mapping("(others)");

    if (ok) {
      sign("now releasing unneeded page tables:");
      anykey();
      for (i=0;i<PG_TBL_ENTRIES;i++) {
	if (!bitGet(tables,i)) {
	  if (newSpace->directory[i].raw) {
	    sign("[%i]",i);
	    anykey();
	    newSpace->directory[i].raw=0;
	  }
	}
      }
    }
    pgFlushTlbs();
    //    check_mapping("(final) ");
    if (!ok) errlog(KLOG_ERROR,0,"failed to build restore space (early)");
  }



  if (pinit && !(pinit(job)))
    errlog(KLOG_ERROR,0,"custom initialisation failed\n");

  log(KLOG_DEBUG,0,"pgspace created. returning to space %x",
      parent->space->pdbr_copy);
  
  //  check_mapping("(init)   ");

  pgSwitchSpace(parent->space);
  
  return intleave(SUCCESS);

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

kStatus killSpaceJob(struct kMsg *job)
{

  kProcess *proc=job->data[0];
  procKillLastChanceFct *lastchance=(procKillLastChanceFct*)job->data[1];
  kPid pid=(kPid)job->data[2];
  bits tables[bitarray(PG_TBL_ENTRIES,1)];
  
  enter(DBPROC,"killSpaceJob");

  //! bits sets indicates tables that should be released.
  memset(tables,0,bitarray(PG_TBL_ENTRIES,1)*sizeof(bits));
  
#ifdef __PARANOIA__
  {
    kProcess* trueproc;

    sign("checking process coherency:");
    trueproc=pidLookup(pid);
    if (proc!=trueproc) {
      log(KLOG_WARNING,0,"Get a incoherent process %x (pid[%i]=%x)",
	proc,pid,trueproc);
      return intleave(FAIL);
    }
  }
#endif
  if (!avlFind(addressSpaces,(void*)&(proc->space->pdbr_copy)))
    log(KLOG_WARNING,0,"Address space %x isn't registered!",
	proc->space->pdbr_copy);
  
  sign("moving into the new address space (pdbr=%x)...\n",proc->space->pdbr_copy);
  pgSwitchSpace(proc->space);
  sign("PDBR is now %x\n",pgGetDirectoryAddress());
  
  if (lastchance && lastchance(proc)) {
    pgSpace *space=proc->space;
    avlCursor *cur=NULL;
    setcursor_move *move=NULL;
    struct pga_internal_ad *area=NULL;
    int i;
    int singletons=0;
    moObject **singletab=NULL;

    sign("cleaning up address space:\n");
    anykey();
    
    if (!(cur=(avlCursor*)avlMap(space->areas->byAddr)))
      errsign(0,"failed to create a cursor on pgAreas");
    move=cur->_class->move;
    
    /** PASS ONE
     * warn everybody that needs it that the address space is 
     * being TERMINATEd
     **/
    
    for (i=0, area=move(cur,SET_SEEKBOF);area;
	 area=move(cur,SET_SEEKNEXT),i++) {
      moObject *owner=area->k.uid->owner;
      
      if (!owner || !owner->_class)
	errsign(0,"invalid object %x for area [%x..%x]\n",
		owner, area->k.base, area->k.limit);
      
      if (owner->_class->mode==MOCLASS_POOL) continue;
      if (owner->_class->mode==MOCLASS_SINGLETON) singletons++;

      sign("terminating %s@%x [%x..%x]",owner->_class->pname,owner,
	   area->k.base,area->k.limit);
      anykey();
      if (moSend(owner, MOCMD(TERMINATE,area))) sign(" ok\n");
      else errsign(0," failed\n");
      
      //
    }

    sign("%i singleton objects identified.\n", singletons);
    singletab=kalloc(KMEM_KERNEL,sizeof(moObject*)*singletons);
    singletons=0;
 
    /** PASS TWO:
     *  destroy every non-singleton memory object
     */
    
    for (i=0, area=move(cur,SET_SEEKBOF);area;
	 area=move(cur,SET_SEEKNEXT),i++) {
      moObject *owner=area->k.uid->owner;
      
      if (owner->_class->mode!=MOCLASS_SINGLETON) {
	sign("destroying %s@%x [%x..%x]",owner->_class->pname,owner,
	     area->k.base,area->k.limit);
	anykey();
	if (owner->_class->destroy)
	  owner->_class->destroy(owner->_class, owner);
	setRangeBits(tables, PG_DIRIDX(area->k.base), 
		     PG_DIRIDX(area->k.limit), 1);
      } else {
	/** we cannot simply sweep the area tree to free singletons
	 *  since that tree is held *by* a singleton object :)
	 */
	sign("recording singleton %s\n",owner->_class->pname);
	singletab[singletons++]=owner;
      }
    }
    sign("%i singleton objects remaining\n", singletons);
    cur->_class->kill(cur);
    proc->space->areas=NULL;
    
    /** PASS THREE:
     *  now destroy destroyable singletons.
     */

    for (i=0; i<singletons; i++) {
      moObject *owner=singletab[i];
      
      if (owner->_class->mode!=MOCLASS_SINGLETON) {
	log(KLOG_WARNING,0,"unexpected %s@%x [%x..%x] while killing singletons",
	    owner->_class->pname,owner, area->k.base,area->k.limit);
      } else {
	if (owner->_class->destroy) {
	  sign("destroying singleton %s@%x", owner->_class->pname, owner);
	  owner->_class->destroy(owner->_class, owner);
	  setRangeBits(tables, PG_DIRIDX(area->k.base), 
		       PG_DIRIDX(area->k.limit), 1);
	}
      }
    }

    sign("done. releasing table of singletons\n");
    kfree(singletab);


    /** PASS FOUR: 
     *  destroy remaining pages tables.
     */
    
    sign("releasing page tables\n");
    anykey();
    for (i=0; i<PG_TBL_ENTRIES; i++) {
      if (bitGet(tables,i)) {
	mmAddr_t frame;
	if (!pgIsPresent(space->directory[i])) continue;
	sign("[%i]",i);
	anykey();
	frame=pgFrameNo(space->directory[i]);
	mmPage(frame,MM_FREE,MM_PAGED);
      }
    }
    

    // okay, now nearly everything is done, let's just turn back to a 'safe'
    // place.

    sign("finalizing termination.\n");
    anykey();
    {
      kProcess *sysP=&sysProcess;
      pgSpace *deleted;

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
      anykey();
      mmPage((mmAddr_t)proc->space->pdbr_copy/PG_SIZE,MM_FREE,MM_PAGED);

      sign("releasing space descriptor %x and process descriptor %x\n",
	   proc->space,proc);
      kownKill(proc->space->lock);
      kfree(proc->space);
#ifdef __PORTED__
#endif
      sign("all done\n");
    }
  }


  return intleave(SUCCESS);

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
  sign("registering newSpace job for ProcessManager...\n");
  if (!hydeRegisterJob) errlog(KLOG_ERROR,KERR_NOENT,"NULL hydeRegisterJob!");
  ok=hydeRegisterJob("newSpace",newSpaceJob);
  ok=ok && hydeRegisterJob("killSpace",killSpaceJob);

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
