/* -- slang -- */
/*****************************************************************************
 ** Name:	Bloc Manager.						    **
 ** Class:	Memory Object						    **
 ** User:	Anyone who needs it?					    **
 ** UserLevel:	Kernell? or system programs (DPL1)			    **
 **=========================================================================**
 ** Goal: 	A useless memory allocator that support stupid functions    **
 ** 		like "malloc" and "free" for allocating system memory using **
 **		a Lost Zone and the pager. No expansion, no migration,      **
 **		no virtualization.                                          **
 **-------------------------------------------------------------------------**
 ** Dlod-var:	ZoneGran: granularity of a zone (from *LOST* controller)    **
 **		PageGran: page granularity (from processor)		    **
 **		&base	: reference to the base of segment (actually _code32**
 **-------------------------------------------------------------------------**
 ** Writer: 	Pype - 3/11/98						    **
 ** Last change:02/02/99: new conventionCall for Btree			    **
 **   about 09.00: ported to C                                              **
 **   pype - 17.10.00 : adapting to the new memory objects "standard"       **
 **   pype - 27.03.01 : support de multiple politiques de gestion des pages **
 **   pype - 24.02.02 : pgtake/pggive attributes are obsolete.              **
 **   pype - 19.03.02 - Adapted to C version of lostzone                    **
 **   pype - 02.04.02 : removed OLD_LOSTZONE references.                    **
 **   pype - 27.11.03 : porting to the new moclass framework.               **
 **   pype - 29.12.03 : cleaning up vaddr_t and l2a things                  **
 ** Last debug: pype - 18.04.01 - very w8rd things in alnew corrected       **
 **   pype - 29.04.01 - fault due to a bad sign in "free"                   **
 **   pype - 01.05.01 - A clean version of _alnew brought to you ;)         **
 **   pype - 01.04.02 - Double l2a() bug on upper post-virtualization       **
 **   pype - 30.12.03 - Made sure no 'negative count' was transmitted to    **
 **                     paging:blocman commands (as they don't like them)   **
 ****************************************************************************/

#define __BLOCMAN_USES_KDS
#define __NO_SYS_PAGING_TABLE
#define __NO_SYS_PAGING_ZONE

//#define __NO_DEBUG__
#include <sys/global.h>
#include <sys/display.h>
#include <slang.h>
#include <mem/blocman.h>
//#include <einstein.h>
//#include <api/paging.h>
#define __SYS__PAGING_BLOCMAN_PREFIX(x) pgb##x
#include <api/kpaging.api>

extern kdsClient InitialBlocmanClient;
client("sys.paging","blocman") blocmanPagingClient=&InitialBlocmanClient;



static void* _new(bmObject *me,int size);
static void _free(bmObject *me,void *pos);
static void _size(bmObject *me,int *total,int *max);
static void* _alnew(bmObject *me,int size,kmemProp prop,dword align);

moHandler bmMan;

#include "blocpg.c"

struct bmImport _defaultImports={
  _pg_lock,_pg_unlock,_pg_give,_pg_take,_pg_check
};

struct bmImport _kernelImports={
  _memmap_lock,  _memmap_lock,  _memmap_give,  _memmap_take,  _memmap_check
};

#define lock me->import.lock
#define unlock me->import.unlock
#define pg_check me->import.chck
#define pg_take me->import.take
#define pg_give me->import.give

extern bmObject *esysHeap;

static inline vaddr_t alndn(vaddr_t x) {
  return ((x)&~(PG_SIZE-1));
}

static inline vaddr_t alnup(vaddr_t x) {
  if (!(x&(PG_SIZE-1)))
    return x;
  else return alndn(x)+PG_SIZE;
}


/*********************************************************************
 ** CLASS RESOURCES                                                 **
 **-----------------------------------------------------------------**
 ** Descriptions and methods for the memory class "BLOCMAN"         **
 *********************************************************************/
symbols
export("system.moclass.BLOC")
//! Memory class descriptor
/*! \ingroup einstein 
 *  as the class is a 'helper' and will not register objects into
 *  pgArea system, it does not need any "super" or "handler" thingy.
 */
bmClass bmCoreClass={
  _:{
    pname:BLOC_MAGIC,
    size:sizeof(bmClass),
    mode:MOCLASS_SINGLETON,
    super:NULL,
    handler:NULL,
    create:(moCreate*)bmCreate,
    destroy:(moDestroy*)bmDestroy,
  },
  size:_size,
  new:_new,
  free:_free,
  alnew:_alnew,
};



/*! \addtogroup einstein 
 * @{
 */
group("ksyms.mo.blocman")
     export("Create")
//======================================================================
//! BLOC manager builder
// ---------------------------------------------------------------------
/*! We get a structure bmInit as param wich groups every initialisation
 *  parameters like position and size of controlled memory and the  
 *  BLOCMAN object used to allocate system zones of this manager
 *///===================================================================
bmObject *bmCreate(bmClass *class,bmInit *params)
{
  bmObject *me=NULL;
  //  moObject *myMo;
  bmObject *up=params->bm;
  
  enter(DBMEM,"blocman::blocman");
  
  if (!up) up=esysHeap;
  if (!up) fatal("no memory provider");

  sign("o allocating memory for descriptor\n");
  me=(bmObject*) up->_class->new(up,sizeof(bmObject)/*+sizeof(moObject)*/);
  /*  myMo=(moObject*)(me+1);
      me->mo=myMo;*/
  me->up=up;
  me->_class=class;
  sign("o got %x\n",me);
  if (me) {
    int box=(params->size>>16)+((params->size&0xffff)?1:0);
    int lostsize=sizeof(lzObject)+2*sizeof(dword)*box;
    lzObject *lost;

    sign("o allocating memory for *LOST*... (%x bytes, %i boxes)\n",
	params->size,box);
    anykey();
    lost=(lzObject *)up->_class->new(up,lostsize);
    sign("o got %x\n",lost);
    if(!lost) {
      sign("X no memory for *LOST*: leaving\n");
      up->_class->free(up,me);
      leave();
      return NULL;
    }

    sign("o initializing *LOST*...");
    anykey();
    lzSetup(lost,box, (dword)params->base);
    me->lost=lost;

    sign("ok.\n");
    sign("o Initializing memoryObject...");
    //    memset(myMo,0,sizeof(moObject));
    me->base=l2a(params->base);
    me->size=params->size;
    sign("(@%x, #%x)ok\n",me->base,me->size);
    anykey();

      /*     
	     if (!moAddObject(class,myMo)) {
	     sign("X zone already managed!\n");
	     lzKill(lost);
	     up->_class->free(up,lost);
	     up->_class->free(up,me);
	     leave();
	     return NULL;
      }
      */

    sign("o Initializing controller...");
    anykey();

    if (params->import) {
      me->import=*params->import;
    } else {
      me->import=_defaultImports;
    }

    /*    me->size=_size;
	  me->new=_new;
	  me->free=_free;
	  me->alnew=(alnew_type*)_alnew;
    */
    sign("ok\n");

    sign("o Mapping first page(s)...");
    anykey();
    {
      int p;
      for (p=0;
	   p < 1+((int)(alndn(l2a(params->base))+ZONE_GRAN
			-alndn(l2a(params->base)))>>12);
	   p++)
	sign("(%x)",alndn(l2a(params->base)));
	pg_check(alndn(l2a(params->base)));

      sign("Ok.\n");
    }
    
    sign("o creating the first freebloc...");
    anykey();
    {
      lzZone *zone=(lzZone *)(params->base);
      sign("starting @%x, #%x\n",params->base,params->size);
      zone->magic.id=BLOC_MAGIC_TAG;
      zone->size=params->size;
      _free(me,((void*)zone)+8);
    }
    sign("ok.\n");
  }// else myMo=NULL;
  leave();
  return me; //myMo;
}

export("Destroy")
// ==============================================================
//! Destroys a bloc manager
// --------------------------------------------------------------
/*! Gives resources (controlled memory, blocs used by controllers)
 *  back to the system.
 * 
 * This will fail if the manager was not registered into bmClass
 *///============================================================
kStatus bmDestroy(bmClass *class,bmObject *me)
{
  //  bmObject *me=(bmObject*)myMo->controller;
  enter(DBMEM,"blocman::~blocman");
  sign("killing blocman @ %x",me);

    /*
      if (!moDelObject(class,myMo)) {
      sign("\nX cannot remove this object.\n");
      leave();
      return FAIL;
    }
    */

  sign("o Unmapping all managed pages...");
  {
    vaddr_t lo=alnup(me->base);
    vaddr_t hi=alndn(me->base+me->size);
    lock();
    pg_give(lo,(hi-lo)>>12,0); // just set it free...
    unlock();
    sign("ok.\n");
  }
  sign("o calling *LOST* destructor");
  lzKill(me->lost);
  sign("ok.\n");
  if (me->up){
    sign("o freeing control memory to upper-controler...");
    me->up->_class->free(me->up,me->lost);
    me->up->_class->free(me->up,me);
  }
  leave();
  return SUCCESS;
}


export("Handler")
//! messages handler, NYI
kStatus bmMan(moClass *class,moObject *it, moMessage msg)
{
  return FAIL;
}

/*! @} */

end
end

#ifdef __OBSOLETE__
//! find back a BLOCMAN from one address it manages.
kStatus bmFind(moClass *class,void *addr, moObject **res)
{
  moKey k={addr,0};
  enter(DBMEM|DBMISC,"blocman::find");
  *res=(moObject*)moFindObject(class,&k);
  return (res!=NULL);
}
#endif


/****************************************************************
 ** CONTROLER METHODS                                          **
 ****************************************************************/


// ==============================================================
//!  allocates a bloc of _size_ bytes (at least)
// --------------------------------------------------------------
/*! Finds an available block and "fills" it with physical memory.
 * (or mark its memory as busy if no paging present)
 *///============================================================
 /*! The bloc is identified through the "return pointer" and is 
   preceded by a "block identificator" made of a 'BLOC' tag and
   holding the size that will be given back to LOSTZONE when the
   block will be freed.
 */
void* _new(bmObject *me,int size)
{
  lzZone *b=NULL;

  enter(DBMEM|DBALLOC,"blocman::new");
  sign("bmObject@%x, lost@%x\n",me,me->lost);
  sign("request for a %x wide bloc,",size);
  anykey();
  size=(size+8);
  size=!(size&(ZONE_GRAN-1))?size:(size&~(ZONE_GRAN-1))+ZONE_GRAN;
  sign("allocating a %x wide bloc\n",size);

  {
    int i=me->lost->nbBoxes,j;
    int *big=((int*)((me->lost)+1))+i;

    sign("checking for a big-enough zone (from %x, %i boxes)",big,i);
    anykey();
    for (j=0;j<i;j++) {
      sign("(%x)",big[j]);
      if (big[j]>=size) break;
      else sign(".");
    }

    if (j==i) {
      return xleave(void*,NULL);
    }

    sign("\ntesting box %i...",j);
    anykey();
    b=lzGet(me->lost,size);
    if (!b) {
      sign("didn't work.\n");
      return xleave(void*,NULL);
    }
  }

  lock();
  sign("got %x\n",b);
  sign("checking vaddr %x using %x, ",l2a(b),pg_check);
  anykey();
  pg_check(alndn(l2a(b)));
  sign("making header...\n");
  anykey();
  b->magic.id=BLOC_MAGIC_TAG;
  b->size=size;
  anykey();

  sign("engaging trailer...\n");
  anykey();
  pg_check(alndn(l2a(b)+size-1));

  sign("engaging main...\n");
  {
    vaddr_t lo=alnup(l2a(b)+8);
    vaddr_t hi=alndn(l2a(b)+size-1);

    sign("lo=%x, hi=%x\n",lo,hi);
    anykey();
    if (lo<hi)
      pg_take(lo,(hi-lo)>>12,0/*,PG_SYSTEM|PG_PRESENT|PG_SYSOBJECT*/);
  }
  unlock();
  return xleave(void*,((void*)b)+8);
}

//=================================================================
//! allocates an ALIGNED region
//-----------------------------------------------------------------
/*! principe: we allocate a block of size+align bytes, then we get
 *            an aligned address out of it. The "exceeding" memory
 *            is then immediately given back :)
 *///==============================================================
void* _alnew(bmObject *me, int size, kmemProp prop, dword align)
{
  void *got; // pointer to the received block
  void *ret; // pointer to the returned block
  bmHead *bloc; //control informations for the block


/*        got            got+align+size
	+--|-+----+----+----+-|--+----+
	|  +--------------+---+       |
	|  XX|            |XXX|       |
	|  +-+------------+---+       |
	+----|------------|-----------+
	    ret       ret+size

*/

#define absolute(x) (l2a(x))
#define _alnup(x,y,z) a2l(((absolute(x) & ~(y-1))+z))


  if (prop & KMEM_ALIGNED) {
    enter(DBMEM|DBALLOC,"blocman::alnew");
    sign("ALNEW : alocating a %x+%x bytes bloc\n",size,align);
    anykey();
    got=_new(me,size+align);
    if (!got) return xleave(void*,NULL);
    if (absolute(got) & (align-1)==0) {
	sign("received bloc %x is aligned!\n",got);
	ret=got;
	bloc=(bmHead*)(got-8);
    } else {
	int fsize; // size of the prefix (to be freed)

	sign("received bloc %x is not aligned |%x|\n",got,absolute(got));
	ret=_alnup(got,align,align);
	fsize=(ret-got)-8;
	sign("aligned @ %x |%x| (fsize=%x)\n",ret,absolute(ret),fsize);
	if (fsize==-8) {
		sign("got == ret ;)\n");
		bloc=(bmHead*)(got-8);
	} else if (fsize>=0) {
	  sign("have to use a 'HOST' bloc\n");
	  bloc=(bmHead*)(ret-16);

	  (bloc+1)->magic.id=HOST_MAGIC_TAG;
	  (bloc+1)->size=(int)bloc;
	  sign("bloc header=[%ac]\n",8,bloc+1);

	  if (fsize>0) {
	     bmHead *pre=(bmHead*)(got-8);
	     sign("preparing to free pre-zone [%x .. %x]\n",pre,(void*)pre+fsize);
	     *bloc=*pre;
	     pre->size=fsize;
	     bloc->size-=fsize;
	     sign("freeing ...");
	     _free(me,got);
	  }
	  sign("true bloc header@%x:\n [%ac %x][%ac %x]\n",bloc,
		4,bloc,bloc->size,
		4,bloc+1,(bloc+1)->size);
	}
    }
    sign("now checking for post-freeing...\n");
    anykey();

    {
	bmHead* freeme;
	int freesize;

	sign("usefull bloc is [%x .. %x]\n",ret,ret+size-1);
	if ((dword)(ret+size)%16==0) freeme=(bmHead*)(ret+size);
	else freeme=_alnup(ret+size,16,16);
	freesize=((void*)bloc+bloc->size)-(void*)freeme;
	sign("freeme=[%x .. %x]...",freeme,(void*)freeme+freesize);
	if (freesize > 0) {
		sign("making header ...");
		freeme->magic.id=BLOC_MAGIC_TAG;
		freeme->size=freesize;
		bloc->size-=freesize;
		sign("freeing...");
		_free(me,freeme+1);
		sign("done\n");
	} else sign("nope\n");
    }
    sign("final bloc header@%x:\n [%ac %x][%ac %x]\n",bloc,
		4,bloc,bloc->size,
		4,bloc+1,(bloc+1)->size);
    anykey();
    return xleave(void*,ret);


  }
  else return _new(me,size);
#undef _alnup
}


// ==============================================================
//! free the _pos_ identified block.
// --------------------------------------------------------------
/*! Checks the block falls within the memory area controlled by
 * this memory object, that it's a valid block and that it doesn't
 * get out of the area
 *                                                               
 * Against the old ASSEMBLY version, we don't store the virtual
 * size in the LOST header anymore 
 *//*------------------------------------------------------------
    * ChangeLog: 7.5.1 - post-virtualization checks stronger.
 *///============================================================
void _free(bmObject *me,void *pos)
{

  lzZone *b=(lzZone*)(pos-8);
  void *hi;

  enter(DBMEM|DBALLOC,"blocman::free");

  sign("pre-checking: %x..%x in [%x..%x] ?...\n",
	b,(pos-8)+b->size, a2l(me->base),a2l(me->base)+me->size);
  if ((void*)b < a2l(me->base)
   || (void*)b >= (a2l(me->base)+me->size))
    sign("X error: zone not owned by this blocman: ignored\n");
  else {
    sign("retrieving the true bloc.\n");
    while (b->magic.id==HOST_MAGIC_TAG) {b=(lzZone*)(b->size); sign("<");}
    if (b->magic.id!=BLOC_MAGIC_TAG ||
	(hi=(pos-8)+b->size) > (a2l(me->base)+me->size)) {
      sign("X error: not a valid bloc. size may be corrupted: ignored\n");
      sign("id=%x hi=%x, limit=%x",
		b->magic.id,hi,(a2l(me->base)+me->size));
    } else {
      vaddr_t vl,vh;
      void* new;
      lock();
      vl=alnup(l2a(b)+8);
      vh=alndn(l2a(hi));
      sign("pre-virtualizing [%x .. %x]...",vl,vh);
      if (vl<vh) {
	pg_give(vl,(vh-vl)>>12,PG_FREE);
      }
      sign("ok\n");
      sign("free zone (%x#%x)... \n",b,b->size);
      new=lzAdd(me->lost,b,b->size);
      sign("ok\n");
      {
	vaddr_t 
	  pstart=alndn(l2a(b)),
	  pend=vh,
	  qstart=alndn(l2a(new)+8),
	  qend=alndn(l2a(new)+((lzZone *)new)->size);

	sign("post-virtualizing [%x .. %x]...",new,new+((lzZone *)new)->size);

	if (pstart!=qstart && pstart!=qend) {
	  sign("low(%x).",b);
	  pg_give(l2a(b),1,PG_FREE);
	}

	if (pend!=qend && pend!=qstart) {
	  sign("up(%x).",vh);
	  pg_give(vh,1,PG_FREE);
	}
      }
      unlock();
    }
  }
  leave();
}

/* ==============================================================
   <<blocman::size>>: query how much memory is available
   (will i keep this ??) - Not yet implemented.
   ==============================================================*/
void _size(bmObject *me,int *total,int *max)
{
  enter(DBMEM|DBALLOC,"blocman::size");
  leave();
}

#include "sysheap.c"

// paranoia checking function ...
int lzCheck(lzObject *me,dword size,dword* ret)
{
  if (!me->first.next) {
    logBackTrace(NULL);
    log(KLOG_ERROR,0,"requested size was %x, got %x\n"
    "LOST=[%x %x %x %x]",size,ret,ret[0],ret[1],ret[2],ret[3]);
    fatal("big bug in lost");
  }
}
