/******************************************************************************
 ** File included by src/kernel/modules.c
 ** this holds the utility function that will be usefull for main module
 ** module management
 **--------------------------------------------------------------------------**
 ** Initial release : pype - 27.06.01 - CTRL-W-Y from modules.c
 ** Last change :
 **  pype - 20.04.02 - updated for automatic symbols
 ** Last debug :
 **  pype - 21.04.02 - enforcing GROUP command use group names :)
 *****************************************************************************/

#include <koLib/strbuff.h>

//#define __PARANOIA__
#define MISSING "ksyms.seg.free"
#define MISSING_FINAL "free"
extern int DbMsk;
extern int skiplevel;

#ifdef __PARANOIA__
int saw_missing=0;
checkKalloc()
{
   int missing_present;

   missing_present=kdsLookup(NULL,MISSING,NULL).i;
   if (saw_missing && !missing_present)
	error(MISSING "HAS DISAPPEARED");
}

void showKdsBinding(struct kdsBinding* b)
{
   sign("  [%s#%x] = %x\n",b->key.full,b->key.hash,b->value.i);
}

static inline registering_test(kdefSyms *def)
{
  if (strcmp(def->name,MISSING_FINAL)==0) {
	DbMsk|=DBSTORE;
	saw_missing=1;
	log(KLOG_LOG,0,"saw" MISSING_FINAL ", def->name: %s",
		def->name);
	skiplevel=-1;
	anykey();
	btShow(lCar(modNamers)->store->set,showKdsBinding);
  }
}
#endif
//======[ Utility functions ]==================================================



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

  interned=kdsIntern(def->name);
#ifdef __PARANOIA__
  registering_test(def);
  kprint("%s ",interned);
#endif
  sign("registering ...");
  anykey();
  if(!kdsRegister(lCar(modNamers),interned,kdsExportType(def->type),
		  (kdsValue){ptr:def->value})) {
    sign("discarding ...");
    anykey();
    kdsDiscard(interned);
    kdsLookup(lCar(modNamers),def->name,&type);
    if (type!=KDS_INVALID)
      log(KLOG_WARNING,KERR_SYMDUP,"symbol %s already registered\n",def->name);
    else fail("cannot register symbol %s",def->name);
  } else {
    sign("validating ...");
    anykey();
    kdsValidate(interned);
  }
#ifdef __PARANOIA__
  registering_test(def);
  checkKalloc();
#endif
  sign("all done\n");
  return intleave(SUCCESS);
}


kStatus modCreateGroup(kdefSyms *def)
{
  kdsNamer *n;
  byte type=0;
  char *c;

  enter(DBKDS|DBINIT|DBSUB,"mod::createGroup");
#ifdef __PARANOIA__
  kprint("%s:(",def->name);
#endif
  sign("checking existence ...\n");
  n=kdsLookup(lCar(modNamers),def->name,&type).set;
  sign("type=%i",type);
  switch (type&KDS_TYPEMASK) {
  case  KDS_INVALID:
    sign("creating...\n");
    if(!(n=(kdsNamer*)kdsRegister(lCar(modNamers),
				  c=kdsIntern(def->name),
				  KDS_SET,(kdsValue){i:0}))) {
      kdsDiscard(c);
      fail("cannot create group\n");
    }
    kdsValidate(c);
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
   kdsNamer* newNamer=kdsWrapObject(lCar(modNamers),n);
   modNamers=lCons(newNamer,lCons((void*)-1,modNamers));
   return intleave(newNamer!=NULL);
//   fatal("unsupported access to objects in modload");
   break;
 }
 default:
   log(KLOG_ERROR,KERR_SYMREG,"%s is not a group!",def->name);
   return intleave(FAIL);
  }
}

kStatus modImportOneSymbol(kdefSyms *def)
{
  kdsValue v;
  byte type;

  enter(DBKDS|DBINIT|DBSUB,"mod::importOne");

  v=kdsLookup(lCar(modNamers),def->name,&type);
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
  sign("linking to %s",def->name);
  for (relocs=(dword*)def->value; relocs!=KMOD_RELOC_ENDOFLIST ;
       relocs = (dword*) xr.rel.next) {
    sign("reloc = %x+%x -- ",relocs,mod->base);
    anykey();
    relocs=(dword*)(((void*)relocs)+(dword)mod->base);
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

  while (def->type!=KDSX_END) {
    if (stg==KMOD_STAGE_AUTO) anykey();
    else sign("processing (%x)\"%s\" ",def->name,def->name);
    switch(def->type) {
    case KDSX_SYMBOL:
      sign("regular symbol for exports\n");
      if (!modExportOneSymbol(def))
	fail("Cannot export!\n");
      break;
    case KDSX_GROUP:
      sign("symbols set\n");
      if (stg==KMOD_STAGE_AUTO)
	modTranslate(mod,(dword*)&(def->name));
      if (!modCreateGroup(def))
	fail("cannot create group!\n");
      anykey();

      break;
    case KDSX_ENDGROUP: {
      kdsNamer *previous=lCar(modNamers);
      sign("end of group\n");
      if (!(modNamers=lCdr(modNamers)))
	log(KLOG_ERROR,KERR_MODSTRUCT,"unbalanced group lines");
#ifdef __PARANOIA__
      kprint(")");
#endif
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
      sign("imported symbol");
      modImportOneSymbol(def);
      break;
    case KDSX_SYMPORT:
      if (stg==KMOD_STAGE_AUTO) {
	sign("automatic import");
	modTranslate(mod,(dword*)&(def->name));
//	modTranslate(mod,(dword*)&(def->value));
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
      kdsAddMethod(itf,interned=kdsIntern(*mname));
      kdsValidate(interned);
      sign("%s.",interned);
      anykey();
    }

    // then add it to the service.
    sign("\nadding to service\n");
    if (!kdsAddInterface(svc,kdsIntern(*iname),itf)) 
      errsign(KERR_MODUNKNOWN,"something wrong :(\n");

    kdsValidate(interned);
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

char *modToString(kdsRecognizer*, kdsModule* mod);

kdsRecognizer kModRecognizer={
   _class:"system.modules.?",
   tostring:modToString,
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
		     "kModule (base=%x, limit=%x, type=%1i)",
		     mod->base,mod->base+mod->size-1,mod->type);
   return xleave(char*, m);
#endif
}

#undef __PARANOIA__
