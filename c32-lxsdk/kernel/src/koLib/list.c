/* -- slang -- */
#include <sys/global.h>
#include <koLib/list.h>
#include <mem/cellman.h>
#include <slang.h>

cmControl *kolistCellProvider=NULL;

cmInit kolistCmInit={
  KMEM_KERNEL,KMEM_USER,
  sizeof(koList),
  4096,
  16,
};

/**** modinit ****
 {"koLib::list",INIT_STAGE3|INIT_CORE,koListInit},
******************/

/**** modinit_h ****/
kStatus koListInit()
{
  moObject *it;
  enter(DBMISC,"koList::init()");
  if(it=cellManNew(&cmClass,&kolistCmInit)){
    sign("okay, got the memory object...\n");
    kolistCellProvider=(cmControl*)it->controller;
    return intleave(SUCCESS);
  }
  return intleave(FAIL);
}
