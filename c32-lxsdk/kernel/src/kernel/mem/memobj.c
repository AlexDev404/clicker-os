/* -- was using slang -- */
#define __MEMOBJ_C
/********************************************************
**      memory objects support                         **
**-----------------------------------------------------**
** Last Change : pype - 4.4.1 : register/find classes  **
**  pype - 1.4.2 : collect early-registered classes    **
** Last Debug  :                                       **
**  pype - 1.4.2 : corrected filter for system.moclass.**
*********************************************************/

#error "obsolete code -- please remove"

#include <sys/global.h>
#include <koLib/setavl.h>
#include <koLib/cursor.h>
#include <mem/memobj.h>
#include <mem/paging.h>
#include <sys/error.h>
#include <einstein.h>
#include <slang.h>


set_class voidClass;

kdsNamer *moCommonClasses=NULL;

int moClassCompare(void *id1, void *id2)
{
  enter(DBMEM,"mo::ClassCompare");
  sign("keys: %x vs %x\n",*(int*)id1,*(int*)id2);
  return intleave((*(int*)id2)-(*(int*)id1));
}

void moSetKey(void *dst, void *key)
{
  enter(DBMEM,"mo::SetKey");
  log(KLOG_SEVERE,0,"attempt to use a non-implemented function\n");
}

extern struct moClass bmClass;
extern struct moClass cmClass;

//! creates the framework for memory objects
/*! the set of available memory classes for the current space is 
 *  built and bmClass and cmClass are registered in it.
 */
/**** obsolete modinit_h ****/
kStatus moInit()
{
  pgSpace *space=pgCurrSpace();
  kStatus ok;
  enter(DBINIT,"mo::init");
  sign("creating memobj classes tree...");
  anykey();
  if (!(space->moClasses=avlNew(sizeof(moClass),sizeof(int),moClassCompare)))
    errlog(KLOG_ERROR,0,"Cannot create memory classes tree!");
  sign("registering kernel classes...");
  ok=moRegisterClass(&bmClass) && moRegisterClass(&cmClass);
  return intleave(ok);
}


//! get the root copy of a memory class from it's symbolic id.
/*! unlike what happens with moFindClass, no cloning operation
 *  is performed.
 */
moClass * moFindSystemClass(int id)
{
  char name[5];
  moClass* ref;
  memcpy(name,&id,4);
  name[4]=0;

  enter(DBMEM|DBMISC,"moclass::system lookup");

  sign("looking up %s in system.moclass.*...",name);
  anykey();
  ref=kdsLookup(moCommonClasses,name,NULL).ptr;
  sign("%x\n",ref);
  return xleave(moClass*,ref);
}

symbols group("ksyms.mo")
     /*! \addtogroup einstein @{ */
export("Compare")
//! comparison function to retreive objects from a same class.
/*! This function must allow to retreive an object wich covers
 *  a given address from the base address and the size of the
 *  objects
 */
int moCompare(moKey *key1, moKey *key2)
{
  enter(DBMEM,"mo::Compare");
  sign("k1=[%x .. %x], k2=[%x .. %x]",key1->base,key1->base+key1->size,
	key2->base,key2->base+key2->size-1);
  if (key1->base > key2->base+key2->size-1) return intleave(1);
  if (key2->base > key1->base+key1->size-1) return intleave(-1);
  return intleave(0);
}

export("RegisterClass")
//! register a memory class.
/*! stores the class structure in the current process' classes tree.
 *  If the common class namer has been enabled and this class is
 *  located in microkernel common area, we also register the class
 *  structure in "system.moclass.*"
 */
kStatus moRegisterClass(moClass *me)
{
  char name[5];
  enter(DBMEM|DBMISC,"moclass::register");
  if (moCommonClasses && (((dword)l2a(me)) < 0x400000)) {
     memcpy(name,&(me->id),4);
     name[4]=0;
     kdsRegister(moCommonClasses,
		 kdsIntern(moCommonClasses->dom,name),
		 KOBJ(me));
  }
  return intleave(avlAdd(pgCurrSpace()->moClasses,me,NULL));
}

export("CloneClass")
//! the regular class descriptor cloning.
/*! in addition to allocate memory and copying datas, this function
 *  also clears the neighbourghood pointers so that you can safely
 *  add the clone in a new class tree.
 *  It might be interresting to also empty the objects tree.
 */
moClass* moCloneClassDescriptor(moClass *mc)
{
  moClass *new_mc;
  enter(DBMEM|DBMISC,"moclass::clone");
  if (mc->flags&MO_HANDLE_CLASS_IMPORT) {
    new_mc=mc;
  } else {
    sign("cloning memory class descriptor %x",mc);
    anykey();
    if (new_mc=(moClass*)kalloc(KMEM_USER,sizeof(moClass))) {
      *new_mc=*mc;
      new_mc->ptrs=(struct avlNode){up:NULL};
      if ((mc->flags&MO_TYPEMASK) != MO_HOSTED) {
	sign("registering the clone\n");
	anykey();
	moRegisterClass(new_mc);
      }
      new_mc->objects=(avlTree)
	setEmptySet(&setAvlClass,sizeof(moObject),2*sizeof(dword),moCompare);
    }
  }
  return xleave(moClass*,new_mc);
}


export("FindClass")
//! get a memory class from it's symbolic identifier
/*! The ID is first searched within the local classes tree of the
 *  current address space. If this operation fails, the class is
 *  then IMPORTED from the set of root classes (system.moclass.*)
 *  and a CLONE of the root class is returned.
 */
moClass *moFindClass(int id)
{
  moClass *mc=NULL;
  enter(DBMEM|DBMISC,"moclass::lookup");
  if (pgCurrSpace()->moClasses)
    mc=(moClass*) avlFind(pgCurrSpace()->moClasses,&id);
  if (!mc) {
    moClass* ref=moFindSystemClass(id);
    if (ref) {
      sign("importing memory class %s into address space %x",
	   ref->id.name,pgCurrSpace());
      sign("cloning class descriptor...\n");
      anykey();
      mc=moCloneClassDescriptor(ref);
      if (mc->handler) mc->handler(mc,NULL,MOCMD(IMPORT,NULL));
      anykey();
    } else {
      log(KLOG_ERROR,KERR_NOENT,"sorry, cannot import memory class %s",ref->id.name);
    }
  }
  return xleave(moClass*,mc);
}


end
end

/*! @} */

//-------------------------------------------------------------
//! Builds a new (empty) set of memory classes
/*! This is used when creating a clean/server address space. 
 *  The new set is attached to the current address space'set.
 *  Note that it will require KMEM_USER memory to work.
 *///----------------------------------------------------------
moCreateClassTree()
{
  avlTree *t;
  pgSpace *s=pgCurrSpace();
  enter(DBMEM,"memobj::classtree");
  sign("creating a new memory classes tree ...\n");
  t=avlNew(sizeof(moClass),sizeof(int),moClassCompare);
  if (!t)
    errlog(KLOG_ERROR,0,"newspace : Cannot create memory classes tree");
  s->moClasses=t;
  log(KLOG_LOG,0,"new space %x got classes tree %x",s,s->moClasses);
}

/**** obsolete modinit_h ****/
kStatus moKdsSetInit()
{
  avlCursor *cur=avlMap(pgCurrSpace()->moClasses);
  moClass* mc=NULL;
  moCommonClasses=(kdsNamer*)
	kdsRegister(_kds("system").set,"moclass",KSET(NULL));
  for (mc=cur->_class->move(cur,SET_SEEKBOF);mc;
       mc=cur->_class->move(cur,SET_SEEKNEXT)) {
	log(KLOG_LOG,0,"processing pending add of %s",mc->id.name);
	moRegisterClass(mc);
  }
  cur->_class->kill(cur);

  return(moCommonClasses!=NULL);
}

/**** obsolete modinit ****
      {"Memory Objects Classes",INIT_STAGE2|INIT_USES,moInit},
      {"Memory Classes Namer",INIT_STAGE3|INIT_MEM,moKdsSetInit},
******************/
