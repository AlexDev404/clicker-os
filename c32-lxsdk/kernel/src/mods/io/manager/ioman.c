
/********************************************************
 ** Input/Output subsystem ... 
 ** IO resources manager. 
 **----------------------------------------------------**
 ** Initial release : Pype - 10.02.03                  **
 *******************************************************/

#include <sys/global.h>
#include <sys/io.h>
#include <api/kernel.api>



kStatus init()
{
  kdsNamer *system=kdsLookup(NULL,"system",NULL);
  kdsNamer *io=NULL;
  enter(DBINIT,"iomanager::init");
  
  if (io=kdsRegister(system,"io",KSET())) {
    sign("system.io registered at %x",io);
    if (kdsRegister(io,"mem",KSET()) &&
	kdsRegister(io,"port",KSET()) &&
	kdsRegister(io,"dma",KSET()) &&
	kdsRegister(io,"irq",KSET()))
      sign("subsets created");
    else errsign("cannot create system.io.* subsets");

    

  }


  return intleave(SUCCESS);
}
  
