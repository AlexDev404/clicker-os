#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __COMMON_H
kdsClient* boxClient;
kdsClient* nfoClient;
kdsClient* logClient;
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
{service:"display", interface:"box", &boxClient, {NULL}}
,
{service:"sys.showinfo", interface:"basic", &nfoClient, {NULL}},
{service:"sys.error", interface:"log", &logClient, {NULL}},{}};


kdefService define_services[]={{}};

kdefSyms export_symbols[]={{}};

kdefServer export_servers[]={{}};