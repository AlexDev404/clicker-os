/* -- slang -- */
/**********************************************************************
 ** Add-on SLANG pour les modules utilisant les fonctions multitâche **
 **------------------------------------------------------------------**
 ** Initial release : pype - 15.6.1                                  **
 **********************************************************************/

#define __MODULE__
#define __MODULE_HELPER__
#include <sys/global.h>
#include <slang.h>

symbols
group("ksyms")
group("thread")
     import("create") kdsProcPtr* threadCreate;
     import("shield") kdsProcPtr* threadShield;
     import("unshield") kdsProcPtr* threadUnshield;
     import("kill") kdsProcPtr* threadKill;
     import("terminate") kdsProcPtr* threadTerminate;
     import("context") kdsProcPtr* threadContext;
end
end
group("koLib.share") group("kQueue")
     import("CTOR") kdsProcPtr* kmsgNew;
     import("DTOR") kdsProcPtr* kmsgKill;
     import("get") kdsProcPtr* kmsgGet;
     import("put") kdsProcPtr* kmsgPut;
end
group("kSemaphore")
     import("CTOR") kdsProcPtr* ksemNew;
     import("DTOR") kdsProcPtr* ksemKill;
     import("wait") kdsProcPtr* ksemWait;
     import("signal") kdsProcPtr* ksemSignal;
     import("try") kdsProcPtr* ksemTry;
end
import("read-write") struct rwshare_class* rwclass;
end
end

client("sys.scheduler","default") SchedulerClient;
