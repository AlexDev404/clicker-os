/* -- slang -- */
/***********************************************
 ** initialisator for memory object module.   **
 **-------------------------------------------**
 ** Initial release : pype @ 2001             **
 ** Last change: pype@9.10.3 moving to KDS2   **
 ***********************************************/
#include <api/kernel.api>
#include <sys/global.h>
#include <sys/display.h>

#include <slang.h>
#include "noexport.h"

/*! \defgroup modmemobjs modules.memobjs
 *  Adds some system memory objects support: stacks, page directory, etc.
 */


kStatus init() 
{
  kStatus ok=SUCCESS;
  enter(DBINIT,"Memory Objects::init");
  kprint("initialising imported memory objects...");
  ok=ok&&stkDoInit();
  ok=ok&&systkDoInit(&systkClass);

  //  skiplevel=-1;

  sign("init @ %x, stkDoInit @ %x\n",init,stkDoInit);
  ok=ok&&stkTest();
  ok=ok&&systkTest();
  return intleave(ok);
}

/*! the memory objects module may not be removed from the system.
 *  it is required by all the running thread's stack object for 
 *  handling page faults, freeing memory once the thread is gone,
 *  etc.
 */

kStatus reset()
{
  log(KLOG_ERROR,0,"cowardly refusing to remove memobj module");
  return FAIL;
}
