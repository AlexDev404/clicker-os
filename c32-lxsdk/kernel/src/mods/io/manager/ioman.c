/* -- slang -- */
/********************************************************
 ** Input/Output subsystem ... 
 ** IO resources manager. 
 **----------------------------------------------------**
 ** Initial release : Pype - 10.02.03                  **
 *******************************************************/

#include <sys/global.h>
#include <api/kernel.api>
#include <sys/io.h>
#include <sys/kds.h>
#include <sys/kdsobj.h>
#include <koLib/strbuff.h>
#include <koLib/setavl.h>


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
  }
  return intleave(0);
}


char *ioToString(kdsRecognizer *oracle, kdsObject  obj)
{
  int n;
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
		    res->req.ports.lo,res->req.ports.hi);
  return xleave(char*, buf);
}

dword ioLookup(kdsRecognizer* oracle, kdsObject obj, 
	       char *path, byte *type)
{
  dword v;
  static char *fields[]={"lo","hi","channel",NULL};
  ioResource* res=obj;
  byte tp=KDS_INVALID;

  switch(*path) {
  case '*':
    v=(dword) acCtor(fields);
    tp=KDS_ATOMIC|KDSA_POINTER;
    break;
  case 'l':
    if (res->clss == IO_MEMORY || res->clss==IO_PORTS) {
      v=res->req.mem.lo;
      tp=KDS_ATOMIC|KDSA_INT;
    }
    break;
  case 'h':
    if (res->clss == IO_MEMORY || res->clss==IO_PORTS) {
      v=res->req.mem.hi;
      tp=KDS_ATOMIC|KDSA_INT;
    }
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
  return v;
}

int ioExecute(kdsRecognizer *oracle, kdsObject obj, char *action, void *args)
{
  ioResource* res=obj;
  struct ioHolder *hldr=NULL;
  enter(DBSTORE|DBIO,"io::execute");

  if (*action=='k' && *(action+1)==0) {
    hldr=avlDelete(check[res->clss],&res,
  log(KLOG_ERROR,KDSE_NOIMP,"operation %s not implemented on system.io.*");
  return intleave(FAIL);
}

avlTree *check[IO_MAXCLASSES];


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


kStatus init()
{
  static char *classes[]={ "mem", "port", "dma", "irq", NULL };

  static kdsRecognizer recognizer = kdsRecognizerInit(io);

  kdsNamer *system=kdsLookup(NULL,"system",NULL).set;
  kdsNamer *io=NULL;
  enter(DBINIT,"iomanager::init");
  
  if (io=(kdsNamer*)kdsRegister(system,"io",KSET(NULL))) {
    int i;
    kdsNamer *store;

    sign("system.io registered at %x",io);
    
    for (i=0; classes[i]; i++) {
      if (!(store=(kdsNamer*)kdsRegister(io,classes[i],KMKSET(KDS_HAS_REVERSE_INDEX,32))))
	errsign(0,"cannot create system.io.%s",classes[i]);
      if (!(kdsRegister(store,"?",KPTR(&recognizer))))
	errsign(0,"cannot register recognizer for system.io.%s",classes[i]);
    }
    
    for (i=IO_INVALID+1; i<IO_MAXCLASSES; i++) {
      if (!(check[i]=avlCtor(sizeof(struct ioHolder),sizeof(ioResource*),
			     ioCompare)))
	errsign(0,"cannot create resources checker for system.io");
    }
  }

  return intleave(SUCCESS);
}
  
