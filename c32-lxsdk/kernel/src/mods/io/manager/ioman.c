/*******************************************************************
 ** Input/Output subsystem ...                                    **
 ** IO resources manager.                                         **
 **---------------------------------------------------------------**
 ** Initial release : Pype - 10.02.03                             **
 ** Last Debug :                                                  **
 ** Pype -- 11.03.03 : system.io may have been registered earlier.**
 *******************************************************************/
@plugin "client.pl","symbols.pl"
symbols "ioman";
client "sys.iobroker":ondemand as brk=KDS_LOCAL_LINK;

#include <sys/io.h>
#include <sys/kds.h>
#include <sys/kdsobj.h>
#include <sys/display.h>
#include <koLib/strbuff.h>
#include <koLib/setavl.h>
#include <drivers.h>
#include <resource.h>
#include <koLib/arrays.h>
#include "noexport.h"

int ioCompare(void* k1, void* k2)
{
  ioResource **r1=k1, **r2=k2;

  enter(DBIO|DBSTORE,"io::compare");
  if ((*r1)->clss!=(*r2)->clss) return (*r1)->clss - (*r2)->clss;
  switch((*r1)->clss) {
  case IO_MEMORY:
    if ((*r1)->req.mem.lo > (*r2)->req.mem.hi) return intleave(1);
    if ((*r2)->req.mem.lo > (*r1)->req.mem.hi) return intleave(-1);
    return intleave(0);
  case IO_PORTS:
    if ((*r1)->req.ports.lo > (*r2)->req.ports.hi) return intleave(1);
    if ((*r2)->req.ports.lo > (*r1)->req.ports.hi) return intleave(-1);
    return intleave(0);
  case IO_DMACHANNEL:
    return intleave((int)(*r1)->req.dma-(int)(*r2)->req.dma);
  case IO_IRQCHANNEL:
    return intleave((int)(*r1)->req.irq-(int)(*r2)->req.irq);
  default:
    return intleave(0);
  }
  return intleave(0);
}


char *ioToString(kdsRecognizer *oracle, kdsObject  obj)
{
  //  int n;
  char *buf;
  kStringBuffer *sb=sCurrent();

  ioResource* res=obj;

  static char *formats[]={
    [IO_INVALID] "invalid", 
    [IO_MEMORY] "memory range [%x .. %x]", 
    [IO_PORTS] "io ports range [%x .. %x]", 
    [IO_DMACHANNEL] "dma channel %i", 
    [IO_IRQCHANNEL] "irq channel %i",
  };

  if (!sb) return "<string buffer required>";  
  enter(DBKDS|DBSUB,"kdsObject::toString()");
  
  buf=sb->cbuffer+sb->used;
  sb->used+=kprints(buf,sb->max-sb->used,formats[res->clss],
		    res->clss==IO_PORTS?res->req.ports.lo:res->req.mem.lo,
		    res->clss==IO_PORTS?res->req.ports.hi:res->req.mem.hi);
		    
  return xleave(char*, buf);
}

dword ioLookup(kdsRecognizer* oracle, kdsObject obj, 
	       char *path, byte *type)
{
  dword v=0;
  static char *mio_fields[]={"ID","owner","lo","hi",NULL};
  static char *irqdma_fields[]={"ID","owner","channel",NULL};
  ioResource* res=obj;
  byte tp=KDS_INVALID;

  enter(DBKDS|DBSTORE,"ioRecognizer::lookup");
  sign("requested %s on %x",path,obj);
  switch(*path) {
  case '*':
    sign("building field enumerator");
    v=(dword) acNew((res->clss<IO_DMACHANNEL)?mio_fields:irqdma_fields);
    tp=KDS_ATOMIC|KDSA_POINTER;
    break;
  case 'I':
    v=res->uid; tp=KDS_ATOMIC|KDSA_INT;
    break;
  case 'o':
    v=(dword)res->owner; tp=KDS_ATOMIC|KDSA_POINTER;
    break;
  case 'l':
    if (res->clss == IO_MEMORY) v=res->req.mem.lo;
    if (res->clss == IO_PORTS) v=res->req.ports.lo;
      
    tp=KDS_ATOMIC|KDSA_INT;

    break;
  case 'h':
    if (res->clss == IO_MEMORY) v=res->req.mem.hi;
    if (res->clss == IO_PORTS) v=res->req.ports.hi;
      
    tp=KDS_ATOMIC|KDSA_INT;
    break;
  case 'c':
    if (res->clss == IO_DMACHANNEL || res->clss==IO_IRQCHANNEL) {
      v=res->req.dma;
      tp=KDS_ATOMIC|KDSA_INT;
    }
    break;
  default:
    break;
  }
  if (type) *type=tp;
  return intleave(v);
}

//! internal resource-checking tree.
/*! this will allow the io manager to check whether a given resource
 *  has already been allocated or not.
 */
avlTree *check[IO_MAXCLASSES];

//! method execution framework
/*! only the destructor ('~') operation is implemented, and will remove
 *  the resource from the internal "check" set, so that the resource
 *  become free for use again ...
 */
int ioExecute(kdsRecognizer *oracle, kdsObject obj, char *action, void *args)
{
  ioResource* res=obj;
  struct ioHolder *hldr=NULL;
  enter(DBSTORE|DBIO,"io::execute");

  if (*action=='~' && *(action+1)==0) {
    hldr=(struct ioHolder*) avlDel(check[res->clss],&res);
    if (hldr) {
      sign("releasing holder entry");
      kfree(hldr);
      return intleave(SUCCESS);
    }
  }
  log(KLOG_ERROR,KDSE_NOIMP,"operation %s not implemented on system.io.*");
  return intleave(FAIL);
}

//! serial registration framework
/*! any new key registered under "system.io.*" will result in calling this
 *  method. It will then check the internal trees to see whether this resource
 *  has been allocated or not. If the resource is still free, the serial 
 *  number for the resource is stored in the request and the method returns
 *  SUCCESS. In case of resource conflict, the registration is cancelled
 *  by the return of FAIL.
 */
kStatus ioSetId(kdsRecognizer* oracle, kdsObject obj, int serial)
{
  struct ioHolder* hldr;
  struct ioResource* res=(ioResource*)obj;
  enter(DBSTORE|DBIO,"io::setId");
  hldr=kalloc(KMEM_KERNEL,sizeof(struct ioHolder));
  sign("allocated holder @%x for %x",hldr,obj);

  if (avlAdd(check[res->clss],hldr,NULL))
    return intleave(((ioResource *)obj)->uid=serial);
  else return intleave(0);
}


char *classes[]={ "mem", "port", "dma", "irq", NULL };


#include <sys/domains.h>

/*! do the initialisation of the classes.
 *  the system.io.* namespace and every sub-space (.mem.*, .port.*, .dma.* ...)
 *  are registered and the appropriated recognizer is set to the sub-spaces.
 */
kStatus init()
{
  //! creates the recognizer structure, using ioLookup, ioToString ...
  static kdsRecognizer recognizer = kdsRecognizerInit(io);
  byte type;
  kdsNamer *system=kdsLookup(NULL,"system",NULL).set;
  kdsNamer *io=NULL,*dev=NULL;

  kdsDomain *ioDomain;

  enter(DBINIT,"iomanager::init");

  if (!(ioDomain=domainCreate("ioman",KDOMAIN_CREATEHEAP,NULL,0x100000)))
    errlog(KLOG_ERROR,0,"failed to create IO domain");

  if (((io=kdsLookup(system,"io",&type).set) && type==KDS_SET)) {
    log(KLOG_DEBUG,0,"system.io already exists :(");
  } else {
    if (!(io=kdsRegister(ioDomain->root,"io",KSET(NULL)))
	|| !(io=domainMount(ioDomain,"io",system,"io")))
      errlog(KLOG_ERROR,0,"cannot mount ioman://io as kds://system.io");
  }
  
  if (!kdsRegister(NULL,"services.dev",KSET(NULL))) 
    errlog(KLOG_ERROR,0,"cannot create services.dev.*");

  if (!((dev=kdsLookup(system,"device",&type).set) && type==KDS_SET) &&
      !(dev=(kdsNamer*)kdsRegister(system,"device",KSET(NULL))))
    errsign(0,"cannot register system.device");

  /** for debug purposes only
   */
  kdsRegister(io,"hello",KSTR(kdsValidate(ioDomain,kdsIntern(ioDomain,"world"))));
  kdsRegister(io,"magic",KINT(0xcafebabe));

  {
    int i;
    kdsNamer *store;

    sign("system.io registered at %x",io);
    
    for (i=0; classes[i]; i++) {
      if (!(store=(kdsNamer*)kdsRegister(io,classes[i],KMKSET(KDS_HAS_REVERSE_INDEX,32))))
	errlog(KLOG_LOG,0,"cannot create system.io.%s",classes[i]);
      if (!(kdsRegister(store,"?",KPTR(&recognizer))))
	errlog(KLOG_LOG,0,"cannot register recognizer for system.io.%s",classes[i]);
    }
    
    for (i=IO_INVALID+1; i<IO_MAXCLASSES; i++) {
      if (!(check[i]=avlNew(sizeof(struct ioHolder),sizeof(ioResource*),
			     ioCompare)))
	errlog(KLOG_LOG,0,"cannot create resources checker for system.io");
    }
  }

  if (!ioBrokerInit()) errlog(KLOG_LOG,0,"cannot initialize drivers broker");

  return intleave(SUCCESS);
}
  

//! module uninstaller. 
/*! leaves the resource in kds:// but removes check[] and the recognizers.
 */
kStatus reset()
{
  kdsNamer* io=kdsLookup(NULL,"system.io",NULL).set;
  kdsNamer* store;
  int i;

  for (i=IO_INVALID+1; i<IO_MAXCLASSES; i++) {
    avlKill(check[i]);
  }
  
  for (i=0; classes[i]; i++) {
    if (!(store=(kdsNamer*)kdsLookup(io,classes[i],NULL).set))
      errlog(KLOG_LOG,0,"cannot find back system.io.%s",classes[i]);
    if (!(kdsRegister(store,"?",KPTR(NULL))))
      errlog(KLOG_LOG,0,"cannot unregister recognizer for system.io.%s",classes[i]);
  }

  return intleave(SUCCESS);
}

/***********************************************************
 ** device control policy.                                **
 ** slang included here so that we're free to use any     **
 ** implementation without slang problems.                **
 ***********************************************************/

typedef void ioPolicyInfo;
typedef void ioDriver;




group "ksyms.io" {

  char* public ioPrintFeatures(ioFeature* lst);
  kStatus public ioAddInstance(ioPolicyInfo *pol, ioDriver *instance, 
			       kdsImplement *srv);


  kStatus public ioDelInstance(ioPolicyInfo *pol, ioDriver *instance);
}

group "system.policy" {
  extern kdsPolicy export("device") devicePolicy;
}


