/************************************************************
 ** Support code for the resource & errors tracking system **
 **--------------------------------------------------------**
 ** This component allows to keep track of what's being done*
 ** in a long action and what will have to be undone if the**
 ** action is cancelled.                                   **
 **                                                        **
 ** kActions framework also allows the LOG to be more effi-**
 ** -cient, keeping track of things that happen during a   **
 ** given action in an action-dedicated buffer that can be **
 ** simply dismissed if the action succesfully completes.  **
 **--------------------------------------------------------**
 ** Note: we need to maintain a 'pool' of log buffers to   **
 ** avoid excessive kernel memory fragmentation due to     **
 ** repeated alloc/release interleaved with other process' **
 ** operations.                                            **
 **--------------------------------------------------------**
 ** Initial release: pype@25.04.08                         **
 ************************************************************/
@plugin "symbols.pl","client.pl","list.pl"

#include <sys/global.h>

client "sys.error":log as log;

#include <sys/tracking.h>
#include <koLib/strbuff.h>
#include <mem/cellman.h>


//! individual message's maximum length 
#define DEFAULT_LOGGER_CHUNK 2048

cmObject* logsProvider=NULL;
kSemaphore *providersLock=NULL;

cmInit logsInit={
  KMEM_KERNEL,KMEM_KERNEL,
  DEFAULT_LOGGER_CHUNK+sizeof(kStringBuffer),
  65536,
  8,
};

/** warning: procman.c depends on this. **/
struct ActionLogEntry {
  kError _errno;
  unsigned size;
  char msg[0];
};



#define assert(e,x,y...) if(!(e)) { log(KLOG_PANIC,0,##y); logBackTrace(0); fatal(x); }


#ifdef __PARANOIA__
#define panic(x,y...) do { log(KLOG_PANIC,0,##y); logBackTrace(0); fatal(x); } while(0)
static unsigned _count_avl_cells(cmObject *provider)
{
  unsigned count=0;
  struct cmBlockHead *cbh=NULL;
  for (cbh=provider->block.list;cbh;cbh=cbh->next) {
    cmCell* c=cbh->cells;
    unsigned crosscheck;
    count+=cbh->nbcell;
    for (crosscheck=0;c;c=c->next) 
      if ((void*)c > (void*)cbh && (void*)c < ((void*)cbh)+
	  provider->block.cells*provider->block.size)
	crosscheck++;
      else panic("cells address","cell %x listed by block %x is out of range",
		 c,cbh);
    if (crosscheck!=cbh->nbcell) 
      panic("cells count","expected %i cells in block %x, but only %i found",
	    cbh->nbcell,cbh,crosscheck);
  }
  for (cbh=provider->block.pool;cbh;cbh=cbh->next) {
    /* these blocks are in the pool so all the cells are available */
    count+=provider->block.cells;
  }
  return count;
}
#else 
/** if you see repeated '1337', that means counting has been disabled **/
#define _count_avl_cells(provider) 1337
#endif

static void _releaseLogger(kStringBuffer *logger)
{

  // the 'alignment' test makes no sense:
  //  - we have a _block_ that is aligned on 64K barrier
  //  - the block starts with cmBlockHead
  //  - then you have any amount of cellSize ... 

    ksemWait(providersLock);
    cmFree(logsProvider,logger);
    ksemSignal(providersLock);
}



//! all the pages containing the log are returned 
/*! by invoking this, the action's log is cleared. Note that if the 
 *  action is nested into another one, 'log pages' from the nesting
 *  action might get damaged too.
 */
void _dropLog(kAction *action)
{
  enter(DBNFO,"tracking::dropLog");

  log(KLOG_LOGDEBUG,0,"dropping log of %s#%i@%x (%i left)",action->pname,
      action->serial,action->logger,_count_avl_cells(logsProvider));
  while (action->logger) {
    kStringBuffer *logger=action->logger;
    action->logger=logger->prev;
    sign("action %x still has logger %x",action, action->logger);
    _releaseLogger(logger);
  }
  action->logger=NULL;
  leave();
}





//! give a 'logger' to the current action.
/*! this is automatically called by kaStep() if it detects there's no logger or if
 *  the current logger is no longer large enough to contain the next message.
 *  the loggers are chained together to offer the whole action log.
 */
void _attachLogger(kAction *current)
{
  kStringBuffer *sb;
  enter(DBNFO,"tracking::attachlog");

  ksemWait(providersLock);
  sb=cmNew(logsProvider);
  ksemSignal(providersLock);

  assert(sb,"no memory","no logs memory left for %s#%i (@%x, %i left)",
	 current->pname,current->serial,logsProvider,_count_avl_cells(logsProvider));
 
  if(current->logger)
    log(KLOG_LOGDEBUG,0,"action %s already has logger %x (new=%x, prev=%x)",
	current->pname, current->logger, sb, current->prev);
  else log(KLOG_LOGDEBUG,0,"new log %x attached to %s#%i",sb,current->pname,
	   current->serial);
  *sb=(kStringBuffer) {
    cbuffer:(char*)(sb+1),
    max:DEFAULT_LOGGER_CHUNK,
    used:0,
    prev:current->logger,
  };
  assert(current->logger!=sb,"loggers loop","loggers loop in %s#%i",
	 current->pname, current->serial);
  
  current->logger=sb;
  leave();
}

//! sweeps a list of kOperations, freeing each cell.
void _discardOperations(@list(kOperation*) list)
{
  while(list) {
    kOperation *cell=car list;
    koList *next=cdr list;
    
    cmFree(kolistCellProvider,cell);
    cmFree(kolistCellProvider,list);
    list=next;
  }
}


//! sweeps a list of kOperation and perform them all. 
/*!  the list of 'cleaner' operations is performed when one completes the action
 *   and the list of 'undo' operations is performed when the action is cancelled
 *   each 'performed' operation actually invoke the 'fct(item)' of the kOperation.
 */
void _performOperations(@list(kOperation*) lst)
{
  while(lst) {
    kOperation *op=car lst;
    koList *next=cdr lst;
    
    if ((void*)op->d.fct>(void*)PG_SIZE) {
      kaStep("cleanup: %x(%x)",op->d.fct,op->d.item);
      op->d.fct(op->d.item);
    } else {
      if (op->d.fct) {
	/* see kaPushError: we have 'op=lCons(errno, message)' */
	koList* err=op;
	log(KLOG_ERROR,(int)op->d.fct,"errno=%i in %s",(unsigned)err->data,(char*)err->next);
      }
    }
    cmFree(kolistCellProvider,op);
    cmFree(kolistCellProvider,lst);
    lst=next;
  }
}



group "ksyms.kAction" {

  //! catch the current CPU state into kAction for later resume
  /*! return 'true' if some error is being caught. 'false' if just
   *  setting up the 'catch point'
   */
  kStatus public kaCatch(kAction *toLog, struct cpuTrackState *abort)
    {
      kaCaptureCpu(abort);
      toLog->abort=abort;
      toLog->flags|=KACTION_ABORTSTATE;
      return 0;
    }

  //! aborts the current action and try to branch to the closest 'abort point'
  /*! if some 'abort point' can be found, this function does not return and 
   *  branch there instead. If no abort point is found, the function just return
   *  to the caller which should then panic appropriately.
   *  All the "nested" actions that have no abort point are cancelled on the way,
   *  but cancelling the "master" action remains the responsibility of the abort
   *  point.
   */
  void public kaThrow(kAction *toLog)
    {
      kAction* candidate;
      for (candidate=toLog; candidate; candidate=kCancelAction()) {
	kprintc(&(banners[2]),"kaThrow @%x pname=%x flags=%2x ?",
		candidate,candidate->pname,candidate->flags);
	if (candidate->flags & KACTION_ABORTSTATE) {
	  kprintc(&(banners[2]),"kaThrow(CPU to esp=%x, eip=%x, ebp=%x)",
		  candidate->abort->sp, candidate->abort->ip, candidate->abort->bp);
	  kaRestoreCpu(candidate->abort);
	}
      }
    }
  
  /*! \todo: the log will be weirdly displayed, since the list is reverse-ordered
   *  this function is 'manually' called at various points such as irqDefaultHandler
   *  or debugHandler by the mean of _dumpLog(kGetAction());
   */
  void public kaDumpLog(kAction *toLog)
    {
      struct ActionLogEntry *ale;
      if (!toLog) return;
      enter(DBNFO,"tracking::dumpLog");
      log(KLOG_ERROR,0,"%s %s#%i cancelled on %x (%i)",
	  toLog->_class?toLog->_class:"<init>", toLog->pname, toLog->serial,
	  toLog->object, errno); 

      while (toLog->logger) {
	kStringBuffer *logger=toLog->logger;
	ale=(struct ActionLogEntry*) sString(logger);
	while ((char*)ale < sHere(logger)) {
	  if(ale->_errno) 
	    log(KLOG_CONT,0,"%s!%i>  %s",toLog->pname,ale->_errno, ale->msg);
	  else log(KLOG_CONT,0,"%s>  %s",toLog->pname,ale->msg);
	  ale=(struct ActionLogEntry*)((char*)(ale+1)+ale->size);
	}
	toLog->logger=logger->prev;
	log(KLOG_LOGDEBUG,0,"done with logger %x. freeing",logger);
	_releaseLogger(logger);
      }
      leave();
    }

  //! this defines a new 'current action' descriptor.
  /*! the current action has no 'undo' operation and chains back to
   *  the former current action.
   */
  void export("setup") kSetAction(struct kAction *action, char *pname) 
    {
      static unsigned serial=1;
      struct sysGlocals *sg=getSysGlocals();
      kAction *previous=sg->action;
      enter(DBNFO,"tracking::setaction");
      action->prev=previous;
      action->pname=pname;
      action->serial=serial++;
      action->undo=NULL;
      action->cleaner=NULL;
      action->_class=NULL;
      action->flags=0;
      if (previous) {
	kaStep("[starting %s]",pname);
	action->logger=previous->logger;
	action->listen=previous->listen;
	log(KLOG_LOGDEBUG,0,"set up '%s#%i'@%x(log=%x), nested in %s (log=%x)",
	    pname,action->serial,
	    action,action->logger,previous?previous->pname:"(noname)",
	    previous->logger);
	if (action->logger) action->flags=KACTION_NESTED;
      } else {
	action->logger=NULL;
	action->listen=NULL;
	sign("set up action %s#%i@%x (logger=%x)\n",
	     pname,action->serial,action,action->logger);
      }
      sg->action=action;
      leave();
    }

 
  //! report a step in the action.
  /*! if no 'action log' is available, we create one.
   */
  void export("sreport") kaStep(char* format, ...)
    {
      va_list args;
      int msize;
      struct ActionLogEntry* meta;
      kAction* current=kGetAction();
      
      if (!current) return;
      if (!format) fatal("null format for kaStep ??");

      va_start(args, format);
      sign("*"); va_sign(format, args); sign("\n");
      msize=ktellsize(args,format);
      if (msize+sizeof(struct ActionLogEntry)+1>DEFAULT_LOGGER_CHUNK) {
	log(KLOG_WARNING,0,"step too long for history of action %s %s",
	    current->_class?current->_class:"<init>", current->pname);
	return;
      }

      if (!current->logger) _attachLogger(current);
      if (sLen(current->logger)<msize+sizeof(struct ActionLogEntry)+1) 
	_attachLogger(current);
      
      meta=(struct ActionLogEntry*)sHere(current->logger);
      *meta=(struct ActionLogEntry){errno,msize+1};

      kformat(args,format,meta->msg);

      current->logger->used+=msize+1+sizeof(*meta);
    }

  //! removes the current action and discards the whole undo list
  /*! notice that 'discarding' the list does *not* call any of the
   *  'undo' operations. It does, however, free memory used by the
   *  list.
   */
  void export("complete") kCompleteAction(void)
    {
      kAction *current=kGetAction(),*previous;
      log(KLOG_LOGDEBUG,0,"complete: %x, undo@%x, clean@%x",current,
	  current->undo, current->cleaner);
      _discardOperations(current->undo);
      _performOperations(current->cleaner);


      kDropAction();
      previous=kGetAction();
      /**
       * note: if the action is nested, what we actually should do is 
       * rolling back to the state _prior_ the action's start and post the
       * 'done' message.
       */
      if (!(current->flags&KACTION_NESTED))
	_dropLog(current);
      else {
	// here we _should_ have previous != NULL 
	log(KLOG_LOGDEBUG,0,"keeping log of [done %s] for [%s] (%i left)",
	    current->pname,previous->pname,_count_avl_cells(logsProvider));
	while (current->logger && 
	       current->logger!=previous->logger) {
	  kStringBuffer *logger=current->logger;
	  current->logger=logger->prev;
	  sign("action %x still has logger %x",current, current->logger);
	  _releaseLogger(logger);
	}
	if (previous->logger) kaStep("[%s done]",current->pname);
      }

    }


  kAction* export("cancel") kCancelAction(void)
    {
      kAction *current=kGetAction();
      kAction *previous=NULL;
   
      if (!current) return NULL;
      /** do not abort twice the same stuff. **/
      if (current->flags & KACTION_ABORTED) return current->prev;
      current->flags|=KACTION_ABORTED;
      if (current->logger) kaStep("[cancel %s]",current->pname);
      kDropAction();
      previous=kGetAction();
      if (!(current->flags&KACTION_NESTED))
	_dropLog(current);
      else previous->logger=current->logger;

      _performOperations(current->undo);
      _discardOperations(current->cleaner);
      return previous;
    }
}


/**** modinit ****
 {"kAction::list",INIT_STAGE3|INIT_CORE,kActionInit},
******************/

/**** modinit_h ****/
kStatus kActionInit()
{
  moObject *it;
  enter(DBMISC,"kAction::init()");
  if (!( providersLock=ksemNew(1) )) return intleave(FAIL);

  if(( it=cmCoreClass._.create(&(cmCoreClass._),&logsInit) )){
    sign("okay, got the memory object...\n");
    logsProvider=(cmObject*)it;
    return intleave(SUCCESS);
    
  }
  return intleave(FAIL);
}
