
/********************************************************
 ** Input/Output subsystem ... 
 ** IO resources manager. 
 **----------------------------------------------------**
 ** Initial release : Pype - 10.02.03                  **
 *******************************************************/

#include <sys/global.h>
#include <sys/io.h>
#include <api/kernel.api>

char *classes[]={[IO_MEMORY] "mem",
		 [IO_PORTS] "port",
		 [IO_DMACHANNEL] "dma",
		 [IO_IRQCHANNEL] "irq",
		 NULL,
};


kdsRecognizer[] = {
  [IO_MEMORY] kdsRecognizerInit(ioMem),
  [IO_PORTS] kdsRecognizerInit(ioPort),
  [IO_DMACHANNEL] kdsRecognizerInit(ioDma),
  [IO_IRQCHANNEL] kdsRecognizerInit(ioIrq),
}

kStatus init()
{
  kdsNamer *system=kdsLookup(NULL,"system",NULL);
  kdsNamer *io=NULL;
  enter(DBINIT,"iomanager::init");
  
  if (io=kdsRegister(system,"io",KSET())) {
    sign("system.io registered at %x",io);
    if (kdsRegister(io,"mem",KMKSET(KDS_HAS_REVERSE_INDEX,32)) &&
	kdsRegister(io,"port",KMKSET(KDS_HAS_REVERSE_INDEX,128)) &&
	kdsRegister(io,"dma",KSET(KDS_HAS_REVERSE_INDEX,8)) &&
	kdsRegister(io,"irq",KSET(KDS_HAS_REVERSE_INDEX,16)))
      sign("subsets created");
    else errsign("cannot create system.io.* subsets");
    
    if (kdsRegister(io,"mem.?",KPTR(&ioMemRecognizer)) &&
	

  }


  return intleave(SUCCESS);
}
  
