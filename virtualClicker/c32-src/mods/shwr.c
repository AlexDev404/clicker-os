/* -- slang -- */
/********************************************************************
 ** Add-on pour ajouter le support "infoshow" à un autre helper    **
 **----------------------------------------------------------------**
 ** Initial release : pype - 5.3.1                                 **
 *******************************************************************/
#define __MODULE__
#define __MODULE_HELPER__
#include <sys/global.h>
#include <sys/showinfo.h>
#include <sys/display.h>
#include <sys/error.h>
#include <sys/args.h>
#include <sys/svcstruc.h>
#include <slang.h>

#include <usemod.h>

typedef kdsProcPtr* fctArray;

symbols
group("services-var.display")
     import("smallBox") dspBoxPattern *pSmallBox;
     import("bigBox") dspBoxPattern *pBigBox;
end
end

client("display","box") boxClient;
client("sys.showinfo","basic") nfoClient;
