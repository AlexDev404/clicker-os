/* -- slang -- */
/********************************************************************
 ** Describes a module using memory functions (like memory objects **
 ** extenders). Remember to link this file to your module and call **
 ** _init() in your init() function                                **
 **----------------------------------------------------------------**
 ** Initial release : pype - 5.3.1                                 **
 *******************************************************************/
#define __MODULE__
#define __MODULE_HELPER__
#include <sys/global.h>
#include <sys/error.h>
#include <sys/args.h>
#include <sys/svcstruc.h>
#include <usemod.h>
#include <slang.h>


//typedef kdsProcPtr* fctArray;

symbols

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
     import("kealloc") kdsProcPtr *kealloc;
     import("kmRegister") kdsProcPtr *kmRegister;
     import("kmSetFull") kdsProcPtr *kmSetFull;
     import("kds-all") fctptr *kds_all_functions;
     group("seg")
	import("getType") kdsProcPtr *segGetType;
	import("getBase") kdsProcPtr *segGetBase;
	import("getSize") kdsProcPtr *segGetSize;
	import("select") kdsProcPtr  *segSelect;
	import("free") kdsProcPtr    *segFree;
	import("lock") kdsProcPtr    *segLock;
	import("unlock") kdsProcPtr  *segUnlock;
	import("set") kdsProcPtr     *segSet;
	import("init") kdsProcPtr    *segTblInit;
     end
     import("moRegisterClass") kdsProcPtr *moRegisterClass;
     import("moFindClass") kdsProcPtr *moFindClass;
     import("moCompare") kdsProcPtr *moCompare;

end
group("koLib.set")
     import("avl") struct avl_class *setAvlClass;
end
end

client("sys.error","log") logClient;
client("sys.paging","table") pgTableClient;
client("sys.paging","zone") pgZoneClient;
//client("sys.paging","frameViewer") frameViewerClient;

// the client stub...
void log(kErrlevel lvl, kError code,char *format,...)
{
  va_list args;
  logLogMsg m;
  va_start(args,format);
  m=(logLogMsg){lvl,code,format,args};
  kdsInvoque(logClient,1,&m);
}

#include "meminit.c"
