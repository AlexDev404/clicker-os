/* -- slang -- */
/**********************************************************************
 ** Add-on SLANG for modules using the multi-process functions.      **
 **------------------------------------------------------------------**
 ** Initial release : pype - 15.6.1                                  **
 **********************************************************************/

#define __MODULE__
#define __MODULE_HELPER__
#include <sys/global.h>
#include <slang.h>

symbols
group("ksyms")
import("procPostJob") kdsProcPtr *procPostJob;
import("procRegisterJob") kdsProcPtr* procRegisterJob;
group("proc")
import("create") kdsProcPtr* procCreate;
import("kill") kdsProcPtr* procKill;
import("setClass") kdsProcPtr* procSetClass;
end

import("kresClassRegister") kdsProcPtr* kresClassRegister;
import("kresSegmentCtor") kdsProcPtr* kresSegmentCtor;
import("kresAddResource") kdsProcPtr* kresAddRessource;
import("kresRegister") kdsProcPtr* kresRegister;
import("kresRelease") kdsProcPtr* kresRelease;
import("kresSegmentDtor") kdsProcPtr *kresSegmentDtor;

end
group("services-var.sys.paging")
import("pgGetFrame") kdsProcPtr* pgGetFrame;
import("pgReleaseFrame") kdsProcPtr* pgReleaseFrame;
end
end

client("sys.paging","spaces") spaceClient;
client("sys.paging","frameViewer") frameViewerClient;
client("sys.paging","cluster") clusterClient;
client("sys.process","pidTable") pidClient;
