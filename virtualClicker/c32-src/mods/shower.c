/* -- slang -- */
/********************************************************************
 ** Description d'un module par défaut. vous DEVEZ lier ce fichier **
 ** si vous utilisez system.h                                      **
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
/*end
  symbols*/
group("ksyms")
     import("code32a") void *code32a;
     import("enter") kdsProcPtr *enter;
     import("leave") kdsProcPtr *leave;
     import("intleave") kdsProcPtr *intleave;
     import("sign") kdsProcPtr *sign;
     import("anykey") kdsProcPtr *anykey;
     import("fatal") kdsProcPtr *fatal;
     import("error") kdsProcPtr *error;
     import("kprint") kdsProcPtr *kprint;
     import("kprintc") kdsProcPtr *kprintc;
     import("kalloc") kdsProcPtr *kalloc;
     import("kfree") kdsProcPtr *kfree;
     import("kds-all") fctptr *kds_all_functions;
end
end

client("display","box") boxClient;
client("sys.showinfo","basic") nfoClient;
client("sys.error","log") logClient;


// the client stub...
void log(kErrlevel lvl, kError code,char *format,...)
{
  va_list args;
  logLogMsg m;
  va_start(args,format);
  m=(logLogMsg){lvl,code,format,args};
  kdsInvoque(logClient,1,&m);
}
