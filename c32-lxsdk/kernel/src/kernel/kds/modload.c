/******************************************************************************
 ** File included by src/kernel/modules.c
 ** this holds functions that performs interpretation of KMOD format.
 **--------------------------------------------------------------------------**
 ** Initial release : pype - 27.06.01 - CTRL-W-Y from modules.c
 ** Last Change : pype - 1.8.3 : memory used for modPlace now depends on modType
 ** pype - 8.8.3 : adding support for load-time KEXT handlers.
 ** pype -11.8.3 : MDEP kext handler added, including no-loop safeguard.
 ** pype -28.1.4 : mrhyde notification for thread kills.
 *****************************************************************************/
#define __SYS__SCHEDULER_DEFAULT_PREFIX(x) thread##x
#define __SYS__SCHEDULER_EVENTS_PREFIX(x) thread##x
#include <api/kthread.api>
#define __KDS2__

//--------------------------------------------------------------
//! Check this is truly a module
/*! Controls the MAGIC field in SFS header, module type
 *  and file format version
 *///-----------------------------------------------------------
kStatus modCheck(void *file)
{
  sfsHeader *sfs=(sfsHeader*)file;
  modHeader *head=(modHeader*)(file+sizeof(sfsHeader));
  enter(DBFILE,"mod::check");

  sign(" magic ...");
  if (sfs->magic!=SFS_MODULE_MAGIC) goto failed;
  sign("ok\n version ...");
  if (head->vermaj < KMOD_VERSION2_MAJOR) {
    if (head->vermaj != KMOD_VERSION_MAJOR ||
	head->vermin != KMOD_VERSION_MINOR)
      goto failed;
    }
  else if (head->vermin != KMOD_VERSION2_MINOR) goto failed;

  sign("ok\n type ...");
  if (head->type == MOD_INTERMEDIATE) {
    log(KLOG_WARNING,0,"experimental feature: MOD_INTERMEDIATE");
  } else {
    if (head->type > MOD_SYSTEM || head->type==MOD_INVALID) goto failed;
  }
  sign("ok\n");
  return intleave(head->type);
 failed:
  sign("failure\n");
  err(KERR_MODSTRUCT);
}

//----------------------------------------------------------------------------
//! allocates a definitive place for the module
/*! In addition to the allocation, the zone [body  .. body+lsize ]
 *  is copied in this newly allocated region.
 *  If allocated address is different from module target, the module get
 *  relocated to the effective address.
 *  \param type: module type, will define the kind of memory used for mapping.
 *     as a special case, we use MOD_INVALID when unloading the module.
 *///-------------------------------------------------------------------------
void *modPlace(void *file, modType type)
{
  static kmemProp memprop[]={
    [MOD_INVALID] = KMEM_USER,  // use USER memory when unloading (should be more of it)
    [MOD_KERNAL] = KMEM_KERNEL,
    [MOD_SYSTEM] = KMEM_KERNEL,
    [MOD_INTERMEDIATE] = KMEM_ENV,
    [MOD_ENDLEVEL] = KMEM_USER,
  };

  sfsHeader *sfs=(sfsHeader*)file;
  modHeader *head=(modHeader*)(file+sizeof(sfsHeader));
  void *target=NULL;

  enter(DBFILE,"mod::place");
  sign("allocating memory\n");
  if (!(target=kealloc(memprop[type]|KMEM_PINNED,sfs->alloc,head->target)))
    if (!(target=kalloc(memprop[type],sfs->alloc)))
      { seterrno(KERR_NOMEM); return xleave(void*,NULL);}

  sign("copying %x -> %x ...",file+head->body,target);

#ifdef __MOD_V1_1__
  memcpy(target,file+head->body,sfs->lsize);
#else
  memcpy(target,file+head->body,head->bodysz);
  memset(target+head->bodysz,0,head->runsize-head->bodysz);
  memcpy(target+head->runsize,
	 file+head->body+head->bodysz,
	 sfs->lsize-head->bodysz);
#endif
	 
  if (target!=(void*)head->target) {
    ulong *ptr=NULL;
    ulong move=(ulong)target-head->target;
    int i;
    sign("relocation needed: %x -> %x (%x)\n",head->target,target,move);
    sign("relocating %i places",head->nbrelocs);
    for (ptr=(ulong*)(file+head->reloc),i=0;i<head->nbrelocs;i++,ptr++) {
      *((ulong*)(target+*ptr))+=move;
    }
    sign("done\n");
  } else {
    sign("no relocation needed ;)\n");
  }
  anykey();
  return xleave(void*,target);
}

#ifdef __DEBUG__
void static _dump_def(kdefModule *def)
{
   sign("--- kdefModule @ %x ---\n",def);
   if (def) {
     sign("magic = %c%c%c%c\n",
	  def->magic[0],def->magic[1],def->magic[2],def->magic[3]);
     sign("service definitions list @ %x\n",def->svc);
     sign("symbols definitions list @ %x\n",def->syms);
     sign("servers definitions list @ %x\n",def->srv);
     sign("clients definitions list @ %x\n",def->clients);
     sign("module init() @ %x\n",def->init);
     sign("module reset() @ %x\n",def->reset);
   sign("-----------------------------\n");
   }

}

#define dump_def(x) _dump_def(x)

void static _dump_mod(kdsModule *mod)
{
    sign("--- kdsModule @ %x ---\n",mod);
    if (mod) {
      sign(" name = (%x) \"%s\"\n",mod->name,mod->name);
      sign(" base = %x\n size = %x\n"
	,mod->base,mod->size);
      sign(" reset @ %x\n",mod->reset);
      sign(" %i clients from %x\n %i servers from %x\n",
	lLength(mod->clients),mod->clients,
	lLength(mod->servers),mod->servers);
      sign(" %i threads and %i queues registered\n",
	lLength(mod->threads),lLength(mod->queues));
      sign("-----------------------------\n");
    }

}

#define dump_mod(x) _dump_mod(x)
#else
#define dump_def(x)
#define dump_mod(x)
#endif
//---------------------------------------------------------------------------
//! removes the symbols exported by this module.
/*! sorry, folks: if you planned to use KDS for TSR informations, you'll
 *  have to do it with manual kdsRegister commands: any KDSA_POINTER entry
 *  that stands in the symbols list and that has a value that falls in the
 *  module's memory region will just be unregistered by this function when
 *  the module's gone.
 **----------
 *  WATCH OUT! this is potentially a problem if the module is modified while
 *  being loaded! something in the file system will have to prevent this !...
 *///------------------------------------------------------------------------
kStatus modUnload(kdsModule *mod)
{
  void *mapped;
  enter(DBFILE|DBKDS,"mod::unload");
  
  sign("mapping file %s...",mod->filename);
  mapped=sfsMap(mod->filename,NULL);
  sign("mapped @ %x\n",mapped);
  if (!mapped) {
	errlog(KLOG_ERROR,KERR_MODMAP,"cannot map\n");
  } else {
    //    modHeader *head=(modHeader*)(mapped+sizeof(sfsHeader));
    kdefModule *link=NULL;
    void *placed=modPlace(mapped,MOD_INVALID);

    if (!placed) fail("cannot place for unload");
    link=(kdefModule*)(placed+((sfsHeader*)mapped)->entry);

    modExportSymbols(mod,link->syms,KMOD_STAGE_UNLOAD);

    kfree(placed);
  }


  return intleave(SUCCESS);
}


#define KOLIST_ITEM_TYPE void*

//! reverse the linking process: destroy clients and servers.
/*! threads and queues are killed, lists are dropped. etc.
 */
kStatus modUnlink(kdsModule *mod)
{
  koList *item;
  enter(DBFILE|DBKDS,"mod::unlink");

  sign("closing servers");
  for (item=mod->servers;item;item=lCdr(item)) {
    kdsServer *s;
    s=(kdsServer*)lCar(item);
    sign("(%s@%x)",s->name,s);
    sign("close function @ %x",s->close);
    if (s->close) s->close();
    anykey();
    kdsRemoveServer(s->svc,s->name);
  }
  sign("done\n");
  /** added @ 26.05.02 */
  lDiscard(mod->servers);

  sign("releasing asynchronous resources (if any)");
  for (item=mod->threads;item;item=lCdr(item)) {
    kThread* t;
    t=(kThread*)lCar(item);
    sign("t@%x ",t);
    threadKill(t->id,HYDE_SYNC);
  }
  lDiscard(mod->threads);
  for (item=mod->queues;item;item=lCdr(item)) {
    struct kQueue* q;
    q=(struct kQueue*) lCar(item);
    sign("q@%x",q);
    kmsgKill(q);
  }
  lDiscard(mod->queues);

  sign("done\n");
  sign("unregistering clients");
  for (item=mod->clients;item;item=lCdr(item)) {
    kdsClient *c;
    c=(kdsClient*)lCar(item);
    sign("(%x on %s:%x)",c,c->itf->svc->name,c->itf);
    anykey();
    kdsUnregisterClient(c);
  }
  sign("done\n");
  /* added @ 26.05.02 */
  lDiscard(mod->clients);

  return intleave(SUCCESS);
}
#undef KOLIST_ITEM_TYPE

kdsNamer *kextByName=NULL;

kStatus modKextInfo(struct kmodExtension *kext, kdefModule *def, kdsModule *mod)
{
  char *txt;
  int len;
  enter(DBKDS|DBMISC,"mod::kext::info");

  for (txt=kext->data; txt<kext->data+kext->size;) {
    len=strlen(txt);
    if (len>256) log(KLOG_WARNING,0,"kext INFO has too long string (%i)",len);
    else log(KLOG_LOG,0,"%s",txt);
    txt=txt+len;
  }

  return intleave(SUCCESS);
}

kStatus modKextMdep(struct kmodExtension *kext, kdefModule *def, kdsModule *mod)
{
  char *name;
  kdsModule* installed;
  byte type;
  enter(DBKDS|DBMISC,"mod::kext::mdep");
  
  name=(char*)kext->data;
  installed=kdsLookup(kdsModules,name,&type).ptr;

  if (installed) {
    if (type==KDS_OBJECT && 
      installed->type!=MOD_LOADING) sign("already present");
    else errlog(KLOG_ERROR,KERR_MODLOOPDEPENDS,"MDEP kext: looping dependencies on %s",name);
  } else {
    sign("not installed");
    if ((!modLoad(name,&installed) && errno!=KERR_MODREG))
      errlog(KLOG_ERROR,0,"MDEP kext: failed loading of %s",name);
  }
  return intleave(SUCCESS);
}



kStatus modInitKexts(void)
{
  enter(DBINIT,"kext::init");
  sign("getting the namer ...");
  kextByName=kdsLookup(NULL,"services-var.sys.kds.kext",NULL).set;
  sign("%x\n",kextByName);

  if (!kextByName) errsign(KERR_NOENT,"no kds.kext.*!");
  if (!kdsRegister(kextByName,"INFO",KPTR(modKextInfo)))
    errsign(0,"cannot register INFO kext");
  if (!kdsRegister(kextByName,"MDEP",KPTR(modKextMdep)))
    errsign(0,"cannot register MDEP kext");
  return intleave(SUCCESS);
}



//------------------------------------------------------------------
//! execute handlers to process header extensions.
kStatus modProcessKexts(void* list, void* end, 
			kdefModule *def, kdsModule *mod)
{
  struct kmodExtension *kext;
  kmodExtensionHandler *handler;
  char kextname[5];

  enter(DBFILE|DBKDS,"mod::processKexts");

  for (kext=list;kext && (void*)kext<end;
       kext=((void*)kext)+kext->size+sizeof(struct kmodExtension)) {
    memcpy(kextname,&(kext->magic),4);
    kextname[4]=0;
    sign("now processing kext %s for module %s...\n",kextname,mod->name);

    handler=(kmodExtensionHandler*)kdsLookup(kextByName,kextname,NULL).ptr;
    if (handler) {
      sign("handler found at %x ...",handler);
      if (!handler(kext,def,mod)) {
	errsign(0,"failed kext %s\n",kextname);
      } else sign("ok.\n");
    } else {
      if (kmodExtensionMustSupport(kext)) 
	errlog(KLOG_WARNING,KERR_NOENT,
	       "missing KEXT handler for mandatory extension %s",kextname);
    }
  }

  return intleave(SUCCESS);
}

//------------------------------------------------------------------
//! Links the modules with the rest of the running kernel
/*! 1. Check every services definitions
 *  2. perform symbols import/export bindings
 *  3. registers every clients
 *  4a detects asynchronous servers and build their resources
 *  4b load every server
 * Une error at one level inhibitate next levels.
 *///---------------------------------------------------------------
kStatus modLink(kdefModule *def, kdsModule *mod, modType type)
{
  kStatus ok=SUCCESS;
  kdefService *svc;
  kdefServer *srv;

  enter(DBFILE|DBKDS,"mod::link");
  dump_def(def);
  anykey();
  for (svc=def->svc;ok && svc->name;) {
    svc=modServiceLoad(svc);
    ok=(svc!=NULL);
    anykey();
  }

#ifdef __KDS2__
  sign("processing automatic importations");
  anykey();
  if (def->autosyms && !modExportSymbols(mod,def->autosyms,KMOD_STAGE_AUTO))
    return intleave(FAIL);
#endif

  sign("registering clients (starting @ %x...)\n",def->clients);
  dump_def(def);
  anykey();
  ok=ok && modRegisterClients(mod,def->clients,0);
  if (!ok) return intleave(FAIL);
  sign("exporting symbols...\n");
  anykey();
  ok=modExportSymbols(mod,def->syms,KMOD_STAGE_NORMAL);

  sign("processing servers definitions...\n");
  dump_mod(mod);
  for (srv=def->srv;ok && srv->id.name;srv++) {
    sign("server %s (type %i, thread %s...",srv->id.name,
	 type,srv->thread_name);
    anykey();
    if (type==MOD_SYSTEM && srv->thread_name)
      ok=ok && modAsyncServer(mod,srv);
    ok=ok && modLoadServer(mod,srv);
    sign("%b\n",ok,"done","fail");
  }
  sign("processing self-referencing clients");
  ok=ok&&modRegisterClients(mod, def->clients,1);
  if (ok) dump_mod(mod);
  anykey();

  return intleave(ok);
}

//typedef struct kThread* (threadCtor)(void (*)());


#include <sys/thread.h>
//! starts the server thread.
kStatus modAsyncServer(kdsModule *mod, kdefServer *srv)
{
  threadCtor *tctor=NULL;
  queueCtor *qctor=NULL;

  struct kQueue* queue=NULL;
  kThread* thread=NULL;

  enter(DBSUB,"mod::asynchronous server");

  sign("retrieving templates thread.%s and queue.%s...",
	srv->thread_name,srv->queue_name);
  anykey();
  tctor=(threadCtor*)_kds_("system.templates.thread",srv->thread_name).ptr;
  anykey();
  qctor=(queueCtor*)_kds_("system.templates.queue",srv->queue_name).ptr;
  anykey();
  if (!tctor || !qctor)
    errlog(KLOG_ERROR,KERR_MODNOTEMPLATE,"no template thread:%s, queue:%s",
	   (tctor)?"ok":srv->thread_name,(qctor)?"ok":srv->queue_name);
  sign("ok (tctor=%x, qctor=%x)\n",tctor,qctor);
  sign("building objects...");
  if ((queue=qctor()) && (thread=tctor(kdsAsyncServerLoop))) {
    sign("okay (queue=%x, thread=%x)\n",queue,thread);
    mod->threads=lCons(thread,mod->threads);
    mod->queues=lCons(queue,mod->queues);

    sign("writing id in the target locations");
    *(srv->queue_target)=queue;
    *(srv->thread_target)=thread;
    sign("activating server thread (glocals @ %x)",
	thread->glocals);
    ((kGlocals*)(thread->glocals))->__errno=(int)queue;
    anykey();
    threadActivate(thread);
    return intleave(SUCCESS);
  } else {
    sign("failed!\n");
    if (thread) threadKill(thread->id,HYDE_SYNC);
    if (queue) kmsgKill(queue);
    return intleave(FAIL);
  }
}

