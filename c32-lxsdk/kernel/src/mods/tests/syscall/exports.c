#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __USERTEST_H
kdsClient* programClient;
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
{service:"sys.binterpreter", interface:"program", &programClient, {NULL}}
,
{service:"sys.paging", interface:"spaces", &spaceClient, {NULL}},{}};


kdefService define_services[]={{name:"sys.binterpreter",policy:"default",1,{{"program",NULL,{"check","init", NULL}},}},{}};

kdefSyms export_symbols[]={{}};

kdefServer export_servers[]={{}};