//! this is the process.h file to be included if you write a module.

#ifndef __API_PROCESS_H
#define __API_PROCESS_H

#error "Using obsolete interface 'api/process.h'. please switch to 'api/process.api'"

#ifndef __KDS_H
#include <sys/kds.h>
#endif

#include <sys/process.h>

struct pidmsg {
  kPid pid;
  kProcess *proc;
};

extern struct kdsClient *pidClient;



enum process_pidtable_methods {
  PROC_PID_NEW=1,PROC_PID_STORE,PROC_PID_ENUM,PROC_PID_LOOKUP
};

static inline kProcess *pidLookup(kPid pid)
{
  struct pidmsg m={pid:pid};
  if (kdsInvoque(pidClient,PROC_PID_LOOKUP,&m)==KDSE_OK)
    return m.proc;
  else return NULL;
}
  
static inline kStatus pidEnum(struct pidmsg *m)
{
  if (kdsInvoque(pidClient,PROC_PID_ENUM,m)==KDSE_OK
      && m->pid!=-1) return SUCCESS;
  else return FAIL;
}

static inline void pidStore(int pid, kProcess *proc)
{ 
  struct pidmsg m={pid:pid,proc:proc};
  kdsInvoque(pidClient,PROC_PID_STORE,&m);
}


static inline kPid pidNew()
{
  struct pidmsg m;
  if (kdsInvoque(pidClient,PROC_PID_NEW,&m)==KDSE_OK)
    return m.pid;
  else return 0;
}

#ifdef __MODULE__
#warning "using obsolete interface KDS1.0"
#ifndef __IMPLEMENTS_PROCESS
kProcess* (*procCreate)(struct pgSpace*,char *name,kProcFlags flgs);
void (*procKill)(struct kProcess*, procKillLastChanceFct *lc);
kStatus (*procSetClass)(kProcess *pnfo, struct kProcessClass *clss);
#endif
#else
kProcess* procCreate(struct pgSpace*,char *name,kProcFlags flgs);
void procKill(struct kProcess*, procKillLastChanceFct *lc);
kStatus procSetClass(kProcess *pnfo, struct kProcessClass *clss);
#endif


#endif
