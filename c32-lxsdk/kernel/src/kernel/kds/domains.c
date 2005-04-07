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
#include <koLib/arrays.h>
#include "noexport.h"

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

  destroy() {
    vaddr_t base=it->blocman->base;
    vaddr_t limit=base+it->blocman->size;
    bmDestroy(&bmCoreClass,it->blocman);
    pgSetMap(base,limit, NULL,PGMAP_UNMAPPED);
    pgaRelease(NULL,base, base+it->blocman->size, &it->obj, NULL);
    kfree(it);
    return SUCCESS;
  }
}


//! check if the given namer stands in a locally-accessible domain.
kStatus kdsCheckDomain(kdsNamer *namer)
{
#ifdef __PARANOIA__
  if (!namer->dom) log(KLOG_WARNING,0,"<checkdom> namer %s has no domain",namer->name);
  if (!getSysGlocals()->thread) errlog(KLOG_WARNING,0,"<checkdom> no local thread so far");
#endif  

  return !namer->dom->owner || 
    namer->dom->owner->pnfo==getSysGlocals()->thread->pnfo;
}

kdsValue kdsRemoteLookup(kdsDomain *to, kdsNamer* target,
			 char *path, byte *type)
{
  char *kpath;
  kdsValue ret;
  byte localtype;
  kPort replyto=kpDefault();
  
  if (!type) type=&localtype;

  enter(DBKDS,"domain::lookup");

  if ((void*)path<a2l(0x400000)) {
    kpath=kalloc(KMEM_KERNEL,strlen(path)+1);
    memcpy(kpath,path,strlen(path)+1);
  } else {
    kpath=path;
  }

  switch(path[strlen(path)-1]) {
  case '*': {
    /* we need to request a serialized enumeration and re-create a
     *  local enumerator for it
     */
    static char *fake[]={"mem","port","irq","dma","features","drivers",NULL};
    ret.ptr=acNew(fake);
    *type=KDS_ATOMIC|KDSA_POINTER;
    sign("creating fake enumerator %x\n");
    break;
  }
  case '$': {
    /* we need to provide an area for storing the 'toString' thing
     */
    ret.str="<remote>";
    *type=KDS_ATOMIC|KDSA_ALPHA;
    sign("remote toString not implemented\n");
    break;
  }
  default:{
    struct _Msg query={
      code: REMOTE_LOOKUP,
      data: {(unsigned)kpath,(unsigned)target},
    }, reply;

    log(KLOG_LOG,0,"%s:// request %x to port %i (reply to %i)\n",
	to->name,query.code,to->xchg,replyto);
    anykey();
    kpSwap(to->xchg,&query, replyto, &reply);
    log(KLOG_LOG,0,"%s:// replied with %x %x %x",
	to->name,reply.code, reply.data[0],reply.data[1]);
    switch(reply.code&0xfff) {
    case REMOTE_NO_VALUE:
      *type=KDS_INVALID;
      ret.i=0;
      break;
    case REMOTE_ATOMIC_VALUE:
      *type=KDS_ATOMIC|reply.data[0];
      ret.i=reply.data[1];
      break;
    case REMOTE_FLAT_VALUE:
      *type=KDS_ATOMIC|KDSA_ALPHA;
      log(KLOG_DEBUG,0,"cannot handle flat value %x:%x so far",
	  reply.code&0xfffff000,reply.data[1]);
      ret.str="<remote>";
      break;
    }
  }
  }
  if (kpath!=path) kfree(kpath);
  leave();
  return ret;
}

void kdsDomainThread(void)
{
  kdsDomain *dom=(kdsDomain*)getSysGlocals()->thread->replyPort;
  struct _Msg query,reply;
  kPort replyto;

  if (dom->owner!=getSysGlocals()->thread)
    fatal("weird pointers mismatch");

  log(KLOG_LOG,0,"thread %x listening kds requests on port %i for domain %s@%x",
      dom->owner,dom->xchg,dom->name,dom);
  
  kpPrepare(dom->xchg,0);

  while(1) {
    enter(DBKDS,"domain::running");

    sign("getting message from port %i",dom->xchg);
    skiplevel=-1;
    anykey();

    replyto=kpReceive(dom->xchg,&query);
    log(KLOG_LOG,0,"%s:// received (%x) on port %i (reply to %i)",
	dom->name, query.code, dom->xchg, replyto);

    switch(query.code & 0xfff) {
    case REMOTE_LOOKUP: {
      byte type;
      kdsValue v=kdsLookup((kdsNamer*)query.data[1],
			   (char*)query.data[0],&type);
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

//! kds://system.domains, contains one object per registered domain.
kdsNamer* domains;


group "ksyms.kds" {

  //! creates a new kdsDomain. 
  /*! the domain can be given a dedicated set of storage rules or 
   *  allocation pool. Default is to reuse storage rules from root domain
   *  and to create a new allocation pool of given _size_.
   *
   *  Once created, the domain is registered into kds://system.domains.*
   *  as an object.
   */
  kdsDomain* public domainCreate(char *pname, enum kdsDomainPreferences pflags, kdsDomain* pdata, unsigned size)
{
  kdsDomain* me=kalloc(KMEM_KERNEL,sizeof(kdsDomain));
  enter(DBKDS,"domain::domain");
  if (!me) errsign(KERR_NOMEM,"cannot create new domain");
  
  me->name=kdsIntern(&kdsMain,pname);
  me->xchg=kpCreate(KPORT_INACTIVE);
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
      moLocalObject *pool=cl->create(cl,&params);
      me->pool=(kPool) {
	alloc: pool->blocman->_class->new,
	free:  pool->blocman->_class->free,
	heap:  pool->blocman,
      };
    } else me->pool=kdsMain.pool;
  }

  me->root=kdsNamerNew(me,0,0);
  if (!kdsRegister(domains,pname,KOBJ(me))) {
    log(KLOG_WARNING,0,"failed to register new domain '%s'",pname);
  }

  me->interner=kdsNamerNew(me,0,0);

  me->owner=threadCreate(NULL,kdsDomainThread,0,NULL);
  me->owner->replyPort=(unsigned)me;
  log(KLOG_DEBUG,0,"created domain %s@%x with thread %x",
      me->name,me,me->owner);
  threadActivate(me->owner);



  return xleave(kdsDomain*,me);
}

  //! given a namer contained in the domain, export it as target:tname
  /*! During the export, a new kdsNamer structure is built. The old one
   *  should no longer be used. It is suggested that mount is performed
   *  just after the subset is created.
   *  If no tname is given, it->name is used instead.
   *
   *  Only namers under the domain's root can be altered this way.
   */
  kdsNamer* public domainMount(kdsDomain *dom,
			char* lname, kdsNamer* target, char* tname) {
    byte type;
    kdsNamer *from=kdsLookup(dom->root,lname,&type).set;
    kdsNamer *to;

    enter(DBKDS,"domain::mount");
    sign("mount %s://%s as %s://...%s.%s\n",
	 dom->name, lname, target->dom->name, target->name, tname);
    if (type!=KDS_SET) errsign(KDSE_BADTYPE,"local item is not a subset");
    to=kdsAlloc(target->dom,sizeof(*to));
    if (!to) errsign(KERR_NOMEM,"cannot allocate new subset");
    *to=*from;

    {
      kdsBinding b;
      tname=kdsIntern(target->dom,tname);
      sign("register the clone as %s.%s",target->name,tname);
      kdsMakeBinding(tname,(dword)to,KDS_SET,&b);
      if (vsetAdd(target->store,&b)) {
	to->parent=target;
	kdsValidate(target->dom,tname);
      } else {
	kdsDiscard(target->dom, tname);
	kdsFree(target->dom, to);
	errsign(KDSE_SYMDUP,"target already exists");
      }
    }
    from->flags|=KDS_MOUNTED;
    from->parent=to;
    
    return xleave(kdsNamer*,to);
  }


}

/**** modinit ****
 {"kdsDomains (local)",INIT_STAGE6|INIT_CORE,moLocalSetup},
*****************/

/**** modinit_h ****/
kStatus moLocalSetup()
{
  domains=(kdsNamer*)kdsRegister(NULL,"system.domains",KMKSET(0,0));
  return moRegisterClass(&moLocalCoreClass) && domains;
}
