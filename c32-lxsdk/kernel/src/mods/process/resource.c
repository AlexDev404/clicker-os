/*************************************************************************
 ** Process Resources management                                        **
 **---------------------------------------------------------------------**
 ** These functions allow storing of USER RESOURCE for the process.     **
 ** User resource are the key for System calls in Clicker: a system call**
 ** will always refer to a resource (a rID) and a method number in this **
 ** resource (mID) to identify the operation to be performed.           **
 **---------------------------------------------------------------------**
 ** TODO : allow reuse of resource slot when possible (keep the table   **
 **        compact like unix file descriptors)                          **
 ** TODO : try to move this into the "userlevel support" module         **
 **---------------------------------------------------------------------**
 ** Initial release : pype - 16.08.01                                   **
 ** Last debug : pype - 26.10.01 - lot of debugs                        **
 *************************************************************************/
@plugin "symbols.pl","client.pl","error.pl"
symbols "process";
using "sys.process":pidTable as pid;
client "sys.scheduler":default as thread;

#include <sys/resource.h>
#include <sys/thread.h>
#include <sys/process.h>
#include <sys/tracking.h>

kdsNamer *kresClasses=NULL;
kresClass processResourceClass;

/*! \addtogroup modprocess
 * @{
 */

//------------------------------------------------------------------------
//! Check a resource for global access.
/*! \error: KERR_NOENT if the rid is invalid (out of bounds or free slot)
 *  \error: KERR_DENIED if the current thread does not match the owner
 *///---------------------------------------------------------------------
kStatus kresCheck(kresSegment *seg,word rid)
{
  kStatus ok=FAIL;
  kResource *r;
  if ((rid >= seg->avl) || !(seg->handle[rid].state & KRES_USED)) {
    seterrno(KERR_NOENT);
    kaStep("asked for rid=%x in resource segment %x while max is %x\n"
	   "resource state is %s", (int)rid,seg,(int)seg->avl,
	   (rid<seg->avl)?"unused":"illegal");
    sign("asked for rid=%x in resource segment %x while max is %x\n"
	 "resource state is %s", (int)rid,seg,(int)seg->avl,
	 (rid<seg->avl)?"unused":"illegal"
	 );
    anykey();
  }
  else {
    r=seg->handle+rid;
    if (r->owner && r->owner!=kCurrentTask())
      seterrno(KERR_DENIED);
    else ok=SUCCESS;
  }
  return ok;
}

//--------------------------------------------------------------------
//! handles a system call.
/*! the stub attach to interrupt SYSCALL (usually 0x31) will
 *  push registers into a kresParams and then call this function.
 *  the value in %eax is split in a ResourceID and a MethodID
 *  and identifies a unique method to be called on a system object.
 *///-----------------------------------------------------------------
kStatus kresCallHandler(kresParams *p)
{
  @error=(-1);
  kresSegment *seg=getSysGlocals()->thread->pnfo->resources;
  kresClass *_class;
  kAction syscall;
  kStatus result;

  enter(DBMISC|DBSCALL,"kResource::sysCallHandler");
  kSetAction(&syscall,"syscall");
  kaStep("SYSCALL resource %i, method %i:",p->rid,p->mid);
  
  if (!kresCheck(seg,p->rid)) errka(0,"resource check failed");
  _class=seg->handle[p->rid]._class;
  sign("target rid %i of class %s\n",p->rid,_class?_class->id:"<no class>");
  if (!_class || _class->nbMethods <= p->mid) 
    errka(KERR_MCODE,"invalid mID %i (max=%i) for resource %i",
	  p->mid,_class->nbMethods,p->rid);
  
  sign("calling method %i[%x] on object %x",
       p->mid, _class->method[p->mid], seg->handle[p->rid].descr);
  
  result=_class->method[p->mid](seg->handle+p->rid,p);
  kCompleteAction();
  return intleave(result);

  @error {
    kCancelAction();
  }
}

group "ksyms" {

//----------------------------------------------------------------------------
//! Creates a new resource.
/*! note that shortid is a 4 characters string terminated by a NULL extracted
 *  from a 32bit identifier given by the user.
 *  The resource class' constructor should adjust the resource slot (state,
 *  descriptor ...) and can only rely on the "class" field to have been filled.
 *  It is also expected to return a false boolean value if creation failed.
 *
 *  The parameters (registers value) order and meaning are specific to the 
 *  resource class.
 *///-------------------------------------------------------------------------
kStatus public kresRegister(char *shortid, kresParams *p)
{
  kresClass *_class;
  struct kresSegment *seg=getSysGlocals()->thread->pnfo->resources;
  static char* state_pname[]={"free","used","nokill","killin"};
  int no=0;
  @error=(no);

  enter(DBSCALL,"kResource::register");
  _class=(kresClass*)kdsLookup(kresClasses,shortid,NULL).ptr;
  //  kSysLock(seg->lock);
  if (_class && seg->avl < seg->max) {
    sign("registering new resource of class %s on slot %i",_class->id,seg->avl);
    memset(seg->handle+seg->avl,0,sizeof(kResource));
    seg->handle[seg->avl]._class=_class;
    if (_class->new(seg->handle+seg->avl,p)) {
	no=seg->avl++;
    } else no=0;

    sign("created resource %i = %s:%s\n",no,seg->handle[no]._class->id,
	 state_pname[seg->handle[no].state]);
    
  } else errka(KERR_NOENT,"no such resource class");
  //  kSysUnlock(seg->lock);
  return intleave(no);
}


     //----------------------------------------------------------------------
     //! Releases a resource
     /*! This will free the resource slot and mark it so that further calls
      *  with that resource ID will be referrenced as errors. If a "Kill"
      *  bit has been set in the slot's state, then we simply call the class'
      *  destroyer in addition (at least for freeing descriptor).
      *///-------------------------------------------------------------------
kStatus public kresRelease(word rid)
{
  kresSegment *seg=getSysGlocals()->thread->pnfo->resources;
  kresClass *_class;

  enter(DBSCALL,"kresource::release");
  kSysLock(seg->lock);

  if (kresCheck(seg,rid)) {
    _class=seg->handle[rid]._class;

    sign("releasing resource %x of _class %s",rid,_class?_class->id:"<no class>");
    if (_class && _class->kill && (seg->handle[rid].state&KRES_CALLKILL)) {
      sign("calling kill method");
      _class->kill(seg->handle+rid);
    }
    seg->handle[rid].state=KRES_FREE;
  }
  kSysUnlock(seg->lock);
  return intleave(SUCCESS);
}



kStatus public kresSegmentDtor()
{
  int i;
  kresSegment *seg=getSysGlocals()->thread->pnfo->resources;

  enter(DBSCALL,"kresource::release all");
  if (!seg) errsign(KERR_NOENT,"nothing to do");
  for (i=0;i<seg->avl;i++)
    kresRelease(i);
  return intleave(SUCCESS);
}

     //-------------------------------------------------------------------
     //! add a resource in a resource segment
     /*! this is a kernel-only function: it should not be called by 
      *  a user-program through an API. The main reason why it's there
      *  is to let binary programs interpreters add resources at program
      *  loading
      *  Note that the given resource (res) will be copied in the segment
      *  so it's safe to pass a stack-allocated structure to kresAddRes.
      *///----------------------------------------------------------------
int public kresAddResource(kresSegment *seg, kResource *res)
{
  int no=0;
  enter(DBMISC,"resource::add(kernel initiated)");
  if (!seg) seg=getSysGlocals()->thread->pnfo->resources;
  kSysLock(seg->lock);
  if (seg->avl < seg->max) {
    sign("adding resource of class %s on slot %i",
	res->_class?res->_class->id:"<no class>",seg->avl);
    seg->handle[seg->avl]=*res;
    no=seg->avl++;
  }
  kSysUnlock(seg->lock);
  return intleave(no);
}


     //---------------------------------------------------------------------
     //! Define a new class of resources.
     /*! all memory for the resource class should be in microkernel region.
      *  This simply adds a <shortid, class> entry in the appropriate KDS
      *  set.
      *///------------------------------------------------------------------
kStatus public kresClassRegister(char *shortid,kresClass* _class)
{
  enter(DBSCALL,"kResource::classRegister");
  return intleave(kdsRegister(kresClasses,shortid,KPTR(_class)));
}


     //-----------------------------------------------------------------
     //! Create a new resources segment.
     /*! The first resource (process itself) is automatically registered
      *  so that further system calls can be used.
      *///--------------------------------------------------------------

kresSegment* public kresSegmentCtor(int size)
{
  kresSegment* me=NULL;
  enter(DBPROC,"kresSegment::kresSegment");
  anykey();
  if (( me=(kresSegment*)kalloc(KMEM_USER, sizeof(kresSegment) +
			      size * sizeof(kResource)) )) {
    *me=(kresSegment){
	max:size,
	avl:1,
    };
    sign("kresRegister(\"proc\",NULL);");
    log(KLOG_LOG,0,"process structure %x added in resource segment %x",
	getSysGlocals()->thread->pnfo,me);
    me->handle[0]=(kResource){
	_class:&processResourceClass,
	descr:getSysGlocals()->thread->pnfo,
	state:KRES_USED,
    };

  }
  log(KLOG_LOG,0,"resource segment built at %x (%i available slots)",me,size-1);
  return xleave(me);
}
}

extern kresClass processResourceClass;
extern kresClass memobjResourceClass;
extern kresClass programResourceClass;
extern kresClass portResourceClass;

kStatus kresInit()
{
  enter(DBINIT,"kResource::init");
  anykey();
  sign("creating system.resource-class.* namespace...");
  anykey();
  if (!kdsRegister(_kds("system").set,"resource-class",KSET(NULL)))
	return intleave(FAIL);

  kresClasses=kdsLookup(NULL,"system.resource-class",NULL).set;

  if (!kresClasses) errlog(KLOG_ERROR,0,"cannot create system.resource-class");
  if (!kdsRegister(kresClasses,"proc",KPTR(&processResourceClass)))
    errlog(KLOG_ERROR,0,"cannot register system.resource-class.proc");
  if (!kdsRegister(kresClasses,"memo",KPTR(&memobjResourceClass)))
    errlog(KLOG_ERROR,0,"cannot register system.resource-class.memo");
  if (!kdsRegister(kresClasses,"port",KPTR(&portResourceClass)))
    errlog(KLOG_ERROR,0,"cannot register system.resource-class.port");
  getSysGlocals()->thread->pnfo->resources=kresSegmentCtor(4);
  return intleave(SUCCESS);
}

int _exitCall(kProcess *proc, kresParams *p)
{
  // insert code to kill the current process
  threadSuspend();
  return FAIL;
}


// ask the process to create a new resource (given a symbolic name)
int _openCall(kProcess* proc, kresParams *p)
{
  union {
    char str[5];
    dword id;
  } _class;
  int id;
  kAction syscall;

  kSetAction(&syscall,"syscreate");
  _class.id=KPARAM1(p);
  _class.str[4]=0;
  kaStep("create new resource %s",_class.str);
  id=kresRegister(_class.str,p);
  if (!id) {
    kaStep("failed to create resource of class '%s'",_class.str);
    kaDumpLog(&syscall);
  }
  kCompleteAction();
  return id;
}

int _closeCall(kResource *res, kresParams *p)
{
  return kresRelease((word)KPARAM1(p)&0xffff);
}

int _execCall(kResource *res, kresParams *p);


int _forkCall(kResource *res, kresParams *p)
{
  return 0;
}

int _threadCall(kResource *res, kresParams *p)
{
  return 0;
}

int _getPidCall(kResource *res, kresParams *p)
{
  kProcess* proc=(kProcess*)res->descr;
  log(KLOG_LOG,0,"stored process pointer is %x, current is %x",
	proc,getSysGlocals()->thread->pnfo);

  return proc->pid;
  //getSysGlocals()->thread->pnfo->pid;
}

//! PROCESS resource class
/*! a PROCESS resource is always created for slot 0 of resource segment.
 *  this resource is used for process control (exit/fork/thread/exec),
 *  but also to manage the other resources (open/close).
 */
kresClass processResourceClass={
  "process",7,NULL,NULL,{
    (kresMethod*) _exitCall, //!< end a process
    (kresMethod*) _openCall, //!< create a resource handle
    _closeCall,//!< remove a resource handle
    _forkCall, //!< duplicate this process
    _threadCall,//!< create a new thread in this process
    _execCall, //!< starts another program in a new process
    _getPidCall
  }
};

kresClass memobjResourceClass={
  "Memory Object",0,NULL,NULL,
  {
  }
};

kresDescriptor* _newPort(kResource* kr, kresParams* p)
{
  enter(DBSCALL,"kres(port)::new");
  if ((kr->extra=kpCreate(KPORT_BUSY))!=NIL_KPORT) {
    /** HACK : immediately prepare and allow any process **/
    kpPrepare(kr->extra,0);
    sign("port %i created\n",kr->extra);
    anykey();
    kr->state=KRES_USED;
    return xleave((kresDescriptor*)SUCCESS);
  }
  else return xleave((kresDescriptor*)FAIL);
}

kStatus _killPort(kResource *kr)
{
  kpRelease(kr->extra);
  return SUCCESS;
}


// ask the process to create a new resource (given a symbolic name)
int _getid(kResource* kr, kresParams *p)
{
  enter(DBSCALL,"kres(port)::getid");
  anykey();
  return intleave((unsigned)kr->extra);
}

int _prepare(kResource* kr, kresParams *p)
{
  enter(DBSCALL,"kres(port)::getid");
  kpPrepare((unsigned)kr->extra, KPARAM1(p));
  anykey();
  return intleave((unsigned)kr->extra);
}

kresClass portResourceClass={
  "port",2,_newPort, _killPort,{
    _getid, _prepare,
  }
};

/*! @} */
