/* -- slang -- */
/***************************************************
 ** The default Memory Class                      **
 **-----------------------------------------------**
 ** This memory class does nothing and should not **
 ** be instanciated, it just serves as a basis for**
 ** other memory classes and report faults when   **
 ** error events are not handled properly by sub- **
 ** classes.                                      **
 **-----------------------------------------------**
 ** Initial Release : pype@7.11.3                 **
 **************************************************/

// -- todo : add KDS linkage

#include <sys/global.h>
#include <mem/moclass.h>
#include <mem/paging.h>
#include <mem/momsg.h>
#include <koLib/bitfield.h>
#define __SYS__PAGING_ZERO_PREFIX(x) pgZero##x
#include <api/kpaging.api>

#include <slang.h>
#include "noexport.h"

extern kdsClient *pgZeroClient;

static moObject *_rootCreate(moClass* clss, void *params)
{
  log(KLOG_ERROR,KERR_PARAM,"cannot instanciate the singleton class %s",
      clss->pname);
  return NULL;
}

static kStatus _rootDestroy(moClass* clss, moObject *it)
{
  log(KLOG_DEBUG,KERR_PARAM,"silently ignoring destruction of singleton class %s",
      clss->pname);
  return SUCCESS;
}

/**
 * message handler.
 * - any 'MOCMD' is invalid and result in an error log plus a 'fail' status
 * - any 'MOQRY' is invalid too.
 * - any 'MOERR' is reported in the logs. By returning 'FAIL' on error, the
 *   handler will make sure the handler will call 'fatal()' internal call
 *   to terminate the faulty thread.
 *
 *   there's nothing like a 'generic recovery policy' here.
 */
static kStatus _rootHandler(moClass* clss, moObject *it, moMessage msg)
{
  int ok=FAIL;
  enter(DBMEM|DBSYNC,"moRoot::Handler");

  switch(msg.code) {
  case MOMSG_VOID:
    ok=SUCCESS; break;
  case MOMSG_COMMAND...MOMSG_COMMAND+MOCMDCOUNT:
    log(KLOG_ERROR,KERR_PARAM,
	"moRoot: cannot respond to command %x on %x",msg.code, it);
    break;
  case MOMSG_QUERY...MOMSG_QUERY+MOQRYCOUNT:
    log(KLOG_ERROR,KERR_PARAM,
	"moRoot: cannot respond to query %x on %x",msg.code, it);
    break;
  case MOMSG_ERROR...MOMSG_ERROR+MOERRCOUNT:
    log(KLOG_DEBUG,0,"moRoot: catching error %x for %x",msg.code, it);
    break;
  default:
    log(KLOG_SEVERE,KERR_PARAM,"moRoot: unknown code %x for %x",msg.code,it);
    break;
  }
  return intleave(ok);
}

static kStatus _defaultHandler(moClass* _class, moObject *it, moMessage msg)
{
  kStatus ok=FAIL;

  enter(DBMEM|DBSYNC,"default::Handler");
  switch(MOMSG_CODE(msg)) {
  case MOCMD_ZEROPAGE: {
    // we get a fault on a non-present page that has the 'zero' tag.
    // get a zero-filled page frame, and update the paging entry.
    // msg.io is the faulty address.
    pgEntry *pte=((struct moFaultReportMessage*)msg.io)->pte;
    vaddr_t addr=((struct moFaultReportMessage*)msg.io)->addr;
    // suspended:    ok=pgZeroPage(pte,(void *)addr);
    ok=pgZeroGet(addr);
    break;
    }
  case MOCMD_COPYPAGE:
    // we get a fault on a write-only page that has the 'copy-on-write' tag.
    // default do not handle this. report a write-error instead.
    // msg.io is the faulty address.
    log(KLOG_ERROR,KERR_DENIED,"[moDefault] unsupported copy-on-write on %x",it);
    ok=_class->super->handler(_class->super,it,MOERR(NOWRITE,msg.io));
    break;
    /*
      case MOCMD_CLONE: {
      // we are duplicating an address space and we want to inform the 
      // memory class that the object get cloned. (see moCloneMessage)
      // the default behaviour for this is to create an immediate copy
      // of the page.
      // see moShared if you rather want to have the area simply shared
      //  accross the available spaces or moCopyOnWrite if you want to
      //  defer the copy until the area is written.
      pgEntry *pte=((struct moFaultReportMessage*)msg.io)->pte;
      vaddr_t addr=((struct moFaultReportMessage*)msg.io)->addr;
      // suspended:    ok=pgCopyPage(pte,(void*)addr);
      break;
      }
    */
  case MOCMD_CLONE: {
    // an instance of a KREFERENCE or EREFERENCE class should be transformed
    // into a KCLONED or ECLONED ... The new class structure has been allocated
    // and received a copy of the reference. By default, there's nothing more
    // to do, so we just return 'SUCCESS' blindly.

    ok=SUCCESS;
    break;
  }
  case MOCMD_TERMINATE: {
    // this message is sent to the object prior the object itself is 
    // deleted. By default, there's nothing special to do and we simply
    // return 'SUCCESS', waiting for object deletion.
    ok=SUCCESS;
    break;
  }
  }
  return intleave(ok);
}


//! message handler for the "SYSTEM" class
/*! just log attemps to copy pages.
 */
kStatus systemHandler(moClass *class,moObject *it, moMessage msg)
{
  switch(MOMSG_CODE(msg)) {
  case MOCMD_WELCOMESPACE:
  case MOCMD_PREPARESPACE:
    return SUCCESS;
  case MOCMD_RESTORE: {
    moSingletonClass *msc=(moSingletonClass*)class;
    return (kStatus)msc->obj;
  }
  case MOCMD_COPYPAGE:
    log(KLOG_SEVERE,0,"Attempt to copy a system page");
    break;

  case MOCMD_TERMINATE:
      log(KLOG_DEBUG,0,"silently ignoring 'delete system area' cmd");
      return SUCCESS;
      break;
  }
  return FAIL;
}

kStatus directoryHandler(moClass *class, moObject *it, moMessage msg)
{
  pgSpace *s=pgCurrSpace();
  switch(MOMSG_TYPE(msg)) {
  case MOMSG_COMMAND:
    switch(MOMSG_CODE(msg)) {
    case MOCMD_ZEROPAGE: { /* @zero -> init table */
      // allocate & wipe a page table
      // modify the appropriate PDE

      return SUCCESS; 
      break;
    }
    case MOCMD_CLONE: /* @clone -> noop */
      return SUCCESS;
      break;

    case MOCMD_TERMINATE:
      log(KLOG_DEBUG,0,"silently ignoring 'delete directory' request");
      return SUCCESS;
      break;
    }
  }
  return FAIL;

}

extern moObject dirObject;

struct moSingletonClass moDirectoryClass = {
  _:{
    pname: "pgdir",
    size: sizeof(struct moClass),
    mode: MOCLASS_SINGLETON,
    super: NULL,
    handler: directoryHandler,
    implements: { each: {
      cmd: MOCLASS_UNPACKED(MOCMD_PREPARESPACE,MOCMD_RESTORE,MOCMD_WELCOMESPACE),
      err: MOCLASS_UNPACKED(MOERR_NOWRITE),
      qry: MOCLASS_ALL,
    }}
  },
  obj: &dirObject,
};


moObject dirObject={
  _class: (moClass*) &moDirectoryClass
};

moObject sysObject={
  _class: (moClass*) &moSystemClass,
};



symbols
group("system.moclass")
     export("root")
//! the root of the memory classes hierarchy.
/*! this will log errors and return 'FAIL' so that the process is terminated.
 */
struct moClass moRootClass = {
  pname: "root",
  size: sizeof(struct moClass),
  mode: MOCLASS_SINGLETON,
  super:NULL,
  handler: _rootHandler,
  create: _rootCreate,
  destroy: _rootDestroy,
  implements: { each: {
    cmd: MOCLASS_ALL,
    qry: MOCLASS_ALL,
    err: MOCLASS_ALL,
  }}
};




export("system")
struct moSingletonClass moSystemClass = {
  _: {
    pname: "system",
    size:sizeof(moClass),
    ipsize:0,
    mode:MOCLASS_SINGLETON,
    super:&moRootClass,
    handler:systemHandler,
    create:NULL,
    destroy:NULL,
    implements: { 
      each: {
	cmd: MOCLASS_UNPACKED(MOCMD_COPYPAGE,MOCMD_TERMINATE,
			      MOCMD_PREPARESPACE,MOCMD_RESTORE,
			      MOCMD_WELCOMESPACE),
	qry: MOCLASS_NONE,
	err: MOCLASS_NONE,
      }
    }
  },
  obj: &sysObject,
};

export("null")
struct moObject moInvalidObject = {
  _class:&moRootClass,
};

export("default")
struct moClass moDefaultClass = {
  pname: "default",
  size: sizeof(struct moClass),
  mode: MOCLASS_SINGLETON,
  super:&moRootClass,
  handler: _defaultHandler,
  create: _rootCreate,
  destroy: _rootDestroy,
  implements: {
    each: {
      cmd: MOCLASS_ALL,
      qry: MOCLASS_NONE,
      err: MOCLASS_NONE,
    }
  }
};

end
end

//dword syscommands[bitarray(MOCMDCOUNT,1)];
kStatus moClassesInit() 
{
  pgfList frames={
    from:0,
    to:0x00400,
    next:NULL,
  };

  enter(DBMEM|DBINIT,"moclass(root)::init");

  moPackVtable(&moSystemClass._);
  

  sign("adding system object...\n"); anykey();
  pgaSetup(NULL,0,PG_SIZE*(PG_TBL_ENTRIES-2),&sysObject);

  // the 'directory' object is declared within pager2.
  /*  sign("adding directory object...\n"); anykey();
      pgaSetup(NULL,PG_SIZE*PG_TBL_ENTRIES*(PG_TBL_ENTRIES-2),
      PG_SIZE*PG_TBL_ENTRIES*(PG_TBL_ENTRIES-1),
      &dirObject);
  */
  leave();
}


