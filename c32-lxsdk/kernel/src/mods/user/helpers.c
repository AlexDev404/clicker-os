#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(kThread*, x);

#ifdef __DEBUG__
#include <mem/moclass.h>
#ifdef __OBSOLETE__
_showClasses(moClass *cl)
{
  if (cl) {
    sign("%x: [%ac]\n",
	cl,4,cl->id.name);
    _showClasses((moClass*)cl->ptrs.son[0]);
    _showClasses((moClass*)cl->ptrs.son[1]);
  }
}

_showObjects(moObject *obj)
{
   if(obj) {
     sign("%x: (%x .. %x) ctrl=%x\n",
	obj,obj->base,obj->base+obj->size, obj->controller
     );

     _showObjects((moObject*)obj->ptrs.son[0]);
     _showObjects((moObject*)obj->ptrs.son[1]);
   }
}
#endif

void _showPnfo(kProcess *pnfo)
{
  anykey();

  sign("--- process structure ---\n");
  sign("pnfo @ %x",pnfo);
  sign("pid  =%x, flags=%x\n",pnfo->pid,pnfo->flags);
  sign("space=%x, ldt  =%x\n",pnfo->space,pnfo->ldt);
  sign("data =%x, code =%x\n",pnfo->defData,pnfo->defCode);
  if (pnfo->userSpace)
    sign("user-pool %s@%x\n",   pnfo->userSpace->_class->pname,pnfo->userSpace);
  sign("resources @ %x\n",pnfo->resources);
  sign("-------------------------\n");
  anykey();
}
#else
#define _showClasses(cl)
#define _showPnfo(pnfo)
#endif
