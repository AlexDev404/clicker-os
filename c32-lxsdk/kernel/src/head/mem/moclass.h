/**********************************************
 ** initial release: pype@28.10.03 -         **
 **  re-thinking the memory infrastructure.  **
 **********************************************/
#ifndef __MEM_MOCLASS_H
#define __MEM_MOCLASS_H
#include <sys/global.h>
#include <mem/momsg.h>
#include <koLib/bitfield.h>

typedef enum moClassMode {
  MOCLASS_SINGLETON,  //!< no cloning of any kind. single instance system wide
  MOCLASS_KREFERENCE, //!< the moClass is a system-wide reference
  MOCLASS_EREFERENCE, //!< the moClass is a environment-wide reference
  MOCLASS_KCLONED,    //!< the moClass has been cloned from a kref
  MOCLASS_ECLONED,    //!< the moClass has been cloned from a eref
  MOCLASS_LOCAL,      //!< the moClass is local to this process
  MOCLASS_POOL,       //!< this is not an object class but rather a memory pool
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
  int size;    //!< the length of the moClass descriptor (0 =>sizeof(moClass))
  enum moClassMode mode; //!< gives info on how to clone the class.
  struct moClass *super; //!< the superclass.
  /*!< the role of the super class is to facilitate the reuse of 
   *   message behaviours. when an action is tagged as 'delegate'
   *   in the 'implemented' bitarray, the superclass is inspected.
   */

  moHandler *handler;
  moCreate *create;
  moDestroy *destroy;

  struct moImplemented implements[3]; // (MOMSG_xxx >> 30) -1
};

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
  /*  union {
      koList *lst;
      pgArea **ary;
      pgArea *one;
  } regions;
  */
};


//! locate the effective memory class that will handle a message.
/*! iterate on the class hierarchy until we find a class that 
 *  recognizes the message (according to the 'implements' array.
 */
static inline kStatus moSend(moObject *obj, moMessage msg) 
{
  moClass *clss;
  int type=MOMSG_TYPE_I(msg)-1;
  int code=MOSMG_CODE(msg);
  kStatus ok=FAIL;
  for (clss=obj->_class; clss ;clss=clss->super) {
    if (clss->implements[type].max==-1 ||
	(code < clss->implements[type].max && 
	 bitGet(clss->implements[type].bits, type)))
      ok=clss->handler(clss, obj, msg);
  }
  return ok;
}

extern moClass moRootClass, moDefaultClass;

#endif
