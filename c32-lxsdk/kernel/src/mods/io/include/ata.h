/**************************************************************
 ** ATA registers & operations descriptions.                 **
 ** See your favourite ATA documentation for more info.      **
 **----------------------------------------------------------**
 ** Initial Release : import from The Mobius project         **
 **                   mobius.sf.net - (C)                           **
 ** Last Change : Pype@3.6.3 : added control structures      **
 **************************************************************/

#ifndef __IO_DISK_ATA_H
#define __IO_DISK_ATA_H

#include <sys/io.h>
#include <sys/interrpt.h>
#include <resource.h>
#include <buffer.h>
#include <policy.h>
#include <disk.h>
#include <sys/streams.h>

/* I/O Ports used by winchester disk controllers. */

/* Read and write registers */
#define REG_BASE0               0x1F0   /* base register of controller 0 */
#define REG_BASE1               0x170   /* base register of controller 1 */
#define REG_DATA                0       /* data register (offset from the base reg.) */
#define REG_PRECOMP             1       /* start of write precompensation */
#define REG_COUNT               2       /* sectors to transfer */
#define REG_REASON              2
#define REG_SECTOR              3       /* sector number */
#define REG_CYL_LO              4       /* low byte of cylinder number */
#define REG_CYL_HI              5       /* high byte of cylinder number */
#define REG_COUNT_LO            REG_CYL_LO
#define REG_COUNT_HI            REG_CYL_HI
#define REG_LDH                 6       /* lba, drive and head */
#define   LDH_DEFAULT           0xA0    /* ECC enable, 512 bytes per sector */
#define   LDH_LBA               0x40    /* Use LBA addressing */
#define   ldh_init(drive)      (LDH_DEFAULT | ((drive) << 4))

/* Read only registers */
#define REG_STATUS              7    /* status */
#define   STATUS_BSY            0x80    /* controller busy */
#define   STATUS_RDY            0x40    /* drive ready */
#define   STATUS_WF             0x20    /* write fault */
#define   STATUS_SC             0x10    /* seek complete (obsolete) */
#define   STATUS_DRQ            0x08    /* data transfer request */
#define   STATUS_CRD            0x04    /* corrected data */
#define   STATUS_IDX            0x02    /* index pulse */
#define   STATUS_ERR            0x01    /* error */
#define REG_ERROR               1       /* error code */
#define   ERROR_BB              0x80    /* bad block */
#define   ERROR_ECC             0x40    /* bad ecc bytes */
#define   ERROR_ID              0x10    /* id not found */
#define   ERROR_AC              0x04    /* aborted command */
#define   ERROR_TK              0x02    /* track zero error */
#define   ERROR_DM              0x01    /* no data address mark */

/* ATAPI error codes */
#define   ERROR_ATAPI_MCR       0x08    /* media change requested */
#define   ERROR_ATAPI_AC        ERROR_AC
#define   ERROR_ATAPI_EOM       0x02    /* end of media detected */
#define   ERROR_ATAPI_ILI       0x01    /* illegal length indication */

/* Table 140, INF-8020 */
#define ATAPI_SENSE_NO_SENSE            0
#define ATAPI_SENSE_RECOVERED_ERROR     1
#define ATAPI_SENSE_NOT_READY           2
#define ATAPI_SENSE_MEDIUM_ERROR        3
#define ATAPI_SENSE_HARDWARE_ERROR      4
#define ATAPI_SENSE_ILLEGAL_REQUEST     5
#define ATAPI_SENSE_UNIT_ATTENTION      6
#define ATAPI_SENSE_ABORTED_COMMAND     11
#define ATAPI_SENSE_MISCOMPARE          12

/* Write only registers */
#define REG_COMMAND             7       /* command */
#define   CMD_IDLE              0x00    /* for w_command: drive idle */
#define   CMD_RECALIBRATE       0x10    /* recalibrate drive */
#define   CMD_READ              0x20    /* read data */
#define   CMD_WRITE             0x30    /* write data */
#define   CMD_READVERIFY        0x40    /* read verify */
#define   CMD_FORMAT            0x50    /* format track */
#define   CMD_SEEK              0x70    /* seek cylinder */
#define   CMD_DIAG              0x90    /* execute device diagnostics */
#define   CMD_SPECIFY           0x91    /* specify parameters */
#define   CMD_PACKET            0xA0    /* ATAPI packet cmd */
#define   ATAPI_IDENTIFY        0xA1    /* ATAPI identify */
#define   ATA_IDENTIFY          0xEC    /* identify drive */
#define REG_CTL                 0x206   /* control register */
#define   CTL_NORETRY           0x80    /* disable access retry */
#define   CTL_NOECC             0x40    /* disable ecc retry */
#define   CTL_EIGHTHEADS        0x08    /* more than eight heads */
#define   CTL_RESET             0x04    /* reset controller */
#define   CTL_INTDISABLE        0x02    /* disable interrupts */

#define REG_ALTSTATUS REG_CTL
#define REG_DRVADDR 0x207
#define DRVADDR_WRITING 0x40
#define DRVADDR_HEADMASK 0x3c
#define DRVADDR_HEAD(x) ((x&DRVADDR_HEADMASK)>>2)
#define DRVADDR_SELECT0 0x01
#define DRVADDR_SELECT1 0x02


/* ATAPI packet command bytes */
#define ATAPI_CMD_TEST_UNIT_READY  0x00
#define  ATAPI_CMD_FORMAT_UNIT  0x04
#define ATAPI_CMD_INQUIRY          0x12
#define ATAPI_CMD_MODE_SELECT      0x55
#define ATAPI_CMD_MODE_SENSE       0x5a
#define ATAPI_CMD_READ_CAPACITY    0x23
#define ATAPI_CMD_REQUEST_SENSE    0x03
#define ATAPI_CMD_PREVENT_REMOVAL  0x1e
#define    ATAPI_CMD_START_STOP 0x1B    /* eject/load */
#define    ATAPI_CMD_READ10     0x28    /* read data sector(s) */
#define    ATAPI_CMD_READ12     0xA8    /* read data sector (alt. encoding) */

/* Might be ATAPI-floppy specific stuff */
#define ATAPI_CMD_WRITE10          0x2a
#define ATAPI_CMD_WRITE12          0xaa
#define ATAPI_CMD_VERIFY           0x2f
#define ATAPI_CMD_WRITE_VERIFY     0x2e
#define ATAPI_CMD_SEEK             0x2b

/* Audio CD related command */
#define    ATAPI_CMD_READTOC    0x43    /* read audio table-of-contents */
#define    ATAPI_CMD_PLAY       0x47    /* play audio */
#define    ATAPI_CMD_PAUSE      0x4B    /* pause/continue audio */

/* Interrupt request lines. */
#define AT_IRQ0                 14      /* interrupt number for controller 0 */
#define AT_IRQ1                 15      /* interrupt number for controller 1 */

#define ATA_TIMEOUT             2000
#define ATA_TIMEOUT_IDENTIFY    500

#define SECTOR_SIZE             512
#define ATAPI_SECTOR_SIZE       2048
#define DRIVES_PER_CONTROLLER   2

enum {
  ATAIDENT_HAS_LOGICAL_GEOMETRY=1,
  ATAIDENT_HAS_MODE_INFO=2,
  ATAIDENT_HAS_UDMA_INFO=4,

  ATACONFIG_REMOVABLE=128,
  
  ATACAP_DMA=256,
  ATACAP_LBA=512,
  ATACAP_IORDY=2048,
};



//! result structure for the ATA_IDENTIFY command
/*! this is how the data are structured in the "virtual sector" returned
 *  when we call ATA_IDENTIFY command. If it don't please you, complain
 *  to the hdd manufacturers :)
 *
 *  for more information, refer to section 8.15 (ATA IDENTIFY command), table
 * 27 of http://www.t13.org/docs2002/d1410r3b.pdf (ATA/ATAPI-6)
 */
struct ataIdentify
{
  short config;		/* obsolete stuff */
  short cylinders; 	   /* logical cylinders */
  int  :16;
  short heads;		   /* logical heads */
  int :16; // useless
  int :16; // useless
  short sectors;		  /* logical sectors */
  short vendor_id[3];
  char serial[20];		/* serial number */
  int :16;
  int :16;
  short vend_bytes_long;	  /* no. vendor bytes on long cmd */
  char firmware[8];
  char model[40];
  short mult_support;	  /* Maximum number of sectors that shall be transferred per interrupt on READ/WRITE MULTIPLE commands */
  short _reserved_48;
  short capabilities;
  short _reserved_50;
  short _obsolete_51; /* old PIO */
  short _obsolete_52; /* old DMA */
  short extensions; //!< 53: tells which extensions of ATA_IDENTIFY are valid.
  short curr_cyls;     /*54: current logical cylinders */
  short curr_heads;    /*55: current logical heads */
  short curr_sectors;  /*56: current logical sectors */
  short capacity[2];   /*57+58  capacity in sectors */
  short multi_sectors; /* 59:support for multi-sectors mode and nr of sectors */
  short n_lba_sectors[2]; /* 60,61 : how much sectors in LBA mode */
  short sword_dma;   /* 62: selected and supported modes for single-word DMA */
  short mword_dma;   /* 63: selected and supported modes for multi-word DMA */
  short pio_modes;   /* 64: number of the highest PIO mode supported. */
  short _pad0[15];
  short ata_version_major; /* 80 */
  short ata_version_minor; /* 81 */
  short subsets[6]; /* 82..87 : what feature command set are available. */
  short udma_mode; /* 88 */
  short _pad[256-89];	  /* don't need this stuff for now */
};

//! result structure for the ATAPI_IDENTIFY command
/*! this is how the data are structured in the "virtual sector" returned
 *  when we call ATA_IDENTIFY command. If it don't please you, complain
 *  to the hdd manufacturers :)
 *
 *  for more information, refer to section 8.15 (ATA IDENTIFY command), table
 * 27 of http://www.t13.org/docs2002/d1410r3b.pdf (ATA/ATAPI-6)
 */
struct atapiIdentify
{
  short config;		/* device identification */
  short _reserved_1[9];
  char serial[20];		/* 10-19: serial number */
  int :16;
  int :16;
  int :16;
  char firmware[8];
  char model[40];
  short _reserved_47;
  short _reserved_48;
  short capabilities; /* same as ATA applies */
  short _reserved_50;
  short _obsolete_51; /* old PIO */
  short _obsolete_52; /* old DMA */
  short extensions; //!< 53: tells which extensions of ATA_IDENTIFY are valid.
  short reserved[9];
  short mword_dma;   /* 63: selected and supported modes for multi-word DMA */
  short pio_modes;   /* 64: number of the highest PIO mode supported. */
  short _pad0[15];
  short ata_version_major; /* 80 */
  short ata_version_minor; /* 81 */
  short subsets[6]; /* 82..87 : what feature command set are available. */
  short udma_mode; /* 88 */
  short _pad1[127-89];	  /* don't need this stuff for now */
  short rem_media; /* 127: removable media notification */
  short _pad2[128];
};


//-------------------------------------------------------------------------
/*!
 *  imported from mobius::ata_drive_t
 *  Note: it seems to make sense to distinguish logical cylinders (used
 *   in LBA addressing) and physical cylinders, so that we can efficiently
 *   schedule IO accesses and group close requests.
 *///----------------------------------------------------------------------
typedef struct ioAtaGeometry {
  unsigned lcylinders;  //!< logical cylinders (to be used for translation)
  unsigned lsectors;
  unsigned lheads;
  unsigned pcylinders;  //!< physical amount of cylinders (informative only)
  unsigned psectors;
  unsigned pheads;
  unsigned max_sectors; //!< maximal amout of sectors transferrable at once.
} ioAtaGeometry;


//-------------------------------------------------------------------------
/*! the different drives from the same controller seems
 *  to share some informations like the base port.
 *  As we don't want to mess between commands issued to 
 *  the master and those sent to the slave, its natural
 *  to have a lock at this place.
 *///----------------------------------------------------------------------
typedef struct ioAtaController {
  ioDiskList pending; //!< the other requests.
  char *pname; //!< identifies the controller within KDS.
  io_port base; //!< base address to access this controller
  io_port bm;   //!< busmastering port;
  io_port bmprd;//!< busmastering PRD (different for channel 1 & 2)

  kMutex lock;  //!< ?? lock access to the whole controller, but why ??

  byte timeout; //!< used to get notified from time outs ...
  byte command; //!< stores the last command issued.
  byte status; //!< stores the lat status read out.
  byte needReset; //!< set to true when something went wrong.
  /*!< if this byte is true, then the next command will reset the
   *   controller before anything else.
   */
  io_interrupt irq; //!< which interrupt is this controller related to ?
  struct kThread* requestor; //!< which thread has required the command ?
#ifdef __USING_EVENTS__
  enum eId event; //!< what event should be raised when command completes ?
#endif
  irqHandler *handler;
} ioAtaController;



/*! the data transfer request.
 *  here comes the real job, telling where and how we must transfer data.
 */
typedef struct ioAtaDataRequest {  
  ioDiskRequest header;
  struct ioPagesList *pages; //!< memory location where we should start.
  ioDiskCount count; //!< how many blocks left to process.
  dword offset; //!< displacement of the next sector within the buffer.
  struct ataDevice *dev; //!< information from the service instance.
} ioAtaDataRequest;

typedef struct ioAtapiDataRequest {  
  ioDiskRequest header;
  ksWin *window;
  ioDiskCount count; //!< how many blocks left to process.
  dword offset; //!< displacement of the next sector within the buffer.
  struct ataDevice *dev; //!< information from the service instance.
} ioAtapiDataRequest;

typedef struct ioAtaNoticeRequest {
  ioDiskRequest header;
  byte command;
} ioAtaNoticeRequest;

typedef enum ioAtaMode {
  ATA_DEAD_DEVICE,        /* this is a non-working device */
  ATA_PHYSICAL_DEVICE,    /* this is a working, ATA-mode device */
  ATAPI_PHYSICAL_DEVICE,  /* this is a working, ATAPI device */
  ATA_PARTITION_DEVICE,   /* this is a slice of another device */
  ATA_MEDIA_DEVICE,       /* this is a media for a removable device */
  ATA_INVALID_MODE,
} ioAtaMode;


#define ATA_NFO_SERIAL_SIZE 20
#define ATA_NFO_FIRMWARE_SIZE 8
#define ATA_NFO_MODEL_SIZE 40

// wait 50 milliseconds for ATA to respond.
#define ATA_STATUS_WAITTIME (delay_t)50


typedef struct ioAtaDeviceNfo {
  unsigned ID;   //!< unique id within this device group
  /*!< the ID is used for device identification at the service policy
   */
  ioDeviceNfo* parent; //!< link to the device info passed to the broker

  int ldhDefault; //!< disk and lba bits for this device.
  

  enum ioAtaMode mode;
  char *serial; //!< serial number (see ATA specs)
  char *firmware; //!< firmware revision (see ATA specs)
  char *model;  //!< disk model, null-terminated (see ATA specs)
  ioAtaGeometry *geo; //!< pointer to the geometry structure.
  struct ataIdentify *raw; //!< the IDENTIFY sector, if you're not please with this
} ioAtaDeviceNfo;


ioAtaDeviceNfo* ataCreateDeviceNfo(struct ataIdentify *info, 
				   ioAtaController *ctrl, int drive);
kdsNamer* ataRegisterFeatures();
kStatus ataQueueSetup(ioAtaDeviceNfo *dev, ioAtaController *ctl);



/*! this is the 'instance' object for disk:schedule service.
 *  it is used to find the controller queue and check device id.
 *  -- more evolved scheduling policies might require more vars.
 *     just rememeber about the ioDriver head.
 */
typedef struct ataFifoQueue {
  ioDriver head;

  ioAtaDeviceNfo *dev;
  ioAtaController *ctl;

} ataFifoQueue;


typedef struct ataDevice {
  ioDriver head;
  ioAtaDeviceNfo *nfo;
  kdsClient *queue;
} ataDevice;

union ataAddr {
  ioDiskBlock lba;
  struct {
    unsigned sector:8;
    unsigned cyl_lo:8;
    unsigned cyl_hi:8;
    unsigned ldh:8;
  } chs;
};

kStatus ataWaitFor(ioAtaController *ctrl, byte mask, byte value);
kStatus ataDoWrite(ioAtaController *ctrl, ioPagesList* io, dword from);
kStatus ataDoRead(ioAtaController *ctrl, ioPagesList* io, dword from);
kStatus ataSetup(ioAtaController *ctrl, union ataAddr addr, byte cmd,
		 byte count);
void ataReset(ioAtaController *ctrl);
kStatus ataSelect(ioAtaController *ctrl, ataDevice *dev);


#endif
