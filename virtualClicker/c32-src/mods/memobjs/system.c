/*****************************************************************************
 ** Name: System                                                            **
 ** Class: Memory Object                                                    **
 **=========================================================================**
 ** Provide memory classes for the system components.                       **
 **-------------------------------------------------------------------------**
 ** Initial release : pype - 27.04.01 - Configure SYS and MAP regions       **
 *****************************************************************************/
#define __MODULE__
#include <sys/global.h>
#include <mem/memobj.h>
#include <usemod.h>
#include <api/paging.h>

/*! \addtogroup modmemobjs 
 *  @{
 */


//! message handler for the "SYSTEM" class
/*! just log attemps to copy pages.
 */
kStatus systemHandler(moClass *class,moObject *it, moMessage msg)
{
  switch(MOMSG_TYPE(msg)) {
  case MOMSG_COMMAND:
    switch(MOMSG_CODE(msg)) {
    case MOCMD_COPYPAGE:
      log(KLOG_SEVERE,0,"Attempt to copy a system page");
      break;
    case MOCMD_CLEANUP:
    case MOCMD_TERMINATE:
      log(KLOG_LOG,0,"cowardly refusing to delete system area");
      return SUCCESS;
      break;
    }
  }
  return FAIL;
}


//! messages handler for the page tables directory
/*!
 *  Note that auto-zero tables are supported 
 */
kStatus directoryHandler(moClass *class,moObject *it, moMessage msg)
{ 
  pgSpace *s=pgCurrSpace();
  switch(MOMSG_TYPE(msg)) {
  case MOMSG_COMMAND:
    switch(MOMSG_CODE(msg)) {
    case MOCMD_ZEROPAGE: { /* @zero -> init table */
      int i=(((int)msg.io)&0x003ff000)>>12;
      sign("on-the-fly initializing a page table to zero");
      s->infos[i].free=0;
      s->infos[i].single=PG_NIL;
      pgCheck(msg.io); // mise à 0
      pgInitTable(i);
      if (s->infos[i].moClass && !(s->infos[i].moClass->flags&MO_KERNEL))
	s->directory[i].ia.flags|=PG_USER|PG_WRITABLE;
      return SUCCESS; 
      break;
    }
    case MOCMD_CLONE: /* @clone -> noop */
      return SUCCESS;
      break;
    case MOCMD_CLEANUP:
    case MOCMD_TERMINATE:
      log(KLOG_LOG,0,"cowardly refusing to delete system area");
      return SUCCESS;
      break;
    }
  }
  return FAIL;
}


//! parameters for microkernel area (0..4MB)
moClass systemClass=(moClass){
  id:{name:"SYS!"}, ver:mkVersion(0,1),
  flags: MO_NORMAL|MO_KERNEL|MO_HANDLECOPY|MO_CLONE_SHARE|MO_HANDLETERMINATE,
  new:NULL,kill:NULL,find:NULL,handler:systemHandler,
};

//! parameters for page tables mapping (4G-8M .. 4G-4M)
moClass directoryClass=(moClass){
  id:{name:"DIR!"}, ver:mkVersion(0,1),
  flags: MO_NORMAL|MO_KERNEL|MO_HANDLEZERO|MO_CLONE_CUSTOM|MO_HANDLETERMINATE,
  new:NULL,kill:NULL,find:NULL,handler:directoryHandler,
};



kStatus systemDoInit()
{
  pgSpace *space=pgCurrSpace();
  enter(DBINIT,"Initializing system memory objects");
  sign("registering classes");
  moRegisterClass(&systemClass);
  moRegisterClass(&directoryClass);
  sign("configuring address space");
  space->infos[0]=(pgTableNfo){
    moClass:&systemClass, free:PG_NIL,single:PG_NIL
  };
  space->infos[0x3fe]=(pgTableNfo){
    moClass:&directoryClass, free:PG_NIL, single:PG_NIL
  };
  log(KLOG_LOG,0,"system memory objects installed\n");
  leave();
}

/*! @} */
