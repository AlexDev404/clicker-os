#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __PACE_H
extern void * procPostJob;
extern void * procRegisterJob;
kdsProcPtr virtualCopyTable;
kdsProcPtr discardTable;
#endif
#ifndef __GCOUNT_H
extern void * _Sapi;
extern void * _Sptr;
kdsProcPtr pgCount;
extern void * pgExtraHandler;
extern void * pgGetFrame;
extern void * pgReleaseFrame;
#endif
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
#ifndef __AGER__H
extern void * pgGetFrame;
extern void * pgReleaseFrame;
extern void * segFree;
extern void * ppoAlloc;
extern void * ppoRegister;
extern void * moCloneMemoryClass;
kdsProcPtr _pgClusterNew;
kdsProcPtr _pgClusterKill;
kdsProcPtr _pgClusterGet;
kdsProcPtr _pgClusterFree;
kdsProcPtr _pgClusterRegion;
kdsProcPtr _pgClusterSetMode;
kdsProcPtr pfvMap;
kdsProcPtr pfvUnmap;
kdsProcPtr spaceCtor;
kdsProcPtr spaceDtor;
kdsProcPtr spaceSearch;
kdsClient* pidClient;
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
{service:"sys.process", interface:"pidTable", &pidClient, {NULL}},{}};
kdefImplement pager_II_sys_paging_implements[]={{{name:"spaces"},  3,{{id:{name:"new"},proc:spaceCtor},{id:{name:"kill"},proc:spaceDtor},{id:{name:"search"},proc:spaceSearch}}},
{{name:"frameViewer"},  2,{{id:{name:"map"},proc:pfvMap},{id:{name:"unmap"},proc:pfvUnmap}}},
{{name:"cluster"},  6,{{id:{name:"new"},proc:_pgClusterNew},{id:{name:"kill"},proc:_pgClusterKill},{id:{name:"get"},proc:_pgClusterGet},{id:{name:"free"},proc:_pgClusterFree},{id:{name:"region"},proc:_pgClusterRegion},{id:{name:"setmode"},proc:_pgClusterSetMode}}}
,{}};


kdefService define_services[]={{name:"sys.paging",policy:"default",3,{{"cluster",NULL,{"new","kill","get","free","region","setmode", NULL}},{"frameViewer",NULL,{"map","unmap", NULL}},{"spaces",NULL,{"new","kill","search", NULL}},}},{}};

kdefSyms export_symbols[]={{KDSX_GROUP,"ksyms",NULL},
{KDSX_IMPORT,"ppoAlloc",&ppoAlloc},
{KDSX_IMPORT,"ppoRegister",&ppoRegister},
{KDSX_IMPORT,"moCloneClass",&moCloneMemoryClass},
{KDSX_ENDGROUP,NULL,NULL},{KDSX_GROUP,"services-var.sys.paging",NULL},
{KDSX_IMPORT,"pgGetFrame",&pgGetFrame},
{KDSX_IMPORT,"pgReleaseFrame",&pgReleaseFrame},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_IMPORT,"ksyms.seg.free",&segFree},{KDSX_GROUP,"ksyms",NULL},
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
,{KDSX_GROUP,"ksyms",NULL},
{KDSX_IMPORT,"SOSapi",&_Sapi},
{KDSX_IMPORT,"SOSptr",&_Sptr},
{KDSX_SYMBOL,"pgCount",pgCount},
{KDSX_ENDGROUP,NULL,NULL},
{KDSX_GROUP,"services-var.sys.paging",NULL},
{KDSX_IMPORT,"extraHandler",&pgExtraHandler},
{KDSX_IMPORT,"pgGetFrame",&pgGetFrame},
{KDSX_IMPORT,"pgReleaseFrame",&pgReleaseFrame},
{KDSX_ENDGROUP,NULL,NULL}
,{KDSX_GROUP,"ksyms",NULL},
{KDSX_IMPORT,"procPostJob",&procPostJob},
{KDSX_IMPORT,"procRegisterJob",&procRegisterJob},
{KDSX_SYMBOL,"pgVirtualCopyTable",virtualCopyTable},
{KDSX_SYMBOL,"pgDiscardTable",discardTable},
{KDSX_ENDGROUP,NULL,NULL},{}};

kdefServer export_servers[]={{id:{name:"pager II"},service:{name:"sys.paging"},
 
  imps:pager_II_sys_paging_implements}
,{}};