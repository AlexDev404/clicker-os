/*********************************************************************
 ** Support logic for KdsDomains.                                   **
 **-----------------------------------------------------------------**
 **
 ********************************************************************/
@plugin "moclass.pl","symbols.pl","client.pl"

extern client "sys.scheduler":events as thread;

#include <sys/global.h>
#include <sys/naming.h>
#include <sys/thread.h>
#include <sys/kalloc.h>
#include <sys/ports.h>
#include <sys/domains.h>
#include <mem/pgareas.h>
#include <mem/blocman.h>

enum domain_protocol {
  REMOTE_LOOKUP, // ask for the execution of a 'lookup' command
  REMOTE_NO_VALUE,      // no such thing here.
  REMOTE_ATOMIC_VALUE,  // lookup replies with an atomic value
  REMOTE_FLAT_VALUE,    // lookup replies with an importable pointer
};

extern bmObject pvHeap;
extern bmClass bmCoreClass;

struct moLocalObject {
  moObject obj;
  bmObject *blocman;
};

@moclass local {
  create(mmPages_t size=0x100) {
    struct moLocalObject *me=kalloc(KMEM_USER,sizeof(*me));
    pgAreaInfo *pga=NULL;
    enter(DBMEM,"klocal::klocal");
    
    if (!me) return xleave(moLocalObject*,NULL);
    me->obj._class=_class;
    pga=pgaAlloc(NULL,size*PG_SIZE,NULL,&me->obj);
    if (pga) {
      bmInit params={
	.base=    a2l(pgaBase(pga)),
	.size=    size*PG_SIZE,
	.bm  =    NULL,
	.importer=NULL,
      };
      pgSetMap(pgaBase(pga), pgaLimit(pga), NULL, PGMAP_AUTOZERO);
      if (!(me->blocman=bmCreate(&bmCoreClass,&params))) {
	pgaRelease(NULL,pgaBase(pga),pgaLimit(pga), &me->obj, NULL);
	return xleave(moLocalObject*,NULL);
      }
    }
    return xleave(moLocalObject*,me);
  }
}


//! check if the given namer stands in a locally-accessible domain.
kStatus kdsCheckDomain(kdsNamer *namer)
{
  return !namer->dom->owner || 
    namer->dom->owner->pnfo==getSysGlocals()->thread->pnfo;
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
  return ret;
}

void kdsDomainThread(void)
{
  kdsDomain *dom=getSysGlocals()->thread->waitItem;
  struct _Msg query,reply;
  kPort replyto;

  log(KLOG_LOG,0,"thread %x listening kds requests on port %i for domain %s",
      dom->owner,dom->xchg,dom->name);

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

group "ksyms.kds" {
  kdsDomain* public buildDomain(char *pname, enum kdsDomainPreferences pflags, kdsDomain* pdata, unsigned size)
{
  kdsDomain* me=kalloc(KMEM_KERNEL,sizeof(kdsDomain));
  enter(DBKDS,"domain::domain");
  if (!me) errsign(KERR_NOMEM,"cannot create new domain");
  
  me->name=kdsIntern(&kdsMain,pname);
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
    if (pflags&KDOMAIN_CREATEHEAP) {
      moClass *cl=moFindClass("local");
      moLocalInit params={size/PG_SIZE};
      cl->create(cl,&params);
    } else me->pool=kdsMain.pool;
  }

  me->owner=threadCreate(NULL,kdsDomainThread,0,NULL);
  me->owner->waitItem=me;
  threadActivate(me->owner);

  return xleave(kdsDomain*,me);
}

}

/**** modinit ****
 {"kdsDomains (local)",INIT_STAGE6|INIT_CORE,moLocalSetup},
*****************/

/**** modinit_h ****/
kStatus moLocalSetup()
{
  return moRegisterClass(&moLocalCoreClass);
}
