/* -- slang -- */
/*******************************************************************
 ** Execution Environment subsystem bootstrapper                  **
 **                                                               **
 **---------------------------------------------------------------**
 ** Provides: -nothing-                                           **
 ** Do : creates a new process (using services from eecore) and   **
 **   loads the binary interpreter in the newly loaded environment**
 **   The Dynload module should also be loaded in that new addr.  **
 **   space, so that requiring new resource class or memory class **
 **   will behave correctly.                                      **
 **---------------------------------------------------------------**
 ** Initial release : pype@06.08.03                               **
 ** Last Change : none                                            **
 ** Last Update : none                                            **
 ******************************************************************/

#include <api/kernel.api>
#include <sys/global.h>

#define __SYS_PAGING_SPACE_PREFIX(x) pgSpace##x
#include <api/memory.api>

#include <sys/events.h>

kdsClient *pgSpaceClient;

eId initCompleted;


kstatus init() {
  dword reply[2];

  enter(DBINIT,"eeinit::init");
  log(KLOG_LOG,0,"** setting up native execution environment **");

  initCompleted=eCUSTOM(getSysGlocals()->thread->id,
			getSysGlocals()->thread->events.UID);

  eBlock(initCompleted, initCompleted);
  if (pgSpace_new(PG_CLEANCOPY,_setup)) {
    if (eWait(initCompleted, initCompleted, reply)==initCompleted) {
      
    }
  } else eBlock(0,0);
  
  leave();
}
