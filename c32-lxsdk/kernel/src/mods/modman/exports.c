#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __THREADS_H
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
#ifndef __SHOWER_H
kdsClient* SchedulerClient;
extern void * pSmallBox;
extern void * pBigBox;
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
extern void * kds_all_functions;
kdsClient* boxClient;
kdsClient* nfoClient;
kdsClient* logClient;
#endif
#ifndef __ODMAN_H
kdsClient* ModulesClient;
kdsClient* kFilesClient;
extern void * DbPid;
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
{service:"sys.scheduler", interface:"default", &SchedulerClient, {NULL}}
,
{service:"display", interface:"box", &boxClient, {NULL}},
{service:"sys.showinfo", interface:"basic", &nfoClient, {NULL}},
{service:"sys.error", interface:"log", &logClient, {NULL}},
{service:"sys.kds", interface:"module", &ModulesClient, {"load","remove", NULL}},
{service:"sys.files", interface:"map", &kFilesClient, {"map", NULL}},{}};


kdefService define_services[]={{}};

kdefSyms export_symbols[]={{KDSX_GROUP,"ksyms.debug",NULL},
{KDSX_IMPORT,"pid",&DbPid},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"services-var.display",NULL},
{KDSX_IMPORT,"smallBox",&pSmallBox},
{KDSX_IMPORT,"bigBox",&pBigBox},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_GROUP,"ksyms",NULL},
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
{KDSX_IMPORT,"kds-all",&kds_all_functions},
{KDSX_ENDGROUP,NULL,NULL}
,{KDSX_GROUP,"ksyms",NULL},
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
,{}};

kdefServer export_servers[]={{}};