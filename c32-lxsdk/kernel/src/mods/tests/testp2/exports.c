#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __PROCESS_H
extern void * procPostJob;
extern void * procRegisterJob;
extern void * procCreate;
extern void * procKill;
extern void * procSetClass;
extern void * kresClassRegister;
extern void * kresSegmentCtor;
extern void * kresAddRessource;
extern void * kresRegister;
extern void * kresRelease;
extern void * kresSegmentDtor;
extern void * pgGetFrame;
extern void * pgReleaseFrame;
kdsClient* spaceClient;
kdsClient* frameViewerClient;
kdsClient* clusterClient;
#endif
#ifndef __THREADS_H
kdsClient* pidClient;
extern void * threadCreate;
extern void * threadShield;
extern void * threadUnshield;
extern void * threadKill;
extern void * threadTerminate;
extern void * threadContext;
extern void * kmsgNew;
extern void * kmsgKill;
extern void * kmsgGet;
extern void * kmsgPut;
extern void * ksemNew;
extern void * ksemKill;
extern void * ksemWait;
extern void * ksemSignal;
extern void * ksemTry;
extern void * rwclass;
#endif
#ifndef __SHWR_H
kdsClient* SchedulerClient;
extern void * pSmallBox;
extern void * pBigBox;
kdsClient* boxClient;
#endif
#ifndef __MEMORY_H
kdsClient* nfoClient;
extern void * code32a;
extern void * enter;
extern void * leave;
extern void * intleave;
extern void * sign;
extern void * anykey;
extern void * fatal;
extern void * error;
extern void * kprint;
extern void * kprintc;
extern void * kalloc;
extern void * kfree;
extern void * kealloc;
extern void * kmRegister;
extern void * kmSetFull;
extern void * kds_all_functions;
extern void * segGetType;
extern void * segGetBase;
extern void * segGetSize;
extern void * segSelect;
extern void * segFree;
extern void * segLock;
extern void * segUnlock;
extern void * segSet;
extern void * segTblInit;
extern void * moRegisterClass;
extern void * moFindClass;
extern void * moCompare;
extern void * setAvlClass;
kdsClient* logClient;
kdsClient* pgTableClient;
kdsClient* pgZoneClient;
#endif
#ifndef __ESTP__H
extern void * myThread;
extern void * myQueue;
kdsProcPtr pfvTest;
kdsProcPtr cowTest;
kdsProcPtr spaceTest;
kdsProcPtr spaceTest3;
kdsProcPtr spaceTest2;
extern void * strcpy;
extern void * pgVirtualCopyTable;
extern void * kolistCellProvider;
kdsClient* frameViewerClient;
kdsClient* spaceClient;
#endif

/* datas */



extern kdefService define_services[];
extern kdefSyms export_symbols[];
extern kdefServer export_servers[];
extern kdefClient define_clients[];
kdefModule moduleLinkInfos={
magic:{'L','I','N','K'},
svc:define_services,
syms:export_symbols,
srv:export_servers,
clients:define_clients
};



kdefClient define_clients[]={
{service:"sys.paging", interface:"spaces", &spaceClient, {NULL}}
,
{service:"sys.paging", interface:"frameViewer", &frameViewerClient, {NULL}},
{service:"sys.paging", interface:"cluster", &clusterClient, {NULL}},
{service:"sys.process", interface:"pidTable", &pidClient, {NULL}},
{service:"sys.scheduler", interface:"default", &SchedulerClient, {NULL}},
{service:"display", interface:"box", &boxClient, {NULL}},
{service:"sys.showinfo", interface:"basic", &nfoClient, {NULL}},
{service:"sys.error", interface:"log", &logClient, {NULL}},
{service:"sys.paging", interface:"table", &pgTableClient, {NULL}},
{service:"sys.paging", interface:"zone", &pgZoneClient, {NULL}},
{service:"sys.paging", interface:"frameViewer", &frameViewerClient, {NULL}},
{service:"sys.paging", interface:"spaces", &spaceClient, {NULL}},{}};
kdefImplement pager2_showers_implements[]={{{name:"p2-check"},  5,{{id:{name:"pageFrameViewer"},proc:pfvTest},{id:{name:"virtualCopyTable"},proc:cowTest},{id:{name:"spaceCTOR"},proc:spaceTest},{id:{name:"spaceCLONE"},proc:spaceTest3},{id:{name:"spaceDTOR"},proc:spaceTest2}}}
,{}};


kdefService define_services[]={{name:"showers",policy:"default",1,{{"p2-check",NULL,{"pageFrameViewer","virtualCopyTable",
		      "spaceCTOR","spaceCLONE","spaceDTOR", NULL}},}},{}};

kdefSyms export_symbols[]={{KDSX_IMPORT,"koLib.string.strcpy",&strcpy},
{KDSX_IMPORT,"ksyms.pgVirtualCopyTable",&pgVirtualCopyTable},
{KDSX_IMPORT,"koLib.misc.listCellProvider",&kolistCellProvider},{KDSX_GROUP,"ksyms",NULL},
{KDSX_IMPORT,"code32a",&code32a},
{KDSX_IMPORT,"enter",&enter},
{KDSX_IMPORT,"leave",&leave},
{KDSX_IMPORT,"intleave",&intleave},
{KDSX_IMPORT,"sign",&sign},
{KDSX_IMPORT,"anykey",&anykey},
{KDSX_IMPORT,"fatal",&fatal},
{KDSX_IMPORT,"error",&error},
{KDSX_IMPORT,"kprint",&kprint},
{KDSX_IMPORT,"kprintc",&kprintc},
{KDSX_IMPORT,"kalloc",&kalloc},
{KDSX_IMPORT,"kfree",&kfree},
{KDSX_IMPORT,"kealloc",&kealloc},
{KDSX_IMPORT,"kmRegister",&kmRegister},
{KDSX_IMPORT,"kmSetFull",&kmSetFull},
{KDSX_IMPORT,"kds-all",&kds_all_functions},
{KDSX_GROUP,"seg",NULL},
{KDSX_IMPORT,"getType",&segGetType},
{KDSX_IMPORT,"getBase",&segGetBase},
{KDSX_IMPORT,"getSize",&segGetSize},
{KDSX_IMPORT,"select",&segSelect},
{KDSX_IMPORT,"free",&segFree},
{KDSX_IMPORT,"lock",&segLock},
{KDSX_IMPORT,"unlock",&segUnlock},
{KDSX_IMPORT,"set",&segSet},
{KDSX_IMPORT,"init",&segTblInit},
{KDSX_ENDGROUP,NULL,NULL}
,
{KDSX_IMPORT,"moRegisterClass",&moRegisterClass},
{KDSX_IMPORT,"moFindClass",&moFindClass},
{KDSX_IMPORT,"moCompare",&moCompare},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_GROUP,"koLib.set",NULL},
{KDSX_IMPORT,"avl",&setAvlClass},
{KDSX_ENDGROUP,NULL,NULL}
,{KDSX_GROUP,"services-var.display",NULL},
{KDSX_IMPORT,"smallBox",&pSmallBox},
{KDSX_IMPORT,"bigBox",&pBigBox},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms",NULL},
{KDSX_GROUP,"thread",NULL},
{KDSX_IMPORT,"create",&threadCreate},
{KDSX_IMPORT,"shield",&threadShield},
{KDSX_IMPORT,"unshield",&threadUnshield},
{KDSX_IMPORT,"kill",&threadKill},
{KDSX_IMPORT,"terminate",&threadTerminate},
{KDSX_IMPORT,"context",&threadContext},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_GROUP,"koLib.share",NULL},
{KDSX_GROUP,"kQueue",NULL},
{KDSX_IMPORT,"CTOR",&kmsgNew},
{KDSX_IMPORT,"DTOR",&kmsgKill},
{KDSX_IMPORT,"get",&kmsgGet},
{KDSX_IMPORT,"put",&kmsgPut},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_GROUP,"kSemaphore",NULL},
{KDSX_IMPORT,"CTOR",&ksemNew},
{KDSX_IMPORT,"DTOR",&ksemKill},
{KDSX_IMPORT,"wait",&ksemWait},
{KDSX_IMPORT,"signal",&ksemSignal},
{KDSX_IMPORT,"try",&ksemTry},
{KDSX_ENDGROUP,NULL,NULL}
,
{KDSX_IMPORT,"read-write",&rwclass},
{KDSX_ENDGROUP,NULL,NULL}
,{KDSX_GROUP,"ksyms",NULL},
{KDSX_IMPORT,"procPostJob",&procPostJob},
{KDSX_IMPORT,"procRegisterJob",&procRegisterJob},
{KDSX_GROUP,"proc",NULL},
{KDSX_IMPORT,"create",&procCreate},
{KDSX_IMPORT,"kill",&procKill},
{KDSX_IMPORT,"setClass",&procSetClass},
{KDSX_ENDGROUP,NULL,NULL}
,
{KDSX_IMPORT,"kresClassRegister",&kresClassRegister},
{KDSX_IMPORT,"kresSegmentCtor",&kresSegmentCtor},
{KDSX_IMPORT,"kresAddResource",&kresAddRessource},
{KDSX_IMPORT,"kresRegister",&kresRegister},
{KDSX_IMPORT,"kresRelease",&kresRelease},
{KDSX_IMPORT,"kresSegmentDtor",&kresSegmentDtor},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_GROUP,"services-var.sys.paging",NULL},
{KDSX_IMPORT,"pgGetFrame",&pgGetFrame},
{KDSX_IMPORT,"pgReleaseFrame",&pgReleaseFrame},
{KDSX_ENDGROUP,NULL,NULL}
,{}};

kdefServer export_servers[]={{id:{name:"pager2"},service:{name:"showers"},thread_name:"kernal",thread_target:(struct kThread**)&myThread,
 queue_name:"default",queue_target:(struct kQueue**)&myQueue,
  imps:pager2_showers_implements}
,{}};