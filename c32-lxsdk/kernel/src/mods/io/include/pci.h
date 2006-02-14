#ifndef __PCI_H
#define __PCI_H

#include <drivers.h>
#include <resource.h>

#define	PCI_CONFIG1_ADR	0xCF8
#define	PCI_CONFIG1_DATA 0xCFC

typedef union pciConfigCmd {
  struct {
    unsigned reg:8; /* b7:2   = register number */
    unsigned fn:3;  /* b15:8  = dev (b15:11) fn (b10:8) */
    unsigned dev:5;
    unsigned bus:8; /* b23:16 = bus number */
    unsigned spc:8; /* b31    = enable configuration space mapping */
  } init;
  long use;
} pciConfigCmd;

typedef struct ioPciDeviceNfo {
  unsigned ID; //!< for OS-internal identification.
  ioDeviceNfo *parent; //!< if we need to access the ioDeviceNfo structure
  pciConfigCmd pci_id; //!< where is the device ?
  word vendor; //!< what device is it ?
  word device; //!< what device is it ?
  word command ;
  word status ;
  byte revision;
  byte class;
  byte subClass;
  byte progIf;
  byte cacheLine;
  byte latency;
  byte headerType;
  //byte bist;
  dword baseAddr0;
  dword baseAddr1;
  dword baseAddr2;
  dword baseAddr3;
  dword baseAddr4;
  dword baseAddr5;
  dword cis;
  word subVendor;
  word subSystem;
  dword expRomAddr;
  byte irqLine ;
  byte irqPin ;
  byte minGnt ;
  byte maxLat ;
} ioPciDeviceNfo;

typedef struct
{
  dword bus, dev_fn;
  byte hdr_type;
} pciState;

static inline pciConfigCmd pciBdf2Conf(unsigned b, unsigned d, unsigned f)
{
  union pciConfigCmd config_cmd={
    init:{
      spc:0x80,
      bus:b,
      dev:d,
      fn:f
    }
  };
  return config_cmd ;
}

static inline pciConfigCmd pciState2Conf(pciState *state)
{
  union pciConfigCmd config_cmd={
    init:{
      spc:0x80,
      bus:state->bus,
      dev:state->dev_fn>>3,
      fn:state->dev_fn&0x7
    }
  };
  return config_cmd;
}

static inline void pciConf2State(pciState *state, pciConfigCmd cmd)
{
  state->bus=cmd.init.bus;
  state->dev_fn=(cmd.init.dev<<3)|cmd.init.fn;
};

//! these are 'names' for the configuration space
/*! those registers can be accessed through pciRead/WriteCfg*
 *  functions (in ksyms.pci.*)
 */
typedef enum pciRegisters {
  PCICFG_VENDORID=0x0, //!< hardware manufacturer UID
  PCICFG_DEVICEID=0x2, //!< device UID within, vendor allocated

  PCICFG_COMMAND=0x4, // 0 IO, 1 MA, 2 BM, 3 SC, 4 MWI, 5 VPS, 6 PER, 7 WC, 8 SSE, 9 BBE, 10-15 Reserved
  PCICFG_STATUS=0x6,  // 0-4 Reserved, 5 66Mhz, 6 UDF, 7 FBBC, 8 DPR, 9-10 DT, 11 STA, 12 RTA, 13 RMA, 14 SSE, 15 DPE

  PCICFG_REVISION=0x8, // Indicates reviosion of device

  /* PCICFG_CLASSCODE = 0x9 (0-7 Prog I/F, 8-15 SubClass, 16-23 Class) */
  PCICFG_PROGIF=0x9,
  PCICFG_SUBCLASS=0x0a,
  PCICFG_CLASS=0x0b,

  PCICFG_CACHELINE=0x0c, //IMPORTANT! that device which do DMA have this value!
  PCICFG_LATENCY=0x0d, //maximum number of PCI cycles the bus master can retain control of the bus!
  PCICFG_HEADERTYPE=0x0e, // 0-6 Header typer, 7 single/multi function device
  PCICFG_BIST=0x0f, // 0-3 Return, 4-5 Reserved, 6 Start, 7 Capable

  /*These are base addresses for memory maped/io maped communications with the device.
    The actual function of these registers are device specific*/
  PCICFG_BASEADDR0=0x10,
  PCICFG_BASEADDR1=0x14,
  PCICFG_BASEADDR2=0x18,
  PCICFG_BASEADDR3=0x1c,
  PCICFG_BASEADDR4=0x20,
  PCICFG_BASEADDR5=0x24,

  PCICFG_CIS=0x28, //If device on PCI and CardBus, points to CIS

  PCICFG_SUBVENDOR=0x2c, //OPT vendor info
  PCICFG_SUBSYSTEM=0x2e, //OPT subsytem info

  PCICFG_EXPROM=0x30, //Address that the expansion ROM of the device

  /* 0x34 - 0x38 reserved */

  PCICFG_IRQLINE=0x3c, //The IRQ this device is routed through
  PCICFG_IRQPIN=0x3d, //Which of the 4 lines (INTA#, INTB#, INTC#, or INTD#) this device raises interrupts on
  PCICFG_MINGNT=0x3e, //How long the device would like to maintain control of the bus as a bus master
  PCICFG_MAXLAT=0x3f, //"How often" the device needs to access the PCI bus

} pciRegisters_t ;


kStatus pciReadCfgByte(pciConfigCmd *cmd, unsigned reg, byte *val);
kStatus pciReadCfgWord(pciConfigCmd *cmd, unsigned reg, word *val);
kStatus pciReadCfgDword(pciConfigCmd *cmd, unsigned reg, dword* val);
kStatus pciWriteCfgByte(pciConfigCmd *cmd, unsigned reg, byte val);
kStatus pciWriteCfgWord(pciConfigCmd *cmd, unsigned reg, word val);
kStatus pciWriteCfgDword(pciConfigCmd *cmd, unsigned reg, dword val);

//! converts a BAR into a ioResource. 
/*! \cmd: a ioPciDeviceNfo->pci_id indicating bus, device and function to probe
 * \reg: one of the PCICFG_BASEADDR* values with the BAR to probe
 * \resource: the ioResource structure to be filled
 * \owner: the ioOwner that will receive the resource.
 *
 * note that the ioResource simply points to ioOwner after this: it
 * doesn't get automatically registered anywhere.
 */
kStatus makePciResource(pciConfigCmd *cmd,unsigned reg, ioResource* resource,
		ioOwner* owner);
#endif
