/* -- slang -- */
#include <sys/global.h>
#include <api/kernel.api>
#include <api/iobroker.api>
#include <sys/kds.h>
#include <file/kdrv.h>
#include <sys/kalloc.h>
#include <api/sfs.h>
#include <slang.h>

#define initializor kStatus

kdsNamer *ioBuses;

client("sys.kds","module",{"load","remove"}) ModulesClient;
client("sys.files","map") kFilesClient;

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

//! extracts the driver header from a module file.
/*! We have to read the module header and then we read bytes of the
 *  module extensions until we find an extension that has the KDRV
 *  magic key.
 */
kStatus _scanSFSFile(char *name) 
{
  modHeader modh;
  struct kmodExtension ext;
  sfs_offset idx=SFSHSZ+MODHSZ;
  sfsFileImage *img=NULL;

  enter(DBIO|DBINIT|DBSUB,"drvman::checkFile");
  sign("open file %s",name);
  img=sfsOpen(name,NULL);
  if (!img) errlog(KLOG_LOG,0,"cannot open driver file %s.",name);
  if (sread(img,SFSHSZ,MODHSZ,&modh)==-1) 
    errlog(KLOG_LOG,0,"can't read module header from driver file %s",name);
  
  while (idx<modh.body) {
    sign("extension :");
    if (sread(img,idx,sizeof(struct kmodExtension),&ext)==-1)
      errlog(KLOG_LOG,0,"can't read module extension from driver %s",name);
    sign("%ac",8,&ext);
    if (ext.magic==KDRV_MAGIC) {
      char data[ext.size];
      if(sread(img,idx+8,ext.size,data)==-1) 
	errlog(KLOG_LOG,0,"can't read KDRV extension from driver %s",name);
      sign("got driver info");
      _addDriver((struct kdrv_header*) data, name, ext.size);
      anykey();
    } else idx+=ext.size;
  }
  return intleave(SUCCESS);
}

_scanSFSDirectory(SFSdirentry *directory)
{
  SFSdirentry *d=NULL;
  char *n=NULL;
  int i=0;

  enter(DBINIT|DBSUB,"drvman::checkDirectory");
  sign("counting drivers... ");
  for (d=directory;d->_class!=WORD('N','O','N','E');d++) {
    sign("[%ac]\n",12,d);
    anykey();
    if (d->_class==KDRV_MAGIC) {
      sign("scanning driver file %s",d->name);
      _scanSFSFile(d->name);
    }
  }
  sign("done\n");
  leave();
}


ioBusNfo rootBus={
  "bus"
};



initializor ioBrokerInit() 
{

  enter(DBIO|DBINIT,"ioBroker::init");

  ioBuses=(kdsNamer*)kdsRegister(NULL,"system.io.bus",KSET(NULL));
  if(ioBuses) {
    //! add a recognizer around here...
    kdsRegister(ioBuses,"bus",KOBJ(&rootBus));
  }
  sign("opening directory... ");
  {
    int dirsize;
    SFSdirentry *directory=sfsMap(".",&dirsize);
    
    if (!directory) goto failed;
    log (KLOG_LOG,0,"%i entries in system directory (@%x)",dirsize,directory);
    sign("processing... ");
    
    _scanSFSDirectory(directory);

    sign("done\n");
  }
  return ioBuses!=NULL;
 failed:
  log(KLOG_LOG,0,"cannot initialize drivers broker");
}

