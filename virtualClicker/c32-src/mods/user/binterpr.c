/* -- slang -- */
/*****************************************************************
 ** Binary Interpreter for 'PROG' format                        **
 **-------------------------------------------------------------**
 ** The binary Interpreter's task is to be able to check that a **
 ** given file is a 'PROG'ram and to load it in a new clean     **
 ** address space.
 **-------------------------------------------------------------**
 ** Initial release: 18.08.01 - second reality                  **
 *****************************************************************/
#define __MODULE__
#include <sys/global.h>
#include <glocals.h>
#include <sys/resource.h>
#include <sys/kds.h>
#include <sys/thread.h>
#include <usemod.h>
#include <api/process.h>
#include <file/program.h>
#include <einstein.h>
#include <mem/prog.h>
#include <mem/stack.h>
#include <x86/descrtbl.h>
#include <slang.h>

/*! \defgroup moduser modules.user
 *  adds support for clicker native programs (user-level).
 */


extern moClass progClass;

#define __START_THREADS__

#define PROG_MAX_RESOURCES 64
#define PROG_MAX_SELECTORS 64

#define _read(_o,_s,_t,_str) if(sread(img,_o,_s,_t)==-1) {errsign(KERR_FORMAT,"cannot read %s",_str);}

#define usrCheck(x,s) (x>=0 && x<s)

typedef int (karfct)(kresSegment *, kResource *);
typedef kresSegment* (kscfct)(int);
typedef kStatus (kcrfct)(char*, kresClass*);
typedef word (cldfct)(int);
symbols group("ksyms")

       import("kresAddResource") karfct* kresAddResource;
       import("kresSegmentCtor") kscfct* kresSegmentCtor;
       import("kresClassRegister") kcrfct* kresClassRegister;	

import("seg.ldt") cldfct* createLdt;
end

import("koLib.cellProvider") struct cmControl *kolistCellProvider=NULL;

end

#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(kThread*, x);

#ifdef __DEBUG__
#include <mem/memobj.h>
_showClasses(moClass *cl)
{
  if (cl) {
    sign("%x: [%ac]\n",
	cl,4,cl->id.name);
    _showClasses((moClass*)cl->ptrs.son[0]);
    _showClasses((moClass*)cl->ptrs.son[1]);
  }
}

_showObjects(moObject *obj)
{
   if(obj) {
     sign("%x: (%x .. %x) ctrl=%x\n",
	obj,obj->base,obj->base+obj->size, obj->controller
     );

     _showObjects((moObject*)obj->ptrs.son[0]);
     _showObjects((moObject*)obj->ptrs.son[1]);
   }
}


void _showPnfo(kProcess *pnfo)
{
  anykey();

  sign("--- process structure ---\n");
  sign("pnfo @ %x",pnfo);
  sign("pid  =%x, flags=%x\n",pnfo->pid,pnfo->flags);
  sign("space=%x, ldt  =%x\n",pnfo->ldt);
  sign("data =%x, code =%x\n",pnfo->space,pnfo->defData,pnfo->defCode);
  sign("resources @ %x\n",pnfo->resources);
  sign("-------------------------\n");
  anykey();
}
#else
#define _showClasses(cl)
#define _showPnfo(pnfo)
#endif

/*! \addtogroup moduser
 * @{
 */

symbols group("system.templates.thread")
     export("program") kThread* _userlevelThreadCtor(void (*entry)()) {
  kProcess *pnfo=getSysGlocals()->thread->pnfo;

  stkInit sp={
	size:65536,
	minsize:4,
	dataseg:pnfo->defData,
	ldt:pnfo->ldt,
	dpl:3,
	flags:0,
	cluster:pnfo->userSpace,
  };

  moClass* stackClass=NULL;
  kThread* th=NULL;

  ktInit params={
    level:3,
    stack:NULL,
  };

  enter(DBPROC,"system.templates.thread.program");
  sign("retreiving STAK memory class...");
  if (!(stackClass=moFindClass(((kid32){name:"STAK"}).id)))
	errlog(KLOG_SEVERE,KERR_NOENT,"STAK class not found !");
  sign("%x\n",stackClass);
  sign("creating a new STAK object...");
  if (!(params.stack=stackClass->new(stackClass,&sp)))
	errlog(KLOG_ERROR,0,"Cannot create a STAK object");
  sign("%x\n",params.stack);

  _showPnfo(pnfo);

  sign("creating thread ...");
  th=threadCreate(pnfo,entry,KT_LEVEL|KT_STACK,&params);
  sign(th?"%x\n":"<failed>",th->tss);
  return xleave(kThread*, th);
}
end
end


kThread* progDoThread(sfsFileImage *img, prog_header *hdr,
		     struct prog_entry_thread *_e,int prog)
{
  char name[_e->namelen+1];
  int nl=_e->namelen;

  threadCtor *ctor;

  enter(DBPROC|DBFILE|DBSUB,"prog::thread");

  if (!prog) errlog(KLOG_ERROR,KERR_FORMAT,"prog-binterpreter: thread before prog");

  _read(_e->template_name,nl,name,"thread template name");
  name[_e->namelen]=0;
  sign("retreiving thread template %s...",name);
  if (!(ctor=threadTemplate(name)))
    errlog(KLOG_ERROR,KERR_FORMAT,"prog-binterpreter: thread template [%s] unknown",name);
  sign(" %x\n",ctor);
  sign("creating thread...\n");
  return xleave(kThread*,ctor((void (*)())_e->entry_point));
}

#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __LEAVE_DEFAULT(x)




//--------------------------------------------------------------------
//! process the memory object creation entries.
/*! This function retrieve the requested memory class, loads the
 *  init parameters in a temporary buffer and executes the memory
 *  object constructor.
 *  If a valid value is present in the "target" field, a resource
 *  slot is allocated and gets a reference to the memory object.
 *
 *  \rem: we curently don't support memory class importing: the
 *         memory class code is supposed to be present a priori.
 *         in the current address space.
 *  \param limit: is used to restrict the valid 'target' field values.
 *         Before a valid 'prog' entry has been found, its value is
 *         set to -1, which enforces 'target' skip. As a side effect,
 *         none of the entries before 'prog' will get a resource slot.
 *///------------------------------------------------------------------
moObject *progDoMemobj(sfsFileImage * img,prog_header *hdr,
		       struct prog_entry_memobj *_e,int limit)
{
#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(moObject*,x)
  moClass *cls=NULL;
  moObject *obj=NULL;
  void *params=NULL;

  enter(DBFILE|DBPROC|DBSUB,"prog::memobj");

  sign("<memo %ac %x %x>:\n",4,&(_e->_class),_e->params,_e->target);
  sign("retrieving memory object class...");
  if (!(cls=moFindClass(_e->_class.id)))
    errsign(KERR_NOENT,"cannot locate memory class");
  sign("%x\n",cls);
  
  if(cls->ipsize) {
    sign("extracting %i bytes of initial parameters...\n",cls->ipsize);
    params=kalloc(KMEM_USER,cls->ipsize);
    memset(params,0,cls->ipsize);
    _read(_e->params,cls->ipsize,params,"memobj parameters");
  }
  
  sign("creating new instance...");
  anykey();
  obj=cls->new(cls,params);
  if (params) kfree(params);
  if (!obj) fail("cannot create object.");

  if (usrCheck(_e->target,limit)) {
    int res;
    kResource r={
      _class: kdsLookup(NULL,"system.resource-class.memo",NULL).ptr,
      descr: obj,
    };
    sign("allocating a resource slot...");
    res=kresAddResource(NULL,&r);
    sign("storing resource ID %i into %x\n",res,hdr->base+_e->target);
    *((int*)(hdr->base+_e->target))=res;
  }
  anykey();
  _showClasses((moClass*)(pgCurrSpace()->moClasses->root));
  anykey();
#ifdef __DEBUG__
  if (cls) _showObjects((moObject*)cls->objects.root);
#endif
  return xleave(moObject*,obj);
#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)
}
  
//-----------------------------------------------------------
//! handle special initialisation for program memory objects.
/*! Especially, process infos structure is updated.
 *///--------------------------------------------------------
int progDoProg(moObject *mo, kProcess *pnfo,int* limit)
{
  kResource res;
  int progRes;
  progController *pc=(progController*)(mo->controller);

  enter(DBFILE|DBPROC|DBSUB,"prog::process-init");
  if (*limit != -1)
    errlog(KLOG_WARNING,KERR_FORMAT,"program has two PROG entries !!");
  *limit=pc->limit;
  sign("kds-all = %x ",kds_all_functions);
  res=(kResource) {
    _class: kdsLookup(NULL,"system.resource-class.prog",NULL).ptr,
    descr: mo,
  };
  sign("resource class %x returned\n",res._class);
  progRes=kresAddResource(NULL,&res);
  sign("limit set to %x, resource is %i\n",limit,progRes);
  pnfo->defData=pc->datasel;
  pnfo->defCode=pc->codesel;
  pnfo->userSpace=pc->work;
  return intleave(progRes);
}

//------------------------------------------------------------------------
//! load one of the program section.
/*! This will fills a memory region with program's raw datas. For now,
 *  no relocation supported, so check you wrote your code with the right
 *  parameters (anyway, segmentation should help;)
 *////--------------------------------------------------------------------
kStatus progDoLoad(sfsFileImage *img, struct prog_entry_load *_e,
		   void* base,int limit)
{
  enter(DBPROC|DBFILE|DBSUB,"prog::load");

  sign("checking request (%x .. %x) against limit (%x)\n",
	_e->target,_e->target + _e->size, limit);
  if (usrCheck(_e->target,limit) && usrCheck(_e->target + _e->size,limit)) {
    sign("copying datas to absolute %x",base + _e->target);
    _read(_e->start,_e->size,(a2l(base)+_e->target), "section datas");
    return intleave(SUCCESS);
  }
  return intleave(FAIL);
}

server("prog","sys.binterpreter")
     implements("program")
     //! Checks the file represented by "img" is a 'PROG' file

method ("check") progCheck(void *s,sfsFileImage *img)
{
  prog_header hdr;
  return sread(img,0,PRGHSZ,&hdr) &&
    hdr.sfs.magic==SFS_PROGRAM_MAGIC &&
    hdr.version.major==PROG_VERSION_MAJOR &&
    hdr.version.minor==PROG_VERSION_MINOR;
}

//---------------------------------------------------------------------
//! Create a process that will run the given program.
/*! We suppose that a new process structure has already been allocated
 *  (sysGlocals()->thread->pnfo is valid) and has a valid PID. All we
 *  do is create the execution environment for that process (segments
 *  and resources entries).
 *///------------------------------------------------------------------
method("init") progBuild(void *s,sfsFileImage *img)
{
  prog_header hdr;
  prog_entry e={type:-1};
  sfs_offset itbl;

  int limit=-1;
  int num=0;
  int progRes;
  kresSegment *segres=NULL;
  koList *threads=NULL;
  kProcess* pnfo=getSysGlocals()->thread->pnfo;

  enter(DBFILE|DBPROC,"services.system.binterpreter(prog).program:init");




    sign("preparing process structure.\n");
    pnfo->ldt=createLdt(PROG_MAX_SELECTORS);
    pnfo->flags=KPROC_USER;
    setCurrTable(pnfo->ldt);
    getSysGlocals()->thread->ptrTss->ldt.raw=pnfo->ldt;

    sign("creating resources segment");
    anykey();
    segres=kresSegmentCtor(PROG_MAX_RESOURCES);
    pnfo->resources=segres;

  sign("file@%x : { class=(@%x){r=%x},size=%i, buffer=%x }\n",
	img,img->_class,img->_class->read, img->filesize, img->buffer);
  anykey();

  _read(0,PRGHSZ,&hdr,"header");
  anykey();
  sign("program init table starting @ %x",hdr.sfs.entry);
  itbl=hdr.sfs.entry;

  for (num=0;num==0 || e.type!=PROG_END;num++,itbl+=PRGESZ) {
    sign("reading table entry ...\n");
    anykey();
    _read(itbl,PRGESZ,&e,"init table entry");
    switch(e.type) {
    case PROG_END:
      sign("<end-of-table>\n");
      break;
    case PROG_MEMOBJ: {
      moObject *mo=progDoMemobj(img,&hdr,&(e.data.mo),limit);
      if (mo && (e.data.mo._class.id==progClass.id.id)) {
	sign("PROG entry found ;)\n");
	progRes=progDoProg(mo,getSysGlocals()->thread->pnfo,&limit);
      }
      if (!mo) errlog(KLOG_ERROR,0,"memory object creation failed\n");
      break;
    }
    case PROG_LOAD:

      if (!progDoLoad(img,&(e.data.load),(void*)hdr.base,limit))
	fail("section load failed!\n");

      break;

    case PROG_THREAD: {
      kThread* t;
      if (!(t=progDoThread(img,&hdr,&(e.data.thread),progRes)))
	fail("thread creation failed!\n");
      log(KLOG_DEBUG,0,"lcons: %x->new=%x\n",kolistCellProvider,
	   kolistCellProvider?kolistCellProvider->new:NULL);
      threads=lCons(t,threads);
      break;
    }
  }
  }
  sign("%i threads found.\n",lLength(threads));
  anykey();
#ifdef __START_THREADS__
#define KOLIST_ITEM_TYPE kThread*
  sign("activating threads");
  for(;threads;threads=lCdr(threads)) {
    threadActivate(lCar(threads));
    sign(".");
  }
  sign("done\n");
  log(KLOG_DEBUG,0,"program is ready for use (%i threads activated)",
	lLength(threads));
  lDiscard(threads);
#undef KOLIST_ITEM_TYPE
#endif

  pnfo->stat=KPROC_RUNNING;


  leave();
}
end // implement
end //server



typedef kStatus (kresClassRegisterFct)(char *shortid,kresClass* _class);
/*
  symbols
  import("ksyms.kresClassRegister") kresClassRegisterFct* kresClassRegister;
  end
*/

kresClass programResourceClass={
  "Program",0,NULL,NULL,
    {
    }
};

/*! @} */

kStatus binDoInit()
{
  enter(DBINIT,"binterpreter::init");
  if (!kolistCellProvider || !kolistCellProvider->new) return intleave(FAIL);
  return intleave(kresClassRegister("prog",&programResourceClass));
}
