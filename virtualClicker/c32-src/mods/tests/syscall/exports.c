#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __MEMORY_H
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
#ifndef __THREADS_H
extern void * threadCreate;
extern void * threadShield;
extern void * threadUnshield;
extern void * threadKill;
extern void * threadTerminate;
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
#ifndef __PROCESS_H
kdsClient* SchedulerClient;
extern void * procPostJob;
extern void * procRegisterJob;
extern void * procCreate;
extern void * procKill;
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
#ifndef __SERTEST_H
kdsClient* pidClient;
kdsClient* programClient;
kdsClient* spaceClient;
extern void * uptime;
extern void * banners;
extern void * kresClassRegister;
extern void * userAddress;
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
{service:"sys.error", interface:"log", &logClient, {NULL}}
,
{service:"sys.paging", interface:"table", &pgTableClient, {NULL}},
{service:"sys.paging", interface:"zone", &pgZoneClient, {NULL}},
{service:"sys.scheduler", interface:"default", &SchedulerClient, {NULL}},
{service:"sys.paging", interface:"spaces", &spaceClient, {NULL}},
{service:"sys.paging", interface:"frameViewer", &frameViewerClient, {NULL}},
{service:"sys.paging", interface:"cluster", &clusterClient, {NULL}},
{service:"sys.process", interface:"pidTable", &pidClient, {NULL}},
{service:"sys.binterpreter", interface:"program", &programClient, {NULL}},
{service:"sys.paging", interface:"spaces", &spaceClient, {NULL}},{}};


kdefService define_services[]={{name:"sys.binterpreter",policy:"default",1,{{"program",NULL,{"check","init", NULL}},}},{}};

kdefSyms export_symbols[]={{KDSX_IMPORT,"ksyms.kresClassRegister",&kresClassRegister},
{KDSX_IMPORT,"ksyms.userAddress",&userAddress},{KDSX_IMPORT,"system.uptime",&uptime},
{KDSX_IMPORT,"services-var.display.banners",&banners},{KDSX_GROUP,"ksyms",NULL},
{KDSX_IMPORT,"procPostJob",&procPostJob},
{KDSX_IMPORT,"procRegisterJob",&procRegisterJob},
{KDSX_IMPORT,"procCreate",&procCreate},
{KDSX_IMPORT,"procKill",&procKill},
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
,{KDSX_GROUP,"ksyms",NULL},
{KDSX_GROUP,"thread",NULL},
{KDSX_IMPORT,"create",&threadCreate},
{KDSX_IMPORT,"shield",&threadShield},
{KDSX_IMPORT,"unshield",&threadUnshield},
{KDSX_IMPORT,"kill",&threadKill},
{KDSX_IMPORT,"terminate",&threadTerminate},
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
,{}};

kdefServer export_servers[]={{}};