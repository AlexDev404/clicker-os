
/********************************************************
 ** Input/Output subsystem ... 
 ** IO resources manager. 
 **----------------------------------------------------**
 ** Initial release : Pype - 10.02.03                  **
 *******************************************************/

#include <sys/global.h>
#include <sys/io.h>
#include <api/kernel.api>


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
  static char *fields[]={"lo","hi","channel",NULL};
  ioResource* res=obj;
  byte tp=KDS_INVALID;

  switch(*path) {
  case '*':
    v=(dword) acCtor(fields);
    tp=KDS_POINTER;
    break;
  case 'l':
    if (res->clss == IO_MEMORY || res->clss==IO_PORTS) {
      v=res->req.mem.lo;
      tp=KDS_ATOMIC|KDSA_INTEGER;
    }
    break;
  case 'h':
    if (res->clss == IO_MEMORY || res->clss==IO_PORTS) {
      v=res->req.mem.hi;
      tp=KDS_ATOMIC|KDSA_INTEGER;
    }
    break;
  case 'c':
    if (res->clss == IO_DMACHANNEL || res->clss==IO_IRQCHANNEL) {
      v=res->req.dma;
      tp=KDS_ATOMIC|KDSA_INTEGER;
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
  log(LOG_ERROR,KERR_NOIMP,"operation %s not implemented on system.io.*");
  return FAIL;
}

void ioSetId(kdsRecognizer* oracle, kdsObject obj, int serial)
{
  // add code to check if no resource conflict occurs ...
  ((ioResource *)obj)->uid=serial;
}


kStatus init()
{
  static char *classes[]={ "mem", "port", "dma", "irq", NULL };

  static kdsRecognizer recognizer = kdsRecognizerInit(io);

  kdsNamer *system=kdsLookup(NULL,"system",NULL);
  kdsNamer *io=NULL;
  enter(DBINIT,"iomanager::init");
  
  if (io=kdsRegister(system,"io",KSET(NULL))) {
    int i;
    kdsNamer *store;

    sign("system.io registered at %x",io);
    
    for (i=0; classes[i]; i++) {
      if (!(store=kdsRegister(io,classes[i],KMKSET(KDS_HAS_REVERSE_INDEX,32))))
	errsign(0,"cannot create system.io.%s",classes[i]);
      if (!(kdsRegister(store,"?",KPTR(&recognizer))))
	errsign(0,"cannot register recognizer for system.io.%s",classes[i]);
    }
    
  }


  return intleave(SUCCESS);
}
  
