/* -- slang -- */
/**********************************************************************
 ** Add-on SLANG pour les modules manipulant directement le hardware **
 **------------------------------------------------------------------**
 ** Initial release : pype - 15.6.1                                  **
 **********************************************************************/

#define __MODULE__
#define __MODULE_HELPER__
#include <sys/global.h>
#include <slang.h>
symbols
group("ksyms")
import("irqSetHandler") kdsProcPtr* irqSetHandler;
import("irqRemoveHandler") kdsProcPtr *irqRemoveHandler;
import("irqInstallTask") kdsProcPtr *irqInstallTask;
import("irqInstallHandler") kdsProcPtr *irqInstallHandler;
end
end
