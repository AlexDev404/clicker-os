/*********************************************************************
 ** Support logic for KdsDomains.                                   **
 **-----------------------------------------------------------------**
 **
 ********************************************************************/
@plugin "moclass.pl","symbols.pl","client.pl","error.pl"

  extern client "sys.scheduler":events as thread;

#include <sys/global.h>
#include <sys/naming.h>
#include <sys/thread.h>
#include <sys/kalloc.h>
#include <sys/ports.h>
#include <sys/domains.h>
#include <mem/pgareas.h>
#include <mem/blocman.h>
#include <mem/import.moh>
#include <koLib/arrays.h>
#include "noexport.h"

enum domain_protocol {
  REMOTE_LOOKUP=0, // ask for the execution of a 'lookup' command
  REMOTE_NO_VALUE,          // no such thing here.
  REMOTE_ATOMIC_VALUE,      // lookup replies with an atomic value
  REMOTE_EXPORTED_VALUE,    // lookup replies with an importable pointer
  REMOTE_SUBSET,
  REMOTE_ENUMERATE=0x10,    // ask for a namer enumeration
  REMOTE_ENUMERATED,             // here comes enumeration.
  REMOTE_PARTIALENUM,            // here comes part of the enumeration.
  REMOTE_RLOOKUP=0x20,      // ask for a reverse lookup (serial->key)
  REMOTE_KEY,                    // here comes the requested key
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
    
    if (!me) return xleave(NULL);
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
	return xleave(NULL);
      }
    }
    return xleave(me);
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
  if (namer->dom!=&kdsMain && *(((char*)namer->dom)-8) != 'K')
    log(KLOG_PANIC,0,"wrong signature %s for domain@%x of namer@%x",
	((char*)namer->dom)-8,namer->dom,namer);
#endif  
  return !namer->dom->owner || 
    namer->dom->owner->pnfo==getSysGlocals()->thread->pnfo;
}

kStatus _releaseRemoteWrapper(void* item)
{
  kdsWrapped *me=item;
  memcpy(((void*)me)-8,"BLOC",4);
  kaStep("auto-releasing KDS wrapper %x",item);
  kfree(me);
  return SUCCESS;
}

kdsNamer* _wrapRemoteSubset(kdsDomain * dom, unsigned reference, unsigned flags, unsigned nbitems)
{
  kdsWrapped* me=kalloc(KMEM_USER,sizeof(*me));
  memset(me,0,sizeof(*me));
  memcpy(((void*)me)-8,"WRAP",4);
  *me=(kdsWrapped){
    wrapper: {
      name:"<wrapper>",
      dom: dom,
      flags: flags|KDS_WRAPPED,
      reference: reference,
      nbitems: nbitems,
    } 
  };
  me->wrapper.attach=kaPushCleaner(me,_releaseRemoteWrapper);
  kaStep("created local wrapper %x for set %s@%x",
	 me,dom->name,reference);
  return &me->namer;
}

moObject *_getImporter()
{
  sysGlocals* sg=getSysGlocals();
  if (sg->kimport) return sg->kimport;
  else {
    moObject *importer=(moObject*)moLookup("import");
    if (importer) sg->kimport=importer;
    else kaStep("no importer object set up");
    return importer;
  }
}

mmAddr_t _export(vaddr_t va, unsigned length, unsigned *to)    
{
  unsigned pdi=(va>>22)&0x3ff;
  unsigned pti=va&0x003ff000;
  unsigned off=va&0xfff;
  mmPages_t len=PG_ALNDN(va+length)-PG_ALNDN(va)+1;
  mmAddr_t master;
    
  log(KLOG_DEBUG,0,"local@%x, pdi=%i, pti=%i, off=%i, len=%i",
      va,pdi,pti>>12,off,len);
  
  master=pgFrameNo(pgCurrSpace()->directory[pdi]);
  
  log(KLOG_DEBUG,0,"exporting %x as [%x]+%i #%i",va,master,pti>>12,len);
  *to=pti|off|(len<<22);
  return mm_mm2abs(master);
}


void* _import(unsigned master, unsigned exported)
{
  moObject* importer=_getImporter();
  unsigned offset=exported&0xFFF;
  unsigned from=  (exported>>12)&0x3FF;
  unsigned pages= exported>>22;
  void *mapped;
  
  sign("now mapping %x[%i]#%i into %s@%x",
       master&0xfffff000,from,pages,importer->_class->pname,importer);
  anykey();
  mapped=kimportMap((moImportObject*)importer, 
		    mm_abs2mm(master), from, pages);
  return (mapped?mapped+offset:NULL);
}

void* _wimport(unsigned master, unsigned exported)
{
  moObject* importer=_getImporter();
  unsigned offset=exported&0xFFF;
  unsigned from=  (exported>>12)&0x3FF;
  unsigned pages= exported>>22;
  void *mapped;
  
  sign("now mapping %x[%i]#%i into %s@%x",
       master&0xfffff000,from,pages,importer->_class->pname,importer);
  anykey();
  mapped=kimportXmap((moImportObject*)importer, 
		     mm_abs2mm(master), from, pages,PGMAP_SYSTEM);
  return (mapped?mapped+offset:NULL);
}

char* kdsRemoteRlookup(kdsDomain *to, kdsNamer* target, char *path, 
		       unsigned uid, byte *type)
{
  byte localtype;
  kPort replyto=kpDefault();
  char *key=NULL;
  char *kpath;
  enter(DBKDS,"domain::rlookup");
  if (!type) type=&localtype;

  if ((void*)path<a2l(0x400000)) {
    kpath=kalloc(KMEM_KERNEL,strlen(path)+1);
    memcpy(kpath,path,strlen(path)+1);
  } else {
    kpath=path;
  }


  {
    struct _Msg query={
      code: REMOTE_RLOOKUP,
      data: {(unsigned)kpath,
	     (target->flags&KDS_WRAPPED)?
	     ((kdsWrapped*)target)->wrapper.reference:(unsigned)target,
	     uid,
      }
    }, reply;
    kpSwap(to->xchg,&query, replyto, &reply);
    switch (reply.code&0xfff) {
    case REMOTE_KEY:
      key=_import(reply.code,reply.data[0]);
      *type=KDS_ATOMIC|KDSA_ALPHA;
      break;
    default:
      *type=KDS_INVALID;
      break;
    }
  }
  if (kpath!=path) kfree(kpath);
  return xleave(key);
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
    struct _Msg query = {
      code: REMOTE_ENUMERATE,
      data: {(unsigned)kpath,
	     (target->flags&KDS_WRAPPED)?
	     ((kdsWrapped*)target)->wrapper.reference:(unsigned)target
      },
    }, reply;
    /* we need to request a serialized enumeration and re-create a
     *  local enumerator for it
     */
    char **keys=kalloc(KMEM_USER,sizeof(char*)*(kdsCountItems(target)+2));
    unsigned i;
    query.code|=_export(l2a(keys),sizeof(char*)*(kdsCountItems(target)+2),
			query.data+2);
    *(unsigned*)keys=kdsCountItems(target);
    log(KLOG_LOG,0,"%s:// request %x to port %i (reply to %i)\n",
	to->name,query.code,to->xchg,replyto);
    anykey();
    kpSwap(to->xchg,&query, replyto, &reply);
    log(KLOG_LOG,0,"%s:// replied with %x %x %x",
	to->name,reply.code, reply.data[0],reply.data[1]);


    sign("importing %i keys:\n",reply.data[0]);
    for (i=0;i<reply.data[0];i++) {
      sign("@ %x=",keys[1+i]);
      keys[1+i]=_import(reply.code,(unsigned)keys[1+i]);
      sign("<%s>\n",keys[1+i]);
    }
    keys[1+i]=NULL;
    ret.ptr=acNew(keys+1);
    *type=KDS_ATOMIC|KDSA_POINTER;
    sign("\ncreating enumerator %x\n",ret.ptr);
    kaStep("enumerating array @%x {%x,%x,...} as %x",
	   keys+1,keys[1],keys[2],ret.ptr);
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
      data: {(unsigned)kpath,
	     (target->flags&KDS_WRAPPED)?
	     ((kdsWrapped*)target)->wrapper.reference:(unsigned)target},
    }, reply;
    
    log(KLOG_LOG,0,"%s:// request %x to port %i (reply to %i)",
	to->name,query.code,to->xchg,replyto);
    anykey();
    kpSwap(to->xchg,&query, replyto, &reply);
    log(KLOG_LOG,0,"%s:// replied with %x %x %x\n",
	to->name,reply.code, reply.data[0],reply.data[1]);
    switch(reply.code&0xfff) {
    case REMOTE_NO_VALUE:
      *type=KDS_INVALID;
      ret.i=0;
      break;
    case REMOTE_ATOMIC_VALUE:
      *type=reply.data[0];
      ret.i=reply.data[1];
      break;
    case REMOTE_EXPORTED_VALUE:
      *type=reply.data[0];
      ret.str=_import(reply.code,reply.data[1]);
      break;
    case REMOTE_SUBSET:
      if (!kGetAction()) break;
      ret.set=_wrapRemoteSubset(to,reply.data[0],reply.data[1],reply.data[2]);
      sign("wrapped %x into %x\n",reply.data[0],ret.set);
      *type=KDS_SET;
      break;
    }
  }
  }
  if (kpath!=path) kfree(kpath);
  leave();
  return ret;
}

void _handleLookup(struct _Msg *query, struct _Msg *reply)
{
  byte type;
  kdsValue v=kdsLookup((kdsNamer*)query->data[1],
		       (char*)query->data[0],&type);
  switch(type) {
  case KDS_INVALID:
    reply->code=REMOTE_NO_VALUE;
    return;
  case KDS_SET:
    reply->code=REMOTE_SUBSET;
    reply->data[0]=v.i;
    reply->data[1]=v.set->flags;
    reply->data[2]=kdsCountItems(v.set);
    return;
  case KDS_ATOMIC|KDSA_ALPHA: {    
    reply->code=REMOTE_EXPORTED_VALUE|_export(l2a(v.ptr),strlen(v.str),reply->data+1);
    reply->data[0]=type;
    return;
  }
  default:
    reply->code=REMOTE_ATOMIC_VALUE;
    reply->data[0]=type;
    reply->data[1]=v.i;
    return;
  }

}

void _handleEnumerate(struct _Msg *query, struct _Msg *reply)
{
  kdsBinding *b;
  setcursor_object* c=kdsLookup((kdsNamer*)query->data[1],
				     (char*)query->data[0],NULL).ptr;
  unsigned *expcount=_wimport(query->code,query->data[2]);
  unsigned *explist=expcount+1;
  unsigned i,master=0;

  log(KLOG_DEBUG,0,"started enumeration of %x with %x (%i places)",
      query->data[1],c,*expcount);
  reply->code=0;
  for (i=0,b=c->_class->move(c,SET_SEEKBOF); i<*expcount && b;
       i++, b=c->_class->move(c,SET_SEEKNEXT)) {
    master=_export(l2a(b->key.full),strlen(b->key.full),explist+i);
    if (!reply->code) 
      reply->code=master;
    else if (reply->code!=master)
      break;
  }
  log(KLOG_DEBUG,0,"%i items enumerated",i);
  reply->code|=b?REMOTE_PARTIALENUM:REMOTE_ENUMERATED;
  reply->data[0]=i;
  c->_class->kill(c);
}

void _handleRlookup(struct _Msg *query, struct _Msg *reply)
{
  byte type;
  char *key=kdsRLookup((kdsNamer*)query->data[1],
		       (char*)query->data[0],query->data[2],&type);
  if (key) {
    reply->code=REMOTE_KEY|_export(l2a(key),strlen(key),reply->data);
    reply->data[1]=type;
  } else {
    reply->code=REMOTE_NO_VALUE;
  }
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
    anykey();

    replyto=kpReceive(dom->xchg,&query);
    log(KLOG_LOG,0,"%s:// received (%x) on port %i (reply to %i)",
	dom->name, query.code, dom->xchg, replyto);

    switch(query.code & 0xfff) {
    case REMOTE_ENUMERATE:
      _handleEnumerate(&query,&reply);
      kpSend(replyto,&reply);
      break;
    case REMOTE_LOOKUP:
      _handleLookup(&query,&reply);
      kpSend(replyto,&reply);
      break;
    case REMOTE_RLOOKUP:
      _handleRlookup(&query,&reply);
      kpSend(replyto,&reply);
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

      memcpy(((void*)me)-8,"KDOM",4);
  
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
	  moLocalObject *pool=(moLocalObject*)cl->create(cl,&params);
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



      return xleave(me);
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
    to=kalloc(KMEM_KERNEL,sizeof(*to));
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
    
    return xleave(to);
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
