#ifndef __PCI_H
#define __PCI_H

#include <drivers.h>

#define	PCI_CONFIG1_ADR	0xCF8
#define	PCI_CONFIG1_DATA 0xCFC

typedef struct ioPciDeviceNfo {
  unsigned ID;   //!< unique id within this device group
  /*!< the ID is used for device identification at the service policy
   */
  ioDeviceNfo* parent; //!< link to the device info passed to the broker
} ioPciDeviceNfo;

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

typedef struct
{
  dword bus, dev_fn;
  byte hdr_type;
} pciState;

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

//! these are 'names' for the configuration space
/*! those registers can be accessed through pciRead/WriteCfg*
 *  functions (in ksyms.pci.*)
 */
typedef enum pciRegisters {
  PCICFG_VENDORID=0x0, //!< hardware manufacturer UID
  PCICFG_DEVICEID=0x2, //!< device UID within, vendor allocated
  PCICFG_COMMAND=0x4,
  PCICFG_STATUS=0x6,
  PCICFG_REVISION=0x8,
  PCICFG_CLASS=0x9,

  PCICFG_CACHELINE=0x0c,
  PCICFG_LATENCY,
  PCICFG_HEADERTYPE=0xE,
  PCICFG_BIST,
  
  PCICFG_BASEADDR=0x10,

  PCICFG_SUBVENDOR=0x2c,
  PCICFG_SUBDEVICE=0x2e,
  PCICFG_EXPROM=0x30,
  PCICFG_IRQLINE=0x3c,
  PCICFG_IRQPIN,
  PCICFG_MINGNT,
  PCICFG_MAXLAT
}pciRegisters_t ;

//! This is the bus-specific part of PCI-attached ioDeviceNfo
typedef struct pciDevice {
  unsigned ID; //!< for OS-internal identification.
  ioDeviceNfo *parent; //!< if we need to access the ioDeviceNfo structure
  pciConfigCmd pci_id; //!< where is the device ?
  word vendor, device; //!< what device is it ?
  byte class[2], revision; //!< what does it offer ?
} pciDevice;
#endif
