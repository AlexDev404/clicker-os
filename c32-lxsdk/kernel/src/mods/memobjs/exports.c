#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __YSTACK_H
extern void * pgCopyTable;
extern void * pgDiscardTable;
extern void * pgGetFrame;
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
#ifndef __OMMON_H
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
{service:"sys.error", interface:"log", &logClient, {NULL}}
,
{service:"sys.paging", interface:"table", &pgTableClient, {NULL}},
{service:"sys.paging", interface:"zone", &pgZoneClient, {NULL}},
{service:"sys.paging", interface:"cluster", &clusterClient, {NULL}},{}};


kdefService define_services[]={{}};

kdefSyms export_symbols[]={{KDSX_GROUP,"ksyms",NULL},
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
,{KDSX_IMPORT,"ksyms.pgCopyTable",&pgCopyTable},
{KDSX_IMPORT,"ksyms.pgDiscardTable",&pgDiscardTable},
{KDSX_IMPORT,"services-var.sys.paging.pgGetFrame",&pgGetFrame},{}};

kdefServer export_servers[]={{}};