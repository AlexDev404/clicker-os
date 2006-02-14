/*****************************************************************
 ** Performs registration and support of PCI devices within KDS **
 **-------------------------------------------------------------**
 ** <please insert whatever interresting things you can think of>*
 **-------------------------------------------------------------**
 ** Initial release : whyme_t @ 14.09.04                        **
 ** Last Changes:                                               **
 ** pype@14.09.04 -- 'improving' class names resolution code    **
 **                - adding numbers at the end of devnames.     **
 ** pype@21.11.05 -- making it compile under GCC 3X
 *****************************************************************/
@plugin "client.pl"

client "sys.iobroker":manager as io;

#include <api/ioman.sym>
#include <sys/io.h>
#include <sys/kdsobj.h>
#include <koLib/strbuff.h>
#include <sys/display.h>
#include <koLib/arrays.h>
#include <policy.h>
#include <pci.h>



extern kdsNamer *ioFeatures ;

kStatus pciSetId(kdsRecognizer *oracle, kdsObject obj, int serial)
{
  ioPciDeviceNfo *dev=((ioDeviceNfo*)obj)->data;
  log(KLOG_DEBUG,0,"PCI vendor %4x device %4x received ID %i",dev->vendor, dev->device,serial);
  dev->ID=serial;
  return SUCCESS;
}

char *pciToString(kdsRecognizer* oracle, kdsObject obj)
{
  ioPciDeviceNfo *dev=((ioDeviceNfo*)obj)->data;
  kStringBuffer *sb=sCurrent();

  if (!sb) return "<ioPciDeviceNfo>";
  else {
    char  *buf=sHere(sb);
    sb->used+=kprints(buf,sLen(sb),"ioPCIdevice %i @(%2x-%2x-%2x)",
		      dev->ID,
		      dev->pci_id.init.bus,
		      dev->pci_id.init.dev,
		      dev->pci_id.init.fn);
    return buf;
  }
}

dword pciLookup(kdsRecognizer* oracle, kdsObject obj, char *path, byte *type)
{
  dword v=0;

  static char *fields[]={
    "ID","config","pci_id",
    "vendor","device",
    // "command","status",
    "revision","class","subClass","progIf",
    "cacheLine","latency","headerType",
    "baseAddr0","baseAddr1","baseAddr2","baseAddr3","baseAddr4","baseAddr5",
    "cis",
    "subVendor","subSystem",
    "expRomAddr",
    "irqLine","irqPin",
    "minGnt","maxLat","features",
    NULL}  ;

  ioPciDeviceNfo *dev=((ioDeviceNfo*)obj)->data;
  byte t=KDS_INVALID ;

  enter(DBKDS,"ioPciDeviceNfo::lookup");
  switch(*path) {

  case '*':
      v=(dword) acNew(fields);
      t=KDS_ATOMIC|KDSA_POINTER;
      break ;

  case 'b':{
    switch(*(path+8)){
    case '0': // baseAddr0
        v=dev->baseAddr0 ;
        t=KDS_ATOMIC|KDSA_INT;
        break;
      case '1':
        v=dev->baseAddr1 ;
        t=KDS_ATOMIC|KDSA_INT;
        break;
      case '2':
        v=dev->baseAddr2 ;
        t=KDS_ATOMIC|KDSA_INT;
        break;
      case '3':
        v=dev->baseAddr3 ;
        t=KDS_ATOMIC|KDSA_INT;
        break;
      case '4':
        v=dev->baseAddr4 ;
        t=KDS_ATOMIC|KDSA_INT;
        break;
    case '5':// ... baseAddr5
        v=dev->baseAddr5 ;
        t=KDS_ATOMIC|KDSA_INT;
        break;
    }
    break ;
  }

  case 'c':{
    switch(*(path+1)){
    case 'a':
      v=dev->cacheLine ;
      t=KDS_ATOMIC|KDSA_INT;
      break;
    case 'i':
      v=dev->cis ;
      t=KDS_ATOMIC|KDSA_INT;
      break;
    case 'l':
      v=dev->class ;
      t=KDS_ATOMIC|KDSA_INT;
      break;
    case 'o': // access the configuration namer.
      /* we need to remove 'config.' from the name and submit that for 
       * another lookup. */
      sign("looking up for %s\n",path);
      anykey();
      if (strlen(path)==strlen("config")) {
	v=(dword)dev->parent->config;
	t=v?KDS_SET:KDS_INVALID;
      } else {
	
	v=kdsLookup(dev->parent->config,path+sizeof("config"),&t).i;
	sign("sublookup returned %x(%i)",v,t);
	anykey();
      }
      break ;
    }
    break ;
  }

  case 'd': // device ID.
    v=dev->device ;
    t=KDS_ATOMIC|KDSA_INT;
    break;

  case 'e':
    v=dev->expRomAddr;
    t=KDS_ATOMIC|KDSA_INT;
    break;

  case 'h':
    v=dev->headerType;
    t=KDS_ATOMIC|KDSA_INT;
    break;

  case 'I': // internal device UID.
      v=dev->ID;
      t=KDS_ATOMIC|KDSA_INT;
      break ;

  case 'i':{
    switch(*(path+3)){
      case 'L':
        v=dev->irqLine;
        t=KDS_ATOMIC|KDSA_INT;
        break ;
      case 'P':
        v=dev->irqPin;
        t=KDS_ATOMIC|KDSA_INT;
        break ;
    }
    break ;
  }

  case 'l':
      v=dev->latency ;
      t=KDS_ATOMIC|KDSA_INT;
      break ;

  case 'm':{
    switch(*(path+3)){
      case 'G':
        v=dev->minGnt ;
        t=KDS_ATOMIC|KDSA_INT;
        break ;
      case 'L':
        v=dev->maxLat ;
        t=KDS_ATOMIC|KDSA_INT;
        break ;
    }
    break ;
  }

  case 'p':{
    switch(*(path+1)){
      case 'c':{
        kStringBuffer *sb=sCurrent();

        if (sb) {
          char *buf=sHere(sb);
          sb->used+=kprints(buf, sLen(sb), "%2x-%2x-%2x",
			dev->pci_id.init.bus,
			dev->pci_id.init.dev,
			dev->pci_id.init.fn);
          v=(dword)buf;
        } else v=(dword)"<stringbuffer required>";
        t=KDS_ATOMIC|KDSA_ALPHA;
        break ;
      }
      case 'r':
        v=dev->progIf ;
        t=KDS_ATOMIC|KDSA_INT;
        break ;
    }
    break ;
  }

  case 'r':
    v=dev->revision ;
    t=KDS_ATOMIC|KDSA_INT;
    break ;

  case 's':{
    switch(*(path+3)){
      case 'V':
        v=dev->subVendor ;
        t=KDS_ATOMIC|KDSA_INT;
        break ;
      case 'S':
        v=dev->subSystem ;
        t=KDS_ATOMIC|KDSA_INT;
        break ;
      case 'C':
        v=dev->subClass ;
        t=KDS_ATOMIC|KDSA_INT;
        break ;
      case 't':
        v=dev->status ;
        t=KDS_ATOMIC|KDSA_INT;
    }
    break ;
  }

  case 'v':
    v=dev->vendor ;
    t=KDS_ATOMIC|KDSA_INT;
    break ;

  case 'f': {
      ioFeature *f=dev->parent->features;
      sign("parent structure located at %x and refers to %x (vs %x)\n",
	   dev->parent, dev->parent->data, dev) ;
      sign("generating string of features:\n") ;
      v=(dword) ioPrintFeatures(f);
      t=KDS_ATOMIC|KDSA_ALPHA;
      break ;
  }

  default:
    t=KDS_INVALID;
    break ;
  }

  if(type) *type=t ;
  return intleave(v) ;
}

#define pciExecute NULL

#define _(x...) (char**)(&(char*[]){ x })
struct {
    char *classname;
    int nsub;
    char **subnames;
} pci_classes[]={
    [0]={ "misc", 2, // pci_unclassified
	  _("any/","leg-vga/")},
    [1]={ "disk", 5, // pci_massStorage
	  _("scsi/","ide/","floppy/","ipi/","raid/")},
    [2]={"net", 5,   // pci_network
	 _("eth/","tokenring/","fddi/","atm/","isdn/")},
    [3]={ "display",3, _("vga/","xga/","3d/")},
    [4]={ "media", 3, _("video/","audio/","phone/")},
    [5]={ "mem", 2, _("ram/","flash/")},
    [6]={ "misc", 11, //pci bridges
	  _("tohost/","toISA/","toEISA/","toMCA/",
	    "toPCI/","pcmcia/","toNubus/","toCardbus/",
	    "toRaceWay/","st-pci2pci/","infiniband2pci/")},
    [7]={ "comm", 4,
	  _("serial/","parallel/","multiserial/","modem/") },
    [8]={ "misc", 5,  _("PIC/","DMA/","PIT/","RTC/","hotplug/")},
    [9]={ "input", 4, _("keyb/","pen/","mouse/","scanner/","game/") },
    [0x0a]={ "misc", 1, _("docking/")},
    [0x0b]={ "processor", 0 }, // non-uniform addressing. not handled.
    [0x0c]{ "misc", 6, // pci serial bus
	    _("bus-firewire/","bus-access/","bus-ssa/","bus-usb/",
	      "bus-fibre/","bus-smbus/","bus-infiniband/") },
    [0x0d]={ "comm", 2, _("irda/","ir/") },  // pci wireless
    [0x0e]={ "misc", 1, _("i2o/") },
    [0x0f]={ "comm", 2, // pci satellite communications
	     _("sat-tv/","sat-audio/","sat-voice/","sat-data/")},
    [0x10]={ "misc", 0 }, // pci encryption class not supported.
    [0x11]={ "misc", 2, _("dsp_dpio/","dsp_perf/") },
  };
void resolveStrings(unsigned _class, unsigned subclass, char** c, char** d)
{
  

  if (_class <= 0x11) {
    *c=pci_classes[_class].classname;
    if (subclass < pci_classes[_class].nsub) {
      *d=pci_classes[_class].subnames[subclass];
    } else *d="unknown/";
   
  } else {
    *c="unknown";
    *d="unknown/";
  }

  

}


void pciRegister(kdsNamer *where, char *name, ioPciDeviceNfo *nfo)
{
  static kdsRecognizer recognizer = kdsRecognizerInit(pci);
  if (!where->oracle) kdsRegister(where,"?",KPTR(&recognizer));
  kdsRegister(where,name,KDS_SERIAL_REQUEST|KOBJ(nfo->parent));
}

void registerPciDevice(ioPciDeviceNfo *pci_nfo)
{
/* templates for features listing.
 * the 'extra:5' will give preference to drivers from the 'right' vendor
 * among generic drivers and from device-specific drivers against vendor-generic drivers.
 */
  static ioFeature vendor=  {mode:IOF_PROVIDE,description:"Vendor ID",extra:5};
  static ioFeature device=  {mode:IOF_PROVIDE,description:"Device ID",extra:5};
  static ioFeature devclass={mode:IOF_REQUEST,description:"Device class",extra:5};

  /*                      '0....5....10.." */
  static char vendorid[]= "pcivendor-xxxx";
  static char deviceid[]= "pci-vxxxxpxxxx";
  char *classname = NULL;
  char *devname   = NULL;
  //  unsigned class ;
  koList *features=NULL;
  kdsNamer *where ;

  kprints(vendorid+10,4,"%4x",pci_nfo->vendor);
  vendor.serial=kdsRegister(ioFeatures,vendorid,KDS_REUSE|KSERIAL());
  features=lCons(&vendor,features);

  /* device id is pointless without vendor id */
  kprints(deviceid,sizeof(deviceid),"pci-v%4xp%4x",pci_nfo->vendor,pci_nfo->device);
  device.serial=kdsRegister(ioFeatures,deviceid,KDS_REUSE|KSERIAL());
  features=lCons(&device,features);

  resolveStrings(pci_nfo->class, pci_nfo->subClass, &classname, &devname) ;
  devclass.serial=kdsRegister(ioFeatures,classname,KDS_REUSE|KSERIAL());
  features=lCons(&devclass,features);


  if (devname) {
    char *lastchr=devname+strlen(devname)-1;

    if (*lastchr<'9') (*lastchr)++;
    else log(KLOG_ERROR,0,"too many devices (%i) in pci.%s.%s",
	     (int) *lastchr, classname, devname);
    /*
      else {
      if (*lastchr=='9') {*lastchr='A';}
      else {
      if (*lastchr<'Z') {(*lastchr)++;}
      }
      }
    */
  }

  log(KLOG_DEBUG,0,"registering pci device %s from %s",
      classname, devname);
  pci_nfo->parent = ioAddDevice("pci",devname,pci_nfo,features);

  where = ioTellWhere(classname,"pci") ;
  pciRegister(where,devname, pci_nfo) ;

 /*kprint("system.device.%s.pci.%s pci-%2i-%2i-%2i %s %s Class-%2x.%2x\n",
          classname,
	  devname,
          pci_nfo->pci_id.init.bus,
          pci_nfo->pci_id.init.dev,
          pci_nfo->pci_id.init.fn,
          vendorid, deviceid,
          pci_nfo->class,
	  pci_nfo->subclass
        ) ;
  */
}
