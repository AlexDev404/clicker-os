#include <sys/global.h>
kStatus clockInit();
kStatus displayInit();
kStatus hdInit();
kStatus modInit();
kStatus modLoadAll();
kStatus modLoadMore();
kStatus nfoInit();
kStatus lzInit();
kStatus mmInit();
kStatus moInit();
kStatus moKdsSetInit();
kStatus pgInit();
kStatus descrTblInit();
int esysHeapInit();
int sysHeapInit();
int sysHeapTest();
kStatus pvHeapInit();
kStatus pvHeapTest();
kStatus dispatchTest();
kStatus testEnhanced();
kStatus kdsTest();
kStatus modTest();
kStatus pgTest();
kStatus threadTest();
kStatus koListInit();
kStatus sharersMonitor();
kStatus avlcInit() ;
kStatus avlcTest();
kStatus vsetsKdsSetup();
kStatus vsetsKdsCheck();
kStatus kdsProfileResults();
kStatus kdsInit();
int kdsSvcInit();
kStatus dispatchInit();
;
kStatus procInitJobs();
kStatus procInit();
kStatus installSchedShare();
kStatus threadInit();
kInitSlot modinitTab[]={
 {"lostZone",INIT_STAGE1|INIT_CORE,lzInit},
 {"display",2,displayInit,testEnhanced},
      {"i386 Debug",INIT_STAGE1|INIT_CORE,hdInit},
	{"kernel internal modules",INIT_STAGE3|INIT_USES,modInit,modTest},
	{"external modules",INIT_STAGE3|INIT_MODS,modLoadAll},
        {"multitasking modules",INIT_STAGE5|INIT_MODS,modLoadMore},
      {"info shower",INIT_MISC,nfoInit,NULL},
 {"clock",INIT_STAGE1|INIT_CORE,clockInit},
      {"MemoryMap",INIT_STAGE1,mmInit},
      {"Memory Objects Classes",INIT_STAGE2|INIT_USES,moInit},
      {"Memory Classes Namer",INIT_STAGE3|INIT_MEM,moKdsSetInit},
      {"Paging",INIT_STAGE2|INIT_MISC,pgInit},
 {"Descriptors Tables",INIT_STAGE2|INIT_USES,descrTblInit},
      {"system heap",INIT_STAGE1|INIT_MEM,sysHeapInit,sysHeapTest},
      {"system heap extension",INIT_STAGE2|INIT_MEM,esysHeapInit,NULL},
      {"user heap",INIT_STAGE3|INIT_USES+1,pvHeapInit,pvHeapTest},
 {"koLib::list",INIT_STAGE3|INIT_CORE,koListInit},
 {"sharers Monitor",INIT_STAGE4|INIT_MISC,sharersMonitor},
      {"avlCursor",INIT_STAGE2|INIT_MISC,avlcInit,avlcTest},
	{"kolib.set.class",INIT_STAGE3|INIT_USES,vsetsKdsSetup,vsetsKdsCheck},
      {"KDS:Naming",INIT_STAGE3|INIT_CORE,kdsInit,kdsTest},
      {"KDS:Naming (profiling)",INIT_STAGE4|INIT_MISC,kdsProfileResults},
      {"KDS:Services",INIT_STAGE3|INIT_MEM,kdsSvcInit},
	{"dispatcher",INIT_STAGE4|INIT_USES,dispatchInit},
 {"process manager jobs",INIT_STAGE3|INIT_USES,procInitJobs},
 {"process manager",INIT_STAGE4|INIT_MISC,procInit},
	{"scheduler sharer",INIT_STAGE3|INIT_USES+1,installSchedShare},
 {"system threads",INIT_STAGE4|INIT_CORE,threadInit},
{NULL,-1,NULL,NULL}};
