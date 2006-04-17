/***********************************************************
 ** Recognizers, etc. for ATA device and driver detection **
 **-------------------------------------------------------**
 ** Initial release : Pype, 29.05.03                      **
 ** Last Change: Pype, 14.02.06 -- busmastering detection **
 ***********************************************************/
@plugin "client.pl","symbols.pl","error.pl"
client "sys.iobroker":manager as io;
#include <api/ioman.sym>
#include <api/pcicore.sym>
#include <sys/display.h>
#include <slang.h>
#include <sys/io.h>
#include <sys/naming.h>
#include <sys/interrpt.h>
#include <sys/process.h>
#include <sys/thread.h>

#include <drivers.h>
#include <sys/kds.h>
#include <sys/kdsobj.h>
#include <koLib/strbuff.h>
#include <koLib/arrays.h>
#include "ata.h"
#include "pci.h" // for busmastering detection

ioFeature _isATAPI12={
  mode:IOF_REQUEST,
  description: "ATAPI, 12 bytes command"
};

ioFeature _isATAPI16={
  mode:IOF_REQUEST,
  description: "ATAPI, 16 bytes command"
};

ioFeature _isATA={
  mode:IOF_REQUEST,
  description: "regular ATA device"
};

ioFeature _removable={
  mode:IOF_REQUEST, 
  description:"removable media"
};
ioFeature _hasIORDY={
  mode:IOF_SUPPORT,
  description:"IOReady operation supported"
};
ioFeature _hasLBA={ 
  mode:IOF_SUPPORT,
  description:"supports Logical Block Addressing"
};
ioFeature _hasUDMA={ 
  mode:IOF_SUPPORT,
  description:"capable of Ultra-DMA transfer"
};

static void _strswapb(char *dst, char *src, int size)
{
  int i;
  char *d=dst;
  for (i=0;i<size-1; i+=2) {
    dst[0]=src[1];
    dst[1]=src[0];
    dst+=2;
    src+=2;
  }
  for (dst--;dst>d  && *dst==' ';dst--) *dst=0;
}


//! creates the device information structure for the ata drive.
/*! We allocate the structure and fills it from what we read at
 *  the drive during the IDENTIFY command.
 *  note that all the strings and the geometry structure are
 *  allocated together with the deviceNfo memory.
 *
 *  \param ctrl: mainly use for name construction
 *  \param drive: drive number, for name construction
 */
ioAtaDeviceNfo* ataCreateDeviceNfo(struct ataIdentify *info, 
				   ioAtaController *ctrl, int drive) 
{
  ioAtaDeviceNfo* nfo=NULL;
  //  char *p;
  enter(DBIO,"ataDeviceNfo::ataDeviceNfo");
  nfo=kalloc(KMEM_USER,sizeof(ioAtaDeviceNfo)+
	     sizeof(ioAtaGeometry)+ATA_NFO_MODEL_SIZE+
	     ATA_NFO_SERIAL_SIZE+ATA_NFO_FIRMWARE_SIZE+
	     SECTOR_SIZE);
  
  if (!nfo) return xleave(NULL);
  sign("- initializing ataDeviceNfo structure @ %x\n",nfo);
  anykey();
  sign("- device info created (empty) @ %x\n",nfo);
  memset(nfo,0,sizeof(ioAtaDeviceNfo));

  *nfo=(ioAtaDeviceNfo){
    ID:0, mode:ATA_PHYSICAL_DEVICE,
    serial:(char*)(nfo+1),
    firmware:((char*)(nfo+1))+ATA_NFO_SERIAL_SIZE,
    model:((char*)(nfo+1))+ATA_NFO_SERIAL_SIZE+ATA_NFO_FIRMWARE_SIZE,
    geo:(ioAtaGeometry*)(((char*)(nfo+1))+ATA_NFO_SERIAL_SIZE+
			 ATA_NFO_FIRMWARE_SIZE+ATA_NFO_MODEL_SIZE),
  };
  nfo->raw=(struct ataIdentify*)(nfo->geo+1);
  memcpy(nfo->raw,info,sizeof(struct ataIdentify));
 sign("- copying ASCII info\n");
  anykey();

  _strswapb(nfo->serial, info->serial, ATA_NFO_SERIAL_SIZE);
  _strswapb(nfo->model, info->model, ATA_NFO_MODEL_SIZE);
  _strswapb(nfo->firmware, info->firmware, ATA_NFO_MODEL_SIZE);

  sign("- copying geometry CHS=(%i, %i, %i)\n",info->cylinders,info->heads, info->sectors);
  nfo->geo->pcylinders=info->cylinders;
  nfo->geo->psectors=info->sectors;
  nfo->geo->pheads=info->heads;

  if (info->extensions&ATAIDENT_HAS_LOGICAL_GEOMETRY) {
    nfo->geo->lcylinders=info->curr_cyls;
    nfo->geo->lheads=info->curr_heads;
    nfo->geo->lsectors=info->curr_sectors;
  } else {
    nfo->geo->lcylinders=nfo->geo->pcylinders;
    nfo->geo->lheads=nfo->geo->pheads;
    nfo->geo->lsectors=nfo->geo->psectors;
  }
  sign("creating ioDeviceNfo structure...\n");
  anykey();

  nfo->ldhDefault=ldh_init(drive);
  nfo->geo->max_sectors=info->mult_support;

  {
    koList *features=lCons(&_isATA,NULL);

    if (info->config & ATACONFIG_REMOVABLE) 
      features=lCons(&_removable,features);
    if (info->capabilities & ATACAP_IORDY)
      features=lCons(&_hasIORDY,features);
    if (info->capabilities & ATACAP_LBA) {
      features=lCons(&_hasLBA,features);
      nfo->ldhDefault|=LDH_LBA;
    }
    log(KLOG_DEBUG,0,"ATA ver %4x.%i @%x: extensions: %4x, UDMA mode %i",
	info->ata_version_major, info->ata_version_minor,nfo->raw,
	info->extensions, info->udma_mode);
    
    if ((info->extensions & ATAIDENT_HAS_UDMA_INFO) &&
	info->udma_mode) {
      _hasUDMA.extra=info->udma_mode;
      features=lCons(&_hasUDMA,features);
    }
    sign("features list ready.\n");
    anykey(); 
    {
      char *name=kalloc(KMEM_KERNEL,9);
      if (name) {
	int l=strlen(ctrl->pname);
	if (l>7) l=7;
	memcpy(name,ctrl->pname,l);
	name[l]=drive?'s':'m';
	name[l+1]=0;
      } else name="<noname>";
      nfo->parent=ioAddDevice("ata",name,nfo,features);
    }
    sign("done\n");
  }
  sign("device ready");
  anykey();
  return xleave(nfo);
}




ioAtaDeviceNfo* atapiCreateDeviceNfo(struct atapiIdentify *info, 
				   ioAtaController *ctrl, int drive) 
{
  ioAtaDeviceNfo* nfo=NULL;

  enter(DBIO,"ataDeviceNfo::ataDeviceNfo");
  nfo=kalloc(KMEM_USER,sizeof(ioAtaDeviceNfo)+
	     sizeof(ioAtaGeometry)+ATA_NFO_MODEL_SIZE+
	     ATA_NFO_SERIAL_SIZE+ATA_NFO_FIRMWARE_SIZE+
	     SECTOR_SIZE);
  
  if (!nfo) return xleave(NULL);
  sign("- initializing ataDeviceNfo structure @ %x\n",nfo);
  anykey();
  sign("- device info created (empty) @ %x\n",nfo);
  memset(nfo,0,sizeof(ioAtaDeviceNfo));

  *nfo=(ioAtaDeviceNfo){
    ID:0, mode:ATAPI_PHYSICAL_DEVICE,
    serial:(char*)(nfo+1),
    firmware:((char*)(nfo+1))+ATA_NFO_SERIAL_SIZE,
    model:((char*)(nfo+1))+ATA_NFO_SERIAL_SIZE+ATA_NFO_FIRMWARE_SIZE,
    geo:(ioAtaGeometry*)(((char*)(nfo+1))+ATA_NFO_SERIAL_SIZE+
			 ATA_NFO_FIRMWARE_SIZE+ATA_NFO_MODEL_SIZE),
  };
  nfo->raw=(struct ataIdentify*)(nfo->geo+1);
  memcpy(nfo->raw,info,sizeof(struct ataIdentify));
  sign("- copying ASCII info\n");
  anykey();
  
  _strswapb(nfo->serial, info->serial, ATA_NFO_SERIAL_SIZE);
  _strswapb(nfo->model, info->model, ATA_NFO_MODEL_SIZE);
  _strswapb(nfo->firmware, info->firmware, ATA_NFO_MODEL_SIZE);
  
  sign("creating ioDeviceNfo structure...\n");
  anykey();
  
  nfo->ldhDefault=ldh_init(drive);
  //  nfo->geo->max_sectors=info->mult_support;
  
  {
    koList *features=lCons((info->config&1)?&_isATAPI16:&_isATAPI12,NULL);
    
    if (info->config & ATACONFIG_REMOVABLE) 
      features=lCons(&_removable,features);
    if (info->capabilities & ATACAP_IORDY)
      features=lCons(&_hasIORDY,features);
    if (info->capabilities & ATACAP_LBA) {
      features=lCons(&_hasLBA,features);
      nfo->ldhDefault|=LDH_LBA;
    }
    log(KLOG_DEBUG,0,"ATA ver %4x.%i @%x: extensions: %4x, UDMA mode %i",
	info->ata_version_major, info->ata_version_minor,nfo->raw,
	info->extensions, info->udma_mode);
    
    if ((info->extensions & ATAIDENT_HAS_UDMA_INFO) &&
	info->udma_mode) {
      _hasUDMA.extra=info->udma_mode;
      features=lCons(&_hasUDMA,features);
    }
    sign("features list ready.\n");
    anykey(); 
    {
      char *name=kalloc(KMEM_KERNEL,9);
      if (name) {
	int l=strlen(ctrl->pname);
	if (l>7) l=7;
	memcpy(name,ctrl->pname,l);
	name[l]=drive?'s':'m';
	name[l+1]=0;
      } else name="<noname>";
      nfo->parent=ioAddDevice("ata",name,nfo,features);
    }
    sign("done\n");
  }
  sign("device ready");
  anykey();
  return xleave(nfo);
}
//------------------------------------------------------------------------
//! adds ATA-specific features to KDS.
/*! note that this requires "system.io.features" to be created by another
 *  piece of software: there's no backup action such as creating the set
 *  if it doesn't exists (it would make no sense as it is mandatory that
 *  this set exist in order to load any driver).
 *///---------------------------------------------------------------------
kdsNamer* ataRegisterFeatures() {
  kdsNamer* ioFeatures=NULL;

  enter(DBKDS|DBINIT|DBMISC,"ata::registerFeatures");

  sign("getting name space");
  ioFeatures=kdsLookup(NULL,"system.io.features",NULL).set;

  if (!ioFeatures) errlog(KLOG_ERROR,0,"cannot find system.io.features");

  sign("adding ATA features");
  _removable.serial= kdsRegister(ioFeatures,"ataARMD",KDS_REUSE|KSERIAL());
  _hasIORDY.serial=  kdsRegister(ioFeatures,"ataIORDY",KDS_REUSE|KSERIAL());
  _hasLBA.serial=    kdsRegister(ioFeatures,"ataLBA",KDS_REUSE|KSERIAL());
  _hasLBA.extra=32;
  _hasUDMA.serial=   kdsRegister(ioFeatures,"ataUDMA",KDS_REUSE|KSERIAL());
  _isATA.serial=     kdsRegister(ioFeatures,"atadevice",KDS_REUSE|KSERIAL());
  _isATAPI12.serial= kdsRegister(ioFeatures,"ATAPI-12",KDS_REUSE|KSERIAL());
  _isATAPI16.serial= kdsRegister(ioFeatures,"ATAPI-16",KDS_REUSE|KSERIAL());

  return xleave(ioFeatures);
}

extern ioOwner ioAtaModule;

//! locate the busmaster PCI device (if any) and add busmaster to controllers
kStatus ataGetBusMaster(ioAtaController *prim, ioAtaController *secn)
{
  ioDeviceNfo* obj=NULL;
  ioPciDeviceNfo* bmnfo=NULL;
  byte type;
  enter(DBINIT,"ata::getBusMaster");

  obj=kdsLookup(NULL,"system.device.disk.pci.ide0",&type).ptr;
  if (!obj || type!=KDS_OBJECT) errlog(KLOG_DEBUG,KERR_NOENT,"no disk.pci.ide0 device");
  bmnfo=((ioDeviceNfo*)obj)->data;

  log(KLOG_DEBUG,0,"busmaster device has ID=%i vendor=%4x product=%4x",
      bmnfo->ID, bmnfo->vendor, bmnfo->device);

  /* note: a device registered under "disk.pci.ide0" *is* of class
   * 1 (pci disk) and subclass 1 (pci IDE disk), so we don't need to check this
   * again
   */
  if (bmnfo->progIf & 0x80) {
    static ioResource bm_bar;

    /* make sure we have legacy interface. not ready for native mode. 
     * see UltraDma for details (section Programming Interface Byte)
     */
    kaStep("pci.ide0 is busmaster capable (progif=%2x)",bmnfo->progIf);
    if (bmnfo->progIf & 0x5) 
      errka(KERR_HARDWARE,"pci.ide0 in unsupported native mode");
    if (!makePciResource(&bmnfo->pci_id,PCICFG_BASEADDR4,&bm_bar,&ioAtaModule)
	|| bm_bar.clss != IO_PORTS)
      errka(KERR_HARDWARE,"cannot translate pci.ide0 BAR4 (%4x)",bmnfo->baseAddr4);
    kaStep("pci.ide0 busmaster BAR at io %4x",bm_bar.req.ports.lo);
    /* BM registers have 2 set of registers, 0..7 for primary channel and
     * 8..F for secondary.
     */
    if (prim) prim->bm=bm_bar.req.ports.lo;
    if (secn) secn->bm=bm_bar.req.ports.lo + 8;
  } else errlog(KLOG_WARNING,KERR_HARDWARE,"pci.ide0 is not busmaster device.");
  log(KLOG_DEBUG,0,"busmaster: %s@%4x, %s@%4x",
      prim->pname, prim->bm, secn->pname, secn->bm);
  return intleave(SUCCESS);
}


kStatus ataSetId(kdsRecognizer *oracle, kdsObject obj, int serial)
{
  ioAtaDeviceNfo *dev=((ioDeviceNfo*)obj)->data;
  log(KLOG_DEBUG,0,"ATA device %s received ID %i",dev->model,serial);
  dev->ID=serial;
  return SUCCESS;
}

char *ataToString(kdsRecognizer* oracle, kdsObject obj)
{
  ioAtaDeviceNfo *dev=((ioDeviceNfo*)obj)->data;
  //  ioAtaDeviceNfo *dev=obj;
  char *buf=NULL;
  kStringBuffer *sb=sCurrent();

  static char *mode[]={
    [ATA_DEAD_DEVICE]        "dead",
    [ATA_PHYSICAL_DEVICE]    "disk",
    [ATAPI_PHYSICAL_DEVICE]  "atapi",
    [ATA_PARTITION_DEVICE]   "part",
    [ATA_MEDIA_DEVICE]       "media",
  };

  if (!sb) return "<ioAtaDeviceNfo>";

  enter(DBKDS|DBSUB,"ioAtaDeviceNfo::toString()");
  log(KLOG_DEBUG,0,"called atadevice$ on %x (%s)",dev, dev->model);
  buf=sb->cbuffer + sb->used;
  log(KLOG_DEBUG,0,"applying toString on %s (mode %i)",dev->model,dev->mode);
  if (dev->mode>=ATA_INVALID_MODE)
    sAppend(sb,"<invalid mode>");
  else {
    sb->used+=kprints(buf,sb->max - sb->used,"ioATAdevice %i (%i:%i:%i) %s %s",
		      dev->ID,
		      dev->geo->lcylinders,dev->geo->lheads,dev->geo->lsectors,
		      mode[dev->mode],dev->model
		      );
  }
  return xleave(buf);
}

//! access the description of the device.
/*! an entry in system.device.disk.<class>.* must at least provide
 *  device identifier ".ID", logical geometry (".lcylinders", ".lheads" and
 *  ".lsectors"), sector size (".sector-size") and total sector numbers
 *  (".disk-size")
 */
dword ataLookup(kdsRecognizer* oracle, kdsObject obj, char *path, byte *type)
{
  dword v=0;
  static char *fields[]={"ID","Serial","Firmware","Model","features",
			 "lcylinders","lheads","lsectors",
			 "sector-size","disk-size","mult-sectors",NULL};

  ioAtaDeviceNfo *dev=((ioDeviceNfo*)obj)->data;
  byte t=KDS_INVALID;
  
  enter(DBKDS,"ioAtaDeviceNfo::lookup");
  switch(*path) {
  case '*':
    v=(dword) acNew(fields); t=KDS_ATOMIC|KDSA_POINTER;
    break;
  case 'd': v=dev->geo->lcylinders*dev->geo->lheads*dev->geo->lsectors;
    t=KDS_ATOMIC|KDSA_INT; break;
  case 's': v=512;                   t=KDS_ATOMIC|KDSA_INT;   break;
  case 'I': v=dev->ID;               t=KDS_ATOMIC|KDSA_INT;   break;
  case 'S': v=(dword) dev->serial;   t=KDS_ATOMIC|KDSA_ALPHA; break;
  case 'F': v=(dword) dev->firmware; t=KDS_ATOMIC|KDSA_ALPHA; break;
  case 'M': v=(dword) dev->model;    t=KDS_ATOMIC|KDSA_ALPHA; break;
  case 'm': v=dev->geo->max_sectors; t=KDS_ATOMIC|KDSA_INT;   break;
  case 'l':
    t=KDS_ATOMIC|KDSA_INT;
    switch(*(path+1)) {
    case 'c': v=dev->geo->lcylinders; break;
    case 'h': v=dev->geo->lheads; break;
    case 's': v=dev->geo->lsectors; break;
    default: t=KDS_INVALID;
    }
    break;
  case 'f': {
    ioFeature *f=dev->parent->features;
    sign("parent structure located at %x and refers to %x (vs %x)\n",
	 dev->parent,dev->parent->data, dev);
    sign("generating string of features:\n");
    v=(dword) ioPrintFeatures(f);
    t=KDS_ATOMIC|KDSA_ALPHA;
    break;
  } 
 default:
    break;
  }

  if (type) *type=t;
  return intleave(v);
}
  

#define ataExecute NULL

      
void ataRegister(kdsNamer *where, char *name, ioAtaDeviceNfo *nfo)
{
  static kdsRecognizer recognizer = kdsRecognizerInit(ata);
  if (!where->oracle) kdsRegister(where,"?",KPTR(&recognizer));
  kdsRegister(where,name,KDS_SERIAL_REQUEST|KOBJ(nfo->parent));
}
