#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __EST_H
extern void * oldhello;
extern void * oldbye;
extern void * hello;
extern void * bye;
kdsClient* cDebug;
extern void * x;
kdefInit _open;
kdefInit _close;
kdsProcPtr _hello;
kdsProcPtr _bye;
#endif

/* datas */



extern kdefService define_services[];
extern kdefSyms export_symbols[];
extern kdefServer export_servers[];
extern kdefClient define_clients[];
kdefModule moduleLinkInfos={
magic:{'K','M','O','D'},
svc:define_services,
syms:export_symbols,
srv:export_servers,
clients:define_clients
};

kdefClient define_clients[]={
{service:"debug", interface:"default", &cDebug, {NULL}}
,{}};
kdefImplement test_hello_implements[]={{{name:"default"},2,{{id:{name:"hello"},proc:_hello},{id:{name:"bye"},proc:_bye}}}
};


kdefService define_services[]={{name:"hello",policy:"default",1,{{"default",NULL,{"hello","bye", NULL}},}},{}};

kdefSyms export_symbols[]={{KDSX_GROUP,"interfaces.hello",NULL},
{KDSX_IMPORT,"hello",&oldhello},
{KDSX_IMPORT,"bye",&oldbye},
{KDSX_SYMBOL,"hello",&hello},
{KDSX_SYMBOL,"bye",&bye},
{KDSX_ENDGROUP,NULL,NULL}
,{}};

kdefServer export_servers[]={{id:{name:"test"},service:{name:"hello"},private:&x,
 open:_open,
 close:_close,
  imps:test_hello_implements}
,{}};