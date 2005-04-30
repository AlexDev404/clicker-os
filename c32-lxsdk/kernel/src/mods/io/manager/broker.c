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
 ** Last Debug: pype@25.6.3 : 'support' accepted by 'request'            **
 ** Last Change: Pype@23.6.3 : load driver and attach device.            **
 **************************************************************************/
@plugin "client.pl","symbols.pl","error.pl","list.pl"
symbols "ioman";
client "sys.iobroker":manager as io=KDS_LOCAL_LINK;
using "sys.iobroker":ondemand as brk;
client "sys.kds":modulex as  Modules;
client "sys.files":map as sfs;


#include <sys/naming.h>
#include <sys/display.h>
#include <sys/kds.h>
#include <file/kdrv.h>
#include <sys/kalloc.h>
#include <koLib/strbuff.h>
#include <sys/kdsobj.h>
#include <sys/modules.h>
#include <ioerror.h>
#include <sys/tracking.h>
#include "noexport.h"


#define initializor kStatus

kdsNamer *ioBuses;
kdsNamer *ioFeatures;
kdsNamer *devices;



//! make sure the provider fits the requestor
/*! this function will browse the two features list and decide 
 *  whether the "provider" is valid regarding to the requestor 
 *  exigences.
 *  if requestor has a "REQUEST x", then the provider must either
 *  "SUPPORT X" or "PROVIDE X".
 *
 *  XXX: could be made more performant if we had sorted and 
 *       known-sized feature lists.
 */
kStatus checkFeatures(ioFeature *requestor, ioFeature *provider)
{
  ioFeature *r,*p;
  kStatus ok=SUCCESS;
  enter(DBIO|DBMISC,"ioBroker::checkFeatures");

  for (r=requestor; ok && r->mode!=IOF_END; r++) {
    if (r->mode!=IOF_REQUEST) continue;
    sign("checking request for %i (%s)",r->serial, r->description);
    for (p=provider;p->mode!=IOF_END; p++)
      if ((p->mode == IOF_PROVIDE || p->mode==IOF_SUPPORT) &&
	  p->serial == r->serial) break;
    if (p->mode==IOF_END) errsign(0,"missing.");
  }
      
  return intleave(ok);
}

//! compute the utility of "provider" for "requestor"
/*! we assume provider and requestor are compatible, i.e. 
 *  checkFeatures(requestor,provider) && 
 *  checkFeatures(provider,requestor) == #T
 */
int testUtility(ioFeature *requestor, ioFeature *provider)
{
  ioFeature *r,*p;
  int utility=0;

  enter(DBIO|DBMISC,"ioBroker::testUtility");
  
  for (r=requestor; r->mode!=IOF_END;r++) {
    if (r->mode==IOF_PROVIDE && r->extra) {
      sign("<%i>",r->serial);
      for (p=provider; p->mode!=IOF_END; p++)
	if (p->serial==r->serial && 
	    (p->mode==IOF_SUPPORT || p->mode==IOF_REQUEST)) {
	  utility+=r->extra;
	  sign("+%i",r->extra);
	  break;
	}
    }
  }
  return intleave(utility);
}


//---------------------------------------------------------------------------
//! requests the broker to load a given driver.
/*! we will try to load the file that contains the module.
 * - If the module wasn't present and loads successfully we return SUCCESS.
 * - If the module was already present (and is returned into drv->loaded),
 *   we also return SUCCESS.
 * - If for some other reason, we cannot load the module, we return FAIL.
 *///------------------------------------------------------------------------
kStatus _loadDriver(ioDriverNfo *drv) 
{
  //  kStatus result=FAIL;
  struct Modules_loadx_msg m={
    drv->name,
    &drv->loaded,
  };

  enter(DBIO,"ioBroker::loadDrv");

  switch(kdsInvoque(ModulesClient,__SYS__KDS_MODULEX_LOADX,&m)) {
  case KDSE_OK:
    log(KLOG_LOG,0,"driver %s successfully loaded as %s (ctrl@%x).",
	drv->name,drv->loaded->name,m.result);
    drv->ctrl=(ioDriverControl*) m.result;
    break;
  case KERR_MODREG:
    if (!drv->loaded) 
      errlog(KLOG_WARNING,0,"driver %s fakes to be already loaded!",drv->name);
    log(KLOG_LOG,0,"driver %s was already loaded as %s. (ctrl@%x)",
	drv->name,drv->loaded->name,drv->ctrl);
    break;
  default:
    log(KLOG_LOG,0,"failed to load driver %s (unexpected %x from mod::loadx).",drv->name,m.result);
    return intleave(FAIL);
    break;
  }
  return intleave(SUCCESS);
}


server "sys.iobroker" {
  implements manager {
    method addDevice(void *s,message m) {
      ioBusNfo *bus;
      int nb = lLength(m->features)+1;
      @list(ioFeature*) l;
      int i;
      
      enter(DBIO,"ioBroker::addDevice");
      
      if ((bus=kdsLookup(ioBuses,m->busname,NULL).ptr) &&
	  (m->dev=kalloc(KMEM_KERNEL,sizeof(ioDeviceNfo)+nb*sizeof(ioFeature)))) {
	sign("initializing %s.%s @ %x\n",m->busname, m->devname, m->dev);
	*m->dev=(ioDeviceNfo) {
	  pname:m->devname,
	  bus:bus,
	  features: (void*)(m->dev+1),
	  data:m->data,
	};
	sign("adding features list");
	for (l=m->features,i=0;l;l=lCdr(l),i++) {
	  m->dev->features[i]=*(l[0]);
#ifdef __PARANOIA__
	  if (m->dev->features[i].mode>=IOF_INVALID)
	    log(KLOG_ERROR,"feature <%s> for device %s has bad mode %i",
		m->dev->features[i].description, m->devname, 
		m->dev->featyres[i].mode);
#endif
	  sign(".");
	}
	m->dev->features[i]=(ioFeature){mode:IOF_END};
	sign("done\n");
      } else {
	log(KLOG_WARNING,KERR_NOENT,"bus %s not found",m->busname);
      }
      sign("dropping features list.\n");
      lDiscard(m->features);
      
      return intleave(KDSE_OK);
    }
    
    
    method createBus(void *s, message m)	    {
      enter(DBIO,"broker::createBus");
      
      m->bus=kdsLookup(ioBuses,m->busname,NULL).ptr;
      if (!m->bus) {
	sign("bus %s doesn't exist already. Creating ...\n",m->busname);
	if (!(m->bus=kalloc(KMEM_KERNEL,sizeof(ioBusNfo)))) 
	  errsign(KERR_NOMEM,"!bus");
	/* while kdsRegister handles name internment, we want the bus->name to 
	 * be an interned string aswell, so we intern it ourselves.
	 */
	*m->bus=(ioBusNfo){
	  kdsIntern(ioBuses->dom,m->busname)
	};
	if (!kdsRegister(ioBuses,m->bus->name,KOBJ(m->bus))) {
	  kdsDiscard(ioBuses->dom,m->bus->name);
	  errsign(0,"can't register");
	}
	kdsValidate(ioBuses->dom,m->bus->name);
      }
      return intleave(KDSE_OK);
    }
    
    method tellWhere(void *s, message m) {
      kdsNamer *_class;
      kdsNamer *where;
      byte type;
      enter(DBIO,"broker::tellWhere");
      
      m->namer=NULL;
      _class=kdsLookup(devices,m->classname,&type).set;
      if (!_class) {
	kdsRegister(devices,m->classname,
		    KMKSET(KDS_HAS_REVERSE_INDEX|KDS_COMMON_SERIALS,0));
	_class=kdsLookup(devices,m->classname,&type).set;
	if (type==KDS_SET) _class->serial=1;
      }
      
      if(type!=KDS_SET) 
	errlog(KLOG_ERROR,0,"device.%s not a namer (type=%i)",
	       m->classname, type);
      if (m->subname) {
	where=kdsLookup(_class,m->subname, &type).set;
	if (!where) {
	  kdsRegister(_class,m->subname,KMKSET(0,0));
	  where=kdsLookup(_class,m->subname,&type).set;
	}
	if (type!=KDS_SET) 
	  errlog(KLOG_ERROR,0,"device.%s.%s is not a namer (type=%i)",
		 m->classname, m->subname, &type);
	m->namer=where;
      } else m->namer=_class;
      
      return intleave(KDSE_OK);
    }
  }


  implements ondemand {
    method load(void *s, message m) {
      kdsNamer *devclass=NULL;
      byte type;
      ioDeviceNfo *dev=NULL;
      kAction loaddrv;
      
      m->driver=NULL;


      kSetAction(&loaddrv,m->svcname);
      enter(DBIO,"broker::load");
      kaStep("requested to load driver for device #%i in class %s",
	  m->device,m->svcname);
      
      if (!(devclass=kdsLookup(devices,m->svcname,NULL).set)) {
	sign("invalid device class %s",m->svcname);
	kCancelAction();
	errka(KERR_IO_DEVCLASS,"invalid device class %s",m->svcname);
      }
      dev=(ioDeviceNfo*) kdsRLookup(devclass,"*",m->device,&type);
      sign("located type=%i, dev=%x",type,dev);
      anykey();

      if (type==KDS_OBJECT) {
	ioBusNfo *bus=dev->bus;
	ioDriverNfo *drv=NULL, *bestdrv=NULL;
	int utility, ubest=-1;
	@list(ioDriverNfo*) comp=NULL, cptr=NULL;
	mkStringBuffer(features,80);

	sDefine(&features);
	sign("located device at %x on bus %x (drv@%x)\n",dev,bus,bus->drivers);
	sign("device features: %s\n",ioPrintFeatures(dev->features));
	sFlush(&features);
	anykey();
	
	sign("filtering compatible drivers from bus %s",bus->name);
	for (drv=bus->drivers; drv; drv=drv->next) {
	  sign("<%s:%s>",drv->name,ioPrintFeatures(drv->features));
	  sFlush(&features);
	  if (checkFeatures(drv->features, dev->features) &&
	      checkFeatures(dev->features, drv->features))
	    comp=lCons(drv,comp);
	}
	sign("%i drivers remaining",lLength(comp));
	sign("selecting the best driver\n");
	
	for (cptr=comp;cptr;cptr=lCdr(cptr)) {
	  drv=cptr[0];
	  // check utilities : device is the requestor and driver the provider.
	  utility=testUtility(dev->features,drv->features);
	  sign("<%s=$%i>",drv->name,utility);
	  if (utility>ubest) {
	    bestdrv=drv;
	    ubest=utility;
	    sign(":) ");
	  }
	}
	anykey();
	if (!bestdrv)
	  errkancel(KERR_IO_NODRIVER,"no driver found for device #%i",
		    m->device);

	
	/******
	 ** TODO : if not loaded, load it.
	 ** get its "ioDriverControl" and call ctrl.addDevice(dev)
	 ******/
	sign("loading the driver\n");
	_loadDriver(bestdrv);
	if (bestdrv->ctrl) {
	  sign("adding device\n");
	  if (bestdrv->ctrl->add(dev)) m->driver=bestdrv;
	} else errkancel(0,"failed to load driver (on demand)");
      } else 
	errkancel(KERR_IO_NODEVICE,"invalid device #%i (cannot resolve)",
		  m->device);
      kCompleteAction();
      return intleave(KDSE_OK);
    }
    //#!!
  }
}

#undef __FAIL_RETURN
#define __FAIL_RETURN(x) goto fail

//---------------------------------------------------------------------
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
 *///------------------------------------------------------------------
kStatus _addDriver(struct kdrv_header* raw, char* modname, int size) {
  char *busname=raw->data+raw->bus_offset;
  int len=strlen(modname),i;
  ioBusNfo *bus=NULL;
  ioDriverNfo *drv=NULL;
  void *tank=NULL;

  enter(DBIO,"ioBroker::addDriver");
  if (len>8) len=8;
  if (!(bus=ioCreateBus(busname)))
    errlog(KLOG_ERROR,0,"addDriver: bus creation (%s) failed :(",busname);

  log(KLOG_LOG,0,"target bus [%s] @ %x",busname,bus);

  if (!(drv=(ioDriverNfo*)kalloc(KMEM_KERNEL,sizeof(ioDriverNfo))))
    errsign(KERR_NOMEM,"!drv");

  sign("initializing driver structure @%x",drv);
  /**
   * the 'tank' will hold the bus name plus every feature descriptor.
   */
  if (!(tank=kalloc(KMEM_KERNEL,len+1+(raw->nbfeatures+1)*sizeof(ioFeature))))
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
  /*  tank+=raw->nbfeatures*sizeof(ioKdrvFeature*);
      memcpy(tank,raw->data+raw->features_offset,size-raw->features_offset);
  */
  {
    ioKdrvFeature *feat=(void*)raw->data+raw->features_offset;
    sign("translating %i features:\n",raw->nbfeatures);
    anykey();
    for (i=0;i<raw->nbfeatures;i++, feat=(((void*)feat)+feat->size+1)) {
      char *n,*extra;
      sign("checking feature name %ac ...",feat->size,feat->name);
      for (extra=feat->name;*extra && *extra!='.' &&
	     extra-feat->name<feat->size;extra++);
      if (*extra) {
	sign("invalid name");
	continue;
      }
      /** register handles internment
       * n=kdsIntern(ioBuses->dom,feat->name);
       *      sign("interned as \"%s\",",n);
       */
      drv->features[i]=(ioFeature){
	mode: feat->mode,
	serial: kdsRegister(ioFeatures,feat->name,KDS_REUSE|KDS_SERIAL,(kdsValue){}),
      };
      //      kdsValidate(ioBuses->dom,n);
      sign(" registered as %i\n",drv->features[i].serial);
      for (n=feat->name+feat->size-1;n>extra;n--)
	drv->features[i].extra=(drv->features[i].extra<<8)+ *(unsigned char*)n;
      sign("created feature %s (serial=%i), extra=%i\n",
	   feat->name,drv->features[i].serial,drv->features[i].extra);
      anykey();
    }
    /* make sure there's a 'end of list' feature ... */
    drv->features[i]=(ioFeature){ mode: IOF_END, serial:0};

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


//---------------------------------------------------------------------
//! extracts the driver header from a module file.
/*! We have to read the module header and then we read bytes of the
 *  module extensions until we find an extension that has the KDRV
 *  magic key.
 *///------------------------------------------------------------------
kStatus _scanSFSFile(char *name) 
{
  modHeader modh;
  struct kmodExtension ext;
  sfs_offset idx=SFSHSZ+MODHSZ;
  sfsFileImage *img=NULL;

  enter(DBIO|DBINIT|DBSUB,"drvman::checkFile");
  sign("open file %s",name);
  img=sfsOpen(name);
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


//---------------------------------------------------------------------
/*! given a directory list, we will browse it to find every 
 *  note that despite they *are* modules, the drivers module will
 *  not carry the common "KMOD" tag in the directory, but rather
 *  "KDRV", which will make them invisible to the common module 
 *  manager.
 *///------------------------------------------------------------------
void _scanSFSDirectory(SFSdirentry *directory)
{
  SFSdirentry *d=NULL;
  //  char *n=NULL;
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


//! loads all the drivers that are on the bus.
void _loadAll(ioBusNfo *bus)
{
  ioDriverNfo *drv;
  enter(DBIO,"ioBroker::loadAll");
  sign("loading all drivers for %s:\n",bus->name);
  for (drv=bus->drivers;drv;drv=drv->next) {
    if (!drv->loaded) _loadDriver(drv);
  }
  leave();
}

//! loads all the drivers that request BOOTLOAD for the given load precedence
/*! we will check the request BOOTLOAD is present. In order to avoid deadless
 *  looping, we remove drivers that failed to load.
 *
 *  \returns: the next level to be scanned (255 if no more BOOTLOAD drivers
 *  are remaining unloaded on the bus).
 */
byte _loadAtBoot(ioBusNfo *bus, byte level)
{
  ioDriverNfo *drv,*prev; //!< iterators on the driver list
  byte next=255;           //!< next level ...
  int bootloadserial=kdsLookup(ioFeatures,"BOOTLOAD",NULL).i;
  
  enter(DBIO|DBINIT,"ioBroker::loadAtBoot");
  sign("loading all drivers from %s with precedence %i",bus->name,level);
  
  for (drv=bus->drivers,prev=NULL; drv; prev=drv,drv=drv->next) {
    sign("checking (%i %i %i)\n",drv->features[0].mode,
	 drv->features[0].serial, drv->features[0].extra);
    anykey();
    if (!drv->loaded && drv->features[0].mode==IOF_REQUEST &&
	drv->features[0].serial==bootloadserial
	) {
      byte l=drv->features[0].extra & 0xff;
      if (l<=level) {
	if (!_loadDriver(drv)) {
	  if (prev) prev->next=drv->next;
	  else bus->drivers=drv->next;
	  log(KLOG_WARNING,0,"removed bad driver %s from bus.%s",
	      drv->name,bus->name);
	}
      } else if (l<next) next=l;
    }
  }
  return intleave(next);
}



char *iobusToString(kdsRecognizer *oracle, kdsObject  obj)
{
  //  int n;
  char *buf;
  kStringBuffer *sb=sCurrent();
  int nbdrivers=0;
  ioBusNfo* bus=obj;

  if (!sb) return "<string buffer required>";  
  enter(DBKDS|DBSUB,"ioBus::toString()");

  {
    ioDriverNfo *drv=bus->drivers;
    while (drv) {
      nbdrivers++;
      drv=drv->next;
    }
  }
  
  buf=sb->cbuffer+sb->used;
  sb->used+=kprints(buf,sb->max-sb->used,"iobus %s, %i drivers listed @%x",
		    bus->name,nbdrivers,bus->drivers);
  return xleave(buf);
}

#define iobusExecute NULL
#define iobusSetId NULL

dword iobusLookup(kdsRecognizer* oracle, kdsObject obj, char *path, byte *type)
{
  if (type) *type=KDS_INVALID;
  return NULL;
}


//! system.io.bus.bus
/*! this object will collect every ioDriverInfo about the bus drivers.
 */

ioBusNfo rootBus={
  "bus"
};





//! resolved into kds://system.device



//! initializes the IO broker.
/*! Creates system.io.bus and system.io.bus.bus
 *  Also adds the recognizer system.io.bus.? 
 *
 * Drivers which have a "BOOTLOAD" request as their first feature
 * are loaded as the broker initializes.  The feature syntax is 
 * 'BOOTLOAD',0,<order>, where <order> is a single byte indicating
 * the load priority. Load priorities should be attributed so that
 * dependencies are resolved.
 */
initializor ioBrokerInit() 
{
  static kdsRecognizer recognizer = kdsRecognizerInit(iobus);
  enter(DBIO|DBINIT,"ioBroker::init");

  if (!(devices=kdsLookup(NULL,"system.device",NULL).set)) goto failed;

  ioBuses=(kdsNamer*)kdsRegister(NULL,"system.io.drivers",KSET(NULL));
  ioFeatures=(kdsNamer*)kdsRegister(NULL,"system.io.features",
				    KMKSET((KDS_HAS_REVERSE_INDEX|KDS_COMMON_SERIALS),0));

  {
    /** capture the namer into kernel area. */
    kdsNamer *to=kalloc(KMEM_KERNEL,sizeof(*to));
    if (!to) errsign(KERR_NOMEM,"cannot grab io.features in µk space");
    *to=*ioFeatures;
    ioFeatures=to;
    
    to=kalloc(KMEM_KERNEL,sizeof(*to));
    if (!to) errsign(KERR_NOMEM,"cannot grab io.drivers in µk space");
    *to=*ioBuses;
    ioBuses=to;
  }

  if(ioBuses && ioFeatures) {
    int dirsize;
    int bootload=0;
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
    while (bootload!=255) {
      log(KLOG_LOG,0,"scanning for devices having BOOTLOAD=%i",bootload);
      bootload=_loadAtBoot(&rootBus,bootload);
    }

    sign("done\n");
  }
  return ioBuses!=NULL;
 failed:
  log(KLOG_LOG,0,"cannot initialize drivers broker");
  return FAIL;
}

//! a helper function for KDS interface of devices
/*! Sweeps the "features list" of a given device and creates a string
 *  with their printnames in the current StringBuffer.
 * ?name : request for "name".
 * !name : provides "name"
 * +name : supports "name"
 * name may be replaced by <id> in the case where the feature serial
 * number cannot be resolved in io.features.*
 */
char* ioPrintFeatures(ioFeature* list)
{
  char *buf=NULL;
  kStringBuffer *sb=sCurrent();
  
  static char *mode[]={
    [IOF_END]        ")",
    [IOF_REQUEST]    "?%s ",
    [IOF_PROVIDE]    "!%s ",
    [IOF_SUPPORT]    "+%s ",
  };

  static char *imode[]={
    [IOF_END]        ")",
    [IOF_REQUEST]    "?<%i> ",
    [IOF_PROVIDE]    "!<%i> ",
    [IOF_SUPPORT]    "+<%i> ",
  };
  
  if (!sb) return "<no stringbuffer>";
  
  enter(DBIO|DBSUB,"ioFeature::toString()");
  buf=sb->cbuffer + sb->used;
  if (!list) return "<no features ?>";
    
  sAppend(sb,"(");

  while (sb->used < sb->max) {
    char *name=NULL;
    byte type;
    char *b=sb->cbuffer + sb->used;

    sign("translating feature %i %i",list->mode,list->serial);
    if (list->mode!=IOF_END)
      name=kdsRLookup(ioFeatures,"*",list->serial,&type);
    sign("> %s (%i) m=%i\n",name,type,list->mode);
    if (sb->used+(name?strlen(name):0)>sb->max) break;
    sign("append: %x->%x[%i]\n",name,b,sb->max-sb->used);
    if (name && type!=KDS_INVALID)
      sb->used+=kprints(b,sb->max - sb->used, mode[list->mode], name);
    else 
      sb->used+=kprints(b,sb->max - sb->used, imode[list->mode],list->serial);

    if (list->mode==IOF_END) break;
    list++;
  }
  return xleave(buf);
}

