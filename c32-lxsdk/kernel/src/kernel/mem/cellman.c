/* -- slang -- */
/*******************************************************************
 ** Name:	Cell Manager.					  **
 ** Class:	Memory Object (Hosted)			          **
 ** User:	Anyone who needs it?				  **
 ** UserLevel:	Kernell? or system programs (DPL1)		  **
 **===============================================================**
 ** Goal: provides a fast method to manage a collection of fixed  **
 **       size "cells" of memory.                                 **
 ** The cells manager relies on a block allocations system. It     **
 ** tries to minimize the amount of times he has to check a block **
 ** for a free cell by ordering the blocks list.                  **
 **---------------------------------------------------------------**
 ** Initial release: Pype - 13.10.00                              **
 ** Last Change: Pype - 17.10.00 : support blocman fake alignement**
 **                                handler & find doesn't stop k. **
 ** Pype - 26.11.03 - using moclass rather than memobj            **
 ** Pype - 09.08.04 - don't give back the last block.             **
 *******************************************************************/
//#define __NO_DEBUG__

#include <sys/global.h>
#include <mem/cellman.h>
#include <sys/display.h>
#include <sys/error.h>
#include <slang.h>

#define __PROFILE__
#define __PARANOIA__
#ifdef __PROFILE__
int reorder=0;
int pushback=0;
#endif

//==================================================================
// DECLARATIONS
//==================================================================

//! memory objects class for "cells manager"
/*! \ingroup einstein */
symbols
export("system.moclass.cell")
     //! the 'reference' cell class.
     /*! sane components should not use the core class. Instead,
      *  they should call moFindClass(CELL_MAGIC) and they'll
      *  receive the kds://local.moclass.cell (if this local
      *  class descriptor doesn't exists, it will be cloned
      *  from the core class)
      *  The 'core' class has a handler for the sake of cloning only :)
      */
cmClass cmCoreClass={
  _:{
    pname:CELL_MAGIC,
    size:sizeof(cmCoreClass),
    mode:MOCLASS_KREFERENCE,
    super:NULL,
    handler:(moHandler*)cmHandler,
    create:(moCreate*)cmCreate,
    destroy:(moDestroy*)cmDestroy,
    implements: { each: {
      cmd:MOCLASS_ALL,
      qry:MOCLASS_NONE,
      err:MOCLASS_NONE,
    }}
  },
  reusable:(avlTree)
  setEmptySet(&setAvlClass,sizeof(cmReference),sizeof(dword),setIntCompare),
};

group("ksyms.mo.cell")
export("new") void* cmNew(cmObject *me);
export("free") void cmFree(cmObject *me,void *ptr);
end
end

//==================================================================
// DEFAULT BLOCK POLICY
//==================================================================

#ifdef __PARANOIA__
kStatus listCheck(cmBlockHead *list)
{
  cmBlockHead *p;
  
  for (p=list;p;p=p->next) {
    if (p->next && p->next->prev!=p) {
      error("bad backlink!");
    }
    if (p->nbcell>=0) p->nbcell=~p->nbcell;
    else{
      error("loop in the list!");
    }
  }
  for (p=list;p;p=p->next)
    p->nbcell=~p->nbcell;
}
#endif

//-------------------------------------------------------------
//! removes a block from the block list
//-------------------------------------------------------------
void cmUnlinkBlock(cmObject *me,cmBlockHead *b)
{
  enter(DBMEM|DBMISC|DBALLOC,"cellman.block::unlink");
  sign("unlinking %x<-%x->%x...\n",b->prev,b,b->next);
  if (b->next) b->next->prev=b->prev;
  if (b->prev) b->prev->next=b->next;
  else me->block.list=b->next;
  leave();
}

//------------------------------------------------------------
//! prepare a block to hold cells 
/*! initializes the header and builds a list of cells within
 *  the Block. the "next" field of the block will point to the
 *  first block in the controller blocks list.
 *///---------------------------------------------------------
void cmPrepareBlock(cmObject *me,cmBlockHead *b)
{
  cmCell *c,*prev;

  enter(DBMEM|DBMISC|DBALLOC,"cellman.block::prepare");

  sign("me=%x, b=%x\n",me,b);
  b->prev=NULL;
  b->next=me->block.list;
  b->nbcell=me->block.cells;
  prev=NULL;

  sign("o building cells list");
  c=(cmCell*)(b->data+(me->block.cells-1)*me->cellsize);
  for(;(dword)c>=(dword)b->data;c=(cmCell*)((void*)c-me->cellsize)) {
    c->next=prev;
    prev=c;
    sign(".");
  }
  b->cells=prev;
  sign(" done\n");  
  leave();
}

//------------------------------------------------------------------
//! Free a block.
/*! Freeing the block guarantees it will be unregistered from the 
 *  references table and returning block memory to the system.
 *///----------------------------------------------------------------
static void _giveBlock(cmObject *me,cmBlockHead *b)
{
  enter(DBMEM|DBMISC|DBALLOC,"cellman.block::give");
  sign("o removing from the blocks list\n");
  cmUnlinkBlock(me,b);
  sign("o unregistering\n");
  krtUnregister(&(me->auth),&(b->id));
  sign("o releasing memory\n");
  kfree(b);
  leave();
}


//----------------------------------------------------------------------
//! Get a block to allocate a cell
/*! We are sure that the head-of-list block has no more cells. 
 *  -> provided blocks are oredered, this means no more block has free
 *  cells, so we allocate a new block.
 *///-------------------------------------------------------------------
static 
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(cmBlockHead*,x) //#
cmBlockHead* //#!type
_getBlock(cmObject *me)
{
  cmBlockHead *b;

  enter(DBMEM|DBMISC|DBALLOC,"cellman.block::get");
  sign("allocating a new block.");
  if (!(b=kealloc(me->prop|KMEM_ALIGNED,me->block.size,me->block.size)))
    errlog(KLOG_SEVERE,0,"no more blocks to provide cells");
  
#ifdef __PARANOIA__
  if ((dword)l2a(b) & (me->block.size-1)) {
    log(KLOG_WARNING,0,"CELLMAN@%x : \n"
	"Got a non-aligned block %x (aln=%x). Props were %x",
	me,l2a(b),me->block.size-1,me->prop);
    error("unexpected bad aligned block\n");
  }
#endif
  b->magic.id=0;
  
  sign("o preparing the block %x",b);
  cmPrepareBlock(me,b);
  if (me->block.list) me->block.list->prev=b;
  me->block.list=b;

  sign("o registering into blocks validator\n");
  b->id=krtRegister(&(me->auth),&(b->id));

  return xleave(cmBlockHead*,b);
}
//#!!
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x) //#

//==================================================================
// METHODS FOR MEMORY CLASS
//==================================================================

symbols
group("ksyms.mo.cell")
/*! \addtogroup einstein
 * @{
 */


export("Create")
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(cmObject *,x) //#
cmObject * //#!type
//! builds a new cell manager
cmCreate(cmClass *class,cmInit *p)
{
  int bs,cs;
  cmObject *me=NULL;
  int i,j;

  enter(DBMEM,"cellman::cellman");
  anykey();
  sign("checking parameters...");
  if (!p) errsign(KERR_PARAM,"no parameters");

  bs=p->blocksize;
  sign("requested blocksize is %x,",bs);
  for (i=1;i;i=i<<1)
    if (bs&i) j=i;
  bs&=j; // only the highest bit will survive.
  sign(" effective will be %x.\n",bs);
  cs=p->cellsize;
  sign("requested cellsize is %x,",cs);
  // sets cs=n*4, make cells being at least (sizeof(int)).
  if (cs&(sizeof(int)-1) || !cs) cs=(cs&(sizeof(int)-1))+sizeof(int);
  sign(" effective will be %x\n",cs);
  
  if (cs>(bs-sizeof(cmBlockHead))) 
    errsign(KERR_PARAM,"cells too big for that block size");

  sign("o allocating new controler\n");
  anykey();
  if ((me=kalloc(p->ctrlp,sizeof(cmObject)))) {
    me->_class=class; // construction ok.
    sign("o making validator\n");
    anykey();
    krtNew(&(me->auth));

    sign("o initializing controler\n");
    anykey();
    me->cellsize=cs;
    me->prop=p->blockp;
    me->threshold=p->threshold;
    sign("o setting blocks policy\n");
    anykey();
    {
      struct cmBlockPolicy init={
	get:(p->get)?p->get:_getBlock,
	give:(p->give)?p->give:_giveBlock,
	kill:(p->kill)?p->kill:_giveBlock,
	size:bs,
	cells:(bs-sizeof(cmBlockHead))/cs,
	list:NULL,
	pool:NULL
      };
      me->block=init;
    }
  } else {
    sign("not enough memory for system zones");
    if (me) kfree(me);
    me=NULL;
  }
  return xleave(cmObject*,me);
}
//#!!
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x) //#

export("Destroy")
//------------------------------------------------------------------
//! destroys a cells manager.
/*! We call to the imported method "KILL" to free definitively all
 *  blocks, including those laying in the "pool"
 *///---------------------------------------------------------------
kStatus cmDestroy(cmClass *class,cmObject *me)
{
  cmBlockHead *a,*b;
  enter(DBMEM,"cellman::~cellman");
  sign("o releasing blocks");
  for (b=me->block.list;b;b=a) {
    a=b->next;
    me->block.kill(me,b);
    sign(".");
  }
  sign(" done.\n");
  sign("o releasing pool");
  for (b=me->block.pool;b;b=a) {
    a=b->next;
    me->block.kill(me,b);
    sign(".");
  }
  sign(" done.\n");
  sign("o releasing control memory\n");
  krtKill(&(me->auth));
  kfree(me);
  leave();
}

export("reuse")
//! find an object that will provide the "right" size
/*! look up the objects tree of the class to locate a provider that will
 *  have the correct cell size. If none exist, well, ... create it ;)
 *
 *  You're strongly suggested to find the moClass from the space tree first ;)
 *  Note: only managers that have been build with the 'reuse' function will
 *  be allowed to be reused ;)
 */
cmObject *cmReuse(cmClass *clss, int size)
{
  cmObject *me=NULL;

  enter(DBMEM,"cellman::reuse(by size)");
  sign("looking up the reusable repository for size %i",size);
  me=avlFind(&(clss->reusable),&size);
  if (!me) {
    cmInit init={
      ctrlp: KMEM_USER,
      blockp: KMEM_USER,
      cellsize: size,
      blocksize: 4096,
      threshold: 8,
    };
    cmReference *ref=NULL;
    sign("no controller so far. Creating one ...");
    anykey();
    if ((me=cmCreate(clss,&init)) &&
	(ref=kalloc(KMEM_USER,sizeof(cmReference)))) {
      *ref=(cmReference){size:size, control:me};
      sign("creation successful, inserting in 'reusable' tree\n");
      avlAdd(&clss->reusable,ref,NULL);
    } else {
      sign("creation failed. rolling back\n");
      if (ref) kfree(ref);
      if (me) cmDestroy(clss,me);
      me=NULL;
    }
  }
  return xleave(cmObject*, me);
}


/*! @} */
end
end

//==================================================================
// UTILITY METHODS
//==================================================================

//--------------------------------------------------------------------
//! finds back the block that provided a cell in the past
/*! We use the fact that blocks are aligned. -> we just have to 
 *  mask lower bits of a cell' absolute address to find back it's  
 *  block absolute address
 *  This address is then checked by the KREFS authentifier ...
 *///-----------------------------------------------------------------
/*static*/ cmBlockHead *_retrieve(cmObject *me,void *ptr)
{
  cmBlockHead *b=a2l(((l2a(ptr))&(~(me->block.size-1))));
  enter(DBMEM|DBALLOC|DBMISC,"cellman::retrieve");
  sign("cell %x seems to come from block %x...\n",ptr,b);
  if (krtCheck(&(me->auth),&(b->id))) {
    sign("confirmed\n");
    return xleave(cmBlockHead*,b);
  }
  else {
    sign("something wrong [%x]->%i!\n",b,b->id);
    return xleave(cmBlockHead*,NULL);
  }
}

//---------------------------------------------------------------
//! allocates a cell
/*! We automatically the cell in the head-of-list block.
 *  Once allocation is made, we check this block can remain head.
 *  It will be "pushed" back in the list if the following block
 *  has at least twice more free cells (hysteresis)
 *///------------------------------------------------------------
void* cmNew(cmObject *me)
{
  cmBlockHead *a,*b;
  cmCell *p;
  enter(DBMEM|DBALLOC,"cellman::new");
  sign("choosing block...\n");
  sign("list head is %x and hold %i free cells\n",me->block.list,
       (me->block.list)?me->block.list->nbcell:0);
  b=(me->block.list && me->block.list->nbcell)?me->block.list:me->block.get(me);
  sign("getting cell...\n");
  b->nbcell--;
  p=b->cells;
  b->cells=p->next;
  if (b->nbcell>me->threshold || !b->nbcell) {
#ifdef __PARANOIA__
  sign("checking list consistency...");
  listCheck(me->block.list);
  sign("ok\n");
#endif
    sign((b->nbcell)?"reordering ":"pushback ");
    while ((a=b->next) && (a->nbcell > (b->nbcell<<1))) {
#ifdef __PROFILE__
    if (b->nbcell) reorder++; else pushback++;
#endif
      sign(".(%x:%i->%x:%i)",b,(b)?b->nbcell:-1,a,(a)?a->nbcell:-1);
      // put a (b->next) before b in the double-linked list.
      sign("prev=%x",b->prev);
      if (b->prev) b->prev->next=a;
      else me->block.list=a;
      a->prev=b->prev;
      b->prev=a;
      if (a->next) a->next->prev=b;
      b->next=a->next;
      a->next=b;
    }
#ifdef __PARANOIA__
  sign("checking list consistency...");
  listCheck(me->block.list);
  sign("ok\n");
#endif
  }
  return xleave(void*,p);
}
//-------------------------------------------------------------
//! frees a cell
/*! If the cell pointer doesn't come from a regular registered
 *  block, the operation has no effect and the cell is dropped.
 *
 *  Once the cell has been freed, we check the target block can
 *  keep its current position.
 *  (It will continue advancing while the previous blocks has
 *   less than half free cells of the current block)
 *  If the block becomes completely free, it's given back to 
 *  the block manager.
 *///----------------------------------------------------------
void cmFree(cmObject *me,void *ptr)
{
  cmBlockHead *a,*b;
  cmCell *c=(cmCell*)ptr;
  enter(DBMEM|DBALLOC,"cellman::free");
  b=_retrieve(me,ptr);
  if (b) {
    b->nbcell++;
    c->next=b->cells;
    b->cells=c;
    /** at least keep one block **/

    if (b->nbcell == me->block.cells) {
      if (b->prev!=NULL || b->next!=NULL)
	me->block.give(me,b);    
    } else 
      if (b->nbcell>me->threshold) {
	sign("reordering "); 
	while ((a=b->prev) && (b->nbcell > (a->nbcell<<1))) {
#ifdef __PROFILE__
	  reorder++;
#endif
	  sign(".");
	  if (a->prev) a->prev->next=b;
	  else me->block.list=b;
	  b->prev=a->prev;
	  a->prev=b;
	  if (b->next) b->next->prev=a;
	  a->next=b->next;
	  b->next=a;
	}
	sign(" done\n");
      }
  }
  leave();
}


//-------------------------------------------------------------------
//! messages handler.
/*! For now, the manager is only able to count aliases.
 *///----------------------------------------------------------------
kStatus cmHandler(cmClass *class,cmObject *it,moMessage msg)
{
  enter (DBMEM|DBMISC,"cellman::handler");
  switch(MOMSG_TYPE(msg)) {
  case MOMSG_ERROR:
    errlog(KLOG_WARNING,0,"error handler not yet implemented");

  case MOMSG_COMMAND:
    switch(MOMSG_CODE(msg)) {
    case MOCMD_CLONE:
      /** when the class is imported in a new environment, we just drop
       *  its vtable, which will 'reset' class-wide variables.
       */
      class->reusable=(avlTree)
	setEmptySet(&setAvlClass,sizeof(cmReference),sizeof(dword),setIntCompare);
      return intleave(SUCCESS);
    default:
      errlog(KLOG_WARNING,0,"no applyable command");
    }
    
  default:
    return intleave(FAIL);
  }
}

