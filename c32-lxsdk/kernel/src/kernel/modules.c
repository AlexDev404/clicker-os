/*********************************************************************
 ** Modules management (load and remove)                            **
 **-----------------------------------------------------------------**
 ** - prepares the use of KDS by registering the base namespaces like*
 **   system.*, koLib.*, ksyms.*, services.* and services-var.*     **
 **                                                                 **
 ** ! WARNING! If a module that is being loaded requests the module **
 ** loader to load another module, we should *not* lock waiting for **
 ** the module loader to be freed.                                  **
 **-----------------------------------------------------------------**
 ** Initial Release: pype 9.2.1                                     **
 ** Last Debug:    pype 18.3.1: open call in modInit missing        **
 **   pype 20.2.3 : modNamers init&reset when calling exportSymbols **
 **                 rather than only when init modules.c            **
 **                                                                 **
 ** Last Changes : pype 21.2.1: pinned memory support               **
 **                pype 5.3.1 : loadAll                             **
 **                pype 8.3.1 : also test kdsInvoque&kdsSend        **
 **                pype 18.3.1: log support.                        **
 **  pype 6.8.1 : listCellProvider included.                        **
 **  cleaning up : splitted code to kds/modload, kds/modhelp        **
 **        used the "fail" function of modload to undo some changes **
 **  pype 20.4.1 : link section splitted.                           **
 **  pype 15.6.1 : semaphore for multiple access control            **
 **  pype 10.7.1 : support asynchronous servers.                    **
 **  pype 5.9.1  : module init() function result checked            **
 **  pype 7.2.3  : added services-var.sys.kds.domains.root          **
 **  pype 15.3.3 : now modLoad() transfers the result of init().    **
 **  pype 18.3.3 : modLoad can store the kdsModule struct if needed.**
 *********************************************************************/
//#define __NO_DEBUG__

#include <sys/global.h>
#include <sys/display.h>
#include <sys/kds.h>
#include <version.h>
#include <sys/sos.h>
#include <sys/modules.h>
#ifndef __DIRECT_SOS__
#include <api/sfs.h>
#endif
#include <sys/kdsobj.h>

//! structure of entries in the core KDS tree definition
typedef struct _entry {
  char *name;
  kdsBindingFlag flag;
  kdsValue value;
} _entry;

extern int uptime;
//! definition of the core KDS tree
/*! - system : all the infos about the running system are here.
 *        - name : the system kernel's name (Clicker32)
 *        - version : major version number : X.y.z
 *        - evolution : minor version number : x.Y.z
 *        - release : release identifier : x.y.Z
 *        - modules : list of all loaded modules.
 *        - uptime : POINTER to the system uptime variable.
 *        - templates : constructors for some kernel objects 
 * - koLib : classes of the Kernel Object Library
 * - ksyms : default place for function pointers (symbols linking)
 * - services-var : parameters for the KDS servers
 */
_entry toAdd[]={
  {"system",SET},
  {"system.name",STR(SYSTEM_NAMESTRING)},
  {"system.version",INT(SYSTEM_VERSION)},
  {"system.evolution",INT(SYSTEM_EVOLUTION)},
  {"system.release",INT(SYSTEM_RELEASE)},
  {"system.modules",SET},
  {"system.uptime",PTR(uptime)},
  {"system.templates",SET},
  {"koLib",KDS_SET,KDS_HAS_REVERSE_INDEX|KDS_COMMON_SERIALS},
  {"koLib.misc",SET},
  {"ksyms",SET},
  {"services-var",SET},
  {"services-var.sys",SET},
  {"services-var.sys.kds",SET},
  {"services-var.sys.kds.domains",SET},
  {""}
};

#ifndef __MONOTASKING__
//! Access share to the modules interface
kSemaphore *moduleSemaphore;
#endif

//! namers stack that is the reflect of lexical coverage of declarations
koList *modNamers=NULL;
kdsNamer *kdsPolicies=NULL;
kdsNamer *kdsModules=NULL;
//#define KOLIST_ITEM_TYPE kdsNamer*

#undef KOLIST_ITEM_TYPE 		//#
#define KOLIST_ITEM_TYPE kdsNamer* 		//#!list
//--------------------------------------------------------------------
//! Builds the base KDS naming tree
/*! This tree is mainly defined by the content of the toAdd[] array
 *///-----------------------------------------------------------------
void modCreateDefaultSets()
{
  int i;
  enter(DBKDS|DBINIT,"mod::createDefaults");
  for (i=0;*(toAdd[i].name);i++) {
    char *s=kdsValidate(&kdsMain,kdsIntern(&kdsMain,toAdd[i].name));
    sign("registering %s",s);
    anykey();
    kdsRegister(NULL,toAdd[i].name,toAdd[i].flag,toAdd[i].value);
  }
  sign("all registrations performed\n");
  kdsPolicies=(kdsNamer*)
  kdsRegister(NULL,"system.policy",KDS_SET,(kdsValue){i:0});
  kdsRegister(NULL,"ksyms.code32a",KPTR(code32a));
  kdsRegister(NULL,"koLib.misc.listCellProvider",
	      KPTR(kolistCellProvider));
  kdsRegister(NULL,"services-var.sys.kds.root",KPTR(kdsMain.root));
  kdsRegister(NULL,"services-var.sys.kds.domains.root",KPTR(&kdsMain));
  anykey();
  leave();
}

#include "kds/modhelp.c"


//#undef __FAIL_LEAVE
//#define __FAIL_LEAVE(x) xleave(kdefService*,x)
#undef __FCT_TYPE 		//#
#define __FCT_TYPE kdefService* 		//#!type
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) xleave(__FCT_TYPE,x)		//#
kdefService*		//#
//-------------------------------------------------------------------
//! process one service description
/*! Checks the services exists and process each interface
 *  If the service is new, its name is automatically interned
 *///----------------------------------------------------------------
/*kdefService **/modServiceLoad(kdefService *def)
{
  
  kdsService *svc=NULL;
  char **iname=NULL;
  int i,j;

  enter(DBINIT|DBKDS,"modServiceLoad");

  sign("checking service %s...",def->name);
  svc=(kdsService*)kdsLookup(kdsServices,def->name,NULL).ptr;
  sign("%x\n",svc);
  anykey();
  if (!svc) {
    kdsPolicy *p=NULL;
    char *interned;
    
    sign("building up service.\n");
    p=(kdsPolicy*)kdsLookup(kdsPolicies,def->policy,NULL).ptr;
    if (!p) errsign(KERR_MODPOLICY,"unkonwn policy\n");
    interned=kdsIntern(kdsPolicies->dom,def->name);
    if (!(svc=kdsSvcCtor(interned,p))) {
      kdsDiscard(kdsPolicies->dom, interned);
      fail("cannot build\n");
    }
    kdsValidate(kdsPolicies->dom, interned);
    sign("service built\n");
    anykey();
  }
  
  sign("now checking interfaces:");
  for (i=0,iname=&(def->interfaces->name); i<def->nbitf; i++) {
    if(!(iname=modCheckInterfaces(svc,iname))) {
      fail("trouble with interface ",*iname);
    } else sign(".");
    anykey();
  }
  return xleave(kdefService*,(iname));
}
		//#!<command>
#undef KOLIST_ITEM_TYPE 		//#
#undef __FCT_TYPE 		//#
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)		//#
#undef __ERRVAR 		//#
#define __ERRVAR 		//#
#undef __FAIL_RETURN(x) 		//#
#define __FAIL_RETURN(x) return x
/*#undef __FAIL_LEAVE
  #define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)*/

//-----------------------------------------------------------------------
//! installs a new server
/*! we check the required service exists then we build the server.
 *  The implementation list (kdefServer) is registered.
 *///--------------------------------------------------------------------
kStatus modLoadServer(kdsModule *mod,kdefServer *s)
{
  kdsService *svc;
  kdsServer *me;
  enter(DBKDS|DBINIT,"mod::loadServers");
  sign("looking up for services.%s...",s->service.name);
  anykey();
  svc=(kdsService*)kdsLookup(kdsServices,s->service.name,NULL).ptr;
  if (!svc) errlog(KLOG_ERROR,KERR_MODSVC,"service [%s] not found\n",
		   s->service.name);
  sign("found\nbuilding server %s...",s->id.name);
  anykey();
#ifdef __KDS_SERVER_INSTANCE__
  if (s->private) errlog(KLOG_WARNING,0,"server give obsolete private data!\n")
#endif
  me=kdsServerCtor(svc->dom,s->id.name,mod,
#ifndef __KDS_SERVER_INSTANCE__
		   s->private,
#endif
		   s->open, s->close,
		   s->respawn,s->wk,s->slp);
  mod->servers=lCons(me,mod->servers);
  sign("%x\nadding into service...",me);
  anykey();
  return intleave(kdsAddServer(svc,me,s->imps,
		  (s->queue_name)?(*s->queue_target):NULL));
}


#undef KOLIST_ITEM_TYPE 		//#
#define KOLIST_ITEM_TYPE kdsClient* 		//#!list
//-------------------------------------------------------------------------
//! registers a group of clients
/*! The registering is forgiven as soon as one client can't register
 *  All already registered clients are withdrawn
 *  If this routine fails, the module loading should be aborted
 *///----------------------------------------------------------------------
kStatus modRegisterClients(kdsModule *mod,kdefClient *c)
{
  /*#undef KOLIST_ITEM_TYPE
    #define KOLIST_ITEM_TYPE kdsClient**/
  koList *registered=NULL;
  char **nextptr;
  kdefClient *clnt=c;

  enter(DBKDS|DBINIT,"mod::registerClients");
  while (clnt->service) {
    sign("service   = (%x) '%s'\n",clnt->service,clnt->service);
    sign("interface = (%x) '%s'\n",clnt->interface,clnt->interface);
    sign("registering %s:%s(@%x)...\n",clnt->service,clnt->interface,clnt);
    anykey();
    if (!modRegisterOneClient(clnt)) {
      koList *w;
      sign("failed! removing existing clients");
      log(KLOG_ERROR,0,"Failed to register client \"%s:%s\" for module %s",
	clnt->service, clnt->interface, mod->name);

      anykey();
      for (w=registered;w;w=lCdr(w)) {
	kdsService *svc=lCar(w)->itf->svc;
	kdsUnregisterClient(lCar(w));
	kdsClientDtor(svc->dom,lCar(w));
	sign(".");
      }
      fail("impossible to register :(\n");
    }
    sign("ok\n");
    anykey();
    registered=lCons(*(clnt->target),registered);
    sign("advancing to next definition");
    for (nextptr=clnt->names;*nextptr;nextptr++)
      sign(".");
    clnt=(kdefClient*)(nextptr+1);
    sign("next client @ %x\n",clnt);
  }
  sign("okay: all done\n");
  mod->clients=registered;
  return intleave(SUCCESS);
  //#undef KOLIST_ITEM_TYPE
}
		//#!<command>
#undef KOLIST_ITEM_TYPE 		//#
#undef __FCT_TYPE 		//#
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)		//#
#undef __ERRVAR 		//#
#define __ERRVAR 		//#
#undef __FAIL_RETURN(x) 		//#
#define __FAIL_RETURN(x) return x/*
  #undef __FAIL_LEAVE
  #define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)
*/


kdsModule microKernel;
//---------------------------------------------------------------------
//! Initializes modules support
/*! Adds in KDS the symbols declared within the microkernel
 *///------------------------------------------------------------------
#undef KOLIST_ITEM_TYPE 		//#
#define KOLIST_ITEM_TYPE kdsServer* 		//#!list
/**** modinit_h ****/
kStatus modInit()
{
  kdefService *svc;
  kdefServer *srv;
  koList *servers;
  //#define KOLIST_ITEM_TYPE kdsServer*
  kStatus ok;

  enter(DBKDS|DBINIT,"mod::init");

  sign("preparing modToString glocal buffer ...\n");
  sSetup();

  sign("requesting a new semaphore:");
  if (moduleSemaphore=ksemNew(1))
    sign("%x",moduleSemaphore);
  else return intleave(FAIL);


  //  modNamers=lCons(kdsMain.root,NULL);
  kdsFlushInterner(&kdsMain);
  modCreateDefaultSets();

  sign("looking up sysstem.modules.*:");
  if (!(kdsModules=kdsLookup(NULL,"system.modules",NULL).set)) 
    return intleave(FAIL);
  sign("kdsModules @ %x, under domain %s\n",kdsModules, kdsModules->dom->name);
  rmodInit();
  sign("exporting symbols...\n");
  anykey();
  ok=modExportSymbols(&microKernel,export_symbols,KMOD_STAGE_BOOT);
  sign("processing services definitions...\n");
  anykey();
  for (svc=define_services;ok && svc->name;) {
    svc=modServiceLoad(svc);
    ok=(svc!=NULL);
    anykey();
  }
  microKernel.name="microKernel";
  microKernel.servers=NULL;
  sign("processing servers definitions...\n");
  for (srv=export_servers;ok && srv->id.name;srv++) {
    sign("server %s...",srv->id.name);
    anykey();
    ok=modLoadServer(&microKernel,srv);
    sign("%b\n",ok,"done","fail");
  }

  sign("opening servers");
  for (servers=microKernel.servers;servers;servers=lCdr(servers)) {
    kdsServer *it=lCar(servers);
    sign("(%s@%x)",it->name,it->open);
    if (it->open) it->open();
  }
  sign("\nall servers ready\n");

  sign("registering clients...\n");
  anykey();
  if (ok)
    ok&=modRegisterClients(&microKernel,define_clients);
  if (ok)
    ok&=kdsRegister(kdsModules,"microKernel",
		    KDS_OBJECT,(kdsValue){ptr:&microKernel});
  sign("registering module recognizer");
  anykey();
  kdsRegister(NULL,"system.modules.?",KPTR(&kModRecognizer));

  return intleave(ok);
  //#undef KOLIST_ITEM_TYPE
}
		//#!<command>
#undef KOLIST_ITEM_TYPE 		//#
#undef __FCT_TYPE 		//#
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)		//#
#undef __ERRVAR 		//#
#define __ERRVAR 		//#
#undef __FAIL_RETURN(x) 		//#
#define __FAIL_RETURN(x) return x
#include "kds/modload.c"

extern int initLevel;

//--------------------------------------------------------------
//! Loads a module in memory from a filename.
/*! this file is supposed to be reachable through the map() call
 *  of SOS. We also relocate the module (if needed) and link it
 *  to the rest of the system
 *
 *  Note: in some situations, we must make sure that we will not
 *  wait for the synchronizing semaphore (for instance, when we
 *  load a module requested by another one). 
 *  For convenience, we will assume that when target!=null, we're
 *  in a sub-module. This has the advantage that the legacy 
 *  calls to modLoad (throug services.sys.kds:module) will not
 *  allow recursive loading (conserving the initial semantic).
 *
 *  \ingroup kds
 *///-----------------------------------------------------------
#undef KOLIST_ITEM_TYPE 		//#
#define KOLIST_ITEM_TYPE kdsServer* 		//#!list
#undef __ERRVAR 		//#
#define __ERRVAR toret= 		//#!errvar
#undef __FAIL_RETURN(x) 		//#
#define __FAIL_RETURN(x) { __ERRVAR x; goto moveout;}		//#!error
kStatus modLoad(char *name, kdsModule **target)
{
  /*#define KOLIST_ITEM_TYPE kdsServer*
    #undef __FAIL_RETURN
    #define __FAIL_RETURN(x) {toret=x; goto moveout;}
  */
  int toret=FAIL;
  void *mapped=NULL;
  void *placed=NULL;
  kdsModule *mod=NULL;
  int modtype;
  int fullsize;
  kStatus registered=FAIL;
  kStatus initialized=FAIL;


  //---[1]--> loading & filetype checking <---------------------
  enter(DBFILE,"mod::load");
  if (!target) ksemWait(moduleSemaphore);
  seterrno(0);
  sign("mapping file %s...",name);

  mapped=sfsMap(name,&fullsize);

  sign("mapped @ %x\n",mapped);
  if (!mapped) errlog(KLOG_ERROR,KERR_MODMAP,"cannot map\n");
  if (!(modtype=modCheck(mapped))) { fail("bad module\n");}
  else {
    sfsHeader *sfs=(sfsHeader*)mapped;
    modHeader *head=(modHeader*)(mapped+sizeof(sfsHeader));
    kdefModule *link=NULL;

    //---[2]---> relocation <-----------------------------------
    sign("checking name... ");
    {
      kdsModule *m;
      if (m=_kds_("system.modules",head->name).ptr) {
	if (target) *target=m;
	errsign(KERR_MODREG,"already registered module exists");
      }
    }
    if (!(placed=modPlace(mapped))) fail("cannot place\n");

    sign("placed @ %x\n",placed);
    sign("sfs header @ %x -- mod header @ %x\n",sfs,head);
    link=(kdefModule*)(placed+sfs->entry);
    sign("link informations @ %x\n",link);
    anykey();
    if (strncmp(link->magic,MOD_LINK_MAGIC,4)) 
      errsign(KERR_MODSTRUCT,"bad module");

    //---[3]---> new module declaration <----------------------
    sign("creating module descriptor");
    anykey();
    mod=(kdsModule*)kalloc(KMEM_KDS,sizeof(kdsModule));
    *mod=(kdsModule){
      name:kdsIntern(kdsModules->dom,head->name),
      base:placed,
      size:head->runsize,
      level:initLevel,
      type:modtype,
      reset:link->reset,
    };

    dump_mod(mod);
    anykey();

#ifdef __MOD_DEPENDENCIES__
    mod->filename=(char*) kalloc(KMEM_KDS,strlen(name)+1);
    strcpy(mod->filename,name);
#endif
    
    sign("module %x = %s\n",mod,mod->name);
    sign("registering...\n");
    anykey();
    if (!kdsRegister(_kds("system.modules").set,mod->name,
		     KDS_OBJECT,(kdsValue){ptr:mod})) 
      fail("cannot register new module :(");
    registered=SUCCESS;
    //---[4]---> Installation & linking <---------------------
    sign("installing... ");
    anykey();
    rmodAdd(mod);

    if (!modLink(link,mod)) {
      fail("link failed");
    } else {
      koList *servers;
      kStatus (*init)()=NULL;

      init=link->init;
      //---[5]---> making available <--------------------------
#ifdef __MOD_V1_1__
      sign("wiping bss (%x .. %x)\n",placed+head->bodysz,placed+head->runsize);
      memset(placed+head->bodysz,0,head->runsize-head->bodysz);
#endif
      sign("opening servers");
      for (servers=mod->servers;servers;servers=lCdr(servers)) {
	kdsServer *it=lCar(servers);
	sign("(%s@%x)",it->name,it->open);
	if (it->open) it->open();
      }
      sign("\nall servers ready\n");
      sign("init = %x",init);
      if (init) {
	sign("initialization function detected @ %x...\n",init);
	initialized=init();
	if (!initialized) errlog(KLOG_ERROR,0,"module initialisation failed");
	sign("module initialized.\n");
      } else initialized=SUCCESS;
      log(KLOG_LOG,0,"module %s loaded @ %x",mod->name,mod->base);
    }
  }
  kdsValidate(kdsModules->dom, mod->name);
  if (!target) ksemSignal(moduleSemaphore);
  seterrno(KERR_OK);

  if (target) *target=mod;
  return intleave(initialized);
 moveout:
  sign("something went wrong : recovering ...");
  if (registered) kdsUnregister(_kds("system.modules").set,mod->name);
  if (mod && mod->name) kdsDiscard(kdsModules->dom,mod->name);
  /* we should have a rmodDel() too ... */
  if (mod) kfree(mod);
  if (placed) kfree(placed);
  if (!target) ksemSignal(moduleSemaphore);
  return toret;
  /*#undef __FAIL_RETURN
    #define __FAIL_RETURN(x) return x
    #undef KOLIST_ITEM_TYPE
  */
}
		//#!<command>
#undef KOLIST_ITEM_TYPE 		//#
#undef __FCT_TYPE 		//#
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)		//#
#undef __ERRVAR 		//#
#define __ERRVAR 		//#
#undef __FAIL_RETURN(x) 		//#
#define __FAIL_RETURN(x) return x
//#define KOLIST_ITEM_TYPE void*
#undef KOLIST_ITEM_TYPE 		//#
#define KOLIST_ITEM_TYPE void* 		//#!list
//-------------------------------------------------------------
//! Removes a module from memory
/*! WARNING: the name we use for remove is NOT the one used for
 *  installation (but the one found in the file as modulename)
 *  the module called "microKernel" will never be removable
 *  \ingroup kds
 *///----------------------------------------------------------
kStatus modRemove(char *modname) 
{
  kdsModule *mod;
  koList *item;
  
  enter(DBFILE,"mod::remove");
  sign("retrieving module %s... ", modname);
  mod=(kdsModule*)_kds_("system.modules",modname).ptr;
  if (mod->refcount) {
     errlog(KLOG_WARNING,KERR_MODUNKNOWN,"module %s still used (%i)",
     mod->name,mod->refcount);
  }
  if (!mod) {errsign(KERR_NOENT,"no such module :(");}
  else if (mod==&microKernel){ 
    errlog(KLOG_WARNING,KERR_NOENT,"cannot remove microKernel");
  }
  sign("%x\n",mod);
  anykey();
#ifndef __KMOD_LAZY_REMOVE__  
  ksemWait(moduleSemaphore);
  rmodDel(mod);
  if (!mod->reset || mod->reset()) {
    modUnlink(mod);
    modUnload(mod);
    
    sign("releasing module body memory\n"); anykey();
    kfree(mod->base);
    sign("unregistering module\n");  anykey();
    kdsUnregister(_kds("system.modules").set,mod->name);
    sign("releasing module descriptor memory\n");  anykey();
    kfree(mod);
  } else {
    log(KLOG_LOG,0,"module %s cannot be removed\n",modname);
  }
  ksemSignal(moduleSemaphore);
#endif  
  leave();
}
		//#!<command>
#undef KOLIST_ITEM_TYPE 		//#
#undef __FCT_TYPE 		//#
#undef __FAIL_LEAVE(x) 		//#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)		//#
#undef __ERRVAR 		//#
#define __ERRVAR 		//#
#undef __FAIL_RETURN(x) 		//#
#define __FAIL_RETURN(x) return x
#include "tests/modules.c"

/**** modinit ****
	{"kernel internal modules",INIT_STAGE3|INIT_USES,modInit,modTest},
	{"external modules",INIT_STAGE3|INIT_MODS,modLoadAll},
        {"multitasking modules",INIT_STAGE5|INIT_MODS,modLoadMore},
******************/


//-------------------------------------------------------------
//! Loads all modules in the modList file.
//-------------------------------------------------------------
/**** modinit_h ****/
kStatus modLoadAll()
{
  enter(DBFILE,"mod::loadAll");
  return intleave(modLoadList("modlist\0"));
}
/**** modinit_h ****/
kStatus modLoadMore()
{
  enter(DBFILE,"mod::loadMore");
  return intleave(modLoadList("modlist2"));
}

extern int skiplevel;

kStatus modLoadList(char* listfile)
{
  char *list=NULL;
  int filesize;
  int i;

  list=sfsMap(listfile,&filesize);

  if (list) {
#ifdef __PARANOIA__
    /** just to force a check of ALLOCATOR coherency */
    kfree(kalloc(KMEM_KERNEL,1));
#endif
    for (i=0;i<filesize;i+=8,list+=8) {
      kprint("Loading [%C%s%C]...",CON_COLOR(WHITE,BLACK),list,
	     CON_COLOR(LGREY,BLACK));
      if (modLoad(list,NULL))
	kprint("%Cdone%C\n",CON_COLOR(LGREEN,BLACK),CON_COLOR(LGREY,BLACK));
      else {
	kprint("%Cfailed%C\n",CON_COLOR(LRED,BLACK),CON_COLOR(LGREY,BLACK));
	log(KLOG_ERROR,KERR_SYMDUP,"cannot load requested module %s (%i)",
		list,errno);
	return FAIL;
      }
#ifdef __INTERACTIVE_INIT__
      skiplevel=-1;
#endif
      anykey();
    }
  }
  return SUCCESS;
}
