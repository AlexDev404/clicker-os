/**************************************************************
 ** ATA registers & operations descriptions.                 **
 **----------------------------------------------------------**
 ** Initial Release : import from The Mobius project         **
 **                   mobius.sf.net                          **
 ** Last Change : Pype@3.6.3 : added control structures      **
 **************************************************************/

#include <sys/io.h>
#include <resource.h>
#include <buffer.h>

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
#define    ATAPI_CMD_START_STOP 0x1B    /* eject/load */
#define    ATAPI_CMD_READ10     0x28    /* read data sector(s) */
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
  short mult_support;	  /* vendor stuff and multiple cmds */
  short _reserved_48;
  short capabilities;
  short _reserved_50;
  short _obsolete_51; /* old PIO */
  short _obsolete_52; /* old DMA */
  short extensions; //!< tells which extensions of ATA_IDENTIFY are valid.
  short curr_cyls; 	   /* current logical cylinders */
  short curr_heads;	/* current logical heads */
  short curr_sectors;	  /* current logical sectors */
  unsigned capacity;		  /* capacity in sectors */
  short multi_sectors; /* 59:support for multi-sectors mode and nr of sectors */
  int n_lba_sectors; /* 60,61 : how much sectors in LBA mode */
  short sword_dma;   /* 62: selected and supported modes for single-word DMA */
  short mword_dma;   /* 63: selected and supported modes for multi-word DMA */
  short pio_modes;   /* 64: number of the highest PIO mode supported. */
  short _pad0[80-64];
  short ata_version_major; /* 80 */
  short ata_version_minor; /* 81 */
  short subsets[6]; /* 82..87 : what feature command set are available. */
  short udma_mode; /* 88 */
  short _pad[256-88];	  /* don't need this stuff for now */
};


//-------------------------------------------------------------------------
/*!
 *  imported from mobius::ata_drive_t
 *  Note: it seems to make sense to distinguish logical cylinders (used
 *   in LBA addressing) and physical cylinders, so that we can efficiently
 *   schedule IO accesses and group close requests.
 *///----------------------------------------------------------------------
typedef struct ioAtaGeometry {
  unsigned lcylinders;  // logical cylinders (to be used for translation)
  unsigned lsectors;
  unsigned lheads;
  unsigned pcylinders;  // physical amount of cylinders (informative only)
  unsigned psectors;
  unsigned pheads;
  byte ldhprefs; //!< preferences for LDH flags.
} ioAtaGeometry;


//-------------------------------------------------------------------------
/*! the different drives from the same controller seems
 *  to share some informations like the base port.
 *  As we don't want to mess between commands issued to 
 *  the master and those sent to the slave, its natural
 *  to have a lock at this place.
 *///----------------------------------------------------------------------
typedef struct ioAtaController {
  char *pname; //!< identifies the controller within KDS.
  io_port base; //!< base address to access this controller
#ifdef __ATACTRL_LOCKS_WITH_SEMAPHORE__
  kSemaphore *lock; //!< guarantees access to the controller.
#else
  kMutex lock;
#endif
  byte timeout; //!< used to get notified from time outs ...
  byte command; //!< stores the last command issued.
  byte status; //!< stores the lat status read out.
  byte needReset; //!< set to true when something went wrong.
  /*!< if this byte is true, then the next command will reset the
   *   controller before anything else.
   */
  io_interrupt irq; //!< which interrupt is this controller related to ?
  struct kThread* requestor; //!< which thread has required the command ?
  enum eId event; //!< what event should be raised when command completes ?
  irqHandler *handler;
  struct ioAtaRequest *request; //!< request being processed.

  kMutex pendinglock;       //!< control access to "pending".
  struct ioAtaRequest *pending; //!< the other requests.
} ioAtaController;

//! starts an IO operation.
/*! should return FALSE if the operation cannot be handled. In that case, 
 *  the request is dropped by the controller.
 */
typedef kStatus (ioAtaIssueRequestFct)(ioAtaController*, struct ioAtaRequest*);

//! completes an IO operation.
/*! should return FALSE if the operation isn't complete. In that case, the
 *  request remains active and further IRQ will be handled by the request
 *  again. Instead, returning TRUE means that the request completed and that
 *  the controller should move to the next request in the queue.
 */
typedef kStatus (ioAtaProcessIrqFct)(ioAtaController*, struct ioAtaRequest*,
				     byte);

typedef enum ioAtaBlock{
  ATABLK_NONE=0xffffffffU,
} ioAtaBlock;
typedef dword ioAtaCount;


typedef struct ioAtaRequest {
  struct ioAtaRequest *next; //!< the requests chain.
  ioAtaIssueRequestFct *issue; //!< to be called to perform the request
  ioAtaProcessIrqFct  *handle; //!< to be called when the request completes.

  ioAtaBlock block; //!< disk address where we should start 
  struct kThread* requestor; //!< which thread has required the command ?

} ioAtaRequest;

typedef struct ioAtaDataRequest {  
  ioAtaRequest header;
  struct ioPagesList pages; //!< memory location where we should start.
  ioAtaCount count; //!< how many blocks left to process.

  eId completed; //!< event to be sent when the command completes
  eId failed;    //!< event to be sent if the command fails.
} ioAtaDataRequest;

typedef struct ioAtaNoticeRequest {
  ioAtaRequest header;
  eId event;
  byte command;
} ioAtaNoticeRequest;

typedef enum ioAtaMode {
  ATA_DEAD_DEVICE,
  ATA_PHYSICAL_DEVICE,
  ATA_PARTITION_DEVICE,
  ATA_INVALID_MODE,
} ioAtaMode;


#define ATA_NFO_SERIAL_SIZE 20
#define ATA_NFO_FIRMWARE_SIZE 8
#define ATA_NFO_MODEL_SIZE 40

typedef struct ioAtaDeviceNfo {
  unsigned ID;   //!< unique id within this device group
  /*!< the ID is used for device identification at the service policy
   */
  ioDeviceNfo* parent; //!< link to the device info passed to the broker

  enum ioAtaMode mode;
  char *serial; //!< serial number (see ATA specs)
  char *firmware; //!< firmware revision (see ATA specs)
  char *model;  //!< disk model, null-terminated (see ATA specs)
  ioAtaGeometry *geo; //!< pointer to the geometry structure.
} ioAtaDeviceNfo;


ioAtaDeviceNfo* ataCreateDeviceNfo(struct ataIdentify *info, 
				   ioAtaController *ctrl, int drive);
kdsNamer* ataRegisterFeatures();
