#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __BINTERPR_H
extern void * kolistCellProvider;
kdsProcPtr _userlevelThreadCtor;
kdsProcPtr progCheck;
kdsProcPtr progBuild;
#endif
#ifndef __USER_H
kdsClient* SchedulerClient;
kdsClient* pgZoneClient;
kdsClient* clusterClient;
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
{service:"sys.paging", interface:"zone", &pgZoneClient, {NULL}},
{service:"sys.paging", interface:"cluster", &clusterClient, {NULL}},{}};
kdefImplement prog_sys_binterpreter_implements[]={{{name:"program"},  2,{{id:{name:"check"},proc:progCheck},{id:{name:"init"},proc:progBuild}}}
,{}};


kdefService define_services[]={{name:"sys.binterpreter",policy:"default",1,{{"program",NULL,{"check","init", NULL}},}},{}};

kdefSyms export_symbols[]={{KDSX_GROUP,"system.templates.thread",NULL},
{KDSX_SYMBOL,"program",_userlevelThreadCtor},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_IMPORT,"koLib.cellProvider",&kolistCellProvider},{}};

kdefServer export_servers[]={{id:{name:"prog"},service:{name:"sys.binterpreter"}, imps:prog_sys_binterpreter_implements}
,{}};