/* -- slang -- */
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
  byte nbus=1;

  kprint("enumerating PCI...\n") ;
  for(b=0, count=0; b<nbus; b++) { //8 BUSSES
    for(d=0; d<32; d++) {       //UP TO 32 DEVICES
      byte htype=0,nfuncs=1;
      
      for(f=0; f<nfuncs; f++) {     
	dword d0;
	word w0;
	byte b0;
        pci_nfo = kalloc(KMEM_KERNEL,sizeof(ioPciDeviceNfo)) ;

        pci_nfo->pci_id = pciBdf2Conf(b,d,f) ;
	
	pciReadCfgByte(&pci_nfo->pci_id, 0x0e , &(pci_nfo->headerType));
	/** according to http://www.acm.uiuc.edu/sigops/roll_your_own/7.c.html
	 *  htype&0x80 is set when we have a multi-function device.
	 */

        pciReadCfgWord(&pci_nfo->pci_id, PCICFG_VENDORID, &pci_nfo->vendor) ;

        if(pci_nfo->vendor != 0xFFFF && pci_nfo->vendor!=0) {
	  int i;

	  if ((pci_nfo->headerType&0x80)==0x80) {
	    kprint("detected multi-functions device\n");
	    nfuncs=8;
	  }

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

          pciReadCfgWord(&pci_nfo->pci_id, PCICFG_DEVICEID, &pci_nfo->device) ;
	  pciReadCfgByte(&pci_nfo->pci_id, 0xb, &pci_nfo->class) ;
	  pciReadCfgByte(&pci_nfo->pci_id, 0xa, &pci_nfo->subclass) ;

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

