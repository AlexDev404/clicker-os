/* -- slang -- */
#include <api/kernel.api>

#include <sys/global.h>

#define __SYS__IOBROKER_MANAGER_PREFIX(x) io##x

#include <api/iobasics.api>
#include <api/iobroker.api>
#include <api/ioman.sym>
#include <slang.h>
#include <sys/io.h>
#include <pci.h>

ioFeature vendor={mode:IOF_PROVIDE,description:"Vendor ID"};
ioFeature device={mode:IOF_PROVIDE,description:"Device ID"};

extern kdsNamer *ioFeatures ;
extern kdsNamer *n ;

void registerPciDevice(ioPciDeviceNfo *pci_nfo)
{
  //ioDeviceNfo *nfo ;
  char *vendorid = "pcivendor-xxxx";
  char *deviceid = "pcidevice-xxxx";
  char *ivendor, *idevice ;
  koList *features=NULL;

  kprints(vendorid+10,4,"%4x",pci_nfo->vendor);
  ivendor=kdsIntern(ioFeatures->dom,vendorid);
  kdsValidate(ioFeatures->dom,ivendor);
  vendor.serial=kdsRegister(ioFeatures,ivendor,KDS_REUSE|KSERIAL());
  features=lCons(&vendor,features);

  kprints(deviceid+10,4,"%4x",pci_nfo->device) ;
  idevice=kdsIntern(ioFeatures->dom,deviceid) ;
  kdsValidate(ioFeatures->dom,idevice) ;
  device.serial=kdsRegister(ioFeatures,idevice,KDS_REUSE|KSERIAL());
  features=lCons(&device,features);

  pci_nfo->parent = ioAddDevice("pci","<blah>",pci_nfo,features);

  kprint("pci-%2i-%2i-%2i %s %s Class-%2x.%2x\n",
          pci_nfo->pci_id.init.bus,
          pci_nfo->pci_id.init.dev,
          pci_nfo->pci_id.init.fn,
          vendorid, deviceid,
          pci_nfo->class[1], pci_nfo->class[0]
        ) ;
}
