#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __SEMDEMO_H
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

kdefSyms export_symbols[]={{}};

kdefServer export_servers[]={{}};