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
@plugin "symbols.pl"
symbols "kernel";

#include <sys/global.h>
#include <koLib/krefs.h>
#include <sys/error.h>

//------------------------------------------------------
//! Changes address table
/*! WARNING: if NewSize is below the curent entries 
 *  amount, then some entries will get lost ...
 *///---------------------------------------------------
static kStatus krtRealloc(kRefTable *me,unsigned newsize)
{
  unsigned **tbl=(unsigned**)kalloc(KRT_MEMFLAGS,newsize*sizeof(unsigned));

  enter(DBMEM|DBMISC,"kRefTable::realloc");
  if (!tbl) errlog(KLOG_ERROR,KERR_NOMEM,"cannot reallocate reftable");
  sign("copying: from %x to %x, %i words ...\n",me->data,tbl,
       (me->nb<newsize)?me->nb:newsize);
#ifndef __PARANOIA__
  memcpy(&(tbl[0]),&(me->data[0]),
	 ((me->nb<newsize)?me->nb*sizeof(unsigned):newsize*sizeof(unsigned)));
#else
  {
    unsigned i;
    for (i=0;i<((me->nb<newsize)?me->nb:newsize);i++) {
      tbl[i]=me->data[i];sign(".%i\n",i);
    }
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


group "koLib.misc.kRefTable" {

  //-----------------------------------------------------
  //! Initialisation 
  /*! WARNING: memory allocation for kREfTable structure
   *  is done by the caller
   *///--------------------------------------------------
  kStatus export("NEW") krtNew(kRefTable *me)
    {
      enter(DBMEM|DBMISC,"kRefTable::kRefTable");
      sign("initializing krt @%x\n",me);
      me->nb=0;
      me->free=KRT_INITSIZE;
      me->flags=0;
      sign("allocating initial size\n");
      if (!(me->data=kalloc(KRT_MEMFLAGS,KRT_INITSIZE*sizeof(unsigned))))
	errlog(KLOG_ERROR,KERR_NOMEM,"can't allocate memory for reftable!");
      leave();
      return SUCCESS;
    }
  
  //-----------------------------------------------------
  //! uninitialiser (push the table back)
  //-----------------------------------------------------
  void export("KILL") krtKill(kRefTable *me)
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
  unsigned export("register") krtRegister(kRefTable *me,unsigned *addr)
    {
      unsigned n;
      enter(DBMEM|DBMISC,"kRefTable::register");
      if (me->flags&KRT_FROZEN) 
	errlog(KLOG_SEVERE,KERR_DENIED, "cannot operate on frozen krt@%x",me);
      if(!me->free) {
	if ((me->flags&KRT_NORESIZE) || !krtRealloc(me,me->nb*2))
	  errlog(KLOG_SEVERE,0,"krt: unrecoverable memory error");
      }
      sign("getting slot");
      me->free--;
      me->data[n=me->nb++]=addr;
      sign("got %x.\n",n);
      return intleave(n);
    }
  
  //! changes one entry.
  /*! the previous entry is no longer authentified. 
   *  if applied to a number above NB, the slots between
   *  NB and N are lost for krtRegister.
   */
  kStatus export("replace") krtReplace(kRefTable *me, unsigned *addr, unsigned n)
    {
      enter(DBMEM|DBMISC,"kRefTable::replace");
      if (addr && *addr!=n) 
	errsign(KERR_PARAM,"krt: id mismatch");
      sign("replacing entry %i:\n",n);
      if (me->nb+me->free <= n && !krtRealloc(me,n+me->free))
	errlog(KLOG_SEVERE,0,"krt: unrecoverable memory error");
      
      /**
       *  |0    |nb   |n   |MAX
       *  [#####|_____|____]
       *        <----------> free = MAX-nb
       *
       *  |0          |n|nb  |MAX
       *  [###########|#|____]
       *                <----> free = MAX - (n+1)
       *
       *  => free := free - (n+1 - nb)
       *  => nb := n+1
       */
      if (me->nb <= n) {
	sign("(%i+%i)->",me->nb,me->free);
	me->free-=(n+1-me->nb);
	me->nb=n+1;
	sign("(%i+%i)\n",me->nb,me->free);
      }
      me->data[n]=addr;
      return intleave(SUCCESS);
    }
  
  //-------------------------------------------------------------
  //! removes an entry
  /*! WARNING: removing an entry might lead changes to 
   *  index attribution of other entries...
   *  If this isn't desired, use krtReplace(tbl,NULL,id) instead.
   *///----------------------------------------------------------
  kStatus export("unregister") krtUnregister(kRefTable *me,unsigned *addr)
    {
      unsigned n;
      enter(DBMEM|DBMISC,"kRefTable::unregister");
      sign("checking address %x...",addr);
      if (me->flags&KRT_FROZEN) 
	errlog(KLOG_SEVERE,KERR_DENIED, "cannot operate on frozen krt@%x",me);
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
	if(!(me->flags&KRT_NORESIZE) && 
	   (me->nb > KRT_MINSIZE) && (me->nb < (me->free>>1))) {
	  sign("resizing table\n");
	  krtRealloc(me,me->free);
	}    
      }
      return intleave(SUCCESS);
    }
}



