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
 ** Last debug: none							    **
 ****************************************************************************/
#define __MODULE__
#include <sys/global.h>
#include <mem/memobj.h>
#include <mem/stack.h>
#include <einstein.h>
#include <mem/paging.h>
#define __MOD_USE_SEGMENTS__
#include <usemod.h>
#include <mem/pager2.h>
#include <api/paging.h>
#include <x86/descrtbl.h>
#include <slang.h>


typedef int (pgtblfct)(union pgEntry *,struct pgTableNfo*);
typedef dword (pggffct)();

symbols
     import("ksyms.pgCopyTable") pgtblfct* pgCopyTable=NULL;
     import("ksyms.pgDiscardTable") pgtblfct* pgDiscardTable=NULL;
     import("services-var.sys.paging.pgGetFrame") pggffct* pgGetFrame;
end


/*********************************************************************
 ** CLASS RESOURCES                                                 **
 **-----------------------------------------------------------------**
 ** Descriptions and methods of the memory class "SYSTACK"          **
 *********************************************************************/

moObject *systkNew(moClass* class,systkInit *params);
kStatus systkKill(moClass* class,moObject *myMo);
kStatus systkFind(moClass* class,void *addr, moObject **res);
kStatus systkMan(moClass* class,moObject *it, moMessage msg);

//! class variables.
#ifdef __STATIC_VTABLE__
struct stkVtable sysVtable;
#endif

/*! \addtogroup modmemobjs 
 *  @{
 */

//! memory class descriptor, blah blah ...
moClass systkClass=(moClass){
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


//======================================================================
//! system stack builder.
// ---------------------------------------------------------------------
/*! Note that we cannot use zero pages to have a virtually larger stack
 *  as this stack will be the one that handles page fault :)
 *///===================================================================
moObject *systkNew(moClass *class,systkInit *params)
{
  moObject *me=NULL;
  moAlias *alias=NULL;
  word sel=0;

  enter(DBMISC,"systack::systack");

  sign("o allocating memory for descriptor...");
  me=(moObject*)kalloc(KMEM_USER,sizeof(moObject));
  alias=(moAlias*)kalloc(KMEM_USER,sizeof(moAlias));
  sign("got %x\n",me);

  if (me && alias) {
    void *base;
    dword stacklowest,truelowest;
    int asize=(params->size>>12)+((params->size & 0xfff)?3:2);
    sign("requested size was %x, alloc-size will be %x\n",params->size,asize);
    sign("o acquiring a selector for the systack (ldt=%x)...",params->ldt);
    if (!(sel=segSelect(params->ldt))) goto fail;
    sign("got %x\n",sel);

    base=l2a(NULL);
    sign("o segment will start at %x\n",base);
    if ((((dword)base)&0xfff) && 
	(((dword)base)&0xfff)<sizeof(struct kGlocalsPointers)) {
      asize++;
      sign("! Boring USS alignment: need %x pages...",asize);
      if (params->flags & STAK_MICROKERNEL) {
	log(KLOG_DEBUG,0,"microkernel stack(%1x) of %x bytes",
		params->flags,asize<<12);
	truelowest=(dword)l2a(kealloc(KMEM_KERNEL|KMEM_ALIGNED,asize<<12,4096));
      }
      else
	if ((truelowest=pgClusterGet(stkCluster(class),asize))==-1)
	  goto fail;
      stacklowest=truelowest+0x1000;
    } else {
      sign("o allocating %x pages...",asize);
      if (params->flags & STAK_MICROKERNEL) {
	log(KLOG_DEBUG,0,"microkernel stack(%1x) of %x bytes",
		params->flags,asize<<12);
	truelowest=(dword)l2a(kealloc(KMEM_KERNEL|KMEM_ALIGNED,asize<<12,4096));
      }
      else
	if ((truelowest=pgClusterGet(stkCluster(class),asize))==-1)
	  goto fail;
      stacklowest=truelowest;
    }
    sign("got %x\n",stacklowest);
    anykey();
    sign("o setting descrtbl entry...");
    segSetSegment(params->ldt,sel,base,(dword)a2l((void*)stacklowest),
		  IATYPE_DATA|IADATA_RW|IADATA_EXPDOWN|IATYPE_DPL0,
		  IAFLAG_GRAN4K|IAFLAG_BIG);

    sign("unlocking...");
    segUnlock(params->ldt,sel);
    sign("ok\n");
    sign("pre-loading the pages...\n",params->size);
    pgTake((void*)truelowest,asize,0);

    sign("storing results in moObject...\n");
    anykey();
    *me=(moObject){
      base:(void*)truelowest,
      size:(asize<<12),
      alist:alias
    };
    *alias=(moAlias){selector:sel,table:params->ldt,next:NULL};
    sign("adding memory object into class'instaces.\n");
    if (!moAddObject(class,me))
	log(KLOG_WARNING,0,"SSTK: troubles registering memobj %x",me);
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

//===============================================================
//! Kills-a-system-stack
//---------------------------------------------------------------
/*! Please do NOT call this for the current stack or you're going
 *  to face a hardware reboot
 *///============================================================
kStatus systkKill(moClass *class,moObject *myMo)
{

  enter(DBMEM,"systack::~systack");
  sign("killing systack @ %x",myMo);
  sign("o removing from Blocman class instances set...");
  {
    if (!moDelObject(class,myMo))
      errlog(KLOG_ERROR,KERR_NOENT,
	"SSTK cannot remove memory object %x (%4x).",myMo,myMo->alist->selector);
    sign("ok.\n");
  }
  sign("o deleting selector(s)...\n");
  {
    moAlias *a;
    for (a=myMo->alist;a;a=a->next) {
      sign("table=%x, selector=%x\n",a->table,a->selector);
      segFree(a->table,a->selector);
    }
  }
  sign("o freeing pages...\n");
  pgClusterFree(stkCluster(class),(dword)myMo->base,(myMo->size>>12));
  leave();
  return SUCCESS;
}

//! see memory objects interface specs.
kStatus systkFind(moClass *class,void *addr, moObject **res)
{
  moKey k={addr,0};
  enter(DBMEM|DBMISC,"systack::find");
  *res=(moObject*)moFindObject(&systkClass,&k);
  return intleave(res!=NULL);
}

//! see memory objects interface specs.
kStatus systkMan(moClass *class,moObject *it, moMessage msg)
{
  enter(DBMEM|DBMISC,"sysStack::handler");
  switch(msg.code) {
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
      log(KLOG_LOG,0,"discarded entry %x for SSTK",cmsg->nfoentry);
      systkDoInit(class);

    /* ? */
    } else {
      dword frm;

      sign("getting a new frame ...");
#ifndef __KEEP_ENTRY__
      frm=pgGetFrame();
      log(KLOG_LOG,0,"page frame %x allocated for SSTK",frm);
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
  }
  return intleave(FAIL);
}
/*! @} */

kStatus systkDoInit(moClass *clss)
{
  enter(DBINIT,"SSTK::init");
  sign("creating an objects tree...\n");
  anykey();
  clss->objects=(avlTree)setEmptySet(setAvlClass,sizeof(moObject),
					2*sizeof(dword),moCompare);
  sign("creating a cluster for SSTK moClass...\n");
  anykey();
#ifndef __STATIC_VTABLE__
  clss->vtable=(struct stkVtable*)kalloc(KMEM_USER,sizeof(struct stkVtable));
#endif
  ((struct stkVtable*)(clss->vtable))->cluster=pgClusterNew(clss);
  sign("registering the class...\n");
  anykey();
  moRegisterClass(clss);
  log(KLOG_LOG,0,"class SSTK registered, got cluster %x",stkCluster(clss));
  sign("all done!\n");
  leave();
}

kStatus systkTest()
{
  moClass *class;
  kid32 id={name:"SSTK"};
  /* we'll request a 64K systack, min 16K present, aligned on USS
  */
  systkInit params={
	size:65536,
	minsize:4,
	dataseg:currsegment(),
	ldt:currtable()
  };
  moObject *ret;

  enter(DBINIT,"SSTK::test");
  sign("retreiving moClass...");
  class=moFindClass(id.id);
  sign("%x\n",class);
  sign("allocating a systack...");
  if(ret=class->new(class,&params)) {
	sign("ok (%x)\n",ret);
	sign(" base = %x\n size= %x\n table=%x\n selector=%x\n",
		ret->base,ret->size,ret->alist->table,ret->alist->selector);
	class->kill(class,ret);
  } else sign("fail :(");
  class->new(class,&params);
  class->new(class,&params);
  class->new(class,&params);
  return intleave((ret!=NULL));
}
