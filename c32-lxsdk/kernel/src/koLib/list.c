/* -- slang -- */
#include <sys/global.h>
#include <koLib/list.h>
#include <mem/cellman.h>
#include <slang.h>

symbols
export("koLib.misc.listCellProvider")
cmObject *kolistCellProvider=NULL;
end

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
  if(( it=cmCoreClass._.create(&(cmCoreClass._),&kolistCmInit) )){
    sign("okay, got the memory object...\n");
    kolistCellProvider=(cmObject*)it;
    return intleave(SUCCESS);
    
  }
  return intleave(FAIL);
}
