/* -- slang -- */
/***********************************************************
 ** KoLib arrays (sort of ...)                            **
 **-------------------------------------------------------**
 ** This component should allow objects to be enumerated  **
 ** by just providing an array of their fields.           **
 ** As stated in naming.nfo@enumeration, the cursor will  **
 ** always return a local kdsBinding which key.full will  **
 ** be filled with the field name and key.type will be set**
 ** to KDS_INVALID to force the caller to lookup the key  **
 ** back to get the value.                                **
 **-------------------------------------------------------**
 ** Initial release : pype@30.03.03                       **
 ***********************************************************/

#include <api/kernel.api>
#include <sys/global.h>
#include <koLib/sets.h>
#include <koLib/cursor.h>
#include <sys/kalloc.h>
#include <sys/naming.h>

#include "arrays.h"

#include <slang.h>

//! enumerates an array
/*! Each step will return a pointer to the local kdsBindings
 *  which will be updated to hold the next 
 *
 */
void *acMove(setcursor_object *obj, setMove move) 
{
  struct item *it=(struct item*)obj->curr;
  enter(DBSTORE,"arrays::move");
  switch(move) {
  case SET_SEEKBOF:
    //    obj->curr=obj->set;
    it->curr=(char**)obj->set;
    obj->stat=SETCS_ATBOF;
    break;
  case SET_SEEKNEXT:
    if (obj->stat==SETCS_ATEOF) return xleave(void*, NULL);
    it->curr++;
    if (!*(it->curr)) {
      obj->stat=SETCS_ATEOF;
    } else obj->stat=SETCS_NORMAL;
    break;
  default:
    log(KLOG_ERROR,0,"cursor move %i not supported on array set",move);
    obj->curr=NULL;
  }
  it->bind.key.full=*(it->curr);
  leave();
  return obj->curr;
}

setcursor_class arraycursor_class=setcursor_init(0, NULL, kfree, NULL, acMove);

symbols
group("koLib.set.array")
     export("map")
//! creates an enumerator for the given array.
/*! in order to make the destruction easier, the item and setcursor_object
 *  structures are merged in a single kalloc() call.
 */
setcursor_object *acNew(char **array) 
{
  setcursor_object *obj=kalloc(KMEM_KERNEL,sizeof(setcursor_object)
			       +sizeof(struct item));
  struct item *it=(struct item*)(obj+1);

  obj->_class=&arraycursor_class;
  obj->set=(set_object*)array;
  obj->curr=it;
  obj->stat=SETCS_ATBOF;
  
  it->bind.key.kdsFlags=KDS_INVALID;
  it->curr=array;
  
  return obj;
}
end
end
  
  
