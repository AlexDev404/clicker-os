/*************************************************************************
 ** PCI peripherals detection.                                          **
 ** using PCI BIOS / type 1 access                                      **
 **---------------------------------------------------------------------**
 ** note: based on 'DJGPP code to detect PCI peripherals' from OSD.     **
 **       Code that uses type 2 accesses is untested.                   **
 **       All write functions are untested.                             **
 **                                                                     **
 ** Chris Giese <geezer@execpc.com>, http://www.execpc.com/~geezer      **
 ** This code was lifted from Linux bios32.c and pci.c                  **
 ** - Linux bios32.c - Copyright 1994 Drew Eckhardt                     **
 ** - Linux pci.c - Copyright 1993-1995 Drew Eckhardt, Frederic Potter, **
 **	David Mosberger-Tang                                            **
 **---------------------------------------------------------------------**
 ** Initial release : 21.08.04 : pype importing ChrisGiese code         **
 *************************************************************************/
@plugin "symbols.pl","client.pl"

#include <sys/io.h>
#include <resource.h>
#include <pci.h>

#define DONE SUCCESS+1

symbols "pcicore";

group "ksyms.io.pci" {

kStatus export("readByte") pciReadCfgByte(pciConfigCmd *cmd, unsigned reg, byte *val)
{
  enter(DBIO,"pci::readByte") ;
  outl(PCI_CONFIG1_ADR,cmd->use|(reg&~3));
  *val=inb(PCI_CONFIG1_DATA + (reg&3));
  sign("value %x received",*val) ;
  return intleave(SUCCESS);
}


kStatus export("readWord") pciReadCfgWord(pciConfigCmd *cmd, unsigned reg, word *val)
{
  enter(DBIO,"pci::readWord") ;
  outl(PCI_CONFIG1_ADR,cmd->use|(reg&~3));
  *val=inw(PCI_CONFIG1_DATA + (reg & 2));
  sign("value %x received",*val) ;
  return intleave(SUCCESS);
}

kStatus export("readDword") pciReadCfgDword(pciConfigCmd *cmd, unsigned reg, dword* val)
{
  enter(DBIO,"pci::readDword") ;
  outl(PCI_CONFIG1_ADR,cmd->use|(reg&~3));
  *val=inl(PCI_CONFIG1_DATA);
  sign("value %x received",*val) ;
  return intleave(SUCCESS);
}


kStatus export("writeByte") pciWriteCfgByte(pciConfigCmd *cmd, unsigned reg, byte val)
{
  enter(DBIO,"pci::writeByte") ;
  outl(PCI_CONFIG1_ADR,cmd->use|(reg&~3));
  outb(PCI_CONFIG1_DATA + (reg & 3),val);
  sign("value %x sent", val) ;
  return intleave(SUCCESS);
}


kStatus export("writeWord") pciWriteCfgWord(pciConfigCmd *cmd, unsigned reg, word val)
{
  enter(DBIO,"pci::writeWord") ;
  outl(PCI_CONFIG1_ADR,cmd->use|(reg&~3));
  outw(PCI_CONFIG1_DATA + (reg & 2),val);
  sign("value %x sent", val) ;
  return intleave(SUCCESS);
}


kStatus export("writeDword") pciWriteCfgDword(pciConfigCmd *cmd, unsigned reg, dword val)
{
  enter(DBIO,"pci::writeDword") ;
  outl(PCI_CONFIG1_ADR, cmd->use|(reg&~3));
  outl(PCI_CONFIG1_DATA,val);
  sign("value %x sent", val) ;
  return intleave(SUCCESS);
}

kStatus export("makeResource") 
     makePciResource(pciConfigCmd *cmd,unsigned reg, ioResource* resource,
		     ioOwner* owner)
{
  unsigned addr, size, type ;
  pciReadCfgDword(cmd, reg, &addr) ;
  if(&addr){
    pciWriteCfgDword(cmd, reg, 0xffffffff) ;
    pciReadCfgDword(cmd, reg, &size) ;
    size &= 0xfffffff0 ;
    size = 1 + ~size ;
    pciWriteCfgDword(cmd, reg, addr) ;
    type = (byte)addr ;
    if(type & 1){
      addr &= 0xfff0 ;
      size &= 0xffff ;
      resource->clss = IO_PORTS ;
      resource->owner = owner ;
      resource->req.ports.lo = addr ;
      resource->req.ports.hi = addr + size ;
      return SUCCESS ;
    }else{
      addr &= 0xfffffff0 ;
      resource->clss = IO_MEMORY ;
      resource->owner = owner ;
      resource->req.mem.lo = addr ;
      resource->req.mem.hi = addr + size ;
      return SUCCESS ;
    }
  }
  return FAIL ;
}

}

kStatus pcidetect(void)
{
  unsigned long temp;

  enter(DBIO,"pci::pcidetect") ;

  outl(PCI_CONFIG1_ADR + 3,0x01); /* why? */
  temp = inl(PCI_CONFIG1_ADR);
  outl(PCI_CONFIG1_ADR,0x80000000L);
  if(inl(PCI_CONFIG1_ADR) == 0x80000000L) {
    outl(PCI_CONFIG1_ADR, temp);
    sign("using pci type 1 method") ;
    return intleave(SUCCESS);
  }
  sign("couldn't detect pci type 1") ;
  return intleave(FAIL);
}

