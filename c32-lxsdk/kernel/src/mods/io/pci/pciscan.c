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

//export any objexp's here?

void pci_enum(void)
{
  pciConfigCmd cmd;
  pciDevice dev ;
  unsigned int b, d, f, count, x, y, z ;

  kprint("enumerating PCI...\n") ;
  for(b=0, count=0; b<8; b++) //8 BUSSES
  {
    for(d=0; d<32; d++) //UP TO 32 DEVICES
    {
      for(f=0; f<8; f++) //UP TO 8 FUNCTIONS
      {
	cmd = pciBdf2Conf(b,d,f) ;

        pciReadCfgWord(&cmd, PCICFG_VENDORID, &dev.vendor) ;

        if(dev.vendor != 0xFFFF)
        {
          pciReadCfgWord(&cmd, PCICFG_DEVICEID, &dev.device) ;
          pciReadCfgWord(&cmd, 0xA, &dev.class) ;

	  kprint("\n");
	  for(x=0x0,z=0; x<0x20; x++, z++)
	  {
	  	pciReadCfgWord(&cmd, x, &y) ;
	  	kprint("%2x[%x] ",x,y) ;
		if(z > 3)
		{
			z=0 ;
			kprint("\n") ;
		}
	  }
	  //kprint("\npci-%2i-%2i-%2i Vendor-%4x Device-%4x Class-%2x.%2x\n",
	  //		b, d, f,
		//	dev.vendor, dev.device, dev.class[1], dev.class[0]
	//	) ;

          count++ ;
        }
      }
    }
  }
  //kprint("PCI enumeration complete, %i device functions found\n", count) ;
}

kStatus init()
{
  enter(DBIO|DBINIT,"PCI::scan") ;

  sign("-creating namespace") ;
  anykey() ;
  pciBus=ioCreateBus("pci") ;
  pci_enum() ;
  sign("all done\n") ;
  anykey() ;
  return intleave(SUCCESS);
}
