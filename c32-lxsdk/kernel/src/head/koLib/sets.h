/******************************************************************
 ** Definitions for abstract sets.                               **
 **--------------------------------------------------------------**
 ** Initial Release 25/8/00 (Pype)                               **
 ** Last Debug      -nope-                                       **
 ** Last Change 15.11.00(Pype) - support Virtual Sets.           **
 **             24.11.00(Pype) - adding "update" to vsets & xset **
 ******************************************************************/
#ifndef __SETS_H
#define __SETS_H
#define __COMPARE_H

#include <koLib/mempool.h>

//! compare function for items in a kolib::set.
/*! this function will return 0 if *key1 and *key2 are identical,
 *  any negative value means *key1<*key2 and any positive value
 *  means *key1>*key2.
 *  \sa setIntCompare, setWordCompare, setByteCompare, setStrCompare
 */
typedef int (set_compareFct)(void *key1, void *key2);

typedef struct set_object set_object;
#ifdef __SHARED_SETS__
#include <sys/mutex.h>
#endif

/*! declare set properties.
 */
typedef enum setFlags{
  SET_REFS=0,           //!< the set stores REFERENCES to objects
  SET_COPY=1,           //!< the set stores COPIES of objects
  SET_FIND_N_MAP=2,     //!< the set is able to map() after a find() call
  SET_SORTED=4,         //!< can't ensure MAP will return sorted datas
  SET_CALLER_ALLOC=8,   //!< the caller of ADD provides the node.
  SET_BACKWARD=16,      //!< you can use SET_SEEKEOF and SET_SEEKPREV
  SET_HASFLAGS=32,      //!< ability to store flags about each record.
  SET_XCTOR=64,         //!< support extended constructor function.
  SET_READONLY=128,     //!< map & find are the only methods implemented.
} setFlags;

#ifdef __OBSOLETE__
typedef union setKey{
  char *huge;
  char tiny[4];
  dword id;
} setKey;

typedef struct setBinding{
  setKey keys;
  void *item;
} setBinding;
#endif

//======================================================================
// "SET" class definition
//======================================================================


typedef struct set_object* (set_constructor)(int, int, set_compareFct*);
typedef void (set_destructor)(set_object*);

//! adds an item to a set.
/*! will return a SUCCESS if the object has been inserted in the set or
 *  FAIL if an object with the same key was already present. In some 
 *  subclasses, the key may be provided within the item, in which case,
 *  a NULL key is expected.
 */
typedef kStatus (set_addMethod)(set_object *me,void *item,void *key);

//! removes the item with a given key from the set.
typedef kStatus (set_delMethod)(set_object *me,void *key);
typedef void* (set_findMethod)(set_object *me,void *key);
typedef struct setcursor_object* (set_mapMethod)(set_object *me);



//----------------------------------------------------------------------
//! Array of classes defining an abstract set
/*! Each "flag" gives a hint about what kind of "set" is there and what
 *  are the properties of virtual methods
 *///-------------------------------------------------------------------
typedef struct set_class{
  int id;               /* class identifier */
  //  set_object* (*new)(int isize, int ksize,int (*cmp)(void *k1, void *k2));
  set_constructor *ctor;
  set_destructor *kill;
  //  void (*kill)(struct set_object *me);

  setFlags flag;        /* general infos about the sub-classes */
  set_addMethod *add;
  set_delMethod *del;
  set_findMethod *find;
  set_mapMethod *map;

} set_class;


//! sets the structure of the generic part of a sub-class
#define set_subclass(__x) \
  int id;                 \
  __x##_object* (*ctor)(int isize, int ksize,int (*cmp)(void *k1, void *k2)); \
  void (*kill)(struct __x##_object *me); \
  setFlags flag;   \
  kStatus (*add)(__x##_object *me,void *item,void *key); \
  kStatus (*del)(__x##_object *me,void *key); \
  void * (*find)(__x##_object *me,void *key); \
  struct __x##cursor_object*  (*map)(__x##_object *me)



//! initialize a setClass structure for a set
#define set_init(__id,__new,__dtor,__flag,__add,__del,__find,__map) \
{ __id,__new,__dtor,__flag,__add,__del,__find,__map\
}



//----------------------------------------------------------------------
//! The set Object
//----------------------------------------------------------------------
struct set_object{
  set_class *_class;      //!< pointer to the class
#ifdef __SHARED_SETS__
  kmutex mutex;         //!< it's a kernel-shared object ;)
#endif
  word itemsize;        //!< number of bytes in an item
  word keysize;         //!< number of bytes of a key
  set_compareFct *compare;
  struct setcursor_object *cursors; //!< cursors made for this set.
};

//! generic part of a sub-class instance
#ifdef __SHARED_SETS__
#define set_inherit(__x) \
  __x##_class *_class;    \
  kmutex mutex;         /* it's a kernel-shared object ;) */ \
  word itemsize;        /* number of bytes in an item */ \
  word keysize;         /* number of bytes of a key   */ \
  set_compareFct *compare; \
  __x##cursor_object *cursors
#else
#define set_inherit(__x) \
  __x##_class *_class;    \
  word itemsize;        /* number of bytes in an item */ \
  word keysize;         /* number of bytes of a key   */ \
  set_compareFct *compare; \
  __x##cursor_object *cursors
#endif

#ifdef __SHARED_SETS__
#define setEmptySet(__class,__isize,__ksize,__cmp) \
{ __class, {0,0,0} , __isize, __ksize, \
    (set_compareFct*)__cmp, NULL\
}
#else
#define setEmptySet(__class,__isize,__ksize,__cmp) \
{ __class, __isize, __ksize, \
    (set_compareFct*)__cmp, NULL\
}
#endif

#ifdef __VIRTUAL_SETS__

#define xset_object set_object
#define xsetcursor_object setcursor_object
typedef struct xset_object* (xset_constructor)(int, int, set_compareFct*, void*);
typedef kStatus (xset_addMethod)(xset_object *me,void *item);
typedef kStatus (xset_delMethod)(xset_object *me,void *key);
typedef kStatus (xset_findMethod)(xset_object *me,void *key,void* target);
typedef struct setcursor_object* (xset_mapMethod)(set_object *me);
typedef kStatus (xset_updateMethod)(xset_object *me,void *item);

//===========================================================================
//! xset defines an extension of set
/*! This extension defines a second NEW that can receive a misc. structure
 *  giving parameters for initialisation (called XTOR)
 *///========================================================================
typedef struct xset_class{
  int id;               /* class identifier */
  set_object* (*ctor)(int isize, int ksize,int (*cmp)(void *k1, void *k2));
  void (*kill)(struct set_object *me);
  
  setFlags flag;        /* general infos about the sub-classes */
  
  xset_addMethod *add;
  xset_delMethod *del;
  xset_findMethod *find;
  xset_mapMethod *map;

  xset_object* (*xnew)(int isize, int ksize, int (*cmp)(void *k1, void *k2),
			void *init);
  xset_updateMethod *update;

} xset_class;

#define xset_inherit(x) set_inherit(x)

#define xset_subclass(__x) \
  int id; \
  __x##_object* (*ctor)(int isize, int ksize,int (*cmp)(void *k1, void *k2));\
  void (*kill)(__x##_object *me);\
  setFlags flag; \
  xset_addMethod *add;\
  xset_delMethod *del;\
  xset_findMethod *find;\
  struct __x##cursor_object *(*map)(struct __x##_object*);\
  __x##_object* (*xnew)(int isize, int ksize, int (*cmp)(void *k1, void* k2), void *init);\
  xset_updateMethod *update

#define xset_init(__id,__new,__kill,__flag,__add,__del,__find,__map,__xtor,__update) \
{ __id,__new,__kill,__flag,\
  (xset_addMethod*)__add,\
  (xset_delMethod*)__del,\
  (xset_findMethod*)__find,\
  __map,\
  __xtor,\
  (xset_updateMethod*) __update\
}

//===========================================================================
//! class for a VIRTUAL set
//===========================================================================
typedef struct vset_class {
  xset_class *_class;     //!< current effective class
  void *initparams;      //!< initialisation parameters
  dword maxitems;        //!< maximum items holdable by this class
  struct vset_class *next; //!< class for a higher-sized set
} vset_class;

typedef struct vset_object {
  xset_class *active;    //!< current class
  xset_object *set;      //!< current set
  dword items;           //!< current amount of items
  vset_class *vclass;    //!< the virtual class
  int (*nextsize)(int currsize); //!< computes the "size-up"
} vset_object;


void vset_addClass(vset_class **vclass, vset_class *it);
vset_object *vsetNew(vset_class *vclass,dword minsize,
		      int (*nextsize)(int currsize),
		      int isize, int ksize, int (*cmp)(void *k1, void* k2));
void vsetKill(vset_object *me);
void vsetConvert(vset_object *me);
void vsetInit(vset_object *me, vset_class *vclass,dword minsize, 
	      int (*nextsize)(int currsize),
	      int isize, int ksize, int (*cmp)(void *k1, void* k2));

static __inline__ 
kStatus vsetAdd(vset_object *vs,void *rec)
{
  kStatus s;
  
  if ( (s=vs->active->add(vs->set,rec)) )
    vs->items++;
  if (vs->items > vs->vclass->maxitems)
    vsetConvert(vs);
  return s;
}

static __inline__
kStatus vsetDel(vset_object *vs,void *key)
{
  kStatus s;
  if ( (s=vs->active->del(vs->set,key)) ) vs->items--;
  return s;
}

static __inline__
kStatus vsetFind(vset_object *vs, void* key, void* target)
{
  return vs->active->find(vs->set,key,target);
}

static __inline__
kStatus vsetUpdate(vset_object *vs, void* item)
{
  return vs->active->update(vs->set,item);
}

static __inline__
struct xsetcursor_object *vsetMap(vset_object *vs)
{
  return vs->active->map(vs->set);
}

static __inline__
void vsetUninit(vset_object *me)
{
  me->active->kill(me->set);
}
#endif

//! compare small integer keys.
/*! you must configure your object as { avlNode x; word key; ... }
 *  keysize will be sizeof(word) or sizeof(short).
 */
set_compareFct setWordCompare;

//! compare integer keys.
/*! you must configure your object as { avlNode x; int key; ... }
 *  keysize will be sizeof(dword) or sizeof(int).
 */
set_compareFct setIntCompare;

//! compare alphanumeric keys.
/*! you must configure your object as { avlNode x; char* key; ... }
 *  keysize will be sizeof(char*). No key may be NULL.
 */
set_compareFct setStrCompare;

//! compare smaller integer keys.
/*! you must configure your object as { avlNode x; byte key; ... }
 *  keysize will be sizeof(byte) or sizeof(char).
 */
set_compareFct setByteCompare;


#endif
