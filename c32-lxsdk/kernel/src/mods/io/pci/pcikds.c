/* -- slang -- */
/*****************************************************************
 ** Performs registration and support of PCI devices within KDS **
 **-------------------------------------------------------------**
 ** <please insert whatever interresting things you can think of>*
 **-------------------------------------------------------------**
 ** Initial release : whyme_t @ 14.09.04                        **
 *****************************************************************/
#include <api/kernel.api>

#include <sys/global.h>

#define __SYS__IOBROKER_MANAGER_PREFIX(x) io##x

#include <api/iobasics.api>
#include <api/iobroker.api>
#include <api/ioman.sym>
#include <slang.h>
#include <sys/io.h>
#include <sys/kdsobj.h>

#include <pci.h>

ioFeature vendor={mode:IOF_PROVIDE,description:"Vendor ID"};
ioFeature device={mode:IOF_PROVIDE,description:"Device ID"};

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
  return "<ioPciDeviceNfo>";
}

dword pciLookup(kdsRecognizer* oracle, kdsObject obj, char *path, byte *type)
{
  dword v=0;
  static char *fields[]={"ID","pci_id","vendor","device","class",
			 "subclass","features",NULL}  ;

  ioPciDeviceNfo *dev=((ioDeviceNfo*)obj)->data;
  byte t=KDS_INVALID ;
  //  char *pci_id = "xx-xx-xx" ;

  enter(DBKDS,"ioPciDeviceNfo::lookup");
  switch(*path) {
  case '*':
      v=(dword) acNew(fields);
      t=KDS_ATOMIC|KDSA_POINTER;
      break ;

  case 'I':
      v=dev->ID;
      t=KDS_ATOMIC|KDSA_INT;
      break ;

  case 'p': {
    kStringBuffer *sb=sCurrent();

    if (sb) {
      char *buf=sHere(sb);
      sb->used+=kprints(buf, sLen(sb), "%2x-%2x-%2x",
			dev->pci_id.init.bus,
			dev->pci_id.init.dev,
			"%2x",dev->pci_id.init.fn);
      v=(dword)buf;
    } else v=(dword)"<stringbuffer required>";
    t=KDS_ATOMIC|KDSA_ALPHA;
    break ;
  }
  case 'v':
      v=dev->vendor ;
      t=KDS_ATOMIC|KDSA_INT;
      break ;

  case 'd':
      v=dev->device ;
      t=KDS_ATOMIC|KDSA_INT;
      break ;

  case 'c':
      v=dev->class ;
      t=KDS_ATOMIC|KDSA_INT;
      break ;

  case 's':
      v=dev->subclass ;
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

void resolveStrings(unsigned class, unsigned subclass, char** c, char** d)
{
  switch(class)
  {
    case 0x00:
    {
      *c = "unclassified" ;
      switch(subclass)
      {
        case 0x00:{*d = "nonVga" ; break ;}
	case 0x01:{*d = "vga" ; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x01:
    {
      *c = "massStorage" ;
      switch(subclass)
      {
        case 0x00:{*d = "scsi" ; break ;}
	case 0x01:{*d = "ide" ; break ;}
	case 0x02:{*d = "floppy" ; break ;}
	case 0x03:{*d = "ipibus" ; break ;}
	case 0x04:{*d = "raidbus" ; break ;}
	case 0x80:{*d = "unkown" ; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x02:
    {
      *c = "network" ;
      switch(subclass)
      {
        case 0x00:{*d = "ethernet" ; break ;}
	case 0x01:{*d = "tokenring" ; break ;}
	case 0x02:{*d = "fddi" ; break ;}
	case 0x03:{*d = "atm" ; break ;}
	case 0x04:{*d = "isdn" ; break ;}
	case 0x80:{*d = "unkown" ; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x03:
    {
      *c = "display" ;
      switch(subclass)
      {
        case 0x00:{*d = "vga" ; break ;}
        case 0x01:{*d = "xga" ; break ;}
	case 0x02:{*d = "3d" ; break ;}
	case 0x80:{*d = "unkown" ; break ;}
        default:  {*d = "???" ;}
      }
      break ;
    }

    case 0x04:
    {
      *c = "multimedia" ;
      switch(subclass)
      {
        case 0x00:{*d = "video" ; break ;}
	case 0x01:{*d = "audio" ; break ;}
	case 0x02:{*d = "telephony" ; break ;}
	case 0x80:{*d = "unkown" ; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x05:
    {
      *c = "memory" ;
      switch(subclass)
      {
        case 0x00:{*d = "ram" ; break ;}
	case 0x01:{*d = "flash" ; break ;}
	case 0x80:{*d = "unkown" ; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x06:
    {
      *c = "bridge" ;
      switch(subclass)
      {
        case 0x00:{*d = "host" ; break ;}
        case 0x01:{*d = "isa" ;  break ;}
	case 0x02:{*d = "eisa" ; break ;}
	case 0x03:{*d = "microchannel"; break;}
	case 0x04:{*d = "pci" ; break ;}
	case 0x05:{*d = "pcmcia"; break ;}
	case 0x06:{*d = "nubus"; break ;}
	case 0x07:{*d = "cardbus"; break;}
	case 0x08:{*d = "raceway"; break;}
	case 0x09:{*d = "st-pci2pci"; break;}
	case 0x0A:{*d = "infiniband2pci"; break;}
	case 0x80:{*d = "unkown"; break;}
        default:  {*d = "???" ;}
      }
      break ;
    }

    case 0x07:
    {
      *c = "communication" ;
      switch(subclass)
      {
        case 0x00:{*d = "serial" ; break ;}
	case 0x01:{*d = "parallel" ; break ;}
	case 0x02:{*d = "multiportserial"; break ;}
	case 0x03:{*d = "modem"; break ;}
	case 0x80:{*d = "unkown"; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x08:
    {
      *c = "genericperipheral" ;
      switch(subclass)
      {
        case 0x00:{*d = "pic" ; break ;}
	case 0x01:{*d = "dma" ; break ;}
	case 0x02:{*d = "timer"; break ;}
	case 0x03:{*d = "rtc" ; break ;}
	case 0x04:{*d = "pci-hot-plug"; break ;}
	case 0x80:{*d = "unkown"; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x09:
    {
      *c = "inputdevice" ;
      switch(subclass)
      {
        case 0x00:{*d = "keyboard" ; break ;}
	case 0x01:{*d = "digitizer-pen" ; break ;}
	case 0x02:{*d = "mouse" ; break ;}
	case 0x03:{*d = "scanner"; break ;}
	case 0x04:{*d = "gameport"; break;}
	case 0x80:{*d = "unkown"; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x0A:
    {
      *c = "docking-station" ;
      switch(subclass)
      {
        case 0x00:{*d = "general" ; break ;}
	case 0x80:{*d = "unkown" ; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x0B:
    {
      *c = "processor" ;
      switch(subclass)
      {
        case 0x00:{*d = "386" ; break ;}
	case 0x01:{*d = "486" ; break ;}
	case 0x02:{*d = "pentium" ; break ;}
	case 0x10:{*d = "alpha" ; break ;}
	case 0x20:{*d = "power-pc" ; break ;}
	case 0x30:{*d = "mips" ; break ;}
	case 0x40:{*d = "co-processor"; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x0C:
    {
      *c = "serial-bus" ;
      switch(subclass)
      {
        case 0x00:{*d = "firewire" ; break ;}
	case 0x01:{*d = "access" ; break ;}
	case 0x02:{*d = "ssa" ; break ;}
	case 0x03:{*d = "usb" ; break ;}
	case 0x04:{*d = "fibre" ; break ;}
	case 0x05:{*d = "smbus" ; break ;}
	case 0x06:{*d = "infiniband"; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x0D:
    {
      *c = "wireless" ;
      switch(subclass)
      {
        case 0x00:{*d = "irda" ; break ;}
	case 0x01:{*d = "ir" ; break ;}
	case 0x80:{*d = "unkown" ; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x0E:
    {
      *c = "intelligent" ;
      switch(subclass)
      {
        case 0x00:{*d = "i20" ; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x0F:
    {
      *c = "satellite-communications" ;
      switch(subclass)
      {
        case 0x00:{*d = "tv" ; break ;}
	case 0x01:{*d = "audio" ; break ;}
	case 0x03:{*d = "voice" ; break ;}
	case 0x04:{*d = "data"; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x10:
    {
      *c = "encryption" ;
      switch(subclass)
      {
        case 0x00:{*d = "network-and-computing" ; break ;}
	case 0x10:{*d = "entertainment" ; break ;}
	case 0x80:{*d = "unkown"; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    case 0x11:
    {
      *c = "signal-processing" ;
      switch(subclass)
      {
        case 0x00:{*d = "dpio" ; break ;}
	case 0x01:{*d = "performance-counter" ; break ;}
	case 0x10:{*d = "communication-synchronizer"; break ;}
	default:  {*d = "???" ; break ;}
      }
      break ;
    }

    default:
    {
      *c = "???" ;
      *d = "???" ;
    }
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
  char *vendorid = "pcivendor-xxxx";
  char *deviceid = "pcidevice-xxxx";
  char *classname = "         " ;
  char *devname   = "         " ;
  unsigned class ;
  koList *features=NULL;
  kdsNamer *where ;

  kprints(vendorid+10,4,"%4x",pci_nfo->vendor);
  vendor.serial=kdsRegister(ioFeatures,vendorid,KDS_REUSE|KSERIAL());
  features=lCons(&vendor,features);

  kprints(deviceid+10,4,"%4x",pci_nfo->device) ;
  device.serial=kdsRegister(ioFeatures,deviceid,KDS_REUSE|KSERIAL());
  features=lCons(&device,features);

  resolveStrings(pci_nfo->class, pci_nfo->subclass, &classname, &devname) ;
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
