/* -- slang -- */
/**************************************************************************
 ** Broker for I/O drivers.                                              **
 **                                                                      **
 ** The broker is able to locate the best driver for a given device info **
 ** Note that in order to perform its job correctly, the broker must read**
 ** the KDRV extension of every device driver available in the root dir. **
 ** --> this means we'll need a special command to detect new files have **
 **     appeared when the SFS service will be update with more content...**
 **----------------------------------------------------------------------**
 ** Initial release : Pype, 18.03.03                                     **
 ** Last Debug: --none--                                                 **
 ** Last Change: --none--                                                **
 **************************************************************************/


#include <sys/global.h>
#include <api/kernel.api>
#include <api/iobroker.api>
#include <sys/kds.h>
#include <file/kdrv.h>
#include <sys/kalloc.h>
#include <api/sfs.h>
#include <koLib/strbuff.h>
#include <sys/kdsobj.h>
#include <sys/svcstruc.h>
#include <sys/modules.h>
#include <slang.h>

#define initializor kStatus

kdsNamer *ioBuses;

client("sys.kds","module-x",{"load-x"}) ModulesClient;
client("sys.files","map") sys_filesClient;

#undef __FAIL_RETURN
#define __FAIL_RETURN(x) goto fail

//! decode a driver information (from the driver file itself).
/*! we already have a pointer on the raw kdrv_header structure
 *  describing the driver and the size of this structure. 
 *  
 *  We will extract and index the feature list and build up
 *  the ioDriverNfo structure for the driver. That structure 
 *  will then be added to the available drivers for the bus
 *  we want to handle.
 *
 *  Note that the module is not actually loaded.
 *
 *  If a driver requests a bus that doesn't exist, the bus is created.
 *  and its name is interned.
 *
 *  \arg raw: the KDRV header extension read out of the module
 *  \arg modname: the module's name (8 chars, not ASCIIZ!)
 *  \arg size: size of the KDRV extension. 
 */
kStatus _addDriver(struct kdrv_header* raw, char* modname, int size) {
  char *busname=raw->data+raw->bus_offset;
  int len=strlen(modname),i;
  ioBusNfo *bus=NULL;
  ioDriverNfo *drv=NULL;
  void *tank=NULL;

  enter(DBIO|DBSTORE,"ioBroker::addDriver");
  if (len>8) len=8;
  bus=kdsLookup(ioBuses,busname,NULL).ptr;
  if (!bus) {
    if (!(bus=kalloc(KMEM_USER,sizeof(ioBusNfo)))) errsign(KERR_NOMEM,"!bus");
    *bus=(ioBusNfo){kdsIntern(ioBuses->dom,busname)};
    if (!kdsRegister(ioBuses,busname,KOBJ(bus))) errsign(0,"can't register");
  }
  log(KLOG_LOG,0,"target bus [%s] @ %x",busname,bus);

  drv=(ioDriverNfo*)kalloc(KMEM_USER,sizeof(ioDriverNfo));

  sign("initializing driver structure @%x",drv);

  if (!(tank=kalloc(KMEM_USER,len+1+size+raw->nbfeatures*sizeof(ioFeature*))))
    errsign(KERR_NOMEM,"can't allocate driver info");
  drv->name=tank;
  drv->loaded=NULL;
  drv->bus=bus;
  
  /** note:
   * the whole strings for the driver info are stored in a string tank,
   * which is also used to store pointers to the different features.
   */

  memcpy(tank,modname,len); tank+=len+1; *(char*)(tank-1)=0;
  drv->features=tank; 
  tank+=raw->nbfeatures*sizeof(ioFeature*);
  memcpy(tank,raw->data+raw->features_offset,size-raw->features_offset);
  
  sign("indexing %i features",raw->nbfeatures);
  for (i=0;i<raw->nbfeatures;i++) {
    drv->features[i]=(ioFeature*)tank;
    tank+=drv->features[i]->size;
  }
  sign("adding into system.io.drivers.%s.*",busname);
  drv->next=bus->drivers;
  bus->drivers=drv;
  log(KLOG_LOG,0,"successfully added info for driver [%s]",drv->name);
  return intleave(SUCCESS);
 fail:
  sign("something got wrong. recovering ...");
  if (tank) kfree(tank);
  if (drv) kfree(drv);
  return intleave(FAIL);
}

#undef __FAIL_RETURN
#define __FAIL_RETURN(x) return x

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
    }
    idx+=ext.size+8;
  }
  sfsClose(img);
  return intleave(SUCCESS);
}

/*! given a directory list, we will browse it to find every 
 *  note that despite they *are* modules, the drivers module will
 *  not carry the common "KMOD" tag in the directory, but rather
 *  "KDRV", which will make them invisible to the common module 
 *  manager.
 */
_scanSFSDirectory(SFSdirentry *directory)
{
  SFSdirentry *d=NULL;
  char *n=NULL;
  int i=0;

  enter(DBINIT|DBSUB,"drvman::checkDirectory");
  sign("counting drivers... ");
  for (d=directory;d->_class!=SFS_MAGIC('N','O','N','E');d++) {
    sign("[%ac]\n",12,d);
    anykey();
    if (d->_class==KDRV_MAGIC) {
      sign("scanning driver file %s",d->name);
      _scanSFSFile(d->name);
      i++;
    }
  }
  log(KLOG_LOG,0,"ioBroker found %i driver(s)\n",i);
  sign("done\n");
  leave();
}

_loadDriver(ioDriverNfo *drv) 
{
  kdsModLoadXMsg msg={name:drv->name,target:&(drv->loaded)};
  kError err;
  
  enter(DBIO,"ioBroker::loadDrv");

  switch(kdsInvoque(ModulesClient,0,&msg)) {
  case KDSE_OK:
    log(KLOG_LOG,0,"driver %s successfully loaded as %s.",
	drv->name,drv->loaded->name);
    break;
  case KERR_MODREG:
    log(KLOG_LOG,0,"driver %s was already loaded as %s.",
	drv->name,drv->loaded->name);
    break;
  default:
    log(KLOG_LOG,0,"failed to load driver %s.",drv->name);
    break;
  }
  leave();
}

//! loads all the drivers that are on the bus.
_loadAll(ioBusNfo *bus)
{
  ioDriverNfo *drv;

  for (drv=bus->drivers;drv;drv=drv->next) {
    if (!drv->loaded) _loadDriver(drv);
  }
  
}


char *iobusToString(kdsRecognizer *oracle, kdsObject  obj)
{
  int n;
  char *buf;
  kStringBuffer *sb=sCurrent();

  ioBusNfo* bus=obj;

  if (!sb) return "<string buffer required>";  
  enter(DBKDS|DBSUB,"ioBus::toString()");
  
  buf=sb->cbuffer+sb->used;
  sb->used+=kprints(buf,sb->max-sb->used,"iobus %s drivers list @%x",
		    bus->name,bus->drivers);
  return xleave(char*, buf);
}

#define iobusExecute NULL
#define iobusSetId NULL
#define iobusLookup NULL

//! system.io.bus.bus
/*! this object will collect every ioDriverInfo about the bus drivers.
 */

ioBusNfo rootBus={
  "bus"
};

//! initializes the IO broker.
/*! Creates system.io.bus and system.io.bus.bus
 *  Also adds the recognizer system.io.bus.? 
 */
initializor ioBrokerInit() 
{
  static kdsRecognizer recognizer = kdsRecognizerInit(iobus);
  enter(DBIO|DBINIT,"ioBroker::init");

  ioBuses=(kdsNamer*)kdsRegister(NULL,"system.io.drivers",KSET(NULL));
  if(ioBuses) {
    int dirsize;
    SFSdirentry *directory=NULL;

    if (!(kdsRegister(ioBuses,"?",KPTR(&recognizer))))
      errlog(KLOG_LOG,0,"cannot register recognizer for system.io.bus");

    kdsRegister(ioBuses,"bus",KOBJ(&rootBus));
    sign("opening directory... ");
    directory=sfsMap(".",&dirsize);
    
    if (!directory) goto failed;
    log (KLOG_LOG,0,"%i entries in system directory (@%x)",
	 dirsize/sizeof(SFSdirentry),directory);
    sign("processing... ");
    
    _scanSFSDirectory(directory);
    _loadAll(&rootBus);

    sign("done\n");
  }
  return ioBuses!=NULL;
 failed:
  log(KLOG_LOG,0,"cannot initialize drivers broker");
  return FAIL;
}

