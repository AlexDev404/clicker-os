/* -- slang -- */
/********************************************************************
 ** Décrit les services fournis et utilisés par le micronoyau      **
 **----------------------------------------------------------------**
 ** - Display avancé (box)                                         **
 ** - Gestion de la mémoire (paging minimal)                       **
 ** - gestion des objets-mémoire                                   **
 **----------------------------------------------------------------**
 ** Initial Release : pype 9.2.1                                   **
 ** Last Change : pype 7.3.1 : sys.showinfo server                 **
 **               pype 18.3.1: sys.error:log client                **
 ** pype 01.05.01 : temp_memmap free pages as "USRFREE" instead SYS**
 ** pype 23.02.02 : new memmap.c interface.                        **
 ********************************************************************/
//#define __NO_DEBUG__
#define __NO_METHODS_IMPORT__
#include <sys/global.h>

#include <sys/showinfo.h>
#include <sys/svcstruc.h>
#include <sys/kds.h>
#include <api/paging.h>

#include <slang.h>
#include <sys/error.h>
#include <sys/sos.h>

//------------------------------------------------------------------
// KOLIB
//------------------------------------------------------------------

//------------------------------------------------------------------
//! Service KDS
//------------------------------------------------------------------
symbols
group("ksyms")
     export("SOSapi") extern struct SOSapi Sapi;
     export("SOSptr") extern struct SOSptr Sptr;
group("core")
     export("lzSystem") extern struct lzObject lzSystem;
end
end
end

server("microKernel","sys.kds")
     implements("module-x")
method ("load") _modload(void *s,register kdsModLoadMsg *m) {
  return modLoad(m->name,NULL)?KDSE_OK:errno;
}

method ("remove") _modremove(void *s, register kdsModLoadMsg *m) {
  return modRemove(m->name)?KDSE_OK:errno;
}

method ("load-x") _modload_x(void *s, register kdsModLoadXMsg *m) {
  if (m->result=modLoad(m->name,m->target)) return KDSE_OK;
  else return errno;
}
end
end

     
//------------------------------------------------------------------
//! Service D'affichage étendu
//------------------------------------------------------------------
extern struct nfoStatus nfoState;
extern console debugCon;
extern console banners[];

symbols
group("services-var")
     group("display")
     extern export("smallBox") dspBoxPattern smallBox;
     extern export("bigBox") dspBoxPattern bigBox;
     end
     /*     group("sys")
	    group("kds")
	    //     extern export("root") kdsNamer *kdsMain;
	    end
	    end*/
end
group("ksyms")
     export("kds-all") kdsProcPtr *kds_all_functions[]={
       (kdsProcPtr*)kdsSend,(kdsProcPtr*)kdsAddClient,
       (kdsProcPtr*)kdsUnregisterClient,(kdsProcPtr*)kdsInvoque,
       (kdsProcPtr*)kdsLock,(kdsProcPtr*)kdsUnlock,
       (kdsProcPtr*)kdsRegister,(kdsProcPtr*) kdsUnregister,
       (kdsProcPtr*)kdsLookup,(kdsProcPtr*)kdsRLookup,
       (kdsProcPtr*)kdsUpdate,(kdsProcPtr*) kdsFindPath,
       (kdsProcPtr*)kdsIntern,(kdsProcPtr*)kdsValidate,(kdsProcPtr*)kdsDiscard
     };
     end
end

//==================================================================
// Methods for default memmap service.
//==================================================================

temp_memmap_check(void *s, register pgCheckMessage *m)
{
  enter(DBMEM|DBPROC|DBMISC,"temp::check");
  sign("checking %x",m->pos);
  mmPage(m->pos,MM_USED,MM_UNKNOWN);
  leave();
}

temp_memmap_give(void *s, register pgGiveMessage *m)
{
  enter(DBMEM|DBPROC|DBMISC,"temp::give");
  if (m->size<=0) {
    sign(KWARNING "ignored request for a 0 page area");
    anykey(); leave(); return;
  }
  if (m->size>16) anykey();
  mmArea(m->pos, m->size, MM_FREE,MM_UNKNOWN);

  leave();
}

temp_memmap_take(void *s,register pgTakeMessage *m)
{
  enter(DBMEM|DBPROC|DBMISC,"temp::take");
  sign("taking %i pages from %x\n",m->size,m->pos);
  if (m->size>16) anykey();
  if (m->size<=0) {
    sign(KWARNING "ignored request for a 0 page area");
    anykey();leave(); return;
  }
  mmArea(m->pos,m->size,MM_USED,MM_UNKNOWN);

  leave();
}


/*-------------------------------------------------------------------
  service management: "system.policy.defaults"
  the default policy always uses the last registered server and
  supports no server-private data.
  -------------------------------------------------------------------*/
#ifndef __KDS_SERVER_INSTANCE__
static kdsImplement* _defSendMsg(koList *ilist, void *msg, int no, void **tgt)
{
  enter(DBKDS|DBMISC,"DefaultPolicy::sendMessage");
  anykey();
  if (tgt) *tgt=NULL;
  return xleave(kdsImplement*,((ilist)?ilist->data:NULL));
}
#else
static kdsImplement* _defSendMsg(koList *ilist, void *msg, void **tgt, void **next)
{
  enter(DBKDS|DBMISC,"DefaultPolicy::sendMessage");
  anykey();
  if (tgt) *tgt=NULL;
  if (next) *next=NULL;
  return xleave(kdsImplement*,((ilist)?ilist->data:NULL));
}
#endif

static koList* _defInsert(koList *ilist, kdsImplement *item)
{
  kdsClient *c;
  enter(DBKDS|DBMISC,"DefaultPolicy::insert");
  anykey();
  if (ilist) {
    kdsImplement *imp=(kdsImplement*)ilist->data;
    sign("sleeping old server\n");
    anykey();
    imp->server->sleep(imp);
    sign("sending update to clients");
    for (c=imp->clients;c;c=c->next) {

      c->stat=KDSC_UPDATE;
      sign(".");
    }
    ((kdsImplement*)ilist->data)->clients=NULL;
    sign("done\n");
  }
  return xleave(koList*,lCons(item,ilist));
}

static koList* _defRemove(koList *ilist, kdsImplement *item)
{
  koList *p, *q;
  enter(DBKDS|DBMISC,"DefaultPolicy::remove");
  sign("searching");
  for (p=ilist,q=NULL;p && p->data!=item;q=p,p=p->next)
    sign(".");
  sign("done\n");
  anykey();

  if (p) {
    kdsImplement *i=(kdsImplement*)p->data;
    kdsClient *x;
    sign("making server \"%s\"asleep\n",i->server->name);
    anykey();
    i->server->sleep(i);
    sign("sending update message to clients");
    for (x=i->clients; x; x=x->next) {
      x->stat=KDSC_UPDATE;
      sign(".");
    }
    if (q) q->next=p->next;
    else {
      ilist=p->next;
      if (p->next) {
	i=(kdsImplement*) p->next->data;
	i->server->wakeup(i);
      }
    }
  }
  anykey();
  return xleave(koList*,ilist);
}

static kdsImplement* _defSelect(koList *ilist)
{
  enter(DBMISC|DBKDS,"DefaultPolicy::select");
  anykey();
  return xleave(kdsImplement*,(ilist?ilist->data:NULL));
}


symbols
group("system.policy")
     export("default") kdsPolicy defaultPolicy={
       _defSendMsg,_defInsert,_defRemove,_defSelect
     };
end
end

//==================================================================
// client initial pour "services.sys.paging:blocman" (memmap)
//==================================================================

kdsProcPtr* memmapInitMethods[]={
  NULL,
  (kdsProcPtr*) temp_memmap_check,
  (kdsProcPtr*) temp_memmap_give,
  (kdsProcPtr*) temp_memmap_take
};
kdsClient InitialBlocmanClient={
  stat:KDSC_OK,methods:memmapInitMethods
};

int _log(void *s, register logLogMsg *m);

kdsProcPtr* logMethods[]={
  NULL,
  (kdsProcPtr*) _log,
  NULL,
};

//----------------------------------------------------------------
// Client initial pour Log
//----------------------------------------------------------------

kdsClient initialLogClient={
  stat:KDSC_OK,methods:logMethods
};


server("microkernel","display")
_private_ console* AllConsoles[4];
 _open_ _dspOpen() {
       AllConsoles[3]=&(nfoState.con);
       AllConsoles[1]=&debugCon;
     }

implements("box")
     method("printbox")
_printbox(void *s, dspPrintBoxMsg *msg)
{
  register dspPrintBoxMsg *m=msg;
  printbox(m->con,m->x,m->y,m->w,m->h,&(m->pattern));
}

method("printarea")
_printarea(void *s, register dspAreaMsg *m)
{
  printarea(m->con,&(m->area));
}

method("printhline")
_printhline(void *s, register dspHlineMsg *m)
{
  printhline(m->con,m->x,m->y,m->len,m->stx,m->etx,m->txt);
}

method("printvline")
_printvline(void *s, register dspHlineMsg *m)
{
  printvline(m->con,m->x,m->y,m->len,m->stx,m->etx,m->txt);
}

method("print")
_print(void *s,register dspPrintMsg *m)
{
  kprintc(m->con,m->txt);
}
end

implements("banner")
     method("set")
_set_banner(void *s,register dspPrintMsg *m)
{
  kprintc(banners+(int)m->con,m->txt);
}

end // implements (box)
end // server (display)

server("microKernel","sys.showinfo")
     implements("basic")
method("register") _nfoReg(void* s, register nfoRegisterMsg *m) {
  m->nb=nfoRegister(m->name,m->print);
}

method("setAction") _nfoAction(void *s, register nfoActionMsg *m) {
  nfoSetAction(m->key,m->action);
}

method("unregister") _nfoUnregister(void *s, register nfoRegisterMsg *m) {
  nfoUnregister(m->name,m->nb);
}

method("test") _nfoTest(void *s, register nfoRegisterMsg *m) {
  m->nb=nfoTest(m->nb);
}

end //implements
end //server sys.showinfo


client("sys.files","map") sys_filesClient;


service("sys.process","default")
     interface("pidTable",{"newPid","storeProcess","enumerate","lookup"});
end

service("display","default")
     interface("basic",{"print"});
     interface("box",{"printbox","printarea","printhline","printvline"})
     extends("basic");
end

service("sys.showinfo","default")
     interface("basic",{"register","setAction","unregister","test"});
end

service("sys.paging","default")
     interface("blocman",{"check","give","take"});
     interface("table",{"new","free","map","unmap","init"});
     interface("zone",{"get","free","big"}) extends("blocman");
end

service("sys.kds","default")
     interface("module",{"load","remove"});
     interface("module-x",{"load-x"}) extends("module");
end

service("sys.error","default")
     interface("log",{"log","backtrace","setLevel","getLevel"});
end

service("sys.scheduler","default")
     interface("default",{"activate","suspend","resched"});
     interface("events",{"event"}) extends("default");
end

service("sys.files","default")
     interface("map",{"open","close","map","list"});
end

service("sys.process","default")
     interface("pidTable",{"newPid","storeProcess","enumerate","lookup"});
end
