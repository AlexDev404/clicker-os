#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __WRWDEMO_H
extern void * rw;
extern void * nb;
kdsClient* SchedulerClient;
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
,{}};


kdefService define_services[]={{}};

kdefSyms export_symbols[]={{KDSX_GROUP,"ksyms",NULL},
{KDSX_GROUP,"demo",NULL},
{KDSX_GROUP,"rw",NULL},
{KDSX_IMPORT,"status",&rw},
{KDSX_IMPORT,"writers",&nb},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_ENDGROUP,NULL,NULL},{}};

kdefServer export_servers[]={{}};