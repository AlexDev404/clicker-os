#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>
/* declarations */
#ifndef __EST_H
extern void * x;
kdefInit HelloOpen;
kdefInit HelloClose;
kdsProcPtr _hello;
kdsProcPtr _bye;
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



kdefClient define_clients[]={{}};
kdefImplement test_hello_implements[]={{{name:"default"},  2,{{id:{name:"hello"},proc:_hello},{id:{name:"bye"},proc:_bye}}}
,{}};


kdefService define_services[]={{name:"hello",policy:"default",1,{{"default",NULL,{"hello","bye", NULL}},}},{}};

kdefSyms export_symbols[]={{}};

kdefServer export_servers[]={{id:{name:"test"},service:{name:"hello"},private:&x,
 open:HelloOpen,
 close:HelloClose,
  imps:test_hello_implements},/*<-*/
{}};