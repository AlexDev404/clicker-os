/***************************************************************
 ** PCI mode 1 enumeration                                    **
 **-----------------------------------------------------------**
 ** crawls through possible busses and identifies PCI devices **
 ** then ask pcikds to register them                          **
 **-----------------------------------------------------------**
 ** Initial release: whyme_t, around xx.09.04                 **
 ** Last Debug:                                               **
 **  pype - 12.10.04  fix multi-function devices.             **
 ** Last change:                                              **
 ***************************************************************/
@plugin "client.pl","symbols.pl","driver.pl"
client "sys.iobroker":manager as io;
#include <api/ioman.sym>

#include <sys/io.h>
#include <sys/display.h>
#include <pci.h>
#include <resource.h>
#include "noexport.h"

ioBusNfo *pciBus ;
kdsNamer *ioFeatures;
ioOwner ioPciModule;

@driver pciscan = {
  bus: "bus";
  request: "BOOTLOAD"(0x10);
  support: "pciscan";
}

group "system.io.port" {
    ioResource objexp("PCIConfig1Addr") pciConfig1Addr=
      IO_PORTS_DEF(PCI_CONFIG1_ADR, PCI_CONFIG1_ADR, &ioPciModule) ;
    ioResource objexp("PCIConfig1Data") pciConfig1Data=
      IO_PORTS_DEF(PCI_CONFIG1_DATA, PCI_CONFIG1_DATA, &ioPciModule) ;
}

void pci_enum(void)
{
  ioPciDeviceNfo *pci_nfo ;
  unsigned int b, d, f, count ;
  byte nbus=1;

  kprint("enumerating PCI...\n") ;
  for(b=0, count=0; b<nbus; b++) { //8 BUSSES
    for(d=0; d<32; d++) {       //UP TO 32 DEVICES
      byte nfuncs=1;
      
      for(f=0; f<nfuncs; f++) {     
#ifdef __PARANOIA__
	dword d0;
	word w0;
	byte b0;
#endif
        pci_nfo = kalloc(KMEM_KERNEL,sizeof(ioPciDeviceNfo)) ;

        pci_nfo->pci_id = pciBdf2Conf(b,d,f) ;
	
	pciReadCfgByte(&pci_nfo->pci_id, 0x0e , &(pci_nfo->headerType));
	/** according to http://www.acm.uiuc.edu/sigops/roll_your_own/7.c.html
	 *  htype&0x80 is set when we have a multi-function device.
	 */

        pciReadCfgWord(&pci_nfo->pci_id, PCICFG_VENDORID, &pci_nfo->vendor) ;

        if(pci_nfo->vendor != 0xFFFF && pci_nfo->vendor!=0) {
	  if ((pci_nfo->headerType&0x80)==0x80) {
	    kprint("detected multi-functions device\n");
	    nfuncs=8;
	  }

#ifdef __PARANOIA__
	  kprint("d-");
	  for (i=0;i<16;i+=4) {
	    pciReadCfgDword(&pci_nfo->pci_id,i,&d0);
	    kprint("%x    ",d0);
	  }
	  kprint("\n");
	  
	  kprint("w-");
	  for (i=0;i<16;i+=2) {
	    pciReadCfgWord(&pci_nfo->pci_id,i,&w0);
	    kprint("%4x  ",w0);
	  }
	  kprint("\n");

	  kprint("b-");
	  for (i=0;i<16;i++) {
	    pciReadCfgByte(&pci_nfo->pci_id,i,&b0);
	    kprint("%2x ",b0);
	  }
	  kprint("\n");
#endif

	  pciReadCfgWord(&pci_nfo->pci_id, PCICFG_DEVICEID, &(pci_nfo->device)) ;

	  pciReadCfgWord(&pci_nfo->pci_id, PCICFG_COMMAND, &(pci_nfo->command)) ;
	  pciReadCfgWord(&pci_nfo->pci_id, PCICFG_STATUS, &(pci_nfo->status)) ;

	  pciReadCfgByte(&pci_nfo->pci_id, PCICFG_REVISION, &(pci_nfo->revision)) ;
	  pciReadCfgByte(&pci_nfo->pci_id, PCICFG_CLASS, &(pci_nfo->class)) ;
	  pciReadCfgByte(&pci_nfo->pci_id, PCICFG_SUBCLASS, &(pci_nfo->subClass)) ;
	  pciReadCfgByte(&pci_nfo->pci_id, PCICFG_PROGIF, &(pci_nfo->progIf)) ;

	  pciReadCfgByte(&pci_nfo->pci_id, PCICFG_CACHELINE, &(pci_nfo->cacheLine)) ;
	  pciReadCfgByte(&pci_nfo->pci_id, PCICFG_LATENCY, &(pci_nfo->latency)) ;
	  //headertype already read
	  //perform bist test if bit 7 is set? write to bit 6, and read a 0 within 2 seconds in 0-3 else error

	  pciReadCfgDword(&pci_nfo->pci_id, PCICFG_BASEADDR0, &(pci_nfo->baseAddr0)) ;
	  pciReadCfgDword(&pci_nfo->pci_id, PCICFG_BASEADDR1, &(pci_nfo->baseAddr1)) ;
	  pciReadCfgDword(&pci_nfo->pci_id, PCICFG_BASEADDR2, &(pci_nfo->baseAddr2)) ;
	  pciReadCfgDword(&pci_nfo->pci_id, PCICFG_BASEADDR3, &(pci_nfo->baseAddr3)) ;
	  pciReadCfgDword(&pci_nfo->pci_id, PCICFG_BASEADDR4, &(pci_nfo->baseAddr4)) ;
	  pciReadCfgDword(&pci_nfo->pci_id, PCICFG_BASEADDR5, &(pci_nfo->baseAddr5)) ;

	  pciReadCfgDword(&pci_nfo->pci_id, PCICFG_CIS, &(pci_nfo->cis)) ;

	  pciReadCfgWord(&pci_nfo->pci_id, PCICFG_SUBVENDOR, &(pci_nfo->subVendor)) ;
	  pciReadCfgWord(&pci_nfo->pci_id, PCICFG_SUBSYSTEM, &(pci_nfo->subSystem)) ;

	  pciReadCfgDword(&pci_nfo->pci_id, PCICFG_EXPROM, &(pci_nfo->expRomAddr)) ;

	  pciReadCfgByte(&pci_nfo->pci_id, PCICFG_IRQLINE, &(pci_nfo->irqLine)) ;
	  pciReadCfgByte(&pci_nfo->pci_id, PCICFG_IRQPIN, &(pci_nfo->irqPin)) ;
	  pciReadCfgByte(&pci_nfo->pci_id, PCICFG_MINGNT, &(pci_nfo->minGnt)) ;
	  pciReadCfgByte(&pci_nfo->pci_id, PCICFG_MAXLAT, &(pci_nfo->maxLat)) ;

          registerPciDevice(pci_nfo) ;
          count++ ;
	  
	  if ((pci_nfo->headerType&0x7f)==0x01) {
	    if (pciReadCfgByte(&pci_nfo->pci_id, 0x1a, &nbus))
	      nbus++;
	    kprint("found a bridge: %i buses to scan",nbus);
	  }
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

