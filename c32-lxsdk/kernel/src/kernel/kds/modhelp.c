/******************************************************************************
 ** File included by src/kernel/modules.c
 ** this holds the utility function that will be usefull for main module
 ** module management
 **--------------------------------------------------------------------------**
 ** Initial release : pype - 27.06.01 - CTRL-W-Y from modules.c
 ** Last change :
 **  pype - 20.04.02 - updated for automatic symbols
 **  pype - 20.05.02 - updated for modules dependencies.
 ** Last debug :
 **  pype - 21.04.02 - enforcing GROUP command use group names :)
 *****************************************************************************/

#include <koLib/strbuff.h>
#include <sys/kvars.h>
//#define __PARANOIA__

//======[ Utility functions ]==================================================
/* These functions are used by module loader for boring actions
 */


//-----------------------------------------------------------------------------
//! exports a symbol
/*! - If the symbol has already been intern()ed, we just try to register() it
 *  - If the symbol requires intern()ment and that it has already been
 *    register()ed, the the internment is discard()ed.
 *///--------------------------------------------------------------------------
kStatus modExportOneSymbol(kdefSyms *def)
{
  char *interned;
  byte type;
  enter(DBINIT|DBKDS|DBSUB,"mod::exportOneSymbol");
  sign("interning ...");
  interned=kdsIntern(lCar(modNamers)->dom,def->name);
  sign("registering ...");
  anykey();
  if(!kdsRegister(lCar(modNamers),interned,kdsExportType(def->type),
		  (kdsValue){ptr:def->value})) {
    sign("discarding ...");
    anykey();
    kdsDiscard(lCar(modNamers)->dom,interned);
    kdsLookup(lCar(modNamers),def->name,&type);
    if (type!=KDS_INVALID)
      log(KLOG_WARNING,KERR_SYMDUP,"symbol %s already registered\n",def->name);
    else fail("cannot register symbol %s",def->name);
  } else {
    sign("validating ...");
    anykey();
    kdsValidate(lCar(modNamers)->dom,interned);
  }
  sign("all done\n");
  return intleave(SUCCESS);
}

//! remove unneeded symbols from KDS on module removal.
/*! Note that all exported symbols won't necessarily be removed:
 *  only pointers to region within the address range of the module (which
 *  are likely to become invalid when the module is gone) are prone to 
 *  removing.
 */
kStatus modRemoveOneSymbol(kdefSyms *def,kdsModule *referrer)
{
  void *ptr;
  byte type;
  enter(DBINIT|DBKDS|DBSUB,"mod::removeOneSymbol");
  
  ptr=kdsLookup(lCar(modNamers),def->name,&type).ptr;
  if (type==KDS_ATOMIC|KDSA_POINTER && ptr>=referrer->base &&
      ptr<referrer->base+referrer->size) {
    sign("symbol is about to be unregistered");
    return intleave(kdsUnregister(lCar(modNamers),def->name));
  }
  return intleave(SUCCESS); // << we weren't supposed to removed it :)
}

kStatus modCreateGroup(kdefSyms *def)
{
  kdsNamer *n;
  byte type=0;
  char *c;

  enter(DBKDS|DBINIT|DBSUB,"mod::createGroup");
  sign("checking existence ...\n");
  n=kdsLookup(lCar(modNamers),def->name,&type).set;
  sign("type=%i",type);
  switch (type&KDS_TYPEMASK) {
  case  KDS_INVALID:
    sign("creating...\n");
    if(!(n=(kdsNamer*)kdsRegister(lCar(modNamers),
				  c=kdsIntern(lCar(modNamers)->dom,def->name),
				  KDS_SET,(kdsValue){i:0}))) {
      kdsDiscard(lCar(modNamers)->dom,c);
      fail("cannot create group\n");
    }
    kdsValidate(lCar(modNamers)->dom,c);
    type=KDS_SET;
    /* continues as a KDS_SET */
 case  KDS_SET:
   sign("pushing namer %x",n);
   modNamers=lCons(n,modNamers);
   return intleave(SUCCESS);
 case KDS_OBJECT: {
   /*
    * for identifications purpose, we push a 'nil' before the object namer
    */
   kdsNamer* newNamer=(kdsNamer*)kdsWrapObject(lCar(modNamers),n);
   modNamers=lCons(newNamer,lCons((void*)-1,modNamers));
   return intleave(newNamer!=NULL);
   break;
 }
 default:
   log(KLOG_ERROR,KERR_SYMREG,"%s is not a group!",def->name);
   return intleave(FAIL);
  }
}

kStatus modImportOneSymbol(kdsModule *mod,kdefSyms *def)
{
  kdsValue v;
  byte type;

  enter(DBKDS|DBINIT|DBSUB,"mod::importOne");

  v=kdsLookup(lCar(modNamers),def->name,&type);
  if (type==KDS_ATOMIC|KDSA_POINTER)
     rmodFindOwner(v.ptr,mod);

  if (type!=KDS_INVALID) {
    sign("symbol found: mov[%x],%x\n",def->value,v.i);
    *(int*)def->value=v.i;
  } else log(KLOG_WARNING,0,"cannot find symbol %s in KDS",def->name);
  return intleave(SUCCESS);
}


//! translates a pointer if it wasn't pre-relocated.
void modTranslate(kdsModule *mod, dword* target)
{
  sign("translate : %x+%x =", *target,mod->base);
  (*target)+=(dword)mod->base;
  sign("%x\n",*target);

}

//! import an automatically-requested symbol, and do the linkage.
/*! automatically-requested symbols don't use an intermediate pointer
 *  for calling, so there might be several places where the resolved
 *  value has to be stored.
 */
kStatus modAutoImportOne(kdsModule *mod, kdefSyms *def)
{
  kdsValue v;
  byte type;
  dword *relocs;

  union {
    dword raw;
    struct kmodXReloc rel;
  } xr;

  enter(DBKDS|DBINIT|DBSUB,"mod::auto-importOne");
  v=kdsLookup(lCar(modNamers),def->name,&type);
  if (!(type&KDS_ATOMIC)) {
    errlog(KLOG_ERROR,KERR_SYMMISS,
	   "missing/bad-typed mandatory symbol %s",def->name);
  }
  sign("returned value %x",v.ptr);
  if (type==KDS_ATOMIC|KDSA_POINTER)
	rmodFindOwner(v.ptr,mod);
  /*    errlog(KLOG_ERROR,KERR_SYMMISS,
	"symbol %s belongs to no module!",def->name);
  */
  sign("linking to %s",def->name);
  for (relocs=(dword*)def->value; relocs!=KMOD_RELOC_ENDOFLIST ;
       relocs = (dword*) xr.rel.next) {
    sign("reloc = %x+%x -- ",relocs,mod->base);
    anykey();
    relocs=(dword*)(((void*)relocs)+(dword)mod->base);
    if ((void*)relocs<mod->base || (void*)relocs>mod->base+mod->size) {
      errlog(KLOG_SEVERE,KERR_SYMMISS,
	     "invalid relocation %x out of %x..%x",
	     relocs,mod->base,mod->base+mod->size);
    }
    xr.raw=*relocs;
    sign("read value %x\n",xr.raw);
    anykey();
    if (xr.rel.offset==-KMOD_RELOC_RELATIVE) {
      sign("relative relocation : [%x]:=%x (->%x)\n",
	   relocs,(v.ptr-(void*)(relocs+1)), v.ptr);
      *relocs=(dword)(v.ptr-((void*)(relocs+1)));
    } else {
      sign("absolute relocation : [%x]:=%x\n",
	   relocs,v.ptr+xr.rel.offset);
      *relocs=(v.i+xr.rel.offset);
    }
  }
  sign("done\n");
  return intleave(SUCCESS);
}



//! Adds every symbol exported by the module
/*! KDS2.0 extension: the module parameter is provided for automatic 
 *  importation processing. (?) During the 'legacy' import/export process,
 *  the module is left NULL.
 */
kStatus modExportSymbols(kdsModule *mod, kdefSyms *def, kdefLoadingStage stg)
{
  byte type;
  char* interned;

  enter(DBINIT|DBKDS,"modExportSymbols");

  modNamers=lCons(kdsMain.root,NULL);

  while (def->type!=KDSX_END) {
    if (stg==KMOD_STAGE_AUTO) anykey();
    else sign("processing (%x)\"%s\" ",def->name,def->name);
    switch(def->type&KDSX_COMMANDMASK) {
    case KDSX_SYMBOL:
      sign("regular symbol for exports\n");
      if (stg!=KMOD_STAGE_UNLOAD) {
	if (!modExportOneSymbol(def)) fail("Cannot export!\n");
      }	else 
	modRemoveOneSymbol(def,mod);
      break;
    case KDSX_GROUP:
      sign("symbols set\n");
      if (stg==KMOD_STAGE_AUTO)
	modTranslate(mod,(dword*)&(def->name));
      if (!modCreateGroup(def)) fail("cannot create group!\n");
      anykey();

      break;
    case KDSX_ENDGROUP: {
      kdsNamer *previous=lCar(modNamers);
      sign("end of group\n");
      if (!(modNamers=lCdr(modNamers)))
	log(KLOG_ERROR,KERR_MODSTRUCT,"unbalanced group lines");
      anykey();
      if (lCar(modNamers)==(void*)-1) {
	sign("wrapper destruction");
	kdsNamerDtor(previous);
	if (!(modNamers=lCdr(modNamers)))
	  log(KLOG_SEVERE,KERR_MODSTRUCT,
	      "unbalanced group lines after wrapper deletion");
      }
      break;
    }
    case KDSX_IMPORT:
      if (stg!=KMOD_STAGE_UNLOAD) {
	sign("imported symbol");
	modImportOneSymbol(mod,def);
      }
      break;
    case KDSX_SYMPORT:
      if (stg==KMOD_STAGE_AUTO) {
	sign("automatic import");
	modTranslate(mod,(dword*)&(def->name));
	if (!modAutoImportOne(mod,def)) 
	  fail("missing mandatory symbol");
      } else fail("automatic importation out of automatic list");
      break;
    default:
      log(KLOG_ERROR,KERR_MODSTRUCT,"unknown entry type %x\n",def);
    }
    def++;
    sign("done\n");
  }

  lDiscard(modNamers);

  return intleave(SUCCESS);
}


#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(char**,x)

//------------------------------------------------------------------
//! Checks the interface defined by a string list 'iname'.
/*! The first string is the interface name.
 *  The second is the base interface name (if required)
 *  Other strings are methods names
 *
 *  If the interface did not exist priorly, all names got intern()ed
 *///---------------------------------------------------------------
char **modCheckInterfaces(kdsService *svc,char **iname)
{
  kdsInterface *itf;
  char **mname=NULL;
  int j;

  enter(DBKDS|DBINIT,"modCheckInterfaces");
  sign("[");
  if (itf=kdsGetInterface(svc,*iname,KDSS_NONE)) {
    // Already defined interface. Checks definitions match
    sign("%s present\n",*iname);
    anykey();
    for(j=0,mname=iname+2;j<itf->nbmethods && *mname;j++,mname++)
      if(!kdsGetMethod(itf,*mname)) {
	errsign(KERR_MODMTHD,"bad method %s\n",*mname);
      } else sign(".");
    if (j<itf->nbmethods || *mname) 
      errsign(KERR_MODMTHD,"wrong methods count\n");
  }
  else {
    kdsInterface *up;
    char *interned;
    
    // build the interface
    // mname = list of methods names
    // j = amount of methods
    sign("building up %s:\n",*iname);
    anykey();
    for(mname=iname+2,j=0;*mname;mname++) j++;
    
    sign("looking up for interface %s (for extension)...\n",*(iname+1));
    up=*(iname+1)?kdsGetInterface(svc,*(iname+1),KDSS_NONE):NULL;
    sign("checking %x...\n",up);
    if (*(iname+1) && !up) 
      errsign(KERR_MODBASEITF,"cannot find %s\n",*(iname+1));

    if (!(itf=kdsInterfaceCtor(j,up)))
      errsign(KERR_MODUNKNOWN,"cannot create interface\n");

    sign("interface created: adding methods");
    for(mname=iname+2,j=0;*mname;mname++) {
      kdsAddMethod(itf,interned=kdsIntern(svc->dom,*mname));
      kdsValidate(svc->dom,interned);
      sign("%s.",interned);
      anykey();
    }

    // then add it to the service.
    sign("\nadding to service\n");
    if (!kdsAddInterface(svc,kdsIntern(svc->dom,*iname),itf)) 
      errsign(KERR_MODUNKNOWN,"something wrong :(\n");

    kdsValidate(svc->dom,interned);
  }
  sign("all done\n");
  leave();
  return mname+1;
}

#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)

//-------------------------------------------------------------------
//! registers a client definition
/*! Checks the required service exists and the corresponding 
 *  interface is available, then registers the client on this interface
 *
 *  memory for pointers table is automatically allocated
 *///----------------------------------------------------------------
kStatus modRegisterOneClient(kdefClient *c)
{
  kdsService *svc;
  kdsInterface *itf;
  void* mthtbl;
  int nbmth;

  enter(DBKDS|DBINIT,"mod::registerClient");
  sign("looking up for services.%s...",c->service); anykey();
  svc=(kdsService*)kdsLookup(kdsServices,c->service,NULL).ptr;
  if (!svc) errsign(KERR_MODSVC,"service [%s] not found\n",c->service);
  
  itf=kdsGetInterface(svc,c->interface,KDSS_NONE);
  if (!itf) fail("unknown interface\n");
  sign("computing interfaces size...\n"); anykey();
  if (c->names[0]==NULL) nbmth=itf->nbmethods;
  else for(nbmth=0;c->names[nbmth];nbmth++);
  sign("allocating a %i sized bloc for methods table\n",nbmth);
  mthtbl=kalloc(KMEM_KDS,sizeof(void*)*(nbmth+1));
  sign("got %x",mthtbl);
  sign("adding client..."); anykey();
  if (!(*(c->target)=kdsAddClient(svc,c->interface,
				  c->names,(kdsProcPtr**)mthtbl)))
    fail("cannot register client\n");
  sign("ok\n");
  anykey();
  return intleave(SUCCESS);
}

/********************************************************************
 **  system.modules recognizer
 ********************************************************************/

char *modToString(kdsRecognizer*, kdsModule* mod);
//! system.modules.* recognizer.
/*! this recognizer will give modules a 'toString' function. Future
 *  extensions should allow it to read base, limit, dependencies, etc.
 *  as well ...
 */
kdsRecognizer kModRecognizer={
   _class:"system.modules.?",
   tostring:(kdsToStringFct*)modToString,
};


char *modToString(kdsRecognizer* recognizer, kdsModule* mod)
{

#ifdef __NO_STRING_BUFFERS__
   static char buffer[80];
   enter(DBKDS|DBMISC,"system.modules.?");
   kprints(buffer,80,"kModule (base=%x, limit=%x, type=%1i)",
	   mod->base,mod->base+mod->size-1,mod->type);
   return xleave(char *,buffer);
#else

   char *m;
   kStringBuffer *sb=sCurrent();
   if (!sb || !sb->cbuffer) return "<string buffer needed>";
   enter(DBKDS|DBMISC,"system.modules.?");
   m=sb->cbuffer+sb->used;
   sb->used+=kprints(m,sb->max-sb->used,
		     "kModule ([%x..%x], type=%1i, ref=%i)",
		     mod->base,mod->base+mod->size-1,mod->type,mod->refcount);
   return xleave(char*, m);
#endif
}


#ifdef __MOD_DEPENDENCIES__
#include <koLib/setavl.h>

/*! modules dependencies support. 
 *  the rmod_object is stored in allMods.
 *  comparison is made based on a keypair (just like memory objects :(
 */

typedef struct rmod_object {
  avlNode pointers;
  kdsModule *mod;
} rmod_object;


avlTree *allMods=NULL;

int rmodCompare(void *rmod1, void *rmod2)
{
  kdsModule *key1=*(kdsModule**)rmod1;
  kdsModule *key2=*(kdsModule**)rmod2;
  enter(DBKDS|DBSTORE,"rmod::Compare");
  sign("key1:%x(@%x), key2:%x(@%x)\n",key1,rmod1,key2,rmod2);
  anykey();
  sign("k1=[%x .. %x], k2=[%x .. %x]",key1->base,key1->base+key1->size,
	key2->base,key2->base+key2->size-1);
  anykey();
  if (key1->base > key2->base+key2->size-1) return intleave(1);
  if (key2->base > key1->base+key1->size-1) return intleave(-1);
  return intleave(0);
}

kStatus rmodAdd(kdsModule *mod)
{
  rmod_object *obj;
  enter(DBKDS|DBSTORE,"rmod::add");
  obj=kalloc(KMEM_KDS,sizeof(rmod_object));
  *obj=(rmod_object){mod:mod};
  mod->refcount=0;
  mod->depends=NULL;
  sign("using new obj@%x for %s",obj,mod->name);
  anykey();
  if (!allMods) fatal("allMods tree undefined");
  if (obj) {
    if (avlAdd(allMods,obj,NULL)) return intleave(SUCCESS);
    kfree(obj);
  }
  return intleave(FAIL);
}

#undef KOLIST_ITEM_TYPE
#define KOLIST_ITEM_TYPE kdsModule*

kStatus rmodDel(kdsModule *mod)
{
  rmod_object *obj;
  enter(DBKDS|DBSTORE,"rmod::del");
  sign("removing module %x(%s) from the tree\n",mod,mod->name);
  obj=(rmod_object*)avlDel(allMods,&mod);
  if (obj) {
    koList *m;
    sign("received handler@%x",obj);
    anykey();
    kfree(obj);
    sign("decreasing refcount for dependencies:");
    anykey();
    for (m=mod->depends;m;m=lCdr(m)) {
      sign("[%s]",lCar(m));
      lCar(m)->refcount--;
    }
    sign("done.\n dropping list...");
    lDiscard(mod->depends);
    return intleave(SUCCESS);
  }
  return intleave(FAIL);
}



//! looks in the allMod tree to find out which module has declared sym
/*! That exporter module will have his refcount increased and the
 *  requester module will include the exporter in its dependencies list.
 */
kStatus rmodFindOwner(void *sym, kdsModule *requester)
{
  kdsModule lookfor={
    base:sym,
    size:0,
  };
  kdsModule *key=&lookfor;
  rmod_object *obj;
  if (!allMods) fatal("allMods tree undefined");
  obj=(rmod_object*) avlFind(allMods,&key);
  enter(DBKDS|DBSTORE,"rmod::findOwner");
  if (obj) {
    kdsModule *exporter=obj->mod;
    koList *kl;

    sign("looking for %s in %s dependencies",exporter->name,requester->name);
    for(kl=requester->depends;kl;kl=lCdr(kl)) {
      if (lCar(kl) == exporter) return intleave(SUCCESS);
      sign(".");
    }
    sign("not found.\n adding new dependency");
    requester->depends=lCons(exporter,requester->depends);
    exporter->refcount++;
    return intleave(SUCCESS);
  } else errsign(KERR_UNKNOWN,"symbol in unknonw region");
}

#undef KOLIST_ITEM_TYPE

kStatus rmodInit()
{
  allMods=avlCtor(sizeof(rmod_object),
		  sizeof(kdsModule*),
		  rmodCompare);
  return allMods!=NULL;
}
#endif
#undef __PARANOIA__
