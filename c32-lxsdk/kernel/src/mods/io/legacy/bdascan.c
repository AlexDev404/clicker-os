/****************************************************************
 ** Bios Data Area scanner                                     **
 **------------------------------------------------------------**
 ** This tool will act as a busscanner for legacy devices that **
 ** are mentionned in Bios Data Area                           **
 **------------------------------------------------------------**
 ** Initial release: pype, 02.03.05                            **
 ****************************************************************/

@plugin "client.pl","driver.pl","list.pl"

client "sys.iobroker":manager as io;
using "dev.input":events as basic_input;


#include <sys/io.h>
#include <sys/naming.h>
#include <sys/display.h>
#include <drivers.h>
#include <sys/kdsobj.h>

@driver {
  bus:     "bus";
  request: "BOOTLOAD" (0x10);
  provide: "bdascan";
};

ioBusNfo *ps2;
struct BiosDataArea {
  word serial_base[4];
  word parallel_base[3];
  word EBDA_segment;
  word hardware;
  byte post_status;
  byte memory[2];
  byte reserved[2];
  byte keyboard[7+32];
  byte floppy[10];
  byte videomode;
  word videowidth;
  word videopage;
  word videoalt[28];
  dword midnight;
  byte misc[5];
  byte hddisks;
};

ioFeature _ps2mouse={
  mode:IOF_SUPPORT,
  description: "PS/2 pointing device"
};

ioFeature _haswheel={
  mode:IOF_SUPPORT,
  description: "wheel-capable device"
};

ioFeature _ps2keyboard={
  mode:IOF_SUPPORT,
  description: "PS/2 character device"
};

//! access the description of the device.
dword devLookup(kdsRecognizer* oracle, kdsObject obj, char *path, byte *type)
{
  dword v=0;
  static char *fields[]={"ID","features",NULL};

  ioDeviceNfo *dev=(ioDeviceNfo*)obj;
  byte t=KDS_INVALID;
  
  enter(DBKDS,"ioDeviceNfo::lookup");
  switch(*path) {
  case '*': v=(dword) acNew(fields);t=KDS_ATOMIC|KDSA_POINTER; break;
  case 'I': v=*((dword*)dev->data); t=KDS_ATOMIC|KDSA_INT;     break;
  case 'f': {
    ioFeature *f=dev->features;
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

char *devToString(kdsRecognizer *oracle, kdsObject  obj)
{
  return ((ioDeviceNfo*)obj)->pname;
}

kStatus devSetId(kdsRecognizer* oracle, kdsObject obj, int serial)
{
  if (!((ioDeviceNfo*)obj)->data)
    return FAIL;
  *((dword*)((ioDeviceNfo*)obj)->data)=serial;
  return SUCCESS;
}


#define devExecute NULL

kStatus init() 
{
  //  struct BiosDataArea *bda=a2l(0x400);
  struct BiosDataArea bda;
  kdsNamer *ioFeatures=kdsLookup(NULL,"system.io.features",NULL).set;
  {
    unsigned i;
    unsigned *d=(unsigned*)&bda;
    unsigned *s=a2l(0x400);
    word save=fseg(0x18);
    for (i=0;i<sizeof(bda)/sizeof(int);i++) {
      *d=fpeek(s);
      d++; s++;
    }
    fseg(save);
  }


  ps2=ioCreateBus("ps2");

  _ps2mouse.serial=kdsRegister(ioFeatures,"input-ps2mouse",KDS_REUSE|KSERIAL());
  _haswheel.serial=kdsRegister(ioFeatures,"input-wheelmouse",KDS_REUSE|KSERIAL());

  _ps2keyboard.serial=kdsRegister(ioFeatures,"input-ps2keyboard",KDS_REUSE|KSERIAL()) ;

  if (bda.hardware&4) {
    struct ioDeviceNfo* dev;
    static int ps2mouseId;
    static kdsRecognizer devcognizer= kdsRecognizerInit(dev);

    kdsNamer *where;
    @list(ioFeature*) features=lCons(&_ps2mouse,NULL);
    kprint("[BIOS] PS/2 pointing device avl.\n");
    /* insert code for wheel detection */

    /* insert code for device registration */
    dev=ioAddDevice("ps2","mouse0",&ps2mouseId,features);
    where=ioTellWhere("input",NULL);
    kdsRegister(where,"?",KPTR(&devcognizer));
    kdsRegister(where,"mouse0",KDS_SERIAL_REQUEST|KOBJ(dev));
  }

  /*ps2keyboard*/
  {
    struct ioDeviceNfo* dev;
    static int ps2keyboardId;
    static kdsRecognizer devcognizer=kdsRecognizerInit(dev);
    kdsNamer *where;
    @list(ioFeatures*) features=lCons(&_ps2keyboard,NULL);
    kprint("[BIOS] PS/2 character device avl.\n") ;
    dev=ioAddDevice("ps2","keyboard0",&ps2keyboardId,features);
    where=ioTellWhere("input",NULL) ;
    kdsRegister(where,"?",KPTR(&devcognizer));
    kdsRegister(where,"keyboard0",KDS_SERIAL_REQUEST|KOBJ(dev));
  }

  kprint("[BIOS] %i floppy disk units\n",1+((bda.hardware>>6)&3));
  kprint("[BIOS] %i serial comm units\n",(bda.hardware>>9)&7);
  kprint("[BIOS] %i parallel    units\n",(bda.hardware>>14)&3);
  kprint("[BIOS] %i fixed  disk units\n",bda.hddisks);
  return SUCCESS;
}
