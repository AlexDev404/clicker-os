/* -- slang -- */
/**** krefs.h *******************************************
 ** Status:    koLib class -- generic                  **
 ** Name:      kRefTable                               **
 **----------------------------------------------------**
 ** But:  being able to validate some address          **
 **       we assume adding/removing address is less    **
 **       frequent regarding to checks.                **
 **----------------------------------------------------**
 ** Last change : 18.3.1 : logsystem support           **
 ********************************************************/
#define __NO_DEBUG__

#include <sys/global.h>
#include <sys/krefs.h>
#include <slang.h>
#include <sys/error.h>

//------------------------------------------------------
//! Changes address table
/*! WARNING: if NewSize is below the curent entries 
 *  amount, then some entries will get lost ...
 *///---------------------------------------------------
static kStatus krtRealloc(kRefTable *me,int newsize)
{
  int **tbl=(int**)kalloc(KRT_MEMFLAGS,newsize*sizeof(int));
  int i;
  enter(DBMEM|DBMISC,"kRefTable::realloc");
  if (!tbl) errlog(KLOG_ERROR,KERR_NOMEM,"cannot reallocate reftable");
  sign("copying: from %x to %x, %i words ...\n",me->data,tbl,
       (me->nb<newsize)?me->nb:newsize);
#ifndef __PARANOIA__
  memcpy(&(tbl[0]),&(me->data[0]),
	 ((me->nb<newsize)?me->nb*sizeof(int):newsize*sizeof(int)));
#else
  for (i=0;i<((me->nb<newsize)?me->nb:newsize);i++) {
    tbl[i]=me->data[i];sign(".%i\n",i);
  }
#endif
  sign("freeing ...");
  kfree(me->data);
  sign("updating...");
  me->data=tbl;
  me->free=newsize - me->nb;
  leave();
  return SUCCESS;
}


symbols
group("koLib.misc")
group("kRefTable")

//-----------------------------------------------------
//! Initialisation 
/*! WARNING: memory allocation for kREfTable structure
 *  is done by the caller
 *///--------------------------------------------------
export("CTOR")
kStatus krt_new(kRefTable *me)
{
  enter(DBMEM|DBMISC,"kRefTable::kRefTable");
  sign("initializing krt @%x\n",me);
  me->nb=0;
  me->free=KRT_INITSIZE;
  sign("allocating initial size\n");
  if (!(me->data=kalloc(KRT_MEMFLAGS,KRT_INITSIZE*sizeof(int))))
    errlog(KLOG_ERROR,KERR_NOMEM,"can't allocate memory for reftable!");
  leave();
  return SUCCESS;
}

//-----------------------------------------------------
//! uninitialiser (push the table back)
//-----------------------------------------------------
export("DTOR")
void krt_kill(kRefTable *me)
{
  enter(DBMEM|DBMISC,"kRefTable::~kRefTable");
  kfree(me->data);
  leave();
}


//------------------------------------------------------
//! registers a new entry
/*! If table size is not big enough ... well ...
 *  we just size it up :)
 *///---------------------------------------------------
export("register")
int krtRegister(kRefTable *me,int *addr)
{
  int n;
  enter(DBMEM|DBMISC,"kRefTable::register");
  if(!me->free) {
    if (!krtRealloc(me,me->nb*2))
      error("unrecoverable memory error");
  }
  sign("getting slot");
  me->free--;
  me->data[n=me->nb++]=addr;
  sign("got %x.\n",n);
  return intleave(n);
}

//------------------------------------------------------
//! removes an entry
/*! WARNING: removing an entry might lead changes to 
 *  index attribution of other entries...
 *///---------------------------------------------------
export("unregister")
void krtUnregister(kRefTable *me,int *addr)
{
  int n,o;
  enter(DBMEM|DBMISC,"kRefTable::unregister");
  sign("checking address %x...",addr);
  if (krtCheck(me,addr)) {
    sign("ok\n");
    n=*addr;
    sign("using slot %i instead of slot %i\n",n,me->nb);
    me->data[n]=me->data[me->nb-1];
    *(me->data[n])=n;
    sign("updating...");
    me->free++;
    me->nb--;
    sign("%i slots used on %i",me->nb,me->nb+me->free);
    if((me->nb > KRT_MINSIZE) && (me->nb < (me->free>>1))) {
      sign("resizing table\n");
      krtRealloc(me,me->free);
    }    
  }
  leave();
}

end // group kRefTable
end // group koLib.misc
end // symbols




