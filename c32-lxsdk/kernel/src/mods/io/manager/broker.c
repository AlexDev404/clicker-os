
#include <sys/global.h>
#include <api/kernel.api>
#include <api/iobroker.api>
#include <file/kdrv.h>

kdsNamer *ioBuses;

//! decode a driver information (from the driver file itself).
_addDriver(kdrv_header* raw, char* modname) {
  char *busname=raw.data+raw.bus_offset;
  ioBusNfo *bus=NULL;

  enter(DBIO|DBSTORE,"ioBroker::addDriver");
  
  bus=kdsLookup(ioBuses,busname,NULL);

}


ioBusNfo rootBus={
  "bus"
};

initializor ioBrokerInit() 
{
  ioBuses=kdsRegister(NULL,"system.io.bus",KSET(NULL));
  if(ioBuses) kdsRegister(ioBuses,"bus",rootBus);
  return ioBuses!=NULL;
}
