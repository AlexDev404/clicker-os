/*********************************************************************
 ** Support logic for KdsDomains.                                   **
 **-----------------------------------------------------------------**
 **
 ********************************************************************/

#include <sys/global.h>
#include <sys/naming.h>
#include <sys/thread.h>
#include <sys/kalloc.h>
#include <sys/ports.h>
#include <sys/domains.h>

enum domain_protocol {
  REMOTE_LOOKUP, // ask for the execution of a 'lookup' command
  REMOTE_NO_VALUE,      // no such thing here.
  REMOTE_ATOMIC_VALUE,  // lookup replies with an atomic value
  REMOTE_FLAT_VALUE,    // lookup replies with an importable pointer
};


//! check if the given namer stands in a locally-accessible domain.
kStatus kdsCheckDomain(kdsNamer *namer)
{
  return !namer->dom->owner || namer->dom->owner==getSysGlocals()->thread->pnfo;
}

kdsValue kdsRemoteLookup(kdsDomain *to, char *path, byte *type)
{
  char *kpath;
  kdsValue ret;
  if ((void*)path<a2l(0x400000)) {
    kpath=kalloc(KMEM_KERNEL,strlen(path)+1);
    memcpy(kpath,path,strlen(path)+1);
  } else {
    kpath=path;
  }

  {
    struct _Msg query={
      code: REMOTE_LOOKUP,
      data: {(unsigned)kpath},
    }, reply;

    kpSwap(to->xchg,&query, NIL_KPORT, &reply);
    switch(reply.code&0xfff) {
    case REMOTE_NO_VALUE:
      *type=KDS_INVALID|KDS_REMOTE;
      ret.i=0;
      break;
    case REMOTE_ATOMIC_VALUE:
      *type=KDS_ATOMIC|KDS_REMOTE|reply.data[0];
      ret.i=reply.data[1];
      break;
    case REMOTE_FLAT_VALUE:
      *type=KDS_REMOTE|reply.data[0];
      log(KLOG_DEBUG,0,"cannot handle flat value %x:%x so far",
	  reply.code&0xfffff000,reply.data[1]);
      ret.str="<remote>";
      break;
    }
  }
  if (kpath!=path) kfree(kpath);
}

void kdsDomainThread(kdsDomain *dom)
{
  struct _Msg query,reply;
  kPort replyto;

  while(1) {
    replyto=kpReceive(dom->xchg,&query);
    enter(DBKDS,"domain::running");
    switch(query.code & 0xfff) {
    case REMOTE_LOOKUP: {
      byte type;
      kdsValue v=kdsLookup(dom->root,(char*)query.data[0],&type);
      reply.code=(type==KDS_INVALID)?REMOTE_NO_VALUE:
	((type&KDS_ATOMIC)?REMOTE_ATOMIC_VALUE:REMOTE_FLAT_VALUE);
      reply.data[0]=type;
      reply.data[1]=v.i;
      kpSend(replyto,&reply);
      break;
    }
    default:
      log(KLOG_DEBUG,0,"domain %s ignoring unknow query %x from %i",
	  dom->name, query.code, replyto);
      break;
    }
    leave();
  }
  
}


kdsDomain* buildDomain(char *pname, enum kdsDomainPreferences pflags, kdsDomain* pdata)
{
  kdsDomain* me=kalloc(KMEM_KERNEL,sizeof(kdsDomain));
  enter(DBKDS,"domain::domain");
  if (!me) errsign(KERR_NOMEM,"cannot create new domain");
  
  me->name=kdsIntern(&kdsMain,pname);
  me->owner=(pflags&KDOMAIN_SETOWNER)?pdata->owner:getSysGlocals()->thread->pnfo;
  me->xchg=kpCreate(KPORT_BUSY);
  if (pflags&KDOMAIN_SETSTORAGE) {
    me->vset=pdata->vset;
    me->reverse=pdata->reverse;
    me->sizeup=pdata->sizeup;
  } else {
    me->vset=kdsMain.vset;
    me->reverse=kdsMain.reverse;
    me->sizeup=kdsMain.sizeup;
  }

  if (pflags&KDOMAIN_SETALLOC) {
    me->pool=pdata->pool;
  } else {
    me->pool=kdsMain.pool;
  }
}
