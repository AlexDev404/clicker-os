/* -- slang -- */
/***********************************************
 ** initialisator for memory object module.   **
 **-------------------------------------------**
 ** Initial release : pype @ 2001             **
 ** Last change: pype@9.10.3 moving to KDS2   **
 ***********************************************/
#include <api/kernel.api>
#include <sys/global.h>

#include <slang.h>

extern struct moClass systkClass;

/*! \defgroup modmemobjs modules.memobjs
 *  Adds some system memory objects support: stacks, page directory, etc.
 */


init() 
{
  if (!kalloc) return FAIL;
  enter(DBINIT,"Memory Objects::init");
  kprint("initialising imported memory objects...");
  //  _init();
  systemDoInit();
  stkDoInit();
  systkDoInit(&systkClass);
  sign("init @ %x, stkDoInit @ %x\n",init,stkDoInit);
  stkTest();
  systkTest();
  return intleave(SUCCESS);
}

client("sys.paging","cluster") clusterClient;
client("sys.paging","table") pgTableClient;
client("sys.paging","zone") pgZoneClient;
client("sys.paging","frameViewer") frameViewerClient;
