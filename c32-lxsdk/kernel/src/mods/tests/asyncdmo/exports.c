#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __DEFAULT_H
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
kdsClient* logClient;
#endif
#ifndef __SYNC__H
extern void * myThread;
extern void * myQueue;
kdsProcPtr __cv;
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
,{}};
kdefImplement async_test_test_implements[]={{{name:"check"},  1,{{id:{name:"video"},proc:__cv}}}
,{}};


kdefService define_services[]={{name:"test",policy:"default",1,{{"check",NULL,{"video", NULL}},}},{}};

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
{KDSX_IMPORT,"kds-all",&kds_all_functions},
{KDSX_ENDGROUP,NULL,NULL},{}};

kdefServer export_servers[]={{id:{name:"async-test"},service:{name:"test"},thread_name:"kernal",thread_target:(struct kThread**)&myThread,
 queue_name:"default",queue_target:(struct kQueue**)&myQueue,
  imps:async_test_test_implements}
,{}};