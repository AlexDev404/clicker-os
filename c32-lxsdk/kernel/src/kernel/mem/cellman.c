/*******************************************************************
 ** Name:	Cell Manager.					  **
 ** Class:	Memory Object (Hosted)			          **
 ** User:	Anyone who needs it?				  **
 ** UserLevel:	Kernell? or system programs (DPL1)		  **
 **===============================================================**
 ** Goal: provides a fast method to manage a collection of fixed  **
 **       size "cells" of memory.                                 **
 ** The cells manager relies on a bloc allocations system. It     **
 ** tries to minimize the amount of times he has to check a block **
 ** for a free cell by ordering the blocks list.                  **
 **---------------------------------------------------------------**
 ** Initial release: Pype - 13.10.00                              **
 ** Last Change: Pype - 17.10.00 : support blocman fake alignement**
 **                                handler & find doesn't stop k. **
 ** Pype - 26.11.03 - using moclass rather than memobj
 *******************************************************************/
//#define __NO_DEBUG__

#include <sys/global.h>
#include <mem/cellman.h>
#include <einstein.h>
#include <sys/display.h>
#include <sys/error.h>

#define __PROFILE__

#ifdef __PROFILE__
int reorder=0;
int pushback=0;
#endif

//==================================================================
// DECLARATIONS
//==================================================================

//! memory objects class for "cells manager"
/*! \ingroup einstein */
#ifdef __OBSOLETE__
moClass cmClass=moClassDescr("CELL",mkVersion(0,1),
			     MO_HOSTED,
			     (moNew*)cellManNew,(moKill*)cellManKill,
			     cellManFind,cellManHnd,sizeof(cmInit),NULL);
#else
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
    handler:cmHandler,
    create:(moCreate*)cmCreate,
    destroy:(moDestroy*)cmDestroy,
  },
};

group("ksyms.mo.cell")
export("new") void* _new(cmControl *me);
export("free") void _free(cmControl *me,void *ptr);
end
end

//==================================================================
// DEFAULT BLOCK POLICY
//==================================================================

#ifdef __PARANOIA__
kStatus listCheck(cmBlocHead *list)
{
  cmBlocHead *p;
  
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
void cmUnlinkBloc(cmControl *me,cmBlocHead *b)
{
  enter(DBMEM|DBMISC,"cellman.bloc::unlink");
  sign("unlinking %x<-%x->%x...\n",b->prev,b,b->next);
  if (b->next) b->next->prev=b->prev;
  if (b->prev) b->prev->next=b->next;
  else me->bloc.list=b->next;
  leave();
}

//------------------------------------------------------------
//! prepare a block to hold cells 
/*! initializes the header and builds a list of cells within
 *  the Block. the "next" field of the block will point to the
 *  first block in the controller blocks list.
 *///---------------------------------------------------------
void cmPrepareBloc(cmControl *me,cmBlocHead *b)
{
  cmCell *c,*prev;

  enter(DBMEM|DBMISC,"cellman.bloc::prepare");

  sign("me=%x, b=%x\n",me,b);
  b->prev=NULL;
  b->next=me->bloc.list;
  b->nbcell=me->bloc.cells;
  prev=NULL;

  sign("o building cells list");
  c=(cmCell*)(b->data+(me->bloc.cells-1)*me->cellsize);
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
static void _giveBloc(cmControl *me,cmBlocHead *b)
{
  enter(DBMEM|DBMISC,"cellman.bloc::give");
  sign("o removing from the blocs list\n");
  cmUnlinkBloc(me,b);
  sign("o unregistering\n");
  krtUnregister(&(me->auth),&(b->id));
  sign("o releasing memory\n");
#ifdef __ALIGN_FAKE__
  // support blocman fake alignement
  if (b->magic.id) {
    b->id=b->magic.id;
    b->prev=(cmBlocHead*)me->bloc.size;
    kfree (&(b->next));
  } else
#endif
    kfree(b);

  leave();
}


//----------------------------------------------------------------------
//! Get a block to allocate a cell
/*! We are sure that the head-of-list block has no more cells. 
 *  -> provided blocks are oredered, this means no more block has free
 *  cells, so we allocate a new block.
 *///-------------------------------------------------------------------
static cmBlocHead *_getBloc(cmControl *me)
{
  cmBlocHead *b;

  enter(DBMEM|DBMISC,"cellman.bloc::get");
  sign("allocating a new bloc.");
  if (!(b=kealloc(me->prop|KMEM_ALIGNED,me->bloc.size,me->bloc.size)))
    log(KLOG_SEVERE,0,"no more blocs to provide cells");
#ifdef __FAKE_ALIGN__
  // supports blocman fake alignement..
  if (((dword)l2a(b) & (me->bloc.size-1))==sizeof(kmemBlocHeader)) {
    log(KLOG_WARNING,0,"CELLMAN@%x : \n"
	"Got a non-aligned bloc %x (aln=%x). Props were %x",
	me,l2a(b),me->bloc.size-1,me->prop);
    b=(cmBlocHead*)(((void*)b)-8);
    // paranoia check
    if ((dword)l2a(b) & (me->bloc.size-1))
      log(KLOG_SEVERE,0,"impossible to realign the block correctly :(");

    b->magic.id=b->id;
  } else 
#endif
  {
    if ((dword)l2a(b) & (me->bloc.size-1)) {
    log(KLOG_WARNING,0,"CELLMAN@%x : \n"
	"Got a non-aligned bloc %x (aln=%x). Props were %x",
	me,l2a(b),me->bloc.size-1,me->prop);
      error("unexpected bad aligned bloc\n");
    }
    b->magic.id=0;
  }
  sign("o preparing the bloc %x",b);
  cmPrepareBloc(me,b);
  if (me->bloc.list) me->bloc.list->prev=b;
  me->bloc.list=b;

  sign("o registering into blocs validator\n");
  b->id=krtRegister(&(me->auth),&(b->id));

  return xleave(cmBlocHead*,b);
}

//==================================================================
// METHODS FOR MEMORY CLASS
//==================================================================

symbols
group("ksyms.mo.cell")
/*! \addtogroup einstein
 * @{
 */

export("Create")
//! builds a new cell manager
cmObject *cmCreate(cmClass *class,cmInit *p)
{
  int bs,cs;
  cmControl *ctrl=NULL;
  moObject *mo=NULL;
  int i,j;

  enter(DBMEM,"cellman::cellman");
  anykey();
  sign("checking parameters...");
  if (!p) return xleave (moObject*,NULL);

  bs=p->blocsize;
  sign("requested blocsize is %x,",bs);
  for (i=1;i;i=i<<1)
    if (bs&i) j=i;
  bs&=j; // only the highest bit will survive.
  sign(" effective will be %x.\n",bs);
  cs=p->cellsize;
  sign("requested cellsize is %x,",cs);
  // sets cs=n*4, make cells being at least (sizeof(int)).
  if (cs&(sizeof(int)-1) || !cs) cs=(cs&(sizeof(int)-1))+sizeof(int);
  sign(" effective will be %x\n",cs);
  
  if (cs>(bs-sizeof(cmBlocHead))) {
    sign("cells too big for that bloc size");
    return xleave(moObject*,NULL);
  }
  sign("o allocating new controler\n");
  anykey();
  if ((ctrl=kalloc(p->ctrlp,sizeof(cmControl))) &&
      (mo=kalloc(p->ctrlp,sizeof(moObject)))) {
    sign("o making validator\n");
    anykey();
    krtNew(&(ctrl->auth));

    sign("o initializing controler\n");
    anykey();
    ctrl->mo=mo;
    ctrl->new=_new;
    ctrl->free=_free;
    ctrl->cellsize=cs;
    ctrl->prop=p->blocp;
    ctrl->threshold=p->threshold;
    sign("o setting blocs policy\n");
    anykey();
    {
      struct cmBlocPolicy init={(p->get)?p->get:_getBloc,
				(p->give)?p->give:_giveBloc,
				(p->kill)?p->kill:_giveBloc,
				bs,(bs-sizeof(cmBlocHead))/cs,NULL,NULL};
      ctrl->bloc=init;
    }
    
    sign("o initializing memory object\n");
    mo->base=ctrl;
    mo->size=sizeof(cmControl);
    mo->controller=ctrl;
    mo->alist=NULL;

    sign("o adding into class objects set\n");
    if (!moAddObject(class,mo))
      error ("unexpected fail in moAddObject!");
  }
  else {
    sign("not enough memory for system zones");
    if (ctrl) kfree(ctrl);
    if (mo) kfree(mo);
    ctrl=NULL;
  }

  leave();
  return mo;
}


export("Destroy")
//------------------------------------------------------------------
//! destroys a cells manager.
/*! We call to the imported method "KILL" to free definitively all
 *  blocks, including those laying in the "pool"
 *///---------------------------------------------------------------
kStatus cmDestroy(cmClass *class,cmObject *mo)
{
  cmControl *me=(cmControl*)mo->controller;
  cmBlocHead *a,*b;
  enter(DBMEM,"cellman::~cellman");
  sign("o releasing blocs");
  for (b=me->bloc.list;b;b=a) {
    a=b->next;
    me->bloc.kill(me,b);
    sign(".");
  }
  sign(" done.\n");
  sign("o releasing pool");
  for (b=me->bloc.pool;b;b=a) {
    a=b->next;
    me->bloc.kill(me,b);
    sign(".");
  }
  sign(" done.\n");
  sign("o removing memory object\n");
  moDelObject(class,me->mo);
  sign("o releasing control memory\n");
  krtKill(&(me->auth));
  kfree(me->mo);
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
cmControl *cmReuse(moClass *clss, int size)
{
  cmControl *ctrl=NULL;
  moObject *mo=NULL;
  enter(DBMEM,"cellman::reuse(by size)");
  sign("looking up the reusable repository for size %i",size);
  ctrl=avlFind(&((cmVtable*)clss->vtable)->reusable,&size);
  if (!ctrl) {
    cmInit init={
      ctrlp: KMEM_USER,
      blocp: KMEM_USER,
      cellsize: size,
      blocsize: 4096,
      threshold: 8,
    };
    cmReference *ref=NULL;
    sign("no controller so far. Creating one ...");
    anykey();
    if ((mo=cellManNew(clss,&init)) &&
	(ref=kalloc(KMEM_USER,sizeof(cmReference)))) {
      *ref=(cmReference){size:size, control:mo->controller};
      sign("creation successful, inserting in 'reusable' tree\n");
      avlAdd(&((cmVtable*)clss->vtable)->reusable,ref,NULL);
      ctrl=mo->controller;
    } else {
      sign("creation failed. rolling back\n");
      if (ref) kfree(ref);
      if (mo) cellManKill(clss,mo);
      ctrl=NULL;
    }
  }
  return xleave(cmControl*, ctrl);
}


/*! @} */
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
/*static*/ cmBlocHead *_retrieve(cmControl *me,void *ptr)
{
  cmBlocHead *b=a2l((void*)((dword)(l2a(ptr))&(~(me->bloc.size-1))));
  enter(DBMEM|DBMISC,"cellman::retrieve");
  sign("cell %x seems to come from bloc %x...\n",ptr,b);
  if (krtCheck(&(me->auth),&(b->id))) {
    sign("confirmed\n");
    return xleave(cmBlocHead*,b);
  }
  else {
    sign("something wrong!\n");
    return xleave(cmBlocHead*,NULL);
  }
}

//---------------------------------------------------------------
//! allocates a cell
/*! We automatically the cell in the head-of-list block.
 *  Once allocation is made, we check this block can remain head.
 *  It will be "pushed" back in the list if the following block
 *  has at least twice more free cells (hysteresis)
 *///------------------------------------------------------------
static void* _new(cmControl *me)
{
  cmBlocHead *a,*b;
  cmCell *p;
  enter(DBMEM|DBALLOC,"cellman::new");
  sign("choosing bloc...\n");
  sign("list head is %x and hold %i free cells\n",me->bloc.list,
       (me->bloc.list)?me->bloc.list->nbcell:0);
  b=(me->bloc.list && me->bloc.list->nbcell)?me->bloc.list:me->bloc.get(me);
  sign("getting cell...\n");
  b->nbcell--;
  p=b->cells;
  b->cells=p->next;
  if (b->nbcell>me->threshold || !b->nbcell) {
#ifdef __PARANOIA__
  sign("checking list consistency...");
  listCheck(me->bloc.list);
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
      else me->bloc.list=a;
      a->prev=b->prev;
      b->prev=a;
      if (a->next) a->next->prev=b;
      b->next=a->next;
      a->next=b;
    }
#ifdef __PARANOIA__
  sign("checking list consistency...");
  listCheck(me->bloc.list);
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
static void _free(cmControl *me,void *ptr)
{
  cmBlocHead *a,*b;
  cmCell *c=(cmCell*)ptr;
  enter(DBMEM|DBALLOC,"cellman::free");
  b=_retrieve(me,ptr);
  if (b) {
    b->nbcell++;
    c->next=b->cells;
    b->cells=c;
    if (b->nbcell == me->bloc.cells) me->bloc.give(me,b);    
    else 
      if (b->nbcell>me->threshold) {
	sign("reordering "); 
	while ((a=b->prev) && (b->nbcell > (a->nbcell<<1))) {
#ifdef __PROFILE__
	  reorder++;
#endif
	  sign(".");
	  if (a->prev) a->prev->next=b;
	  else me->bloc.list=b;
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

#ifdef __OBSOLETE__
//----------------------------------------------------------
//! look for a CELL object from an address.
/*! note: the MO_HOSTED doesn't manage a precise area and
 *  don't need a lookup methods 
 *///-------------------------------------------------------
kStatus cellManFind(moClass *class,void *addr, moObject **res)
{
  enter (DBMEM|DBMISC,"cellman::find");
  sign(KERROR "attempt to use a non-implemented function");
  return intleave(FAIL);
}
#endif



//-------------------------------------------------------------------
//! messages handler.
/*! For now, the manager is only able to count aliases.
 *///----------------------------------------------------------------
kStatus cmHandler(moClass *class,moObject *it,moMessage msg)
{
  enter (DBMEM|DBMISC,"cellman::handler");
  switch(MOMSG_TYPE(msg)) {
  case MOMSG_ERROR:
    errlog(KLOG_WARNING,0,"error handler not yet implemented");

  case MOMSG_COMMAND:
    switch(MOMSG_CODE(msg)) {
    case MOCMD_IMPORT:
      /** when the class is imported in a new environment, we just drop
       *  its vtable, which will 'reset' class-wide variables.
       */
      class->vtable=kalloc(KMEM_USER,sizeof(cmVtable));
      ((cmVtable*)class->vtable)->reuse=_reuseBySize;
      ((cmVtable*)class->vtable)->reusable=(avlTree)
	setEmptySet(&setAvlClass,sizeof(cmReference),sizeof(dword),setIntCompare);
      return intleave(SUCCESS);
    default:
      errlog(KLOG_WARNING,0,"no applyable command");
    }
    
  case MOMSG_QUERY:
    switch(MOMSG_CODE(msg)) {
    case MOQRY_NBALIAS: {
      int i=0;
      if (it) {
	moAlias *p;
	for (p=it->alist;p;p=p->next) i++;
      }
      *((int*)msg.io)=i;
      return intleave(SUCCESS);
    }
    default:
      return intleave(FAIL);
    }
  }
}

