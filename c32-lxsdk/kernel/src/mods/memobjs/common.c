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
  //  _init();
  //  ok=ok&&systemDoInit();
  ok=ok&&stkDoInit();
  ok=ok&&systkDoInit(&systkClass);
  sign("init @ %x, stkDoInit @ %x\n",init,stkDoInit);
  ok=ok&&stkTest();
  ok=ok&&systkTest();
  return intleave(ok);
}

/*client("sys.paging","cluster") clusterClient;
  client("sys.paging","table") pgTableClient;
  client("sys.paging","zone") pgZoneClient;
  client("sys.paging","frameViewer") frameViewerClient;
*/
