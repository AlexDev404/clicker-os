/* -- slang -- */
/*****************************************************************************
 ** Name:	Systack        						    **
 ** Class:	Memory Object						    **
 **=========================================================================**
 ** Goal: 	Dynamic creation of stacks protected against overflows...   **
 **      this kind of stack is dedicated to the kernel because kernel stacks**
 **      cannot use regular exception to handle overflows: a special task   **
 **      need to handle them.                                               **
 **-------------------------------------------------------------------------**
 ** Initial Release: Pype - 15.4.1 - special protection for Kernel          **
 ** Last change: Pype - 10.8.1 - installing the CLONE handler.              **
 **   Pype - 9.10.3 - moving to KDS2                                        **
 ** Last debug: none							    **
 ****************************************************************************/
#include <api/kernel.api>
#include <sys/global.h>
//#include <mem/memobj.h>
#include <mem/stack.h>
#include <mem/momsg.h>
//#include <einstein.h>
//#include <api/paging.h>
#include <mem/paging.h>
#include <mem/memmap.h>
#include <api/kpaging.api>
//#include <mem/pager2.h>
#include <x86/descrtbl.h>
#include <slang.h>


typedef int (pgtblfct)(union pgEntry *,struct pgTableNfo*);
typedef dword (pggffct)();

symbols
     import("ksyms.pgCopyTable") pgtblfct* pgCopyTable=NULL;
     import("ksyms.pgDiscardTable") pgtblfct* pgDiscardTable=NULL;
//     import("services-var.sys.paging.pgGetFrame") pggffct* pgGetFrame;
end


/*********************************************************************
 ** CLASS RESOURCES                                                 **
 **-----------------------------------------------------------------**
 ** Descriptions and methods of the memory class "SYSTACK"          **
 *********************************************************************/

#ifdef __OBSOLETE__
stkObject *systkNew(stkClass* class,systkInit *params);
kStatus systkKill(stkClass* class,stkObject *myMo);
kStatus systkFind(stkClass* class,void *addr, stkObject **res);
kStatus systkMan(stkClass* class,stkObject *it, moMessage msg);

//! class variables.
#ifdef __STATIC_VTABLE__
struct stkVtable sysVtable;
#endif

/*! \addtogroup modmemobjs 
 *  @{
 */

//! memory class descriptor, blah blah ...
stkClass systkClass=(stkClass){
	id:{name:"SSTK"},
	ver:mkVersion(0,1),
	flags:MO_NORMAL|MO_KERNEL|MO_CLONE_CUSTOM,
	new:(moNew*)systkNew,
	kill:systkKill,
	find:systkFind,
	handler:(moHandler*)systkMan,
	ipsize:sizeof(systkInit),
#ifdef __STATIC_VTABLE__
	vtable:&sysVtable
#endif
};
#endif

stkObject *systkCreate(stkClass* class,systkInit *params);
kStatus systkDestroy(stkClass* class,stkObject *myMo);
kStatus systkHandler(stkClass* class,stkObject *it, moMessage msg);

stkClass systkClass=(stkClass) {
  _: {
    pname: "systack",
    size: sizeof(stkClass),
    ipsize:sizeof(systkInit),
    mode:MOCLASS_KREFERENCE,
    super:&moDefaultClass,
    handler:(moHandler*)systkHandler,
    create:(moCreate*)systkCreate,
    destroy:(moDestroy*)systkDestroy,
    implements: {
    },
  }
};

#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(stkObject *,x) //#
stkObject * //#!type
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) { __ERRVAR x; goto fail;} //#!error
//======================================================================
//! system stack builder.
// ---------------------------------------------------------------------
/*! Note that we cannot use zero pages to have a virtually larger stack
 *  as this stack will be the one that handles page fault :)
 *///===================================================================
systkCreate(stkClass *class,systkInit *params)
{
  stkObject *me=NULL;
  //  moAlias *alias=NULL;
  word sel=0;

  enter(DBMISC,"systack::systack");

  sign("o allocating memory for descriptor...");
  me=(stkObject*)kalloc(KMEM_USER,sizeof(stkObject));
  //  alias=(moAlias*)kalloc(KMEM_USER,sizeof(moAlias));
  sign("got %x\n",me);

  if (me/* && alias*/) {
    vaddr_t base, stacklowest,truelowest;
    mmPages_t asize=(params->size>>12)+((params->size & 0xfff)?3:2);

    sign("requested size was %x, alloc-size will be %x\n",params->size,asize);
    sign("o acquiring a selector for the systack (ldt=%x)...",params->ldt);
    if (!(sel=segSelect(params->ldt))) 
      errsign(0,"no selector found in specified table");
    sign("got %x\n",sel);

    base=l2a(NULL);
    sign("o segment will start at %x\n",base);
    if ((base&0xfff) && (base&0xfff)<sizeof(struct kGlocalsPointers)) {
      asize++;
      sign("! Boring USS alignment: need %x pages...",asize);
      stacklowest=0x1000;
    } else {
      stacklowest=0;
    }
    if (params->flags & STAK_MICROKERNEL) {
      void *lo;
      log(KLOG_DEBUG,0,"microkernel stack(%1x) of %x bytes",
	  params->flags,asize<<12);
      if (!(lo=kealloc(KMEM_KERNEL|KMEM_ALIGNED,asize<<12,4096)))
	errlog(KLOG_SEVERE,KERR_NOMEM,"no microkernel memory for systack");
      truelowest=l2a(lo);
    }
    else {
      if (!(me->area=pgaAlloc(NULL,asize<<12,NULL,(moObject*)me)))
	errlog(KLOG_SEVERE,KERR_NOMEM,"cannot allocate vaddr for systack");
      truelowest=pgaBase(me->area);
      /*	if ((truelowest=pgClusterGet(stkCluster(class),asize))==-1)
		goto fail;
      */
    }
    stacklowest+=truelowest;

/*       sign("o allocating %x pages...",asize); */
/*       if (params->flags & STAK_MICROKERNEL) { */
/* 	log(KLOG_DEBUG,0,"microkernel stack(%1x) of %x bytes", */
/* 		params->flags,asize<<12); */
/* 	truelowest=(dword)l2a(kealloc(KMEM_KERNEL|KMEM_ALIGNED,asize<<12,4096)); */
/*       } */
/*       else { */
/* 	me->area=pgaAlloc(NULL,asize<<12,NULL,me); */
/* (obs)	if ((truelowest=pgClusterGet(stkCluster(class),asize))==-1) */
/* (obs)	  goto fail; */
/* 	*/ 
/*       } */
/*       stacklowest=truelowest; */

    sign("got %x\n",stacklowest);
    anykey();
    sign("o setting descrtbl entry...");
    segSetSegment(params->ldt,sel,base,(dword)a2l(stacklowest),
		  IATYPE_DATA|IADATA_RW|IADATA_EXPDOWN|IATYPE_DPL0,
		  IAFLAG_GRAN4K|IAFLAG_BIG);

    sign("unlocking...");
    segUnlock(params->ldt,sel);
    sign("ok\n");
    sign("pre-loading the pages...\n",params->size);
    //    pgTake((void*)truelowest,asize,0);
    {
      pgfList* frames=mmAllocMulti(MM_PAGED,asize);
      pgSetMap(truelowest,truelowest+(asize<<12),frames,PGMAP_SYSTEM);
      pgListDrop(frames);
    }

    sign("storing results in stkObject...\n");
    anykey();
    me->base=truelowest;
    me->size=asize<<12;
    me->selector=sel;
  }
  leave();
  return me;
 fail:
  sign("undo!\n");
  if (me) kfree(me);
  if (sel) segFree(params->ldt,sel);
  seterrno(KERR_NOMEM);
  leave();
  return NULL;
}
//#!!
#undef __FAIL_RETURN(x)  //#
#define __FAIL_RETURN(x) return x  //#
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x) //#

//===============================================================
//! Kills-a-system-stack
//---------------------------------------------------------------
/*! Please do NOT call this for the current stack or you're going
 *  to face a hardware reboot
 *///============================================================
kStatus systkDestroy(stkClass *class,stkObject *myMo)
{
  pgfList* frames=NULL;
  enter(DBMEM,"systack::~systack");
  sign("killing systack @ %x",myMo);
  sign("o deleting selector(s)...\n");
  segFree(0,myMo->selector);

  sign("o freeing pages...\n");
  frames=pgListPushTbl(NULL,
		       pgGetMap(myMo->base,myMo->base+myMo->size,NULL),
		       myMo->size>>12
		       );
  mmList(frames,MM_FREE,MM_PAGED);
  pgListDrop(frames);
  //  pgClusterFree(stkCluster(class),(dword)myMo->base,(myMo->size>>12));
  return intleave(SUCCESS);
}



//! see memory objects interface specs.
kStatus systkHandler(stkClass *class,stkObject *it, moMessage msg)
{
  enter(DBMEM|DBMISC,"sysStack::handler");
  switch(msg.code) {
#ifdef __HAVE_MULTI_SPACE__
  case MOMSG_COMMAND|MOCMD_CLONE: {
    struct moCloneMessage *cmsg=(struct moCloneMessage*)msg.io;
    sign("cloning command received: entry %x, info %x, space %x\n",
	 cmsg->direntry, cmsg->nfoentry, cmsg->space);
    if (cmsg->copymode==PG_CLONESPACE) {
      kdsCheck(pgCopyTable,"ksyms.pgVirtualCopyTable");
      pgCopyTable(cmsg->direntry,cmsg->nfoentry);
    } else if (cmsg->copymode==PG_CLEANSPACE) {
    /* ? */
      pgDiscardTable(cmsg->direntry,cmsg->nfoentry);
      sign("discarded entry %x for SSTK",cmsg->nfoentry);
      systkDoInit(class);

    /* ? */
    } else {
      dword frm;

      sign("getting a new frame ...");
#ifndef __KEEP_ENTRY__
      frm=pgGetFrame();
      sign("page frame %x allocated for SSTK",frm);
      sign("%x",frm);
      cmsg->direntry->ia.frame_addr=frm;
      pgFlushTlbs();
      cmsg->nfoentry->free=0;
      cmsg->nfoentry->single=PG_NIL;
      sign("initialising table #%i ...\n",cmsg->direntry-cmsg->space->directory);
      anykey();
      pgInitTable(cmsg->direntry-cmsg->space->directory);
      sign("cloning memory class...\n");
      anykey();
#endif
      systkDoInit(class);
    }
    return intleave(SUCCESS);
  }
#endif
  default:
    return intleave(FAIL);
  }

}
/*! @} */

kStatus systkDoInit(stkClass *clss)
{
  kStatus ok;
  enter(DBINIT,"SSTK::init");
/* #ifdef __OBSOLETE__ */
/*   sign("creating an objects tree...\n"); */
/*   anykey(); */
/*   clss->objects=(avlTree)setEmptySet(&setAvlClass,sizeof(stkObject), */
/* 					2*sizeof(dword),moCompare); */
/*   sign("creating a cluster for SSTK moClass...\n"); */
/*   anykey(); */
/* #ifndef __STATIC_VTABLE__ */
/*   clss->vtable=(struct stkVtable*)kalloc(KMEM_USER,sizeof(struct stkVtable)); */
/* #endif */
/*   ((struct stkVtable*)(clss->vtable))->cluster=pgClusterNew(clss); */
/* #endif */
  sign("registering the class...\n");
  anykey();
  ok=moRegisterClass((moClass*)clss);
  //  sign("class SSTK registered,"), got cluster %x",stkCluster(clss));
  sign("all done!\n");
  return intleave(ok);
}

kStatus systkTest()
{
  moClass *class;
  /* we'll request a 64K systack, min 16K present, aligned on USS
  */
  systkInit params={
	size:65536,
	minsize:4,
	dataseg:currsegment(),
	ldt:currtable()
  };
  stkObject *ret;

  enter(DBINIT,"SSTK::test");
  sign("retreiving stkClass...");
  class=moFindClass("systack");
  sign("%x\n",class);
  sign("allocating a systack...");
  if(ret=(stkObject*)class->create(class,&params)) {
    sign("ok (%x)\n",ret);
    /*	sign(" base = %x\n size= %x\n table=%x\n selector=%x\n",
	ret->base,ret->size,ret->alist->table,ret->alist->selector);*/
    class->destroy(class,(moObject*)ret);
  } else sign("fail :(");
  class->create(class,&params);
  class->create(class,&params);
  class->create(class,&params);
  return intleave((ret!=NULL));
}
