#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __EXEC_H
kdsClient* spaceClient;
kdsClient* sys_filesClient;
#endif
#ifndef __RESOURCE_H
kdsProcPtr kresRegister;
kdsProcPtr kresRelease;
kdsProcPtr kresSegmentDtor;
kdsProcPtr kresAddResource;
kdsProcPtr kresClassRegister;
kdsProcPtr kresSegmentCtor;
#endif
#ifndef __PROC_H
kdsProcPtr _genPid;
kdsProcPtr _storeProc;
kdsProcPtr _enumeratePids;
kdsProcPtr _lookupPid;
kdefInit _pidOpen;
kdsProcPtr procCreate;
kdsProcPtr procSetClass;
kdsProcPtr procLastChance;
kdsProcPtr procKill;
#endif
#ifndef __ROCESS_H
kdsClient* logClient;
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
{service:"sys.paging", interface:"spaces", &spaceClient, {NULL}}
,
{service:"sys.files", interface:"map", &sys_filesClient, {NULL}},
{service:"sys.error", interface:"log", &logClient, {NULL}},
{service:"sys.paging", interface:"cluster", &clusterClient, {NULL}},{}};
kdefImplement silly_pid_provider_sys_process_implements[]={{{name:"pidTable"},  4,{{id:{name:"newPid"},proc:_genPid},{id:{name:"storeProcess"},proc:_storeProc},{id:{name:"enumerate"},proc:_enumeratePids},{id:{name:"lookup"},proc:_lookupPid}}}
,{}};


kdefService define_services[]={{name:"sys.binterpreter",policy:"default",1,{{"program",NULL,{"check","init", NULL}},}},{}};

kdefSyms export_symbols[]={{KDSX_GROUP,"ksyms.proc",NULL},
{KDSX_SYMBOL,"create",procCreate},
{KDSX_SYMBOL,"setClass",procSetClass},
{KDSX_SYMBOL,"lastChance",procLastChance},
{KDSX_SYMBOL,"kill",procKill},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms",NULL},
{KDSX_SYMBOL,"kresRegister",kresRegister},
{KDSX_SYMBOL,"kresRelease",kresRelease},
{KDSX_SYMBOL,"kresSegmentDtor",kresSegmentDtor},
{KDSX_SYMBOL,"kresAddResource",kresAddResource},
{KDSX_SYMBOL,"kresClassRegister",kresClassRegister},
{KDSX_SYMBOL,"kresSegmentCtor",kresSegmentCtor},
{KDSX_ENDGROUP,NULL,NULL},{}};

kdefServer export_servers[]={{id:{name:"silly-pid-provider"},service:{name:"sys.process"},
 open:_pidOpen, imps:silly_pid_provider_sys_process_implements}
,{}};