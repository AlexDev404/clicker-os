#include <sys/global.h>
#include <api/kernel.api>
#include <koLib/sets.h>
#include <koLib/cursor.h>
#include <sys/kalloc.h>

/**
 * enumerates an array. Each step will return a pointer to a char.
 * !! DBKDS expects the enumeration to return kdsBindings !
 *
 */
void *acMove(setcursor_object *obj, setMove move) 
{
  enter(DBSTORE,"arrays::move");
  switch(move) {
  case SET_SEEKBOF:
    //    obj->curr=obj->set;
    ((kdsBinding*)(obj->curr))->key.full=obj->set;
    obj->stat=SETCS_ATBOF;
    break;
  case SET_SEEKNEXT:
    if (obj->stat==SETCS_ATEOF) return xleave(void*, NULL);
    if (obj->stat!=SETCS_ATBOF) ((kdsBinding*)(obj->curr))->key.full
    if (!*((char**)obj->curr)) {
      obj->stat=SETCS_ATEOF;
    } else obj->stat=SETCS_NORMAL;
    break;
  }
  leave();
  return *((char**)obj->curr);
}

setcursor_class arraycursor_class=
setcursor_init(0, NULL, kfree, NULL, acMove);

setcursor_object *acCtor(char **array) {
  setcursor_object *obj=kalloc(KMEM_KERNEL,sizeof(setcursor_object)
			       +sizeof(kdsBinding));
  kdsBinding *b=(kdsBinding*)(obj+1);

  obj->_class=&arraycursor_class;
  obj->set=(set_object*)array;
  obj->curr=b;
  obj->stat=SETCS_ATBOF;
  
  b->key.kdsFlags=KDS_INVALID;
  
  return obj;
}



  
  
