#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __THREAD_H
kdsProcPtr threadContext;
kdsProcPtr threadCreate;
kdsProcPtr threadShield;
kdsProcPtr threadUnshield;
kdsProcPtr threadKill;
kdsProcPtr threadTerminate;
kdsProcPtr _defaultThreadCtor;
kdsProcPtr _defaultQueueCtor;
#endif
#ifndef __PROCMAN_H
kdsProcPtr procRegisterJob;
kdsProcPtr procPostJob;
kdsProcPtr procWaitJobs;
kdsProcPtr procUnregisterJob;
#endif
#ifndef __PROCESS_H
extern void * sysProcess;
kdsProcPtr procNoimp;
kdsProcPtr procNoimp;
kdsProcPtr procNoimp;
kdsProcPtr procNoimp;
#endif
#ifndef __DISPATCH_H
extern void * sysDispatcher;
extern void * cpuCount;
kdsProcPtr dispatchNext;
#endif
#ifndef __DEFSCHED_H
kdsClient* SchedulerClient;
kdsProcPtr _activate;
kdsProcPtr _defaultSuspend;
kdsProcPtr _defaultResched;
#endif
#ifndef __KDS_H
kdsProcPtr kdsSend;
kdsProcPtr kdsAddClient;
kdsProcPtr kdsUnregisterClient;
kdsProcPtr kdsInvoque;
kdsProcPtr kdsLock;
kdsProcPtr kdsUnlock;
kdsProcPtr kdsRegister;
kdsProcPtr kdsUnregister;
kdsProcPtr kdsLookup;
kdsProcPtr kdsRLookup;
kdsProcPtr kdsUpdate;
kdsProcPtr kdsFindPath;
kdsProcPtr kdsIntern;
kdsProcPtr kdsValidate;
kdsProcPtr kdsDiscard;
#endif
#ifndef __STRING_H
kdsProcPtr strcmp;
kdsProcPtr strncmp;
kdsProcPtr strcpy;
#endif
#ifndef __SETAVL_H
extern void * setAvlClass;
#endif
#ifndef __SEM_H
kdsProcPtr ksemWait;
kdsProcPtr ksemTry;
kdsProcPtr ksemSignal;
kdsProcPtr ksemNew;
kdsProcPtr ksemKill;
#endif
#ifndef __RWSHARE_H
extern void * rwclass;
#endif
#ifndef __MSGQ_H
kdsProcPtr kmsgNew;
kdsProcPtr kmsgKill;
kdsProcPtr kmsgGet;
kdsProcPtr kmsgPut;
#endif
#ifndef __KREFS_H
kdsProcPtr krt_new;
kdsProcPtr krt_kill;
kdsProcPtr krtRegister;
kdsProcPtr krtUnregister;
#endif
#ifndef __COMPARE_H
kdsProcPtr setIntCompare;
kdsProcPtr setWordCompare;
kdsProcPtr setByteCompare;
kdsProcPtr setStrCompare;
#endif
#ifndef __SELECTOR_H
kdsProcPtr createLdt;
kdsProcPtr segTblInit;
kdsProcPtr segGetType;
kdsProcPtr segGetBase;
kdsProcPtr segGetSize;
kdsProcPtr segSelect;
kdsProcPtr segFree;
kdsProcPtr segLock;
kdsProcPtr segUnlock;
kdsProcPtr segSet;
#endif
#ifndef __PRIVATE_H
kdsProcPtr ppoRegister;
kdsProcPtr ppoAlloc;
#endif
#ifndef __PGSVC_H
extern void * pgExtraHandler;
kdsProcPtr pgGetFrame;
kdsProcPtr pgReleaseFrame;
kdsProcPtr pg_check;
kdsProcPtr pg_give;
kdsProcPtr pg_take;
kdsProcPtr _pgGetZone;
kdsProcPtr _pgFreeZone;
kdsProcPtr _pgBigZone;
kdsProcPtr _pgNewTable;
kdsProcPtr _pgFreeTable;
kdsProcPtr _pgMapTable;
kdsProcPtr _pgUnmapTable;
kdsProcPtr _pgInitTable;
#endif
#ifndef __MEMOBJ_H
kdsProcPtr moCompare;
kdsProcPtr moRegisterClass;
kdsProcPtr moCloneClassDescriptor;
kdsProcPtr moFindClass;
#endif
#ifndef __MEMMAP_H
kdsProcPtr mmRegionRegister;
kdsProcPtr mmRegionLookup;
kdsProcPtr mmPage;
kdsProcPtr mmArea;
kdsProcPtr mmAlloc;
kdsProcPtr mmChunked;
kdsProcPtr mmLock;
kdsProcPtr mmUnlock;
#endif
#ifndef __BLOCMAN_H
kdsClient* blocmanPagingClient;
#endif
#ifndef __USERCOPY_H
kdsProcPtr userAddress;
#endif
#ifndef __SFSMAP_H
kdsProcPtr _sfsOpen;
kdsProcPtr _sfsClose;
kdsProcPtr _sfsMap;
kdsProcPtr _sfsList;
kdefInit sfs_server_start;
#endif
#ifndef __KALLOC_H
kdsProcPtr kalloc;
kdsProcPtr kealloc;
kdsProcPtr kfree;
kdsProcPtr kmRegister;
kdsProcPtr kmSetFull;
#endif
#ifndef __INTERRPT_H
kdsProcPtr irqRemoveHandler;
kdsProcPtr irqSetHandler;
kdsProcPtr irqDumpState;
kdsProcPtr irqInstallHandler;
kdsProcPtr irqInstallTask;
#endif
#ifndef __ERRLOG_H
extern void * uptime;
kdefInit _logOpen;
kdsProcPtr _log;
kdsProcPtr _bt;
kdsProcPtr _logSetLevel;
kdsProcPtr _logGetLevel;
kdsClient* logClient;
kdsProcPtr log;
#endif
#ifndef __DISPLAY_H
extern void * banners;
kdsProcPtr kprint;
kdsProcPtr kprintc;
kdsProcPtr kprints;
#endif
#ifndef __DEBUG_H
extern void * DbStk;
extern void * DbNam;
extern void * DbMsk;
extern void * DbLvl;
extern void * DbPid;
kdsProcPtr enter;
kdsProcPtr leave;
kdsProcPtr intleave;
kdsProcPtr sign;
kdsProcPtr anykey;
kdsProcPtr error;
kdsProcPtr fatal;
#endif
#ifndef __SERVICES_H
extern void * Sapi;
extern void * Sptr;
extern void * lzSystem;
kdsProcPtr _modload;
kdsProcPtr _modremove;
extern void * smallBox;
extern void * bigBox;
extern void * kdsMain;
extern void * kds_all_functions;
extern void * defaultPolicy;
extern void * AllConsoles;
kdefInit _dspOpen;
kdsProcPtr _printbox;
kdsProcPtr _printarea;
kdsProcPtr _printhline;
kdsProcPtr _printvline;
kdsProcPtr _print;
kdsProcPtr _set_banner;
kdsProcPtr _nfoReg;
kdsProcPtr _nfoAction;
kdsProcPtr _nfoUnregister;
kdsProcPtr _nfoTest;
kdsClient* sys_filesClient;
#endif

/* datas */




kdefClient define_clients[]={
{service:"sys.scheduler", interface:"default", &SchedulerClient, {NULL}}
,
{service:"sys.paging", interface:"blocman", &blocmanPagingClient, {NULL}},
{service:"sys.error", interface:"log", &logClient, {NULL}},
{service:"sys.files", interface:"map", &sys_filesClient, {NULL}},{}};
kdefImplement microKernel_sys_showinfo_implements[]={{{name:"basic"},  4,{{id:{name:"register"},proc:_nfoReg},{id:{name:"setAction"},proc:_nfoAction},{id:{name:"unregister"},proc:_nfoUnregister},{id:{name:"test"},proc:_nfoTest}}}
,{}};
kdefImplement microkernel_display_implements[]={{{name:"banner"},  1,{{id:{name:"set"},proc:_set_banner}}},
{{name:"box"},  5,{{id:{name:"printbox"},proc:_printbox},{id:{name:"printarea"},proc:_printarea},{id:{name:"printhline"},proc:_printhline},{id:{name:"printvline"},proc:_printvline},{id:{name:"print"},proc:_print}}}
,{}};
kdefImplement microKernel_sys_kds_implements[]={{{name:"module"},  2,{{id:{name:"load"},proc:_modload},{id:{name:"remove"},proc:_modremove}}}
,{}};
kdefImplement microKernel_sys_error_implements[]={{{name:"log"},  4,{{id:{name:"log"},proc:_log},{id:{name:"backtrace"},proc:_bt},{id:{name:"setLevel"},proc:_logSetLevel},{id:{name:"getLevel"},proc:_logGetLevel}}}
,{}};
kdefImplement sfs_boot_dir_sys_files_implements[]={{{name:"map"},  4,{{id:{name:"open"},proc:_sfsOpen},{id:{name:"close"},proc:_sfsClose},{id:{name:"map"},proc:_sfsMap},{id:{name:"list"},proc:_sfsList}}}
,{}};
kdefImplement pager1_sys_paging_implements[]={{{name:"table"},  5,{{id:{name:"new"},proc:_pgNewTable},{id:{name:"free"},proc:_pgFreeTable},{id:{name:"map"},proc:_pgMapTable},{id:{name:"unmap"},proc:_pgUnmapTable},{id:{name:"init"},proc:_pgInitTable}}},
{{name:"zone"},  6,{{id:{name:"check"},proc:pg_check},{id:{name:"give"},proc:pg_give},{id:{name:"take"},proc:pg_take},{id:{name:"get"},proc:_pgGetZone},{id:{name:"free"},proc:_pgFreeZone},{id:{name:"big"},proc:_pgBigZone}}}
,{}};
kdefImplement default_scheduler_sys_scheduler_implements[]={{{name:"default"},  3,{{id:{name:"activate"},proc:_activate},{id:{name:"suspend"},proc:_defaultSuspend},{id:{name:"resched"},proc:_defaultResched}}}
,{}};
kdefImplement not_implemented_sys_process_implements[]={{{name:"pidTable"},  4,{{id:{name:"newPid"},proc:procNoimp},{id:{name:"storeProcess"},proc:procNoimp},{id:{name:"enumerate"},proc:procNoimp},{id:{name:"lookup"},proc:procNoimp}}}
,{}};


kdefService define_services[]={{name:"display",policy:"default",2,{{"basic",NULL,{"print", NULL}},{"box","basic",{"printbox","printarea","printhline","printvline", NULL}},}},{name:"sys.showinfo",policy:"default",1,{{"basic",NULL,{"register","setAction","unregister","test", NULL}},}},{name:"sys.paging",policy:"default",3,{{"blocman",NULL,{"check","give","take", NULL}},{"table",NULL,{"new","free","map","unmap","init", NULL}},{"zone","blocman",{"get","free","big", NULL}},}},{name:"sys.kds",policy:"default",1,{{"module",NULL,{"load","remove", NULL}},}},{name:"sys.error",policy:"default",1,{{"log",NULL,{"log","backtrace","setLevel","getLevel", NULL}},}},{name:"sys.scheduler",policy:"default",1,{{"default",NULL,{"activate","suspend","resched", NULL}},}},{name:"sys.files",policy:"default",1,{{"map",NULL,{"open","close","map","list", NULL}},}},{name:"sys.process",policy:"default",1,{{"pidTable",NULL,{"newPid","storeProcess","enumerate","lookup", NULL}},}},{}};

kdefSyms export_symbols[]={{KDSX_GROUP,"system.policy",NULL},
{KDSX_SYMBOL,"default",&defaultPolicy},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"services-var",NULL},
{KDSX_GROUP,"display",NULL},
{KDSX_SYMBOL,"smallBox",&smallBox},
{KDSX_SYMBOL,"bigBox",&bigBox},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_GROUP,"sys",NULL},
{KDSX_GROUP,"kds",NULL},
{KDSX_SYMBOL,"root",&kdsMain},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_ENDGROUP,NULL,NULL}
,
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_GROUP,"ksyms",NULL},
{KDSX_SYMBOL,"kds-all",&kds_all_functions},
{KDSX_ENDGROUP,NULL,NULL}
,{KDSX_GROUP,"ksyms",NULL},
{KDSX_SYMBOL,"SOSapi",&Sapi},
{KDSX_SYMBOL,"SOSptr",&Sptr},
{KDSX_GROUP,"core",NULL},
{KDSX_SYMBOL,"lzSystem",&lzSystem},
{KDSX_ENDGROUP,NULL,NULL}
,
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms",NULL},
{KDSX_SYMBOL,"enter",enter},
{KDSX_SYMBOL,"leave",leave},
{KDSX_SYMBOL,"intleave",intleave},
{KDSX_SYMBOL,"sign",sign},
{KDSX_SYMBOL,"anykey",anykey},
{KDSX_SYMBOL,"error",error},
{KDSX_SYMBOL,"fatal",fatal},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms.debug",NULL},
{KDSX_SYMBOL,"stack",&DbStk},
{KDSX_SYMBOL,"names",&DbNam},
{KDSX_SYMBOL,"mask",&DbMsk},
{KDSX_SYMBOL,"level",&DbLvl},
{KDSX_SYMBOL,"pid",&DbPid},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms",NULL},
{KDSX_SYMBOL,"kprint",kprint},
{KDSX_SYMBOL,"kprintc",kprintc},
{KDSX_SYMBOL,"kprints",kprints},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_SYMBOL,"services-var.display.banners",&banners},{KDSX_SYMBOL,"ksyms.log",log},{KDSX_SYMBOL,"system.uptime",&uptime},{KDSX_GROUP,"ksyms",NULL},
{KDSX_SYMBOL,"irqRemoveHandler",irqRemoveHandler},
{KDSX_SYMBOL,"irqSetHandler",irqSetHandler},
{KDSX_SYMBOL,"irqDumpState",irqDumpState},
{KDSX_SYMBOL,"irqInstallHandler",irqInstallHandler},
{KDSX_SYMBOL,"irqInstallTask",irqInstallTask},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms",NULL},
{KDSX_SYMBOL,"kalloc",kalloc},
{KDSX_SYMBOL,"kealloc",kealloc},
{KDSX_SYMBOL,"kfree",kfree},
{KDSX_SYMBOL,"kmRegister",kmRegister},
{KDSX_SYMBOL,"kmSetFull",kmSetFull},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms",NULL},
{KDSX_SYMBOL,"userAddress",userAddress},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms.memregion",NULL},
{KDSX_SYMBOL,"register",mmRegionRegister},
{KDSX_SYMBOL,"lookup",mmRegionLookup},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_GROUP,"ksyms",NULL},
{KDSX_SYMBOL,"mmPage",mmPage},
{KDSX_SYMBOL,"mmArea",mmArea},
{KDSX_SYMBOL,"mmAlloc",mmAlloc},
{KDSX_SYMBOL,"mmChunked",mmChunked},
{KDSX_SYMBOL,"mmLock",mmLock},
{KDSX_SYMBOL,"mmUnlock",mmUnlock},
{KDSX_ENDGROUP,NULL,NULL}
,{KDSX_GROUP,"ksyms",NULL},
{KDSX_SYMBOL,"moCompare",moCompare},
{KDSX_SYMBOL,"moRegisterClass",moRegisterClass},
{KDSX_SYMBOL,"moCloneClass",moCloneClassDescriptor},
{KDSX_SYMBOL,"moFindClass",moFindClass},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"services-var.sys.paging",NULL},
{KDSX_SYMBOL,"extraHandler",&pgExtraHandler},
{KDSX_SYMBOL,"pgGetFrame",pgGetFrame},
{KDSX_SYMBOL,"pgReleaseFrame",pgReleaseFrame},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms",NULL},
{KDSX_SYMBOL,"ppoRegister",ppoRegister},
{KDSX_SYMBOL,"ppoAlloc",ppoAlloc},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms.seg",NULL},
{KDSX_SYMBOL,"ldt",createLdt},
{KDSX_SYMBOL,"init",segTblInit},
{KDSX_SYMBOL,"getType",segGetType},
{KDSX_SYMBOL,"getBase",segGetBase},
{KDSX_SYMBOL,"getSize",segGetSize},
{KDSX_SYMBOL,"select",segSelect},
{KDSX_SYMBOL,"free",segFree},
{KDSX_SYMBOL,"lock",segLock},
{KDSX_SYMBOL,"unlock",segUnlock},
{KDSX_SYMBOL,"set",segSet},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"koLib.compare",NULL},
{KDSX_SYMBOL,"int",setIntCompare},
{KDSX_SYMBOL,"word",setWordCompare},
{KDSX_SYMBOL,"byte",setByteCompare},
{KDSX_SYMBOL,"string",setStrCompare},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"koLib.misc",NULL},
{KDSX_GROUP,"kRefTable",NULL},
{KDSX_SYMBOL,"CTOR",krt_new},
{KDSX_SYMBOL,"DTOR",krt_kill},
{KDSX_SYMBOL,"register",krtRegister},
{KDSX_SYMBOL,"unregister",krtUnregister},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"koLib.share",NULL},
{KDSX_GROUP,"kQueue",NULL},
{KDSX_SYMBOL,"CTOR",kmsgNew},
{KDSX_SYMBOL,"DTOR",kmsgKill},
{KDSX_SYMBOL,"get",kmsgGet},
{KDSX_SYMBOL,"put",kmsgPut},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"koLib.share",NULL},
{KDSX_SYMBOL,"read-write",&rwclass},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"koLib.share",NULL},
{KDSX_GROUP,"kSemaphore",NULL},
{KDSX_SYMBOL,"wait",ksemWait},
{KDSX_SYMBOL,"try",ksemTry},
{KDSX_SYMBOL,"signal",ksemSignal},
{KDSX_SYMBOL,"CTOR",ksemNew},
{KDSX_SYMBOL,"DTOR",ksemKill},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"koLib.set",NULL},
{KDSX_SYMBOL,"avl",&setAvlClass},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"koLib.string",NULL},
{KDSX_SYMBOL,"strcmp",strcmp},
{KDSX_SYMBOL,"strncmp",strncmp},
{KDSX_SYMBOL,"strcpy",strcpy},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms.kds",NULL},
{KDSX_SYMBOL,"send",kdsSend},
{KDSX_SYMBOL,"addClient",kdsAddClient},
{KDSX_SYMBOL,"unregisterClient",kdsUnregisterClient},
{KDSX_SYMBOL,"invoque",kdsInvoque},
{KDSX_SYMBOL,"lock",kdsLock},
{KDSX_SYMBOL,"unlock",kdsUnlock},
{KDSX_SYMBOL,"register",kdsRegister},
{KDSX_SYMBOL,"unregister",kdsUnregister},
{KDSX_SYMBOL,"lookup",kdsLookup},
{KDSX_SYMBOL,"rlookup",kdsRLookup},
{KDSX_SYMBOL,"update",kdsUpdate},
{KDSX_SYMBOL,"findpath",kdsFindPath},
{KDSX_SYMBOL,"intern",kdsIntern},
{KDSX_SYMBOL,"validate",kdsValidate},
{KDSX_SYMBOL,"discard",kdsDiscard},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms.thread",NULL},
{KDSX_SYMBOL,"dispatchNext",dispatchNext},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"services-var.sys.scheduler",NULL},
{KDSX_GROUP,"dispatchers",NULL},
{KDSX_SYMBOL,"CPU0",&sysDispatcher},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_SYMBOL,"cpuCount",&cpuCount},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_SYMBOL,"ksyms.sysProcess",&sysProcess},{KDSX_GROUP,"ksyms",NULL},
{KDSX_SYMBOL,"procRegisterJob",procRegisterJob},
{KDSX_SYMBOL,"procPostJob",procPostJob},
{KDSX_SYMBOL,"procWaitJobs",procWaitJobs},
{KDSX_SYMBOL,"procUnregisterJob",procUnregisterJob},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"system.templates",NULL},
{KDSX_GROUP,"thread",NULL},
{KDSX_SYMBOL,"kernal",_defaultThreadCtor},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_GROUP,"queue",NULL},
{KDSX_SYMBOL,"default",_defaultQueueCtor},
{KDSX_ENDGROUP,NULL,NULL}
,
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"ksyms.thread",NULL},
{KDSX_SYMBOL,"context",threadContext},
{KDSX_SYMBOL,"create",threadCreate},
{KDSX_SYMBOL,"shield",threadShield},
{KDSX_SYMBOL,"unshield",threadUnshield},
{KDSX_SYMBOL,"kill",threadKill},
{KDSX_SYMBOL,"terminate",threadTerminate},
{KDSX_ENDGROUP,NULL,NULL},{}};

kdefServer export_servers[]={{id:{name:"not-implemented"},service:{name:"sys.process"}, imps:not_implemented_sys_process_implements}
,{id:{name:"default-scheduler"},service:{name:"sys.scheduler"}, imps:default_scheduler_sys_scheduler_implements}
,{id:{name:"pager1"},service:{name:"sys.paging"},
  imps:pager1_sys_paging_implements}
,{id:{name:"sfs-boot-dir"},service:{name:"sys.files"},
 open:sfs_server_start, imps:sfs_boot_dir_sys_files_implements}
,{id:{name:"microKernel"},service:{name:"sys.error"},open:_logOpen,
  imps:microKernel_sys_error_implements}
,{id:{name:"microKernel"},service:{name:"sys.kds"}, imps:microKernel_sys_kds_implements}
,{id:{name:"microkernel"},service:{name:"display"},private:&AllConsoles,
 open:_dspOpen,
 
  imps:microkernel_display_implements}
,{id:{name:"microKernel"},service:{name:"sys.showinfo"}, imps:microKernel_sys_showinfo_implements}
,{}};