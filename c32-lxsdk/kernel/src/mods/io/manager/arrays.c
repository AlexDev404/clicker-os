#include <sys/global.h>
#include <api/kernel.api>
#include <koLib/sets.h>
#include <koLib/cursor.h>
#include <sys/kalloc.h>

void *acMove(setcursor_object *obj, setMove move) 
{
  enter(DBSTORE,"arrays::move");
  switch(move) {
  case SET_SEEKBOF:
    obj->curr=obj->set;
    obj->stat=SETCS_NORMAL;
    break;
  case SET_SEEKNEXT:
    obj->curr+=sizeof(char*);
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
  setcursor_object *obj=kalloc(KMEM_KERNEL,sizeof(setcursor_object));

  obj->_class=&arraycursor_class;
  obj->set=(set_object*)array;
  obj->curr=NULL;
  obj->stat=SETCS_ATBOF;
  
  return obj;
}



  
  
