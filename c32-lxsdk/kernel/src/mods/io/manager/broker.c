
#include <sys/global.h>
#include <api/kernel.api>
#include <api/iobroker.api>
#include <file/kdrv.h>
#include <sys/kalloc.h>

#define initializor 

kdsNamer *ioBuses;

//! decode a driver information (from the driver file itself).
_addDriver(struct kdrv_header* raw, char* modname, int size) {
  char *busname=raw->data+raw->bus_offset;
  ioBusNfo *bus=NULL;
  ioDriverNfo *drv=NULL;
  void *tank=NULL;

  enter(DBIO|DBSTORE,"ioBroker::addDriver");
  
  if (bus=kdsLookup(ioBuses,busname,NULL).ptr) {
    int len=strlen(modname),i;

    drv=(ioDriverNfo*)kalloc(KMEM_USER,sizeof(ioDriverNfo));
    tank=kalloc(KMEM_USER,len+1+size+raw->nbfeatures*sizeof(ioFeature*));
    drv->name=tank;
    drv->bus=bus;
    
    memcpy(tank,modname,len+1); tank+=len+1;
    drv->features=tank; tank+=raw->nbfeatures*sizeof(ioFeature*);
    memcpy(tank,raw+raw->features_offset,size-raw->features_offset);

    for (i=0;i<raw->nbfeatures;i++) {
      drv->features[i]=(ioFeature*)tank;
      tank+=drv->features[i]->size;
    }
    drv->next=bus->drivers;
    bus->drivers=drv;
  }
}


ioBusNfo rootBus={
  "bus"
};

initializor ioBrokerInit() 
{
  ioBuses=(kdsNamer*)kdsRegister(NULL,"system.io.bus",KSET(NULL));
  if(ioBuses) {
    //! add a recognizer around here...
    kdsRegister(ioBuses,"bus",KOBJ(&rootBus));
  }
  return ioBuses!=NULL;
}
