/* -- slang -- */
/********************************************************************
 ** Describes services provided by the microkernel.                **
 **----------------------------------------------------------------**
 ** - Advanced display (box interface)                             **
 ** - Memory management (minimal paging)                           **
 ** - memory objects management.                                   **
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


#define __SYS__SHOWINFO_BASIC_PREFIX(x) nfo_##x
#define __DISPLAY_BOX_PREFIX(x) print##x
#include <api/display.api>
#include <sys/svcstruc.h>
#include <sys/kds.h>

#define __SYS__PAGING_BLOCMAN_PREFIX(x) pgb##x
#include <api/kpaging.api>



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
     end // group ksyms.core
     end // group ksyms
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
  if ( (m->result=modLoad(m->name,m->target)) ) return KDSE_OK;
  else return errno;
}
end
end

     
//------------------------------------------------------------------
//! Service D'affichage ,Ai(Btendu
//------------------------------------------------------------------
extern struct nfoStatus nfoState;
extern console debugCon;
extern console banners[];

symbols
group("services-var")
     group("display")
     extern export("smallBox") dspBoxPattern smallBox;
     extern export("bigBox") dspBoxPattern bigBox;
     end // group dispplay

     /*     group("sys")
	    group("kds")
	    //     extern export("root") kdsNamer *kdsMain;
	    end
	    end*/

end // group services-var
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
end // group ksyms
end // symbols


symbols
group("system.policy")
     export("default") extern kdsPolicy defaultPolicy;
     export("update") extern kdsPolicy updatePolicy;
end
end


#define meth(iprefix, sprefix, name) kdsError sprefix##_##name(void *server, register struct iprefix##_##name##_msg *msg)


//==================================================================
// Methods for default memmap service.
//==================================================================
meth(pgb,temp_memmap,check)
     //kdsError temp_memmap_check(void *s, register pgCheckMessage *m)
{
  enter(DBMEM|DBPROC|DBMISC,"temp::check");
  sign("checking %x",msg->pos);
  mmPage(msg->pos,MM_USED,MM_UNKNOWN);
  return intleave(KDSE_OK);
}

meth(pgb,temp_memmap,give)
//kdsError temp_memmap_give(void *s, register pgGiveMessage *m)
{
  enter(DBMEM|DBPROC|DBMISC,"temp::give");
  if (msg->size<=0) {
    sign(KWARNING "ignored request for a 0 page area");
    anykey(); leave(); return KDSE_OK;
  }
  if (msg->size>16) anykey();
  mmArea(msg->pos, msg->size, MM_FREE,MM_UNKNOWN);

  return intleave(KDSE_OK);
}

meth(pgb,temp_memmap,take)
//kdsError temp_memmap_take(void *s,register pgTakeMessage *m)
{
  enter(DBMEM|DBPROC|DBMISC,"temp::take");
  sign("taking %i pages from %x\n",msg->size,msg->pos);
  if (msg->size>16) anykey();
  if (msg->size<=0) {
    sign(KWARNING "ignored request for a 0 page area");
    anykey();leave(); return KDSE_OK;
  }
  mmArea(msg->pos,msg->size,MM_USED,MM_UNKNOWN);

  return intleave(KDSE_OK);
}


//==================================================================
// initial client for "services.sys.paging:blocman" (memmap)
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

int _log(void *s, register struct log_log_msg *m);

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

console* AllConsoles[4];
server("microkernel","display")
 _open_ _dspOpen() {
       AllConsoles[3]=&(nfoState.con);
       AllConsoles[1]=&debugCon;
       return SUCCESS;
     }

implements("box")
     method("box")
_printbox(void *s, register struct print_box_msg *m)
{
  printbox(m->con,m->x,m->y,m->w,m->h,&(m->pattern));
  return KDSE_OK;
}

method("area")
     _printarea(void *s, register struct print_area_msg *m)
{
  printarea(m->con,&(m->area));
  return KDSE_OK;
}

method("hline")
     _printhline(void *s, register struct print_hline_msg *m)
{
  printhline(m->con,m->x,m->y,m->len,m->stx,m->etx,m->txt);
  return KDSE_OK;
}

method("vline")
     _printvline(void *s, register struct print_vline_msg *m)
{
  printvline(m->con,m->x,m->y,m->len,m->stx,m->etx,m->txt);
  return KDSE_OK;
}

method("str")
     _print(void *s,register struct display_basic_str_msg *m)
{
  kprintc(m->con,m->txt);
  return KDSE_OK;
}
end

implements("banner")
     method("set")
_set_banner(void *s,register struct display_banner_set_msg *m)
{
  kprintc(banners+(int)m->con,m->txt);
  return KDSE_OK;
}

end // implements (box)
end // server (display)

server("microKernel","sys.showinfo")
     implements("basic")
method("register") _nfoReg(void* s, register struct nfo__register_msg *m) {
  m->nb=nfoRegister(m->name,m->print);
  return KDSE_OK;
}

method("setAction") _nfoAction(void *s, register struct nfo__setAction_msg *m) {
  nfoSetAction(m->key,m->action);
  return KDSE_OK;
}

method("unregister") _nfoUnregister(void *s, register struct nfo__unregister_msg *m) {
  nfoUnregister(m->name,m->nb);
  return KDSE_OK;
}

method("test") _nfoTest(void *s, register struct nfo__test_msg *m) {
  m->nb=nfoTest(m->nb);
  return KDSE_OK;
}

end //implements
end //server sys.showinfo


client("sys.files","map") sys_filesClient;
client("sys.paging","zero") pgZeroClient;


service("sys.process","default")
     interface("pidTable",{"newPid","storeProcess","enumerate","lookup"});
end

service("display","default")
     interface("basic",{"str"});
     interface("box",{"box","area","hline","vline"})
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
     interface("log",{"log","backtrace","actionDiscarded","actionCancelled"});
     interface("logcontrol",{"setLevel","getLevel"});
end

service("sys.scheduler","default")
     interface("default",{"activate","suspendAny","resched"});
     interface("events",{"event"}) extends("default");
end

service("sys.files","default")
     interface("map",{"open","close","map","list"});
end

service("sys.process","default")
     interface("pidTable",{"newPid","storeProcess","enumerate","lookup"});
end
