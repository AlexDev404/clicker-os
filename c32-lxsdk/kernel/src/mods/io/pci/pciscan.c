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

ioBusNfo *pciBus ;

client("sys.iobroker","manager") ioClient;

kdsNamer *ioFeatures;

void pci_enum(void)
{
  ioPciDeviceNfo *pci_nfo ;
  unsigned int b, d, f, count ;

  kprint("enumerating PCI...\n") ;
  for(b=0, count=0; b<8; b++) { //8 BUSSES
    for(d=0; d<32; d++) {       //UP TO 32 DEVICES
      for(f=0; f<8; f++) {      //UP TO 8 FUNCTIONS
        pci_nfo = kalloc(KMEM_KERNEL,sizeof(ioPciDeviceNfo)) ;

        pci_nfo->pci_id = pciBdf2Conf(b,d,f) ;

        pciReadCfgWord(&pci_nfo->pci_id, PCICFG_VENDORID, &pci_nfo->vendor) ;
	pciReadCfgByte(&pci_nfo->pci_id, PCICFG_HEADERTYPE, &pci_nfo->headerType);

        if(pci_nfo->vendor != 0xFFFF && pci_nfo->vendor!=0 &&
	   pci_nfo->headerType!=0x80) {
          pciReadCfgWord(&pci_nfo->pci_id, PCICFG_DEVICEID, &pci_nfo->device) ;
	  pciReadCfgByte(&pci_nfo->pci_id, 0xB, &pci_nfo->class) ;
	  pciReadCfgByte(&pci_nfo->pci_id, 0xA, &pci_nfo->subclass) ;

          registerPciDevice(pci_nfo) ;
          count++ ;
        } else {
          kfree(pci_nfo) ;
        }
      }
    }
  }
  kprint("PCI enumeration complete, %i device functions found\n", count) ;
}

kStatus init()
{
  enter(DBIO|DBINIT,"PCI::scan") ;

  ioFeatures=kdsLookup(NULL,"system.io.features",NULL).set ;

  sign("-creating namespace") ;
  anykey() ;
  pciBus=ioCreateBus("pci") ;
  pci_enum() ;
  sign("all done\n") ;
  anykey() ;
  return intleave(SUCCESS);
}

