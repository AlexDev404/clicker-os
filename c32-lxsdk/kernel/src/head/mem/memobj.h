/**** memobj.h **************************************************
 ** Description of structures representing memory objects      **
 **------------------------------------------------------------**
 ** moClass:    memory object class                            **
 ** moObject:   memory object itself                           **
 ** moAlias:    mapping of a memory object by a segment        **
 **------------------------------------------------------------**
 ** initial release : pype (from 1998 ASM)                     **
 ** last change : pype - 10.10.00 : corrected alias/mo structs.**
 **   pype - 17.10.00 : moMessage support          	       **
 **   pype - 27.04.01 : zero/copy delegation.      	       **
 **   pype - 09.05.01 : syslocks for manipulating objects sets **
 **   pype - 22.09.01 : adding a "initsize" field              **
 **   pype - 01.04.02 : adding the CLASSIMPORT handling caps.  **
 ***************************************************************/


#ifndef __MEMOBJ_H
#define __MEMOBJ_H

#include <sys/global.h>
#include <sys/mutex.h>
#include <koLib/sets.h>
#include <koLib/setavl.h>
#include <mem/momsg.h>

#error "obsolete API 'memobj.h' please use 'moclass.h' instead"

typedef enum moClassFlags{
  MO_NORMAL=0,   //!< ordinary object
  MO_HOSTED=1,	 //!< uses memory allocated in another memory object
  /*!< 'cellman' is MO_HOSTED. the 'MO_HOSTED doesn't manage a precise 
   *   area and doesn't need a lookup methods.
   *  -- clones of MO_HOSTED classes are not registered, wich sounds
   *     weird to me.
   */
  MO_KERNEL=2,   //!< object belonging to the system
  /*!< only used by the 'directory' memory class to set USER|WRITABLE
   *   attributes on auto-allocated tables. 
   */
  MO_TYPEMASK=3,

  MO_DELEGATE_ZERO=0, //!< zero pages handling delegated to PAGER
  MO_HANDLE_ZERO=4,   //!< has its own zero page handler

  MO_DELEGATE_COPY=0, //!< delegates "copy on write" to pager (default).
  MO_HANDLE_COPY=8,   //!< implements its own COPY ON WRITE handler
  MO_CLONE_MASK=48,  //!< bits defining address space cloning reaction:
  MO_CLONE_CUSTOM=0, //!< uses memory class handler for cloning (default)
  MO_CLONE_SHARE=16, //!< share pages if cloning
  MO_CLONE_COPY=32,  //!< use "copy on write" if cloning
  MO_CLONE_NEVER=48,  //!< do not reuse the pages in clone address space

  MO_HANDLE_TERMINATE=64,  //!< we handle (or discard) terminate messages
  /*!< all memory classes that map the same physical pages among many
   *   address spaces *MUST* handle TERMINATE methods or some process might
   *   see their page disappear without known reasons ...
   */
  MO_DELEGATE_TERMINATE=0, //!< we let the kernel perform class termination
  /*!< the default processing is to destroy the objects tree (if any),
   * killing every object, then releasing every page frames used by this
   * class and finally killing the class descriptor
   */

  MO_HANDLE_CLASS_IMPORT=128, //!< hook class import procedure.
  /*!< used by moClasses that doesn't support
   * to have a 'regular' class import (for instance, those that control
   * KMEM_USER providing ...). When this is set, moCloneClassDescriptor()
   * just returns the root class and expects the MOCMD_CLONE to perform
   * both descriptor and page table cloning.
   */
  MO_DELEGATE_CLASS_CLONING=0,
} moClassFlags;

//! Describes references to a Memory Object
/*!
  Each reference is identified by a selector in a descriptor table
 */
typedef struct moAlias {
  word selector;         //!< reference selector
  word table;            //!< table selector (0 = GDT) 
  struct moAlias *next;
} moAlias;

//! Memroy object structure
typedef struct moObject {
  avlNode ptrs;      //!< used for browsing objects of a common class
  void *base;               //!< absolute address: start of controlled memory
  dword size;               //!< size of controlled memory
  void *controller;         //!< controller structure
  moAlias *alist;           //!< references to the object
} moObject;

//! structure of a key identifying a memory object within its class
/*! that kind of key prevents overlapping of two memory objects of
 *  the same class
 */
typedef struct moKey {
  void *base;
  dword size;
} moKey;

typedef struct moClass moClass;

//======================================================================
// Prototypes for generic methods
/*! remarque: a given class' code might be shared by many address spaces
 *  In each of them, it might have a different set of objects, so we
 *  need a different moClass structure in each process
 *///=================================================================


//! constructor
typedef moObject* (moNew)(moClass* _class, void *params);    
//! destructor
typedef kStatus (moKill)(moClass *_class, moObject *it);     
//! retrieve an object covering a given address
typedef kStatus (moFind)(moClass *_class, void *addr, moObject **res);   
//! error/system messages handler
typedef kStatus (moHandler)(moClass *_class, moObject *it,moMessage msg);

//! main structure of a Memory Object Class Descriptor
struct moClass {
  avlNode ptrs;         //!< pointers for treenode
  kid32 id;             //!< class identifier (key)
  version ver;          //!< class version infos
  moClassFlags flags;           //!< describing class abilities
  
  moNew *new;           //!< constructor 
  moKill *kill;         //!< destructor
  moFind *find;         //!< find object
  moHandler *handler;   //!< messages handler 

  kMutex lock;
  avlTree objects;      //!< objects we've built
  int ipsize; //!< size of parameters block for object constructor.
  int refcounts; //!< references counter.
  /*!< this keeps a track of how many page tables are currently referencing
   *   this memory class - useful to know when the descriptor should be
   *   deleted...
   *   Components like the PageClusterManager should increment/decrement
   *   this count to reflect the current situation.
   */
  void *vtable;         //!< specific methods & class variables.
};

#ifndef __MODULE__
#ifndef __MEMOBJ_C
int moCompare(void *key1, void* key2);
void moSetKey(void *dst, void *key);
moClass* moCloneClassDescriptor(moClass *mc);
#endif
#else
#ifndef __MODULE_HELPER__
extern int (*moCompare)(void *key1, void* key2);
extern void (*moSetKey)(void *dst, void *key);
#endif
#endif

//----------------------------------------------------------------------------
//! class Descriptor 
/*! just a macro for making instances of moClass easier.   use 
 * "moClass XXX=moClassDescr(xxx,version(0.1),xNew,xKill,xFind,xhnd,xvtbl)"
 *  or something like that.
 *///-------------------------------------------------------------------------
#define moClassDescr(__pname,__version,__flags,__new,__kill,__find,__handler,__ipsize,__vtable)\
{                                     \
  ptrs:{NULL,NULL},__pname,__version,__flags,    \
  __new,__kill,__find,__handler,      \
  objects:setEmptySet(&setAvlClass,sizeof(moObject),2*sizeof(dword),moCompare),\
  ipsize:__ipsize, vtable:__vtable                            \
}


static inline kStatus moAddObject(moClass *_class,moObject *object)
{
  kStatus ok;
  kSysLock(&(_class->lock));
  ok=avlAdd(&(_class->objects),object,NULL);
  kSysUnlock(&(_class->lock));
  return ok;
}

static inline moObject* moDelObject(moClass *_class,moObject *me)
{
  moKey *k=(moKey*)&(me->base);
  moObject *ret;
  kSysLock(&(_class->lock));
  ret=(moObject *)avlDel(&(_class->objects),k);
  kSysUnlock(&(_class->lock));
  return ret;
}

static inline moObject *moFindObject(moClass *_class, moKey *key)
{
  moObject *m;
  kSysLock(&(_class->lock));
  m=(moObject*)avlFind(&(_class->objects),key);
  kSysUnlock(&(_class->lock));
  return m;
}

#ifndef __MODULE__
kStatus moRegisterClass(moClass *me);
moClass *moFindClass(int id);
#else
#ifndef __MODULE_HELPER__
kStatus (*moRegisterClass)(moClass *me);
moClass *(*moFindClass)(int id);
#endif
#endif

#endif /* memobj.h */
