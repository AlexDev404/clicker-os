/********************************************************
 ** initial release: pype@28.10.03 -                   **
 **  re-thinking the memory infrastructure.            **
 **  see kernel/src/kernel/mem/moclass.nfo for details **
 ********************************************************/
#ifndef __MOCLASS_H
#define __MOCLASS_H
// for fooling exports.h
#define __MOROOT_H
#include <sys/global.h>
#include <mem/momsg.h>
#include <koLib/bitfield.h>


typedef enum moClassMode {
  MOCLASS_SINGLETON,  //!< no cloning of any kind. single class structure system wide
  /*!< singleton classes are usually used by system memory class such as
   *   the microkernel area or the page directory that have only one object 
   *   structure for the whole system and therefore require no per-process
   *   class-wide storage. Note that any other class that have the same 
   *   requirement may wear the SINGLETON mode aswell...
   *
   *   There is only one class structure and one object structure per
   *   MOCLASS_SINGLETON. Every process shares the same one.
   */
  MOCLASS_STATIC,     //!< the moClass is system-wide and needs no cloning.
  MOCLASS_KREFERENCE, //!< the moClass is a system-wide reference
  MOCLASS_EREFERENCE, //!< the moClass is a environment-wide reference
  MOCLASS_KCLONED,    //!< the moClass has been cloned from a kref
  MOCLASS_ECLONED,    //!< the moClass has been cloned from a eref
  MOCLASS_LOCAL,      //!< the moClass is local to this process
  MOCLASS_POOL,       //!< this is not an object class but rather a memory pool
  /*!< the pgAreas subsystem treat MOCLASS_POOL instance in a different
   *   way: it will store any area bound to an instance of MOCLASS_POOL
   *   classes as an area free for allocation.
   */
} moClassMode;


typedef struct moObject moObject;
typedef struct moClass moClass;

//! constructor
/*! call this method with the appropriated [params] to create new objects.
 *  the framework suggest the real structure of your params get called
 *  <class>Init.
 *  
 *  the transmitted moClass should be the one that will be available for
 *  the object (for instance, do not use KREFERENCE if KCLONED should be
 *  used instead).
 */
typedef moObject* (moCreate)(moClass* _class, void *params);    

//! destructor
/*! destroys one object. resources should be returned to the system, etc.
 */
typedef kStatus (moDestroy)(moClass *_class, moObject *it);     

//! error/command/queries messages handler
/*! see momsg.h for details.
 */
typedef kStatus (moHandler)(moClass *_class, moObject *it,moMessage msg);


//! describes which messages are supported by a handler.
/*! 1. if max==-1, any message is accepted
 *  2. any message >max is rejected.
 *  3. for other message, the message is accepted if its bit is true.
 *
 *  no 'bits' are required when max==-1.
 */
struct moImplemented {
  dword* bits;
  int max;
};

#define MOCLASS_UNPACKED_MAGIC 0x4b434150UL
#define MOCLASS_ALL (struct moImplemented){NULL,-1}
#define MOCLASS_NONE (struct moImplemented){NULL,0}
#define MOCLASS_UNPACKED(x...) (struct moImplemented){bits:(dword*)((dword[]){x ,0}), max:MOCLASS_UNPACKED_MAGIC}

//--------------------------------------------------------------------
//! a memory class, defining how events should be handled, etc.
/*! there will be one instance of the 'memory class' structure
 *  for each running process that uses the class, plus a 'reference'
 *  instance (registered either at kds://system.moclass or 
 *  kds://environment.moclass
 *
 *  as there's no longer a 'resolve class UID' at faults events,
 *  i see no need to keep the UID-sorted AVL rather than a kds set.
 *  
 *  as the area owners are now memory objects, we no longer need a 
 *  'set of every created instance' for a memory class.
 *///-----------------------------------------------------------------
struct moClass {
  char *pname; //!< the class' name.
  short size;  //!< the length of the moClass descriptor (0 =>sizeof(moClass))
  /*!< this is useful when the class needs to be cloned to offer per-process
   *   class-scoped variables (e.g. some EREFERENCE or KREFERENCE classes)
   */
  short ipsize;//!< the length of the initial parameters block.
  /*!< this is useful when a native loader wants to get the parameter
   *   block from a 'program' file and pass it to the constructor.
   *   classes that allow no instance construction (e.g. singletons)
   *   need no ipsize.
   */
  enum moClassMode mode; //!< gives info on how to clone the class.
  struct moClass *super; //!< the superclass.
  /*!< the role of the super class is to facilitate the reuse of 
   *   message behaviours. when an action is tagged as 'delegate'
   *   in the 'implemented' bitarray, the superclass is inspected.
   */

  moHandler *handler;
  moCreate *create;
  moDestroy *destroy;

  union {
    struct moImplemented all[3]; // (MOMSG_xxx >> 30) -1
    struct {
      struct moImplemented cmd;
      struct moImplemented qry;
      struct moImplemented err;
    } each;
  } implements;
};

typedef struct moSingletonClass {
  struct moClass _;
  struct moObject *obj;
} moSingletonClass;


#define MOCLASS_ERRORS (MOMSG_ERROR >> 30) - 1 
#define MOCLASS_QUERIES (MOMSG_QUERY >> 30) - 1
#define MOCLASS_COMMANDS (MOMSG_COMMAND >> 30) -1

//--------------------------------------------------------------------
//! structure of a memory object. 
/*! each memory object has a list of virtual regions associated
 *  with it which can be obtained through listing the address space's
 *  tree and filtering on the object's address as owner.
 *  for the sake of Simplicity, we'll also store a koList of those
 *  regions at the object.
 *
 *  An external program that want to list regions of a moObject should
 *  use the MOQRY(VMAP) message to get a cursor on it.
 *///-----------------------------------------------------------------
struct moObject {
  struct moClass *_class; //!< this is the class pointer
};

moClass * moFindSystemClass(char *name);
kStatus moRegisterClass(moClass *me);
kStatus moSend(moObject *obj, moMessage msg);
kStatus moClassSend(moClass *cls, moMessage msg);
moClass *moFindClass(char *name);
moClass *moCloneClassDescriptor(moClass *mc);
kStatus moPackVtable(moClass *mc);
moObject *moLookup(char *name);

extern moObject moInvalidObject;
extern moClass moRootClass, moDefaultClass;
extern moSingletonClass moSystemClass;

#define moWhichClass(obj) obj->_class

#endif
