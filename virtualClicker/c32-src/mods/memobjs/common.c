/* -- slang -- */
#define __MODULE__
#include <sys/global.h>
#include <usemod.h>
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
  _init();
  systemDoInit();
  stkDoInit();
  systkDoInit(&systkClass);
  sign("init @ %x, stkDoInit @ %x\n",init,stkDoInit);
  stkTest();
  systkTest();
  return intleave(SUCCESS);
}

client("sys.paging","cluster") clusterClient;
