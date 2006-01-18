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
@plugin "symbols.pl","client.pl"
#define __NO_METHODS_IMPORT__
#include <sys/global.h>

using "sys.showinfo":basic as _nfo;
using "display":box as _print;
using "display":banner as _banner;
using "sys.paging":blocman as pgb;
using "sys.kds":modulex as _mod;
using "sys.error":log as log;

client "sys.paging":zero as pgz;

#include <sys/kds.h>
#include <sys/error.h>
#include <sys/sos.h>

//------------------------------------------------------------------
// KOLIB
//------------------------------------------------------------------

//------------------------------------------------------------------
//! Service KDS
//------------------------------------------------------------------

group "ksyms" {
  extern struct SOSapi export("SOSapi") Sapi;
  extern struct SOSptr export("SOSptr") Sptr;
  group "core" {
    extern struct lzObject export("lzSystem") lzSystem;
    void public farCall(unsigned, unsigned short);
    void public farJmp(unsigned, unsigned short);
  }
}

server "sys.kds" {
  implements modulex {
    method load(void *s, message m) {
      return modLoad(m->name,NULL)?KDSE_OK:errno;
    }
    method remove(void *s, message m) {
      return modRemove(m->name)?KDSE_OK:errno;
    }

    method loadx(void *s, message m) {
      if ( (m->result=modLoad(m->name,m->target)) ) return KDSE_OK;
      else return errno?errno:-1;
    }
  }
}

     
//------------------------------------------------------------------
//! extended display services
//------------------------------------------------------------------
extern struct nfoStatus nfoState;
extern console debugCon;
extern console banners[];

group "services-var" {
  group "display" {
     extern dspBoxPattern public smallBox;
     extern dspBoxPattern public bigBox;
  }
}
group "ksyms" {
  kdsProcPtr* export("kds-all") kds_all_functions[]={
    (kdsProcPtr*)kdsSend,(kdsProcPtr*)kdsAddClient,
    (kdsProcPtr*)kdsUnregisterClient,(kdsProcPtr*)kdsInvoque,
    (kdsProcPtr*)kdsLock,(kdsProcPtr*)kdsUnlock,
    (kdsProcPtr*)kdsRegister,(kdsProcPtr*) kdsUnregister,
    (kdsProcPtr*)kdsLookup,(kdsProcPtr*)kdsRLookup,
    (kdsProcPtr*)kdsUpdate,(kdsProcPtr*) kdsFindPath,
    (kdsProcPtr*)kdsIntern,(kdsProcPtr*)kdsValidate,(kdsProcPtr*)kdsDiscard,
    (kdsProcPtr*)kdsClientRefresh,
  };
}


group "system.policy" {
  extern kdsPolicy export("default") defaultPolicy;
  extern kdsPolicy export("update") updatePolicy;
  extern kdsPolicy export("broadcast") broadcastPolicy;
  extern kdsPolicy export("stateful") statefulPolicy;
}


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

void fakeaccess(struct rwStatus *rws) 
{
  /** this is just a function doing nothing to allow operation
   *  on the fake interface ;)
   */
}

struct rwshare_class fakeclass={
  readProlog: fakeaccess,
  readEpilog: fakeaccess,
  writeProlog: fakeaccess,
  writeEpilog: fakeaccess,
};

kdsInterface fakeInterface={
  sharer: (kRWshare) {
    _class:&fakeclass,
  },
  pname:"fake",

};


kdsClient InitialBlocmanClient={
  stat:KDSC_OK,methods:memmapInitMethods,
};

int _log_log(void *s, register struct log_log_msg *m);

kdsProcPtr* logMethods[]={
  NULL,
  (kdsProcPtr*) _log_log,
  NULL,
};

//----------------------------------------------------------------
// Client initial pour Log
//----------------------------------------------------------------

kdsClient initialLogClient={
  stat:KDSC_OK,methods:logMethods,
  itf: &fakeInterface,
};

console* AllConsoles[4];
server "display" {
  on open() {
    AllConsoles[3]=&(nfoState.con);
    AllConsoles[1]=&debugCon;
    return SUCCESS;
  }

  implements box {
    method box(void *s, message m) {
      printbox(m->con,m->x,m->y,m->w,m->h,&(m->pattern));
      return KDSE_OK;
    }

    method area(void *s, message m) {
      printarea(m->con,&(m->area));
      return KDSE_OK;
    }

    method hline(void *s, message m) {
      printhline(m->con,m->x,m->y,m->len,m->stx,m->etx,m->txt);
      return KDSE_OK;
    }

    method vline(void *s, message m) {
      printvline(m->con,m->x,m->y,m->len,m->stx,m->etx,m->txt);
      return KDSE_OK;
    }

    method str(void *s, message m) {
      kprintc(m->con,m->txt);
      return KDSE_OK;
    }
  }

  implements banner {
    method set(void *s, message m) {
      kprintc(banners+(int)m->con,m->txt);
      return KDSE_OK;
    }
  }
}

server "sys.showinfo" {
  implements basic {
    method register(void* s, message m) {
      m->nb=nfoRegister(m->name,m->print);
      return KDSE_OK;
    }

    method setAction(void *s, message m) {
      nfoSetAction(m->key,m->action);
      return KDSE_OK;
    }

    method unregister(void *s, message m) {
      nfoUnregister(m->name,m->nb);
      return KDSE_OK;
    }

    method test(void *s, message m) {
      m->nb=nfoTest(m->nb);
      return KDSE_OK;
    }
  }
}

/*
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
*/
