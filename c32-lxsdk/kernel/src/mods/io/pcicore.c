/* -- slang -- */
/*************************************************************************
 ** PCI peripherals detection.                                          **
 ** using PCI BIOS / type 1 access                                      **
 **---------------------------------------------------------------------**
 ** note: based on 'DJGPP code to detect PCI peripherals' from OSD. 
 **       Code that uses type 2 accesses is untested.
 **       All write functions are untested.
 ** 
 ** Chris Giese <geezer@execpc.com>, http://www.execpc.com/~geezer
 ** This code was lifted from Linux bios32.c and pci.c
 ** - Linux bios32.c - Copyright 1994 Drew Eckhardt
 ** - Linux pci.c - Copyright 1993-1995 Drew Eckhardt, Frederic Potter,
 **	David Mosberger-Tang
 **---------------------------------------------------------------------**
 ** Initial release : 21.08.04 : pype importing ChrisGiese code         **
 *************************************************************************/

#include <api/kernel.api>
#include <sys/global.h>

#include <slang.h>

#include <sys/io.h>
#include <pci.h>

#define DONE SUCCESS+1

/*============================================================================
  USING TYPE 1 CONFIG
  note: for those client that will either call Type1 or BIOS, it might be
        interresting to know if BIOS has failed. We thus keep the 'kStatus'
	here despites it always SUCCESS.
  ===========================================================================*/

symbols
group("ksyms.pci")

/*****************************************************************************
*****************************************************************************/
export("cfgrb")
kStatus pciReadCfgByte(pciState *state, unsigned reg, byte *val)
{
  pciConfigCmd cmd=pciState2Conf(state);
  outl(cmd.use|(reg&~3),PCI_CONFIG1_ADR);
  *val=inb(PCI_CONFIG1_DATA + (reg & 3));
  return SUCCESS;
}

/*****************************************************************************
*****************************************************************************/
export("cfgrw")
kStatus pciReadCfgWord(pciState *state, unsigned reg, word *val)
{
  pciConfigCmd cmd=pciState2Conf(state);
  outl(cmd.use|(reg&~3),PCI_CONFIG1_ADR);
  *val=inw(PCI_CONFIG1_DATA + (reg & 2));
  return SUCCESS;
}
/*****************************************************************************
*****************************************************************************/
export("cfgrd")
kStatus pciReadCfgDword(pciState *state, unsigned reg, dword* val)
{
  pciConfigCmd cmd=pciState2Conf(state);
  outl(cmd.use|(reg&~3),PCI_CONFIG1_ADR);
  *val=inl(PCI_CONFIG1_DATA + reg);
  return SUCCESS;
}

/*****************************************************************************
*****************************************************************************/
export("cfgwb")
kStatus pciWriteCfgByte(pciState *state, unsigned reg, byte val)
{
  pciConfigCmd cmd=pciState2Conf(state);
  outl(cmd.use|(reg&~3),PCI_CONFIG1_ADR);
  outb(val,PCI_CONFIG1_DATA + (reg & 3));
  return SUCCESS;
}
/*****************************************************************************
*****************************************************************************/
export("cfgww")
kStatus pciWriteCfgWord(pciState *state, unsigned reg, word val)
{
  pciConfigCmd cmd=pciState2Conf(state);
  outl(cmd.use|(reg&~3),PCI_CONFIG1_ADR);
  outw(val,PCI_CONFIG1_DATA + (reg & 2));
  return SUCCESS;
}

/*****************************************************************************
*****************************************************************************/
export("cfgwd")
kStatus pciWriteCfgDword(pciState *state, unsigned reg, dword val)
{
  pciConfigCmd cmd=pciState2Conf(state);
  outl(cmd.use|(reg&~3),PCI_CONFIG1_ADR);
  outl(val,PCI_CONFIG1_DATA + reg);
  return SUCCESS;
}
end //group
end //symbols

/*****************************************************************************
*****************************************************************************/
kStatus pcidetect(void)
{
  unsigned long temp;
  
  outl(0x01,PCI_CONFIG1_ADR + 3); /* why? */
  temp = inl(PCI_CONFIG1_ADR);
  outl(0x80000000L,PCI_CONFIG1_ADR);
  if(inl(PCI_CONFIG1_ADR) == 0x80000000L) {
    outl(PCI_CONFIG1_ADR, temp);
    return SUCCESS;
  }
  return FAIL;
}

/*****************************************************************************
*****************************************************************************/
kStatus init()
{
  unsigned vendor, dev, _class, sub;
  pciState state;

  kprint("PCI scan...\n");
  state.bus = -1u;
  state.dev_fn = 256;
  state.hdr_type = 0;
  while(pci_scan(&state, &vendor, &dev, &_class, &sub) != DONE)
    {
      if(_class == 12 && /* serial bus controller */
	 sub == 3) /* USB */
	{
	  kprint("Found USB controller\n");
	  return SUCCESS;
	}
    }
  kprint("No USB controller found\n");
  return SUCCESS;
}
