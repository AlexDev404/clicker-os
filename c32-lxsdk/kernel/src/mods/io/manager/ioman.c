
/********************************************************
 ** Input/Output subsystem ... 
 ** IO resources manager. 
 **----------------------------------------------------**
 ** Initial release : Pype - 10.02.03                  **
 *******************************************************/

#include <sys/global.h>
#include <sys/io.h>
#include <api/kernel.api>


#define ioMemToString ioToString
#define ioPortToString ioToString
#define ioDmaToString ioToString
#define ioIrqToString ioToString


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

kStatus init()
{
  static char *classes[]={ "mem", "port", "dma", "irq", NULL };

  static kdsRecognizer recognizers[] = {
    kdsRecognizerInit(ioMem),
    kdsRecognizerInit(ioPort),
    kdsRecognizerInit(ioDma),
    kdsRecognizerInit(ioIrq),
  }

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
      if (!(kdsRegister(store,"?",KPTR(recognizers+i))))
	errsign(0,"cannot register recognizer for system.io.%s",classes[i]);
    }
    
  }


  return intleave(SUCCESS);
}
  
